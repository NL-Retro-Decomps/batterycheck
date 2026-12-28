/* dialogs.h: Errors and dialogs. The variables with their address, then the functions. */

extern unsigned int timer_pause; /* 0x453b80 */
extern const char *default_title;        /* 0x449ac4 */
extern HINSTANCE app_instance;          /* 0x453b60 */
extern void __fastcall display_suspend(unsigned char); /* 0x428650 */
extern void display_resume(void);            /* 0x4289c0 */
extern int __stdcall dlg_crash_proc(HWND, UINT, WPARAM, LPARAM); /* 0x4218b0 */
extern TitleState dlg_message_title;     /* 0x4533f8 */
extern int cursor_cnt;           /* 0x453b88 */
extern HDC desktop_dc;                  /* 0x453b64 */
extern int desktop_bpp;                  /* 0x453b7c */
extern HICON dlg_message_icon;               /* 0x452c68 */
extern void title_bar_draw(HWND, void *, int, HRGN); /* 0x42ba30 */
extern TitleState dlg_title_shared;     /* 0x453a28 */
extern TitleState dlg_fatal_title;     /* 0x453790 */
extern const char *str_449acc;          /* 0x449acc */
extern const char *str_449aec;          /* 0x449aec */
extern char fatal_error_text[];               /* 0x44b9d8: "Fatal Application Error" */
extern TitleState dlg_sound_busy_title;     /* 0x453c58 */
extern unsigned char sound_busy_dialog_on;       /* 0x44c614 */
extern int dword_44c624;                /* 0x44c624 */
extern int galaxy_output_start(HWND, int, int); /* 0x435b90 */
extern int snd_icon_on;          /* 0x44b9d0: which icon the dialog shows, -1 before the first */
extern char in_error;            /* 0x453b70 */
extern char log_flush;           /* 0x453bb4 */
extern void spy_line(char *);      /* 0x42d170 */
extern char err_name[];          /* 0x4539d8: the name of the exception */
extern char old_sound;           /* 0x453a18: the settings for Cancel */
extern char old_music;           /* 0x452e78 */
extern int old_sound_vol;        /* 0x45300c */
extern int old_music_vol;        /* 0x4539cc */
extern HWND viewer_edit;         /* 0x453658 */
extern TitleState dlg_crash_title;     /* 0x4533a8 */
extern HICON snd_icons[2];       /* 0x453c00: sound off, on */
extern HICON mus_icons[2];       /* 0x453c08: music off, on */
extern HWND snd_dialog;          /* 0x453bf8 */
extern int old_rate;             /* 0x453a50 */
void error_dialog(const char *fmt, ...);        /* 0x41fa50 */
void window_update_title(HWND hwnd, void *state);       /* 0x42bbb0 */
void error_reinstall(const char *fmt, ...);
void error_fixable(const char *fmt, ...);
void error_internal(const char *fmt, ...);
void splash_close(void);                   /* 0x42ded0 */
void info_dialog(const char *fmt, ...);
int dialog_show(unsigned short res_id, DLGPROC proc, LPARAM param);
int crash_filter(void **ep);
BOOL CALLBACK dlg_message(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dlg_about(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dlg_options_help(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dlg_fatal_error(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
int dialog_show_param(unsigned short res_id, DLGPROC proc);
BOOL CALLBACK dlg_sound_busy(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void log_printf(const char *fmt, ...);
void error_dialog(const char *fmt, ...);
BOOL CALLBACK dlg_viewer_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dlg_memory_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
int __stdcall dlg_crash_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dlg_sound_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
