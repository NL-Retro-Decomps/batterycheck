/* objects.c: Objects: creation, update, drawing.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "particles.h"
#include "input.h"
#include "netnode.h"
#include "files.h"
#include "anims.h"
#include "menu.h"
#include "display.h"
#include "objects.h"
#include "heap.h"
#include "dialogs.h"
#include "player.h"
#include "stubs.h"
#include "sound.h"
#include "masks.h"
#include "layers.h"
#include "events.h"
#include "startup.h"
#include "screen.h"
#include "window.h"
#include "behaviours.h"
#include "level.h"
#include "helpers.h"

/* 0x408360: is (x, y) within 640 x 480 pixels of player 0 (16.16)? */
int near_player(int x, int y)
{
    int px;
    int py;

    px = players[0].x;
    py = players[0].y;
    if (x >= px - 640 * 65536 && x <= px + 640 * 65536 &&
        y >= py - 480 * 65536 && y <= py + 480 * 65536)
        return 1;
    return 0;
}

/* 0x408da0: player 0 if it is closer to the object than sqrt(range) pixels,
 * else -1; the squared distance stays in nearest_dist */
int object_nearest_player(int obj, int range)
{
    int best;
    int dx;
    int dy;
    int d;

    nearest_dist = range;
    best = -1;
    dx = (players[0].x - objects[obj].x) / 65536;
    d = dx * dx;
    if (d < range) {
        dy = (players[0].y - objects[obj].y) / 65536;
        d += dy * dy;
        if (d < range) {
            nearest_dist = d;
            best = 0;
        }
    }
    return best;
}

/* 0x416850: break object n's picture up into flying pixels; kind 0 slow, 1 falling drops, 2 fast */
void object_shatter(int n, int kind)
{
    Object *o = &objects[n];
    Frame *f = &sprite_frames[o->frame];
    int i;
    int m;
    int y;
    unsigned char *q;
    int tries;
    int w;
    int size;
    Slot *s;
    int x;
    int left;
    int pos;
    unsigned char c;
    unsigned char *p;
    int col;
    unsigned char *buf;

    if (!f->data)
        return;
    w = f->width;
    size = f->height * w;
    buf = pool_begin(0, size + 0x400);
    picture_unpack(f->data, buf);
    if (o->direction > 0)
        x = (f->pad_08 << 16) + o->x;
    else
        x = o->x - (f->pad_08 + f->width) * 65536;
    y = (f->hotspot_y << 16) + o->y;
    left = size >> 2;
    do {
        i = slots_advance();
        if (i >= 512)
            return;
        tries = 0;
        do {
            pos = rand() % size;
            c = buf[pos];
            if (++tries > 16)
                return;
        } while (!c);
        p = buf + pos;
        col = pos % w;
        *p = 0;
        if (o->direction < 0)
            col = w - col;
        s = &slots[i];
        s->x = (col << 16) + x;
        s->y = ((pos / w) << 16) + y;
        if (kind == 0) {
            s->vx = ((rnd() & 0x7fff) - 0x3fff) * 4;
            s->vy = (-0x4000 - (rnd() & 0x7fff)) * 4;
            s->used = PARTICLE_DEBRIS;
        } else if (kind == 1) {
            s->vy = rnd() & 0x7fff;
            s->used = PARTICLE_EMBER;
            s->field_15 = rnd() & 3;
            s->field_17 = 0x28;
            m = rnd() & 7;
            if ((unsigned char)m == kind)
                particle_spawn_kind(s->x, s->y - 0x10000, PARTICLE_SMOKE);
        } else if (kind == 2) {
            s->vx = ((rnd() & 0x7fff) - 0x3fff) * 8;
            s->vy = (-0x4000 - (rnd() & 0x7fff)) * 8;
            s->used = PARTICLE_DEBRIS;
            s->field_15 = rnd() & 3;
        }
        s->draws = 1;
        if (kind != 1) {
            s->field_15 = rnd() & 3;
            if (s->field_15 == 0) {
                s->field_17 = c;
            } else if (s->field_15 == 1) {
                s->field_17 = c;
                s->field_18 = p[1];
                s->field_19 = p[w];
                s->pad_1a[0] = p[w + 1];
            } else {
                m = rnd() & 0x1ff;
                q = &buf[pos];
                s->field_17 = c;
                if ((m & 2) == 2)
                    s->field_18 = q[1];
                if ((m & 4) == 4)
                    s->field_19 = q[2];
                q += w;
                if ((m & 8) == 8)
                    s->pad_1a[0] = q[0];
                if ((m & 0x10) == 0x10)
                    s->pad_1a[1] = q[1];
                if ((m & 0x20) == 0x20)
                    s->pad_1a[2] = q[2];
                q += w;
                if ((m & 0x40) == 0x40)
                    s->pad_1a[3] = q[0];
                if ((m & 0x80) == 0x80)
                    s->pad_1a[4] = q[1];
                if ((m & 0x100) == 0x100)
                    s->pad_1a[5] = q[2];
            }
        }
    } while (--left > 0);
}

/* 0x4097c0: free object n */
void object_free(int n)
{
    if (n < object_first_free)
        object_first_free = n;
    objects[n].behavior = 0;
}

/* 0x404fc0 */
void object_free_404fc0(int n)
{
    object_free(n);
}

/* 0x401da0: the obj_water object whose box holds (x, y), else 0 */
int object_box_at(int x, int y)
{
    int i;
    Object *o;

    o = &objects[1];
    for (i = 1; i < object_count; i++, o++)
        if (o->behavior == obj_water && o->field_6c > 0
            && x > o->x && x < o->x + (o->xspeed << 16)
            && y > o->y && y < o->y + (o->field_68 << 16))
            return i;
    return 0;
}

/* 0x4096e0: a new object from event's template at (x, y); its index, 0 when full.
 * The search starts at object_first_free, then wraps to 1. */
int object_create(int x, int y, int event, int creator)
{
    int i;
    Object *o;

    if (object_first_free < object_max) {
        i = object_first_free;
        if (objects[i].behavior) {
            for (; i < object_max; i++)
                if (!objects[i].behavior) {
                    object_first_free = i + 1;
                    goto found;
                }
        } else {
            object_first_free++;
        }
    } else
        i = object_max;
    if (i >= object_max) {
        for (i = 1; i < object_max; i++)
            if (!objects[i].behavior) {
                object_first_free = i + 1;
                goto found;
            }
        return 0;
    }
found:
    o = &objects[i];
    *o = event_info[event];
    o->x = x;
    o->x0 = x;
    o->y = y;
    o->y0 = y;
    o->creator = creator;
    if (i >= object_count)
        object_count = i + 1;
    return i;
}

/* 0x409650: once a tick: recount, then run every object */
void objects_update(void)
{
    int i;

    object_count = 0;
    for (i = 1; i < object_max; i++)
        if (objects[i].behavior)
            object_count = i;
    object_count++;
    for (i = 1; i < object_count; i++)
        if (objects[i].behavior) {
            object_pre_update(i);
            if (objects[i].behavior)
                objects[i].behavior(i);
        }
}

/* 0x408c60: find nearest active object matching event (and optional state >= 0) */
int object_find_nearest(int x, int y, int max_dist_sq, int event_id, int state)
{
    int best_dist = max_dist_sq;
    int best = -1;
    int i;

    if (state >= 0) {
        for (i = 1; i < object_count; i++) {
            if (objects[i].event == event_id && objects[i].behavior && objects[i].state == state) {
                int dx = (x - objects[i].x) / 65536;
                int dy = (y - objects[i].y) / 65536;
                int d = dx * dx + dy * dy;
                if (d < best_dist) {
                    best_dist = d;
                    best = i;
                }
            }
        }
    } else {
        for (i = 1; i < object_count; i++) {
            if (objects[i].event == event_id && objects[i].behavior) {
                int dx = (x - objects[i].x) / 65536;
                int dy = (y - objects[i].y) / 65536;
                int d = dx * dx + dy * dy;
                if (d < best_dist) {
                    best_dist = d;
                    best = i;
                }
            }
        }
    }
    return best;
}

/* 0x407670: allocate objects array, compute level bounds, preload needed anim sets */
void objects_init(void)
{
    int x, y, total;
    int lw, lh;
    int i;

    object_cap_4b00e4 = 512;
    objects = (Object *)pool_alloc(0, 0x10000);
    memset(objects, 0, object_cap_4b00e4 * sizeof(Object));
    cur_level.field_00 = 0x2000;
    dword_4b00e8 = 1;
    object_count = 1;
    lw = layer3_w;
    cur_level.px_w = (lw << 5) - 1;
    lh = layer3_h;
    cur_level.px_h = (lh << 5) - 1;
    cur_level.map_w = lw - 1;
    cur_level.map_h = lh - 1;
    cur_level.fx_w = (lw << 21) - 0x10000;
    cur_level.fx_h = (lh << 21) - 0x10000;
    anim_set_load_all(9, 0);
    anim_set_load_all(0xd, 0);
    anim_set_load_all(0x10, 0);
    anim_set_load_all(5, 0);
    anim_set_load_all(0x17, 0);
    if (byte_44c618)
        anim_set_load_all(0x14, 0);
    total = 0;
    for (y = 0; y <= cur_level.map_h; y++) {
        for (x = 0; x <= cur_level.map_w; x++) {
            unsigned int raw = event_map_rows[y][x];
            if ((unsigned char)raw)
                total++;
            if ((unsigned char)raw > 0x1f && (unsigned char)raw < 0x50 && event_info[(unsigned char)raw].behavior) {
                if ((unsigned char)raw == 0x42 || (unsigned char)raw == 0x38 || (unsigned char)raw == 0x44)
                    log_printf("BAAS found at %i,%i", x, y);
                if (!anim_sets[event_info[(unsigned char)raw].anim_set])
                    anim_set_load_all(event_info[(unsigned char)raw].anim_set, 0);
            }
        }
    }
    log_printf("Total objects in level %i", total);
    idle();
    boss_present = 0;
    pool_trim(0);
    event_info_setup();
    for (i = 0; i < 80; i++) {
        event_info[i].event = (unsigned char)i;
        event_info[i].frame = anims[event_info[i].anim].frames[0];
    }
}

/* 0x408e10: award object's point value to player and spawn score popup */
void object_award_points(int player_id, int obj_idx)
{
    if (player_id < 0x8000 || player_id > 0x8001)
        return;
    if (obj_idx >= object_max)
        return;
    if (objects[obj_idx].points <= 0)
        return;
    if (game_mode == 2 || game_mode == 3 || game_mode == 4)
        return;
    players[player_id - 0x8000].score += objects[obj_idx].points;
    particle_spawn_score(objects[obj_idx].x, objects[obj_idx].y, objects[obj_idx].points);
    objects[obj_idx].points = 0;
}

/* 0x408eb0: apply bullet/hazard damage to object n, with deflection, score, and death */
void object_damage(int n, int attacker, int bullet)
{
    Player *p;
    Object *b;
    Object *o;
    int dmg;
    int deflect = 0;
    int killed = 0;

    if (attacker >= 0x8000)
        p = &players[attacker - 0x8000];
    else
        p = 0;

    if (bullet > 0) {
        b = &objects[bullet];
        dmg = *(int *)&b->pad_48[0x4c - 0x48];
    } else {
        if (bullet < -0x4000)
            dmg = -0x4000 - bullet;
        else
            dmg = -bullet;
        b = &objects[0];
        memset(b, 0, sizeof(Object));
    }

    o = &objects[n];
    if (o->state == STATE_KILL)
        return;

    if ((o->hit_mode & HIT_RICOCHET) == HIT_RICOCHET) {
        if ((b->field_50 & 6) == 0) {
            deflect = 1;
            if (b->xspeed == 0 || (unsigned int)b->yspeed > 7) {
                int vx = b->vx;
                int vy;
                int i;
                b->x -= vx;
                b->vx = -vx;
                b->accel = -b->accel;
                b->direction = -b->direction;
                vy = (((rnd() & 0x7fff) - 0x3fff) << 4) - b->vy;
                b->vy = vy;
                if (vy < -0x80000)
                    b->vy = -0x80000;
                else if (b->vy > 0x80000)
                    b->vy = 0x80000;
                for (i = 0; i < ((rnd() & 7) + 8); i++)
                    particle_spawn_5(b->x, b->y, -b->direction);
                b->yspeed = 0;
                b->xspeed++;
            }
        } else if ((b->field_50 & 4) == 0 && bullet > 0) {
            object_free(bullet);
        }
    }

    {
        unsigned char mode = o->hit_mode & HIT_MASK;
        if (mode == HIT_IGNORE)
            return;
        if (mode == HIT_STOP) {
            b->state = STATE_EXPLODE;
            return;
        }
        if (o->health > 0 && mode != HIT_DETECT) {
            o->hit_flash = 5;
            o->health -= (char)dmg;
            if (o->health <= 0) {
                o->health = 0;
                o->state = STATE_KILL;
                killed = 1;
                object_award_points(attacker, n);
            }
        }
        if (b->field_68 == 8)
            deflect = 1;
        if ((o->kind & 0xf) == KIND_SPECIAL) {
            switch (o->event) {
            case EVENT_HEAD:
                p->lives++;
                break;
            case EVENT_FULL_BATTERY:
                p->full_batteries++;
                break;
            case EVENT_SUPER_BATTERY:
                p->super_batteries++;
                break;
            }
        }
        if (killed) {
            object_award_points(attacker, n);
            if (killed <= 1) {
                if (attacker > 0)
                    ((void (*)(int, int, int))nothing_401560)(attacker, n, 10);
            }
            if (killed >= 1) {
                if ((b->field_50 & 2) == 0)
                    object_shatter(n, 0);
                else
                    object_shatter(n, 1);
            }
        }
        if (!deflect && bullet > 0)
            b->state = STATE_EXPLODE;
    }
}

/* 0x407870: collide bullet n with every object: damage it, freeze it (freeze) or push a loose item */
void bullet_collide(int n)
{
    int i = 1;
    Object *b = &objects[n];

    for (; i < object_count; i++) {
        Object *o = &objects[i];
        if (o->behavior) {
            unsigned char k = o->kind & 0xf;
            if (k == KIND_ENEMY || k == KIND_SPECIAL) {
                int hit = player_object_overlap((Player *)&objects[n], o);
                if (hit) {
                    if (b->freeze && (objects[i].hit_mode & HIT_NO_FREEZE) != HIT_NO_FREEZE) {
                        if (o->freeze != -1)
                            o->freeze = b->freeze;
                        if (o->state != STATE_FREEZE)
                            o->prev_state = o->state;
                        o->state = STATE_FREEZE;
                        b->state = STATE_EXPLODE;
                    } else {
                        object_damage(i, b->creator, n);
                    }
                    return;
                }
            } else if (k == KIND_PICKUP) {
                if (player_object_overlap((Player *)&objects[n], o) && o->vx == 0 && o->vy == 0) {
                    o->vx = b->vx / 2;
                    o->vy = b->vy / 2;
                    o->direction = b->direction;
                }
            }
        }
    }
}

/* 0x402940: destroy every obj_sucker_orange and obj_sucker_red in the 32 x 36 pixel box 64 pixels under object n */
void objects_destroy_below(int n)
{
    Object *b = &objects[n];
    Object *o = &objects[1];
    int i;

    for (i = 1; i < object_count; i++, o++) {
        if (o->behavior == obj_sucker_orange || o->behavior == obj_sucker_red) {
            if (o->y > b->y + 0x400000 && o->y < b->y + 0x640000 && o->x > b->x - 0x100000 && o->x < b->x + 0x100000) {
                sound_play(o->x, o->y, SOUND_SHATTER, 0x64, 0);
                object_shatter(i, 2);
                object_free(i);
            }
        }
    }
}

/* 0x4095a0: before an object's behaviour: bullets (class 1) hit things, others touch the player and ride belts (event 0xa) */
void object_pre_update(int n)
{
    int k = num_in(n);
    Object *o = &objects[k];

    if ((o->kind & 0xf) == KIND_BULLET) {
        if (o->state != STATE_START && o->state != STATE_EXPLODE)
            bullet_collide(k);
    } else {
        player_check_touch(k);
        if (event_get(o->x / 0x200000, o->y / 0x200000 + 1) == EVENT_BELT)
            o->x += event_param(o->x / 0x200000, o->y / 0x200000, 0, -8) << 16;
    }
}

/* 0x4083b0: drop object n onto the ground under it, from 15 pixels above its place */
void object_drop_to_ground(int n)
{
    Object *o = &objects[n];
    int frame, x, h;
    Frame *f;

    frame = anims[o->anim].frames[0];
    o->frame = frame;
    o->y -= 0xf0000;
    x = sprite_frames[o->frame].pad_08 + (sprite_frames[o->frame].width / 2);
    x <<= 16;
    x += o->x;
    h = sprite_frames[o->frame].hotspot_y - sprite_frames[o->frame].ground_y;
    h <<= 16;
    while (o->y < cur_level.fx_h && !mask_solid_at(x, o->y + h))
        o->y += 0x10000;
}

/* 0x40b6b0: object n is a platform w pixels wide, h above its place: player 0 stands on it (standing_on) or steps off */
void object_platform(int n, int w, int h, int a)
{
    Object *o = &objects[n];
    int dx, dy;

    if (players[0].in_tube == 0) {
        dx = (players[0].x - o->x) / 65536;
        dy = (players[0].y - o->y) / 65536;
        if (players[0].standing_on == n) {
            if (dx > -(w / 2) && dx < w / 2 && dy > -4 - h && dy < 0) {
                players[0].stand_dy = -h << 16;
                players[0].belt_speed = 0;
                players[0].platform_vy = 0;
            } else {
                players[0].standing_on = 0;
                players[0].platform_kind = 0;
                players[0].belt_speed = 0;
                players[0].platform_vy = 0;
            }
        } else if (dx > -(w / 2) && dx < w / 2 && dy > -4 - h && dy < 4 - h && players[0].yspeed > o->vy - 0x10000) {
            players[0].stand_dy = -h << 16;
            players[0].stand_dx = players[0].x - o->x;
            players[0].platform_kind = a;
            players[0].standing_on = n;
            players[0].belt_speed = 0;
            players[0].platform_vy = 0;
        }
    }
}

/* 0x40dec0: queue object n's frame for drawing on layer 3 when it is on the screen */
void object_draw(int n)
{
    Object *o;
    Frame *f;
    int sx, sy;
    long w, h;
    int frame;

    if (cur_level.skip_frame)
        return;
    o = &objects[n];
    frame = o->frame;
    if (frame <= 0 || frame >= 5000)
        return;
    f = &sprite_frames[frame];
    if (!f->data)
        return;
    h = f->height;
    w = f->width;
    layer_has_sprites[3] = 1;
    sx = o->x / 65536 - players[0].view_x / 65536;
    sy = f->hotspot_y + (o->y / 65536 - players[0].view_y / 65536);
    if (o->direction < 0) {
        sx -= f->pad_08;
        if (sx - w >= screen_width || sy >= screen_height || sx <= 0 || (int)(h + sy) < 0)
            return;
    } else {
        sx += f->pad_08;
        if (sx >= screen_width || sy >= screen_height || (int)(w + sx) < 0 || (int)(h + sy) < 0)
            return;
    }
    if (sprite_queue_count < 256) {
        DrawEnt *e = &draw_ents[sprite_queue_count++];
        e->x = sx;
        e->y = sy;
        e->layer = 3;
        e->angle = o->direction;
        e->frame = frame;
        e->field_0f = 0;
        if (o->hit_flash) {
            e->param = 15;
            e->mode = 5;
        } else if (((unsigned char *)f->data)[1] & 0x80) {
            e->mode = 1;
        } else {
            e->mode = 0;
        }
    }
}

/* 0x40b800: make object n solid for player 0 in the box at x, y of w by h pixels: stop at its sides (kind 1), stand on top */
void object_make_solid(int n, int x, int y, int w, int h, int kind)
{
    Object *o = &objects[n];
    Player *p = &players[0];
    int where = 0;
    int left, right, top, bottom;

    if (p->in_tube || p->crushed_by)
        return;
    left = x - 20*65536;
    top = y - 44*65536;
    right = x + ((w + 20) << 16);
    bottom = y + ((h + 16) << 16);
    if (p->y > bottom && p->y < bottom + 32*65536 && p->x > left && p->x < right && p->yspeed < 0) {
        p->yspeed = 0;
        p->head_object = n;
    } else if (p->head_object == n) {
        p->head_object = 0;
    }
    if (kind == 1 && p->y > top && p->y < bottom) {
        if (p->xspeed >= 0 && p->x <= left && players[0].x + players[0].xspeed >= left - 0x8000) {
            p->x = left - 0x8000;
            if (p->accel > 0)
                p->accel = 0;
            p->xspeed = 0;
            where = 1;
        } else if (p->xspeed <= 0 && p->x >= right && players[0].x + players[0].xspeed <= right + 0x8000) {
            p->x = right + 0x8000;
            if (p->accel < 0)
                p->accel = 0;
            p->xspeed = 0;
            where = 1;
        }
    }
    if (!where) {
        if (o->behavior != obj_stamper_long && o->behavior != obj_stamper) {
            if (p->y >= top - 4*65536 && p->x > left + 0x8000 && p->x < right - 0x8000 && p->y < bottom && p->yspeed >= 0)
                where = 2;
        } else if (o->vy > 0 && p->x > left + 16*65536 && p->x < right - 16*65536 && p->y > top + 32*65536 && p->y < bottom + 64*65536) {
            where = 1;
            if (p->crushed_by != n)
                sound_play(0, 0, SOUND_CRUSHED, 0, 0);
            p->crushed_by = n;
        } else if (p->y >= top - 4*65536 && p->x > left + 0x8000 && p->x < right - 0x8000 && p->y < top + 62*65536) {
            where = 2;
        }
    }
    if (where == 0) {
        if (p->standing_on == n) {
            if (o->behavior == obj_conveyor && p->belt_speed) {
                p->belt_jump_ticks = 35;
                p->xspeed += p->belt_speed / 2;
            }
            p->standing_on = 0;
            p->platform_kind = 0;
            p->belt_speed = 0;
            p->platform_vy = 0;
            p->side_object = 0;
        }
        if (p->side_object == n)
            p->side_object = 0;
    } else if (where == 1) {
        p->side_object = n;
        p->standing_on = 0;
        p->platform_kind = 0;
        p->belt_speed = 0;
        p->platform_vy = 0;
        p->xspeed = 0;
        if (p->side_hit_ticks < 60)
            p->side_hit_ticks = 60;
        if (p->crushed_by == 0)
            player_anim_set(p, 0, ANIM_REST | ANIM_KEEP_FRAME);
    } else {
        p->stand_dy = top - o->y;
        if (p->standing_on != n)
            p->stand_dx = p->x - o->x;
        p->standing_on = n;
        p->platform_kind = kind;
        p->belt_speed = 0;
        p->platform_vy = 0;
        p->side_object = 0;
    }
}
