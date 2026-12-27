/* GALAXY: music from Farandole Composer (.far) */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "gal_far.h"

/* 0x431460: load it; the notes go into the library's own form */
int gal_load_far(void *f)
{
    FarHeader *h;
    FarOrders *o;
    FarSample *smp;
    unsigned char *data, *src, *dst, *p;
    unsigned char present[8];
    unsigned char note, ins, vol, fx, param;
    int i, pat, row, ch, err;

    h = gal_malloc_44e5c8(sizeof(FarHeader));
    if (!h)
        return 9;
    o = gal_malloc_44e5c8(0x303);
    if (!o)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(FarSample));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(0x1002);
    if (!data)
        return 9;
    gal_read_44e5d8(h, 1, sizeof(FarHeader), f);
    gal_seek_44e5d4(f, h->text, SEEK_CUR);
    memcpy(gal_name_45ce2d, h->name, 32);
    for (i = 0; i < 16; i++)
        gal_pan_45ce59[i] = h->pan[i] * 4 + 2;
    gal_read_44e5d8(o, 1, 0x303, f);
    gal_seek_44e5d4(f, h->size - h->text - 0x365, SEEK_CUR);
    memcpy(gal_orders_45c8fc, o->orders, 256);
    gal_last_45ce4d = o->norders - 1;
    for (pat = 0; pat < 255; pat++) {
        if (o->sizes[pat]) {
            src = data + 2;
            dst = gal_patterns_45c9fc[pat] = gal_malloc_44e5c8(0x1841);
            if (!dst)
                return 10;
            gal_read_44e5d8(data, 1, o->sizes[pat], f);
            *dst++ = data[0] + 1;
            for (row = 0; row < data[0] + 2; row++) {
                for (ch = 0; ch < 16; ch++) {
                    note = src[0];
                    if (note) {
                        note += 0x30;
                        ins = src[1] + 1;
                    } else {
                        ins = 0;
                    }
                    vol = ((src[2] + 0x3f) << 2) | ((src[2] - 1) >> 6);
                    fx = src[3] >> 4;
                    param = src[3] & 0xf;
                    if (row == 0 && ch == 0) {
                        fx = 15;
                        param = data[1];
                    }
                    if (fx != 15)
                        fx = param = 0;
                    src += 4;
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
                *dst++ = 0;
            }
            gal_patterns_45c9fc[pat] = gal_realloc_44e5cc(gal_patterns_45c9fc[pat], dst - (unsigned char *)gal_patterns_45c9fc[pat]);
        }
    }
    gal_read_44e5d8(present, 1, 8, f);
    for (i = 0; i < 64; i++) {
        if (present[i >> 3] & (1 << (i % 8))) {
            gal_read_44e5d8(smp, 1, sizeof(FarSample), f);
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
            memcpy(gal_insts_45c6fc[i]->name, smp->name, 28);
            memset(gal_insts_45c6fc[i]->map, 0, 120);
            gal_insts_45c6fc[i]->nsamples = 1;
            gal_insts_45c6fc[i]->samples[0].length = smp->length;
            gal_insts_45c6fc[i]->samples[0].loop_start = smp->loop_start;
            gal_insts_45c6fc[i]->samples[0].loop_end = smp->loop_end;
            gal_insts_45c6fc[i]->samples[0].rate = 8287;
            gal_insts_45c6fc[i]->samples[0].volume = 0x40;
            gal_insts_45c6fc[i]->samples[0].flags = 0x80 | ((smp->type & 1) << 2) | (smp->loop & 8);
            gal_insts_45c6fc[i]->samples[0].flags2 = 0;
            if (gal_insts_45c6fc[i]->samples[0].flags & SF_16BIT) {
                gal_insts_45c6fc[i]->samples[0].length >>= 1;
                gal_insts_45c6fc[i]->samples[0].loop_start >>= 1;
                gal_insts_45c6fc[i]->samples[0].loop_end >>= 1;
            }
            err = gal_read_sample(&gal_insts_45c6fc[i]->samples[0], f);
            if (err)
                return err;
        }
    }
    gal_45ce9e = 2;
    gal_speed_45ce99 = h->tempo;
    gal_tempo_45ce9a = 80;
    gal_loaded_45ce57++;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_free_44e5d0(h);
    gal_free_44e5d0(o);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
