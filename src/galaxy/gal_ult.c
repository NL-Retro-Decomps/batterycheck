/* GALAXY: music from UltraTracker (.ult) */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "gal_ult.h"

/* 0x434190: UltraTracker. A pattern stands in the file channel by channel, so the places of all tracks are looked up first */
int gal_load_ult(void *f)
{
    UltHeader *h;
    UltOrders *o;
    UltSample *smp;
    UltTrack *tracks;
    int nsamples, i, j, n, pat, row, ch, err;
    unsigned char *data, *src, *dst, *p;
    unsigned char note, ins, fx, param, fx1, fx2, par1, par2;

    h = gal_malloc_44e5c8(sizeof(UltHeader));
    if (!h)
        return 9;
    o = gal_malloc_44e5c8(sizeof(UltOrders));
    if (!o)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(UltSample));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(33 * 320);         /* 320 bytes from the file, then 64 rows of 5 bytes for each channel */
    if (!data)
        return 9;
    gal_read(h, 1, sizeof(UltHeader), f);
    gal_seek(f, h->text * 32, SEEK_CUR);
    if (h->version > '4')
        return 15;
    memcpy(gal_name, h->name, 32);
    nsamples = 0;
    gal_read(&nsamples, 1, 1, f);
    for (i = 0; i < nsamples; i++) {
        smp->rate = 8363;
        gal_read(smp, 1, 0x40, f);
        if (h->version >= '4')
            gal_read(&smp->rate, 1, 2, f);
        gal_insts[i] = gal_malloc_44e5c8(sizeof(Instrument));
        if (!gal_insts[i])
            return 9;
        memset(gal_insts[i], 0, sizeof(Instrument));
        gal_insts[i]->id[0] = 'I';
        gal_insts[i]->id[1] = 'N';
        gal_insts[i]->id[2] = 'S';
        gal_insts[i]->id[3] = 'T';
        gal_insts[i]->size = 0x121;
        gal_insts[i]->number = i;
        memcpy(gal_insts[i]->name, smp->name, 28);
        memset(gal_insts[i]->map, 0, 120);
        gal_insts[i]->nsamples = 1;
        gal_insts[i]->samples[0].length = smp->end - smp->start;
        gal_insts[i]->samples[0].loop_start = smp->loop_start;
        gal_insts[i]->samples[0].loop_end = smp->loop_end;
        gal_insts[i]->samples[0].volume = smp->volume >> 2;
        gal_insts[i]->samples[0].flags = 0x80 | (smp->type & (SF_16BIT | SF_LOOP | SF_PINGPONG));
        gal_insts[i]->samples[0].flags2 = 0;
        gal_insts[i]->samples[0].rate = smp->rate + smp->tune;
        if (gal_insts[i]->samples[0].flags & SF_16BIT) {
            gal_insts[i]->samples[0].loop_start >>= 1;
            gal_insts[i]->samples[0].loop_end >>= 1;
        }
    }
    gal_read(o, 1, 0x102, f);
    memcpy(gal_orders, o->orders, 256);
    memset(o->pan, 7, 32);
    if (h->version >= '3')
        gal_read(o->pan, 1, o->last_channel + 1, f);
    for (i = 0; i < o->last_channel + 1; i++)
        gal_pan[i] = o->pan[i] * 4 + 2;
    gal_last = 0;
    while (gal_orders[gal_last] != 0xff)
        gal_last++;
    gal_last--;
    /* the file has all patterns of channel 0, then those of channel 1: find them first */
    tracks = gal_malloc_44e5c8((o->last_channel + 1) * (o->last_pattern + 1) * sizeof(UltTrack));
    for (ch = 0; ch < o->last_channel + 1; ch++) {
        for (pat = 0; pat < o->last_pattern + 1; pat++) {
            tracks[ch * (o->last_pattern + 1) + pat].pos = gal_tell(f);
            n = 0;
            row = 0;
            gal_read(data, 1, 320, f);
            while (row < 64) {
                if (data[n] == 0xfc) {
                    row += data[n + 1];
                    n += 7;
                } else {
                    row++;
                    n += 5;
                }
            }
            gal_seek(f, n - 320, SEEK_CUR);
            tracks[ch * (o->last_pattern + 1) + pat].size = n;
        }
    }
    for (pat = 0; pat < o->last_pattern + 1; pat++) {
        for (ch = 0; ch < o->last_channel + 1; ch++) {
            n = 0;
            row = 0;
            gal_seek(f, tracks[ch * (o->last_pattern + 1) + pat].pos, SEEK_SET);
            gal_read(data, 1, tracks[ch * (o->last_pattern + 1) + pat].size, f);
            while (row < 64) {
                if (data[n] == 0xfc) {          /* the same row a number of times */
                    while (data[n + 1]--) {
                        memcpy(&data[((ch + 1) * 64 + row) * 5], &data[n + 2], 5);
                        row++;
                    }
                    n += 7;
                } else {
                    memcpy(&data[((ch + 1) * 64 + row) * 5], &data[n], 5);
                    row++;
                    n += 5;
                }
            }
        }
        dst = gal_patterns[pat] = gal_malloc_44e5c8(0x3041);
        if (!dst)
            return 10;
        *dst++ = 63;
        for (row = 0; row < 64; row++) {
            src = &data[(64 + row) * 5];
            for (ch = 0; ch < o->last_channel + 1; ch++) {
                note = src[0];
                ins = src[1];
                fx2 = src[2] >> 4;
                fx1 = src[2] & 0xf;
                par2 = src[4];
                par1 = src[3];
                if (note > 0 && note < 73)
                    note += 0x24;
                else
                    note = 0;
                /* two effects in a note, and room for one: the higher number */
                fx = MAX(fx2, fx1);
                param = fx2 > fx1 ? par2 : par1;
                switch (fx) {
                case 5:
                    fx = param = 0;
                    break;
                case 9:         /* start further in the sample */
                    param <<= 2;
                    break;
                case 11:        /* pan */
                    fx = 14;
                    param = (param & 0xf) | 0x80;
                    break;
                case 12:        /* volume */
                    param >>= 2;
                    break;
                case 14:
                    if ((param & 0xf0) == 0x80)
                        param = (param & 0xf) | 0xe0;
                    break;
                }
                p = dst++;
                *p = ch;
                if (fx || param) {
                    *dst++ = param;
                    *dst++ = fx;
                    *p |= NOTE_EFFECT;
                }
                if (note || ins) {
                    *dst++ = ins;
                    *dst++ = note;
                    *p |= NOTE_NOTE;
                }
                if (*p & 0xe0)
                    gal_loaded = MAX(ch, gal_loaded);
                else
                    dst = p;
                src += 320;
            }
            *dst++ = 0;
        }
        gal_patterns[pat] = gal_realloc_44e5cc(gal_patterns[pat], dst - (unsigned char *)gal_patterns[pat]);
    }
    gal_free_44e5d0(tracks);
    for (i = 0; i < nsamples; i++) {
        for (j = 0; j < gal_insts[i]->nsamples; j++) {
            err = gal_read_sample(&gal_insts[i]->samples[j], f);
            if (err)
                return err;
        }
    }
    gal_45ce9e = 3;
    gal_speed = 6;
    gal_loaded++;
    gal_tempo = 125;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_free_44e5d0(h);
    gal_free_44e5d0(o);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
