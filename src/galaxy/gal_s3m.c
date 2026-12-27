/* GALAXY: music from Scream Tracker 3 (.s3m) */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "gal_s3m.h"

/* 0x4330d0: load it; the notes go into the library's own form */
int gal_load_s3m(void *f)
{
    unsigned char fxmem[32], parmem[32], insmem[32], volmem[32];
    unsigned short insts[100], patterns[100];
    S3mHeader *h;
    S3iHeader *smp;
    unsigned char *data, *src, *dst, *p;
    unsigned char c, note, ins, vol, fx, param, n1, n2, x, y, nch;
    int start, i, j, pat, row, ch, err;

    h = gal_malloc_44e5c8(sizeof(S3mHeader));
    if (!h)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(S3iHeader));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(0x3042);
    if (!data)
        return 9;
    start = gal_tell_44e5e0(f);
    gal_read_44e5d8(h, 1, sizeof(S3mHeader), f);
    if (h->type != 16)
        return 15;
    memcpy(gal_name_45ce2d, h->name, 28);
    gal_last_45ce4d = (unsigned char)h->norders;
    gal_volume_45ce4f = h->volume << 1;
    gal_speed_45ce99 = h->speed;
    gal_tempo_45ce9a = h->tempo;
    gal_read_44e5d8(gal_orders_45c8fc, 1, gal_last_45ce4d, f);
    gal_read_44e5d8(insts, 2, h->nsamples, f);
    gal_read_44e5d8(patterns, 2, h->npatterns, f);
    if (h->panning == 0xfc)
        gal_read_44e5d8(gal_pan_45ce59, 1, 32, f);
    i = 0;
    for (nch = 0; h->channels[nch] != 0xff && nch < 32; nch++) {
        if (h->master & 0x80) {
            if (h->panning == 0xfc && (gal_pan_45ce59[nch] & 0x20))
                gal_pan_45ce59[nch] = (gal_pan_45ce59[nch] & 0xf) * 4 + 2;
            else if (h->channels[nch] <= 7)
                gal_pan_45ce59[nch] = 0xd;
            else
                gal_pan_45ce59[nch] = 0x33;
        } else {
            gal_pan_45ce59[nch] = 0x20;
        }
    }
    while (gal_orders_45c8fc[i] != 0xff && i < 256)
        i++;
    if (i < gal_last_45ce4d)
        gal_last_45ce4d = i;
    gal_last_45ce4d--;
    for (i = 0; i < h->nsamples; i++) {
        gal_seek_44e5d4(f, (insts[i] << 4) + start, SEEK_SET);
        gal_read_44e5d8(smp, 1, sizeof(S3iHeader), f);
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
        if (!memcmp(smp->id, "SCRS", 4)) {
            memset(&gal_insts_45c6fc[i]->samples[0], 0, sizeof(Sample));
            gal_insts_45c6fc[i]->size += sizeof(Sample);
            gal_insts_45c6fc[i]->nsamples = 1;
            memset(gal_insts_45c6fc[i]->map, 0, 120);
            memcpy(gal_insts_45c6fc[i]->samples[0].name, smp->name, 28);
            gal_insts_45c6fc[i]->samples[0].length = smp->length;
            gal_insts_45c6fc[i]->samples[0].loop_start = smp->loop_start;
            gal_insts_45c6fc[i]->samples[0].loop_end = smp->loop_end;
            gal_insts_45c6fc[i]->samples[0].volume = smp->volume;
            gal_insts_45c6fc[i]->samples[0].flags = (h->version & SF_UNSIGNED) | 0x80;
            gal_insts_45c6fc[i]->samples[0].flags |= smp->flags & SF_16BIT;
            gal_insts_45c6fc[i]->samples[0].flags |= (smp->flags & 1) << 3;
            gal_insts_45c6fc[i]->samples[0].flags2 = 0;
            gal_insts_45c6fc[i]->samples[0].rate = smp->rate;
            gal_seek_44e5d4(f, (smp->segment << 4) + start, SEEK_SET);
            err = gal_read_sample(&gal_insts_45c6fc[i]->samples[0], f);
            if (err)
                return err;
        }
    }
    memset(fxmem, 0, 32);
    memset(parmem, 0, 32);
    memset(insmem, 0, 32);
    memset(volmem, 0, 32);
    for (j = 0; j <= gal_last_45ce4d; j++) {
        pat = gal_orders_45c8fc[j];
        if (pat < 254 && !gal_patterns_45c9fc[pat]) {
            src = data + 2;
            dst = gal_patterns_45c9fc[pat] = gal_malloc_44e5c8(0x3041);
            if (!dst)
                return 10;
            *dst++ = 63;
            gal_seek_44e5d4(f, (patterns[pat] << 4) + start, SEEK_SET);
            gal_read_44e5d8(data, 1, 2, f);
            gal_read_44e5d8(src, 1, *(unsigned short *)data, f);
            for (row = 0; row < 64; row++) {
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
                        if (n1 == 0xfe) {
                            note = 0x80;
                            vol = 0;
                        } else {
                            if (n1 <= 0x7b) {
                                ins = n1 & 0xf;
                                note = (n1 >> 4) * 12 + ins + 13;
                            }
                            if (n2 == 0xff)
                                n2 = insmem[ch];
                            ins = n2;
                            insmem[ch] = n2;
                        }
                    }
                    if (c & 0x40) {
                        x = *src++;
                        if (x == 0xff)
                            x = volmem[ch];
                        volmem[ch] = x;
                        if (x > 0x40)
                            x = 0x40;
                        vol &= x;
                    }
                    if (c & 0x80) {
                        x = *src++;
                        y = *src++;
                        if (x == 0xff)
                            x = fxmem[ch];
                        fxmem[ch] = x;
                        switch (x) {
                        case 1:         /* A: speed */
                            if (y > 0x20)
                                y = 0x20;
                            fx = 15;
                            param = y;
                            break;
                        case 2:         /* B: go to an order */
                            fx = 11;
                            param = y;
                            break;
                        case 3:         /* C: next pattern */
                            fx = 13;
                            param = y;
                            break;
                        case 4:         /* D: slide the volume */
                            if (!y)
                                y = parmem[ch];
                            parmem[ch] = y;
                            if ((y & 0xf) == 0xf && (y & 0xf0)) {
                                fx = 14;
                                param = (y >> 4) | 0xa0;
                            } else if (y > 0xf0 && y < 0xff) {
                                fx = 14;
                                param = (y & 0xf) | 0xb0;
                            } else {
                                fx = 10;
                                param = y;
                                if (y & 0xf)
                                    param = y & 0xf;
                            }
                            break;
                        case 5:         /* E: slide down */
                            if (!y)
                                y = parmem[ch];
                            parmem[ch] = y;
                            if (y >= 0xf0) {
                                fx = 14;
                                param = (y & 0xf) | 0x20;
                            } else if (y >= 0xe0) {
                                fx = 14;
                                param = (((y & 0xf) + 2) >> 2) | 0x20;
                            } else {
                                fx = 2;
                                param = y;
                            }
                            break;
                        case 6:         /* F: slide up */
                            if (!y)
                                y = parmem[ch];
                            parmem[ch] = y;
                            if (y >= 0xf0) {
                                fx = 14;
                                param = (y & 0xf) | 0x10;
                            } else if (y >= 0xe0) {
                                fx = 14;
                                param = (((y & 0xf) + 2) >> 2) | 0x10;
                            } else {
                                fx = 1;
                                param = y;
                            }
                            break;
                        case 7:         /* G: slide to a note */
                            fx = 3;
                            param = y;
                            break;
                        case 8:         /* H: vibrato */
                            fx = 4;
                            param = y;
                            break;
                        case 10:        /* J: arpeggio */
                            fx = 0;
                            param = y;
                            break;
                        case 11:        /* K: vibrato, and slide the volume */
                            if (!y)
                                y = parmem[ch];
                            parmem[ch] = y;
                            fx = 6;
                            param = y;
                            break;
                        case 12:        /* L: slide to a note, and the volume */
                            if (!y)
                                y = parmem[ch];
                            parmem[ch] = y;
                            fx = 5;
                            param = y;
                            break;
                        case 15:        /* O: start further in the sample */
                            fx = 9;
                            param = y;
                            break;
                        case 17:        /* Q: play again */
                            fx = 14;
                            param = (y & 0xf) | 0x90;
                            break;
                        case 18:        /* R: tremolo */
                            fx = 7;
                            param = y;
                            break;
                        case 19:        /* S */
                            fx = 14;
                            param = y;
                            switch (y & 0xf0) {
                            case 0x00:
                                break;
                            case 0x10:
                                param = (y & 0xf) | 0x30;
                                break;
                            case 0x30:
                                param = (y & 0xf) | 0x40;
                                break;
                            case 0x40:
                                param = (y & 0xf) | 0x70;
                                break;
                            case 0x80:
                                break;
                            case 0x90:
                                fx = 8;
                                param = 0xa4;
                                break;
                            case 0xb0:
                                param = (y & 0xf) | 0x60;
                                break;
                            case 0xc0:
                                break;
                            case 0xd0:
                                break;
                            case 0xe0:
                                break;
                            case 0xf0:
                                break;
                            default:
                                fx = param = 0;
                                break;
                            }
                            break;
                        case 20:        /* T: tempo */
                            if (y >= 0x20) {
                                fx = 15;
                                param = y;
                            }
                            break;
                        case 21:        /* U: fine vibrato */
                            fx = 4;
                            param = (y & 0xf0) | (((y & 0xf) + 2) >> 2);
                            break;
                        case 24:        /* X: pan */
                            fx = 8;
                            param = y;
                            break;
                        default:
                            fx = param = 0;
                            break;
                        }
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
                    if ((*p & 0xe0) && ch <= nch)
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
    if (h->flags & 0x10) {
        gal_45cea8 = 0x716;
        gal_45ceaa = 0x3580;
    } else {
        gal_45cea8 = 0xffff;
        gal_45ceaa = 0xff00;
    }
    gal_free_44e5d0(h);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
