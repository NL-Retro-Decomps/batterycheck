/* layers.h: Tiles and layers. The variables with their address, then the functions. */

extern char mmx_on;                /* 0x44ae8c */
extern char flag_453b58;                /* 0x453b58 */
extern char section_surfaces_loaded;                /* 0x452828 */
extern int section_surface_count;                /* 0x4527f0 */
extern void **section_surfaces;          /* 0x4527ec */
extern void *tile_cache_surface;            /* 0x4527e4 */
extern unsigned char surface_unlock(void *); /* 0x427a80 */
extern char tile_cache_on;                /* 0x45274c */
extern char hw_accel;                /* 0x452748 */
extern unsigned char surface_lock(void *); /* 0x427940 */
extern int tileset_load(File *, int);      /* 0x4104c0 */
extern unsigned char *tile_gfx[];      /* 0x4a93e4 */
extern RECT tile_rect;           /* 0x4527d0 */
extern int tile_cache_ids[8];        /* 0x452808 */
extern int tile_cache_idx;       /* 0x45283c */
extern unsigned char surface_set_colorkey(void *, int);     /* 0x427e30 */
extern CacheState1c section_cache;  /* 0x4527e8 */
extern void __fastcall tile_cache_update(int, int); /* 0x415840 */
extern int max_cache;            /* 0x44ae98 */
extern unsigned char layer_tex_flag[8]; /* 0x46ef28 */
extern void *tile_strip_buf;                /* 0x4533f4 */
extern int tile_strip_blocks;                /* 0x4533ec */
extern BOOL CALLBACK dlg_memory_proc(HWND, UINT, WPARAM, LPARAM); /* 0x41c1d0 */
extern int vp_cur;               /* 0x4526f4 */
extern int layer_view_w;                 /* 0x471080 */
extern int vp_w_m128;            /* 0x46ee80 */
extern int layer_view_h;                 /* 0x470f70 */
extern int vp_h_m32;             /* 0x46ee00 */
extern RECT vp_rect;             /* 0x471090 */
extern int vp_cols;              /* 0x452710 */
extern int vp_rows;              /* 0x452738 */
extern int tile_pitch;                /* 0x4526f8 */
extern int tile_pitch_x32;              /* 0x4526f0 */
extern void layer_sections_collect(void);            /* 0x412df0 */
extern void layer_masks_make(void);            /* 0x412f70 */
extern void __fastcall layers_draw_cached(SurfaceWrap *, int); /* 0x415230
 *
 * differs: 236 rows: stack slots and registers, and the mask test starts from the third word */
extern void layers_draw_mmx(SurfaceWrap *);   /* 0x412160 */
extern void layers_draw_soft(SurfaceWrap *);   /* 0x4115a0 */
extern int layer_scrollx[8];     /* 0x46eee0 */
extern int layer_scrolly[8];     /* 0x46eea0 */
extern int layer_offx[8];        /* 0x46ede0 */
extern int layer_offy[8];        /* 0x46edc0 */
extern char layer_vis[8];        /* 0x46eda8 */
extern char layer_flag[8];       /* 0x4526c0 */
extern char layer_tilex[8];      /* 0x4526c8 */
extern int layer_w[8];           /* 0x4526d0 */
extern int layer_h[8];           /* 0x470f40 */
extern unsigned short **layer_map[8]; /* 0x46ee60 */
extern int layer_grid[8][32][8]; /* 0x46ef40 */
extern unsigned char tex_bg[8][8192]; /* 0x4b1400 */
extern LevelLayers lvl_layers;   /* 0x4a1513 */
extern int layer_speed_y[8];             /* 0x46ee20 */
extern int layer_speed_x[8];             /* 0x46ee40 */
extern char layer_452708[8];            /* 0x452708 */
extern int layer_452718[8];             /* 0x452718 */
extern char layer_452740[8];            /* 0x452740 */
extern int layer_map_data[8];             /* 0x46eec0 */
extern unsigned int layer_tw[8]; /* 0x46ef00: per-layer width in tiles */
extern char layer_452700[8];            /* 0x452700 */
extern char layer_470f68[8];            /* 0x470f68 */
extern unsigned int tile_count;  /* 0x4a8be0 */
extern unsigned char tile_types[1024]; /* 0x4a2aad */
extern LevelInfo level_info;     /* 0x49f440 */
extern unsigned short anim_tile_now[]; /* 0x470f80 */
extern unsigned char tile_flag[]; /* 0x4a8be4 */
extern TsetInfo tset_info;       /* 0x4a87e0 */
extern unsigned int cache_tick;  /* 0x4527e0 */
extern char tset_magic[8];       /* 0x44ae0c */
extern void tile_draw_translucent(char *, int, int, int, int, int, int); /* 0x414cb0 */
extern void tile_draw_clip_top(int, int, char *, int); /* 0x411c80 */
extern void tile_draw(int, char *, int); /* 0x411b60 */
extern void tile_draw_clip_bottom(int, int, char *, int); /* 0x411dc0 */
extern void tile_draw_clip_left(int, int, int, int, char *, int); /* 0x411ee0 */
extern void tile_draw_clip_right(int, int, int, int, char *, int); /* 0x412040 */
extern int cache_work;           /* 0x452834 */
extern int layer_masks[8][32][32]; /* 0x4710a0: 4 row masks per layer word */
extern void sprite_queue_draw(int, int);        /* 0x40e3f0 */
extern int view_lock_offset;             /* 0x452838 */
extern int cache_miss;           /* 0x45282c */
extern int cache_hit;            /* 0x452830 */
extern RECT tile_src;            /* 0x44aea0 */
extern int persp_shade[];        /* 0x4af560: light per row of the plane, doubled */
extern void persp_shade_build(void);            /* 0x40da00 */
extern int persp_height;         /* 0x44a75c: the height the table was made for */
void tile_strip_set(int a, int b);                           /* 0x41c040 */
int layer_draw_persp_mmx(int a, int b);                            /* 0x40d2b0 */
int layer_draw_persp(int a, int b);                            /* 0x40c9d0 */
void tile_strip_free(void);
int __fastcall layer_draw_floor(int a, int b);
unsigned char surface_free(void *s);       /* 0x427cd0 */
void tile_cache_free(void);
int tileset_open(char *path);
RECT * __fastcall tile_cache_get_tile(int tile_id);
void tile_cache_create(void);
void tile_strip_set(int a, int b);
void __fastcall layers_draw(int viewport_idx, RECT *rc);
void layer_sections_collect(void);
void texture_background_draw(void);
void layers_setup(void);
void tile_strip_upload(void);
void animated_tiles_update(void);
void __fastcall tile_cache_take_slot(int n);
int tileset_load(File *f, int len);
void tile_block_draw(int *word, int *masks, char *dst, int yclip, int yoff, int xclip, int xoff, int x);
void __fastcall tile_cache_update(int n, int mask);
void layers_draw_soft(SurfaceWrap *s);
void __fastcall layers_draw_cached(SurfaceWrap *s, int player);
void __fastcall tile_draw_quarter(int x, int y, int tile, int part);
int layer_draw_persp(int layer, int unused);
void persp_shade_build(void);
