/* stampers.c: The two stampers: object behaviours whose code depends on the headers here.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "screen.h"
#include "events.h"
#include "sound.h"
#include "player.h"
#include "behaviours.h"
#include "objects.h"
#include "display.h"
#include "anims.h"

/* 0x405db0: event 43, the same platform as event 44 (obj_stamper) on a
 * longer path: 15000/65536 px per phase step, up to 120 px above y0. It
 * calls event_param before event_difficulty, draws frame 6 of anim set 21
 * at (x0, y0) and frame 7 there 15 ticks out of every 32 (a blinking
 * light), raises player byte 0x3c to phase * 3 / 200 (up to 5), and is a
 * 50 x 120 px platform at (x - 22, y - 20).
 * Placed here, after obj_float, not at the end of the file: its code
 * depends on the symbols before it, with a period of 8 (one more gave 3 rows
 * instead of 94, see tile_draw_mmx_clip_right's declaration). objects_destroy_below is declared inside
 * it so that the functions after it keep their count. */
void obj_stamper_long(int n)
{
    long ty;
    void objects_destroy_below(int n);
    int k;
    int tx;
    Object *o = &objects[n];
    Player *q1;

    o = &objects[n];
    if (o->state == STATE_START) {
        tx = o->x / (32 * 65536);
        ty = o->y / (32 * 65536);
        o->field_50 = event_param(tx, ty, 0, 6) + event_difficulty(tx, ty);
        o->xspeed = event_param(tx, ty, 6, 1) << 9;
        o->yspeed = event_param(tx, ty, 8, 1) << 9;
        o->field_5c = event_param(tx, ty, 9, 3) * 2;
        o->field_60 = event_param(tx, ty, 12, 6);
        o->field_64 = 0;
        o->anim = anim_sets[SET_STAMPER_LONG];
        o->counter = o->xspeed;
        o->state = STATE_IDLE;
        if (o->counter > 0x1ff)
            o->y = o->y0 + (1024 - o->counter) * 15000 - 120 * 65536;
        else
            o->y = o->y0 + o->counter * 15000 - 120 * 65536;
        o->field_70 = trigger_counts[o->field_50];
    }
    o->frame = anims[o->anim].frames[2];
    if (o->field_70 != trigger_counts[o->field_50]) {
        o->field_70 = trigger_counts[o->field_50];
        o->field_6c = (o->field_60 << 10) - o->yspeed + o->counter;
    }
    if (o->field_6c > 0) {
        o->sound_channel = sound_loop(o->x, o->y, SOUND_STAMPER, 0, 0, o->sound_channel);
        o->field_6c -= abs(o->field_5c);
        if (o->field_6c < 0)
            o->counter = o->yspeed;
        else
            o->counter = (o->field_5c + o->counter) & 0x3ff;
        if (o->counter < o->field_5c && players[0].standing_on == n) {
            players[0].yspeed = -8 * 65536;
            players[0].y -= 4 * 65536;
            if (players[0].in_tube == 0 && players[0].crushed_by == 0)
                if (players[0].xdir)
                    player_anim_set(&players[0], PLAYER_LEAP_FALL, 0);
                else
                    player_anim_set(&players[0], PLAYER_JUMP_FALL, 0);
        }
        if (o->counter > 0x1ff) {
            o->vy = -4 * 65536;
            o->y = o->y0 + (1024 - o->counter) * 15000 - 120 * 65536;
        } else {
            o->y = o->y0 + o->counter * 15000 - 120 * 65536;
            if (o->counter > 0x1e0 && o->field_64 == 0)
                o->field_64 = -1;
            if (o->counter > 200) {
                o->vy = 4 * 65536;
                objects_destroy_below(n);
            } else
                o->vy = 0;
        }
    } else
        o->vy = 0;
    q1 = &players[0];
    if (q1->crushed_by == n && q1->standing_on != n && 400 > o->counter && q1->anim_frame < 6)
        q1->anim_frame = 3 * o->counter / 200;
    if (o->field_64 < 0) {
        o->field_64--;
        k = 2 + o->field_64 / 4;
        if (k <= 0)
            k = -2 - o->field_64 / 4;
        if (k > 2) {
            k = 2;
            o->field_64 = 0;
        }
        o->frame = anims[o->anim].frames[k];
    } else if (o->field_64 > 0) {
        o->field_64++;
        k = o->field_64 / 4 + 2;
        if (k > 4)
            k = 8 - k;
        if (k < 2) {
            k = 2;
            o->field_64 = 0;
        }
        o->frame = anims[o->anim].frames[k];
    } else
        o->frame = anims[o->anim].frames[2];
    sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
    sprite_draw(o->x0, o->y0, 3, 0, 9, 0, anims[o->anim].frames[6]);
    if ((unsigned)(game_ticks & 0x1f) < 0xf)
        sprite_draw(o->x0, o->y0, 3, 0, 9, 0, anims[o->anim].frames[7]);
    object_make_solid(n, o->x - 22 * 65536, o->y - 20 * 65536, 50, 120, 1);
}

/* 0x4029f0: event 44, a stamper (docs/research/gameplay.md). Parameters: trigger id (+ the difficulty),
 * start and end phase (bits 6 and 8, 0 or 512), speed (bits 9-11, * 2),
 * run length (bits 12-17, in 1024 steps). The phase (counter, 0..1023)
 * moves the platform along a triangle wave, 10000/65536 px per step, up
 * to 80 px above y0 at phase 0. A change of its trigger byte starts a run;
 * while it runs it loops sample 0x37 and the player standing on it is
 * lifted. Drawn with anim set 26: the cage (frame 2, or a short animation
 * through field_64) and a fixed part at (x0, y0 - 10 px).
 * Placed here: it needs 184 to 440 more symbols before it than it had next to
 * its twin obj_stamper_long (docs/MATCHING.md on symbol numbers). */
void obj_stamper(int n)
{
    Object *o;
    int tx;
    int ty;
    int k;

    o = &objects[n];
    if (o->state == STATE_START) {
        tx = o->x / (32*65536);
        ty = o->y / (32*65536);
        o->field_50 = event_difficulty(tx, ty) + event_param(tx, ty, 0, 6);
        o->xspeed = event_param(tx, ty, 6, 1) << 9;
        o->yspeed = event_param(tx, ty, 8, 1) << 9;
        o->field_5c = event_param(tx, ty, 9, 3) * 2;
        o->field_60 = event_param(tx, ty, 12, 6);
        o->field_64 = 0;
        o->anim = anim_sets[SET_STAMPER];
        o->counter = o->xspeed;
        o->state = STATE_IDLE;
        k = o->counter;
        if (k > 0x1ff)
            o->y = o->y0 + (1024 - k) * 10000 - 80*65536;
        else
            o->y = o->y0 + k * 10000 - 80*65536;
        o->field_70 = trigger_counts[o->field_50];
    }
    o->frame = anims[o->anim].frames[2];
    if (o->field_70 != trigger_counts[o->field_50]) {
        o->field_70 = trigger_counts[o->field_50];
        o->field_6c = (o->field_60 << 10) - o->yspeed + o->counter;
    }
    if (o->field_6c > 0) {
        o->sound_channel = sound_loop(o->x, o->y, SOUND_STAMPER, 0, 0, o->sound_channel);
        o->field_6c -= abs(o->field_5c);
        if (o->field_6c < 0)
            o->counter = o->yspeed;
        else
            o->counter = (o->field_5c + o->counter) & 0x3ff;
        if (o->counter < o->field_5c && players[0].standing_on == n) {
            players[0].yspeed = -8*65536;
            players[0].y -= 4*65536;
            if (players[0].in_tube == 0 && players[0].crushed_by == 0)
                if (players[0].xdir)
                    player_anim_set(&players[0], PLAYER_LEAP_FALL, 0);
                else
                    player_anim_set(&players[0], PLAYER_JUMP_FALL, 0);
        }
        if (o->counter > 0x1ff) {
            o->vy = -4*65536;
            o->y = o->y0 + (1024 - o->counter) * 10000 - 80*65536;
        } else {
            k = o->counter;
            o->y = o->y0 + k * 10000 - 80*65536;
            if (o->counter > 0x1e0 && o->field_64 == 0)
                o->field_64 = -1;
            if (o->counter > 200) {
                o->vy = 4*65536;
                objects_destroy_below(n);
            } else
                o->vy = 0;
        }
    } else
        o->vy = 0;
    if (players[0].crushed_by == n && players[0].standing_on != n && o->counter < 400
            && players[0].anim_frame < 4)
        players[0].anim_frame = o->counter * 2 / 200;
    if (o->field_64 < 0) {
        o->field_64--;
        k = o->field_64 / 4 + 2;
        if (k <= 0)
            k = -2 - o->field_64 / 4;
        if (k > 2) {
            k = 2;
            o->field_64 = 0;
        }
        o->frame = anims[o->anim].frames[k];
    } else if (o->field_64 > 0) {
        o->field_64++;
        k = o->field_64 / 4 + 2;
        if (k > 4)
            k = 8 - k;
        if (k < 2) {
            k = 2;
            o->field_64 = 0;
        }
        o->frame = anims[o->anim].frames[k];
    } else
        o->frame = anims[o->anim].frames[2];
    sprite_draw(o->x, o->y, 3, 0, 0, 0, o->frame);
    sprite_draw(o->x0, o->y0 - 10*65536, 3, 0, 9, 0, anims[o->anim].frames[7]);
    object_make_solid(n, o->x - 25*65536, o->y - 37*65536, 50, 100, 1);
}
