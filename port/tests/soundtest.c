/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* soundtest.c: src/galaxy.c and the loaders against the original's own machine code.
 *
 *     soundtest Battery.exe Music.xm [seconds [seed]]
 *
 * As drawtest.c: the original at 0x400000, the same variables for both, the original's routine and ours, and then the sound and all the variables of
 * the sound library have to be the same. First the music as it is, with samples of the game's kind over it; then with patterns made at random,
 * which have every effect. The original stays on this computer: only its owner can run this test. */
#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "../../src/galaxy/galaxy.h"

#define BASE 0x400000
#define VARS 0x446000
#define VARS_SIZE 0x97000
#define SOUND 0x45b2c4                  /* GALAXY's variables, up to its callback */
#define SOUND_END 0x45cef4
int galaxy_set_memory(void *, void *, void *), galaxy_set_files(void *, void *, void *, void *), galaxy_music_load(void *, int);
extern char game_memory[];
#define THEIRS(address) ((void *)(uintptr_t)(address))
#define OURS(address) (game_memory + (address) - VARS)
#define FROM_THEIRS __attribute__((force_align_arg_pointer))    /* the original keeps the stack at 4 bytes */

void audio_lock(void) {}
void audio_unlock(void) {}

static uint32_t seed = 1;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; return seed ^= seed << 5; }
static int upto(int n) { return (int)(rnd() % (unsigned)n); }
static int one_in(int n) { return upto(n) == 0; }

static int side, failed;
static const char *name = "start";
static long at;

static sigjmp_buf stopped;
static int may_stop;

static void crashed(int s)
{
    if (s == SIGFPE && !side && may_stop)      /* a period too low to divide by: the original stops, and there is nothing to compare */
        siglongjmp(stopped, 1);
    char text[200];
    int n = snprintf(text, sizeof text, "%s, sample %ld: signal %d in %s\n", name, at, s, side ? "ours" : "the original");

    if (write(2, text, n) < 0)
        _exit(3);
    _exit(2);
}

static void different(const char *what, long where, unsigned theirs, unsigned ours)
{
    if (failed++ < 20)
        printf("%s, sample %ld: %s 0x%lx: %x, ours %x\n", name, at, what, where, theirs, ours);
}

/* ---- memory and the file, for both */
static struct { char *p; unsigned size; } blocks[2][4000];
static int used[2];
static FROM_THEIRS void *get_memory(unsigned size)
{
    char *p = calloc(1, size + 0x4100);         /* the original looks past the end of an instrument when a note is let go */

    if (used[side] < 4000) {
        blocks[side][used[side]].p = p;
        blocks[side][used[side]++].size = size;
    }
    return p;
}
static FROM_THEIRS void *more_memory(void *old, unsigned size)
{
    unsigned had = 0;
    char *p;

    for (int i = 0; i < used[side]; i++)
        if (blocks[side][i].p == old)
            had = blocks[side][i].size;
    p = get_memory(size);
    memcpy(p, old, had < size ? had : size);
    return p;
}
static FROM_THEIRS void no_free(void *p) { (void)p; }
static FROM_THEIRS int f_read(void *to, int size, int n, void *f) { return fread(to, size, n, f); }
static FROM_THEIRS int f_seek(void *f, int to, int from) { return fseek(f, to, from); }
static FROM_THEIRS int f_tell(void *f) { return ftell(f); }
static FROM_THEIRS int f_write(void *from, int size, int n, void *f) { (void)from; (void)size; (void)f; return n; }

/* the same, or both a pointer to the same place in the same block */
static int same_pointer(const char *a, const char *b)
{
    uint32_t p, q;

    memcpy(&p, a, 4);
    memcpy(&q, b, 4);
    if (p == q)
        return 1;
    for (int i = 0; i < used[0] && i < used[1]; i++) {
        uint32_t from = (uint32_t)(uintptr_t)blocks[0][i].p;

        if (p >= from && p <= from + blocks[0][i].size)
            return q - (uint32_t)(uintptr_t)blocks[1][i].p == p - from;
    }
    return 0;
}

static void compare_loaded(const char *what, const char *a, const char *b, int size, long where)
{
    for (int i = 0; i < size; i++) {
        int ok = a[i] == b[i];

        for (int k = i - 3; !ok && k <= i; k++)
            ok = k >= 0 && k + 4 <= size && same_pointer(a + k, b + k);
        if (!ok) {
            different(what, where + i, (unsigned char)a[i], (unsigned char)b[i]);
            return;
        }
    }
}

/* ---- calling both */
typedef int Any();
#define BOTH(result, address, ours, ...) do { \
        side = 0; result[0] = ((Any *)THEIRS(address))(__VA_ARGS__); __asm__("emms"); \
        side = 1; result[1] = ours(__VA_ARGS__); __asm__("emms"); \
    } while (0)

static int unlike(uint32_t v)           /* a variable that may differ */
{
    return (v >= 0x45b2e0 && v < 0x45b2e4) || (v >= 0x45ceb8 && v < 0x45cee4)           /* the original's buffers and tables */
        || v == 0x45ce9f || v == 0x45cee6 || v == 0x45cee7 || (v >= 0x45ceb0 && v < 0x45ceb8)            /* how it mixes, and its pieces for the echo */
        || (v >= 0x45b2c4 && v < 0x45b2fc);                                             /* the output */
}

static void compare_variables(void)
{
    const unsigned char *a = THEIRS(SOUND), *b = (void *)OURS(SOUND);

    if (memcmp(a, b, SOUND_END - SOUND) == 0)
        return;
    for (uint32_t v = SOUND; v < SOUND_END; v++)
        if (a[v - SOUND] != b[v - SOUND] && !unlike(v)) {
            if (v >= 0x45b2fc && v < 0x45b2fc + 64 * 0x50)
                printf("channel %d, +0x%x: ", (int)(v - 0x45b2fc) / 0x50, (int)(v - 0x45b2fc) % 0x50);
            different("variable", v, a[v - SOUND], b[v - SOUND]);
            if (failed > 20)
                return;
        }
}

/* the variables of the original for ours too: what is loaded is the same, and then the pointers are as well */
static void take_over(void)
{
    char keep[0x40];

    memcpy(keep, OURS(0x44e5c8), sizeof keep);
    memcpy(OURS(SOUND), THEIRS(SOUND), SOUND_END - SOUND);
    memcpy(OURS(0x44e5c8), keep, sizeof keep);
}

/* ---- samples as the game has them, made of noise and a wave */
#define SAMPLES 12
static Sample *samples[SAMPLES];
static void samples_make(void)
{
    for (int i = 0; i < SAMPLES; i++) {
        Sample *s = samples[i] = calloc(1, sizeof *s);
        int n = 200 + upto(9000), wide = i & 1 ? 2 : 1, half;

        memcpy(s->id, "SAMP", 4);
        s->size = 0x38;
        s->pan = upto(65);
        s->volume = upto(65);
        s->flags = (i & 1 ? SF_16BIT : 0) | (i & 2 ? SF_LOOP : 0) | (i == 6 || i == 7 ? SF_PINGPONG : 0) | (i >= 8 && i < 10 ? SF_STEREO : 0);
        n &= ~1;
        s->length = s->loop_end = n;
        s->loop_start = s->flags & SF_LOOP ? upto(n - 100) & ~1 : 0;
        s->rate = 4000 + upto(41000);
        half = 3 * n + 200;                     /* the mixer reads a little more, and one with ping-pong the way back */
        s->data = calloc(half, wide);
        for (int k = 0; k < half; k++) {
            int v = (k * 700 % 60000 - 30000) / 2 + upto(20000) - 10000;

            if (wide == 2)
                ((short *)s->data)[k] = v;
            else
                s->data[k] = v >> 8;
        }
    }
}

/* one of the calls of the game */
static void call(void)
{
    int r[2], k = upto(8), i;

    switch (upto(8)) {
    case 0: case 1: case 2: {
        Sample *s = samples[upto(SAMPLES)];
        int rate = one_in(4) ? -1 : 2000 + upto(60000), volume = one_in(4) ? -1 : upto(70), pan = one_in(4) ? -1 : one_in(8) ? 128 : upto(65);
        int number = one_in(3) ? k + 1 : 0, keep = one_in(6);

        BOTH(r, 0x438a5c, galaxy_sample_play, number, s, rate, volume, pan, keep);
        if (r[0]) r[0] -= 0x45b2fc;
        if (r[1]) r[1] -= (int)(uintptr_t)OURS(0x45b2fc);
        break;
    }
    case 3: case 4: {
        int rate = one_in(3) ? -1 : 2000 + upto(60000), volume = one_in(3) ? -1 : upto(70), pan = one_in(3) ? -1 : upto(65);

        side = 0; r[0] = ((Any *)THEIRS(0x438c7d))(0x45b2fc + k * 0x50, rate, volume, pan);
        side = 1; r[1] = galaxy_sample_change(&gal_channels[k], rate, volume, pan);
        break;
    }
    case 5:
        side = 0; r[0] = ((Any *)THEIRS(0x438cfd))(0x45b2fc + k * 0x50);
        side = 1; r[1] = galaxy_channel_stop(&gal_channels[k]);
        break;
    case 6:
        i = upto(130); k = one_in(3) ? 0 : upto(0x30);
        BOTH(r, 0x438d52, galaxy_music_volume, i, k);
        break;
    default:
        i = upto(130); k = one_in(3) ? 0 : upto(0x30);
        BOTH(r, 0x438da1, galaxy_sample_volume, i, k);
        break;
    }
    if (r[0] != r[1])
        different("the result of a call", 0, r[0], r[1]);
}

/* patterns with everything, in the memory of both */
static void patterns_random(void)
{
    int patterns = gal_last + 1, insts = 0, good[128];

    for (int i = 0; i < 128; i++)
        if (gal_insts[i] && gal_insts[i]->nsamples)
            good[insts++] = i;
    if (patterns > 40)
        patterns = 40;
    for (int i = 0; i < patterns; i++) {
        unsigned char *p = malloc(64 * 32 * 7 + 100), *q = p;

        *q++ = 63;
        for (int r = 0; r < 64; r++) {
            for (int c = 0; c < gal_loaded; c++) {
                int what = upto(8) << 5;

                if (!what || one_in(2))
                    continue;
                *q++ = c | what;
                if (what & NOTE_EFFECT) {
                    int fx = upto(16), param = one_in(4) ? 0 : upto(256);

                    if (fx == 15)
                        param = one_in(2) ? 1 + upto(12) : 40 + upto(200);
                    if (fx == 11)
                        param = upto(patterns);
                    if (fx == 13)
                        param = upto(6) << 4 | upto(10);
                    if (fx == 14 && param >> 4 == 6 && one_in(2))
                        param = 0x60;
                    *q++ = param;
                    *q++ = fx;
                }
                if (what & NOTE_NOTE) {
                    *q++ = one_in(4) ? 0 : 1 + good[upto(insts)];
                    *q++ = one_in(8) ? 0x80 : one_in(6) ? 0 : 20 + upto(70);
                }
                if (what & NOTE_VOLUME)
                    *q++ = upto(65);
            }
            *q++ = 0;
        }
        gal_patterns[i] = p;
        gal_orders[i] = i;
    }
    gal_last = patterns - 1;
    for (int i = 0; i < gal_loaded; i++)                /* the original stops at a note without one */
        if (gal_channels[gal_sfx + i].inst > 127)
            gal_channels[gal_sfx + i].inst = good[0];
}

static void play(const char *what, long samples_to_go, int calls)
{
    static short sound[2][4096 * 2 + 64];

    name = what;
    for (at = 0; at < samples_to_go && failed < 20; ) {
        int n = one_in(5) ? 1 + upto(4096) : 1 + upto(700);

        memset(sound, 0x55, sizeof sound);
        side = 0; ((Any *)THEIRS(0x437e7f))(sound[0], n); __asm__("emms");
        side = 1; galaxy_mix_music((char *)sound[1], n);
        if (memcmp(sound[0], sound[1], sizeof sound[0]) != 0) {
            int i = 0;

            while (sound[0][i] == sound[1][i]) i++;
            different("music", i, (unsigned short)sound[0][i], (unsigned short)sound[1][i]);
        }
        side = 0; ((Any *)THEIRS(0x437eea))(sound[0], n); __asm__("emms");
        side = 1; galaxy_mix_samples((char *)sound[1], n);
        if (memcmp(sound[0], sound[1], sizeof sound[0]) != 0) {
            int i = 0;

            while (sound[0][i] == sound[1][i]) i++;
            different("sound", i, (unsigned short)sound[0][i], (unsigned short)sound[1][i]);
        }
        compare_variables();
        at += n;
        while (calls && one_in(4))
            call();
    }
}

int main(int argc, char **argv)
{
    static unsigned char stack[0x10000];
    static const struct { uint32_t to, from, size; } parts[] = {
        { 0x401000, 0x400, 0x44e00 }, { 0x446000, 0x45200, 0x19c4 }, { 0x448000, 0x46c00, 0xa200 } };
    static const struct { uint32_t at, size; } buffers[] = {
        { 0x45ced0, 0x26800 }, { 0x45ceb8, 0x8000 }, { 0x45cec0, 0x2000 }, { 0x45cec8, 0x2000 }, { 0x45b2e0, 0x2ee00 }, { 0x45b2f2, 0x2ee00 } };
    static int stops, runs;
    static long random_samples;
    int seconds = argc > 3 ? atoi(argv[3]) : 30, r[2];
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL, *music = argc > 2 ? fopen(argv[2], "rb") : NULL;
    stack_t other = { .ss_sp = stack, .ss_size = sizeof stack };
    struct sigaction act = { .sa_handler = crashed, .sa_flags = SA_ONSTACK };

    if (!f || !music) {
        fprintf(stderr, "usage: soundtest Battery.exe Music.xm [seconds [seed]]\n");
        return 1;
    }
    if (argc > 4)
        seed = atoi(argv[4]) * 2 + 1;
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
    sigaction(SIGFPE, &act, NULL);
    memcpy(game_memory, THEIRS(VARS), VARS_SIZE);
    samples_make();

    for (int round = 0; round < 4 && failed < 20; round++) {
        int rate = round & 1 ? 44100 : 22050, flags = round & 2 ? 3 : 7;
        static char what[4][60];
        static unsigned char *given[6];

        name = "loading";
        used[0] = used[1] = 0;
        BOTH(r, 0x43843d, galaxy_reset);
        for (int i = 0; i < 6; i++) {                   /* what galaxy_init gives it */
            unsigned char *p = mmap(NULL, buffers[i].size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

            memcpy(THEIRS(buffers[i].at), &p, 4);
            given[i] = p;
            if (i == 3)
                *p = 0xc3;
        }
        BOTH(r, 0x4351f0, galaxy_set_memory, (void *)get_memory, (void *)more_memory, (void *)no_free);
        BOTH(r, 0x435240, galaxy_set_files, (void *)f_read, (void *)f_seek, (void *)f_tell, (void *)f_write);
        BOTH(r, 0x438e83, galaxy_sample_channels, 8);
        BOTH(r, 0x4383a0, galaxy_set_rate, rate);
        if (!round && *(unsigned char *)THEIRS(0x45cee6) != 1)
            return printf("the original does not take MMX here\n"), 1;
        side = 0; rewind(music); r[0] = ((Any *)THEIRS(0x434c70))(music, 4);
        side = 1; rewind(music); r[1] = galaxy_music_load(music, 4);
        if (r[0] != 0 || r[1] != 0)
            return printf("loading %s: %d, ours %d\n", argv[2], r[0], r[1]), 1;
        if (used[0] != used[1])
            different("blocks", 0, used[0], used[1]);
        for (int i = 0; i < used[0] && i < used[1]; i++) {
            if (blocks[0][i].size != blocks[1][i].size)
                different("size of block", i, blocks[0][i].size, blocks[1][i].size);
            else
                compare_loaded("loaded", blocks[0][i].p, blocks[1][i].p, blocks[0][i].size, i * 0x1000000L);
        }
        compare_loaded("variable", THEIRS(0x45b2fc), OURS(0x45b2fc), 0x45ceb0 - 0x45b2fc, 0x45b2fc);
        if (!round)
            printf("%s: %d blocks, %d channels, %d orders\n", argv[2], used[0], gal_loaded, gal_last + 1);
        take_over();
        BOTH(r, 0x4385a3, galaxy_output_prepare, 0, flags, 100);
        if (r[0] || r[1])
            different("the result of galaxy_output_prepare", 0, r[0], r[1]);
        compare_variables();
        snprintf(what[round], sizeof what[round], "%d Hz, flags %d", rate, flags);
        play(what[round], rate / 4, 1);                 /* samples without music */
        BOTH(r, 0x438642, galaxy_music_start);
        if (r[0] || r[1])
            different("the result of galaxy_music_start", 0, r[0], r[1]);
        play(what[round], (long)rate * seconds, 0);
        play(what[round], (long)rate * seconds, 1);

        /* the same with patterns of our own, with both kinds of period */
        BOTH(r, 0x4387c2, galaxy_music_stop);
        snprintf(what[round], sizeof what[round], "random patterns, %d Hz, flags %d", rate, flags);
        for (volatile int again = 0; again < 20 && failed < 20; again++) {
            patterns_random();
            gal_45ce9e = (gal_45ce9e & ~1) | (again & 1);
            gal_45ce08 = 255;
            gal_45ce05 = 0;
            gal_45ce0b = gal_45ce0c = 1;
            for (uint32_t v = 0x45b2fc; v < 0x45ceb0; v++)
                *(char *)THEIRS(v) = *OURS(v);
            BOTH(r, 0x438642, galaxy_music_start);
            for (int i = 0; i < 6; i++)                 /* it moves them while it mixes */
                memcpy(THEIRS(buffers[i].at), &given[i], 4);
            runs++;
            may_stop = 1;
            if (sigsetjmp(stopped, 1) == 0)
                play(what[round], (long)rate * seconds / 2, 1);
            else
                stops++;
            __asm__("emms");
            may_stop = 0;
            random_samples += at;
        }
        BOTH(r, 0x43861d, galaxy_output_stopped);
        BOTH(r, 0x4387c2, galaxy_music_stop);
        memset(THEIRS(0x45ce57), 0, 1);
    }
    printf("%d runs of random patterns, %ld samples; the original stopped in %d\n", runs, random_samples, stops);
    printf("%s: %d differences\n", failed ? "FAILED" : "ok", failed);
    return failed != 0;
}
