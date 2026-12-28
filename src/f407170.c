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
    o = &event_info[70];
    o->behavior = obj_particle_bursts;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 23;

    o = &event_info[1];
    o->behavior = obj_sound_near;
    o->kind = 8;
    o->hit_mode = 1;

    o = &event_info[58];
    o->behavior = obj_umbrella;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 15;

    o = &event_info[55];
    o->behavior = obj_television;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 1;

    o = &event_info[66];
    o->behavior = obj_red_button;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 0;

    o = &event_info[56];
    o->behavior = obj_boss;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 0;

    o = &event_info[68];
    o->behavior = obj_thrown;
    o->kind = 2;
    o->hit_mode = 1;
    o->anim_set = 0;

    o = &event_info[42];
    o->behavior = obj_charging_gate;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 19;

    o = &event_info[46];
    o->behavior = obj_water;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 24;

    o = &event_info[65];
    o->behavior = obj_event_values;
    o->kind = 8;
    o->anim_set = 24;

    o = &event_info[59];
    o->behavior = object_free_404fc0;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 24;

    o = &event_info[41];
    o->behavior = obj_pump;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 24;

    o = &event_info[37];
    o->behavior = obj_pump;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 24;

    o = &event_info[35];
    o->behavior = obj_float;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 7;

    o = &event_info[61];
    o->behavior = obj_checkpoint;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 3;

    o = &event_info[53];
    o->behavior = obj_freddy;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 10;

    o = &event_info[67];
    o->behavior = obj_fly_to_creator;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 10;

    o = &event_info[51];
    o->behavior = obj_sucker_orange;
    o->kind = 8;
    o->anim_set = 22;

    o = &event_info[52];
    o->behavior = obj_sucker_red;
    o->kind = 8;
    o->anim_set = 4;

    o = &event_info[54];
    o->behavior = obj_rain;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 8;

    o = &event_info[50];
    o->behavior = obj_drip;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 8;

    o = &event_info[48];
    o->behavior = obj_suction_tube;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 25;

    o = &event_info[38];
    o->behavior = obj_lift;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 12;

    o = &event_info[40];
    o->behavior = obj_flying_platform;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 17;

    o = &event_info[43];
    o->behavior = obj_stamper_long;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 21;

    o = &event_info[44];
    o->behavior = obj_stamper;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 26;

    o = &event_info[33];
    o->behavior = obj_battery_holder;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 3;

    o = &event_info[60];
    o->behavior = obj_pickup;
    o->kind = 5;
    o->anim_set = 16;
    o->anim = anim_sets[0x10] + 1;

    o = &event_info[62];
    o->behavior = obj_pickup;
    o->kind = 5;
    o->anim_set = 16;
    o->anim = anim_sets[0x10];

    o = &event_info[63];
    o->behavior = obj_pickup;
    o->kind = 5;
    o->anim_set = 16;
    o->anim = anim_sets[0x10] + 2;

    o = &event_info[69];
    o->behavior = obj_pickup;
    o->kind = 5;
    o->anim_set = 16;
    o->anim = anim_sets[0x10];

    o = &event_info[47];
    o->behavior = obj_conveyor;
    o->kind = 8;
    o->hit_mode = 1;
    o->anim_set = 2;
}
