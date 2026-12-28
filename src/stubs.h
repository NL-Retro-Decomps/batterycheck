/* stubs.h: Small helpers. The variables with their address, then the functions. */

extern char unused_decl[];       /* not used (0x4522bc is the string ""), but the code of colour_nearest depends on the number of declarations */
extern void video_init(int);             /* 0x40ed10 */
extern int game_exit_state;                /* 0x4daba8 */
extern int dword_4daba0;                /* 0x4daba0 */
extern void viewports_setup(void);            /* 0x40e9f0 */
extern void tile_strip_free(void);            /* 0x415220 */
extern int mode_cap;             /* 0x4548f0 */
extern int gdi_ok;               /* 0x44c900 */
extern int dword_4dac48;                /* 0x4dac48 */
extern int game_paused;                /* 0x4d58e4 */
extern int screen_width;                /* 0x4db25c */
extern int (*blit_hook)(void);       /* 0x453cd4 */
extern int boss_present;                /* 0x4c1408 */
extern int desktop_pixfmt[8];            /* 0x453c98: DDPIXELFORMAT */
extern unsigned char pause_key;  /* 0x453bec */
extern void picture_unpack(void *, void *);  /* 0x41b680: unpack a picture */
extern int mus_icon_on;          /* 0x44b9d4 */
extern void *tile_alt[];         /* 0x4ab3e4 */
extern char num_buf[];           /* 0x453420 */
extern int (__stdcall *dd_create)(void *, void **, void *); /* 0x45435c */
extern int particle_hit_test(Slot *s);
void tile_draw_mmx_clip_right(void);                                   /* 0x412cd0: hand-written; here for its symbol number, see obj_stamper_long */
void nothing_401560(int n);
int zero_40e970(void);
int one_41b130(void);
int one_4264e0(void);
int sign(int x);
void pool_free_all(int pool);               /* 0x42a970 */
void camera_move(int n);
__declspec(dllimport) void WINAPI InitCommonControls(void);
