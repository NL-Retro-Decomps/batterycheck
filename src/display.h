/* display.h: Display system: DirectDraw and GDI. The variables with their address, then the functions. */

extern HWND main_window;                /* 0x453b6c */
extern ListNode *surface_list;           /* 0x4548f8 */
extern char mode_option_set;                /* 0x452210 */
extern char video_system;               /* 0x44c8d4 */
extern VideoMode video_mode_default;    /* 0x454870 */
extern void *ddraw_object;              /* 0x454934 */
extern SurfaceWrap *primary_surfaces;     /* 0x454900 */
extern DdBltFx dd_blt_fx[6];       /* 0x454100 */
extern int val_4db240;                  /* 0x4db240 */
extern void *blt_opaque;             /* 0x4db244 */
extern void *blt_colorkey;             /* 0x4db248 */
extern void *blt_alpha;             /* 0x4db24c */
extern int val_4db254;                  /* 0x4db254 */
extern unsigned char offscreen_surface_count;      /* 0x44c8d7 */
extern unsigned char primary_surface_count;      /* 0x44c8d6 */
extern void *offscreen_surfaces[];         /* 0x454910 */
extern char flag_45ce9b;                /* 0x45ce9b */
extern char flag_453bd4;                /* 0x453bd4 */
extern char flag_4548f4;                /* 0x4548f4 */
extern char ddraw_err_silent;           /* 0x4548a8 */
extern DdErrorEntry ddraw_errors[96];   /* 0x44cdb8 */
extern char ddraw_err_buf[64];          /* 0x454368 */
extern const char *ddraw_err_str;       /* 0x4548ec */
extern void __fastcall display_close(unsigned char); /* 0x427f60 */
extern void *ddobj_454930;              /* 0x454930 */
extern HMODULE hmod_ddraw;       /* 0x454360 */
extern int screen_pixels;                /* 0x4db264 */
extern void *mem_alloc_zero(unsigned int); /* 0x41ce20 */
extern int mode_count;           /* 0x454928 */
extern VideoMode38 *dd_modes;       /* 0x45492c */
extern unsigned char byte_44c90c;       /* 0x44c90c */
extern unsigned int rmask_src;   /* 0x44c8c8 */
extern unsigned int gmask_src;   /* 0x44c8cc */
extern unsigned int bmask_src;   /* 0x44c8d0 */
extern unsigned int red_mask;       /* 0x44c8b0 */
extern unsigned int green_mask;       /* 0x44c8a4 */
extern unsigned int blue_mask;       /* 0x44c898 */
extern unsigned int red_shift;      /* 0x44c8a8 */
extern unsigned int red_bits;       /* 0x44c8ac */
extern unsigned int green_shift;      /* 0x44c89c */
extern unsigned int green_bits;       /* 0x44c8a0 */
extern unsigned int blue_shift;      /* 0x454868 */
extern unsigned int blue_bits;       /* 0x44c894 */
extern unsigned int rgb_mode;    /* 0x44c890 */
extern void (__cdecl *fast_memcpy)(void *, const void *, unsigned int); /* 0x44b860 */
extern int (__cdecl *mode_filter_cb)(VideoMode38 *); /* 0x4548d0 */
extern VideoMode38 *video_modes;       /* 0x4548e4 */
extern int mode_cnt;             /* 0x4548e8 */
extern int dd_ok;                /* 0x44c904 */
extern int dd_alt;               /* 0x44c8fc */
extern unsigned char fullscreen_only;       /* 0x4548ac */
extern int __cdecl video_mode_compare(const void *, const void *); /* 0x426560 */
extern unsigned char flag_4548b4;       /* 0x4548b4 */
extern unsigned char flag_4548b8;       /* 0x4548b8 */
extern unsigned char flag_4548d8;       /* 0x4548d8 */
extern unsigned char flag_4548bc;       /* 0x4548bc */
extern int dword_4548c4;                /* 0x4548c4 */
extern int dword_4548c8;                /* 0x4548c8 */
extern void *switch_away_cb;              /* 0x4548d4 */
extern void *mode_change_cb;              /* 0x4548cc */
extern unsigned int suspend_flags;       /* 0x4548e0 */
extern unsigned char display_open(VideoMode *);     /* 0x427240 */
extern void display_restore_lost(char);             /* 0x428e60 */
extern unsigned int dd_caps[];   /* 0x446420 */
extern unsigned int dd_alpha_mask; /* 0x453cb4 */
extern void *dd_palette;              /* 0x454938 */
extern PALETTEENTRY dd_pal_entries[256]; /* 0x44c91c */
extern unsigned char __fastcall gdi_present(BltArgs *); /* 0x429b50 */
extern PixelFmt10 dd_fmt;        /* 0x44c8c4 */
extern int flip_pos;             /* 0x454358 */
extern HPALETTE gdi_pal;         /* 0x454948 */
extern HDC gdi_dc;               /* 0x45494c */
extern char triple_ok;           /* 0x44a764 */
extern unsigned char byte_45488e;       /* 0x45488e */
extern BltArgs flip_blt;         /* 0x44cda0 */
extern LOGPALETTE log_pal;       /* 0x44c918 */
extern int val_4db250;                  /* 0x4db250 */
extern char flag_454920;                /* 0x454920 */
extern void *dd_clipper;             /* 0x45493c */
extern int mode_w;               /* 0x44c8bc */
extern int mode_h;               /* 0x44c8c0 */
extern char byte_454950;                /* 0x454950 */
extern char byte_4548dc;                /* 0x4548dc */
extern int d3d_ok;               /* 0x44c908 */
extern void *d3d_454940;                /* 0x454940 */
extern DibInfo dib_header;              /* 0x453cd8 */
extern HBITMAP gdi_bmp;          /* 0x454944 */
extern VideoMode38 video_mode_cur; /* 0x44c8b8 */
extern const GUID iid_dd2;       /* 0x446460 */
extern const GUID iid_d3d2;      /* 0x446450 */
unsigned int time_ms(void);                           /* 0x41fcd0 */
const char *video_driver_name(int driver);              /* 0x426fb0 */
unsigned char audio_output_start(void);                       /* 0x4255b0 */
char video_try_mode(VideoMode *m);                      /* 0x40edf0 */
void viewports_setup(void);                                   /* 0x40e9f0 */
void video_mode_error(VideoMode *m);
int video_set_mode(VideoMode *m);
int video_set_default_mode(void);
const char *video_driver_name(int driver);
int __fastcall surface_create(void *p, unsigned char flag);  /* 0x427b80 */
int surface_create_default(void *p);
unsigned char surface_is_lost(void);
unsigned char __fastcall dd_blt_opaque(BltArgs *b); /* 0x429930 */
unsigned char __fastcall dd_blt_colorkey(BltArgs *b); /* 0x4299c0 */
unsigned char __fastcall dd_blt_alpha(BltArgs *b); /* 0x429a50 */
void dd_blitters_init(void);
void *surface_get(int kind, int idx);
unsigned char ddraw_check(int hr);
void vblank_wait(void);
unsigned char __fastcall dd_blt_opaque(BltArgs *b);
unsigned char __fastcall dd_blt_colorkey(BltArgs *b);
unsigned char __fastcall dd_blt_alpha(BltArgs *b);
unsigned char dd_surface_release(SurfaceWrap *s);
void directdraw_shutdown(void);
unsigned char dd_surface_unlock(SurfaceWrap *s);
int __stdcall dd_mode_callback(DdSurfaceDesc *desc, void *ctx);
unsigned char dd_memory_query(unsigned int *out);
unsigned char dd_surface_lock(SurfaceWrap *s);
void pixel_format_shifts(void);
void dd_backbuffers_attach(VideoMode38 *m);
unsigned char surface_free(void *arg);
unsigned char __fastcall soft_blt(BltArgs *a);
void video_modes_list(void);
unsigned char video_configure(VideoCfg *cfg);
void display_switch_away(void);
unsigned char dd_surface_create(SurfaceWrap *s, unsigned int back_count);
void dd_palette_set(void);
unsigned int directdraw_caps(int sys);
int __fastcall surface_create(void *p, unsigned char use_dd);
int __cdecl video_mode_compare(const void *va, const void *vb);
unsigned char surface_unlock(void *surf);
int screen_flip(void);
unsigned char surface_set_colorkey(void *surf, int key);
unsigned char __fastcall gdi_present(BltArgs *blt);
unsigned char surface_lock(void *surf);
unsigned char display_blit(BltArgs *b);
void palette_set(void *colours, char keep);
char video_try_mode(VideoMode *vm);
void display_resume(void);
void display_restore_lost(char set);
void __fastcall display_suspend(unsigned char back);
int video_modes_find(VideoMode38 *want, VideoMode38 *out, int max);
void gdi_open(VideoMode38 *m);
void __fastcall display_close(unsigned char resize);
unsigned char display_open(VideoMode *m);
void __fastcall directdraw_detect(void);
