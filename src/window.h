/* window.h: Window, messages and time. The variables with their address, then the functions. */

extern char window_state[];             /* 0x4533d0 */
extern int win_border_h;                                /* 0x452c64 */
extern char flag_4548b0;                                /* 0x4548b0 */
extern char timer_qpc_ok;               /* 0x45364c */
extern unsigned int timer_qpc_div;      /* 0x453a1c */
extern unsigned int timer_base;         /* 0x453440 */
extern unsigned int timer_freq;  /* 0x452e74 */
extern unsigned int timer_base_ms;  /* 0x4539d0 */
extern unsigned int timer_last;  /* 0x453010 */
extern int timer_cb;             /* 0x453b98 */
extern int timer_period;         /* 0x453b9c */
extern unsigned char timer_flag; /* 0x453ba0 */
extern unsigned int ss_timeout;  /* 0x453a24 */
extern unsigned int pwr_timeout; /* 0x4537b8 */
extern int dword_4539c8;                /* 0x4539c8 */
extern unsigned int ss_next;     /* 0x453760 */
extern unsigned int pwr_next;    /* 0x452c6c */
extern int free_scale;                /* 0x4548c0 */
extern int window_scale_mode;                /* 0x44c910 */
extern unsigned int scale_count; /* 0x453bd8 */
extern ScaleEntry window_scales[];      /* 0x453660 */
extern HMENU window_menu;              /* 0x453b94 */
extern HICON window_icon;              /* 0x453b68 */
extern LRESULT CALLBACK window_proc(HWND, UINT, WPARAM, LPARAM); /* 0x41e610 */
extern LRESULT CALLBACK net_window_proc(HWND, UINT, WPARAM, LPARAM); /* 0x42cb90 */
extern void net_dispatch(void);            /* 0x42d050 */
extern unsigned char win_mode;   /* 0x453bc4: 1=windowed, 2=fullscreen */
extern void menu_build(void);            /* 0x41dc90.
 * Some case has its last two lines in both branches of an if (the compiler
 * merges them, but it decides the registers); which one is a guess */
extern char idle_busy;                /* 0x453bf4 */
extern char display_lost;                /* 0x453ba4 */
extern char pause_wanted;                /* 0x453ba8 */
extern unsigned char cursor_mode; /* 0x44b8ac: 0 hides the pointer over the window, 2 hides it in full screen */
extern unsigned char in_menu;    /* 0x453bb8: a menu is open */
extern char *no_browser;         /* 0x449af4 */
extern RECT win_rect;            /* 0x453398 */
extern BOOL CALLBACK dlg_sound_proc(HWND, UINT, WPARAM, LPARAM); /* 0x420dc0 */
extern BOOL CALLBACK dlg_viewer_proc(HWND, UINT, WPARAM, LPARAM); /* 0x423bf0 */
void window_set_title(const char *text);
void sleep_ms(DWORD ms);
void window_border_measure(void);
unsigned int timer_get(void);
void message_wait(int a, int b, int c, int d, int e, int f); /* 0x420bc0 */
void pause_until_active(void);
void timer_callback_set(int period, int cb, int flag);
void screensaver_deadlines(void);
void window_resize(void);
void window_classes_register(void);
void message_wait(int msg_id, int wval, int wmask, int lval, int lmask, int stop_if_not_iconic);
void window_set_fullscreen(unsigned char fullscreen, unsigned char show);
void __fastcall window_paint(HWND hwnd);
unsigned int time_ms(void);
void idle(void);
LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
