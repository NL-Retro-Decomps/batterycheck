/* particles.c: Particles and effects.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "startup.h"
#include "display.h"
#include "dialogs.h"
#include "level.h"
#include "menu.h"
#include "player.h"
#include "objects.h"
#include "masks.h"
#include "particles.h"
#include "layers.h"
#include "anims.h"
#include "events.h"
#include "screen.h"
#include "heap.h"
#include "input.h"
#include "window.h"
#include "sound.h"
#include "files.h"
#include "netnode.h"
#include "stubs.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x416090: all slots free */
void slots_clear(void)
{
    slot_next = 0;
    memset(slots, 0, sizeof(slots));
}

/* 0x4160b0: the next free slot from slot_next on (512: none); slot_next
 * moves past it, or back to 0 */
int slots_advance(void)
{
    int i;
    int n;

    n = slot_next;
    if (n < 512) {
        for (i = n; i < 512; i++)
            if (!slots[i].used)
                break;
    } else
        i = 512;
    if (i >= 512)
        slot_next = 0;
    else
        slot_next = i + 1;
    return i;
}

/* 0x416100: free slot n */
void slot_free(int n)
{
    if (n < slot_next)
        slot_next = n;
    slots[n].used = 0;
}

/* 0x4161b0: spawn a type-3 particle in slots near (x, y) */
void particle_spawn_3(int x, int y)
{
    int i;
    Slot *s;

    i = slots_advance();
    if (i < 512) {
        s = &slots[i];
        s->x = x + (rnd() & 0x7fff) * 2 - 0x7ffe;
        s->y = y - (rnd() & 0x7fff) * 2;
        s->field_15 = (char)(rnd() & 3);
        s->draws = 1;
        s->used = PARTICLE_SMOKE;
        s->field_17 = 0x47;
    }
}

/* 0x416120: spawn particle slot of kind 2, 3, or 4 */
void particle_spawn_kind(int x, int y, int kind)
{
    int idx = slots_advance();
    Slot *s;

    if (idx >= 512)
        return;
    s = &slots[idx];
    s->x = x;
    s->y = y;
    s->draws = 1;
    s->used = (char)kind;
    if (kind == 2)
        return;
    if (kind == 3) {
        s->field_17 = 0x47;
        return;
    }
    if (kind == 4) {
        int r;
        s->field_17 = 0x20;
        r = rnd();
        s->vy = -(r & 0x7fff);
    }
}

/* 0x4162a0: spawn type-5 particle slot */
void particle_spawn_5(int x, int y, int unused)
{
    int idx = slots_advance();
    Slot *s;

    if (idx >= 512)
        return;
    s = &slots[idx];
    s->x = x;
    s->y = y;
    s->draws = 1;
    s->used = PARTICLE_SPARK;
    s->field_15 = 0;
    s->field_17 = 0x28;
    s->vy = -(rnd() & 0x7fff) * 4;
    s->vx = (rnd() & 0x7fff) * 4 - 0xfffc;
}

/* 0x4164f0: spawn type-6 score popup particle slot */
void particle_spawn_score(int x, int y, unsigned int score)
{
    int idx = slots_advance();
    Slot *s;

    if (idx >= 512)
        return;
    s = &slots[idx];
    s->x = x;
    s->y = y;
    s->vx = -0x8000 - (rnd() & 0x3fff);
    s->vy = -0x10000 - (rnd() & 0x7fff);
    s->draws = 1;
    s->used = PARTICLE_SCORE;
    s->field_15 = 0;
    sprintf(&s->field_17, "%u", score);
}

/* 0x417700: draw 1x1, 2x1, 2x2, or 3x3+wings translucent particle via trans_lut */
void particle_draw_translucent(int x, int y, int size, int color)
{
    unsigned char *p = (unsigned char *)screen_pixels + y * screen_pitch + x;
    unsigned char *lut = trans_lut[color];

    switch (size & 3) {
    case 0:
        *p = lut[*p];
        break;
    case 1:
        *p = lut[*p]; p++;
        *p = lut[*p];
        break;
    case 2:
        *p = lut[*p]; p++;
        *p = lut[*p];
        p += screen_pitch - 1;
        *p = lut[*p]; p++;
        *p = lut[*p];
        break;
    case 3:
        *p = lut[*p]; p++;
        *p = lut[*p]; p++;
        *p = lut[*p];
        p += screen_pitch - 3;
        *p = lut[*p]; p++;
        *p = lut[*p]; p++;
        *p = lut[*p]; p++;
        *p = lut[*p]; p++;
        *p = lut[*p];
        p += screen_pitch - 3;
        *p = lut[*p]; p++;
        *p = lut[*p]; p++;
        *p = lut[*p];
        break;
    }
}

/* 0x417810: draw 1x1, 2x1, 2x2, or 3x3+wings solid particle on locked surface */
void particle_draw_solid(int x, int y, int size, unsigned char color)
{
    unsigned char *p = (unsigned char *)screen_pixels + y * screen_pitch + x;

    switch (size & 3) {
    case 0:
        *p = color;
        break;
    case 1:
        p[0] = color;
        p[1] = color;
        break;
    case 2:
        *p++ = color;
        *p = color;
        p += screen_pitch - 1;
        p[0] = color;
        p[1] = color;
        break;
    default:
        *p++ = color;
        *p++ = color;
        *p = color;
        p += screen_pitch - 3;
        *p++ = color;
        *p++ = color;
        *p++ = color;
        *p++ = color;
        *p = color;
        p += screen_pitch - 3;
        *p++ = color;
        *p = color;
        p[1] = color;
        break;
    }
}

/* 0x4166b0: spawn a type-7 particle falling slowly */
void particle_spawn_7(int x, int y)
{
    int idx = slots_advance();
    Slot *s;

    if (idx >= 512)
        return;
    s = &slots[idx];
    s->x = x;
    s->y = y;
    s->vx = (rnd() & 0x3fff) - 0x1fff;
    s->vy = (rnd() & 0x3fff) + 0x8000;
    s->draws = 1;
    s->used = PARTICLE_RAIN;
    s->field_15 = 0;
    s->field_17 = 0;
    s->field_18 = 0;
    s->field_19 = 1;
}

/* 0x416780: spawn a bubble (type 8) rising in water object id */
void water_bubble(int x, int y, int id)
{
    int idx = slots_advance();
    Slot *s;

    if (idx >= 512)
        return;
    s = &slots[idx];
    s->x = x;
    s->y = y;
    s->vx = (rnd() & 0x3fff) - 0x1fff;
    s->vy = (-0x2000 - (rnd() & 0x7fff)) * 2;
    s->draws = 1;
    s->used = PARTICLE_BUBBLE;
    s->field_15 = 0;
    s->field_17 = id;
    s->field_18 = 0;
    s->field_19 = 0x23;
}

/* 0x4165d0: spawn a type-7 particle falling fast, unless (x, y) is solid */
void particle_spawn(int x, int y)
{
    int idx;
    Slot *s;

    if (mask_solid_at(x, y))
        return;
    idx = slots_advance();
    if (idx >= 512)
        return;
    s = &slots[idx];
    s->x = x;
    s->y = y;
    s->vx = 0x7ff - (rnd() & 0xfff);
    s->vy = (rnd() & 0x7fff) * 8 + 0x50000;
    s->draws = 1;
    s->used = PARTICLE_RAIN;
    s->field_15 = 0;
    s->field_17 = 0;
    s->field_18 = 0;
    s->field_19 = 0;
}

/* 0x416ce0: what does this projectile hit? An object's index, -1 for the player (who loses energy), or 0 */
int particle_hit_test(Slot *s)
{
    Object it, pl;
    Object *o;
    int i;

    for (i = 1, o = objects + 1; i < object_count; i++, o++) {
        if (o->behavior == obj_water) {
            if (o->field_6c > 0 && s->x > o->x && s->x < (o->xspeed << 16) + o->x && s->y > o->y && s->y < (o->field_68 << 16) + o->y)
                return i;
        } else if (o->behavior && o->frame) {
            if (s->y >= (sprite_frames[o->frame].hotspot_y << 16) + o->y && s->y < ((sprite_frames[o->frame].height + sprite_frames[o->frame].hotspot_y) << 16) + o->y) {
                if (o->behavior == obj_conveyor) {
                    if (s->x >= o->x && s->x < (o->field_60 << 16) + o->x)
                        return i;
                } else if (o->direction >= 0) {
                    if (s->x >= (sprite_frames[o->frame].pad_08 << 16) + o->x && s->x < ((sprite_frames[o->frame].width + sprite_frames[o->frame].pad_08) << 16) + o->x)
                        return i;
                } else {
                    if (s->x >= o->x - (sprite_frames[o->frame].width + sprite_frames[o->frame].pad_08) * 65536 && s->x < o->x - (sprite_frames[o->frame].pad_08 << 16))
                        return i;
                }
            }
        }
    }
    pl.x = players[0].x;
    pl.y = players[0].y;
    pl.frame = players[0].frame;
    pl.direction = players[0].direction;
    it.x = s->x;
    it.y = s->y;
    it.frame = anims[s->field_19 ? anim_sets[SET_DROPS] + 1 : anim_sets[SET_DROPS]].frames[s->field_17];
    it.direction = 1;
    if (player_object_overlap((Player *)&pl, &it)) {
        players[0].energy -= rain_rate;
        sound_play(s->x, s->y, SOUND_DROP, 0x20, 0);
        particle_spawn_5(s->x, s->y, 0);
        particle_spawn_5(s->x, s->y, 0);
        particle_spawn_3(s->x, s->y);
        particle_spawn_3(s->x, s->y);
        particle_spawn_3(s->x, s->y);
        return -1;
    }
    return 0;
}

/* 0x416360: spawn a type-9 particle: a < 0 upward and fast, else downward with a random frame */
void particle_spawn_9(int x, int y, int a)
{
    int idx = slots_advance();
    Slot *s;

    if (idx >= 512)
        return;
    s = &slots[idx];
    s->x = x;
    s->y = y;
    s->draws = 1;
    s->used = PARTICLE_BURST;
    s->field_15 = 0;
    s->field_17 = 0;
    if (a < 0) {
        s->vy = -(rnd() & 0x7fff) * 4;
        s->vx = (rnd() & 0x7fff) * 4 - 0xfffc;
    } else {
        s->vy = (rnd() & 0x7fff) * 4;
        s->vx = (rnd() & 0x7fff) - 0x3fff;
        s->field_17 = rnd() & 7;
    }
}

/* 0x4178a0: draw the particles, seen from player n */
void particles_draw(int n)
{
    int i, x, y;
    Player *p = &players[n];
    unsigned char *q;

    slots_drawn = 1;
    for (i = 0; i < 512; i++) {
        Slot *s = &slots[i];
        int kind;

        if (slots[i].used == 0)
            continue;
        kind = s->used;
        x = (s->x - p->view_x) / 65536;
        y = (s->y - p->view_y) / 65536;
        if (kind >= PARTICLE_TILE) {
            if (x >= -64 && y >= -128 && x < screen_width + 48 && y < screen_height + 48) {
                tile_draw_quarter(x, y, s->pad_10, s->field_17);
                s->draws++;
            }
        } else if (kind == PARTICLE_SCORE) {
            if (y >= 0 && x >= -64 && x <= screen_width) {
                text_draw(x, y, &s->field_17, anim_sets[SET_FONT] + 1);
                s->draws++;
            }
        } else if (kind == PARTICLE_SPARK) {
            if (x >= -16 && y >= -16 && x < screen_width + 16 && y < screen_height + 16) {
                frame_draw(x, y, 1, 0, anims[anim_sets[SET_PLAYER] + PIC_SPARK].frames[((unsigned int)(game_ticks + i) >> 2) % kind]);
                s->draws++;
            }
        } else if (kind == PARTICLE_BURST) {
            if (x >= -16 && y >= -16 && x < screen_width + 16 && y < screen_height + 16) {
                frame_draw(x, y, 1, 0, anim_frame_in(anim_sets[SET_BURST], s->field_17));
                s->draws++;
            }
        } else if (kind == PARTICLE_RAIN) {
            int a;

            if (s->field_19) {
                a = anim_sets[SET_DROPS];
                a++;
            } else {
                a = anim_sets[SET_DROPS];
            }
            frame_draw(x, y, 1, 0, anims[a].frames[s->field_17]);
            s->draws++;
        } else if (kind == PARTICLE_BUBBLE) {
            frame_draw(x, y, 1, 0, anims[anim_sets[SET_BUBBLE]].frames[s->field_18]);
            s->draws++;
        } else if ((unsigned int)x < (unsigned int)(screen_width - 4) && (unsigned int)y < (unsigned int)(screen_height - 3)) {
            s->draws++;
            if (screen_bpp == 8)
                q = (unsigned char *)(y * screen_pitch + x + screen_pixels);
            else
                q = (unsigned char *)(y * screen_pitch + screen_pixels + x * 2);
            if (kind == PARTICLE_DEBRIS) {
                if (s->field_15 == 0) {
                    q[0] = ((unsigned char *)&s->field_17)[0];
                } else if (s->field_15 == 1) {
                    q[0] = ((unsigned char *)&s->field_17)[0];
                    if (((unsigned char *)&s->field_17)[1])
                        q[1] = ((unsigned char *)&s->field_17)[1];
                    q += screen_pitch;
                    if (((unsigned char *)&s->field_17)[2])
                        q[0] = ((unsigned char *)&s->field_17)[2];
                    if (((unsigned char *)&s->field_17)[3])
                        q[1] = ((unsigned char *)&s->field_17)[3];
                } else {
                    q[0] = ((unsigned char *)&s->field_17)[0];
                    if (((unsigned char *)&s->field_17)[1])
                        q[1] = ((unsigned char *)&s->field_17)[1];
                    if (((unsigned char *)&s->field_17)[2])
                        q[2] = ((unsigned char *)&s->field_17)[2];
                    q += screen_pitch;
                    if (((unsigned char *)&s->field_17)[3])
                        q[0] = ((unsigned char *)&s->field_17)[3];
                    if (((unsigned char *)&s->field_17)[4])
                        q[1] = ((unsigned char *)&s->field_17)[4];
                    if (((unsigned char *)&s->field_17)[5])
                        q[2] = ((unsigned char *)&s->field_17)[5];
                    q += screen_pitch;
                    if (((unsigned char *)&s->field_17)[6])
                        q[0] = ((unsigned char *)&s->field_17)[6];
                    if (((unsigned char *)&s->field_17)[7])
                        q[1] = ((unsigned char *)&s->field_17)[7];
                    if (((unsigned char *)&s->field_17)[8])
                        q[2] = ((unsigned char *)&s->field_17)[8];
                }
            } else if (kind == PARTICLE_EMBER) {
                int size = s->field_15;
                int color = s->field_17;

                particle_draw_solid(x, y, size, color);
            } else if (kind == PARTICLE_SMOKE) {
                particle_draw_translucent(x, y, s->field_15, 0xee);
            } else if (kind == PARTICLE_DRIP) {
                int dx;
                q[0] = s->field_17;
                dx = rnd() & 1;
                q += rnd() & 1 ? 0 : screen_pitch;
                q[dx] = s->field_17;
            }
        }
    }
}

/* 0x41ad70: tint the box of water object n at (x, y), the part above y or (below set) the part under it
 *
 * differs: 106 rows: y stays in memory in the game, in ebp here */
void water_tint(int x, int y, int n, int below)
{
    int base = screen_pixels;
    int height = screen_height;
    unsigned char *top_lut = trans_lut[event_value_4dac4c];
    unsigned char *lut = trans_lut[event_value_4c5420];
    Object *o;
    unsigned char *row, *q;
    int w, h, right, k, i, phase, a, b, t, v, sx, sw;

    if (below) {
        if (y >= screen_height)
            goto done;
        if (y > 0) {
            screen_height -= y;
            screen_pixels += y * screen_pitch;
            y = 0;
        }
    } else {
        if (y >= screen_height || y <= 0)
            goto done;
        screen_height = y;
    }
    y -= 16;
    if (y >= screen_height)
        goto done;
    o = &objects[n];
    w = o->xspeed;
    h = o->field_68 + 16;
    if (x > screen_width)
        goto done;
    right = x + w;
    if (right + 40 < 0)
        goto done;
    if (!(o->field_60 & 3)) {
        t = (o->yspeed << 16) - o->field_64;
        a = 31 - (t + o->y) / 65536;
        b = w - (t + o->y) / 0xcccc;
    }
    phase = o->field_60;
    for (i = 0; i < 32; i++) {
        v = 39 - i * 40 / 32;
        if (phase < 4)
            water_spans[i].x = x + v;
        else
            water_spans[i].x = x;
        if ((phase & 3) == 1)
            water_spans[i].w = w - v;
        else if ((phase & 3) == 2)
            water_spans[i].w = w;
        else if (i <= a)
            water_spans[i].w = b;
        else
            water_spans[i].w = w - v;
    }
    k = 0;
    if (y + h >= screen_height)
        h = screen_height - y;
    row = (unsigned char *)screen_pixels;
    if (y < 0)
        k = -y;
    else
        row += y * screen_pitch;
    for (; k < h; k++) {
        if (k < 32) {
            sx = water_spans[k].x;
            sw = water_spans[k].w;
            if (sx >= screen_width || sx + sw <= 0)
                continue;
            if (sx < 0) {
                sw += sx;
                sx = 0;
            }
            if (sx + sw > screen_width)
                sw = screen_width - sx;
            q = row + sx;
            do {
                *q = top_lut[*q];
                q++;
            } while (--sw);
            row += screen_pitch;
        } else {
            sx = x;
            sw = w;
            if (sx >= screen_width || right <= 0)
                break;
            if (sx < 0) {
                sw = right;
                sx = 0;
            }
            if (sx + sw > screen_width)
                sw = screen_width - sx;
            q = row + sx;
            do {
                *q = lut[*q];
                q++;
            } while (--sw);
            row += screen_pitch;
        }
    }
    done:
    screen_pixels = base;
    screen_height = height;
}

/* 0x416fa0: move all particle slots one tick; what each kind does is in the branches */
void particles_update(void)
{
    int i, hit;
    Slot *s;

    for (i = 0; i < 512; i++) {
        s = &slots[i];
        if (slots[i].used == 0)
            continue;
        if (!s->draws && slots_drawn) {
            slot_free(i);
            continue;
        }
        if (s->used == PARTICLE_DEBRIS) {
            if (s->vx > 0x100)
                s->vx -= 0x100;
            else if (s->vx < -0x100)
                s->vx += 0x100;
            else
                s->vx = 0;
            s->x += s->vx;
            if (mask_solid_at(s->x, s->y)) {
                s->x -= s->vx;
                s->vx = -(s->vx * 7) / 8;
            }
            s->y += s->vy;
            if (s->y > cur_level.snd_far_y)
                s->vy += cur_level.field_00 / 8;
            else
                s->vy += cur_level.field_00 / 2;
            if (mask_solid_at(s->x, s->y)) {
                s->vy = -(s->vy / 2);
                if ((s->vy > 0 ? s->vy : -s->vy) < 0x4000)
                    slot_free(i);
                else
                    s->y += s->vy;
            }
        } else if (s->used == PARTICLE_EMBER) {
            if (!(rnd() & 7)) {
                s->field_17++;
                if (!(rnd() & 7))
                    particle_spawn_kind(s->x, s->y - 0x10000, PARTICLE_SMOKE);
            }
            if (s->field_17 > 0x2f) {
                slot_free(i);
                continue;
            }
            if (s->y > cur_level.snd_far_y)
                s->vy += cur_level.field_00 / 32;
            else
                s->vy += cur_level.field_00 / 8;
            s->y += s->vy;
            if (mask_solid_at(s->x, s->y)) {
                s->y -= s->vy;
                s->vy = -(s->vy / 2);
            }
        } else if (s->used == PARTICLE_SMOKE) {
            s->y += -(rnd() & 0x7fff) * 2;
            s->x += sine[rnd() & 0x3ff];
            if (!(rnd() & 0xf))
                s->field_17--;
            if (s->field_17 < 0x40)
                slot_free(i);
        } else if (s->used == PARTICLE_DRIP) {
            if (!(rnd() & 7))
                s->field_17++;
            if (s->field_17 > 0x27) {
                slot_free(i);
                continue;
            }
            if (s->y > cur_level.snd_far_y)
                s->vy += cur_level.field_00 / 16;
            else
                s->vy += cur_level.field_00 / 4;
            s->y += s->vy;
        } else if (s->used == PARTICLE_BURST) {
            if (!(rnd() & 3))
                s->field_17++;
            if (s->field_17 > 10) {
                slot_free(i);
                continue;
            }
            s->vy += 0x1000;
            s->y += s->vy;
            s->x += s->vx;
        } else if (s->used == PARTICLE_SPARK) {
            s->vy += 0x1000;
            s->y += s->vy;
            s->x += s->vx;
        } else if (s->used == PARTICLE_SCORE) {
            s->y += s->vy;
            s->x += s->vx;
            s->vy += s->vy / 16;
            s->vx += s->vx / 16;
        } else if (s->used == PARTICLE_BUBBLE) {
            if (s->field_18 >= 8) {
                if (!((i ^ game_ticks) & 7))
                    s->field_18++;
                if (slots[i].field_18 > 11)
                    slot_free(i);
            } else {
                Object *o;

                s->y += s->vy;
                s->x += s->vx;
                o = &objects[(unsigned short)water_ids[s->field_17]];
                s->field_18 = (((unsigned int)game_ticks >> 2) + i) & 7;
                if (s->y < o->y + 0xa0000 || s->x < o->x + 0x80000 || s->x > ((o->xspeed - 8) << 16) + o->x)
                    s->field_18 = 8;
            }
        } else if (s->used == PARTICLE_RAIN) {
            if (!s->field_18) {
                s->x += s->vx;
                s->y += s->vy;
                s->vx += (rnd() & 0x3ff) - 0x1ff;
                if (s->field_19)
                    s->vy += (rnd() & 0x3ff) + 0x1000;
                else
                    s->vy += (rnd() & 0x3ff) - 0x1ff;
                s->field_17 = ((unsigned int)game_ticks >> 2) & 1;
                if (mask_solid_at(s->x, s->y)) {
                    sound_play(s->x, s->y, SOUND_RAINDROP, 10, 0);
                    s->field_18 = 1;
                    s->vx = 0;
                    s->vy = 0;
                    s->pad_10 = 0;
                } else {
                    hit = particle_hit_test(s);
                    if (hit < 0) {
                        slot_free(i);
                    } else if (hit > 0) {
                        sound_play(s->x, s->y, SOUND_RAINDROP, 10, 0);
                        s->field_18 = 1;
                        s->pad_10 = hit;
                        s->vx = s->x - objects[hit].x;
                        s->vy = s->y - objects[hit].y;
                    }
                }
            } else {
                s->field_18++;
                if (s->pad_10) {
                    hit = s->pad_10;
                    s->x = objects[hit].x + s->vx;
                    s->y = objects[hit].y + s->vy;
                }
                if (!(s->field_18 & 7)) {
                    if (s->field_17 < 4)
                        slots[i].field_17++;
                    else
                        slot_free(i);
                }
            }
        } else if (s->used >= PARTICLE_TILE) {
            int gravity;

            s->y += s->vy;
            s->x += s->vx;
            gravity = cur_level.field_00;
            if (s->y > cur_level.snd_far_y)
                s->vy += gravity / 8;
            else
                s->vy += gravity / 2;
        }
        s->draws = 0;
    }
    slots_drawn = 0;
}

/* 0x40e3d0 */
void sprite_queue_clear(void)
{
    sprite_queue_count = 0;
    memset(layer_has_sprites, 0, sizeof(layer_has_sprites));
}
