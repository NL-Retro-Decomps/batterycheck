/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* galaxy.c: the half of the GALAXY Music System that is assembler in the original, as C: the player of the music, its effects and the mixer
 * (src/galaxy/gal_note.c, gal_fx.c, gal_play.c, gal_api.c, gal_mmx.c, gal_gas.s). Each function names the routine it stands for, and works on the
 * original's variables. port/tests/soundtest.c compares it with those routines.
 *
 * Of the original's mixers this is the one for MMX, 16 bits and stereo, which every computer since 1997 took. Not here: the echo (the original has
 * it and never uses it), GALAXY's own kind of music (.am: the game has none), and samples that are played from a file while they are read. */
#include <stdint.h>
#include <string.h>
#include "../../src/galaxy/galaxy.h"
#include "port.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

extern short *gal_waves[4];             /* sine, falling ramp, square, sine */
extern u16 gal_notes_down[16];          /* 2^(-n/12), * 32768 */
extern u16 gal_tunes[16];               /* rate for each of the 16 tunes, * 32768 */
extern u16 gal_periods[];               /* for periods in equal steps: 2^(n/768), * 32768 */
extern u16 gal_rates[];                 /* period of each note, for the others */
extern u16 gal_curve[65];               /* how loud each volume is */

#define EQUAL_STEPS 1                   /* gal_45ce9e: not set: the periods are in equal steps */
#define NOTE_OFF 0x7f
#define MUSIC_ON (gal_45ce9c == 1)
/* ticks since the row began */
#define TICK ((u8)(gal_45ce07 - gal_45ce0b))

static Instrument *instrument(const Channel *c)
{
    return c->inst < 128 ? gal_insts[c->inst] : NULL;
}

/* ---- the player: src/galaxy/gal_note.c */

/* 0x4361d0: the period of a note */
static u16 period_of(Channel *c, u8 note)
{
    Instrument *in;
    Sample *s;

    if (!(gal_45ce9e & EQUAL_STEPS))
        return 0x7800 - (signed char)note * 256;
    in = instrument(c);
    if (!in)
        return gal_rates[note];
    s = &in->samples[in->map[note]];
    if (!s->rate)
        s->rate = 8363;
    return (u64)gal_rates[note] * 8363 / s->rate;
}

/* how far one sample of the output goes in the sample */
static void step_set(Channel *c, u32 rate)
{
    c->step = rate / gal_rate;
    c->step_frac = ((rate % gal_rate & 0xffff) << 16) / (u16)gal_rate;
}

/* 0x436232 */
static void period_set(Channel *c, u16 period)
{
    if (!period)
        return;
    if (gal_45ce9e & EQUAL_STEPS) {
        step_set(c, 0x369de40 / period);
    } else {
        int part = period % 0xc00;

        step_set(c, ((u64)c->rate << ((20 - period / 0xc00) & 31)) / gal_periods[(part >> 2) + (part >> 1 & 1)]);
    }
}

static void envelopes_start(Channel *c)
{
    c->vol_env_time = 0;
    c->vol_env_point = 0;
    c->vol_env = 0x4000;
    c->pan_env_time = 0;
    c->pan_env_point = 0;
    c->pan_env = 0x2000;
    c->fade = 0x4000;
}

/* the sample of the channel's note from its start; 0 when there is none */
static int sample_start(Channel *c, const Sample *s)
{
    int data = (int)(uintptr_t)s->data;

    if (s->flags & SF_16BIT)
        data = (u32)data >> 1;
    if (!data)
        return 0;
    c->start = data;
    c->end = s->length + data;
    c->loop_start = s->loop_start + data;
    c->pos = data;
    c->pos_frac = 0;
    c->rate = s->rate;
    c->flags = s->flags;
    return 1;
}

static void note_start(Channel *c)
{
    c->playing = 255;
    c->started = 1;
    c->vib_pos &= c->vib_keep;
    c->trem_pos &= c->trem_keep;
}

/* 0x436527: the next row of the pattern */
static void row(void)
{
    const u8 *p = gal_45cdfc;
    int i;
    u8 b;

    for (i = 0; i < gal_loaded; i++) {
        Channel *c = &gal_channels[gal_sfx + i];

        c->fx = 0;
        c->param = 0;
        c->period = c->period2;
        period_set(c, c->period);
    }
    gal_45ce04 += gal_45ce0c;
    if (p) {
        for (i = (u8)(gal_45ce0c - 1); i; i--)          /* rows to skip */
            while ((b = *p++) != 0)
                p += (b >> 5 & 3) + (b >> 6 & 2);
        while ((b = *p++) != 0) {
            Channel *c = &gal_channels[(u8)((b & 0x1f) + gal_sfx)];

            if (b & NOTE_EFFECT) {
                c->param = *p++;
                c->fx = *p++;
            }
            if (b & NOTE_NOTE) {
                u8 number = *p++, note = *p++ - 1;
                Instrument *in;

                if (!((number - 1) & 0x80)) {
                    c->inst = number - 1;
                    envelopes_start(c);
                }
                if (!(note & 0x80)) {
                    c->note = note;
                    if (note != NOTE_OFF) {
                        u16 period = period_of(c, note);

                        in = instrument(c);
                        if (c->fx == 3 || c->fx == 5) {
                            c->slide_to = period;
                        } else {
                            c->period = c->period2 = period;
                            if (!((c->fx & 15) == 14 && c->param >> 4 == 13)    /* ED starts the note later */
                                && in && in->map[note] < in->nsamples) {
                                Sample *s = &in->samples[in->map[note]];

                                c->inst_sample = in->map[note];
                                c->playing = 0;
                                if (sample_start(c, s)) {
                                    if (s->flags & 0x20)
                                        c->pan = s->pan;
                                    note_start(c);
                                    envelopes_start(c);
                                    period_set(c, c->period);
                                }
                            }
                        }
                    }
                }
                in = instrument(c);
                /* With note 0x7f the original looks behind the end of `map` (0x436527, L10), and finds what is there: env_flags */
                if (number && in)
                    c->volume = c->volume2 = in->samples[((u8 *)in)[0x27 + c->note]].volume;
            }
            if (b & NOTE_VOLUME)
                c->volume = c->volume2 = *p++;
        }
    }
    gal_45ce0c = 1;
    gal_45cdfc = (void *)p;
}

/* ---- the effects: src/galaxy/gal_fx.c */
static void effect_over(Channel *c)
{
    c->fx = 0;
    c->param = 0;
}

static void period_new(Channel *c, u16 period)
{
    c->period = c->period2 = period;
    period_set(c, period);
}

static void slide_up(Channel *c, u16 by)                /* a lower period is a higher note */
{
    u16 most = c->period - gal_45cea8;

    period_new(c, c->period - (by < most ? by : most));
}

static void slide_down(Channel *c, u16 by)
{
    u16 most = gal_45ceaa - c->period;

    period_new(c, c->period + (by < most ? by : most));
}

static void slide_to_note(Channel *c)                   /* 0x436922, L1 */
{
    u16 at = c->period, to = c->slide_to, by = c->slide_param << 4, far = at < to ? to - at : at - to;

    if (!TICK)
        return;
    if (by >= far) {
        by = far;
        effect_over(c);
    }
    period_new(c, at < to ? at + by : at - by);
}

static u8 two_halves(u8 old, u8 param)                  /* a half that is 0 stays as it was */
{
    if (param & 15)
        old = (old & 0xf0) | (param & 15);
    if (param & 0xf0)
        old = (old & 15) | (param & 0xf0);
    return old;
}

static void vibrato(Channel *c)
{
    if (!TICK)
        return;
    c->vib_pos = (c->vib_pos + (c->vib_param >> 4)) & 0x3f;
    c->period = (gal_waves[c->vib_wave & 3][c->vib_pos] * (c->vib_param & 15) >> 3) + c->period2;
    period_set(c, c->period);
}

static void volume_slide(Channel *c)                    /* 0x436b99 */
{
    u8 by = c->param;

    if (!TICK)
        return;
    if (by > 15)
        by = -(by >> 4);
    c->volume -= by;
    if (c->volume > 64)
        c->volume = (by & 0x80) >> 1;
    c->volume2 = c->volume;
}

static void tempo_set(u8 tempo)
{
    gal_45ce06 = tempo;
    gal_45cea6 = gal_rate * 5 / (tempo * 2);
}

static void effect_e(Channel *c)                        /* 0x436c6f */
{
    u8 n = c->param & 15, t = TICK;
    Instrument *in;
    Sample *s;

    switch (c->param >> 4) {
    case 1:
        if (!t)
            slide_up(c, n << 4);
        break;
    case 2:
        if (!t)
            slide_down(c, n << 4);
        break;
    case 3:
        effect_over(c);
        break;
    case 4:
        c->vib_wave = n & 3;
        c->vib_keep = -(n >> 2 & 1);
        effect_over(c);
        break;
    case 5:
        c->rate = (u16)(8363u * gal_tunes[n] >> 15);
        effect_over(c);
        break;
    case 6:
        if (!n) {
            c->loop_row = gal_45ce04;
            break;
        }
        if (--c->loop_count) {
            if (c->loop_count & 0x80)
                c->loop_count = n;
            gal_45ce0c = c->loop_row + 1;
            gal_45ce08 += gal_45ce05;
            gal_45ce05 = 0;
        }
        effect_over(c);
        break;
    case 7:
        c->trem_wave = n & 3;
        c->trem_keep = -(n >> 2 & 1);
        effect_over(c);
        break;
    case 8:
        c->pan = n * 4 + 2;
        break;
    case 9:
        if (n && t % n == 0) {
            c->pos = c->start;
            c->pos_frac = 0;
            c->started = 1;
        }
        break;
    case 10:
        if (!t) {
            c->volume += n;
            if (c->volume > 64)
                c->volume = 64;
            c->volume2 = c->volume;
        }
        break;
    case 11:
        if (!t) {
            c->volume -= n;
            if (c->volume > 64)
                c->volume = 0;
            c->volume2 = c->volume;
        }
        break;
    case 12:
        if (n < t)
            c->volume = c->volume2 = 0;
        break;
    case 13:                                            /* 0x436f3e */
        in = instrument(c);
        if (t < n || !in)
            break;
        c->inst_sample = ((u8 *)in)[0x27 + c->note];
        s = &in->samples[c->inst_sample];
        if (!sample_start(c, s))
            break;
        note_start(c);
        period_set(c, c->period);
        effect_over(c);
        break;
    case 14:
        gal_45ce09 = n;
        effect_over(c);
        break;
    }
}

static void effect(Channel *c)
{
    u8 p = c->param, t = TICK;
    int n;

    switch (c->fx & 15) {
    case 0:                                             /* 0x43683e */
        if (t) {
            n = t % 3 == 0 ? 0 : t % 3 == 1 ? p >> 4 : p & 15;
            c->period = (u16)c->period2 * gal_notes_down[n] >> 15;
            period_set(c, c->period);
        }
        break;
    case 1:
        if (t)
            slide_up(c, p << 4);
        break;
    case 2:
        if (t)
            slide_down(c, p << 4);
        break;
    case 3:
        if (p)
            c->slide_param = p;
        slide_to_note(c);
        break;
    case 4:
        c->vib_param = two_halves(c->vib_param, p);
        vibrato(c);
        break;
    case 5:
        volume_slide(c);
        slide_to_note(c);
        break;
    case 6:
        volume_slide(c);
        vibrato(c);
        break;
    case 7:                                             /* 0x436a8a */
        c->trem_param = two_halves(c->trem_param, p);
        if (t) {
            u8 v;

            c->trem_pos = (c->trem_pos + (c->trem_param >> 4)) & 0x3f;
            v = (gal_waves[c->trem_wave & 3][c->trem_pos] * (c->trem_param & 15) >> 6) + c->volume2;
            c->volume = v > 64 ? (~v & 0x80) >> 1 : v;
        }
        break;
    case 8:                                             /* 0x436b1d */
        n = p;
        if (n > 128)
            n -= 4;
        if (n < 128 || p == 128)
            c->pan = (n >> 1) + (n & 1);
        else
            c->pan = n <= 0xc0 ? n : 0xa0;
        break;
    case 9:                                             /* 0x436b47 */
        if (p)
            c->offset_param = p;
        c->pos = c->start + (c->offset_param << 8);
        if ((u32)c->pos >= (u32)c->end)
            c->pos = c->end - 1;
        c->pos_frac = 0;
        c->started = 1;
        effect_over(c);
        break;
    case 10:
        volume_slide(c);
        break;
    case 11:                                            /* 0x436bdb */
        if (p <= gal_last && (gal_45ce9d == 1 || p > gal_45ce08)) {
            gal_45ce05 = 0;
            gal_45ce08 = p - 1;
        }
        effect_over(c);
        break;
    case 12:
        c->volume = c->volume2 = p > 64 ? 64 : p;
        effect_over(c);
        break;
    case 13:
        gal_45ce05 = 0;
        gal_45ce0c = (p >> 4) * 10 + (p & 15) + 1;
        effect_over(c);
        break;
    case 14:
        effect_e(c);
        break;
    case 15:                                            /* 0x436c80 */
        if (p > 32)
            tempo_set(p);
        else if (p)
            gal_45ce07 = gal_45ce0b = p;
        else
            gal_45ce9c = 0;
        effect_over(c);
        break;
    }
}

/* 0x4367f4 */
static void effects(void)
{
    int n = gal_sfx, i;

    if (!n)
        return;
    if (MUSIC_ON)
        n += gal_loaded;
    for (i = 0; i < n; i++)
        if (gal_channels[i].fx | gal_channels[i].param)
            effect(&gal_channels[i]);
}

typedef struct { short *now, *step, *time; u8 *point; } Envelope;

/* half of 0x43703b: flags 1 in use, 2 it waits at a point, 4 it repeats */
static void envelope(const Envelope *e, const EnvPoint *points, int flags, int last, int sustain, int start, int end, int off)
{
    const EnvPoint *p = &points[*e->point];

    if (!(flags & 1))
        return;
    if ((u16)*e->time >= p->time) {
        int far, by;

        if (flags & 4 && *e->point == end) {
            *e->point = start;
            p = &points[start];
            *e->time = p->time;
        }
        if ((flags & 2 && !off && *e->point == sustain) || *e->point >= last)
            return;
        *e->now = p->value << 8;
        by = (short)((p[1].value - p->value) << 8);
        far = (short)(p[1].time - p->time);
        *e->step = far ? by / far : by;
        ++*e->point;
    }
    *e->now += *e->step << 4;
    *e->time += 16;
}

static void envelopes(void)
{
    int n = (u8)(gal_loaded + gal_sfx), i;

    for (i = 0; i < n; i++) {
        Channel *c = &gal_channels[i];
        Instrument *in = instrument(c);
        int off = c->note == NOTE_OFF;

        if (!in)
            continue;
        envelope(&(Envelope){ &c->vol_env, &c->vol_env_step, &c->vol_env_time, &c->vol_env_point }, in->vol_env, in->env_flags & 15,
                 in->env_last & 15, in->env_sustain & 15, in->env_loop_start & 15, in->env_loop_end & 15, off);
        envelope(&(Envelope){ &c->pan_env, &c->pan_env_step, &c->pan_env_time, &c->pan_env_point }, in->pan_env, in->env_flags >> 4,
                 in->env_last >> 4, in->env_sustain >> 4, in->env_loop_start >> 4, in->env_loop_end >> 4, off);
        if (off) {
            if (!(in->env_flags & 1))
                c->vol_env = 0;
            c->fade -= in->fade << 4;
            if (c->fade < 0)
                c->fade = 0;
        }
    }
}

/* one step of a main volume to where it goes */
static void volume_step(u8 *now, u8 *step, u8 to)
{
    u8 by = to - *now;

    if (to < *now ? (signed char)by <= (signed char)*step : by >= *step)
        by = *step;
    *now += by;
    *step = by;
}

/* 0x4372a6 */
static void volumes(void)
{
    int i;

    volume_step(&gal_volume_45ce4f, &gal_45ce50, gal_45ce51);
    volume_step(&gal_volume_45ce52, &gal_45ce53, gal_45ce54);
    for (i = 0; i < 64; i++)
        gal_channels[i].main_volume = (gal_channels[i].since ? gal_volume_45ce52 : gal_volume_45ce4f) >> 1;
}

/* the pattern of the next order, from the start again after the last one; 0: the music is over */
static int order_next(void)
{
    u8 n = gal_45ce08;
    u8 *p;

    for (;;) {
        if (n != 255 && (n >= gal_last || gal_orders[n + 1] == 255)) {
            gal_45ce9c = 0;
            if (gal_45ce9d != 1)
                return 0;
            n = 255;
        }
        if (n == 255) {
            gal_45ce07 = gal_45ce0b = gal_speed;
            tempo_set(gal_tempo);
            gal_45ce9c = 1;
        }
        gal_45ce08 = ++n;
        if (n == 0 && gal_orders[0] == 255) {           /* nothing to play: the original would look for ever */
            gal_45ce9c = 0;
            return 0;
        }
        if (gal_orders[n] < 0xfe)
            break;
    }
    gal_45cdfc = NULL;
    gal_45ce0a = 0x3f;
    p = gal_patterns[gal_orders[n]];
    if (p) {
        gal_45ce0a = *p++;
        gal_45cdfc = p;
    }
    return 1;
}

/* 0x437471: one tick of the music */
static void tick(void)
{
    gal_45ceac++;
    if (MUSIC_ON && --gal_45ce0b == 0) {
        int go = 1;

        gal_45ce0b = gal_45ce07;
        if (--gal_45ce09 & 0x80) {
            gal_45ce09++;
            if (!((gal_45ce04 - gal_45ce0a) & gal_45ce05)) {
                gal_45ce04 = 255;
                gal_45ce05 = 255;
                go = order_next();
            }
            if (go)
                row();
        }
    }
    effects();
    envelopes();
    volumes();
}

/* ---- the mixer: src/galaxy/gal_gas.s and gal_mmx.c */
/* a volume of 0 to 64 times a value, by the curve. A volume over 64, which only broken music has, finds the original's next table: the sign */
static u8 louder[256][256];

/* 0x43769d */
static void tables_make(void)
{
    u32 by = 0;
    int v, k;

    for (v = 0; v < 65; v++) {
        if (gal_curve[v] != 0x400)
            by = (u16)((u32)(0x100 | (gal_curve[v] >> 4 & 0xff)) << (gal_curve[v] >> 12) >> 7);
        for (k = 0; k < 256; k++)
            louder[v][k] = (int64_t)(short)(k << 8) * by >> 24;
        for (k = 128; k < 256; k++)
            louder[v + 65][k] = by ? 255 : 0;
    }
}

static short *mixed;                                    /* where the piece that is being mixed starts */

static int clip(int v)
{
    return v < -32768 ? -32768 : v > 32767 ? 32767 : v;
}

/* 0x43df70: add n samples of a channel to `to`. between: the mean of two samples, by how near each is. `first` is what stands below the first
 * value of 8 bits: the original leaves its flags there. And it does most samples eight at a time, from an even place on: when the part to start with
 * is odd, a bit of it is left in the weight of every second one */
static void mix(short *to, int n, const Channel *c, int left, int right, int between, int first)
{
    u32 pos = c->pos;
    u8 part = (u16)c->pos_frac >> 8, step = c->step_frac >> 8;
    int l = clip((signed char)left * 512), r = clip((signed char)right * 512);
    int i = 0, start = (to - mixed) / 2 & 1, eights = n > start ? start + ((n - start) & ~7) : 0, left_over = part & 1 ? 0x40 : 0;

    for (; i < n; i++, to += 2) {
        int a, b, v;

        if (c->flags & SF_16BIT) {
            const short *s = (const short *)(uintptr_t)(pos * 2);

            a = s[0];
            b = s[1];
        } else {
            const signed char *s = (const signed char *)(uintptr_t)pos;

            a = s[0] * 256 + first;
            b = s[1] * 256;
            first = 0;
        }
        if (between)
            v = (b * (part << 7) + a * (((255 - part) << 7) + (i > start && i < eights && (i - start) & 1 ? left_over : 0))) >> 15;
        else
            v = a * 0x7fff >> 15;
        to[0] = clip(to[0] + (v * l >> 16));
        to[1] = clip(to[1] + (v * r >> 16));
        pos += c->step + ((part + step) >> 8);
        part += step;
    }
}

/* one channel in 0x4378c4 (music) or 0x437b7f (the game's own samples) */
static void channel_mix(Channel *c, short *to, int n)
{
    while (n > 0 && c->playing) {
        u32 step = c->step << 8 | c->step_frac >> 8, go, k = n;
        int left = (u32)c->end - (u32)c->pos, v;

        if (c->flags & SF_PINGPONG)
            left += (u32)c->end - (u32)c->loop_start;
        if (left < 0)                                   /* not in good music; the original would never come back */
            break;
        if (step) {
            u64 until = ((u64)left << 8) / step + 1;

            if (until < k)
                k = until;
        }
        v = louder[c->main_volume][c->volume];
        v = louder[v][(u16)c->vol_env >> 8];
        v = louder[v][(u16)c->fade >> 8] & c->playing & (u8)c->muted;
        if (v) {
            u8 pan = c->pan, right;
            int flags = 0;

            if (!c->since) {                            /* the envelope of the pan, less of it near the sides */
                int side = (pan & 0x7f) - 32;

                pan += louder[2 * (32 - (side < 0 ? -side : side))][(u8)(((u16)c->pan_env >> 8) - 32)];
            }
            right = (pan & 0x7f) * v >> 6;
            if (gal_45cee7 & 4 && !c->step && (c->step_frac >> 8) <= 0xb5)
                flags |= 2;
            if (c->pan & 0x80)                          /* surround: one side upside down */
                flags |= 4;
            mix(to, k, c, (u8)(v - right), flags & 4 ? -right : right, flags & 2, flags);
        }
        go = step * k + ((u16)c->pos_frac >> 8);
        c->pos = (u32)c->pos + (go >> 8);
        c->pos_frac = (c->pos_frac & 0xff) | (go & 0xff) << 8;
        if ((int)((u32)c->pos - (u32)c->end) >= 0) {
            c->playing = 0;
            if (c->flags & SF_LOOP) {
                u32 over = c->pos - c->end;

                if (c->flags & SF_PINGPONG) {
                    u32 length = c->end - c->loop_start;

                    over += length;
                    if (over >= length * 2)
                        over -= length * 2;
                }
                c->pos = c->loop_start + over;
                c->playing = 255;
            }
        }
        to += k * 2;
        n -= k;
    }
}

/* the channels in pieces of one tick; the ticks themselves only with the music */
static void channels_mix(short *to, int n, int music)
{
    while (n > 0) {
        int k, i;

        if (!gal_45cea4) {
            if (music)
                tick();
            gal_45cea4 = gal_45cea6;
            if (!gal_45cea4)
                return;
        }
        k = gal_45cea4 < n ? gal_45cea4 : n;
        gal_45cea4 -= k;
        for (i = gal_loaded + gal_sfx - 1; i >= 0; i--)
            if ((gal_channels[i].since == 0) == music)
                channel_mix(&gal_channels[i], to, k);
        to += k * 2;
        n -= k;
    }
}

/* 0x437e7f: n samples of the music */
void galaxy_mix_music(char *to, unsigned int n)
{
    for (n &= 0xffff; n; ) {
        int k = n < 4096 ? n : 4096;

        mixed = (short *)to;
        memset(to, 0, k * 4);
        channels_mix((short *)to, k, 1);
        to += k * 4;
        n -= k;
    }
}

/* 0x437eea: add the game's own samples to n that are mixed already */
void galaxy_mix_samples(char *to, unsigned int n)
{
    for (n &= 0xffff; n; ) {
        int k = n < 2048 ? n : 2048;
        u16 until = gal_45cea4;

        if (!MUSIC_ON)
            memset(to, 0, k * 4);
        mixed = (short *)to;
        channels_mix((short *)to, k, 0);
        gal_45cea4 = until;
        to += k * 4;
        n -= k;
    }
}

/* ---- what the game calls: src/galaxy/gal_api.c. audio_lock keeps the mixer out */
#define RETURN(x) do { int result = (x); audio_unlock(); return result; } while (0)

/* 0x4383a0 */
int galaxy_set_rate(int rate)
{
    if (gal_on == 1)
        return 5;
    if ((u32)rate < 4000 || (u32)rate > 48000)
        return 16;
    gal_rate = rate;
    if (gal_45ce9e & 2) {
        gal_45ceb0 = rate / 50;
        gal_45cea6 = rate * 5 / (gal_45ce06 * 2);
    } else {
        gal_45cea6 = rate * 60 / (gal_45ce06 * gal_45ce07);
    }
    return 0;
}

static int no_callback(int a, int b, int c) { (void)a; (void)b; (void)c; return 0; }

static void channels_clear(int from)
{
    memset(&gal_channels[from], 0, (64 - from) * sizeof(Channel));
    for (; from < 64; from++) {
        gal_channels[from].inst = 0x80;
        gal_channels[from].note = NOTE_OFF;
    }
}

/* 0x43843d */
int galaxy_reset(void)
{
    if (gal_on == 1)
        return 5;
    memset(&gal_card, 0, sizeof gal_card);
    gal_card.flags = 7;
    gal_card.pad04 = 255;
    gal_45cee6 = 1;
    memcpy(game_memory + 0x44f205 - GAME_MEMORY_START, "MMX!", 4);              /* in the text of the version */
    memset(game_memory + 0x45b2fc - GAME_MEMORY_START, 0, 0x45ceb4 - 0x45b2fc);
    channels_clear(0);
    gal_45ce4e = gal_volume_45ce4f = gal_volume_45ce52 = gal_45ce55 = 128;
    gal_45ce04 = gal_45ce08 = 255;
    gal_speed = gal_45ce07 = 0x30;
    gal_tempo = gal_45ce06 = 0x78;
    gal_45ce9d = gal_45ce0b = gal_45ce0c = 1;
    gal_rate = 22050;
    gal_45cea6 = 0xe5;
    gal_45ceb0 = 0xe5;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_busy = 0;
    gal_callback = (void *)no_callback;
    return 0;
}

/* 0x4386f3 */
int galaxy_music_reset(void)
{
    audio_lock();
    if (MUSIC_ON)
        RETURN(2);
    channels_clear(gal_sfx);
    gal_volume_45ce4f = 128;
    gal_45ce04 = gal_45ce08 = 255;
    gal_45ce05 = 0;
    gal_speed = gal_45ce07 = 6;
    gal_tempo = gal_45ce06 = 0x7d;
    gal_45ce0b = gal_45ce0c = 1;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_last = 0;
    gal_45ce9d = 1;
    gal_45ce9e = 0;
    RETURN(0);
}

/* 0x4385a3: get everything ready. Always 16 bits and stereo; 4 in flags is the mean of two samples for low notes */
int galaxy_output_prepare(void *window, int flags, int ms)
{
    int n = (u8)(gal_loaded + gal_sfx);

    (void)window; (void)ms;
    if (gal_on == 1)
        return 5;
    gal_card.flags = flags;
    if (!n)
        return 5;
    if (n > 64)
        return 7;
    gal_45ce56 = n;
    gal_45cee7 = 0x41 | (flags & 0x84);
    gal_45ceb4 = 0;
    tables_make();
    galaxy_set_rate(gal_rate);
    gal_on = 1;
    return 0;
}

/* 0x43861d */
int galaxy_output_stopped(void)
{
    audio_lock();
    if (gal_on != 1)
        RETURN(5);
    gal_on = 0;
    RETURN(0);
}

/* 0x438642 */
int galaxy_music_start(void)
{
    int i;

    audio_lock();
    if (!gal_loaded)
        RETURN(3);
    gal_45ce9c = 1;
    for (i = 0; i < gal_loaded; i++) {
        gal_channels[gal_sfx + i].pan = gal_pan[i];
        gal_channels[gal_sfx + i].muted = -1;
    }
    gal_started = 0;
    RETURN(0);
}

/* 0x4387c2 */
int galaxy_music_stop(void)
{
    int i;

    audio_lock();
    if (!gal_loaded)
        RETURN(3);
    gal_45ce9c = 0;
    for (i = 0; i < gal_loaded; i++)
        gal_channels[gal_sfx + i].muted = 0;
    RETURN(0);
}

/* a free channel for a sample, or the one that has played longest */
static Channel *channel_free(void)
{
    Channel *oldest = NULL;
    u32 since = 0xfffffffe;
    int i;

    for (i = 0; i < gal_sfx; i++) {
        Channel *c = &gal_channels[i];

        if ((u32)c->since < since) {
            since = c->since;
            oldest = c;
        }
        if (!c->playing)
            return c;
    }
    return oldest;
}

/* 0x438a5c: returns the channel, 0 when there is none */
int galaxy_sample_play(int number, Sample *s, int rate, int volume, int pan, int keep)
{
    Channel *c = NULL;
    int side;

    if (!s || memcmp(s->id, "SAMP", 4) != 0)
        return 0;
    audio_lock();
    if (!gal_sfx)
        RETURN(0);
    for (side = s->flags & SF_STEREO ? 1 : 0; side >= 0; side--) {      /* a stereo sample takes two: left, then right */
        u8 v = (u8)volume == 255 ? s->volume : volume, p = (u8)pan == 255 ? s->pan : pan;
        int data = (int)(uintptr_t)s->data;

        c = number ? &gal_channels[number - 1] : channel_free();
        if (!c)
            continue;
        if (s->flags & SF_16BIT)
            data = (u32)data >> 1;
        c->since = s->flags2 & 1 ? -1 : (u8)keep == 1 ? -2 : gal_45ceac;
        c->sample = s;
        c->end = s->length;
        c->loop_start = s->loop_start;
        c->rate = rate == -1 ? s->rate : (u32)rate;
        step_set(c, c->rate);
        c->volume = c->volume2 = v > 64 ? 64 : v;
        c->pan = p > 64 && p < 128 ? 64 : p;
        c->flags = s->flags;
        if (s->flags & SF_STEREO) {
            c->end = (u32)c->end >> 1;
            c->loop_start = (u32)c->loop_start >> 1;
            c->pan &= 0x80;
            if (!side) {
                c->since = -2;
                data += c->end;
                c->pan |= 64;
            }
        }
        c->start = data + (s->flags2 & 1 ? (u32)c->end >> 1 : 0);
        c->end += data;
        c->loop_start += data;
        c->pos = data;
        c->pos_frac = 0;
        c->inst = 0x80;
        c->started = 1;
        envelopes_start(c);
        c->note = 60;
        c->playing = 255;
    }
    RETURN((int)(uintptr_t)c);
}

/* 0x438c7d */
int galaxy_sample_change(Channel *c, int rate, int volume, int pan)
{
    if (!c)
        return 16;
    audio_lock();
    if (rate != -1) {
        c->rate = rate;
        step_set(c, rate);
    }
    if ((u8)volume != 255)
        c->volume = c->volume2 = (u8)volume > 64 ? 64 : volume;
    if ((u8)pan != 255)
        c->pan = (u8)pan > 64 && (u8)pan < 128 ? 64 : pan;
    RETURN(0);
}

/* 0x438cfd */
int galaxy_channel_stop(Channel *c)
{
    if (!c)
        return 16;
    audio_lock();
    c->playing = 0;
    RETURN(0);
}

static int volume_set(int volume, int speed, u8 *now, u8 *step, u8 *to)
{
    u8 v = volume;

    if (v > 128)
        return 16;
    audio_lock();
    if (v != *now) {
        *step = v > *now ? speed : -speed;
        *to = v;
        if (!(u8)speed) {
            *now = v;
            *step = 0;
        }
    }
    RETURN(0);
}

/* 0x438d52 and 0x438da1: 0 to 128, at once (speed 0) or with this step in each tick */
int galaxy_music_volume(int volume, int speed) { return volume_set(volume, speed, &gal_volume_45ce4f, &gal_45ce50, &gal_45ce51); }
int galaxy_sample_volume(int volume, int speed) { return volume_set(volume, speed, &gal_volume_45ce52, &gal_45ce53, &gal_45ce54); }

/* 0x438df0: whom to ask for more of a sample. Nothing here asks */
int galaxy_set_callback(void *callback)
{
    if (!callback)
        return 16;
    gal_callback = callback;
    return 0;
}

/* 0x438e4f */
int galaxy_version(char **banner, char **driver)
{
    if (!banner)
        return 16;
    *banner = gal_banner;
    if (!driver)
        return 16;
    *driver = gal_driver;
    return 0;
}

/* 0x438e83: how many channels are for the game's samples; 1 when it worked */
int galaxy_sample_channels(int n)
{
    int i;

    if (gal_on == 1 || (u8)(n + gal_loaded) > 64)
        return 0;
    gal_sfx = n;
    if (!gal_sfx)
        return 0;
    for (i = 0; i < gal_sfx; i++)
        gal_channels[i].muted = -1;
    return 1;
}

/* gal_load.c calls it for GALAXY's own kind of music, which the game does not have: "Unsupported Format" */
int gal_load_amff(void *f)
{
    (void)f;
    return 15;
}
