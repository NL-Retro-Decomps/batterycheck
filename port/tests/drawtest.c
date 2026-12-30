/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* drawtest.c: src/draw.c against the original's own machine code.
 *
 *     drawtest Battery.exe [part [rounds]]        parts: library sprites tiles layers; without one, all
 *
 * It puts the program at the address where Windows puts it, 0x400000, fills the variables of both with the same random values, calls the original's
 * routine and ours, and compares everything they can write to. A 32-bit x86 Linux program: nothing else can run the original's code.
 * The original stays on this computer: only its owner can run this test. */
#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define BASE 0x400000
#define VARS 0x446000
#define VARS_SIZE 0x97000
#define MIRROR_FLIP 0x4a26ad
extern char game_memory[];
#define THEIRS(address) ((void *)(uintptr_t)(address))
#define AT(address) (game_memory + (address) - VARS)

/* what draw.c calls, and is not drawing */
static unsigned char pool[2][0x800000];
static size_t pool_used[2];
static int side;                                /* 0: the original draws, 1: ours */
void *pool_alloc(int p, int size) { (void)p; void *r = pool[side] + pool_used[side]; pool_used[side] += (size + 7) & ~7; return r; }
void *pool_begin(int p, int size) { (void)p; (void)size; return pool[side] + pool_used[side]; }
void pool_end(int p, int size) { (void)p; pool_used[side] += (size + 7) & ~7; }
unsigned int time_ms(void) { return 5000; }
void persp_shade_build(void) {}

typedef void Any();
extern Any spr_plain, spr_plain_mirror, spr_shift, spr_shift_mirror, spr_translucent, spr_translucent_mirror, spr_silhouette, spr_silhouette_mirror,
    spr_tint, spr_tint_mirror, picture_unpack, tile_draw, tile_draw_clip_top, tile_draw_clip_bottom, tile_draw_clip_left, tile_draw_clip_right,
    tile_draw_translucent, tiles_mirror, layer_masks_make, layer_draw_persp, layer_draw_persp_mmx;
extern int fixmul(int, int), fps_get(void), port_rand(void);
extern void port_qsort(void *, size_t, size_t, int (*)(const void *, const void *));

static uint32_t seed = 1;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; return seed ^= seed << 5; }
static int upto(int n) { return (int)(rnd() % (unsigned)n); }          /* 0 to n - 1 */
static int range(int a, int b) { return a + upto(b - a + 1); }
static void noise(void *p, size_t n) { unsigned char *c = p; while (n--) *c++ = rnd() >> 11; }

static void set(uint32_t at, uint32_t value) { memcpy(THEIRS(at), &value, 4); }
static uint32_t get(uint32_t at) { uint32_t v; memcpy(&v, THEIRS(at), 4); return v; }

#define SCREEN_MAX (1024 * 900)
#define EDGE (1024 * 64)
static unsigned char screens[2][SCREEN_MAX + 2 * EDGE];
static int width, height, pitch, failed;
static const char *name = "start";
static int now;

static void crashed(int s)
{
    char text[200];
    int n = snprintf(text, sizeof text, "%s, round %d: signal %d in %s\n", name, now, s, side ? "ours" : "the original");

    if (write(2, text, n) < 0)
        _exit(3);
    _exit(2);
}

/* call both with the same variables; then the screens, and the variables, have to be the same */
#define BOTH(original, ours, ...) do { \
        memcpy(game_memory, THEIRS(VARS), VARS_SIZE); \
        memcpy(screens[1], screens[0], sizeof screens[0]); \
        uint32_t screen = (uint32_t)(uintptr_t)screens[1] + EDGE; \
        memcpy(AT(0x4db264), &screen, 4); \
        side = 0; ((Any *)THEIRS(original))(__VA_ARGS__); \
        side = 1; ours(__VA_ARGS__); \
    } while (0)

static void same(const void *a, const void *b, size_t n, const char *what)
{
    const unsigned char *x = a, *y = b;
    size_t i;

    if (memcmp(a, b, n) == 0)
        return;
    for (i = 0; x[i] == y[i]; i++) {}
    if (failed++ < 20)
        printf("%s, round %d: %s differs at 0x%zx: original %02x, ours %02x\n", name, now, what, i, x[i], y[i]);
}

static void same_screen(void)
{
    same(screens[0], screens[1], sizeof screens[0], "the screen");
}

static void screen_new(void)
{
    static const int widths[] = { 640, 320, 512, 400, 800 };

    width = widths[upto(5)];
    height = range(4, 50) * 12;
    pitch = width + upto(3) * 32;
    set(0x4db258, height);
    set(0x4db260, pitch);
    set(0x4526f8, pitch);
    set(0x4db264, (uint32_t)(uintptr_t)screens[0] + EDGE);
    noise(screens[0], sizeof screens[0] / 64);
    for (size_t i = 1; i < 64; i++)
        memcpy(screens[0] + i * (sizeof screens[0] / 64), screens[0], sizeof screens[0] / 64);
}

/* ---- sprites */
static unsigned char picture[0x20000];
static int picture_w, picture_h;

static void picture_new(void)
{
    unsigned char *p = picture;

    picture_w = range(1, 200);
    picture_h = range(1, 100);
    *p++ = picture_w;
    *p++ = upto(2) ? 0x80 : 0;                  /* the highest bit of the width is something else */
    *p++ = picture_h;
    *p++ = 0;
    for (int y = 0; y < picture_h; y++) {
        int x = 0;

        while (x < picture_w && upto(12)) {
            int skip = upto(3) ? 0 : range(1, 40), n;

            if (skip > picture_w - x)
                skip = picture_w - x;
            if (skip)
                *p++ = skip;
            x += skip;
            n = range(1, upto(3) ? 20 : 127);
            if (n > picture_w - x)
                n = picture_w - x;
            if (n > 0) {
                *p++ = 0x80 | n;
                noise(p, n);
                p += n;
                x += n;
            }
        }
        *p++ = 0x80;
    }
}

static void sprites(int rounds)
{
    static const struct { const char *name; uint32_t at; Any *ours; } all[] = {
        { "spr_plain", 0x419640, spr_plain }, { "spr_plain_mirror", 0x419820, spr_plain_mirror },
        { "spr_shift", 0x419a50, spr_shift }, { "spr_shift_mirror", 0x419c40, spr_shift_mirror },
        { "spr_translucent", 0x419e30, spr_translucent }, { "spr_translucent_mirror", 0x41a030, spr_translucent_mirror },
        { "spr_silhouette", 0x41a230, spr_silhouette }, { "spr_silhouette_mirror", 0x41a430, spr_silhouette_mirror },
        { "spr_tint", 0x41a650, spr_tint }, { "spr_tint_mirror", 0x41a850, spr_tint_mirror },
    };
    static unsigned char out[2][0x10000];

    for (now = 0; now < rounds; now++) {
        if (now % 16 == 0)
            screen_new();
        picture_new();
        int i = now % 10;
        int y = range(-picture_h - 5, height + 5);
        /* mirrored, x is the right edge */
        int x = i & 1 ? range(-5, width + picture_w + 5) : range(-picture_w - 5, width + 5);
        int arg = upto(256);

        if (upto(3) == 0) {                     /* often wholly on the screen */
            x = i & 1 ? range(picture_w, width - 1) : range(0, width - picture_w);
            y = height > picture_h ? range(0, height - picture_h) : 0;
        }
        set(0x4db25c, width);
        name = all[i].name;
        BOTH(all[i].at, all[i].ours, picture, x, y, arg);
        same_screen();
        if (now % 10 == 0) {
            name = "picture_unpack";
            noise(out[0], sizeof out[0]);
            memcpy(out[1], out[0], sizeof out[0]);
            side = 0; ((Any *)THEIRS(0x41b680))(picture, out[0]);
            side = 1; picture_unpack(picture, out[1]);
            same(out[0], out[1], sizeof out[0], "the picture");
        }
    }
}

/* ---- tiles */
#define TILES 1024
static unsigned char pixels[TILES][1024];
static unsigned char lines[TILES][128 + 32 * 65];

/* the forms a tile has in the game: masks of 32 lines, then the runs */
static void tile_new(int t)
{
    unsigned char *p = lines[t] + 128;
    int solid = t && upto(4) == 0;

    for (int y = 0; y < 32; y++) {
        uint32_t mask = solid ? ~0u : t == 0 ? 0 : upto(3) == 0 ? ~0u : rnd() | rnd() << upto(32);
        unsigned char *count = p++;
        int x = 0;

        if (t && !solid && upto(5) == 0)
            mask = 0;
        *count = 0;
        memcpy(lines[t] + y * 4, &mask, 4);
        for (;;) {
            int from = x, start;

            while (x < 32 && !(mask >> x & 1))
                x++;
            if (x == 32)
                break;
            start = x;
            while (x < 32 && mask >> x & 1)
                x++;
            *p++ = start - from;
            *p++ = x - start;
            ++*count;
        }
        for (x = 0; x < 32; x++)
            pixels[t][y * 32 + x] = mask >> x & 1 ? 1 + upto(255) : 0;
    }
    *((unsigned char *)THEIRS(0x4a8be4) + t) = solid;
    set(0x4a93e4 + t * 4, (uint32_t)(uintptr_t)pixels[t]);
    set(0x4ab3e4 + t * 4, (uint32_t)(uintptr_t)lines[t]);
}

static void tiles(int rounds)
{
    for (int t = 0; t < TILES; t++)
        tile_new(t);
    for (now = 0; now < rounds; now++) {
        if (now % 16 == 0)
            screen_new();
        int t = range(1, TILES - 1);
        int mask = upto(3) ? -1 : (int)(rnd() | rnd());
        int at = EDGE + upto(height > 40 ? height - 32 : 1) * pitch + upto(width - 32);
        int off = range(1, 31), cols = range(1, 31), skip = upto(3) ? 0 : range(1, 31);
        int count = skip ? 32 - skip : range(1, 32);
#define TILE(n, address, ...) do { \
        name = #n; \
        memcpy(game_memory, THEIRS(VARS), VARS_SIZE); \
        memcpy(screens[1], screens[0], sizeof screens[0]); \
        unsigned char *dst = screens[0] + at; \
        side = 0; ((Any *)THEIRS(address))(__VA_ARGS__); \
        dst = screens[1] + at; \
        side = 1; n(__VA_ARGS__); \
        same_screen(); } while (0)
        switch (now % 6) {
        case 0: TILE(tile_draw, 0x411b60, t, dst, mask); break;
        case 1: TILE(tile_draw_clip_top, 0x411c80, off, t, dst, mask); break;
        case 2: TILE(tile_draw_clip_bottom, 0x411dc0, off, t, dst, mask); break;
        case 3: TILE(tile_draw_clip_left, 0x411ee0, skip, count, cols, t, dst, mask); break;
        case 4: TILE(tile_draw_clip_right, 0x412040, skip, count, cols, t, dst, mask); break;
        case 5: {
            int yclip = range(-1, 1), xclip = range(-1, 1);

            TILE(tile_draw_translucent, 0x414cb0, dst, yclip, off, xclip, cols, 0, t);
            break;
        }
        }
    }
}

static void jump(uint32_t from, void *to)
{
    unsigned char *p = THEIRS(from);
    int32_t far = (int32_t)((uint32_t)(uintptr_t)to - (from + 5));

    *p = 0xe9;
    memcpy(p + 1, &far, 4);
}

static void mirrored(void)
{
    name = "tiles_mirror";
    now = 0;
    for (int i = 0; i < 1024; i++)
        *((unsigned char *)THEIRS(MIRROR_FLIP) + i) = upto(2);
    pool_used[0] = pool_used[1] = 0;
    memset(pool, 0, sizeof pool);
    BOTH(0x410cf0, tiles_mirror);
    same(pool[0], pool[1], sizeof pool[0], "the pool");
    if (pool_used[0] != pool_used[1])
        failed++, printf("tiles_mirror: %zu and %zu bytes\n", pool_used[0], pool_used[1]);
    same(THEIRS(0x4a8be4), AT(0x4a8be4), 0x800, "tile_flag");
    for (int i = 1024; i < 2048; i++)
        if (*((unsigned char *)THEIRS(MIRROR_FLIP) + i - 1024)
            && (get(0x4a93e4 + i * 4) - (uint32_t)(uintptr_t)pool[0] != *(uint32_t *)AT(0x4a93e4 + i * 4) - (uint32_t)(uintptr_t)pool[1]
                || get(0x4ab3e4 + i * 4) - (uint32_t)(uintptr_t)pool[0] != *(uint32_t *)AT(0x4ab3e4 + i * 4) - (uint32_t)(uintptr_t)pool[1]))
            failed++, printf("tiles_mirror: another address for tile %d\n", i);
}

/* layer_masks_make can use out2 before it has a value: then it finds what an earlier call left on the stack. Leave zeros there. */
#ifndef LEFT
#define LEFT 0
#endif
static __attribute__((noinline)) void stack_clean(void)
{
    volatile unsigned int left[4096];

    for (int i = 0; i < 4096; i++)
        left[i] = LEFT;
}

/* ---- layers: the masks, and the plane that is drawn with them */
static unsigned short words[64][4];

static void layers(int rounds)
{
    static unsigned char masks[0x8000];
    int open = 0, closed = 0;

    noise(THEIRS(0x4b1400), 0x10000);
    for (now = 0; now < rounds; now++) {
        int view_h, solid;

        do                                      /* wider, and the original itself writes past its rows */
            screen_new();
        while (width > 640);
        solid = upto(4);
        view_h = height;
        set(0x471080, width);
        set(0x470f70, view_h);
        for (int i = 0; i < 1024; i++)
            *((unsigned char *)THEIRS(0x4a2aad) + i) = upto(8) == 0;
        *(unsigned char *)THEIRS(0x452748) = upto(4) == 0;
        for (int w = 0; w < 64; w++)
            for (int k = 0; k < 4; k++) {
                int t = w == 0 || upto(3) == 0 ? 0 : range(1, TILES - 1);

                while (w && upto(4) < solid && !*((unsigned char *)THEIRS(0x4a8be4) + t))
                    t = range(1, TILES - 1);
                words[w][k] = t;
            }
        set(0x46ef20, (uint32_t)(uintptr_t)words);
        set(0x452710, (width + 255) >> 7);
        for (int l = 0; l < 8; l++) {
            *((unsigned char *)THEIRS(0x46eda8) + l) = upto(5) != 0;
            set(0x46ede0 + l * 4, upto(3) ? -upto(128) + 0 : upto(32));
            set(0x46edc0 + l * 4, upto(3) ? upto(32) : 0);
            for (int i = 0; i < 256; i++)
                set(0x46ef40 + (l * 256 + i) * 4, upto(3) ? upto(64) : 0);
        }
        /* the first line of masks keeps bits of the frame before */
        noise(THEIRS(0x4710a0), upto(2) ? 0x8000 : 0);
        name = "layer_masks_make";
        stack_clean();
        BOTH(0x412f70, layer_masks_make);
        same(THEIRS(0x4710a0), AT(0x4710a0), 0x8000, "a mask");
        for (int i = 0; i < 0x8000; i += 4)
            get(0x4710a0 + i) ? open++ : closed++;

        name = "layer_draw_persp";
        noise(THEIRS(0x46eea0), 32);
        noise(THEIRS(0x46eee0), 32);
        noise(THEIRS(0x4a1513 + 0x138), 64);
        set(0x4b11c0, rnd());
        for (int i = 0; i < view_h; i++)
            set(0x4af560 + i * 4, upto(64));
        set(0x44a75c, view_h);
        if (view_h <= (int)(0x4b11c0 - 0x4af560) / 4) {
            memcpy(masks, THEIRS(0x4710a0), sizeof masks);
            BOTH(0x40c9d0, layer_draw_persp, now % 8, 0);
            same_screen();
            same(THEIRS(0x4710a0), AT(0x4710a0), 0x8000, "a mask");
            name = "layer_draw_persp_mmx";
            memcpy(THEIRS(0x4710a0), masks, sizeof masks);
            BOTH(0x40d2b0, layer_draw_persp_mmx, now % 8, 0);
            same_screen();
            same(THEIRS(0x4710a0), AT(0x4710a0), 0x8000, "a mask");
        }
    }
    printf("masks: %d open, %d closed\n", open, closed);
}

static int by_first(const void *a, const void *b) { return *(const unsigned char *)a - *(const unsigned char *)b; }

static void library(int rounds)
{
    static unsigned char items[2][300 * 16];

    name = "qsort";
    for (now = 0; now < rounds; now++) {
        int count = upto(300), size = range(1, 16), keys = range(1, 256);

        noise(items[0], sizeof items[0]);
        for (int i = 0; i < count; i++)
            items[0][i * size] = upto(keys);
        memcpy(items[1], items[0], sizeof items[0]);
        ((void (*)(void *, size_t, size_t, int (*)(const void *, const void *)))THEIRS(0x4408b0))(items[0], count, size, by_first);
        port_qsort(items[1], count, size, by_first);
        same(items[0], items[1], sizeof items[0], "the order");
    }
    name = "rand";
    for (now = 0; now < rounds; now++)
        if (((int (*)(void))THEIRS(0x440bf0))() != port_rand())
            failed++, printf("rand\n");
}

static void sums(int rounds)
{
    name = "fixmul";
    for (now = 0; now < rounds; now++) {
        int a = (int)rnd() >> upto(31), b = (int)rnd() >> upto(31);

        if (((int (*)(int, int))THEIRS(0x40d290))(a, b) != fixmul(a, b))
            failed++, printf("fixmul %d %d\n", a, b);
    }
    name = "fps_get";
    for (now = 0; now < 200; now++) {
        for (int i = 0; i < 256; i++)
            set(0x454468 + i * 4, 3000 + upto(3000));
        memcpy(game_memory, THEIRS(VARS), VARS_SIZE);
        if (((int (*)(void))THEIRS(0x4271d0))() != fps_get())
            failed++, printf("fps_get\n");
    }
}

int main(int argc, char **argv)
{
    static unsigned char stack[0x10000];
    static const struct { uint32_t to, from, size; } parts[] = {
        { 0x401000, 0x400, 0x44e00 }, { 0x446000, 0x45200, 0x19c4 }, { 0x448000, 0x46c00, 0xa200 } };
    const char *part = argc > 2 ? argv[2] : "";
    int rounds = argc > 3 ? atoi(argv[3]) : 3000;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    stack_t other = { .ss_sp = stack, .ss_size = sizeof stack };
    struct sigaction act = { .sa_handler = crashed, .sa_flags = SA_ONSTACK };

    if (!f) {
        fprintf(stderr, "usage: drawtest Battery.exe [part [rounds]]\n");
        return 1;
    }
    if (mmap(THEIRS(BASE), VARS + VARS_SIZE - BASE, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0)
        != THEIRS(BASE)) {
        perror("0x400000");
        return 1;
    }
    for (int i = 0; i < 3; i++)
        if (fseek(f, parts[i].from, SEEK_SET) != 0 || fread(THEIRS(parts[i].to), 1, parts[i].size, f) != parts[i].size)
            return fprintf(stderr, "%s is too short\n", argv[1]), 1;
    fclose(f);
    sigaltstack(&other, NULL);
    sigaction(SIGSEGV, &act, NULL);
    sigaction(SIGILL, &act, NULL);
    /* the routines of the original that are not drawing: ours */
    jump(0x42a830, (void *)pool_alloc);
    jump(0x42a9e0, (void *)pool_begin);
    jump(0x42aa40, (void *)pool_end);
    jump(0x41fcd0, (void *)time_ms);
    noise(THEIRS(0x4c58e0), 0x10000);           /* trans_lut */
    noise(THEIRS(0x4d5900), 0x4000);            /* shade_tables */

#define PART(x) (!*part || strcmp(part, x) == 0)
    if (!PART("library") && !PART("sprites") && !PART("tiles") && !PART("layers"))
        return fprintf(stderr, "no part %s\n", part), 1;
    if (PART("library")) {
        library(rounds);
        sums(rounds);
    }
    if (PART("sprites"))
        sprites(rounds * 10);
    if (PART("tiles"))
        tiles(rounds * 6);
    if (PART("layers")) {
        if (*part)
            tiles(1);                           /* it makes the tiles that the layers are made of */
        mirrored();
        layers(rounds / 4);
    }
    printf("%s: %d differences\n", failed ? "FAILED" : "ok", failed);
    return failed != 0;
}
