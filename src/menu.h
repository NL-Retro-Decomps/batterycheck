/* menu.h: Menu and pictures. The variables with their address, then the functions. */

extern int screen_width;                 /* 0x4db25c */
extern unsigned char *background_pic;       /* 0x452204 */
extern void menu_row_draw(int, int, int);   /* 0x40c2f0 */
extern int snd_credits;                /* 0x4af440 */
extern unsigned int gdi_res[];   /* 0x44cd20 */
extern char *menu_text_pic;                /* 0x452200 */
extern int fps_on;               /* 0x4c542c */
extern int snd_main_menu_open;                  /* 0x4af43c */
extern int snd_main_menu_move;                  /* 0x4af444 */
extern int snd_main_menu_choose;                  /* 0x4af448 */
extern int snd_level_menu_move;                  /* 0x4af494 */
extern int snd_level_menu_choose;                  /* 0x4af4a4 */
extern int menu_modes[64];       /* 0x452c70 */
extern MenuDef *menu_table;            /* 0x44b870 */
void pool_free_all(int a);                                  /* 0x42a970 */
void menu_background_draw(int a, int b);
void credits_show(void);
void text_draw_wavy(int x, int y, int phase, int amp, const char *str, int anim);
void text_draw(int x, int y, const char *s, int set);
void menu_row_draw(int alt, int row, int sel);
void figures_draw(int x, int y, const char *s);
void hud_draw(int n);
void menu_main(int at_start);
void menu_build(void);
