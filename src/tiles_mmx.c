#include <windows.h>

/* The renderer for processors with MMX: layers_draw_soft and tile_block_draw (battery.c) once more, with other tile routines and an emms */

typedef struct SurfaceWrap {            /* 0x44 bytes; battery.c has all of it */
    char pad_00[0x1c];
    void *pixels;                       /* 0x1c */
} SurfaceWrap;

extern unsigned short *layer_words;     /* 0x46ef20 */
extern unsigned char tile_types[1024]; /* 0x4a2aad */
extern char hw_accel;                /* 0x452748 */
extern int layer_view_w;                 /* 0x471080 */
extern int layer_view_h;                 /* 0x470f70 */
extern int vp_w_m128;            /* 0x46ee80 */
extern int vp_h_m32;             /* 0x46ee00 */
extern RECT vp_rect;             /* 0x471090 */
extern int vp_cur;               /* 0x4526f4 */
extern int tile_pitch;                /* 0x4526f8 */
extern int tile_pitch_x32;              /* 0x4526f0 */
extern int layer_masks[8][32][32]; /* 0x4710a0 */
extern int layer_grid[8][32][8]; /* 0x46ef40 */
extern int layer_offx[8];        /* 0x46ede0 */
extern int layer_offy[8];        /* 0x46edc0 */
extern char layer_vis[8];        /* 0x46eda8 */
extern unsigned char layer_tex_flag[8]; /* 0x46ef28 */
extern char textured_background;                /* 0x44ae94 */

void tile_draw_translucent(char *, int, int, int, int, int, int);
void tile_draw_mmx(int, char *, int);
void tile_draw_mmx_clip_top(int, int, char *, int);
void tile_draw_mmx_clip_bottom(int, int, char *, int);
void tile_draw_mmx_clip_left(int, int, int, int, char *, int);
void tile_draw_mmx_clip_right(int, int, int, int, char *, int);
void __fastcall layer_draw_floor(int, int);
void sprite_queue_draw(int, int);

/* 0x412520: draw the four tiles of a layer word, clipped at the top (yclip -1) or bottom (1), left (xclip -1) or right (1) */
void tile_block_draw_mmx(int *word, int *masks, char *dst, int yclip, int yoff, int xclip, int xoff, int x)
{
    unsigned short *cell;
    int i;

    if (*word == 0)
        return;
    cell = &layer_words[*word * 4];
    for (i = 0; i < 4; i++, dst += 32, cell++, masks++) {
        if (xclip != 0 && x >= layer_view_w)
            break;
        if (xclip != 0 && x <= -32) {
            xoff -= 32;
            x += 32;
            continue;
        }
        {
            int mask = *masks;
            if (mask) {
                int tile = *cell;
                if (tile) {
                    if (tile_types[tile & 0x3ff] == 1 && hw_accel == 0) {
                        tile_draw_translucent(dst, yclip, yoff, xclip, xoff, x, tile);
                    } else if (xclip == 0 || (xclip == -1 && xoff <= 0) || (xclip == 1 && xoff >= 32)) {
                        if (yclip == -1)
                            tile_draw_mmx_clip_top(yoff, tile, dst, mask);
                        else if (yclip == 0)
                            tile_draw_mmx(tile, dst, mask);
                        else if (yclip == 1)
                            tile_draw_mmx_clip_bottom(yoff, tile, dst, mask);
                    } else if (xclip == -1) {
                        if (yclip == -1)
                            tile_draw_mmx_clip_left(yoff, 32 - yoff, xoff, tile, dst, mask);
                        else if (yclip == 0)
                            tile_draw_mmx_clip_left(0, 32, xoff, tile, dst, mask);
                        else if (yclip == 1)
                            tile_draw_mmx_clip_left(0, yoff, xoff, tile, dst, mask);
                    } else if (xclip == 1) {
                        if (yclip == -1)
                            tile_draw_mmx_clip_right(yoff, 32 - yoff, xoff, tile, dst, mask);
                        else if (yclip == 0)
                            tile_draw_mmx_clip_right(0, 32, xoff, tile, dst, mask);
                        else if (yclip == 1)
                            tile_draw_mmx_clip_right(0, yoff, xoff, tile, dst, mask);
                    }
                }
            }
        }
        if (xclip != 0) {
            xoff -= 32;
            x += 32;
        }
    }
    __asm emms
}

/* 0x412160: draw all layers into s with MMX, last one first, and after each the sprites that lie on it */
void layers_draw_mmx(SurfaceWrap *s)
{
    char *d, *dst;
    int x, y, i, n;
    int *word, *mask;

    for (i = 7; i >= 0;) {
        word = layer_grid[i][0];
        mask = layer_masks[i][0];
        dst = (char *)s->pixels + (layer_offy[i] + vp_rect.top) * tile_pitch + layer_offx[i] + vp_rect.left;
        if (layer_vis[i]) {
            if (layer_tex_flag[i] && textured_background) {
                layer_draw_floor(7, vp_cur);
            } else {
                y = layer_offy[i];
                if (y < 0) {
                    int *w, *m, yo;
                    m = mask;
                    w = word;
                    yo = -y;
                    x = layer_offx[i];
                    if (y > -32) {
                        d = dst + yo * tile_pitch;
                        if (x < 0) {
                            tile_block_draw_mmx(w, m, d, -1, yo, -1, -x, x);
                            x += 128;
                            w++;
                            m += 4;
                            d += 128;
                        }
                        while (x <= vp_w_m128) {
                            tile_block_draw_mmx(w, m, d, -1, yo, 0, 0, 0);
                            x += 128;
                            w++;
                            m += 4;
                            d += 128;
                        }
                        if (x < layer_view_w)
                            tile_block_draw_mmx(w, m, d, -1, yo, 1, layer_view_w - x, x);
                    }
                    dst += tile_pitch_x32;
                    word += 8;
                    mask += 32;
                    y += 32;
                }
                while (y <= vp_h_m32) {
                    int *w, *m;
                    d = dst;
                    m = mask;
                    w = word;
                    x = layer_offx[i];
                    if (x < 0) {
                        tile_block_draw_mmx(w, m, d, 0, 0, -1, -x, x);
                        x += 128;
                        w++;
                        m += 4;
                        d += 128;
                    }
                    while (x <= vp_w_m128) {
                        tile_block_draw_mmx(w, m, d, 0, 0, 0, 0, 0);
                        x += 128;
                        w++;
                        m += 4;
                        d += 128;
                    }
                    if (x < layer_view_w)
                        tile_block_draw_mmx(w, m, d, 0, 0, 1, layer_view_w - x, x);
                    dst += tile_pitch_x32;
                    word += 8;
                    mask += 32;
                    y += 32;
                }
                if (y < layer_view_h) {
                    int *w, *m, yo;
                    w = word;
                    m = mask;
                    d = dst;
                    x = layer_offx[i];
                    yo = layer_view_h - y;
                    if (x < 0) {
                        tile_block_draw_mmx(w, m, d, 1, yo, -1, -x, x);
                        x += 128;
                        w++;
                        m += 4;
                        d += 128;
                    }
                    while (x <= vp_w_m128) {
                        tile_block_draw_mmx(w, m, d, 1, yo, 0, 0, 0);
                        w++;
                        x += 128;
                        m += 4;
                        d += 128;
                    }
                    if (x < layer_view_w)
                        tile_block_draw_mmx(w, m, d, 1, yo, 1, layer_view_w - x, x);
                }
            }
        }
        n = i--;
        __asm emms
        sprite_queue_draw(n, vp_cur);
    }
}
