/* objects.h: Objects: creation, update, drawing. The variables with their address, then the functions. */

extern Object event_info[];             /* 0x4d83a0: one template object per event id */
extern int object_max;                  /* 0x4b00e4: records in objects */
extern int object_count;                /* 0x4b00e0: objects in use go up to this index */
extern int nearest_dist;                /* 0x4b00ec: squared pixels, set by object_nearest_player */
extern int object_first_free;           /* 0x4b00e8: no free object below this index */
extern int object_cap_4b00e4;           /* 0x4b00e4 */
extern int dword_4b00e8;                /* 0x4b00e8 */
extern int layer3_w;             /* 0x46ef0c */
extern int layer3_h;             /* 0x470f4c */
extern int dword_4c1408;                /* 0x4c1408 */
extern void event_info_setup(void);     /* 0x407170 */
extern int game_mode;            /* 0x4c5430 */
void object_pre_update(int n);                          /* 0x4095a0 */
void obj_water(int n);                                 /* 0x404c60 */
int near_player(int x, int y);
int object_nearest_player(int obj, int range);
void object_free(int n);
void object_free_404fc0(int n);
int object_box_at(int x, int y);
void object_shatter(int n, int a);                           /* 0x416850 */
int object_create(int x, int y, int event, int creator);
void objects_update(void);
int object_find_nearest(int x, int y, int max_dist_sq, int event_id, int state);
void objects_init(void);
void object_award_points(int player_id, int obj_idx);
void object_damage(int n, int attacker, int bullet);
void bullet_collide(int n);
void picture_unpack(void *, void *);                          /* 0x41b680: hand-written; keeps the symbol numbers of what follows */
void objects_destroy_below(int n);
void object_pre_update(int n);
void object_drop_to_ground(int n);
void object_platform(int n, int w, int h, int a);
void object_draw(int n);
void object_shatter(int n, int kind);
void object_make_solid(int n, int x, int y, int w, int h, int kind);
