/* colours.c: Colour tables, palettes and screenshots.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "screen.h"
#include "heap.h"
#include "objects.h"
#include "files.h"
#include "level.h"
#include "window.h"
#include "events.h"
#include "player.h"
#include "netnode.h"
#include "stubs.h"
#include "dialogs.h"
#include "layers.h"
#include "masks.h"
#include "anims.h"
#include "display.h"
#include "startup.h"
#include "particles.h"
#include "menu.h"
#include "input.h"
#include "sound.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x40e8f0: luminance of each palette colour, 8 and 6 bits, then set the palette */
void palette_apply(void)
{
    int i;
    unsigned char l;
    unsigned char *p = game_palette[0];

    for (i = 0; i < 256; i++, p += 4) {
        pal_lum[i] = (p[0] * 19591 + p[1] * 38446 + p[2] * 7499) >> 16;
        pal_lum6[i] = pal_lum[i] >> 2;
    }
    palette_set(game_palette, 1);
}

/* 0x418d00: capture screenshot to Batt%04u.pcx (8bpp) or .tga (16bpp) */
void screenshot_save(void)
{
    extern int screen_height;           /* 0x4db258 */
    char name[32];
    unsigned char locked;

    locked = (unsigned char)(screen_pixels == 0);
    shot_num++;
    sprintf(name, "Batt%04u", shot_num);
    if (screen_bpp == 8) {
        strcat(name, ".pcx");
        if (locked)
            screen_lock(0);
        pcx_write(name, (void *)screen_pixels, screen_width, screen_height, screen_pitch, game_palette);
        if (locked)
            screen_unlock(0);
    } else {
        strcat(name, ".tga");
        if (locked)
            screen_lock(0);
        tga_write(name, (void *)screen_pixels, screen_width, screen_height, screen_pitch);
        if (locked)
            screen_unlock(0);
    }
    screenshot_wanted = 0;
}

/* 0x410e60: make the luminance tables and the candidate lists that colour_nearest searches */
void colour_search_init(void)
{
    unsigned char t[2][64];
    int i, c, n, a;
    unsigned char *p = game_palette[0];
    PalCand *q;
    int last = -1;

    log_printf("MakePaletteTables");
    *(int *)game_palette[0] = 0;
    *(int *)game_palette[15] = -1;
    *(int *)game_palette[255] = -1;
    for (i = 0; i < 256; i++, p += 4) {
        pal_lum[i] = (p[0] * 19591 + p[1] * 38446 + p[2] * 7499) >> 16;
        pal_lum6[i] = pal_lum[i] >> 2;
    }
    memset(t[1], 0, sizeof(t[1]));
    memset(t[0], 0xff, sizeof(t[0]));
    memset(rgb555_lut, 1, 0x8000);
    for (i = 0; i < 237; i++) {
        c = i == 0 ? 0 : i + 9;
        pal_cand[i].r = game_palette[c][0];
        pal_cand[i].g = game_palette[c][1];
        pal_cand[i].b = game_palette[c][2];
        pal_cand[i].pad_d[0] = pal_lum6[c];
        pal_cand[i].index = c;
    }
    qsort(pal_cand, 237, sizeof(PalCand), compare_byte_0d);
    for (i = 0, q = pal_cand; i < 237; q++, i++) {
        c = (unsigned char)q->pad_d[0];
        while (c > last)
            t[0][++last] = i;
        t[1][c]++;
    }
    for (i = 0; i < 64; i++) {
        n = t[1][i];
        c = t[0][i];
        if (n < 48) {
            c = t[0][i] + n / 2 - 24;
            c = c <= 0 ? 0 : c;
            n = 48;
        }
        if (n + c > 237)
            c = 237 - n;
        lum_first[i] = c;
        lum_count[i] = n;
    }
    if (luts_todo) {
        for (a = 0, i = 0; i < 256; i++, a += 19591)
            lut_r[i] = a >> 16;
        for (a = 0, i = 0; i < 256; i++, a += 38446)
            lut_g[i] = a >> 16;
        for (a = 0, i = 0; i < 256; i++, a += 7499)
            lut_b[i] = a >> 16;
        luts_todo = 0;
    }
}

/* 0x4110b0: find the palette colour nearest to (r, g, b) among those of like luminance, store it in the RGB555 table and return it
 * With no candidate at all c would be returned unset, as in the game. */
int colour_nearest(int r, int g, int b)
{
    int best = 0x70000000;
    int lum = (lut_b[b] + lut_g[g] + lut_r[r]) >> 2;
    PalCand *p = &pal_cand[lum_first[lum]];
    int n = lum_count[lum];
    int c;

    do {
        int d = squares[b - p->b] + squares[g - p->g] + squares[r - p->r];
        if (d < best) {
            best = d;
            c = p->index;
            if (d < 0x6c)
                break;
        }
        p++;
    } while (--n);
    rgb555_lut[((((r & 0xf8) << 5) | (g & 0xf8)) << 2) | ((b >> 3) & 0x1f)] = c;
    return c;
}

/* 0x40c200: fade palette in (dir > 0) or out (dir < 0) over 32 steps */
void palette_fade(int dir)
{
    unsigned char tmp[256][4];
    int step = (dir > 0) ? 0 : 32;
    int i;

    for (;;) {
        idle();
        fade_tick = timer_get();
        for (i = 0; i < 256; i++) {
            tmp[i][0] = (unsigned char)((game_palette[i][0] * step) / 32);
            tmp[i][1] = (unsigned char)((game_palette[i][1] * step) / 32);
            tmp[i][2] = (unsigned char)((game_palette[i][2] * step) / 32);
        }
        vblank_wait();
        palette_set(tmp, 1);
        screen_present(0);
        while (fade_tick == timer_get())
            idle();
        if (dir > 0) {
            step++;
            if (step > 32)
                break;
        } else if (dir < 0) {
            step--;
            if (step < 0)
                break;
        }
    }
}

/* 0x411180: make the colour tables: shadow, 32 shades, mixes with each colour, and eight steps to white */
void colour_tables_make(void)
{
    int i, j, k, r, g, b;

    time_ms();
    colour_search_init();
    idle();
    ((void (*)(void))nothing_401560)();
    for (i = 0; i < 256; i++) {
        trans_lut[i][0] = i;
        trans_lut[0][i] = i;
        trans_lut[1][i] = i;
    }
    memset(&trans_lut[15][1], 15, 255);
    for (k = 0; k < 32; k++) {
        for (i = 0; i < 256; i++) {
            int c = i & 0x7f;
            int v;

            if (c >= 48 && c < 80) {
                v = ((80 - c) * (32 - k) >> 5) + c;
                if (v < 49)
                    v = 49;
                else if (v > 78)
                    v = 78;
            } else {
                v = i;
            }
            shade_tables[k][i] = v;
        }
    }
    idle();
    for (i = 16; i < 240; i++) {
        int r0 = game_palette[i][0] * 2;
        int g0 = game_palette[i][1] * 2;
        int b0 = game_palette[i][2] * 2;
        for (j = 0; j < 256; j++) {
            r = (game_palette[j][0] + r0) / 3;
            g = (game_palette[j][1] + g0) / 3;
            b = (game_palette[j][2] + b0) / 3;
            trans_lut[i][j] = pal_near(r, g, b);
        }
    }
    idle();
    for (i = 240; i < 248; i++) {
        int w = (i - 232) * 32;

        for (j = 0; j < 256; j++) {
            r = (game_palette[j][0] * 7 + w) / 8;
            g = (game_palette[j][1] * 7 + w) / 8;
            b = (game_palette[j][2] * 7 + w) / 8;
            trans_lut[i][j] = pal_near(min(r, 255), min(g, 255), min(b, 255));
        }
    }
    idle();
}
