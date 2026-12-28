/* behaviours.c: Object behaviours (one per event id).
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "behaviours.h"
#include "masks.h"
#include "menu.h"
#include "particles.h"
#include "layers.h"
#include "level.h"
#include "screen.h"
#include "objects.h"
#include "input.h"
#include "netnode.h"
#include "player.h"
#include "startup.h"
#include "heap.h"
#include "display.h"
#include "files.h"
#include "stubs.h"
#include "events.h"
#include "dialogs.h"
#include "anims.h"
#include "sound.h"
#include "window.h"
#include "helpers.h"

/* 0x405310 (event 48): a column keyed to charge_levels[field_50]; while the
 * flag is set, looping sound 0x42 whose rate ramps with the flag value; player
 * 0 inside the column: 0x409880(p, 0x3b, 0), the player held, sound 0x1b.
 * STRONGLY SUPPORTED: the game works out y, the point of the column nearest to
 * the player, but gives the sound o->y: y is never used. VC5 leaves one load and one store of
 * it, which is what showed that it was there. */
void obj_suction_tube(int n)
{
    Object *o;
    int x;
    int y;
    int v;
    int freq;
    int d;

    o = &objects[n];
    if (o->state) {
        if (o->state == 0x1c) {
            if (players[0].state != 0x3a) {
                o->anim = anim_sets[0x19];
                o->frame = anims[o->anim].frames[0];
                sprite_draw(o->x + 16*65536, o->y + ((32 - o->xspeed) << 16), 3, 0, 0, 0, o->frame);
            }
            if (players[0].state != 0x3b) {
                o->anim = anim_sets[0x19] + 1;
                o->frame = anims[o->anim].frames[0];
                sprite_draw(o->x + 16*65536, o->y - 5*65536, 3, 0, 0, 0, o->frame);
            }
        }
    } else {
        x = o->x / 0x200000;
        y = o->y / 0x200000;
        o->x -= 15*65536;
        o->y += 15*65536;
        d = event_difficulty(x, y);
        d += event_param(x, y, 0, 6);
        o->field_50 = d;
        o->xspeed = (event_param(x, y, 6, 4) + 2) * 32;
        o->yspeed = event_param(x, y, 10, 4) * 70;
        o->field_5c = event_param(x, y, 14, 4) + 4;
        o->state = 0x1c;
    }
    v = charge_levels[o->field_50];
    if (v != 0 && music_on) {
        if (v < 32)
            freq = v * 22050 / 32;
        else if (v > 0xdf)
            freq = (255 - v) * 22050 / 32;
        else
            freq = 22050;
        y = players[0].y;
        if (y > o->y)
            y = o->y;
        else if (y < o->y - (o->xspeed << 16))
            y = o->y - (o->xspeed << 16);
        o->sound_channel = sound_loop(o->x, o->y, 0x42, 100, freq, o->sound_channel);
    }
    if (players[0].x > o->x + 21*65536 && players[0].x < o->x + 43*65536
        && players[0].y > o->y - (o->xspeed << 16) && players[0].y < o->y + 64*65536
        && charge_levels[o->field_50] > 0 && players[0].y > o->y - 32*65536
        && players[0].in_tube != n) {
        player_anim_set(&players[0], 0x3b, 0);
        players[0].in_tube = n;
        players[0].platform_vy = 0;
        players[0].belt_speed = 0;
        players[0].xspeed = 0;
        players[0].yspeed = 0;
        sound_play(0, 0, 0x1b, 0, 0);
    }
}

/* 0x403fd0 (event 42): drawn in layers with random flicker; player 0 close
 * by, with in_tube and grabbed_by clear: energy below 6650 stops the
 * player, plays sound 0x1e when players[0].station is not n, sets the
 * station and calls 0x409880(p, 7, 0) every frame; energy 6650 and
 * above is set to 7000. */
void obj_charging_gate(int n)
{
    Object *o;
    int a;

    o = &objects[n];
    if (o->state == 0) {
        o->direction = event_param(o->x / 0x200000, o->y / 0x200000, 0, 1) * 2 - 1;
        o->anim = anim_sets[0x13];
        o->anim_frame = 0;
        o->state = 0x1c;
        o->y += 22*65536;
    }
    o->counter++;
    a = anim_sets[0x13];
    sprite_draw(o->x, o->y, 3, o->direction, 0, 0, anims[a].frames[0]);
    if (rnd() & 1)
        sprite_draw(o->x, o->y, 3, o->direction, 0, 0, anims[a].frames[(rnd() & 1) + 1]);
    a = anim_sets[0x13];
    sprite_draw(o->x, o->y, 3, o->direction, 9, 0, anims[a].frames[3]);
    sprite_draw(o->x, o->y, 3, o->direction, 9, 0, anims[a].frames[((o->counter / 16) & 3) + 4]);
    sprite_draw(o->x, o->y, 3, o->direction, 9, 0, anims[a].frames[(rnd() & 3) + 8]);
    if (object_nearest_player(n, 0x1000) == 0 && players[0].in_tube == 0
        && players[0].grabbed_by == 0) {
        if (players[0].energy < 0x19fa) {
            players[0].xspeed = 0;
            players[0].yspeed = 0;
            if (players[0].station != n)
                sound_play(o->x, o->y, 0x1e, 0, 0);
            players[0].station = n;
            player_anim_set(&players[0], 7, 0);
        } else
            players[0].energy = 7000;
    }
}

/* 0x405100 (events 37, 41): a pump between two water objects, ids from its
 * tile (6 bits each). Its trigger byte changing flips both waters' fill
 * flag (field_5c); then each tick each water level (field_6c) moves one
 * step towards empty or full (yspeed), with looping sounds 0x39 (pump) and
 * 0x3a (each water still moving), until both are done. */
void obj_pump(int n)
{
    Object *o;
    Object *a;
    Object *b;
    int tx;
    int ty;
    int done_a;
    int done_b;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / 0x200000;
        ty = o->y / 0x200000;
        o->field_50 = event_difficulty(tx, ty) + event_param(tx, ty, 0, 6);
        o->xspeed = event_param(tx, ty, 6, 6);
        o->yspeed = event_param(tx, ty, 12, 6);
        if (o->xspeed == o->yspeed)
            error_dialog("pomp at %i,%i heeft 2x zelfde water id", tx, ty);
        o->state = 0x1c;
        o->field_60 = trigger_counts[o->field_50];
        o->field_64 = 0;
    }
    a = &objects[(unsigned short)water_ids[o->xspeed]];
    b = &objects[(unsigned short)water_ids[o->yspeed]];
    if (trigger_counts[o->field_50] != o->field_60) {
        a->field_5c = !a->field_5c;
        b->field_5c = !b->field_5c;
        o->field_60 = trigger_counts[o->field_50];
        o->field_64 = 0x80;
    }
    if (charge_levels[o->field_50] > 0)
        charge_levels[o->field_50]--;
    if (o->field_64 > 0) {
        done_a = 0;
        done_b = 0;
        if (a->field_5c == 0) {
            if (a->field_6c > 0)
                a->field_6c--;
            else
                done_a = 1;
        } else {
            if (a->field_6c < a->yspeed)
                a->field_6c++;
            else
                done_a = 1;
        }
        if (b->field_5c == 0) {
            if (b->field_6c > 0)
                b->field_6c--;
            else
                done_b = 1;
        } else {
            if (b->field_6c < b->yspeed)
                b->field_6c++;
            else
                done_b = 1;
        }
        if (done_a && done_b)
            o->field_64 = 0;
        else {
            o->field_64 = 1;
            o->sound_channel = sound_loop(o->x, o->y, 0x39, 0x80, 0, o->sound_channel);
        }
        if (!done_a)
            a->sound_channel = sound_loop(a->x, a->y, 0x3a, 0x80, 0, a->sound_channel);
        if (!done_b)
            b->sound_channel = sound_loop(b->x, b->y, 0x3a, 0x80, 0, b->sound_channel);
    }
}

/* 0x406890: event 33, a battery holder. Parameters: id (6 bits, + the
 * difficulty), direction (1 bit). It registers in id_objects[id]. Its
 * level is charge_levels[id], which drops by one every 4 ticks. In its rest
 * state it draws its base (anim set 3), a lamp (anim set 13 + 4 when
 * empty, else + 6, or + 0x3f while object_4c1408 is set), and while
 * charged an animation running faster the higher the level and a bar of
 * frame 24 cut to (256 - level) / 256 of its height. State 0x10 (set from
 * outside) runs 34 ticks of an animation, then fills the level (0xff),
 * steps trigger id and goes to state 8; in state 8 something (anim set 13
 * + 4, 3 or 2) flies from it towards player 0 on a sine arc over 54 ticks,
 * with sound 0x20 at tick 4, then it is back at rest. */
void obj_battery_holder(int n)
{
    extern unsigned int frame_count;    /* 0x4d58e8: one per frame drawn */
    Object *o;
    int tx;
    int ty;
    int v;
    int a;
    int f;
    int t;
    int x;
    int y;
    unsigned int i;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / (32*65536);
        ty = o->y / (32*65536);
        o->field_50 = event_difficulty(tx, ty) + event_param(tx, ty, 0, 6);
        o->direction = event_param(tx, ty, 6, 1) * 2 - 1;
        id_objects[o->field_50] = n;
        charge_levels[o->field_50] = 0;
        o->y += 11*65536;
        o->state = 0x1c;
        o->health = 0;
    }
    if (charge_levels[o->field_50] > 0 && (game_ticks & 3) == 0)
        charge_levels[o->field_50]--;
    v = charge_levels[o->field_50];
    if (o->state == 0x10 && o->counter >= 0x22) {
        charge_levels[o->field_50] = 0xff;
        trigger_counts[o->field_50]++;
        o->state = 8;
    }
    if (o->state != 8 && o->state != 0x10) {
        o->anim = anim_sets[3];
        o->frame = anims[o->anim].frames[0];
        sprite_draw(o->x, o->y, 3, o->direction, 0, 0, o->frame);
        if (v <= 0)
            a = anim_sets[13] + 4;
        else if (object_4c1408)
            a = anim_sets[13] + 0x3f;
        else
            a = anim_sets[13] + 6;
        sprite_draw(o->x - (o->direction << 20), o->y - 31*65536, 3, 0, 0, 0, anims[a].frames[0]);
        if (v > 0 && cur_level.skip_frame == 0) {
            sprite_draw(o->x, o->y, 3, o->direction, 0, 0,
                        anims[o->anim].frames[(unsigned)(game_ticks << 9) / (0x1100 - v * 16) % 6 + 18]);
            f = anims[o->anim].frames[24];
            sprite_draw(o->x, o->y, 3, o->direction, 8, sprite_frames[f].height * (256 - v) / 256, f);
        }
        return;
    }
    if (o->counter < 0) {
        o->anim = anim_sets[3];
        o->frame = anims[o->anim].frames[0];
        sprite_draw(o->x, o->y, 3, o->direction, 0, 0, o->frame);
        sprite_draw(o->x - (o->direction << 20), o->y - 31*65536, 3, 0, 0, 0, anims[anim_sets[13] + 4].frames[0]);
    } else {
        if (o->counter < 0x22) {
            o->anim = anim_sets[3];
            o->frame = anims[o->anim].frames[o->counter / 2];
            sprite_draw(o->x, o->y, 3, o->direction, 0, 0, o->frame);
        } else {
            o->anim = anim_sets[3];
            o->frame = anims[o->anim].frames[0];
            sprite_draw(o->x, o->y, 3, o->direction, 0, 0, o->frame);
            if (object_4c1408)
                a = anim_sets[13] + 0x3f;
            else
                a = anim_sets[13] + 6;
            sprite_draw(o->x - (o->direction << 20), o->y - 31*65536, 3, 0, 0, 0, anim_frame_in(a, 0));
        }
        t = o->counter;
        x = o->x - (o->direction << 20);
        x += (players[0].x - x) * t / 54;
        y = o->y - (sine[((t << 9) / 64) & 0x3ff] + 0x3e00) * 128;
        if (t < 4) {
            a = anim_sets[13] + 4;
            i = 0;
        } else if (t < 16) {
            a = anim_sets[13] + 3;
            i = frame_count % anims[a].count;
        } else {
            a = anim_sets[13] + 2;
            i = (frame_count >> 2) % anims[a].count;
        }
        sprite_draw(x, y, 3, o->direction, 0, 0, anim_frame_in(a, i));
    }
    if (++o->counter == 4)
        sound_play(0, 0, 0x20, 0, 0);
    if (o->counter >= 0x36) {
        o->counter = 0;
        o->state = 0x1c;
    }
}

/* 0x402db0 (event 58): event 40's movement without the platform: rides
 * sideways when its trigger byte changes (sound first, counter-thrust x4),
 * bobs twice as far, a 4-frame animation of anim set 0xf on layer 9. */
void obj_umbrella(int n)
{
    Object *o;
    int tx;
    int ty;
    int x;
    int y0;
    int s;
    int e;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / 0x200000;
        ty = o->y / 0x200000;
        o->field_50 = event_difficulty(tx, ty) + event_param(tx, ty, 0, 6);
        o->xspeed = event_param(tx, ty, 6, 3);
        o->yspeed = event_param(tx, ty, 9, 1) * 2 - 1;
        o->field_5c = event_param(tx, ty, 10, 4) << 16;
        o->xspeed += event_param(tx, ty, 14, 3) * 8;
        o->field_6c = o->y;
        o->field_60 = trigger_counts[o->field_50];
        o->vy = 0;
        o->vx = 0;
        o->state = 0x1c;
        o->field_6c = o->y;
        o->field_70 = 0;
    }
    if (trigger_counts[o->field_50] != o->field_60) {
        o->state = 8;
        o->field_60 = trigger_counts[o->field_50];
        o->accel = o->yspeed << 11;
        o->vx = 0;
        o->field_64 = 0;
    }
    if (o->state == 8) {
        o->sound_channel = sound_loop(o->x, o->y, 0x38, 0x80, abs(o->vx) / 64 + 8000,
                                      o->sound_channel);
        s = sign(o->vx);
        if (s != sign(o->accel))
            o->vx += o->accel * 4;
        else {
            o->field_70 = 0;
            o->vx += o->accel;
        }
        if (o->vx > o->field_5c)
            o->vx = o->field_5c;
        else if (o->vx < -o->field_5c)
            o->vx = -o->field_5c;
        o->x += o->vx;
        if (o->field_70 == 0) {
            if (o->vx < 0)
                x = o->x - 80*65536;
            else
                x = o->x + 80*65536;
            y0 = o->y0;
            e = event_get(x >> 21, y0 >> 21);
            if (e == 0x27 || mask_solid_at(x, y0)) {
                if (o->vx > 0)
                    o->accel = -abs(o->accel);
                else
                    o->accel = abs(o->accel);
                o->field_70 = 1;
                if (++o->field_64 >= o->xspeed) {
                    o->state = 0x1c;
                    o->field_64 = 0;
                }
            }
        }
    } else {
        if (o->field_70 && (s = sign(o->vx)) != sign(o->accel))
            o->vx += o->accel * 16;
        else {
            o->field_70 = 0;
            o->vx = 0;
        }
        o->x += o->vx;
    }
    o->y = o->field_6c + sine[(game_ticks * 8) & 0x3ff] * 8;
    o->anim = anim_sets[0xf];
    o->frame = anims[o->anim].frames[((unsigned)game_ticks >> 2) & 3];
    sprite_draw(o->x, o->y, 3, 0, 9, 0, o->frame);
}

/* 0x4056e0 (event 53): a collection point. Idle (0x1c): animates; when
 * player 0 is within 64 pixels and holds any empty empty_batteries, state 0x10:
 * every 32 ticks takes one, spawns event 0x43 at the player, and every third
 * one event 0x3e; back to idle when none are left. */
void obj_freddy(int n)
{
    Object *o;

    o = &objects[n];
    switch (o->state) {
    case 0x1c:
        o->anim = anim_sets[0xa];
        if ((game_ticks & 7) == 0)
            o->anim_frame++;
        if (o->anim_frame >= anims[o->anim].count)
            o->anim_frame = 0;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        if (players[0].empty_batteries > 0 && object_nearest_player(n, 0x1000) == 0) {
            o->state = 0x10;
            o->field_50 = 0;
        }
        break;
    case 0x10:
        if ((o->counter & 0x1f) == 0) {
            if (players[0].empty_batteries > 0) {
                players[0].empty_batteries--;
                o->field_50++;
            }
            if (players[0].empty_batteries <= 0) {
                players[0].empty_batteries = 0;
                o->state = 0x1c;
            }
            object_create(players[0].x, players[0].y, 0x43, n);
            if (o->field_50 == 3) {
                o->field_50 = 0;
                object_create(players[0].x, players[0].y, 0x3e, 0);
            }
        }
        o->counter++;
        o->anim = anim_sets[0xa] + 1;
        if ((o->counter & 7) == 0)
            o->anim_frame++;
        if (o->anim_frame >= anims[o->anim].count)
            o->anim_frame = 0;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        break;
    case 0:
        o->state = 0x1c;
        o->y = o->y0 - 20*65536;
        break;
    default:
        o->state = 0x1c;
        break;
    }
}

/* 0x405aa0: event 47, a conveyor belt. Parameters: trigger id (+ the
 * difficulty), speed (signed 5 bits), length in middle pieces (4 bits),
 * run time in units of 70 ticks (5 bits). When its trigger byte changes it
 * runs for that time, speeding up over the first 128 ticks and slowing
 * down over the last 128; the speed turns its animation counter and sets
 * the sound's pitch (22050 at full speed, at the listener when player 0
 * stands on it), and player 0 standing on it gets speed << 16 in
 * belt_speed. It is drawn as an end, the middle pieces and the other end
 * (anim set 2 + 0, 1, 2) and is a platform (object_make_solid) as wide as that.
 * Matching: field_5c - t written twice, not kept in a local (36 rows with
 * one: the local takes a register of its own and moves t and speed). */
void obj_conveyor(int n)
{
    Object *o;
    int tx;
    int ty;
    int t;
    int speed;
    int freq;
    int x;
    int y;
    int i;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / (32*65536);
        ty = o->y / (32*65536);
        o->field_50 = event_difficulty(tx, ty) + event_param(tx, ty, 0, 6);
        o->vx = event_param(tx, ty, 6, -5);
        o->xspeed = event_param(tx, ty, 11, 4);
        o->field_5c = event_param(tx, ty, 15, 5) * 70;
        o->state = 0x1c;
        o->field_60 = (o->xspeed + 2) * 64;
        o->y -= 7*65536;
        o->field_64 = trigger_counts[o->field_50];
    }
    if (o->field_64 != trigger_counts[o->field_50]) {
        o->field_64 = trigger_counts[o->field_50];
        o->field_68 = o->field_5c;
    }
    if (o->field_68 > 0) {
        t = --o->field_68;
        if (t < 128) {
            speed = o->vx * t / 128;
            freq = t * 22050 / 128;
        } else if (t > o->field_5c - 128) {
            speed = o->vx * (o->field_5c - t) / 128;
            freq = (o->field_5c - t) * 22050 / 128;
        } else {
            speed = o->vx;
            freq = 22050;
        }
        if (players[0].standing_on == n)
            o->sound_channel = sound_loop(0, 0, 8, 0x40, freq, o->sound_channel);
        else
            o->sound_channel = sound_loop(o->x, o->y, 8, 0x80, freq, o->sound_channel);
        if (speed != 0) {
            o->counter -= speed;
            if (o->counter < 0)
                o->counter += 6300;
        }
    }
    o->anim_frame = o->counter / 7 % 3;
    x = o->x - 15*65536;
    y = o->y - 8*65536;
    o->anim = anim_sets[2];
    o->frame = anims[o->anim].frames[o->anim_frame];
    sprite_draw(x, y, 3, 0, 0, 0, o->frame);
    x += 62*65536;
    for (i = 0; i < o->xspeed; i++) {
        o->anim = anim_sets[2] + 1;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(x, y, 3, 0, 0, 0, o->frame);
        x += 63*65536;
    }
    o->anim = anim_sets[2] + 2;
    o->frame = anims[o->anim].frames[o->anim_frame];
    sprite_draw(x, y, 3, 0, 0, 0, o->frame);
    object_make_solid(n, o->x, o->y, o->field_60 - 16, 14, 1);
    if (players[0].standing_on == n && o->field_68 > 0)
        players[0].belt_speed = speed << 16;
}

/* 0x401f50 (event 51): walks (state 5) while its tile bit (event_param 0,1)
 * is clear, else waits (0x24) until player 0 is near with energy
 * (players[0].energy > 0), wakes (0x13), then walks, lunges (state 6) and
 * grabs the player (0x1d -> 0x20 -> 0x1c), or falls (0x14) / drowns in water
 * (state 3). */
void obj_sucker_orange(int n)
{
    Object *o;
    int ahead;
    int below;

    o = &objects[n];
    switch (o->state) {
    case 0:                                         /* 0x401f82 */
        if (event_param(o->x / 0x200000, o->y / 0x200000, 0, 1) != 0) {
            o->state = 0x24;
            o->anim = (unsigned short)(anim_set_22 + 1);
            o->counter = 0;
            o->y += 8*65536;
            return;
        }
        o->anim_frame = 0;
        o->anim = (unsigned short)(anim_set_22 + 6);
        o->frame = anims[o->anim].frames[0];
        object_drop_to_ground(n);
        o->state = 5;
        o->vy = 0;
        o->direction = 1;
        return;
    case 0x24:                                      /* 0x402011: waiting, before waking up */
        o->counter++;
        if (o->counter > 7) {
            o->counter = 0;
            o->anim_frame++;
            if (o->anim_frame >= anims[o->anim].count)
                o->anim_frame = 0;
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        object_draw(n);
        if (players[0].energy <= 0)
            return;
        if (object_nearest_player(n, 0x10000) != 0)
            return;
        o->anim = (unsigned short)(anim_set_22 + 2);
        o->state = 0x13;
        o->field_50 = 0;
        o->counter = 0;
        return;

    case 0x13:                                      /* 0x4020aa */
        o->counter++;
        if (o->field_50 == 0) {
            if (o->counter > 4) {
                o->counter = 0;
                o->anim_frame++;
                if (o->anim_frame >= anims[o->anim].count) {
                    o->anim_frame = 0;
                    o->anim = (unsigned short)anim_set_22;
                    o->field_50 = 1;
                    o->vy = 0;
                }
            }
        } else {
            o->vy += 0x4000;
            o->y += o->vy;
            if (o->vy > 0x60000)
                o->vy = 0x60000;
            if (mask_solid_at(o->x, o->y + 0x140000) != 0) {
                o->anim = (unsigned short)(anim_set_22 + 6);
                object_drop_to_ground(n);
                o->state = 5;
                o->vy = 0;
                o->anim_frame = 0;
                o->vx = 0x100000;
                if (players[0].x < o->x)
                    o->direction = -1;
                else
                    o->direction = 1;
            }
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        object_draw(n);
        return;
    case 5:                                         /* 0x4021ab: walking */
        o->sound_channel = (unsigned char)sound_loop(o->x, o->y, 0x3f, 0x40, 0, o->sound_channel);
        o->anim = (unsigned short)(anim_set_22 + 6);
        o->vx = 0x100000;
        o->counter++;
        if (o->counter > 6) {
            o->anim_frame++;
            o->counter = 0;
            o->x += o->direction << 20;
            o->field_6c = object_box_at(o->x, o->y);
            if (o->field_6c != 0) {
                o->state = 3;
                o->anim = (unsigned short)(anim_set_22 + 5);
                o->anim_frame = 0;
                o->counter = 0;
                o->frame = anims[o->anim].frames[0];
            }
        }
        ahead = mask_solid_at(o->x + (o->direction * 3 << 20), o->y);
        below = mask_solid_at(o->x + (o->direction << 21),
                          o->y + ((sprite_frames[o->frame].hotspot_y
                                    - sprite_frames[o->frame].ground_y) << 16));
        if (below == 0 || ahead != 0)
            o->direction = (char)-o->direction;
        if (players[0].energy <= 0)
            o->state = 5;
        else if (players[0].y > o->y - 64*65536 && players[0].y < o->y + 64*65536) {
            o->state = 5;
            if (players[0].in_tube == 0 && players[0].grabbed_by == 0
                && ((o->direction > 0 && players[0].x > o->x
                     && players[0].x < o->x + 160*65536)
                    || (o->direction < 0 && players[0].x < o->x
                        && players[0].x > o->x - 160*65536))) {
                o->state = 6;
                o->vy = -0x60000;
                o->anim_frame = 0;
                o->anim = (unsigned short)(anim_set_22 + 6);
                o->vx = (players[0].x - o->x) / ((int)anims[o->anim].count << 2);
                if (o->vx > 0x60000)
                    o->vx = 0x60000;
                else if (o->vx < -0x60000)
                    o->vx = -0x60000;
            }
        }
        if (o->anim_frame >= anims[o->anim].count)
            o->anim_frame = 0;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
        break;
    case 6:                                         /* 0x4023b3: lunging */
        o->sound_channel = (unsigned char)sound_loop(o->x, o->y, 0x3f, 0x40, 0, o->sound_channel);
        o->counter++;
        if (o->counter > 4) {
            o->counter = 0;
            o->anim_frame++;
        }
        if (mask_solid_at(o->x + (o->direction << 20), o->y) != 0)
            o->vx = 0;
        o->x += o->vx;
        o->y += o->vy;
        o->vy += 0x4000;
        o->field_6c = object_box_at(o->x, o->y);
        if (o->field_6c != 0) {
            o->state = 3;
            o->anim = (unsigned short)(anim_set_22 + 5);
            o->anim_frame = 0;
            o->counter = 0;
            o->frame = anims[o->anim].frames[0];
        } else if (o->anim_frame == (int)anims[o->anim].count - 2) {
            if (object_nearest_player(n, 0x1000) < 0 || players[0].grabbed_by != 0
                || players[0].in_tube != 0)
                o->state = 0x14;
        }
        if (o->anim_frame < anims[o->anim].count) {
            o->frame = anims[o->anim].frames[o->anim_frame];
            sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
            break;
        }
        o->anim_frame = 0;
        o->state = 0x1d;
        players[0].grabbed_by = n;
        players[0].xspeed = 0;
        players[0].accel = 0;
        players[0].yspeed = 0;
        players[0].in_tube = 0;
        players[0].energy -= 700;
        player_anim_set(&players[0], 0x17, 0);
        o->frame = 0;
        return;
    case 0x1d:                                      /* 0x40251a: holding the player */
        if (players[0].grabbed_by != 0)
            return;
        o->vy = 0;
        o->vx = 0;
        o->state = 0x20;
        o->anim = (unsigned short)anim_set_22;
        o->anim_frame = 0;
        o->counter = 0;
        o->field_50 = 0;
        o->frame = anims[o->anim].frames[0];
        return;
    case 0x20:                                      /* 0x40255f: carrying the player down */
        o->counter++;
        if (o->field_50 == 0) {
            if (o->counter > 4) {
                o->counter = 0;
                o->anim_frame++;
                if (o->anim_frame >= anims[o->anim].count) {
                    o->anim_frame = 0;
                    o->anim = (unsigned short)anim_set_22;
                    o->field_50 = 1;
                    o->vy = 0;
                }
            }
        } else {
            o->vy += 0x4000;
            o->y += o->vy;
            if (o->vy > 0x60000)
                o->vy = 0x60000;
            if (mask_solid_at(o->x, o->y + 0x140000) != 0) {
                o->anim = (unsigned short)(anim_set_22 + 5);
                object_drop_to_ground(n);
                o->state = 0x1c;
                o->vy = 0;
                o->anim_frame = 0;
            }
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        object_draw(n);
        return;
    case 0x1c:                                      /* 0x40263e */
        o->counter++;
        if (o->counter > 4) {
            o->counter = 0;
            o->anim_frame++;
            if (o->anim_frame == 1)
                sound_play(o->x, o->y, 0x40, 0, 0);
            else if (o->anim_frame == 0xa)
                sound_play(o->x, o->y, 0x41, 0, 0);
        }
        if (o->anim_frame >= anims[o->anim].count) {
            o->field_50++;
            if (o->field_50 > 0x23) {
                o->anim_frame = 0;
                o->state = 5;
                o->anim = (unsigned short)(anim_set_22 + 6);
                o->counter = 0;
            } else {
                o->anim_frame = (char)((unsigned char)anims[o->anim].count - 1);
            }
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
        break;
    case 0x14:                                      /* 0x4026e2: falling to the player */
        if (mask_solid_at(o->x + (o->direction * 3 << 20), o->y) != 0)
            o->vx = 0;
        o->x += o->vx;
        o->y += o->vy;
        o->vy += 0x4000;
        if (o->vy > 0x60000)
            o->vy = 0x60000;
        o->field_6c = object_box_at(o->x, o->y);
        if (o->field_6c != 0) {
            o->state = 3;
            o->anim = (unsigned short)(anim_set_22 + 5);
            o->anim_frame = 0;
            o->counter = 0;
            o->frame = anims[o->anim].frames[0];
        } else if (mask_solid_at(o->x + (o->direction * 5 << 18), o->y + 0x140000) != 0) {
            o->anim = (unsigned short)(anim_set_22 + 6);
            object_drop_to_ground(n);
            o->state = 5;
            o->vy = 0;
            o->anim_frame = 0;
            o->vx = 0x100000;
            if (players[0].x < o->x)
                o->direction = -1;
            else
                o->direction = 1;
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
        break;
    case 3:                                         /* 0x402814: in water */
        o->y = objects[o->field_6c].y;
        o->counter++;
        if (o->counter > 4) {
            o->anim_frame++;
            o->counter = 0;
            if (o->anim_frame == 8)
                sound_play(o->x, o->y, 0x16, 0x20, 0);
        }
        if (o->anim_frame >= anims[o->anim].count) {
            o->anim_frame = (char)((unsigned char)anims[o->anim].count - 1);
            o->frame = anims[o->anim].frames[o->anim_frame];
            object_shatter(n, 2);
            object_free(n);
            return;
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
        break;
    }
}

/* 0x406d40 (event 61): a checkpoint flag beside the object id_objects[id]
 * names (64 pixels to the side it faces, 8 down). When its trigger byte
 * changes: player 0's start_x/y = its position, sound 0x3b, and from then
 * charge_levels[id] = 0xff every tick and a waving animation. */
void obj_checkpoint(int n)
{
    Object *o;
    int tx;
    int ty;
    int d;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / 0x200000;
        ty = o->y / 0x200000;
        d = event_difficulty(tx, ty);
        o->field_50 = d + event_param(tx, ty, 0, 6);
        o->field_60 = trigger_counts[o->field_50];
        o->state = 0x1c;
        o->field_64 = 0;
    }
    o->direction = objects[id_objects[o->field_50]].direction;
    o->x = objects[id_objects[o->field_50]].x + (o->direction << 22);
    o->y = objects[id_objects[o->field_50]].y + 8*65536;
    if (o->field_60 != trigger_counts[o->field_50]) {
        o->field_64 = 1;
        o->field_60 = trigger_counts[o->field_50];
        players[0].start_x = players[0].x;
        players[0].start_y = players[0].y;
        sound_play(o->x, o->y, 0x3b, 0, 0);
    }
    if (o->field_64)
        charge_levels[o->field_50] = 0xff;
    if (cur_level.skip_frame == 0) {
        o->anim = anim_sets[3] + 1;
        o->frame = anims[o->anim].frames[0];
        sprite_draw(o->x, o->y, 3, o->direction, 0, 0, o->frame);
        if (o->field_64) {
            o->anim_frame = (unsigned)game_ticks / 8 % 5 + 1;
            o->frame = anims[o->anim].frames[o->anim_frame];
            sprite_draw(o->x, o->y, 3, o->direction, 0, 0, o->frame);
        }
    }
}

/* 0x404c60 (event 46): water. Parameters: id (6 bits), width and depth in
 * 32 pixels (5 bits each), two flags. The surface bobs on the sine table;
 * every 8 ticks near player 0 a bubble at a random x; the player inside
 * sets in_water (sound 0x16 on entry) and near_water, and clears them on
 * exit. */
void obj_water(int n)
{
    Object *o;
    int tx;
    int ty;
    int wave;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / 0x200000;
        o->x -= 15*65536;
        ty = o->y / 0x200000;
        o->field_50 = event_param(tx, ty, 0, 6);
        o->xspeed = event_param(tx, ty, 6, 5) * 32;
        o->yspeed = event_param(tx, ty, 11, 5) * 32 + 16;
        o->field_5c = event_param(tx, ty, 16, 1);
        o->field_60 = event_param(tx, ty, 17, 1);
        o->field_64 = o->y + ((o->yspeed - 31) << 16);
        if (o->field_5c)
            o->field_6c = o->yspeed;
        else
            o->field_6c = 0;
        if (water_ids[o->field_50] && o->field_50)
            log_printf("Water met ID %i bestaat al", o->field_50);
        water_ids[o->field_50] = n;
        o->state = 1;
    }
    if (o->field_6c > 0) {
        wave = sine[(game_ticks * 4) & 0x3ff] / 8192 + 8;
        o->y = ((wave - o->field_6c) << 16) + o->field_64;
        o->field_68 = o->field_6c - wave;
        if (o->field_68 > 0) {
            if (cur_level.skip_frame == 0)
                sprite_queue_add(o->x, o->y, 4, 4, n, 0);
            if ((game_ticks & 7) == 0
                && players[0].x > o->x - 320*65536
                && players[0].x < o->x + ((o->xspeed + 320) << 16)
                && players[0].y > o->y - 400*65536
                && players[0].y < o->y + ((o->field_68 + 400) << 16)) {
                tx = o->x + (rnd() & 0x7fff) * (o->xspeed - 16) * 2 + 0x80000;
                ty = o->y + ((o->field_68 - 8) << 16);
                water_bubble(tx, ty, o->field_50);
            }
        }
    } else {
        o->field_68 = 0;
        o->y = o->field_64;
    }
    if (o->field_6c > 0
        && players[0].x > o->x && players[0].x < o->x + (o->xspeed << 16)
        && players[0].y + 128*65536 > o->y
        && players[0].y < o->y + (o->field_68 << 16)) {
        if (players[0].y + 32*65536 > o->y) {
            if (players[0].in_water != n)
                sound_play(0, 0, 0x16, 0, 0);
            players[0].in_water = n;
            players[0].near_water = n;
        } else {
            if (players[0].in_water == n)
                players[0].in_water = 0;
            players[0].near_water = n;
        }
    } else {
        if (players[0].in_water == n)
            players[0].in_water = 0;
        if (players[0].near_water == n)
            players[0].near_water = 0;
    }
}

/* 0x403090 (event 66): waits for a flag of charge_levels, plays anim 8 of set
 * 0, then idles; player 0 close by pressing fire triggers
 * object_4c1408 */
void obj_red_button(int n)
{
    Object *o;
    int i;

    o = &objects[n];
    for (i = 0; i < 4; i++)
        if (charge_levels[i] > 0)
            charge_levels[i] = 0xff;
    switch (o->state) {
    case 0:
        o->y += 41*65536;
        o->x += 54*65536;
        o->state = 0x1c;
        /* fall through */
    case 0x1c:
        for (i = 0; i < 4; i++)
            if (charge_levels[i]) {
                o->state = 0x10;
                break;
            }
        break;
    case 0x10:
        o->anim = anim_sets[0] + 8;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 10, 0, o->frame);
        o->counter++;
        if ((o->counter & 3) == 0)
            if (++o->anim_frame >= anims[o->anim].count) {
                o->anim_frame = 0;
                o->state = 0x1f;
            }
        break;
    case 0x1f:
        o->anim_frame = (time_ms() >> 7) & 1;
        o->anim = anim_sets[0] + 9;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 10, 0, o->frame);
        if (object_nearest_player(n, 0x1900) == 0 && players[0].fire) {
            o->state = 0x1d;
            if (objects[object_4c1408].health >= 0) {
                objects[object_4c1408].state = 0x10;
                objects[object_4c1408].counter = 0;
                objects[object_4c1408].anim_frame = 0;
                o->counter = 0;
                sound_play(0, 0, 1, 0, 0);
            }
        }
        break;
    case 0x1d:
        o->anim = anim_sets[0] + 10;
        o->frame = anims[o->anim].frames[0];
        sprite_draw(o->x, o->y, 3, 0, 10, 0, o->frame);
        if (objects[object_4c1408].health >= 0)
            if (++o->counter > 140)
                o->state = 0x1f;
        break;
    }
}

/* 0x403310 (event 68): something thrown at the player. Sound 2, then it
 * plays anim set 0 + 15 once (a frame every 4 ticks), then flies at where
 * player 0 was (1/64 of the distance a tick, anim 0 + 16) until it hits a
 * solid point (0x407990), then 16 particle_spawn_9 at random offsets of up to 16
 * pixels and it is freed. */
void obj_thrown(int n)
{
    Object *o;
    int i;

    o = &objects[n];
    switch (o->state) {
    case 0:
        o->state = 0x1c;
        sound_play(o->x, o->y, 2, 0x100, 0);
    case 0x1c:
        o->anim = anim_sets[0] + 15;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, o->direction, 9, 0, o->frame);
        o->counter++;
        if ((o->counter & 3) == 0) {
            if (++o->anim_frame >= anims[o->anim].count) {
                o->state = 7;
                o->field_50 = 0;
                o->xspeed = (players[0].x - o->x) / 64;
                o->yspeed = (players[0].y - o->y) / 64;
            }
        }
        break;
    case 7:
        o->x += o->xspeed;
        o->y += o->yspeed;
        if (mask_solid_at(o->x, o->y))
            o->state = 0xa;
        o->counter++;
        o->anim = anim_sets[0] + 16;
        o->anim_frame = o->counter % anims[o->anim].count;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, o->direction, 0, 0, o->frame);
        break;
    case 0xa:
        for (i = 0; i < 16; i++)
            particle_spawn_9(o->x + (((rnd() & 0x1f) - 15) << 16), o->y + (((rnd() & 0x1f) - 15) << 16), -1);
        object_free(n);
        break;
    }
}

/* 0x403e40: event 55, an ornament that looks at the player. Parameters: an
 * animation (0 or 1, from anim set 1) and a direction bit. Each tick it
 * animates at a quarter speed and draws a second sprite (anim set 1 + 2)
 * shifted 1/32 of the way to player 0, at most 3 px across and 2 px up or
 * down (SPECULATIVE: an eye or a light following the player). */
void obj_television(int n)
{
    Object *o;
    int tx;
    int ty;
    int dx;
    int dy;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / (32*65536);
        ty = o->y / (32*65536);
        o->field_50 = event_param(tx, ty, 0, 1);
        o->anim = anim_sets[1] + o->field_50;
        o->frame = anims[o->anim].frames[0];
        o->direction = event_param(tx, ty, 1, 1) * 2 - 1;
        o->state = 0x1c;
    }
    o->counter++;
    if (cur_level.skip_frame == 0) {
        o->anim_frame = (o->counter / 4) % anims[o->anim].count;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, o->direction, 0, 0, o->frame);
        dx = (players[0].x - o->x) / 32;
        if (dx < -0x30000)
            dx = -0x30000;
        else if (dx > 0x30000)
            dx = 0x30000;
        dy = (players[0].y - o->y) / 32;
        if (dy < -0x20000)
            dy = -0x20000;
        else if (dy > 0x20000)
            dy = 0x20000;
        sprite_draw(o->x + dx, o->y + dy, 3, o->direction, 0, 0, anims[anim_sets[1] + 2].frames[0]);
    }
}

/* 0x404250 (event 52): event 51's creature (obj_sucker_orange) with its own anim
 * base 0x4a7750 and a second walk: in state 5 it walks (vx 0x100000, a step
 * every 7 ticks); with the player within 64 pixels in y and 400 ahead it goes
 * to state 0x1b, a slower walk (vx 0xe0000, a step every 4 ticks) with
 * looping sound 9. No water test while walking. The lunge (state 6, anim +3)
 * takes 1400 off players[0].energy (event 51: 700) and calls
 * player_anim_set(players, 0x18, 0) (event 51: 0x17); its sounds are 9 and
 * 0xa/0xb (event 51: 0x3f, 0x40/0x41). Same case order as event 51 (jump
 * table 0x404c08, byte index 0x404c38). */
void obj_sucker_red(int n)
{
    Object *o;
    int ahead;
    int every;

    o = &objects[n];
    switch (o->state) {
    case 0:                                         /* 0x404287 */
        if (event_param(o->x / 0x200000, o->y / 0x200000, 0, 1) != 0) {
            o->state = 0x24;
            o->anim = (unsigned short)(anim_set_4 + 1);
            o->counter = 0;
            o->y += 8*65536;
            return;
        }
        o->anim_frame = 0;
        o->anim = (unsigned short)(anim_set_4 + 7);
        o->frame = anims[o->anim].frames[0];
        object_drop_to_ground(n);
        o->state = 5;
        o->vy = 0;
        o->direction = 1;
        return;
    case 0x24:                                      /* 0x404316: waiting, before waking up */
        o->counter++;
        if (o->counter > 7) {
            o->counter = 0;
            o->anim_frame++;
            if (o->anim_frame >= anims[o->anim].count)
                o->anim_frame = 0;
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        object_draw(n);
        if (players[0].energy <= 0)
            return;
        if (object_nearest_player(n, 0x10000) != 0)
            return;
        o->anim = (unsigned short)(anim_set_4 + 2);
        o->state = 0x13;
        o->field_50 = 0;
        o->counter = 0;
        return;

    case 0x13:                                      /* 0x4043af */
        o->counter++;
        if (o->field_50 == 0) {
            if (o->counter > 4) {
                o->counter = 0;
                o->anim_frame++;
                if (o->anim_frame >= anims[o->anim].count) {
                    o->anim_frame = 0;
                    o->anim = (unsigned short)anim_set_4;
                    o->field_50 = 1;
                    o->vy = 0;
                }
            }
        } else {
            o->vy += 0x4000;
            o->y += o->vy;
            if (o->vy > 0x60000)
                o->vy = 0x60000;
            if (mask_solid_at(o->x, o->y + 0x140000) != 0) {
                o->anim = (unsigned short)(anim_set_4 + 7);
                object_drop_to_ground(n);
                o->state = 5;
                o->vy = 0;
                o->anim_frame = 0;
                o->vx = 0x100000;
                if (players[0].x < o->x)
                    o->direction = -1;
                else
                    o->direction = 1;
            }
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        object_draw(n);
        return;
    case 5:                                         /* 0x4044b0: walking */
    case 0x1b:                                      /* walking, slower, with a sound */
        if (o->state == 5) {
            o->anim = (unsigned short)(anim_set_4 + 7);
            o->vx = 0x100000;
            every = 6;
        } else {
            o->anim = (unsigned short)(anim_set_4 + 6);
            o->vx = 0xe0000;
            every = 3;
            o->sound_channel = (unsigned char)sound_loop(o->x, o->y, 9, 0x80, 0, o->sound_channel);
        }
        o->counter++;
        if (o->counter > every) {
            o->anim_frame++;
            o->counter = 0;
            o->x += o->direction * o->vx;
        }
        ahead = mask_solid_at(o->x + (o->direction * 3 << 20), o->y);
        every = mask_solid_at(o->x + (o->direction << 21),
                          o->y + ((sprite_frames[o->frame].hotspot_y
                                    - sprite_frames[o->frame].ground_y) << 16));
        if (every == 0 || ahead != 0)
            o->direction = (char)-o->direction;
        if (players[0].energy <= 0)
            o->state = 5;
        else if (players[0].y > o->y - 64*65536 && players[0].y < o->y + 64*65536) {
            if ((o->direction > 0 && players[0].x > o->x
                 && players[0].x < o->x + 400*65536)
                || (o->direction < 0 && players[0].x < o->x
                    && players[0].x > o->x - 400*65536))
                o->state = 0x1b;
            else
                o->state = 5;
            if (players[0].in_tube == 0 && players[0].grabbed_by == 0
                && ((o->direction > 0 && players[0].x > o->x
                     && players[0].x < o->x + 160*65536)
                    || (o->direction < 0 && players[0].x < o->x
                        && players[0].x > o->x - 160*65536))) {
                o->state = 6;
                o->vy = -0x60000;
                o->anim_frame = 0;
                o->anim = (unsigned short)(anim_set_4 + 3);
                o->vx = (players[0].x - o->x) / ((int)anims[o->anim].count << 2);
                if (o->vx > 0x60000)
                    o->vx = 0x60000;
                else if (o->vx < -0x60000)
                    o->vx = -0x60000;
            }
        }
        if (o->anim_frame >= anims[o->anim].count)
            o->anim_frame = 0;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
        break;
    case 6:                                         /* 0x4046d5: lunging */
        o->sound_channel = (unsigned char)sound_loop(o->x, o->y, 9, 0x80, 0, o->sound_channel);
        o->counter++;
        if (o->counter > 4) {
            o->counter = 0;
            o->anim_frame++;
        }
        if (mask_solid_at(o->x + (o->direction * 3 << 20), o->y) != 0)
            o->vx = 0;
        o->x += o->vx;
        o->y += o->vy;
        o->vy += 0x4000;
        o->field_6c = object_box_at(o->x, o->y);
        if (o->field_6c != 0) {
            o->state = 3;
            o->anim = (unsigned short)(anim_set_4 + 5);
            o->anim_frame = 0;
            o->counter = 0;
            o->frame = anims[o->anim].frames[0];
        } else if (o->anim_frame == (int)anims[o->anim].count - 2) {
            if (object_nearest_player(n, 0x1000) < 0 || players[0].in_tube != 0
                || players[0].grabbed_by != 0)
                o->state = 0x14;
        }
        if (o->anim_frame < anims[o->anim].count) {
            o->frame = anims[o->anim].frames[o->anim_frame];
            sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
            break;
        }
        o->anim_frame = 0;
        o->state = 0x1d;
        players[0].grabbed_by = n;
        players[0].xspeed = 0;
        players[0].accel = 0;
        players[0].yspeed = 0;
        players[0].in_tube = 0;
        players[0].energy -= 1400;
        player_anim_set(&players[0], 0x18, 0);
        o->frame = 0;
        return;
    case 0x1d:                                      /* 0x404842: holding the player */
        if (players[0].grabbed_by != 0)
            return;
        o->vy = 0;
        o->vx = 0;
        o->state = 0x20;
        o->anim = (unsigned short)anim_set_4;
        o->anim_frame = 0;
        o->counter = 0;
        o->field_50 = 0;
        o->frame = anims[o->anim].frames[0];
        return;
    case 0x20:                                      /* 0x404887: carrying the player down */
        o->counter++;
        if (o->field_50 == 0) {
            if (o->counter > 4) {
                o->counter = 0;
                o->anim_frame++;
                if (o->anim_frame >= anims[o->anim].count) {
                    o->anim_frame = 0;
                    o->anim = (unsigned short)anim_set_4;
                    o->field_50 = 1;
                    o->vy = 0;
                }
            }
        } else {
            o->vy += 0x4000;
            o->y += o->vy;
            if (o->vy > 0x60000)
                o->vy = 0x60000;
            if (mask_solid_at(o->x, o->y + 0x140000) != 0) {
                o->anim = (unsigned short)(anim_set_4 + 5);
                object_drop_to_ground(n);
                o->state = 0x1c;
                o->vy = 0;
                o->anim_frame = 0;
            }
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        object_draw(n);
        return;
    case 0x1c:                                      /* 0x404966 */
        o->counter++;
        if (o->counter > 4) {
            o->counter = 0;
            o->anim_frame++;
            if (o->anim_frame == 1)
                sound_play(o->x, o->y, 0xa, 0, 0);
            else if (o->anim_frame == 0xa)
                sound_play(o->x, o->y, 0xb, 0, 0);
        }
        if (o->anim_frame >= anims[o->anim].count) {
            o->field_50++;
            if (o->field_50 > 0x23) {
                o->anim_frame = 0;
                o->state = 5;
                o->anim = (unsigned short)(anim_set_4 + 7);
                o->counter = 0;
            } else {
                o->anim_frame = (char)((unsigned char)anims[o->anim].count - 1);
            }
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
        break;
    case 0x14:                                      /* 0x404a0a: falling to the player */
        if (mask_solid_at(o->x + (o->direction * 3 << 20), o->y) != 0)
            o->vx = 0;
        o->x += o->vx;
        o->y += o->vy;
        o->vy += 0x4000;
        if (o->vy > 0x60000)
            o->vy = 0x60000;
        o->field_6c = object_box_at(o->x, o->y);
        if (o->field_6c != 0) {
            o->state = 3;
            o->anim = (unsigned short)(anim_set_4 + 5);
            o->anim_frame = 0;
            o->counter = 0;
            o->frame = anims[o->anim].frames[0];
        } else if (mask_solid_at(o->x + (o->direction * 5 << 18), o->y + 0x140000) != 0) {
            o->anim = (unsigned short)(anim_set_4 + 7);
            object_drop_to_ground(n);
            o->state = 5;
            o->vy = 0;
            o->anim_frame = 0;
            o->vx = 0x100000;
            if (players[0].x < o->x)
                o->direction = -1;
            else
                o->direction = 1;
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
        break;
    case 3:                                         /* 0x404b3c: in water */
        o->y = objects[o->field_6c].y;
        o->counter++;
        if (o->counter > 4) {
            o->anim_frame++;
            o->counter = 0;
            if (o->anim_frame == 8)
                sound_play(o->x, o->y, 0x16, 0x20, 0);
        }
        if (o->anim_frame >= anims[o->anim].count) {
            o->anim_frame = (char)((unsigned char)anims[o->anim].count - 1);
            o->frame = anims[o->anim].frames[o->anim_frame];
            object_shatter(n, 2);
            object_free(n);
            return;
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, -o->direction, 0, 0, o->frame);
        break;
    }
}

/* 0x403580 (event 56): the boss. See docs/research/objects.md. field_70 counts
 * the trigger bytes 0-3 that are set (recounted every tick); yspeed (0x58)
 * cycles its idle attacks, field_5c and field_50 count repeats, field_6c
 * the hit animations. */
void obj_boss(int n)
{
    extern unsigned int frame_count;    /* 0x4d58e8 */
    Object *o;
    int i;
    int dx;
    int dy;
    int a;

    o = &objects[n];
    o->field_70 = 0;
    for (i = 0; i < 4; i++)
        if (trigger_counts[i])
            o->field_70++;
    switch (o->state) {
    case 0:
        o->state = 0x1c;
        o->y -= 32*65536;
        o->x += 15*65536;
        players[0].full_batteries = 0;
        players[0].empty_batteries = 0;
        object_4c1408 = n;
        break;
    case 0x1c:
        sprite_draw(o->x, o->y, 3, 0, 0, 0, anims[anim_sets[0] + 1].frames[0]);
        dx = (players[0].x - o->x) / 0x100000;
        if (dx < -4)
            dx = -4;
        else if (dx > 4)
            dx = 4;
        dy = (players[0].y - o->y + 32*65536) / 0x100000;
        if (dy < -4)
            dy = -4;
        else if (dy > 4)
            dy = 4;
        sprite_draw(o->x + (dx << 16), o->y + (dy << 16), 3, 0, 0, 0, anims[anim_sets[0] + 7].frames[0]);
        o->anim = anim_sets[0] + 1;
        o->frame = anims[o->anim].frames[1];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        if (++o->counter > 0x46) {
            o->counter = 0;
            o->anim_frame = 0;
            o->yspeed = (o->yspeed + 1) & 3;
            switch (o->yspeed) {
            case 0:
            case 2:
                o->state = 7;
                o->field_50 = rnd() & 3;
                break;
            case 1:
                o->anim = anim_sets[0] + 2;
                o->state = 0x1f;
                o->field_5c = (rnd() & 3) + 2;
                break;
            case 3:
                o->anim = anim_sets[0] + 3;
                o->state = 0x1f;
                o->field_5c = (rnd() & 3) + 2;
                break;
            }
        }
        break;
    case 0x1f:
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        if (++o->counter > 5) {
            o->anim_frame++;
            o->counter = 0;
            if (o->anim_frame >= anims[o->anim].count) {
                o->anim_frame = 0;
                if (--o->field_5c < 0)
                    o->state = 0x1c;
            }
        }
        break;
    case 7:
        o->anim = anim_sets[0] + 14;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        if (++o->counter > 4) {
            o->counter = 0;
            if (++o->anim_frame == 10) {
                sound_play(o->x, o->y, 1, 0x80, 0);
                object_create(o->x, o->y - 100*65536, 0x44, n);
                if (--o->field_50 >= 0) {
                    o->anim_frame = 9;
                    o->counter = -10;
                }
            } else if (o->anim_frame >= anims[o->anim].count)
                o->state = 0x1c;
        }
        break;
    case 16:
        if (o->field_70 == 1)
            sound_play(0, 0, 4, 0x80, 0);
        else if (o->field_70 == 2)
            sound_play(0, 0, 5, 0x80, 0);
        else if (o->field_70 >= 3)
            sound_play(0, 0, 6, 0x80, 0);
        o->state = 14;
        /* fall through */
    case 14:
        o->anim_frame = frame_count & 1;
        o->anim = anim_sets[0] + 6;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        for (i = 0; i < 4; i++) {
            if (charge_levels[i] >= 7)
                charge_levels[i] -= 7;
            else
                charge_levels[i] = 0;
        }
        if (++o->counter > o->field_70 * 70 / 2) {
            o->state = 0x1d;
            o->anim_frame = 0;
            o->counter = 0;
            if (o->field_70 == 1) {
                o->anim = anim_sets[0] + 11;
                o->field_6c = 3;
            } else if (o->field_70 == 2) {
                o->anim = anim_sets[0] + 12;
                o->field_6c = 3;
            } else if (o->field_70 >= 3) {
                o->health = -1;
                o->anim = anim_sets[0] + 5;
                o->field_6c = 6;
            }
        }
        o->direction = 1;
        break;
    case 0x1d:
        if (o->anim == anim_sets[0] + 13 && o->anim_frame != 0) {
            o->frame = anims[o->anim].frames[0];
            sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        }
        if (o->field_74 != 0) {
            a = anim_sets[0] + 18;
            if ((game_ticks & 3) == 0)
                o->field_74++;
            if (o->field_74 < anims[a].count + 1) {
                sprite_draw(o->x, o->y - 100*65536, 3, 0, 0, 0, anim_frame_in(a, o->field_74 - 1));
                o->anim = anim_sets[0];
                o->anim_frame = anims[o->anim].count - 1;
            } else {
                o->field_74 = 0;
                o->direction = -1;
                o->anim = anim_sets[0];
                o->anim_frame = anims[o->anim].count - 2;
            }
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        if ((++o->counter & 3) == 0) {
            o->anim_frame += o->direction;
            if (o->anim_frame < 0) {
                o->anim_frame = 0;
                o->state = 0x1c;
                o->counter = 0;
            } else if (o->anim_frame >= anims[o->anim].count) {
                if (o->anim == anim_sets[0]) {
                    if (o->field_74 == 0)
                        o->field_74 = 1;
                } else {
                    o->field_6c--;
                    o->anim_frame = 0;
                    if (o->field_6c <= 0) {
                        if (o->field_70 == 1) {
                            if (o->anim == anim_sets[0] + 11) {
                                o->anim = anim_sets[0] + 12;
                                o->field_6c = 3;
                            } else if (o->anim == anim_sets[0] + 12) {
                                o->anim = anim_sets[0] + 13;
                                o->field_6c = 3;
                            } else {
                                o->state = 0x1c;
                                o->counter = 0;
                            }
                        } else if (o->field_70 == 2) {
                            if (o->anim == anim_sets[0] + 12) {
                                o->anim = anim_sets[0];
                                o->field_6c = 1;
                            } else if (o->anim == anim_sets[0]) {
                                o->anim = anim_sets[0] + 13;
                                o->field_6c = 1;
                            } else {
                                o->state = 0x1c;
                                o->counter = 0;
                            }
                        } else if (o->field_70 >= 3) {
                            o->state = 3;
                            o->field_70 = 0;
                            sound_play(0, 0, 0, 0x80, 0);
                        }
                    }
                }
            }
        }
        break;
    case 3:
        o->anim = anim_sets[0] + 4;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        if ((++o->counter & 3) == 0) {
            if (++o->anim_frame == 4 && o->field_70 == 0) {
                o->field_70 = 1;
                for (i = 0; i < 64; i++)
                    particle_spawn_9(o->x + (((rnd() & 0xff) - 0x7f) << 16), o->y + ((rnd() & 0x1f) << 16), -1);
            } else if (o->anim_frame >= anims[o->anim].count)
                o->anim_frame = anims[o->anim].count - 1;
        }
        if (o->counter > 0x8c) {
            a = o->counter - 0x8c;
            if (a < 0x1e)
                a = a * a << 14;
            else {
                a = 0xe10000;
                o->counter = 0x230;
            }
            sprite_draw(320*65536, a, 3, 0, 9, 0, anims[anim_sets[0] + 17].frames[0]);
        }
        break;
    }
}

/* 0x4055d0: flies at its target object for 64 ticks, then a sound and gone */
void obj_fly_to_creator(int n)
{
    Object *o;

    o = &objects[n];
    if (o->state == 0) {
        o->state = 8;
        o->xspeed = (objects[o->creator].x - o->x + 0x500000) / 64;
        o->yspeed = (objects[o->creator].y - o->y) / 64;
    }
    if (o->state == 8) {
        o->counter++;
        o->x += o->xspeed;
        o->y += o->yspeed;
        if (o->counter > 63) {
            sound_play(o->x, o->y, 12, 64, 0);
            object_free(n);
        }
        o->anim = anim_set_5 + 8;
        o->anim_frame = (o->counter / 4) % anims[o->anim].count;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 2, o->direction, 9, 0, o->frame);
    }
}

/* 0x401ee0: a looping sound while player 0 is within 128 pixels */
void obj_sound_near(int n)
{
    Object *o;

    o = &objects[n];
    if (players[0].x > o->x - 128*65536 && players[0].x < o->x + 128*65536
        && players[0].y > o->y - 128*65536 && players[0].y < o->y + 128*65536)
        o->sound_channel = sound_loop(o->x, o->y, 0x38, 16, 0, o->sound_channel);
}

/* 0x404f50: reads two 8-bit parameters of its event tile into globals, then goes */
void obj_event_values(int n)
{
    Object *o;
    int tx;
    int ty;

    o = &objects[n];
    tx = o->x / 0x200000;
    ty = o->y / 0x200000;
    event_value_4dac4c = event_param(tx, ty, 0, 8);
    event_value_4c5420 = event_param(tx, ty, 8, 8);
    object_free(n);
}

/* 0x401e10: now and then, near player 0, 1 to 8 of something at its position */
void obj_particle_bursts(int n)
{
    Object *o;
    int k;

    o = &objects[n];
    if ((unsigned char)rnd() == 0x8c
        && players[0].x > o->x - 400*65536 && players[0].x < o->x + 400*65536
        && players[0].y > o->y - 300*65536 && players[0].y < o->y + 300*65536)
    {
        k = (rnd() & 7) + 1;
        do
            particle_spawn_9(o->x, o->y, 1);
        while (--k > 0);
    }
}

/* 0x4059f0 (event 50): every field_50 ticks (event parameter 0 x 70, at
 * least 70; the phase from parameter 1 x 7) calls 0x4166b0 at its position */
void obj_drip(int n)
{
    Object *o;
    int tx;
    int ty;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / 0x200000;
        ty = o->y / 0x200000;
        o->field_50 = event_param(tx, ty, 0, 8) * 70;
        if (o->field_50 < 70)
            o->field_50 = 70;
        o->counter = event_param(tx, ty, 8, 8) * 7;
        o->state = 0x1c;
    }
    if (++o->counter >= o->field_50) {
        o->counter = 0;
        particle_spawn_7(o->x, o->y);
    }
}

/* 0x404fd0 (event 35): a raft on the water whose id is its tile parameter;
 * it sits 8 pixels above that water's surface and sinks (up to 4 pixels a
 * tick) while the player stands on it, no lower than 16 pixels above the
 * water's rest level (field_64). */
void obj_float(int n)
{
    Object *o;
    Object *w;

    o = &objects[n];
    if (o->state == 0) {
        o->field_50 = event_param(o->x / 0x200000, o->y / 0x200000, 0, 6);
        o->field_5c = 0;
        o->state = 0x1c;
    }
    o->anim = anim_sets[7];
    w = &objects[(unsigned short)water_ids[o->field_50]];
    o->y = w->y - 8*65536;
    if (o->y > w->field_64 - 16*65536) {
        o->field_5c = 0;
        o->y = w->field_64 - 16*65536;
    } else {
        if (players[0].standing_on == n) {
            if (o->field_5c < 0x40000)
                o->field_5c += 0x4000;
            else
                o->field_5c = 0x40000;
        } else {
            if (o->field_5c > 0x4000)
                o->field_5c -= 0x4000;
            else
                o->field_5c = 0;
        }
        o->y += o->field_5c;
    }
    o->frame = anims[o->anim].frames[0];
    object_draw(n);
    object_platform(n, sprite_frames[o->frame].width, 0x2c, 2);
}

/* 0x405890 (event 54): rain. Sets rain_rate from its tile (5 bits, * 16);
 * each tick a drop at a random x within the screen width + 256 around
 * view_x, on the first non-empty tile of that column if it is below 32
 * pixels above view_y, at a random height from there.
 * rnd() needed the new index in its own variable j: with rnd_index re-read, ours kept it in esi instead of ecx (52 rows).
 * SPECULATIVE: num_in(screen_width + 256); without it the product goes to edx instead of eax, in all 80 other forms tried */
void obj_rain(int n)
{
    Object *o;
    int x;
    int tx;
    int i;
    int y;

    o = &objects[n];
    if (o->state == 0) {
        rain_rate = event_param(o->x / 0x200000, o->y / 0x200000, 0, 5) << 4;
        o->state = 8;
    }
    x = players[0].view_x + (rnd() & 0x7fff) * num_in(screen_width + 256) * 2 - 128 * 65536;
    tx = x / 0x200000;
    for (i = 0; layer_words[(tx & 3) + layer_rows[i][tx >> 2] * 4] == 0;) {
        i++;
        if (i >= cur_level.map_h)
            break;
    }
    y = players[0].view_y - 32 * 65536;
    if (i << 21 > y)
        particle_spawn(x, (rnd() & 0x7fd7) * 64 + y);
}

/* 0x406530 (event 38): the vertical twin of event 40, a lift. Same tile
 * parameters; rides up or down once its trigger byte changes, looping sound
 * 0xd at a rate of |speed|/32, turns at event 0x27 or 0x407990 80 pixels
 * ahead, rests (bobbing on the sine table) after the set number of turns. */
void obj_lift(int n)
{
    Object *o;
    int tx;
    int ty;
    int x;
    int y;
    int s;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / 0x200000;
        ty = o->y / 0x200000;
        o->field_50 = event_difficulty(tx, ty) + event_param(tx, ty, 0, 6);
        o->xspeed = event_param(tx, ty, 6, 3);
        o->yspeed = event_param(tx, ty, 9, 1) * 2 - 1;
        o->field_5c = event_param(tx, ty, 10, 4) << 16;
        o->xspeed += event_param(tx, ty, 14, 3) * 8;
        o->field_6c = o->y;
        o->field_60 = trigger_counts[o->field_50];
        o->vy = 0;
        o->vx = 0;
        o->field_70 = 0;
        o->state = 0x1c;
    }
    if (trigger_counts[o->field_50] != o->field_60) {
        o->state = 8;
        o->field_60 = trigger_counts[o->field_50];
        o->accel_y = o->yspeed << 11;
        o->vy = 0;
        o->field_64 = 0;
    }
    if (o->state == 8) {
        s = sign(o->vy);
        if (s != sign(o->accel_y))
            o->vy += o->accel_y * 16;
        else {
            o->field_70 = 0;
            o->vy += o->accel_y;
        }
        if (o->vy > o->field_5c)
            o->vy = o->field_5c;
        else if (o->vy < -o->field_5c)
            o->vy = -o->field_5c;
        o->field_6c += o->vy;
        o->sound_channel = sound_loop(o->x, o->y, 0xd, 0x80, abs(o->vy) / 32, o->sound_channel);
        if (o->field_70 == 0) {
            x = o->x;
            if (o->vy < 0)
                y = o->y - 80*65536;
            else
                y = o->y + 80*65536;
            if (event_get(x >> 21, y >> 21) == 0x27 || mask_solid_at(x, y)) {
                if (o->vy > 0)
                    o->accel_y = -abs(o->accel_y);
                else
                    o->accel_y = abs(o->accel_y);
                o->field_70 = 1;
                if (++o->field_64 >= o->xspeed) {
                    o->state = 0x1c;
                    o->field_64 = 0;
                }
            }
        }
        o->y = o->field_6c;
    } else if (o->state == 0x1c) {
        if (o->field_70 && (s = sign(o->vy)) != sign(o->accel_y))
            o->vy += o->accel_y * 16;
        else {
            o->field_70 = 0;
            o->vy = 0;
        }
        o->field_6c += o->vy;
        o->y = o->field_6c + sine[(game_ticks * 8) & 0x3ff] * 4;
    }
    o->anim = anim_sets[0xc];
    o->frame = anims[o->anim].frames[0];
    sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
    if ((unsigned)(game_ticks & 0x1f) < 0xf) {
        o->frame = anims[o->anim].frames[1];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
    }
    sprite_draw(o->x, o->y, 3, 0, 9, 0, anims[o->anim].frames[2]);
    object_make_solid(n, o->x - 20*65536, o->y, 0x28, 0x10, 2);
}

/* 0x406f10: events 60, 62, 63 and 69, pickups. State 0x1c bobs on the sine
 * (8 * sine, one frame per 8 ticks); the player's touch (0x40bd00) counts it
 * and sets state 0x1f, in which it flies over 64 ticks from where it was
 * created to a corner of the screen, one per event, then frees itself. */
void obj_pickup(int n)
{
    extern int screen_height;            /* 0x4db258 */
    Object *o;
    int tx;
    int ty;

    o = &objects[n];
    switch (o->state) {
    case 0x1f:
        if (o->event == 0x3c) {
            tx = players[0].view_x + 32*65536;
            ty = ((screen_height - 32) << 16) + players[0].view_y;
            o->anim = anim_set_5 + 9;
        } else if (o->event == 0x3e) {
            tx = players[0].view_x + 32*65536;
            ty = players[0].view_y + 32*65536;
            o->anim = anim_set_5 + 11;
        } else if (o->event == 0x3f) {
            tx = ((screen_width - 32) << 16) + players[0].view_x;
            ty = ((screen_height - 32) << 16) + players[0].view_y;
            o->anim = anim_set_5 + 10;
        } else if (o->event == 0x45) {
            tx = ((screen_width - 32) << 16) + players[0].view_x;
            ty = players[0].view_y + 32*65536;
            o->anim = anim_set_5 + 8;
        }
        o->x = tx / 64 * o->field_50 + o->x0 / 64 * (64 - o->field_50);
        o->y = ty / 64 * o->field_50 + o->y0 / 64 * (64 - o->field_50);
        o->counter++;
        o->anim_frame = (o->counter / 4) % anims[o->anim].count;
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 2, o->direction, 9, 0, o->frame);
        if (++o->field_50 > 60)
            object_free(n);
        break;
    case 0x1c:
        o->y = o->y0 + sine[(game_ticks * 4) & 0x3ff] * 8;
        if ((game_ticks & 7) == 0) {
            if (++o->anim_frame >= anims[o->anim].count)
                o->anim_frame = 0;
        }
        o->frame = anims[o->anim].frames[o->anim_frame];
        sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
        break;
    case 0:
        o->state = 0x1c;
        o->field_50 = 0;
        break;
    }
}

/* 0x4061c0 (event 40): rides sideways once its trigger byte changes; the
 * speed cap, direction, trips and set from its tile; looping sound 0x38 at
 * a rate rising with speed; turns at event 0x27 or where 0x407990 says so;
 * bobs on the sine table; 0x40b800 every tick (a surface to stand on?).
 * event_difficulty inline, not in a local: a local kept across the call
 * takes ebx and the zero register moves to ebp (GOTCHAS). */
void obj_flying_platform(int n)
{
    Object *o;
    int tx;
    int ty;
    int x;
    int y0;
    int s;

    o = &objects[n];
    if (o->state == 0) {
        tx = o->x / 0x200000;
        ty = o->y / 0x200000;
        o->field_50 = event_difficulty(tx, ty) + event_param(tx, ty, 0, 6);
        o->xspeed = event_param(tx, ty, 6, 3);
        o->yspeed = event_param(tx, ty, 9, 1) * 2 - 1;
        o->field_5c = event_param(tx, ty, 10, 4) << 16;
        o->xspeed += event_param(tx, ty, 14, 3) * 8;
        o->field_6c = o->y;
        o->field_60 = trigger_counts[o->field_50];
        o->vy = 0;
        o->vx = 0;
        o->field_68 = 0x24;
        o->state = 0x1c;
        o->field_6c = o->y;
        o->field_70 = 0;
    }
    if (trigger_counts[o->field_50] != o->field_60) {
        o->state = 8;
        o->field_60 = trigger_counts[o->field_50];
        o->accel = o->yspeed << 11;
        o->vx = 0;
        o->field_64 = 0;
    }
    if (o->state == 8) {
        s = sign(o->vx);
        if (s != sign(o->accel))
            o->vx += o->accel * 8;
        else {
            o->field_70 = 0;
            o->vx += o->accel;
        }
        if (o->vx > o->field_5c)
            o->vx = o->field_5c;
        else if (o->vx < -o->field_5c)
            o->vx = -o->field_5c;
        o->x += o->vx;
        o->sound_channel = sound_loop(o->x, o->y, 0x38, 0x80, abs(o->vx) / 64 + 8000,
                                      o->sound_channel);
        if (o->field_70 == 0) {
            if (o->vx < 0)
                x = o->x - 80*65536;
            else
                x = o->x + 80*65536;
            y0 = o->y0;
            if (event_get(x >> 21, y0 >> 21) == 0x27 || mask_solid_at(x, y0)) {
                if (o->vx > 0)
                    o->accel = -abs(o->accel);
                else
                    o->accel = abs(o->accel);
                o->field_70 = 1;
                if (++o->field_64 >= o->xspeed) {
                    o->state = 0x1c;
                    o->field_64 = 0;
                }
            }
        }
    } else {
        if (o->field_70 && (s = sign(o->vx)) != sign(o->accel))
            o->vx += o->accel * 16;
        else {
            o->field_70 = 0;
            o->vx = 0;
        }
        o->x += o->vx;
    }
    o->y = o->field_6c + sine[(game_ticks * 8) & 0x3ff] * 4;
    if (o->vx > 0x1000) {
        if (o->field_68 > 0x24)
            o->field_68--;
    } else if (o->vx < -0x1000) {
        if (o->field_68 < 0x44)
            o->field_68++;
    }
    o->anim = anim_sets[0x11];
    o->frame = anims[o->anim].frames[o->field_68 / 4 - 9];
    sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
    sprite_draw(o->x, o->y, 3, 0, 9, 0, anims[o->anim].frames[o->field_68 / 4]);
    object_make_solid(n, o->x - 24*65536, o->y, 0x2c, 0x10, 2);
}
