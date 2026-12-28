/* particles.h: Particles and effects. The variables with their address, then the functions.
 * The particles stand in a table of 512 slots of 0x20 bytes. */

extern Slot slots[512];                 /* 0x4c1420 */
extern int slot_next;                   /* 0x452844 */
extern unsigned char trans_lut[256][256]; /* 0x4c58e0 */
extern int slots_drawn;          /* 0x452840 */
extern void __fastcall tile_draw_quarter(int, int, int, int); /* 0x415cb0 */
extern Span water_spans[32];           /* 0x46ec80 */
void slots_clear(void);
int slots_advance(void);
void slot_free(int n);
void sprite_queue_clear(void);
void particle_spawn_3(int x, int y);
void particle_spawn_kind(int x, int y, int kind);
void particle_spawn_5(int x, int y, int unused);
void particle_spawn_score(int x, int y, unsigned int score);
void particle_draw_solid(int x, int y, int size, unsigned char color);
void particle_draw_translucent(int x, int y, int size, int color);
void particle_spawn_7(int x, int y);
void water_bubble(int x, int y, int id);
void particle_spawn(int x, int y);
void particle_spawn_9(int x, int y, int a);
void particles_draw(int n);
int particle_hit_test(Slot *s);
void water_tint(int x, int y, int n, int below);
void particles_update(void);
