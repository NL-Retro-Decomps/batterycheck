/* GALAXY: music from PolyTracker (.ptm) */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "gal_ptm.h"

/* 0x4329a0: differs: 27 rows: one shift down and up again that the original does not have, the load of c at the top of the note loop, places of three bytes on the stack.
 * SPECULATIVE: `/ 16 * 16` in the size of a pattern. It does nothing, but only with it does the compiler make the original's p0 * 0x0fffffff (MATCHING.md). */
int gal_load_ptm(void *f)
{
    PtmHeader *h;
    PtmSample *smp;
    unsigned char *data, *src, *dst, *p;
    unsigned char mem[32];
    unsigned char c, note, ins, vol, fx, param, n1, n2, x;
    int start, pos, i, j, nread, pat, rows, ch, err;

    h = gal_malloc_44e5c8(sizeof(PtmHeader));
    if (!h)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(PtmSample));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(0x3040);
    if (!data)
        return 9;
    start = gal_tell_44e5e0(f);
    gal_read_44e5d8(h, 1, sizeof(PtmHeader), f);
    if (h->version != 0x203)
        return 15;
    memcpy(gal_name_45ce2d, h->name, 28);
    gal_last_45ce4d = h->norders - 1;
    memcpy(gal_orders_45c8fc, h->orders, 256);
    for (i = 0; i < h->nchannels; i++)
        gal_pan_45ce59[i] = h->pan[i] * 4 + 2;
    nread = 0;
    for (i = 0; i < h->nsamples; i++) {
        gal_read_44e5d8(smp, 1, sizeof(PtmSample), f);
        gal_insts_45c6fc[i] = gal_malloc_44e5c8(sizeof(Instrument));
        if (!gal_insts_45c6fc[i])
            return 9;
        memset(gal_insts_45c6fc[i], 0, 0xe9);
        gal_insts_45c6fc[i]->id[0] = 'I';
        gal_insts_45c6fc[i]->id[1] = 'N';
        gal_insts_45c6fc[i]->id[2] = 'S';
        gal_insts_45c6fc[i]->id[3] = 'T';
        gal_insts_45c6fc[i]->size = 0xe1;
        gal_insts_45c6fc[i]->number = i;
        memcpy(gal_insts_45c6fc[i]->name, smp->name, 28);
        if (smp->type & 1) {
            memset(&gal_insts_45c6fc[i]->samples[0], 0, sizeof(Sample));
            gal_insts_45c6fc[i]->size += sizeof(Sample);
            gal_insts_45c6fc[i]->nsamples = 1;
            memset(gal_insts_45c6fc[i]->map, 0, 120);
            memcpy(gal_insts_45c6fc[i]->samples[0].name, smp->name, 28);
            gal_insts_45c6fc[i]->samples[0].length = smp->length;
            gal_insts_45c6fc[i]->samples[0].loop_start = smp->loop_start;
            gal_insts_45c6fc[i]->samples[0].loop_end = smp->loop_end;
            gal_insts_45c6fc[i]->samples[0].volume = smp->volume;
            gal_insts_45c6fc[i]->samples[0].flags = 0x80 | SF_DELTA;
            gal_insts_45c6fc[i]->samples[0].flags |= (smp->type >> 2) & SF_16BIT;
            gal_insts_45c6fc[i]->samples[0].flags |= (smp->type & 0xc) << 1;
            gal_insts_45c6fc[i]->samples[0].flags2 = 0;
            gal_insts_45c6fc[i]->samples[0].rate = smp->rate;
            if (gal_insts_45c6fc[i]->samples[0].flags & SF_16BIT) {
                gal_insts_45c6fc[i]->samples[0].length >>= 1;
                gal_insts_45c6fc[i]->samples[0].loop_start >>= 1;
                gal_insts_45c6fc[i]->samples[0].loop_end >>= 1;
            }
            pos = gal_tell_44e5e0(f);
            if (!nread)         /* the samples follow the last pattern */
                h->patterns[h->npatterns] = smp->offset >> 4;
            gal_seek_44e5d4(f, smp->offset + start, SEEK_SET);
            err = gal_read_sample(&gal_insts_45c6fc[i]->samples[0], f);
            if (err)
                return err;
            gal_seek_44e5d4(f, pos + start, SEEK_SET);
            nread++;
        }
    }
    memset(mem, 0, 32);
    memset(mem, 0, 32);
    for (j = 0; j <= gal_last_45ce4d; j++) {
        pat = gal_orders_45c8fc[j];
        if (pat < 254 && !gal_patterns_45c9fc[pat]) {
            src = data;
            dst = gal_patterns_45c9fc[pat] = gal_malloc_44e5c8(0x3041);
            if (!dst)
                return 10;
            *dst++ = 63;
            gal_seek_44e5d4(f, (h->patterns[pat] << 4) + start, SEEK_SET);
            gal_read_44e5d8(data, 1, (h->patterns[pat + 1] * 16u - h->patterns[pat] * 16u) / 16 * 16, f);
            for (rows = 0; rows < 64; rows++) {
                while ((c = *src) != 0) {
                    param = 0;
                    fx = 0;
                    src++;
                    ins = 0;
                    note = 0;
                    ch = c & 0x1f;
                    vol = 0xff;
                    if (c & 0x20) {
                        n1 = *src++;
                        n2 = *src++;
                        ins = n2;
                        if (n1 == 0xfe) {
                            note = 0x80;
                            vol = 0;
                        } else if (n1 > 0x60) {
                            note = 0;
                        } else {
                            note = n1 + 12;
                        }
                    }
                    if (c & 0x40) {
                        fx = *src++;
                        param = *src++;
                        if (fx > 15)
                            fx = param = 0;
                        switch (fx) {
                        case 1:         /* slide down */
                            if (!param)
                                param = mem[ch];
                            mem[ch] = param;
                            if (param >= 0xf0) {
                                fx = 14;
                                param = (param & 0xf) | 0x20;
                            } else if (param >= 0xe0) {
                                fx = 14;
                                param = (((param & 0xf) + 2) >> 2) | 0x20;
                            } else {
                                fx = 2;
                            }
                            break;
                        case 2:         /* slide up */
                            if (!param)
                                param = mem[ch];
                            mem[ch] = param;
                            if (param >= 0xf0) {
                                fx = 14;
                                param = (param & 0xf) | 0x10;
                            } else if (param >= 0xe0) {
                                fx = 14;
                                param = (((param & 0xf) + 2) >> 2) | 0x10;
                            } else {
                                fx = 1;
                            }
                            break;
                        case 10:        /* slide the volume */
                            if (!param)
                                param = mem[ch];
                            mem[ch] = param;
                            if ((param & 0xf) == 0xf && (param & 0xf0)) {
                                fx = 14;
                                param = (param >> 4) | 0xa0;
                            } else if (param > 0xf0 && param < 0xff) {
                                fx = 14;
                                param = (param & 0xf) | 0xb0;
                            } else if (param & 0xf) {
                                param &= 0xf;
                            }
                            break;
                        case 14:
                            switch (param & 0xf0) {
                            case 0x10:
                                param = (param & 0xf) | 0x20;
                                break;
                            case 0x20:
                                param = (param & 0xf) | 0x10;
                                break;
                            }
                            break;
                        }
                    }
                    if (c & 0x80) {
                        x = *src++;
                        if (x > 0x40)
                            x = 0x40;
                        vol &= x;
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
                    if (vol != 0xff) {
                        *dst++ = vol;
                        *p |= NOTE_VOLUME;
                    }
                    if (*p & 0xe0)
                        gal_loaded_45ce57 = MAX(ch, gal_loaded_45ce57);
                    else
                        dst = p;
                }
                src++;
                *dst++ = 0;
            }
            gal_patterns_45c9fc[pat] = gal_realloc_44e5cc(gal_patterns_45c9fc[pat], dst - (unsigned char *)gal_patterns_45c9fc[pat]);
        }
    }
    gal_loaded_45ce57++;
    gal_45ce9e = 3;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_free_44e5d0(h);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
