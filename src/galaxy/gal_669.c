/* GALAXY: music from Composer 669 (.669) */
#include "galaxy.h"
#include "gal_669.h"

/* 0x42e4b0: load it; the notes go into the library's own form */
int gal_load_669(void *f)
{
    SongHeader669 *h;
    Sample669 *smp;
    unsigned char *data, *src, *dst, *p;
    unsigned char note, ins, vol, fx, param;
    int i, j, pat, row, ch, err;

    h = gal_malloc_44e5c8(sizeof(SongHeader669));
    if (!h)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(Sample669));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(0x600);
    if (!data)
        return 9;
    gal_read_44e5d8(h, 1, sizeof(SongHeader669), f);
    memcpy(gal_name_45ce2d, h->name, 32);
    memcpy(gal_orders_45c8fc, h->orders, 128);
    for (i = 0; i < h->nsamples; i++) {
        gal_read_44e5d8(smp, 1, sizeof(Sample669), f);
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
        memset(gal_insts_45c6fc[i], 0, sizeof(Instrument));     /* the id is gone again */
        memcpy(gal_insts_45c6fc[i]->name, smp->name, 13);
        memset(gal_insts_45c6fc[i]->map, 0, 120);
        gal_insts_45c6fc[i]->nsamples = 1;
        gal_insts_45c6fc[i]->samples[0].length = smp->length;
        gal_insts_45c6fc[i]->samples[0].loop_start = smp->loop_start;
        gal_insts_45c6fc[i]->samples[0].loop_end = smp->loop_end;
        gal_insts_45c6fc[i]->samples[0].rate = 8448;
        gal_insts_45c6fc[i]->samples[0].volume = 0x3c;
        gal_insts_45c6fc[i]->samples[0].flags = SF_UNSIGNED;
        if (gal_insts_45c6fc[i]->samples[0].loop_end != 0xfffff)
            gal_insts_45c6fc[i]->samples[0].flags |= 0x80 | SF_LOOP;
        gal_insts_45c6fc[i]->samples[0].flags2 = 0;
    }
    gal_last_45ce4d = 0;
    while (gal_orders_45c8fc[gal_last_45ce4d] != 0xff)
        gal_last_45ce4d++;
    gal_last_45ce4d--;
    for (pat = 0; pat < h->npatterns; pat++) {
        src = data;
        dst = gal_patterns_45c9fc[pat] = gal_malloc_44e5c8(0xc41);
        if (!dst)
            return 10;
        *dst++ = h->breaks[pat];
        h->breaks[pat]++;
        gal_read_44e5d8(data, 1, 0x600, f);
        for (row = 0; row < h->breaks[pat]; row++) {
            for (ch = 0; ch < 8; ch++) {
                note = (src[0] >> 2) + 0x25;
                ins = (((src[0] & 3) << 4) | (src[1] >> 4)) + 1;
                vol = (src[1] & 0xf) << 2;
                fx = src[2] >> 4;
                param = src[2] & 0xf;
                if (src[0] == 0xfe)
                    note = ins = 0;
                if (src[0] == 0xff) {
                    note = ins = 0;
                    vol = 0xff;
                }
                if (src[2] == 0xff)
                    fx = param = 0;
                if (row == 0 && ch == 0) {
                    fx = 5;
                    param = h->tempos[pat];
                }
                src += 3;
                p = dst++;
                *p = ch;
                switch (fx) {
                case 0:         /* slide up */
                    fx = 1;
                    break;
                case 1:         /* slide down */
                    fx = 2;
                    break;
                case 2:         /* slide to a note */
                    fx = 3;
                    break;
                case 3:         /* a little higher */
                    fx = 14;
                    param |= 0x10;
                    break;
                case 4:         /* vibrato */
                    fx = 4;
                    param = (param << 4) | 1;
                    break;
                case 5:         /* speed */
                    fx = 15;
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
    for (i = 0; i < h->nsamples; i++) {
        for (j = 0; j < gal_insts_45c6fc[i]->nsamples; j++) {
            err = gal_read_sample(&gal_insts_45c6fc[i]->samples[j], f);
            if (err)
                return err;
        }
    }
    for (i = 0; i < 8; i += 2) {
        gal_pan_45ce59[i] = 0xd;
        gal_pan_45ce59[i + 1] = 0x33;
    }
    gal_45ce9e = 2;
    gal_speed_45ce99 = 3;
    gal_tempo_45ce9a = 80;
    gal_loaded_45ce57++;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_free_44e5d0(h);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
