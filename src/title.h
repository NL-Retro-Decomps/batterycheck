/* The title bar that the game draws itself: src/title.c */
typedef struct TitleBar {
    HICON icon;                         /* 0x00 */
    int buttons;                        /* 0x04: bits 0 to 2, one for each button */
    HDC dc;                             /* 0x08 */
    HBITMAP bmp;                        /* 0x0c: the bar twice, inactive above active */
    int pitch;                          /* 0x10: pixels in a row of bmp */
    int width;                          /* 0x14: of the window */
    unsigned char drawn;                /* 0x18 */
    unsigned char sizable;              /* 0x19: the window has a sizing border */
    int tex_width;                      /* 0x1c */
    unsigned int *bits;                 /* 0x20: the pixels of bmp */
    unsigned int *tex;                  /* 0x24: a picture of 32 rows to multiply the bar with, or 0 */
} TitleBar;

extern void title_bar_draw(HWND wnd, TitleBar *t, unsigned char active, HRGN rgn); /* 0x42ba30 */
extern void window_update_title(HWND wnd, TitleBar *t);                 /* 0x42bbb0 */
