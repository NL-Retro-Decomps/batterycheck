/* GALAXY: music from FastTracker 2 (.xm) */
#include "galaxy.h"
#include "gal_xm.h"

/* 0x430200: load it; the notes go into the library's own form */
int gal_load_xm(void *f)
{
    int rates[192] = {          /* 8363 Hz is number 96 */
        32, 34, 36, 38, 41, 43, 46, 48, 51, 54, 58, 61,
        65, 69, 73, 77, 82, 87, 92, 97, 103, 109, 116, 123,
        130, 138, 146, 155, 164, 174, 184, 195, 207, 219, 232, 246,
        261, 276, 293, 310, 329, 348, 369, 391, 414, 439, 465, 493,
        522, 553, 586, 621, 658, 697, 739, 783, 829, 879, 931, 986,
        1045, 1107, 1173, 1243, 1317, 1395, 1478, 1566, 1659, 1758, 1862, 1973,
        2090, 2215, 2346, 2486, 2634, 2790, 2956, 3132, 3318, 3516, 3725, 3946,
        4181, 4430, 4693, 4972, 5268, 5581, 5913, 6265, 6637, 7032, 7450, 7893,
        8363, 8860, 9387, 9945, 10536, 11163, 11827, 12530, 13275, 14064, 14901, 15787,
        16726, 17720, 18774, 19890, 21073, 22326, 23654, 25060, 26550, 28129, 29802, 31574,
        33452, 35441, 37548, 39781, 42146, 44653, 47308, 50121, 53101, 56259, 59604, 63148,
        66904, 70882, 75097, 79562, 84293, 89306, 94616, 100242, 106203, 112518, 119209, 126297,
        133808, 141764, 150194, 159125, 168587, 178612, 189233, 200485, 212406, 225037, 238418, 252595,
        267616, 283529, 300388, 318250, 337175, 357224, 378466, 400970, 424813, 450074, 476837, 505191,
        535232, 567058, 600777, 636501, 674350, 714449, 756932, 801941, 849627, 900149, 953675, 1010383,
        1070464, 1134117, 1201555, 1273003, 1348700, 1428898, 1513864, 1603883, 1699255, 1800298, 1907350, 2020766
    };
    XmHeader *h;
    XmSong *song;
    XmInstrument *ins;
    XmSample *smp;
    XmPattern *data;
    unsigned char *src, *dst, *p;
    unsigned char c, note, inst, vol, fx, param;
    unsigned int size;
    int i, j, pat, row, ch, err;

    h = gal_malloc_44e5c8(sizeof(XmHeader));
    if (!h)
        return 9;
    song = gal_malloc_44e5c8(sizeof(XmSong));
    if (!song)
        return 9;
    ins = gal_malloc_44e5c8(sizeof(XmInstrument));
    if (!ins)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(XmSample));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(sizeof(XmPattern));
    if (!data)
        return 9;
    gal_read_44e5d8(h, 1, sizeof(XmHeader), f);
    if (h->version != 0x104)
        return 15;
    memcpy(gal_name_45ce2d, h->name, 20);
    gal_read_44e5d8(&size, 1, 4, f);
    gal_read_44e5d8(song, 1, sizeof(XmSong), f);
    gal_seek_44e5d4(f, size - 4 - sizeof(XmSong), SEEK_CUR);
    gal_last_45ce4d = song->norders - 1;
    gal_45ce9e = (song->flags ^ 1) | 2;
    gal_speed_45ce99 = (unsigned char)song->speed;
    gal_tempo_45ce9a = (unsigned char)song->tempo;
    memcpy(gal_orders_45c8fc, song->orders, 256);
    for (pat = 0; pat < song->npatterns; pat++) {
        src = data->notes;
        dst = gal_patterns_45c9fc[pat] = gal_malloc_44e5c8(0xc101);
        if (!dst)
            return 10;
        gal_read_44e5d8(&size, 1, 4, f);
        gal_read_44e5d8(data, 1, 5, f);
        gal_seek_44e5d4(f, size - 9, SEEK_CUR);
        gal_read_44e5d8(src, 1, data->size, f);
        row = data->nrows - 1;
        *dst++ = row;
        do {
            for (ch = 0; ch < song->nchannels; ch++) {
                vol = 0xd0;
                note = inst = fx = param = 0;
                c = *src++;
                if (c & 0x80) {
                    if (c & 1)
                        note = *src++;
                    if (c & 2)
                        inst = *src++;
                    if (c & 4)
                        vol = *src++;
                    if (c & 8)
                        fx = *src++;
                    if (c & 0x10)
                        param = *src++;
                } else {
                    note = c;
                    inst = *src++;
                    vol = *src++;
                    fx = *src++;
                    param = *src++;
                }
                if (fx == 8)
                    param >>= 1;
                if (fx == 0x1c || fx == 0x22)
                    fx = 8;
                if (fx == 0x14)
                    note = 97;
                if (fx > 15)
                    fx = param = 0;
                if (!fx && !param) {
                    switch (vol >> 4) {         /* an effect in the volume */
                    case 6:
                        fx = 10;
                        param = vol & 0xf;
                        break;
                    case 7:
                        fx = 10;
                        param = vol << 4;
                        break;
                    case 8:
                        fx = 14;
                        param = (vol & 0xf) | 0xb0;
                        break;
                    case 9:
                        fx = 14;
                        param = (vol & 0xf) | 0xa0;
                        break;
                    case 10:
                        fx = 4;
                        param = vol << 4;
                        break;
                    case 11:
                        fx = 4;
                        param = vol & 0xf;
                        break;
                    case 12:
                        fx = 14;
                        param = (vol & 0xf) | 0x80;
                        break;
                    case 15:
                        fx = 3;
                        param = vol << 4;
                        break;
                    }
                }
                vol -= 0x10;
                if (vol > 0x40)
                    vol = 0xff;
                if (note == 97)
                    note = 0x80;
                else if (note > 97)
                    note = 0;
                else if (note)
                    note += 12;
                p = dst++;
                *p = ch;
                if (fx || param) {
                    *dst++ = param;
                    *dst++ = fx;
                    *p |= NOTE_EFFECT;
                }
                if (note || inst) {
                    *dst++ = inst;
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
        } while (row--);
        gal_patterns_45c9fc[pat] = gal_realloc_44e5cc(gal_patterns_45c9fc[pat], dst - (unsigned char *)gal_patterns_45c9fc[pat]);
    }
    for (i = 0; i < song->ninstruments; i++) {
        gal_read_44e5d8(&size, 1, 4, f);
        if (size - 4 < sizeof(XmInstrument)) {
            gal_read_44e5d8(ins, 1, size - 4, f);
        } else {
            gal_read_44e5d8(ins, 1, sizeof(XmInstrument), f);
            gal_seek_44e5d4(f, size - 4 - sizeof(XmInstrument), SEEK_CUR);
        }
        gal_insts_45c6fc[i] = gal_malloc_44e5c8(0xe9 + ins->nsamples * sizeof(Sample));
        if (!gal_insts_45c6fc[i])
            return 9;
        memset(gal_insts_45c6fc[i], 0, 0xe9);
        gal_insts_45c6fc[i]->id[0] = 'I';
        gal_insts_45c6fc[i]->id[1] = 'N';
        gal_insts_45c6fc[i]->id[2] = 'S';
        gal_insts_45c6fc[i]->id[3] = 'T';
        gal_insts_45c6fc[i]->size = 0xe1;
        gal_insts_45c6fc[i]->number = i;
        memcpy(gal_insts_45c6fc[i]->name, ins->name, 22);
        if (ins->nsamples) {
            for (j = 0; j < 96; j++)
                gal_insts_45c6fc[i]->map[j + 12] = ins->map[j];
            gal_insts_45c6fc[i]->vib_type = ins->vib_type;
            gal_insts_45c6fc[i]->vib_sweep = ins->vib_sweep;
            gal_insts_45c6fc[i]->vib_depth = ins->vib_depth << 2;
            gal_insts_45c6fc[i]->vib_rate = ins->vib_rate << 4;
            gal_insts_45c6fc[i]->env_flags = ins->vol_flags & 0xf;
            gal_insts_45c6fc[i]->env_flags |= ins->pan_flags << 4;
            gal_insts_45c6fc[i]->env_last = (ins->vol_points & 0xf) - 1;
            gal_insts_45c6fc[i]->env_last |= ((ins->pan_points & 0xf) - 1) << 4;
            gal_insts_45c6fc[i]->env_sustain = ins->vol_sustain & 0xf;
            gal_insts_45c6fc[i]->env_sustain |= ins->pan_sustain << 4;
            gal_insts_45c6fc[i]->env_loop_start = ins->vol_loop_start & 0xf;
            gal_insts_45c6fc[i]->env_loop_start |= ins->pan_loop_start << 4;
            gal_insts_45c6fc[i]->env_loop_end = ins->vol_loop_end & 0xf;
            gal_insts_45c6fc[i]->env_loop_end |= ins->pan_loop_end << 4;
            for (j = 0; j < 10; j++) {
                gal_insts_45c6fc[i]->vol_env[j].time = ins->vol_env[j].time << 4;
                gal_insts_45c6fc[i]->vol_env[j].value = (unsigned char)ins->vol_env[j].value;
            }
            for (j = 0; j < 10; j++) {
                gal_insts_45c6fc[i]->pan_env[j].time = ins->pan_env[j].time << 4;
                gal_insts_45c6fc[i]->pan_env[j].value = (unsigned char)ins->pan_env[j].value;
            }
            gal_insts_45c6fc[i]->fade = (((ins->fade + 2) >> 2) + 8) >> 4;
            j = 0;
            while (ins->nsamples--) {
                gal_read_44e5d8(smp, 1, ins->sample_size, f);
                memset(&gal_insts_45c6fc[i]->samples[j], 0, sizeof(Sample));
                gal_insts_45c6fc[i]->size += sizeof(Sample);
                gal_insts_45c6fc[i]->nsamples++;
                memcpy(gal_insts_45c6fc[i]->samples[j].name, smp->name, 22);
                if (smp->length) {
                    gal_insts_45c6fc[i]->samples[j].length = smp->length;
                    gal_insts_45c6fc[i]->samples[j].loop_end = smp->loop_start;
                    gal_insts_45c6fc[i]->samples[j].loop_start = gal_insts_45c6fc[i]->samples[j].loop_end;
                    gal_insts_45c6fc[i]->samples[j].loop_end += smp->loop_length;
                    gal_insts_45c6fc[i]->samples[j].volume = smp->volume;
                    gal_insts_45c6fc[i]->samples[j].rate = rates[smp->note + 97] - rates[smp->note + 95];
                    gal_insts_45c6fc[i]->samples[j].rate = (gal_insts_45c6fc[i]->samples[j].rate * (smp->fine + 128)) >> 8;
                    gal_insts_45c6fc[i]->samples[j].rate += rates[smp->note + 95];
                    gal_insts_45c6fc[i]->samples[j].flags = (smp->type & 3) << 3;
                    if (gal_insts_45c6fc[i]->samples[j].flags & SF_PINGPONG)
                        gal_insts_45c6fc[i]->samples[j].flags |= SF_LOOP;
                    gal_insts_45c6fc[i]->samples[j].flags |= (smp->type >> 2) & SF_16BIT;
                    gal_insts_45c6fc[i]->samples[j].flags |= 0x80 | SF_DELTA16 | SF_DELTA;
                    gal_insts_45c6fc[i]->samples[j].pan = smp->pan >> 2;
                    gal_insts_45c6fc[i]->samples[j].flags2 = 0;
                    if (gal_insts_45c6fc[i]->samples[j].flags & SF_16BIT) {
                        gal_insts_45c6fc[i]->samples[j].length >>= 1;
                        gal_insts_45c6fc[i]->samples[j].loop_start >>= 1;
                        gal_insts_45c6fc[i]->samples[j].loop_end >>= 1;
                    }
                }
                j++;
            }
            for (j = 0; j < gal_insts_45c6fc[i]->nsamples; j++) {
                err = gal_read_sample(&gal_insts_45c6fc[i]->samples[j], f);
                if (err)
                    return err;
            }
        }
    }
    gal_loaded_45ce57++;
    gal_45cea8 = 0x1c5;
    gal_45ceaa = 0xff00;
    gal_free_44e5d0(h);
    gal_free_44e5d0(song);
    gal_free_44e5d0(ins);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
