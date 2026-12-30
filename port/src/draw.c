/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* draw.c: the drawing that is assembler in the original, as C. Each function names the routine it stands for; port/tests/drawtest.c compares
 * them with those routines. They draw 8 bits per pixel. */
#include <stdint.h>
#include <string.h>

extern int screen_pitch, screen_width, screen_height;
extern unsigned char *screen_pixels;
extern unsigned char trans_lut[256][256];       /* the colour closest to the mix of two */
extern int tile_pitch;
extern unsigned char *tile_gfx[], tile_flag[], *tile_alt[];
extern unsigned int flip_times[256];
extern void *pool_alloc(int pool, int size), *pool_begin(int pool, int size);
extern void pool_end(int pool, int size);
extern unsigned int time_ms(void);

/* ---- sprites: src/sprites.c. After the width and height a picture has runs: up to 0x7f a number of pixels to skip, above 0x80 a number of
 * pixels that follow, 0x80 the end of a line. x is the left edge, and mirrored the right one. */
enum { PLAIN, SHIFT, TRANSLUCENT, SILHOUETTE, TINT };

static void sprite(const void *pic, int x, int y, int how, unsigned char arg, int step)
{
    const unsigned char *s = pic;
    int height = s[2] | s[3] << 8;
    int line;

    s += 4;
    if (step < 0 && x >= screen_width)
        x--;                            /* as the original: over the right edge a mirrored picture is one pixel further left */
    for (line = y; line < y + height && line < screen_height; line++) {
        unsigned char *row = screen_pixels + line * screen_pitch;
        int at = x;
        int n;

        while ((n = *s++) != 0x80) {
            if (n < 0x80) {
                at += n * step;
                continue;
            }
            for (n &= 0x7f; n; n--, s++, at += step) {
                if (line < 0 || at < 0 || at >= screen_width)
                    continue;
                switch (how) {
                case PLAIN: row[at] = *s; break;
                case SHIFT: row[at] = *s + arg; break;
                case TRANSLUCENT: row[at] = trans_lut[*s][row[at]]; break;
                case SILHOUETTE: row[at] = arg; break;
                case TINT: row[at] = trans_lut[arg][*s]; break;
                }
            }
        }
    }
}

void spr_plain(const void *pic, int x, int y) { sprite(pic, x, y, PLAIN, 0, 1); }                             /* 0x419640 */
void spr_plain_mirror(const void *pic, int x, int y) { sprite(pic, x, y, PLAIN, 0, -1); }                     /* 0x419820 */
void spr_shift(const void *pic, int x, int y, int delta) { sprite(pic, x, y, SHIFT, delta, 1); }              /* 0x419a50 */
void spr_shift_mirror(const void *pic, int x, int y, int delta) { sprite(pic, x, y, SHIFT, delta, -1); }      /* 0x419c40 */
void spr_translucent(const void *pic, int x, int y) { sprite(pic, x, y, TRANSLUCENT, 0, 1); }                 /* 0x419e30 */
void spr_translucent_mirror(const void *pic, int x, int y) { sprite(pic, x, y, TRANSLUCENT, 0, -1); }         /* 0x41a030 */
void spr_silhouette(const void *pic, int x, int y, int colour) { sprite(pic, x, y, SILHOUETTE, colour, 1); }  /* 0x41a230 */
void spr_silhouette_mirror(const void *pic, int x, int y, int colour) { sprite(pic, x, y, SILHOUETTE, colour, -1); } /* 0x41a430 */
void spr_tint(const void *pic, int x, int y, int colour) { sprite(pic, x, y, TINT, colour, 1); }              /* 0x41a650 */
void spr_tint_mirror(const void *pic, int x, int y, int colour) { sprite(pic, x, y, TINT, colour, -1); }      /* 0x41a850 */

/* 0x41b680: unpack a picture into width * height bytes, its holes as 0 */
void picture_unpack(const void *pic, void *to)
{
    const unsigned char *s = pic;
    unsigned char *d = to;
    int width = (s[0] | s[1] << 8) & 0x7fff;
    int height = s[2] | s[3] << 8;

    s += 4;
    for (; height > 0; height--, d += width) {
        int at = 0, n;

        memset(d, 0, width);
        while ((n = *s++) != 0x80) {
            if (n > 0x80) {
                n &= 0x7f;
                memcpy(d + at, s, n);
                s += n;
            }
            at += n;
        }
    }
}

/* ---- tiles: src/tiles.c. 32 x 32 pixels, in lines of 32. A tile with holes has runs from byte 128 of tile_alt on: for each line a count and
 * so many pairs of pixels to skip and to draw. The highest bit of mask is the first line; a 0 bit leaves the line out. */
static void tile(int skip, int lines, int from, int to, int number, unsigned char *dst, unsigned int mask)
{
    const unsigned char *s = tile_gfx[number] + skip * 32;
    const unsigned char *runs = tile_alt[number] + 128;
    int solid = tile_flag[number];
    int i;

    if (!solid)
        for (i = 0; i < skip; i++)
            runs += *runs * 2 + 1;
    for (mask <<= skip; lines > 0; lines--, mask <<= 1, dst += tile_pitch, s += 32) {
        if (solid) {
            if (mask & 0x80000000u)
                memcpy(dst + from, s + from, to - from);
        } else {
            int count = *runs++;
            int at = 0;

            for (; count; count--, runs += 2) {
                int a = at + runs[0];
                int b = a + runs[1];

                at = b;
                if (a < from)
                    a = from;
                if (b > to)
                    b = to;
                if (a < b && mask & 0x80000000u)
                    memcpy(dst + a, s + a, b - a);
            }
        }
    }
}

void tile_draw(int n, void *dst, int mask) { tile(0, 32, 0, 32, n, dst, mask); }                              /* 0x411b60 */
void tile_draw_clip_top(int skip, int n, void *dst, int mask) { tile(skip, 32 - skip, 0, 32, n, dst, mask); } /* 0x411c80 */
void tile_draw_clip_bottom(int lines, int n, void *dst, int mask) { tile(0, lines, 0, 32, n, dst, mask); }    /* 0x411dc0 */
void tile_draw_clip_left(int skip, int lines, int xoff, int n, void *dst, int mask) { tile(skip, lines, xoff, 32, n, dst, mask); } /* 0x411ee0 */
void tile_draw_clip_right(int skip, int lines, int cols, int n, void *dst, int mask) { tile(skip, lines, 0, cols, n, dst, mask); } /* 0x412040 */

/* 0x414cb0: a translucent tile, clipped by yclip and xclip: -1 without the first yoff or xoff, 1 only those */
void tile_draw_translucent(unsigned char *dst, int yclip, int yoff, int xclip, int xoff, int x, int number)
{
    const unsigned char *s = tile_gfx[number];
    const unsigned char *runs = tile_alt[number] + 128;
    int rows = 32, from = 0, to = 32, by_pixels, at, i;

    (void)x;
    if (yclip == -1) {
        rows = 32 - yoff;
        s += yoff * 32;
        for (i = 0; i < yoff; i++)
            runs += *runs * 2 + 1;
    } else if (yclip == 1) {
        rows = yoff;
    }
    by_pixels = xclip != 0 && (xclip != -1 || xoff > 0) && (xclip != 1 || xoff < 32);
    if (by_pixels && xclip == -1)
        from = xoff;
    else if (by_pixels && xclip == 1)
        to = xoff;
    for (; rows > 0; rows--, dst += tile_pitch, s += 32) {
        if (by_pixels) {
            for (at = from; at < to; at++)
                if (s[at])
                    dst[at] = trans_lut[s[at]][dst[at]];
        } else {
            int count = *runs++;

            for (at = 0; count; count--, runs += 2) {
                at += runs[0];
                for (i = runs[1]; i; i--, at++)
                    dst[at] = trans_lut[s[at]][dst[at]];
            }
        }
    }
}

/* 0x410cf0: a mirrored copy, number + 0x400, of each tile the level uses mirrored: pixels, line masks and runs */
extern unsigned char tile_flip[];
typedef struct {
    char pad_0000[0x404];
    unsigned char flag[0x800];
    unsigned char *gfx[0x800];
    unsigned char *alt[0x800];
} TilesetInfo;
extern TilesetInfo tset_info;

void tiles_mirror(void)
{
    int i, j, k, x, y;

    for (i = 0; i < 1024; i++) {
        unsigned char *d, *p, *q;

        if (!tile_flip[i])
            continue;
        j = i | 0x400;
        tset_info.flag[j] = tset_info.flag[i];
        tset_info.gfx[j] = d = pool_alloc(0, 1024);
        for (y = 0; y < 32; y++)
            for (x = 0; x < 32; x++)
                d[y * 32 + x] = tset_info.gfx[i][y * 32 + 31 - x];
        tset_info.alt[j] = q = pool_begin(0, 4096);
        p = tset_info.alt[i];
        for (y = 0; y < 32; y++, p += 4, q += 4) {
            uint32_t from, to = 0;

            memcpy(&from, p, 4);
            for (k = 0; k < 32; k++)
                to |= (from >> k & 1) << (31 - k);
            memcpy(q, &to, 4);
        }
        for (y = 0; y < 32; y++) {
            int count = *p++ * 2;
            unsigned char sum = 0;

            *q++ = count / 2;
            for (k = 0; k < count; k++)
                sum += p[k];
            if (count) {
                *q++ = 32 - sum;
                for (k = count - 1; k > 0; k--)
                    *q++ = p[k];
            }
            p += count;
        }
        pool_end(0, q - tset_info.alt[j]);
    }
}

/* ---- sums */

/* 0x40d290: a * b in 16.16 */
int fixmul(int a, int b)
{
    return (int)((long long)a * b >> 16);
}

/* 0x4271d0: how many of the last 256 flips fell in the last 1000 ms */
int fps_get(void)
{
    unsigned int t = time_ms() - 1000;
    int i, n = 0;

    for (i = 0; i < 256; i++)
        n += flip_times[i] >= t;
    return n;
}

/* ---- what of each layer is visible: src/layermask.c */
extern unsigned char hw_accel, layer_vis[8], tile_types[1024];
extern int layer_view_w, layer_view_h, vp_cols, layer_offx[8], layer_offy[8], layer_grid[8][256];
extern unsigned int layer_masks[8][32][32];
extern unsigned short (*layer_words)[4];

typedef struct { unsigned int bits[26]; } Line;         /* a screen line, a bit per pixel, after one word for what is left of it */
typedef struct {
    int *grid;
    unsigned int *masks;
    int col;
    int offset;                         /* 0 to 31: where the tiles start in a word */
    int upper, lower;                   /* screen lines of the upper row of tiles, and of the row below it */
} LayerMask;

/* take a line of a tile's pixels out of what is open; 1 when any of them was open */
static int cover(unsigned int *open, unsigned int pixels, int offset)
{
    unsigned int a = offset ? open[0] & pixels << offset : 0;
    unsigned int b = open[1] & (offset ? pixels >> (32 - offset) : pixels);

    open[0] ^= a;
    open[1] ^= b;
    return (a | b) != 0;
}

/* 0x412f70: the masks of all layers for this frame, front to back. A tile's line gets a 0 bit when nothing was open where it has pixels */
void layer_masks_make(void)
{
    LayerMask layers[8];
    Line rows[32], full, any;
    int bands = (layer_view_h + 31) >> 5;
    int band, i, n, lay, k;
    unsigned int out2 = ~0u;            /* the original keeps the one of the tile before in one case, so it lives here */

    for (i = 0; i < 8; i++) {
        LayerMask *l = &layers[i];

        l->offset = layer_offx[i] & 31;
        l->upper = layer_offy[i] & 31 ? layer_offy[i] & 31 : 32;
        l->lower = 32 - l->upper;
        l->grid = layer_grid[i];
        l->masks = layer_masks[i][0];
        l->col = -layer_offx[i] >> 5 < 0 ? 0 : -layer_offx[i] >> 5;
    }
    memset(&full, 0, sizeof full);
    n = layer_view_w >> 3;
    memset(&full.bits[1], 0xff, n);
    ((unsigned char *)&full.bits[1])[n] = 0xff >> (layer_view_w & 3);   /* & 3: the original's mistake, for widths that are not n * 8 */
    for (band = 0; band < bands; band++) {
        n = screen_height - band * 32;
        for (i = 0; i < 32; i++)
            if (i < n)
                rows[i] = full;
            else
                memset(&rows[i], 0, sizeof(Line));
        any = full;
        for (lay = 0; lay < 8; lay++) {
            LayerMask *l = &layers[lay];
            unsigned int *masks = l->masks;
            unsigned int mask1 = l->offset ? ~0u << l->offset : 0;      /* the bits of a tile in its first word */
            int x = l->col;
            int c;

            if (!layer_vis[lay])
                continue;
            for (c = 0; c < vp_cols; c++) {
                int t1 = l->grid[c], t2 = l->grid[c + 8];
                unsigned int see1[4], see2[4];
                int tile1[4], tile2[4];

                if (!(t1 | t2)) {
                    x = (x + 4) & ~3;
                    continue;
                }
                for (k = 0; k < 4; k++) {               /* a translucent tile (type 1) hides nothing */
                    int a = layer_words[t1][k], b = layer_words[t2][k];

                    see1[k] = !hw_accel && tile_types[a & 0x3ff] == 1 ? ~0u : 0;
                    see2[k] = !hw_accel && tile_types[b & 0x3ff] == 1 ? ~0u : 0;
                    tile1[k] = see1[k] ? 0 : a;
                    tile2[k] = see2[k] ? 0 : b;
                }
                do {
                    int at = x - l->col;
                    int a = tile1[x & 3], b = tile2[x & 3];

                    if (!(any.bits[at] & mask1) && !(any.bits[at + 1] & ~mask1)) {
                        masks[x] <<= l->upper & 31;             /* closed: as x86 shifts */
                        masks[x + 32] = 0;
                    } else if (!a && !b) {
                        masks[x] = 0;
                    } else if (tile_flag[a] & tile_flag[b]) {   /* both without holes */
                        unsigned int seen = 0;

                        any.bits[at] &= ~mask1;
                        any.bits[at + 1] &= mask1;
                        for (i = 0; i < 32; i++)
                            seen = seen << 1 | cover(&rows[i].bits[at], ~0u, l->offset);
                        masks[x] = masks[x] << (l->upper & 31) | seen >> l->lower;
                        masks[x + 32] = seen & ((1u << l->lower) - 1);
                    } else {
                        const unsigned char *p1 = tile_alt[a], *p2 = tile_alt[b];
                        unsigned int seen = 0, line;

                        if (a) {
                            seen = masks[x];
                            for (i = 0; i < l->upper; i++) {
                                memcpy(&line, p1 + (l->lower + i) * 4, 4);
                                seen = seen << 1 | cover(&rows[i].bits[at], line, l->offset);
                            }
                        }
                        if (a || l->lower) {
                            out2 = 0;
                            for (i = 0; b && i < l->lower; i++) {
                                memcpy(&line, p2 + i * 4, 4);
                                out2 = out2 << 1 | cover(&rows[l->upper + i].bits[at], line, l->offset);
                            }
                        }
                        masks[x] = seen;
                        masks[x + 32] = out2;
                    }
                } while (++x & 3);
                for (k = 0; k < 4; k++) {
                    masks[c * 4 + k] |= see1[k];
                    masks[c * 4 + k + 32] |= see2[k];
                }
            }
            l->masks += 32;
            l->grid += 8;
        }
    }
    for (i = 0; i < 8; i++)
        for (n = 0; n < vp_cols * 4; n++)
            layers[i].masks[n] <<= layers[i].upper & 31;
}

/* ---- the textured plane in perspective: src/layers.c */
extern struct { char pad_00[0x138]; int autox[8], autoy[8]; } lvl_layers;
extern int layer_scrollx[8], layer_scrolly[8], persp_shade[], game_ticks;
extern unsigned char tex_bg[256][256], shade_tables[][256];
extern void persp_shade_build(void);

/* a layer as a floor and a ceiling with the texture tex_bg, two lines and 32 pixels at a time, where its masks have a bit. A pixel of
 * the texture gives two: itself, and its mean with the next one. The second line is the first with 1 added and subtracted in turn.
 * With MMX the original adds each byte by itself; without it, four at a time, and what one has too much goes to the next. With MMX it also puts
 * the pixels of each pair the other way round in the second half of 16. */
static void persp(int layer, int mmx)
{
    unsigned int t = (unsigned int)game_ticks << 16;
    int sx = layer_scrollx[4] + (unsigned int)fixmul(t, lvl_layers.autox[layer]);
    int sy = layer_scrolly[4] + (unsigned int)fixmul(t, lvl_layers.autoy[layer]);
    int cols = (layer_view_w + 31) >> 5;
    int y, i, j;

    persp_shade_build();
    /* whole bands of 32 lines, so also a little below the view: win32.c leaves room there */
    for (y = 0; y < ((layer_view_h + 31) & ~31); y += 2) {
        unsigned int *mask = layer_masks[layer][y >> 5];
        unsigned char *line = screen_pixels + y * screen_pitch;
        int wy = y - layer_view_h / 2;
        int zoom = 0x3c0000 / ((wy < 0 ? -wy : wy) + 8);
        const unsigned char *texture = tex_bg[((unsigned int)wy * zoom * 32 + sy) >> 16 & 0xff];
        const unsigned char *shade = shade_tables[persp_shade[y] >> 1 & 0xff];
        unsigned int tex_x = sx - ((unsigned int)layer_view_w >> 1) * zoom;

        for (i = 0; i < cols; i++, tex_x += (unsigned int)zoom * 32) {
            unsigned char *d = line + i * 32;
            unsigned char pix[20];
            int count = layer_view_w - i * 32;
            int open = mask[i] >> 30;

            mask[i] <<= 2;
            if (!open)
                continue;
            for (j = 0; j <= 16; j++)
                pix[j] = shade[texture[((tex_x >> 16) + ((j * zoom * 2 + (j ? 0x8000 : 0)) >> 16)) & 0xff]];
            if (count >= 32 && mmx) {
                for (j = 0; j < 16; j++) {
                    unsigned char two[2] = { pix[j] | 0x80, (unsigned char)(pix[j] + pix[j + 1]) >> 1 | 0x80 };
                    int turned = j >> 2 & 1;

                    for (int k = 0; k < 2; k++) {
                        d[j * 2 + k] = two[k ^ turned];
                        d[j * 2 + k + screen_pitch] = two[k ^ turned] + (k ? -1 : 1);
                    }
                }
            } else if (count >= 32) {
                for (j = 0; j < 16; j += 4) {
                    uint32_t a, b, two[2];
                    unsigned char both[8];

                    memcpy(&a, pix + j, 4);
                    memcpy(&b, pix + j + 1, 4);
                    b = (a + b) >> 1 | 0x80808080u;     /* four at a time, with what one gives to the next */
                    a |= 0x80808080u;
                    for (int k = 0; k < 4; k++) {
                        both[k * 2] = a >> k * 8;
                        both[k * 2 + 1] = b >> k * 8;
                    }
                    memcpy(two, both, 8);
                    memcpy(d + j * 2, two, 8);
                    two[0] += 0x10001 - 0x1000100;
                    two[1] += 0x10001 - 0x1000100;
                    memcpy(d + j * 2 + screen_pitch, two, 8);
                }
            } else {
                for (j = 0; j < 16; j++)
                    pix[j] |= 0x80;
                for (j = 0; j < count - 1; j += 2) {
                    unsigned char between = (pix[j / 2] + pix[j / 2 + 1]) >> 1;

                    d[j] = pix[j / 2];
                    d[j + 1] = between;
                    d[j + screen_pitch] = pix[j / 2] + 1;
                    d[j + 1 + screen_pitch] = between - 1;
                }
            }
        }
    }
}

int layer_draw_persp(int layer, int unused) { (void)unused; persp(layer, 0); return 0; }                         /* 0x40c9d0 */
int layer_draw_persp_mmx(int layer, int unused) { (void)unused; persp(layer, 1); return 0; }                     /* 0x40d2b0 */
