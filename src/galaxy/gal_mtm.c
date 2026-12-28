/* GALAXY: music from MultiTracker (.mtm) */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "gal_mtm.h"

/* 0x432370: load a MultiTracker (.mtm) module */
int gal_load_mtm(void *f)
{
    unsigned short rates[16] = {
        8363, 8413, 8463, 8529, 8581, 8651, 8723, 8757, 7895, 7941, 7985, 8046, 8107, 8169, 8232, 8280
    };
    MtmHeader *h;
    MtmSample *smp;
    unsigned char *data, *src, *dst, *p;
    unsigned short *tracks;
    unsigned char note, ins, fx, param;
    int start, i, j, pat, row, ch, err;

    h = gal_malloc_44e5c8(sizeof(MtmHeader));
    if (!h)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(MtmSample));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(0x1800);
    if (!data)
        return 9;
    start = gal_tell(f);
    gal_read(h, 1, sizeof(MtmHeader), f);
    memcpy(gal_name, h->name, 20);
    gal_last = h->last_order;
    for (i = 0; i < 32; i++)
        gal_pan[i] = h->pan[i] * 4 + 2;
    for (i = 0; i < h->nsamples; i++) {
        gal_read(smp, 1, sizeof(MtmSample), f);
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
        memcpy(gal_insts[i]->name, smp->name, 22);
        memset(gal_insts[i]->map, 0, 120);
        gal_insts[i]->nsamples = 1;
        gal_insts[i]->samples[0].length = smp->length;
        gal_insts[i]->samples[0].loop_start = smp->loop_start;
        gal_insts[i]->samples[0].loop_end = smp->loop_end;
        gal_insts[i]->samples[0].rate = rates[smp->tune & 0xf];
        gal_insts[i]->samples[0].volume = smp->volume;
        gal_insts[i]->samples[0].flags = SF_UNSIGNED | ((smp->attributes & 1) << 2);
        if (gal_insts[i]->samples[0].flags & SF_16BIT) {
            gal_insts[i]->samples[0].length >>= 1;
            gal_insts[i]->samples[0].loop_start >>= 1;
            gal_insts[i]->samples[0].loop_end >>= 1;
        }
        if (gal_insts[i]->samples[0].loop_end > 2)
            gal_insts[i]->samples[0].flags |= 0x80 | SF_LOOP;
        gal_insts[i]->samples[0].flags2 = 0;
    }
    gal_read(gal_orders, 1, 128, f);
    /* a pattern is 32 numbers of tracks; the tracks stand before that table */
    tracks = gal_malloc_44e5c8(0x4000);
    gal_seek(f, start + 66 + 128 + h->nsamples * sizeof(MtmSample) + h->ntracks * 192, SEEK_SET);
    gal_read(tracks, 1, (h->last_pattern + 1) * 64, f);
    for (pat = 0; pat < h->last_pattern + 1; pat++) {
        memset(data, 0, 0x1800);
        dst = gal_patterns[pat] = gal_malloc_44e5c8(0x3041);
        if (!dst)
            return 10;
        *dst++ = 63;
        for (i = 0; i < 32; i++) {
            if (tracks[pat * 32 + i]) {
                gal_seek(f, start + 66 + 128 + (tracks[pat * 32 + i] - 1) * 192 + h->nsamples * 37, SEEK_SET);
                gal_read(data + i * 192, 1, 192, f);
            }
        }
        for (row = 0; row < 64; row++) {
            src = data + row * 3;
            for (ch = 0; ch < 32; ch++) {
                param = src[0];
                note = param >> 2;
                ins = ((param & 3) << 4) + (src[1] >> 4);
                fx = src[1] & 0xf;
                param = src[2];
                if (note)
                    note += 0x25;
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
                src += 192;
            }
            *dst++ = 0;
        }
        gal_patterns[pat] = gal_realloc_44e5cc(gal_patterns[pat], dst - (unsigned char *)gal_patterns[pat]);
    }
    gal_free_44e5d0(tracks);
    gal_seek(f, start + 66 + 128 + h->nsamples * 37 + h->ntracks * 192 + (h->last_pattern + 1) * 64 + h->comment, SEEK_SET);
    for (i = 0; i < h->nsamples; i++) {
        for (j = 0; j < gal_insts[i]->nsamples; j++) {
            err = gal_read_sample(&gal_insts[i]->samples[j], f);
            if (err)
                return err;
        }
    }
    gal_45ce9e = 3;
    gal_speed = 6;
    gal_tempo = 125;
    gal_loaded++;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_free_44e5d0(h);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
