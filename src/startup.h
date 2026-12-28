/* startup.h: Start-up, settings and leaving. The variables with their address, then the functions. */

extern int value_453b8c;                /* 0x453b8c */
extern HKEY reg_key;                    /* 0x453b90 */
extern char music_volume;                                /* 0x44b8a8 */
extern char sfx_volume;                                /* 0x44b8a4 */
extern int key_binds[];          /* 0x4c5440 */
extern char *command_line;                /* 0x4db268 */
extern int sound_driver_pref;                /* 0x44b8a0 */
extern int mix_rate;                /* 0x44c620 */
extern unsigned char reg_enabled; /* 0x44b880 */
extern char reg_default[];       /* 0x453c14 */
extern char reg_cur[];           /* 0x453c18 */
extern HKEY reg_root;            /* 0x44b878 */
extern char reg_path[];          /* 0x453298 */
extern const char *app_company;  /* 0x449ad4 */
extern const char *app_name;     /* 0x449ad8 */
extern const char *app_ver;      /* 0x449adc */
extern int saved_x;              /* 0x4db280 */
extern int saved_y;              /* 0x4db284 */
extern int saved_w;              /* 0x4db288 */
extern int saved_h;              /* 0x4db28c */
extern unsigned char saved_rect_ok; /* 0x4db2a8 */
extern void config_defaults(void);            /* 0x408460 */
extern char *version_text;            /* 0x449ac8 */
extern int config_block[3];               /* 0x4b11d0 */
extern int mix_flags;                /* 0x44c61c */
extern char textured_background;                /* 0x44ae94 */
extern char ambient_lighting;                /* 0x44ae90 */
extern int joy_ok[4][8];         /* 0x4dabc0 */
extern void game_init(void);            /* 0x40e980 */
extern void command_line_parse(void);            /* 0x4091c0 */
extern void menu_main(int);             /* 0x40c4f0 */
extern void levels_run(void);            /* 0x401ad0 */
extern void program_exit(void);            /* 0x41fde0 */
extern unsigned char video_driver_wanted;       /* 0x45488c */
extern int skip_menu;                /* 0x4c5424 */
extern int player_count;                /* 0x4c55c0 */
extern unsigned char cpu_fpu;    /* 0x44f2db: 0 none, 2 287, 3 387 */
extern char cpu_has_id;          /* 0x44f2dc */
extern unsigned char cpu_step;   /* 0x44f2dd */
extern char exe_path[];          /* 0x453548 */
extern char is_nt;               /* 0x453b78 */
extern int saved_field_4db294;          /* 0x4db294 */
extern int saved_field_4db298;          /* 0x4db298 */
extern int saved_field_4db29c;          /* 0x4db29c */
extern int saved_field_4db2a0;          /* 0x4db2a0 */
extern int saved_field_4db2a4;          /* 0x4db2a4 */
extern int dword_4daba4;                /* 0x4daba4 */
extern HANDLE log_mutex;         /* 0x453bc0 */
extern File *log_file;           /* 0x453bb0 */
extern int val_4b00f4;                  /* 0x4b00f4 */
extern int val_4b12e4;                  /* 0x4b12e4 */
extern int val_4d7da0;                  /* 0x4d7da0 */
extern char macro_name[];        /* 0x4b1140 */
extern int record_option;               /* 0x4dac44 */
extern char many_copies_ok;            /* 0x4521f4: set when a second copy may run */
extern unsigned char program_exiting;    /* 0x453bf0 */
extern HANDLE main_thread;       /* 0x4db274 */
extern HWND spy_window;          /* 0x45ae98 */
extern unsigned char flag_453b74;       /* 0x453b74 */
extern int saved_zoomed;         /* 0x4db290 */
extern unsigned char flag_453bbc;       /* 0x453bbc */
extern int spy_on;               /* 0x44b868 */
extern char cpu_vendor[];        /* 0x44f2e0 */
extern unsigned int cpu_features; /* 0x44f2f0 */
extern unsigned char cpu_model;  /* 0x44f2de */
extern char log_on;              /* 0x449ae0 */
extern char network_on;          /* 0x44b86c */
extern char err_trap;            /* 0x44b87c */
extern HANDLE handle_453bac;            /* 0x453bac */
extern char log_name[];          /* 0x452d70 */
extern char cpu_detect_44b864;          /* 0x44b864: 0 when the check is switched off */
extern char has_fpu;             /* 0x453b5c */
extern DWORD main_thread_id;     /* 0x4db26c */
extern void galaxy_exit(void);            /* 0x435b10 */
extern void net_shutdown(void);            /* 0x42c920 */
extern void spy_save_position(void);            /* 0x42d290 */
extern void spy_close(void);            /* 0x42d130 */
extern void memcpy_fpu();                /* 0x439068 */
extern unsigned char cpu_family; /* 0x44f2da */
extern const char *log_default;  /* 0x449af0 */
extern LARGE_INTEGER timer_hz;   /* 0x453650 */
void log_printf(const char *fmt, ...);          /* 0x420d00 */
void set_value(int v);
void reg_flush(void);
unsigned char option_take(const char *sub);
void reg_write_int(const char *subkey, const char *name, int val);
int reg_read_int(const char *subkey, const char *name, int defval);
void reg_subkey_open(const char *subkey);
void config_load(void);
void config_save(void);
void config_defaults(void);
int game_main(void);
void game_init(void);
unsigned char option_find(char *s, char *word, char cut);
void command_line_parse(void);
void program_exit(void);
void settings_load(void);
void cpu_id(void);                   /* 0x438edc */
void fpu_id(void);                   /* 0x438f73 */
void cpu_detect(void);
void splash_show(void);                   /* 0x42dcc0 */
void spy_start(void);                   /* 0x42d0e0 */
void net_init(void);                   /* 0x42c5d0 */
int WINAPI WinMain(HINSTANCE hinst, HINSTANCE prev, LPSTR cmd_line, int show);
