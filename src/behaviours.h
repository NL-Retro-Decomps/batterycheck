/* behaviours.h: Object behaviours (one per event id). The variables with their address, then the functions. */

extern Player players[];                /* 0x4c55e0 */
extern Object *objects;                 /* 0x4b11dc */
extern unsigned char charge_levels[4];   /* 0x4b11e0 */
extern int object_4c1408;               /* 0x4c1408: an object index */
extern int anim_sets[];                 /* 0x4a7740: first anim index of each set */
extern int game_ticks;                  /* 0x4b11c0 */
extern int sine[1024];                  /* 0x448030 */
extern short water_ids[];               /* 0x4d7d20: object index per water id */
extern unsigned char trigger_counts[];  /* 0x4d7dc0 */
extern int event_value_4dac4c;          /* 0x4dac4c */
extern int event_value_4c5420;          /* 0x4c5420 */
extern Anim anims[];                    /* 0x4a77c0 */
extern int anim_set_5;             /* 0x4a7754: first anim of a set */
extern int anim_set_4;            /* 0x4a7750 */
extern int anim_set_22;            /* 0x4a7798 */
extern int rain_rate;                    /* 0x449830 */
extern int id_objects[];                 /* 0x4d7ee0: object index per id */
void sound_play(int x, int y, int sample, int volume, int a); /* 0x418ea0 */
void sprite_draw(int x, int y, int layer, int dir, int a, int b, int frame); /* 0x40e080 */
int object_create(int x, int y, int event, int creator); /* 0x4096e0 */
void particle_spawn_9(int x, int y, int a);                    /* 0x416360 */
void particle_spawn_7(int x, int y);                           /* 0x4166b0 */
void player_anim_set(Player *p, int a, int b);                /* 0x409880 */
void sprite_queue_add(int x, int y, int a, int b, int n, int c); /* 0x40e210 */
void water_bubble(int x, int y, int id);                /* 0x416780 */
int mask_solid_at(int x, int y);                            /* 0x407990 */
void object_make_solid(int n, int x, int y, int w, int h, int a); /* 0x40b800
 *
 * differs: 161 rows: registers from the first lines on (the game keeps where on the stack) */
void object_draw(int n);                                /* 0x40dec0 */
void particle_spawn(int x, int y);                      /* 0x4165d0 */
void object_platform(int n, int w, int h, int a);       /* 0x40b6b0 */
int sound_loop(int x, int y, int sample, int volume, int freq, int channel); /* 0x418f90 */
void obj_fly_to_creator(int n);
void obj_sound_near(int n);
void object_drop_to_ground(int n);                                  /* 0x4083b0 */
void obj_sucker_orange(int n);
void obj_event_values(int n);
void obj_particle_bursts(int n);
void obj_drip(int n);
void obj_red_button(int n);
void obj_charging_gate(int n);
void obj_suction_tube(int n);
void obj_water(int n);
void obj_flying_platform(int n);
void obj_float(int n);
void obj_stamper_long(int n);
void obj_rain(int n);
void obj_lift(int n);
void obj_freddy(int n);
void obj_checkpoint(int n);
void obj_pump(int n);
void obj_umbrella(int n);
void obj_thrown(int n);
void obj_television(int n);
void obj_pickup(int n);
void objects_destroy_below(int n);                  /* 0x402940 */
void obj_conveyor(int n);
void obj_battery_holder(int n);
void obj_boss(int n);
void obj_sucker_red(int n);
void obj_stamper(int n);
