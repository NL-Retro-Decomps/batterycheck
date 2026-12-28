#include <windows.h>

typedef struct { char pad_00[0x138]; int autox[8]; int autoy[8]; } LevelLayers;
extern LevelLayers lvl_layers_4a1513;   /* 0x4a1513 */
extern int layer_46ee20[8];             /* 0x46ee20 */
extern int layer_46ee40[8];             /* 0x46ee40 */
extern int layer_scrolly_46eea0[8];             /* 0x46eea0 */
extern int layer_scrollx_46eee0[8];             /* 0x46eee0 */
extern char layer_452700[8];            /* 0x452700 */
extern char layer_flag_4526c0[8];            /* 0x4526c0 */
unsigned int timer_get(void);

__inline int fixmul_in(int a, int b)
{
    int r;

    __asm {
        mov eax, a
        imul b
        shrd eax, edx, 16
        mov r, eax
    }
    return r;
}

/* 0x414b80: the scroll position of each layer for a view at x, y: by its own speed over time, or by the view times its factor */
void __fastcall layer_positions(int n, int x, int y, RECT *rc)
{
    int t = timer_get();
    int w = rc->right - rc->left;
    int h = rc->bottom - rc->top;
    int i;

    x += (w - 320) << 15;
    y += (h - 200) << 15;
    for (i = 0; i < 7; i++) {
        if (lvl_layers_4a1513.autox[i] == 0)
            layer_scrollx_46eee0[i] = fixmul_in(layer_46ee40[i], x);
        else
            layer_scrollx_46eee0[i] = lvl_layers_4a1513.autox[i] * t;
        if (lvl_layers_4a1513.autoy[i] == 0)
            layer_scrolly_46eea0[i] = fixmul_in(layer_46ee20[i], y);
        else
            layer_scrolly_46eea0[i] = lvl_layers_4a1513.autoy[i] * t;
        layer_scrollx_46eee0[i] += (320 - w) << 15;
        if (layer_452700[i] && !layer_flag_4526c0[i])
            layer_scrolly_46eea0[i] += (200 << 16) - (h << 16);
        else
            layer_scrolly_46eea0[i] += (200 - h) << 15;
    }
}
