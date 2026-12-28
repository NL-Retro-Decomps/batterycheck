/* cflags: /Od /Oi */
/* The event templates. This file was built without optimisation (the code
 * reloads o from the stack before every store), unlike the rest of the game;
 * /Oi keeps memset inline as rep stosd. */
#include <string.h>
#include "battery.h"

void obj_particle_bursts(int n);                  /* 0x401e10 */
void obj_sound_near(int n);              /* 0x401ee0 */
void obj_sucker_orange(int n);                  /* 0x401f50 */
void obj_stamper(int n);                  /* 0x4029f0 */
void obj_umbrella(int n);                  /* 0x402db0 */
void obj_red_button(int n);                  /* 0x403090 */
void obj_thrown(int n);                  /* 0x403310 */
void obj_boss(int n);                  /* 0x403580 */
void obj_television(int n);                  /* 0x403e40 */
void obj_charging_gate(int n);                  /* 0x403fd0 */
void obj_sucker_red(int n);                  /* 0x404250 */
void obj_water(int n);                  /* 0x404c60 */
void obj_event_values(int n);                  /* 0x404f50 */
void object_free_404fc0(int n);          /* 0x404fc0 */
void obj_float(int n);                  /* 0x404fd0 */
void obj_pump(int n);                  /* 0x405100 */
void obj_suction_tube(int n);                  /* 0x405310 */
void obj_fly_to_creator(int n);                  /* 0x4055d0 */
void obj_freddy(int n);                  /* 0x4056e0 */
void obj_rain(int n);                  /* 0x405890 */
void obj_drip(int n);                  /* 0x4059f0 */
void obj_conveyor(int n);                  /* 0x405aa0 */
void obj_stamper_long(int n);                  /* 0x405db0 */
void obj_flying_platform(int n);                  /* 0x4061c0 */
void obj_lift(int n);                  /* 0x406530 */
void obj_battery_holder(int n);                  /* 0x406890 */
void obj_checkpoint(int n);                  /* 0x406d40 */
void obj_pickup(int n);                  /* 0x406f10 */

extern Object event_info[80];           /* 0x4d83a0 */
extern int anim_sets[];                 /* 0x4a7740: first anim index of each set */

/* 0x407170: every event id's template object (object_create copies it) */
void event_info_setup(void)
{
    Object *o;

    memset(event_info, 0, sizeof(event_info));
    o = &event_info[EVENT_PARTICLE_BURSTS];
    o->behavior = obj_particle_bursts;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_BURST;

    o = &event_info[EVENT_SOUND_NEAR];
    o->behavior = obj_sound_near;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;

    o = &event_info[EVENT_UMBRELLA];
    o->behavior = obj_umbrella;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_UMBRELLA;

    o = &event_info[EVENT_TELEVISION];
    o->behavior = obj_television;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_TELEVISION;

    o = &event_info[EVENT_RED_BUTTON];
    o->behavior = obj_red_button;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_BOSS;

    o = &event_info[EVENT_BOSS];
    o->behavior = obj_boss;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_BOSS;

    o = &event_info[EVENT_THROWN];
    o->behavior = obj_thrown;
    o->kind = KIND_HAZARD;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_BOSS;

    o = &event_info[EVENT_CHARGING_GATE];
    o->behavior = obj_charging_gate;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_CHARGING_GATE;

    o = &event_info[EVENT_WATER];
    o->behavior = obj_water;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_BUBBLE;

    o = &event_info[EVENT_VALUES];
    o->behavior = obj_event_values;
    o->kind = KIND_SPECIAL;
    o->anim_set = SET_BUBBLE;

    o = &event_info[EVENT_NOTHING];
    o->behavior = object_free_404fc0;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_BUBBLE;

    o = &event_info[EVENT_PUMP_2];
    o->behavior = obj_pump;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_BUBBLE;

    o = &event_info[EVENT_PUMP];
    o->behavior = obj_pump;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_BUBBLE;

    o = &event_info[EVENT_FLOAT];
    o->behavior = obj_float;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_FLOAT;

    o = &event_info[EVENT_CHECKPOINT];
    o->behavior = obj_checkpoint;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_HOLDER;

    o = &event_info[EVENT_FREDDY];
    o->behavior = obj_freddy;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_FREDDY;

    o = &event_info[EVENT_FLY_TO_CREATOR];
    o->behavior = obj_fly_to_creator;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_FREDDY;

    o = &event_info[EVENT_SUCKER_ORANGE];
    o->behavior = obj_sucker_orange;
    o->kind = KIND_SPECIAL;
    o->anim_set = SET_SUCKER_ORANGE;

    o = &event_info[EVENT_SUCKER_RED];
    o->behavior = obj_sucker_red;
    o->kind = KIND_SPECIAL;
    o->anim_set = SET_SUCKER_RED;

    o = &event_info[EVENT_RAIN];
    o->behavior = obj_rain;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_DROPS;

    o = &event_info[EVENT_DRIP];
    o->behavior = obj_drip;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_DROPS;

    o = &event_info[EVENT_SUCTION_TUBE];
    o->behavior = obj_suction_tube;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_SUCTION_TUBE;

    o = &event_info[EVENT_LIFT];
    o->behavior = obj_lift;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_LIFT;

    o = &event_info[EVENT_FLYING_PLATFORM];
    o->behavior = obj_flying_platform;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_FLYING_PLATFORM;

    o = &event_info[EVENT_STAMPER_LONG];
    o->behavior = obj_stamper_long;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_STAMPER_LONG;

    o = &event_info[EVENT_STAMPER];
    o->behavior = obj_stamper;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_STAMPER;

    o = &event_info[EVENT_BATTERY_HOLDER];
    o->behavior = obj_battery_holder;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_HOLDER;

    o = &event_info[EVENT_HEAD];
    o->behavior = obj_pickup;
    o->kind = KIND_PICKUP;
    o->anim_set = SET_PICKUPS;
    o->anim = anim_sets[SET_PICKUPS] + 1;

    o = &event_info[EVENT_FULL_BATTERY];
    o->behavior = obj_pickup;
    o->kind = KIND_PICKUP;
    o->anim_set = SET_PICKUPS;
    o->anim = anim_sets[SET_PICKUPS];

    o = &event_info[EVENT_SUPER_BATTERY];
    o->behavior = obj_pickup;
    o->kind = KIND_PICKUP;
    o->anim_set = SET_PICKUPS;
    o->anim = anim_sets[SET_PICKUPS] + 2;

    o = &event_info[EVENT_EMPTY_BATTERY];
    o->behavior = obj_pickup;
    o->kind = KIND_PICKUP;
    o->anim_set = SET_PICKUPS;
    o->anim = anim_sets[SET_PICKUPS];

    o = &event_info[EVENT_CONVEYOR];
    o->behavior = obj_conveyor;
    o->kind = KIND_SPECIAL;
    o->hit_mode = HIT_IGNORE;
    o->anim_set = SET_CONVEYOR;
}
