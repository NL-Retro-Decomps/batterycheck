/* level.h: Levels and the game loop. The variables with their address, then the functions. */

extern int rnd_index;                   /* 0x4db270: byte offset into rnd_table, steps by 4 */
extern unsigned char rnd_table[];       /* 0x4db4e0: read as dwords at byte offsets */
extern GameLevel cur_level;          /* 0x4d82e0 */
extern char flag_453bc8;                /* 0x453bc8 */
extern int value_4c5434;                /* 0x4c5434 */
extern unsigned short *layer_words;      /* 0x46ef20: 4 tile numbers per word */
extern unsigned char rnd_seed_table[];                  /* 0x44b8b0 */
extern char byte_453bcc;                /* 0x453bcc */
extern int game_paused;                /* 0x4d58e4 */
extern int dword_4dac48;                /* 0x4dac48 */
extern int dword_4daba0;                /* 0x4daba0 */
extern void level_keys(int);             /* 0x40f570 */
extern void player_draw(int);             /* 0x4097f0 */
extern void animated_tiles_update(void);            /* 0x414e50 */
extern void particles_update(void);            /* 0x416fa0 */
extern void sounds_update(void);            /* 0x419100 */
extern int game_exit_state;                /* 0x4daba8 */
extern void idle(void);            /* 0x420420 */
extern int screenshot_wanted;                /* 0x4c1404 */
extern unsigned char pal_save[256][4]; /* 0x4afce0 */
extern unsigned char *loading_pic;             /* 0x452c54 */
extern void palette_apply(void);                  /* 0x40e8f0 */
extern unsigned char quit_flag;  /* 0x453bd0 */
extern int dword_4b12e8;                /* 0x4b12e8 */
extern int savegame_slot;                /* 0x4b00f8 */
extern int dword_4dabac;                /* 0x4dabac */
extern int level_open(char *);           /* 0x410290 */
extern void objects_init(void);            /* 0x407670 */
extern int savegame_read(int);              /* 0x41b450 */
extern void level_loop(void);            /* 0x401860 */
extern int level_load(File *, char *, int); /* 0x4106a0 */
extern unsigned int dword_4a87c8;       /* 0x4a87c8 */
extern int dword_4b1120;                /* 0x4b1120 */
extern int sound_paused;                /* 0x4521f0 */
extern void player_view_draw(int);             /* 0x401650 */
extern void text_draw_wavy(int, int, int, int, const char *, int); /* 0x41abf0 */
extern const char *ver_str;      /* 0x449ac8 */
extern char lvl_name[32];        /* 0x49f453 */
extern unsigned int event_map_size; /* 0x470f60 */
extern char str_44afc8[13];             /* 0x44afc8: "SAVEGAME.TMP" */
extern int pause_held;           /* 0x45227c */
extern int cheat_len;            /* 0x4af540 */
extern char cheat_buf[32];       /* 0x4af520 */
extern char level_magic[8];      /* 0x44ac74 */
extern int flag_4d7ec0;                 /* 0x4d7ec0 */
extern char next_level[];        /* 0x49f4b3 */
extern const char *cheat_words[12]; /* 0x44a9b8 */
extern void tiles_mirror(void);            /* 0x410cf0 */
void timer_callback_set(int a, int b, int c);                    /* 0x420580 */
void loading_screen_end(void);
void rnd_seed(int seed);
void game_tick(void);
void loading_screen_show(void);
void levels_run(void);
int level_open(char *name);
void level_loop(void);
int savegame_write(int slot);
int savegame_read(int slot);
void colour_tables_make(void);
void level_keys(int n);
int level_load(File *f, char *path, int len);
