/* anims.h: Sprites and animations. The variables with their address, then the functions. */

extern Frame sprite_frames[];           /* 0x481f80 */
extern int layer_has_sprites[8];             /* 0x452218 */
extern int sprite_queue_count;          /* 0x4b0108 */
extern int screen_height;               /* 0x4db258 */
extern void *drawer_shift;              /* 0x46ed80 */
extern void *drawer_plain_mirror;              /* 0x46ed84 */
extern void *drawer_tint;              /* 0x46ed88 */
extern void *drawer_translucent_mirror;              /* 0x46ed8c */
extern void *drawer_plain;              /* 0x46ed90 */
extern void *drawer_tint_mirror;              /* 0x46ed94 */
extern void *drawer_silhouette;              /* 0x46ed98 */
extern void *drawer_translucent;              /* 0x46ed9c */
extern void *drawer_shift_mirror;              /* 0x46eda0 */
extern void *drawer_silhouette_mirror;              /* 0x46eda4 */
extern void spr_plain(void);            /* 0x419640 */
extern void spr_plain_mirror(void);            /* 0x419820 */
extern void spr_shift(void);            /* 0x419a50 */
extern void spr_shift_mirror(void);            /* 0x419c40 */
extern void spr_translucent(void);            /* 0x419e30 */
extern void spr_translucent_mirror(void);            /* 0x41a030 */
extern void spr_silhouette(void);            /* 0x41a230 */
extern void spr_silhouette_mirror(void);            /* 0x41a430 */
extern void spr_tint(void);            /* 0x41a650 */
extern void spr_tint_mirror(void);            /* 0x41a850 */
extern int anims_loaded;                /* 0x4a77ac */
extern int frames_loaded;                /* 0x4af3e4 */
extern AnimsInfo anims_info;     /* 0x446408 */
extern File *anims_file;         /* 0x4522b8 */
extern AnimsHdr *anims_hdr;      /* 0x4522b4 */
extern DrawEnt draw_ents[256];   /* 0x4b0120 */
extern int no_mask;              /* 0x44ab68 */
extern void water_tint(int, int, int, int); /* 0x41ad70 */
extern void quad_draw_translucent(Quad *);          /* 0x418230 */
extern void quad_draw(Quad *);          /* 0x417cc0 */
extern int sound_num;            /* 0x4a87c0 */
extern int sound_bytes;          /* 0x4a87c4 */
extern int memcmp(const void *, const void *, size_t);
int anim_set_load(int a, int b, unsigned char c);                     /* 0x40fc80 */
int anim_set_load_all(int a, int b);
void sprite_drawers_install(int bpp);
void anims_reset(void);
void frame_draw(int x, int y, int dir, int mode, int frame);
int anims_open(void);
void sprite_queue_add(int x, int y, int a, int b, int n, int c);
void sprite_draw(int x, int y, int layer, int dir, int a, int b, int frame);
void sprite_draw_rotated(int n);
int anim_set_load(int n, int idx, unsigned char skip);
void sprite_queue_draw(int layer, int player);
void quad_draw(Quad *q);
void quad_draw_translucent(Quad *q);
