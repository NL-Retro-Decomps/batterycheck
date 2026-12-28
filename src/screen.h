/* screen.h: Screen, colours and screenshots. The variables with their address, then the functions. */

extern unsigned char byte_45488d;       /* 0x45488d */
extern int screen_lock_kind;                /* 0x452238 */
extern int screen_pitch;                /* 0x4db260 */
extern int mode_option_bpp;                /* 0x4af544 */
extern int mode_option_w;                /* 0x4af548 */
extern int mode_option_h;                /* 0x4af54c */
extern char byte_452278;                /* 0x452278 */
extern int screen_bpp;                /* 0x4db224 */
extern int screen_flip(void);             /* 0x427810 */
extern unsigned char display_blit(BltArgs *);       /* 0x428ca0 */
extern int dword_4b00fc;                /* 0x4b00fc */
extern unsigned char game_palette[256][4]; /* 0x4d7900 */
extern void palette_set(void *, char);     /* 0x427000 */
extern unsigned int fade_tick;   /* 0x4c57c0 */
extern unsigned int shot_num;    /* 0x452848 */
extern void pcx_write(char *, void *, int, int, int, void *); /* 0x418a00 */
extern void tga_write(char *, void *, int, int, int);         /* 0x418ba0 */
extern int dword_4d58e0;                /* 0x4d58e0 */
extern unsigned char lut_b[256]; /* 0x452300 */
extern unsigned char lut_g[256]; /* 0x452500 */
extern unsigned char lut_r[256]; /* 0x452400 */
extern unsigned char lum_first[64]; /* 0x4522c0 */
extern unsigned char lum_count[64]; /* 0x452600 */
extern PalCand pal_cand[];       /* 0x4810a0 */
extern int squares[];             /* 0x44b3f4: squares, index -255..255 */
extern unsigned char rgb555_lut[]; /* 0x4790a0 */
extern unsigned int flip_times[256]; /* 0x454468 */
extern unsigned char pal_lum[256]; /* 0x4c57e0 */
extern unsigned char pal_lum6[256]; /* 0x4b1300 */
extern unsigned char shade_tables[32][256]; /* 0x4d5900 */
extern char luts_todo;           /* 0x44ae74 */
extern int __cdecl compare_byte_0d(const void *, const void *); /* 0x411090 */
int fps_get(void);                                      /* 0x4271d0 */
void figures_draw(int x, int y, const char *s);     /* 0x40db00 */
char screen_lock(int a);                                  /* 0x40ef40 */
void screen_fill(int a);                                  /* 0x40e2e0 */
unsigned char screen_unlock(int a);                         /* 0x40efe0 */
void screen_present(int a);                                  /* 0x40f060 */
int fixmul(int a, int b);
void fps_draw(void);
void screen_clear(void);
int video_mode_wanted(void *m);                 /* 0x40ec40 */
unsigned char video_configure(VideoCfg *cfg); /* 0x426ce0 */
void video_modes_list(void);                   /* 0x4265b0 */
void video_init(void);
unsigned char screen_unlock(int unused);
int video_mode_wanted(void *arg);
void screen_present(int unused);
char screen_lock(int unused);
void screen_fill(int color);
void palette_fade(int dir);
void screenshot_save(void);
void viewports_setup(void);
void pcx_write(char *name, void *pixels, int width, int height, int pitch, void *pal);
int fps_get(void);
void palette_apply(void);
void tga_write(char *path, void *pixels, int w, int h, int pitch);
int colour_nearest(int r, int g, int b);
void colour_search_init(void);
void colour_tables_make(void);
