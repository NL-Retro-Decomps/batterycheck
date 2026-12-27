/* GALAXY: music from Scream Tracker 2 (.stm) */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "gal_stm.h"

/* 0x433c60: load it; the notes go into the library's own form */
int gal_load_stm(void *f)
{
    StmHeader *h;
    StmSample *smp;
    unsigned char *data, *src, *dst, *p;
    unsigned char note, ins, vol, fx, param;
    int start, i, j, n, pat, row, ch, err;

    h = gal_malloc_44e5c8(sizeof(StmHeader));
    if (!h)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(StmSample));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(0x400);
    if (!data)
        return 9;
    start = gal_tell_44e5e0(f);
    gal_read_44e5d8(h, 1, sizeof(StmHeader), f);
    memcpy(gal_name_45ce2d, h->name, 20);
    gal_volume_45ce4f = h->volume << 1;
    n = 0;
    for (i = 0; i < 31; i++) {
        gal_read_44e5d8(smp, 1, sizeof(StmSample), f);
        gal_insts_45c6fc[i] = gal_malloc_44e5c8(sizeof(Instrument));
        if (!gal_insts_45c6fc[i])
            return 9;
        memset(gal_insts_45c6fc[i], 0, sizeof(Instrument));
        gal_insts_45c6fc[i]->id[0] = 'I';
        gal_insts_45c6fc[i]->id[1] = 'N';
        gal_insts_45c6fc[i]->id[2] = 'S';
        gal_insts_45c6fc[i]->id[3] = 'T';
        gal_insts_45c6fc[i]->size = 0x121;
        gal_insts_45c6fc[i]->number = i;
        memcpy(gal_insts_45c6fc[i]->name, smp->name, 12);
        memset(gal_insts_45c6fc[i]->map, 0, 120);
        gal_insts_45c6fc[i]->nsamples = 1;
        gal_offsets_4dad80[i] = smp->segment << 4;
        gal_insts_45c6fc[i]->samples[0].length = smp->length;
        gal_insts_45c6fc[i]->samples[0].loop_start = smp->loop_start;
        gal_insts_45c6fc[i]->samples[0].loop_end = smp->loop_end;
        gal_insts_45c6fc[i]->samples[0].rate = smp->rate;
        gal_insts_45c6fc[i]->samples[0].volume = smp->volume;
        gal_insts_45c6fc[i]->samples[0].flags = 0;
        if (gal_insts_45c6fc[i]->samples[0].loop_end != 0xffff)
            gal_insts_45c6fc[i]->samples[0].flags = 0x80 | SF_LOOP;
        gal_insts_45c6fc[i]->samples[0].flags2 = 0;
    }
    gal_read_44e5d8(gal_orders_45c8fc, 1, 128, f);
    while (gal_orders_45c8fc[n] != 99)
        n++;
    gal_last_45ce4d = n - 1;
    for (pat = 0; pat < h->npatterns; pat++) {
        src = data;
        dst = gal_patterns_45c9fc[pat] = gal_malloc_44e5c8(0x641);
        if (!dst)
            return 10;
        *dst++ = 63;
        gal_read_44e5d8(data, 1, 0x400, f);
        for (row = 0; row < 64; row++) {
            for (ch = 0; ch < 4; ch++) {
                note = src[0];
                ins = src[1] >> 3;
                vol = (src[1] & 7) + ((src[2] >> 1) & 0x78);
                fx = src[2] & 0xf;
                param = src[3];
                if (note)
                    note = (note & 0xf) + (note >> 4) * 12 + 0x25;
                p = dst++;
                *p = ch;
                switch (fx) {
                case 1:         /* A: speed */
                    fx = 15;
                    param >>= 4;
                    break;
                case 2:         /* B: go to an order */
                    fx = 11;
                    break;
                case 3:         /* C: next pattern */
                    fx = 13;
                    break;
                case 4:         /* D: slide the volume */
                    fx = 10;
                    break;
                case 5:         /* E: slide down */
                    fx = 2;
                    break;
                case 6:         /* F: slide up */
                    fx = 1;
                    break;
                case 8:
                    fx = 8;
                    break;
                case 7:
                case 12:
                    fx = 7;
                    break;
                case 10:        /* J: arpeggio */
                    fx = 0;
                    break;
                default:
                    fx = param = 0;
                    break;
                }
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
                if (vol <= 0x40) {
                    *dst++ = vol;
                    *p |= NOTE_VOLUME;
                }
                if (*p & 0xe0)
                    gal_loaded_45ce57 = MAX(ch, gal_loaded_45ce57);
                else
                    dst = p;
                src += 4;
            }
            *dst++ = 0;
        }
        gal_patterns_45c9fc[pat] = gal_realloc_44e5cc(gal_patterns_45c9fc[pat], dst - (unsigned char *)gal_patterns_45c9fc[pat]);
    }
    for (i = 0; i < 31; i++) {
        for (j = 0; j < (gal_insts_45c6fc[i]->nsamples & 0x7f); j++) {
            gal_seek_44e5d4(f, gal_offsets_4dad80[i] + start, SEEK_SET);
            err = gal_read_sample(&gal_insts_45c6fc[i]->samples[j], f);
            if (err)
                return err;
        }
    }
    memset(gal_pan_45ce59, 0x20, 4);
    gal_45ce9e = 3;
    gal_loaded_45ce57++;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_free_44e5d0(h);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
