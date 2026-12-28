/* player.c: Player and camera.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "level.h"
#include "events.h"
#include "display.h"
#include "layers.h"
#include "menu.h"
#include "heap.h"
#include "netnode.h"
#include "masks.h"
#include "files.h"
#include "player.h"
#include "dialogs.h"
#include "stubs.h"
#include "sound.h"
#include "screen.h"
#include "anims.h"
#include "objects.h"
#include "particles.h"
#include "window.h"
#include "startup.h"
#include "input.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x4094b0: a player at its starting values */
void player_reset(int n)
{
    Player *p;

    p = &players[n];
    memset(p, 0, sizeof(Player));
    p->energy = ENERGY_FULL;
    p->lives = 5;
    p->health = 5;
    p->full_batteries = 15;
    p->super_batteries = 0;
    p->direction = 1;
    p->view_snap = 1;
}

/* 0x40be70: if player 0 overlaps objects[n] (> 7), trigger touch 0x40bd00 */
void player_check_touch(int n)
{
    if (player_object_overlap(&players[0], &objects[n]) > 7)
        player_touch_object(n, 0, 0);
}

/* 0x409510: reset per-player state fields */
void player_level_reset(int n)
{
    Player *p = &players[n];

    p->health = 5;
    p->energy = ENERGY_FULL;
    p->view_pan_dy = 0;
    p->view_pan_dx = 0;
    p->hurt_ticks = 0;
    p->jezus_ticks = -210;
    p->blink_ticks = -210;
    p->standing_on = 0;
    p->platform_kind = 0;
    p->idle_ticks = 0;
    p->view_snap = 1;
    cur_level.won = 0;
    cur_level.won_ticks = 0;
    p->left_limit = 0;
    p->belt_speed = 0;
    p->platform_vy = 0;
    p->view_pan_ticks = 0;
}

/* 0x401650: draw player n's view into the screen: layers, sprites, then what lies over them */
void player_view_draw(int n)
{
    Player *p = &players[n];
    RECT r;

    save_w = screen_width;
    save_h = screen_height;
    save_pixels = screen_pixels;
    sprite_drawers_install(screen_bpp);
    r.left = p->vp_x0;
    r.top = p->vp_y0;
    r.right = r.left + player_view_w;
    r.bottom = r.top + player_view_h;
    if (dword_4d7d00) {
        p->vp_x = p->vp_x0 + dword_4d7d00 / 2;
        p->vp_y = p->vp_y0 + dword_4d7d00 / 4;
        screen_width = player_view_w - dword_4d7d00;
        screen_height = (player_view_h - dword_4d7d00 / 2) & ~1;
        screen_pixels += screen_pitch * p->vp_y + p->vp_x;
        vp_bytes = (screen_height - 1) * screen_pitch + screen_width;
        vp_end = vp_bytes + screen_pixels - 1;
    } else {
        p->vp_x = p->vp_x0;
        p->vp_y = p->vp_y0;
        screen_width = player_view_w;
        screen_height = player_view_h;
        screen_pixels += screen_pitch * p->vp_y + p->vp_x;
        vp_bytes = (screen_height - 1) * screen_pitch + screen_width;
        vp_end = vp_bytes + screen_pixels - 1;
    }
    if (cur_level.won_ticks < 0x8000 && p->field_1c0 < 70) {
        screen_pixels += (p->vp_x << pixel_shift) - p->vp_x;
        layer_positions(n, p->view_x, p->view_y, &r);
        layers_draw(n, &r);
        hud_draw(n);
        if (p->field_1a4)
            nothing_401560(n);
    }
    screen_pixels = save_pixels;
    screen_height = save_h;
    screen_width = save_w;
}

/* 0x4097f0: draw player sprite */
void player_draw(int n)
{
    Player *p = &players[n];
    int y;

    if (p->state == PLAYER_TUBE_RISE)
        return;
    y = p->y;
    if (p->fly_cheat == -1)
        y += sine[(game_ticks * 12) & 0x3ff] * 8 - 0x80000;
    if ((p->blink_ticks ? ((time_ms() >> 7) & 1) : 1))
        sprite_draw(p->x, y, 3, p->direction, 0, 0, p->frame);
}

/* 0x409e30: handle player 0 death / respawn */
void player_death(int flag)
{
    players[0].xspeed = 0;
    players[0].yspeed = 0;
    players[0].accel = 0;
    players[0].accel_y = 0;
    if (players[0].energy < 0 && (players[0].anim_done || !flag) && players[0].jump) {
        if (players[0].lives < 0) {
            game_exit_state = EXIT_NO_LIVES;
            return;
        }
        if (players[0].state == PLAYER_DROWN) {
            player_anim_set(&players[0], PLAYER_DROWN_FADE, 0);
            return;
        }
        if (players[0].state == PLAYER_COLLAPSE) {
            player_anim_set(&players[0], PLAYER_FADE, 0);
            return;
        }
        players[0].x = players[0].start_x;
        players[0].y = players[0].start_y;
        players[0].crushed_by = 0;
        players[0].energy = ENERGY_FULL;
        players[0].in_water = 0;
        player_anim_set(&players[0], PLAYER_APPEAR, 0);
    }
}

/* 0x409f00: player n's input and animation: what the keys start, then a state per animation, its energy use and frame
 * LIKELY: the shot at a target keeps the byte offset of the object in a variable. With objects[k] the five addresses there have base and
 * index the other way round, in every other form tried (about 180). The helper only makes it readable */
void player_input_anim(int n)
{
    Player *p = &players[n];
    int drain, i, k;
    char ud;
    Object *o;

    if (p->state != PLAYER_SWAP_FULL && p->state != PLAYER_SWAP_SUPER) {
        if (p->in_tube > 0) {
            o = &objects[p->in_tube];
            p->xdir = 0;
            p->ydir = 0;
            p->xspeed = 0;
            p->accel = 0;
            p->accel_y = 0;
            p->standing_on = 0;
            p->platform_kind = 0;
            p->platform_vy = 0;
            p->belt_speed = 0;
            p->direction = 1;
            p->state = p->state_wanted;
            if (p->state == PLAYER_TUBE_IN) {
                p->x = o->x + 16*65536;
                p->y = o->y + 44*65536;
                if (p->anim_done) {
                    p->yspeed = -o->field_5c << 16;
                    player_anim_set(p, PLAYER_TUBE_RISE, ANIM_ONCE);
                }
            } else if (p->state == PLAYER_TUBE_RISE) {
                p->x = o->x + 23*65536;
                k = o->y - (o->xspeed << 16);
                p->yspeed = -o->field_5c << 16;
                if (p->y < k) {
                    player_anim_set(p, PLAYER_TUBE_OUT, 0);
                    p->yspeed = 0;
                }
            } else if (p->state == PLAYER_TUBE_OUT) {
                p->x = o->x + 23*65536;
                p->y = o->y - (o->xspeed + 39) * 65536;
                if (p->anim_frame == 10 && p->anim_ticks == 0)
                    sound_play(0, 0, SOUND_TUBE_OUT, 0, 0);
                p->yspeed = 0;
                if (p->anim_done) {
                    p->launch_ticks = 0;
                    p->yspeed = o->field_5c * -40000;
                    player_anim_set(p, PLAYER_JUMP_RISE, ANIM_ONCE);
                }
            } else {
                p->in_tube = 0;
                player_anim_set(p, PLAYER_REST, ANIM_REST);
            }
        } else if (p->crushed_by) {
            p->energy -= 350;
            if (p->standing_on)
                player_anim_set(p, PLAYER_CRUSHED_STANDING, 0);
            else if (objects[p->crushed_by].behavior == obj_stamper)
                player_anim_set(p, PLAYER_CRUSHED_STAMPER, 0);
            else
                player_anim_set(p, PLAYER_CRUSHED, 0);
            player_death(1);
        } else if (!p->grabbed_by && !p->station) {
            if (p->energy <= 0 && !p->free_below) {
                if (p->in_water > 0) {
                    if (p->state != PLAYER_DROWN && p->state != PLAYER_DROWN_FADE)
                        player_anim_set(p, PLAYER_DROWN, 0);
                    else
                        player_death(0);
                } else {
                    p->xspeed = 0;
                    p->accel = 0;
                    if (p->state != PLAYER_COLLAPSE && p->state != PLAYER_FADE) {
                        sound_play(0, 0, SOUND_COLLAPSE, 0, 0);
                        player_anim_set(p, PLAYER_COLLAPSE, 0);
                    } else {
                        player_death(1);
                    }
                }
            } else if (p->launch_ticks > 0) {
                p->launch_ticks--;
            } else if (p->fly_cheat) {
                p->direction = p->xdir;
                p->xspeed = p->xdir * (8*65536);
                p->yspeed = p->ydir * (8*65536);
            } else {
                if (p->xdir < 0) {
                    p->accel = -0x4000;
                    if (p->xspeed < 0)
                        p->direction = -1;
                } else if (p->xdir > 0) {
                    p->accel = 0x4000;
                    if (p->xspeed > 0)
                        p->direction = 1;
                } else {
                    p->accel = 0;
                }
                if (p->jump && !p->free_below && p->free_above && p->energy > 0) {
                    p->yspeed = -8*65536;
                    if (p->standing_on && objects[p->standing_on].behavior == obj_conveyor && p->belt_speed)
                        p->yspeed = -10*65536;
                    sound_play(0, 0, SOUND_JUMP, 0x20, 0);
                    if (p->xdir) {
                        player_anim_set(p, PLAYER_LEAP_START, ANIM_KEEP_FRAME);
                    } else {
                        player_anim_set(p, PLAYER_JUMP_START, ANIM_KEEP_FRAME);
                        p->yspeed += 65536;
                    }
                    if (p->in_water) {
                        p->xspeed = 0;
                        p->yspeed += 2*65536;
                    }
                    p->energy -= 17;
                }
                if (p->fire && !p->free_below && p->energy > 0
                    && ((boss_present && p->super_batteries > 0) || (!boss_present && p->full_batteries > 0))) {
                    k = object_find_nearest(p->x, p->y, 8100, EVENT_BATTERY_HOLDER, STATE_IDLE);
                    if (k > 0) {
                        int off = k * sizeof(Object);

                        if (p->direction == object_at(off)->direction
                            && ((object_at(off)->direction > 0 && p->x < object_at(off)->x - 8*65536)
                                || (object_at(off)->direction < 0 && p->x > object_at(off)->x + 8*65536))) {
                            object_at(off)->state = STATE_ACTION;
                            object_at(off)->counter = -40;
                            if (boss_present) {
                                player_anim_set(p, PLAYER_SWAP_SUPER, 0);
                                p->super_batteries--;
                            } else {
                                player_anim_set(p, PLAYER_SWAP_FULL, 0);
                                p->full_batteries--;
                            }
                            p->energy -= 140;
                            p->empty_batteries++;
                        }
                    }
                }
            }
        } else if (p->grabbed_by && p->station) {
            p->station = 0;
        }
    }
    ud = p->ydir << 4;
    if (!ud) {
        if (p->look_y > 8)
            p->look_y -= 8;
        else if (p->look_y < -8)
            p->look_y += 8;
        else
            p->look_y = 0;
    }
    if (p->in_tube < 0)
        p->in_tube = 0;
    if (p->blink_ticks > 0)
        p->blink_ticks--;
    else if (p->blink_ticks < 0)
        p->blink_ticks++;
    if (p->hurt_ticks > 0)
        p->hurt_ticks--;
    p->anim_period = 7;
    p->state = p->state_wanted;
    p->anim = anim_sets[SET_PLAYER] + p->state;
    drain = 0;
    switch (p->state) {
    case PLAYER_FADE:
    case PLAYER_DROWN_FADE:
        if (p->anim_done) {
            p->x = p->start_x;
            p->y = p->start_y;
            p->crushed_by = 0;
            p->energy = ENERGY_FULL;
            p->in_water = 0;
            player_anim_set(p, PLAYER_APPEAR, 0);
        }
        break;
    case PLAYER_APPEAR:
        if (!p->anim_done)
            break;
        player_anim_set(p, PLAYER_STAND, 0);
        break;
    case PLAYER_TUBE_RISE:
    case PLAYER_TUBE_OUT:
    case PLAYER_TUBE_IN:
        break;
    case PLAYER_CHARGE:
        if (p->energy < ENERGY_FULL)
            p->energy += 70;
        k = p->energy;
        p->anim_frame = k / 700 + (((unsigned)game_ticks >> 2) & 1);
        if (p->anim_frame < 0)
            p->anim_frame = 0;
        else if (p->anim_frame > 9)
            p->anim_frame = 9;
        p->frame = anims[p->anim].frames[p->anim_frame];
        if (k < ENERGY_FULL)
            return;
        p->energy = ENERGY_FULL;
        p->station = 0;
        player_anim_set(p, PLAYER_REST, ANIM_REST);
        break;
    case PLAYER_GRABBED_RED:
        p->anim_sound_channel = sound_loop(0, 0, SOUND_GRABBED, 0, 0, p->anim_sound_channel);
        p->anim_period = 7;
        if (p->anim_done) {
            p->grabbed_by = 0;
            player_anim_set(p, PLAYER_REST, ANIM_REST);
        }
        break;
    case PLAYER_GRABBED_ORANGE:
        p->anim_sound_channel = sound_loop(0, 0, SOUND_GRABBED, 0, 0, p->anim_sound_channel);
        p->anim_period = 7;
        if (p->anim_done) {
            p->grabbed_by = 0;
            player_anim_set(p, PLAYER_REST, ANIM_REST);
        }
        break;
    case PLAYER_CRUSHED_STANDING:
        p->y = objects[p->crushed_by].y0 - 130*65536;
        p->anim_period = 14;
        break;
    case PLAYER_CRUSHED_STAMPER:
    case PLAYER_CRUSHED:
        p->anim_period = 7;
        break;
    case PLAYER_TONGUE_START:
        p->anim_period = 4;
        if (p->anim_done) {
            p->idle_ticks = 1;
            player_anim_set(p, PLAYER_TONGUE, ANIM_ONCE);
        }
        break;
    case PLAYER_TONGUE:
        p->anim_period = 4;
        p->idle_ticks++;
        if (any_key((InputBits *)((char *)p + 0x1d0)) || p->idle_ticks >= anims[p->anim].count * 12)
            player_anim_set(p, PLAYER_IDLE_END, 0);
        break;
    case PLAYER_DANCE_START:
        p->anim_period = 4;
        if (p->anim_done) {
            p->idle_ticks = 1;
            player_anim_set(p, PLAYER_DANCE, ANIM_ONCE);
        }
        break;
    case PLAYER_DANCE:
        p->anim_period = 4;
        p->idle_ticks++;
        if (any_key((InputBits *)((char *)p + 0x1d0)) || p->idle_ticks >= anims[p->anim].count * 12)
            player_anim_set(p, PLAYER_IDLE_END, 0);
        break;
    case PLAYER_POSE:
        if (p->anim_ticks == 0) {
            if (p->anim_frame == 11)
                sound_play(0, 0, SOUND_POSE_1, 0, 0);
            else if (p->anim_frame == 15 || p->anim_frame == 35)
                sound_play(0, 0, SOUND_POSE_2, 0, 0);
        }
        p->anim_period = 3;
        if (p->anim_done) {
            player_anim_choose(p);
        } else if (!any_key((InputBits *)((char *)p + 0x1d0))) {
            if (p->anim_frame > 8 && p->anim_frame < 40)
                p->xspeed = -p->direction << 16;
        } else {
            p->xspeed = 0;
            player_anim_choose(p);
        }
        break;
    case PLAYER_SWAP_FULL:
    case PLAYER_SWAP_SUPER:
        p->xspeed = 0;
        p->yspeed = 0;
        p->anim_period = 2;
        if (p->anim_done)
            player_anim_choose(p);
        break;
    case PLAYER_FLOAT:
        p->anim_sound_channel = sound_loop(0, 0, SOUND_SWIM, 0, 0, p->anim_sound_channel);
        drain = 25;
        player_anim_choose(p);
        break;
    case PLAYER_SWIM:
        p->anim_sound_channel = sound_loop(0, 0, SOUND_SWIM, 0, 0, p->anim_sound_channel);
        drain = 25;
        player_anim_choose(p);
        break;
    case PLAYER_FALL_NEAR_WATER:
        p->anim_period = 7;
        if (p->in_water > 0)
            player_anim_set(p, PLAYER_SPLASH, 0);
        else if (p->standing_on || !p->near_water || !p->free_below)
            player_anim_choose(p);
        break;
    case PLAYER_SPLASH:
        p->anim_period = 3;
        if (p->anim_done) {
            if (p->xspeed == 0)
                player_anim_set(p, PLAYER_SWIM, ANIM_ONCE);
            else
                player_anim_set(p, PLAYER_FLOAT, ANIM_ONCE);
        }
        break;
    case PLAYER_DROWN:
        p->anim_sound_channel = sound_loop(0, 0, SOUND_DROWN, 0, 0, p->anim_sound_channel);
        player_death(1);
        break;
    case PLAYER_YAWN:
        if (p->anim_frame == 8 && p->anim_ticks == 0)
            sound_play(0, 0, SOUND_YAWN, 0, 0);
        player_anim_choose(p);
        break;
    case PLAYER_TIRED:
        if (p->anim_frame == 8 && p->anim_ticks == 0)
            sound_play(0, 0, SOUND_YAWN, 0, 0);
        player_anim_choose(p);
        break;
    case PLAYER_TEETER:
        player_anim_choose(p);
        if (!p->at_ledge)
            player_anim_set(p, PLAYER_REST, ANIM_REST);
        break;
    case PLAYER_START_WALK:
    case PLAYER_START_TIRED:
    case PLAYER_START_RUN:
        p->anim_period = 3;
        if (p->anim_done) {
            p->resting = 0;
            player_anim_set(p, 0, ANIM_WALK);
        }
        break;
    case PLAYER_LEAP_START:
        drain = 3;
        p->anim_period = 3;
        if (p->anim_done)
            player_anim_set(p, PLAYER_LEAP_RISE, ANIM_ONCE);
        break;
    case PLAYER_LEAP_RISE:
        drain = 4;
        if (p->yspeed >= -0x10000)
            player_anim_set(p, PLAYER_LEAP_TURN, 0);
        break;
    case PLAYER_LEAP_TURN:
        drain = 1;
        p->anim_period = 3;
        if (p->anim_done) {
            if (p->near_water > 0)
                player_anim_set(p, PLAYER_FALL_NEAR_WATER, 0);
            else
                player_anim_set(p, PLAYER_LEAP_FALL, 0);
        }
        break;
    case PLAYER_LEAP_FALL:
        drain = -1;
        if (p->near_water > 0) {
            player_anim_set(p, PLAYER_FALL_NEAR_WATER, 0);
        } else if (p->in_water > 0) {
            player_anim_set(p, PLAYER_SPLASH, 0);
        } else if (!p->free_below) {
            if (p->xspeed == 0)
                player_anim_set(p, PLAYER_LEAP_LAND, 0);
            else
                player_anim_set(p, 0, ANIM_WALK);
        }
        break;
    case PLAYER_JUMP_START:
        drain = 3;
        p->anim_period = 3;
        if (p->anim_done)
            player_anim_set(p, PLAYER_JUMP_RISE, ANIM_ONCE);
        break;
    case PLAYER_JUMP_RISE:
        drain = 4;
        if (p->yspeed >= -0x10000)
            player_anim_set(p, PLAYER_JUMP_TURN, 0);
        break;
    case PLAYER_JUMP_TURN:
        drain = 1;
        p->anim_period = 3;
        if (p->anim_done) {
            if (p->near_water > 0)
                player_anim_set(p, PLAYER_FALL_NEAR_WATER, 0);
            else
                player_anim_set(p, PLAYER_JUMP_FALL, 0);
        }
        break;
    case PLAYER_JUMP_FALL:
        drain = -1;
        if (p->near_water > 0) {
            player_anim_set(p, PLAYER_FALL_NEAR_WATER, 0);
        } else if (p->in_water > 0) {
            player_anim_set(p, PLAYER_FALL_NEAR_WATER, 0);
        } else if (!p->free_below) {
            if (p->xspeed == 0)
                player_anim_set(p, PLAYER_JUMP_LAND, 0);
            else
                player_anim_set(p, 0, ANIM_WALK);
        }
        break;
    case PLAYER_JUMP_LAND:
        p->anim_period = 3;
    case PLAYER_LEAP_LAND:
        drain = -1;
        if (p->xspeed)
            player_anim_set(p, 0, ANIM_WALK);
        else if (p->anim_done)
            player_anim_set(p, 0, ANIM_REST);
        break;
    case PLAYER_WALK_TIRED:
        p->anim_period = 6;
        drain = 1;
        player_anim_choose(p);
        break;
    case PLAYER_WALK:
        p->anim_period = 9 - (p->xspeed > 0 ? p->xspeed : -p->xspeed) / 65536;
        drain = 1;
        player_anim_choose(p);
        break;
    case PLAYER_RUN:
        p->anim_period = 9 - (p->xspeed > 0 ? p->xspeed : -p->xspeed) / 65536;
        drain = 1;
        player_anim_choose(p);
        break;
    case PLAYER_IDLE_END:
    case PLAYER_STOP_SLOW:
    case PLAYER_STOP:
    case PLAYER_STOP_FAST:
        p->anim_period = 3;
        if (p->anim_done)
            player_anim_choose(p);
        break;
    case PLAYER_COLLAPSE:
        p->anim_period = 10;
        if (p->anim_frame == 19 && p->anim_ticks == 0)
            sound_play(0, 0, SOUND_COLLAPSE_END, 0, 0);
        player_death(1);
        break;
    case PLAYER_LOOK_UP:
        if (p->anim_done)
            player_anim_set(p, PLAYER_LOOK_UP_HOLD, ANIM_ONCE);
        break;
    case PLAYER_LOOK_UP_HOLD:
        if (p->look_y > 0)
            p->look_y -= 4;
        else if (p->look_y > -150)
            p->look_y -= 4;
        if (ud > -16)
            player_anim_set(p, PLAYER_STAND, 0);
        player_anim_choose(p);
        break;
    case PLAYER_LOOK_UP_END:
        p->look_y /= 2;
        if (p->anim_done) {
            p->look_y = 0;
            player_anim_set(p, PLAYER_REST, 0);
        }
        if (p->ydir > -1)
            player_anim_set(p, PLAYER_STAND, 0);
        break;
    case PLAYER_LOOK_DOWN:
        if (p->anim_done)
            player_anim_set(p, PLAYER_LOOK_DOWN_HOLD, ANIM_ONCE);
        break;
    case PLAYER_LOOK_DOWN_HOLD:
        if (p->look_y < 0)
            p->look_y += 8;
        else if (p->look_y < 150)
            p->look_y += 4;
        if (ud < 16)
            player_anim_set(p, PLAYER_STAND, 0);
        player_anim_choose(p);
        break;
    case PLAYER_LOOK_DOWN_END:
        p->look_y /= 2;
        if (p->anim_done) {
            p->look_y = 0;
            player_anim_set(p, PLAYER_REST, 0);
        }
        if (p->ydir < 1)
            player_anim_set(p, PLAYER_STAND, 0);
        break;
    case PLAYER_SHOCKED:
        if (p->hurt_ticks)
            break;
    case PLAYER_STAND:
    case PLAYER_REST:
    case PLAYER_REST_BLINK:
        player_anim_choose(p);
        break;
    default:
        player_anim_set(p, PLAYER_STAND, 0);
        break;
    }
    if (players[0].smoke_cheat) {
        i = (rnd() & 7) + 4;
        do {
            particle_spawn_3((((rnd() & 0x1f) - 15) * 65536) + players[0].x, players[0].y - (rnd() & 7) * 65536);
        } while (--i > 0);
    }
    if (drain >= 0) {
        if (drain == 0) {
            if (game_ticks & 1)
                p->energy--;
        } else {
            p->energy -= drain;
        }
    }
    if (p->energy_prev > 0 && p->energy <= 0) {
        p->energy = -1;
        p->lives--;
    }
    p->energy_prev = p->energy;
    p->anim_ticks++;
    if (p->anim_ticks > p->anim_period) {
        p->anim_ticks = 0;
        p->anim_frame++;
        if (p->anim == anim_sets[SET_PLAYER] + PLAYER_RUN || p->anim == anim_sets[SET_PLAYER] + PLAYER_WALK || p->anim == anim_sets[SET_PLAYER] + PLAYER_WALK_TIRED) {
            if (p->anim_frame == 4)
                sound_play(0, 0, SOUND_STEP_1, 0x10, 0);
            else if (p->anim_frame == 8)
                sound_play(0, 0, SOUND_STEP_2, 0x10, 0);
        }
        if (p->anim_frame >= anims[p->anim].count) {
            if (p->anim_once == 0) {
                p->anim_frame = anims[p->anim].count - 1;
                p->anim_done++;
            } else {
                p->anim_frame = 0;
                p->anim_done++;
            }
        }
    } else if (p->anim_frame >= anims[p->anim].count) {
        p->anim_frame = 0;
    }
    p->frame = anims[p->anim].frames[p->anim_frame];
}

/* 0x408b50: scan event map for start positions (0x1d) and place player */
void player_find_start(int player_idx)
{
    StartPos *positions;
    int count;
    int y, x;

    positions = (StartPos *)pool_begin(0, 0x4000);
    players[player_idx].start_y = 0xffe00000;
    players[player_idx].y = 0xffe00000;
    players[player_idx].start_x = 0xa00000;
    players[player_idx].x = 0xa00000;
    count = 0;
    for (y = 0; y <= cur_level.map_h; y++) {
        for (x = 0; x <= cur_level.map_w; x++) {
            if ((unsigned char)event_map_rows[y][x] == EVENT_START && count < 2048) {
                log_printf("found (%i,%i)", x, y);
                positions[count].x = x << 21;
                positions[count].y = y << 21;
                count++;
            }
        }
    }
    if (count == 0) {
        error_dialog("No Start positions found!");
        return;
    }
    {
        int pick = player_idx % count;
        players[player_idx].x = players[player_idx].start_x = positions[pick].x;
        players[player_idx].y = players[player_idx].start_y = positions[pick].y;
    }
}

/* 0x40bbe0: check solid floor ahead of player 0 and no nearby platform objects */
int player_floor_ahead(void)
{
    int ok = 0;
    int px, py, step, i;

    if (players[0].free_below == 0 && players[0].platform_kind == 0) {
        px = (players[0].x / 65536 - 20) << 16;
        py = (players[0].y / 65536 + 46) << 16;
        step = (-players[0].direction) << 16;
        for (i = 0; i < 88; i++) {
            if (!mask_solid_at(px, py))
                goto done;
            px += step;
        }
        for (i = 1; i < object_count; i++) {
            if (objects[i].behavior == obj_stamper_long || objects[i].behavior == obj_stamper) {
                int dx = (players[0].x - objects[i].x) / 65536;
                int dx2 = dx * dx;
                if (dx2 < 0x10000) {
                    int dy = (players[0].y - objects[i].y) / 65536;
                    if (dy * dy + dx2 < 0x10000)
                        goto done;
                }
            }
        }
        ok = 1;
    }
done:
    return ok;
}

/* 0x409c00: select and trigger player animation based on movement, water, and input */
void player_anim_choose(Player *p)
{
    PlayerInput2 *in = (PlayerInput2 *)((char *)p + 0x1d0);

    if (p->hurt_ticks != 0)
        return;

    if (p->in_water > 0) {
        if (p->yspeed > 0x10000) {
            player_anim_set(p, PLAYER_FALL_NEAR_WATER, ANIM_ONCE);
            return;
        }
        if (!in->jump) {
            if (p->xspeed == 0)
                player_anim_set(p, PLAYER_SWIM, ANIM_ONCE);
            else
                player_anim_set(p, PLAYER_FLOAT, ANIM_ONCE);
            return;
        }
        if (in->xdir != 0)
            player_anim_set(p, PLAYER_LEAP_START, 0);
        else
            player_anim_set(p, PLAYER_JUMP_START, 0);
        return;
    } else {
        int f7c = *(int *)((char *)p + 0x7c);
        if (f7c != 0) {
            if (f7c < 0) {
                if (!in->jump && in->xdir == 0 && in->ydir <= 0)
                    return;
                player_anim_set(p, PLAYER_LOOK_UP_END, 0);
                return;
            }
            if (f7c > 0) {
                if (!in->jump && in->xdir == 0 && in->ydir >= 0)
                    return;
                player_anim_set(p, PLAYER_LOOK_DOWN_END, 0);
                return;
            }
            return;
        }
        if (in->jump) {
            if (in->xdir != 0)
                player_anim_set(p, PLAYER_LEAP_START, 0);
            else
                player_anim_set(p, PLAYER_JUMP_START, 0);
            return;
        }
        if (in->xdir != 0) {
            if (p->free_below == 0) {
                if (in->xdir > 0 && *(int *)((char *)p + 0xb8) != 0) {
                    if (p->xspeed < -0x20000) {
                        player_anim_set(p, 0, ANIM_STOP);
                        return;
                    }
                    player_anim_set(p, 0, ANIM_WALK | ANIM_KEEP_FRAME);
                    return;
                }
                if (in->xdir < 0 && *(int *)((char *)p + 0xb4) != 0) {
                    if (p->xspeed > 0x20000) {
                        player_anim_set(p, 0, ANIM_STOP);
                        return;
                    }
                    player_anim_set(p, 0, ANIM_WALK | ANIM_KEEP_FRAME);
                    return;
                }
                player_anim_set(p, 0, ANIM_REST | ANIM_KEEP_FRAME);
                return;
            }
            player_anim_set(p, PLAYER_LEAP_FALL, 0);
            return;
        }
        if (p->free_below != 0) {
            if (p->xspeed != 0)
                player_anim_set(p, PLAYER_LEAP_FALL, 0);
            else
                player_anim_set(p, PLAYER_JUMP_FALL, 0);
            return;
        }
        {
            int sp = p->xspeed / 0x10000;
            if (sp <= 0)
                sp = -(p->xspeed / 0x10000);
            if (sp > 2) {
                player_anim_set(p, 0, ANIM_STOP | ANIM_KEEP_FRAME);
                return;
            }
        }
        if (in->ydir < 0) {
            player_anim_set(p, PLAYER_LOOK_UP, 0);
            return;
        }
        if (in->ydir > 0) {
            player_anim_set(p, PLAYER_LOOK_DOWN, 0);
            return;
        }
        player_anim_set(p, 0, ANIM_REST | ANIM_KEEP_FRAME);
    }
}

/* 0x40f2a0: poll joystick and keyboard input into player p_idx's input bitfield */
void player_input_poll(int p_idx)
{
    PlayerInput2 *in = (PlayerInput2 *)((char *)&players[p_idx] + 0x1d0);

    *(unsigned char *)in = 0;
    in->fire = 0;
    in->enter = 0;
    in->jump = 0;
    in->shift = 0;
    in->pad5 = 0;
    if (joystick_found) {
        int dt = game_ticks - joy_ok[0][1];
        if (dt <= 0)
            dt = joy_ok[0][1] - game_ticks;
        if (dt > 2 || game_paused) {
            JoyState js;
            memset(&js, 0, sizeof(js));
            joystick_poll(0, &js);
            joy_ok[0][1] = game_ticks;
            joy_ok[0][5] = (js.x < -16000) ? -1 : (js.x > 16000);
            joy_ok[0][6] = (js.y < -16000) ? -1 : (js.y > 16000);
            joy_ok[0][7] = js.buttons;
        }
        in->xdir = 0;
        if (joystick_action_held(p_idx, 4))
            in->xdir = -1;
        if (joystick_action_held(p_idx, 6))
            in->xdir = 1;
        in->ydir = 0;
        if (joystick_action_held(p_idx, 2))
            in->ydir = 1;
        if (joystick_action_held(p_idx, 0))
            in->ydir = -1;
        in->fire = joystick_action_held(p_idx, 8);
        in->jump = joystick_action_held(p_idx, 12);
        in->enter = joystick_action_held(p_idx, 10);
        in->shift = joystick_action_held(p_idx, 14);
        if ((joy_ok[0][7] & 0x100) == 0x100) {
            if (!(joy_ok[0][0] & 0x100))
                game_paused = !game_paused;
            joy_ok[0][0] |= 0x100;
        } else {
            joy_ok[0][0] &= 0xff;
        }
    }
    if (key_set) {
        if (action_held(p_idx, 4))
            in->xdir = -1;
        if (action_held(p_idx, 6))
            in->xdir = 1;
        if (action_held(p_idx, 0))
            in->ydir = -1;
        if (action_held(p_idx, 2))
            in->ydir = 1;
        if (action_held(p_idx, 8))
            in->fire = 1;
        if (action_held(p_idx, 10))
            in->enter = 1;
        if (action_held(p_idx, 12))
            in->jump = 1;
        if (action_held(p_idx, 14))
            in->shift = 1;
    }
    if (in->fire) {
        if (game_paused) {
            game_paused = 0;
            dword_452280 = 1;
        }
        if (dword_452280)
            in->fire = 0;
    } else {
        dword_452280 = 0;
    }
}

/* 0x40bd00: player a touches object n: an enemy (class 0), a hazard (2) or an item (5); returns what happened */
int player_touch_object(int n, int a, int b)
{
    Object *o = &objects[n];
    int sound = 0;
    Player *p = &players[a];
    int ret = 0;
    unsigned char k = o->kind & 0xf;

    if ((o->kind & 0xf) == KIND_ENEMY) {
        ((void (*)(int, int))nothing_401560)(a, n);
        ret = 7;
    } else if (k == KIND_HAZARD) {
        players[0].energy -= 1400;
        players[0].hurt_ticks = 35;
        ret = 8;
        sound_play(0, 0, SOUND_BALL_HIT, 0, 0);
        o->state = STATE_EXPLODE;
        player_anim_set(&players[0], PLAYER_SHOCKED, ANIM_ONCE);
    } else if (k == KIND_SPECIAL) {
        ret = 0;
    } else if (k == KIND_PICKUP) {
        switch (o->event) {
        case EVENT_SUCKER_ORANGE:
            break;
        case EVENT_HEAD:
            sound = SOUND_HEAD;
            p->lives++;
            o->state = STATE_WAIT;
            o->kind = KIND_TAKEN;
            break;
        case EVENT_FULL_BATTERY:
            p->full_batteries++;
            sound = SOUND_FULL_BATTERY;
            o->state = STATE_WAIT;
            o->kind = KIND_TAKEN;
            break;
        case EVENT_SUPER_BATTERY:
            p->super_batteries++;
            o->state = STATE_WAIT;
            o->kind = KIND_TAKEN;
            sound = SOUND_SUPER_BATTERY;
            break;
        }
        ret = 9;
        if (sound)
            sound_play(o->x, o->y, sound, 0, 0);
    }
    return ret;
}

/* 0x409880: ask for animation a of player p; b: 1 play once, 2 keep the frame, 4 stop resting, 8 by speed, 0x10 resting */
void player_anim_set(Player *p, int a, int b)
{
    int speed, r;

    if (a == p->state)
        return;
    p->prev_state = p->state;
    p->state_wanted = a;
    if (b & ANIM_ONCE)
        p->anim_once = 1;
    else
        p->anim_once = 0;
    if (!(b & ANIM_KEEP_FRAME)) {
        p->anim_frame = 0;
        p->anim_ticks = 0;
        p->anim_done = 0;
    }
    if (b & ANIM_WALK) {
        if (p->resting) {
            if (p->energy <= ENERGY_LOW)
                p->state_wanted = PLAYER_START_TIRED;
            else
                p->state_wanted = p->energy <= ENERGY_HALF ? PLAYER_START_WALK : PLAYER_START_RUN;
            p->resting = 0;
            p->anim_frame = 0;
            p->anim_ticks = 0;
            p->anim_once = 0;
        } else {
            p->resting = 0;
            if (p->energy <= ENERGY_LOW)
                p->state_wanted = PLAYER_WALK_TIRED;
            else
                p->state_wanted = p->energy <= ENERGY_HALF ? PLAYER_WALK : PLAYER_RUN;
            if (p->state_wanted != p->state) {
                p->anim_frame = 0;
                p->anim_ticks = 0;
            }
            p->anim_once = 1;
        }
    }
    if (b & ANIM_STOP) {
        speed = p->xspeed / 65536 > 0 ? p->xspeed / 65536 : -(p->xspeed / 65536);
        if (p->free_below) {
            if (p->xspeed)
                player_anim_set(p, PLAYER_LEAP_FALL, 0);
            else
                player_anim_set(p, PLAYER_JUMP_FALL, 0);
        } else if (p->state != PLAYER_STOP_SLOW && p->state != PLAYER_STOP && p->state != PLAYER_STOP_FAST && p->state != PLAYER_REST) {
            if (speed >= 6) {
                p->state_wanted = PLAYER_STOP_FAST;
                sound_play(0, 0, SOUND_BRAKE, 0x14, 0);
            } else if (speed >= 4) {
                p->state_wanted = PLAYER_STOP;
            } else if (speed >= 2) {
                p->state_wanted = PLAYER_STOP_SLOW;
            } else {
                p->resting = 1;
                p->state_wanted = PLAYER_REST;
            }
            p->anim_frame = 0;
            p->anim_ticks = 0;
            p->anim_once = 0;
        }
    }
    if (b & ANIM_REST) {
        if (p->resting == 0) {
            p->idle_state = PLAYER_TIRED;
            p->anim_once = 0;
            if (p->at_ledge) {
                p->idle_state = PLAYER_TEETER;
                p->anim_once = 1;
            } else if (p->energy > ENERGY_LOW) {
                p->idle_state = PLAYER_STAND;
            }
            p->resting = 1;
            p->anim_frame = 0;
            p->anim_ticks = 0;
            p->idle_ticks = 0;
        } else {
            p->anim_once = 1;
            p->idle_ticks++;
            if (p->energy <= ENERGY_LOW) {
                p->idle_state = PLAYER_TIRED;
            } else if (p->anim_done) {
                r = rnd() & 0x3f;
                p->anim_done = 0;
                if (r > 0x32) {
                    p->idle_state = PLAYER_REST;
                } else if (p->idle_ticks > 0x46) {
                    if (r < 10) {
                        p->idle_state = PLAYER_TONGUE_START;
                        sound_play(p->x, p->y, SOUND_TONGUE, 0, 0);
                    } else if (r < 20) {
                        p->idle_state = PLAYER_DANCE_START;
                        sound_play(p->x, p->y, SOUND_DANCE, 0, 0);
                    } else if (r < 30 && player_floor_ahead()) {
                        p->idle_state = PLAYER_POSE;
                    } else {
                        p->idle_state = PLAYER_REST_BLINK;
                    }
                } else {
                    p->idle_state = PLAYER_REST_BLINK;
                }
            } else if (p->at_ledge == 0 && p->idle_state == PLAYER_TEETER) {
                p->idle_state = PLAYER_REST;
            }
        }
        p->state_wanted = p->idle_state;
    }
}

/* 0x401570 */
void player_tick(int n)
{
    if (flag_4b1120)
        camera_move(n);
    player_move(n);
    player_input_anim(n);
    nothing_401560(n);
    camera_move(n);
}

/* 0x401000: move player n's camera: over the level at the start and the end, behind the player otherwise.
 * The volatile reads are ours: view_x and view_y are taken last in the four / 32 sums, and only this form gives that. */
void camera_move(int n)
{
    int step = 0x10000;
    Player *p = &players[n];
    int w = player_view_w - dword_4d7d00;
    int goal = 0;
    int h = player_view_h - dword_4d7d00 / 2;

    if (cur_level.won) {
        if (cur_level.won_ticks < 0x40) {
            p->view_x += (p->x - w * 0x8000 - p->view_x) / 4;
            p->view_y += (p->y - h * 0x8000 - p->view_y) / 4;
        } else {
            p->view_x = p->x - w * 0x8000;
            p->view_y = p->y - h * 0x8000;
        }
        if (p->view_x < 0)
            p->view_x = 0;
        else if (p->view_x > cur_level.fx_w - w * 65536)
            p->view_x = cur_level.fx_w - w * 65536;
        if (p->view_y < 0)
            p->view_y = 0;
        else if (p->view_y > cur_level.fx_h - h * 65536)
            p->view_y = cur_level.fx_h - h * 65536;
        return;
    } else if (p->view_pan_ticks) {
        if (p->view_pan_ticks < 0) {
            if (p->view_pan_ticks <= -100) {
                p->view_pan_ticks = -31;
                p->view_pan_dx = (p->x - w * 0x8000 - *(volatile int *)&p->view_x) / 32;
                p->view_pan_dy = (p->y - h * 0x8000 - *(volatile int *)&p->view_y) / 32;
            } else {
                p->view_pan_ticks++;
                p->view_x += p->view_pan_dx;
                p->view_y += p->view_pan_dy;
            }
        } else if (p->view_pan_ticks == 1) {
            p->view_pan_ticks = 2;
            p->view_pan_dx = (p->view_pan_dx - w * 0x8000 - *(volatile int *)&p->view_x) / 32;
            p->view_pan_dy = (p->view_pan_dy - h * 0x8000 - *(volatile int *)&p->view_y) / 32;
        } else if (p->view_pan_ticks > 1) {
            p->view_pan_ticks++;
            if (p->view_pan_ticks < 33) {
                p->view_x += p->view_pan_dx;
                p->view_y += p->view_pan_dy;
            }
        }
        if (p->view_x < 0)
            p->view_x = 0;
        else if (p->view_x > cur_level.fx_w - w * 65536)
            p->view_x = cur_level.fx_w - w * 65536;
        if (p->view_y < 0)
            p->view_y = 0;
        else if (p->view_y > cur_level.fx_h - h * 65536)
            p->view_y = cur_level.fx_h - h * 65536;
        return;
    }
    if (p->xspeed > 0x8000) {
        if (p->field_0d0 > 0) {
            goal = p->xspeed * 8;
            if (p->look_ahead_x < 0)
                step = 0x20000;
        } else {
            step = p->direction < 0 ? 0x40000 : 0x20000;
        }
    } else if (p->xspeed < -0x8000) {
        if (p->field_0d0 < 0) {
            goal = p->xspeed * 8;
            if (p->look_ahead_x > 0)
                step = 0x20000;
        } else {
            step = p->direction > 0 ? 0x40000 : 0x20000;
        }
    }
    if (p->look_ahead_x == 0) {
        if ((goal > 0 ? goal : -goal) < step * 2)
            goal = 0;
    }
    if (p->look_ahead_x < goal) {
        p->look_ahead_x += step;
        if (p->look_ahead_x > goal)
            p->look_ahead_x = goal;
    } else if (p->look_ahead_x > goal) {
        p->look_ahead_x -= step;
        if (p->look_ahead_x < goal)
            p->look_ahead_x = goal;
    }
    if (p->shake_ticks > 0) {
        p->shake_ticks--;
        p->shake_x = (rnd() & 0x7fff) * 4;
        p->shake_y = (rnd() & 0x7fff) * p->shake_ticks * 4;
    } else if (p->shake_ticks < 0) {
        if (p->look_y == 0) {
            p->shake_ticks++;
            p->shake_x = (rnd() & 0x7fff) * 4;
            p->shake_y = (rnd() & 0x7fff) * p->shake_ticks * 4;
        }
    } else {
        p->shake_x = 0;
        p->shake_y = 0;
    }
    p->view_x = p->shake_x - (w << 15) + p->x + p->look_ahead_x;
    if (!p->left_limit) {
        if (p->view_x < 0)
            p->view_x = 0;
        else if (p->view_x > cur_level.fx_w - w * 65536 + 0x10000)
            p->view_x = cur_level.fx_w - w * 65536 + 0x10000;
    } else {
        if (p->view_left_limit > cur_level.fx_w - w * 65536)
            p->view_left_limit = cur_level.fx_w - w * 65536;
        if (p->view_left_limit < p->left_limit - 0x10000)
            p->view_left_limit += 0x10000;
        else
            p->view_left_limit = p->left_limit;
        if (p->view_x < p->view_left_limit)
            p->view_x = p->view_left_limit;
        else if (p->view_x > cur_level.fx_w - w * 65536 + 0x10000)
            p->view_x = cur_level.fx_w - w * 65536 + 0x10000;
    }
    step = 0x10000;
    goal = 0;
    if (p->yspeed > 0x10000) {
        goal = p->yspeed * 4;
        if (p->look_ahead_y < 0)
            step = 0x20000;
    } else if (p->yspeed < -0x10000) {
        goal = p->yspeed * 4;
        if (p->look_ahead_y > 0)
            step = 0x20000;
    }
    if (p->look_ahead_y < goal) {
        p->look_ahead_y += step;
        if (p->look_ahead_y > goal)
            p->look_ahead_y = goal;
    } else if (p->look_ahead_y > goal) {
        p->look_ahead_y -= step;
        if (p->look_ahead_y < goal)
            p->look_ahead_y = goal;
    }
    p->look_ahead_y = 0;
    p->view_y = ((p->look_y - h / 2) << 16) + p->shake_y + p->y + p->look_ahead_y;
    if (p->view_y < 0)
        p->view_y = 0;
    else if (p->view_y > cur_level.fx_h - h * 65536 + 0x10000)
        p->view_y = cur_level.fx_h - h * 65536 + 0x10000;
    if (!p->view_snap) {
        p->view_x = p->prev_view_x / 2 + p->view_x / 2;
        p->view_y = p->prev_view_y / 2 + p->view_y / 2;
    } else {
        p->view_snap--;
    }
    p->prev_view_x = p->view_x;
    p->prev_view_y = p->view_y;
}

/* 0x40af90: move player n: speed limits, the water, the platform stood on, then the level's masks in 8 small steps */
void player_move(int n)
{
    int dy;
    int x;
    int ty;
    int dx;
    int nx;
    int tx;
    int hit;
    int i;
    int dyt;
    int y;
    int v;
    int ny;
    int max;
    Player *p = &players[n];

    if (p->crushed_by)
        return;
    if (p->accel == 0) {
        if (p->xspeed > 0x4000)
            p->xspeed -= 0x4000;
        else if (p->xspeed < -0x4000)
            p->xspeed += 0x4000;
        else
            p->xspeed = 0;
    } else {
        p->xspeed += p->accel;
    }
    if (p->in_water) {
        max = 0x20000;
    } else {
        max = p->energy > ENERGY_HALF ? 0x60000 : p->energy > ENERGY_LOW ? 0x40000 : p->energy > 0 ? 0x20000 : 0;
        if (p->launch_ticks > 0)
            max += (p->launch_ticks + 16) << 12;
        if (p->belt_jump_ticks > 0) {
            max += 0x30000;
            if (p->free_below)
                p->belt_jump_ticks--;
        }
    }
    if (p->xspeed > max)
        p->xspeed = max;
    else if (p->xspeed < -max)
        p->xspeed = -max;
    if (p->fly_cheat) {
        p->x += p->xspeed;
        p->y += p->yspeed;
        return;
    }
    if (p->launch_ticks == 0) {
        if (p->free_below)
            p->yspeed += 0x4000;
        else if (p->yspeed > 0)
            p->yspeed = 0;
    }
    if (p->yspeed > 0x80000)
        p->yspeed = 0x80000;
    else if (p->yspeed < -0xa0000)
        p->yspeed = -0xa0000;
    dx = p->belt_speed + p->xspeed;
    dyt = p->platform_vy + p->yspeed;
    if (p->yspeed > 0x40000) {
        int f;

        p->fall_ticks++;
        v = p->fall_ticks - 16;
        if (v > 0) {
            if (v > 32)
                v = 32;
            f = 44100 - (p->fall_ticks * 128);
            if (f < 11025)
                f = 11025;
            p->fall_sound_channel = sound_loop(0, 0, SOUND_FALLING, v, f, p->fall_sound_channel);
        }
    } else {
        p->fall_ticks = 0;
    }
    nx = p->x + dx;
    ny = p->y + dyt;
    if (p->platform_kind > 0) {
        if (p->platform_kind == 2) {
            p->stand_dx += p->xspeed;
            nx = objects[p->standing_on].x + p->stand_dx;
        }
        if (p->yspeed > -0x10000)
            ny = objects[p->standing_on].y + p->stand_dy;
    }
    if (p->in_water > 0) {
        Object *o = &objects[p->in_water];

        if (p->energy < 0 && p->anim_frame >= anims[p->anim].count - 4) {
            int lim = o->field_64 + sine[(game_ticks * 4) & 0x3ff] * 4 - 68 * 65536;

            if (ny < lim)
                ny += 0x4000;
            if (ny > lim)
                ny = lim;
        } else if (p->yspeed > -0x10000) {
            ny = o->y;
        }
        if (p->energy > -350)
            particle_spawn_3(((rnd() & 0x7fff) - 0x3fff) * 96 + p->x, ny);
    }
    if (p->left_limit < 0x100000)
        p->left_limit = 0x100000;
    if (nx < p->left_limit)
        nx = p->left_limit;
    else if (nx > cur_level.fx_w)
        nx = cur_level.fx_w;
    if (ny < 0)
        ny = 0;
    else if (ny > cur_level.fx_h)
        ny = cur_level.fx_h;
    if (p->in_tube > 0) {
        p->x = nx;
        p->y = ny;
        p->free_above = 1;
        return;
    }
    x = p->x;
    y = p->y;
    dx = (nx - x) / 8;
    dy = (ny - y) / 8;
    for (i = 0; i < 8; i++) {
        tx = x / 65536 - 20;
        ty = y / 65536 - 16;
        hit = mask_floor_distance(tx - 1, ty, 0x3a);
        if (hit > 0x3a)
            hit = 0;
        p->free_left = hit == 0;
        hit = mask_floor_distance(tx + 41, ty, 0x3a);
        if (hit > 0x3a)
            hit = 0;
        p->free_right = hit == 0;
        hit = mask_solid_row(tx, 40, ty + 61);
        if (last_event == 1 && hit && dy < 0)
            hit = 0;
        p->free_below = hit == 0;
        hit = mask_solid_row(tx, 40, ty);
        if (last_event == 1 && hit && dy < 0)
            hit = 0;
        p->free_above = hit == 0;
        if (!p->free_left && dx < 0)
            dx = 0;
        if (!p->free_right && dx > 0)
            dx = 0;
        if (!p->free_above && dy < 0)
            dy = 0;
        if (!p->free_below && dy > 0)
            dy = 0;
        if (!dx && !dy)
            break;
        x += dx;
        y += dy;
    }
    p->x = x;
    p->y = y;
    if (!dx)
        p->xspeed = 0;
    if (!dy)
        p->yspeed = 0;
    if (p->platform_kind == 1 && dy == 0 && p->free_above == 0 && (objects[p->standing_on].behavior == obj_stamper || objects[p->standing_on].behavior == obj_stamper_long))
        p->crushed_by = p->standing_on;
    if (p->side_object > 0) {
        if (x < objects[p->side_object].x && p->direction > 0)
            p->free_right = 0;
        else if (x > objects[p->side_object].x && p->direction < 0)
            p->free_left = 0;
    }
    tx = x / 65536 - 20;
    ty = y / 65536 - 16;
    p->at_ledge = 0;
    if (p->head_object)
        p->free_above = 0;
    if (p->in_water > 0) {
        if (p->state == PLAYER_FLOAT || (p->state == PLAYER_SPLASH && p->anim_frame > 2))
            p->free_below = 0;
    } else {
        if (p->platform_kind > 0)
            p->free_below = 0;
        if (p->free_below == 0 && dyt > 0x10000)
            sound_play(0, 0, SOUND_LAND, dyt / 32768 + 10, 0);
        if (p->free_below == 0 && p->platform_kind <= 0) {
            if (p->direction < 0 && p->free_left) {
                if (mask_floor_distance(tx + 8, ty, 0x7c) > 0x78)
                    p->at_ledge = 1;
            } else if (p->direction > 0 && p->free_right) {
                if (mask_floor_distance(tx + 32, ty, 0x7c) > 0x78)
                    p->at_ledge = 1;
            }
        }
    }
    if (event_get(p->x / 0x200000, p->y / 0x200000) == EVENT_EXIT && !cur_level.won) {
        log_printf("einde vh level");
        game_exit_state = EXIT_LEVEL;
        strcpy(cur_level.name, next_level);
        cur_level.won = 1;
        cur_level.won_ticks = 1;
        players[0].levels_finished++;
    }
}

/* 0x407cc0: do the player's and the object's pictures overlap? The number of common pixels, up to 8
 *
 * Placed here: its sums come out subtraction first, as in the game, only with 116 to 176 more
 * symbols before it than it had next to its macros (docs/MATCHING.md on symbol numbers). */
int player_object_overlap(Player *p, Object *o)
{
    Frame *fa, *fb;
    unsigned int hits = 0;
    int adir, bdir, ax, ay, bx, by, abottom, bbottom, top, bottom, y, x;
    unsigned int aw, ah, bw, bh, aleft, aright, bleft, bright, left, right;
    unsigned int ia, ib, ma, mb, va, vb, hit;
    unsigned int *pa, *pb;

    if ((unsigned int)p->frame <= 0 || (unsigned int)p->frame >= 5000)
        return 0;
    if ((unsigned int)o->frame <= 0 || (unsigned int)o->frame >= 5000)
        return 0;
    fa = &sprite_frames[p->frame];
    fb = &sprite_frames[o->frame];
    ax = p->x / 65536;
    aw = fa->width;
    adir = p->direction;
    ay = p->y / 65536 + fa->hotspot_y;
    ah = fa->height;
    bx = o->x / 65536;
    bw = fb->width;
    bdir = o->direction;
    by = o->y / 65536 + fb->hotspot_y;
    bh = fb->height;
    if (adir < 0) {
        ax -= fa->pad_08;
        aleft = ax - aw;
    } else {
        adir = 1;
        ax += fa->pad_08;
        aleft = ax;
    }
    if (bdir < 0) {
        bx -= fb->pad_08;
        bleft = bx - bw;
    } else {
        bdir = 1;
        bx += fb->pad_08;
        bleft = bx;
    }
    aright = aleft + aw;
    if (aright <= bleft)
        return 0;
    bright = bleft + bw;
    if (aleft >= bright)
        return 0;
    abottom = ay + ah;
    if (abottom <= by)
        return 0;
    bbottom = by + bh;
    if (ay >= bbottom)
        return 0;
    left = aleft > bleft ? aleft : bleft;
    right = aright < bright ? aright : bright;
    top = ay > by ? ay : by;
    bottom = abottom < bbottom ? abottom : bbottom;
    if (adir < 0)
        ia = (top - ay) * aw - left + ax;
    else
        ia = (top - ay) * aw - ax + left;
    if (bdir < 0)
        ib = (top - by) * bw - left + bx;
    else
        ib = (top - by) * bw - bx + left;
    if (adir > 0 && bdir > 0) {
        right -= left;
        COLLIDE_ROWS(UP, UP);
    } else if (adir > 0 && bdir < 0) {
        right -= left;
        COLLIDE_ROWS(UP, DOWN);
    } else if (adir < 0 && bdir > 0) {
        right -= left;
        COLLIDE_ROWS(DOWN, UP);
    } else if (adir < 0 && bdir < 0) {
        right -= left;
        COLLIDE_ROWS(DOWN, DOWN);
    }
done:
    return hits;
}
