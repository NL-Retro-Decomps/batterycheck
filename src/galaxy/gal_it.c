/* GALAXY: music from Impulse Tracker (.it) */
#include "galaxy.h"
#include "gal_it.h"

/* 0x42f0c0: differs: 7 rows: after `vol &= x`, twice, ours loads the mask early and jumps over the load in the next test (3 rows are the filler after the tables).
 * The loop over the orders has its own counter (j): with i there, eleven variables had other stack slots (50 rows).
 * Tried on the mask: 60 forms of the two tests, S3M's locals, equal comparisons, 1 to 610 more names (MATCHING.md). */
int gal_load_it(void *f)
{
    unsigned char parmem[64], volmem[64], fxmem[64], notemem[64], maskmem[64], insmem[64];
    unsigned char used[256];
    unsigned int instruments[128];
    unsigned int patterns[256];
    ItHeader *h;
    ItInstrument *ins;
    ItSample *smp;
    ItPattern *data;
    unsigned char *src, *dst, *p;
    unsigned char c, mask, inst, vol, fx, param, x;
    int start, note, i, j, k, pat, row, ch, err;

    h = gal_malloc_44e5c8(sizeof(ItHeader));
    if (!h)
        return 9;
    ins = gal_malloc_44e5c8(sizeof(ItInstrument));
    if (!ins)
        return 9;
    smp = gal_malloc_44e5c8(sizeof(ItSample));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(sizeof(ItPattern));
    if (!data)
        return 9;
    start = gal_tell_44e5e0(f);
    gal_read_44e5d8(h, 1, sizeof(ItHeader), f);
    memcpy(gal_name_45ce2d, h->name, 26);
    memset(patterns, 0, sizeof(patterns));
    gal_volume_45ce4f = h->volume;
    gal_speed_45ce99 = h->speed;
    gal_tempo_45ce9a = h->tempo;
    gal_last_45ce4d = MIN(255, h->norders);
    gal_read_44e5d8(gal_orders_45c8fc, 1, gal_last_45ce4d, f);
    gal_seek_44e5d4(f, h->norders - gal_last_45ce4d, SEEK_CUR);
    gal_read_44e5d8(instruments, 4, h->ninstruments, f);
    gal_read_44e5d8(gal_offsets_4dad80, 4, h->nsamples, f);
    gal_read_44e5d8(patterns, 4, h->npatterns, f);
    for (i = 0; i < 32; i++) {
        if (h->pan[i] <= 0x40)
            gal_pan_45ce59[i] = h->pan[i];
        else
            gal_pan_45ce59[i] = 0xa0;
    }
    i = 0;
    while (gal_orders_45c8fc[i] != 0xff && i < 256)
        i++;
    if (i < gal_last_45ce4d)
        gal_last_45ce4d = i;
    gal_last_45ce4d--;
    if (h->flags & 4) {
        for (i = 0; i < h->ninstruments; i++) {
            gal_seek_44e5d4(f, instruments[i] + start, SEEK_SET);
            gal_read_44e5d8(ins, 1, sizeof(ItInstrument), f);
            gal_insts_45c6fc[i] = gal_malloc_44e5c8(0xe9);
            if (!gal_insts_45c6fc[i])
                return 9;
            memset(gal_insts_45c6fc[i], 0, 0xe9);
            gal_insts_45c6fc[i]->id[0] = 'I';
            gal_insts_45c6fc[i]->id[1] = 'N';
            gal_insts_45c6fc[i]->id[2] = 'S';
            gal_insts_45c6fc[i]->id[3] = 'T';
            gal_insts_45c6fc[i]->size = 0xe1;
            gal_insts_45c6fc[i]->number = i;
            memcpy(gal_insts_45c6fc[i]->name, ins->name, 26);
            if (!memcmp(ins->id, "IMPI", 4)) {
                /* give the samples it uses new numbers, from 1 on */
                ins->nsamples = 0;
                memset(used, 0, sizeof(used));
                for (j = 0; j < 120; j++) {
                    if (ins->map[j].sample) {
                        if (!used[ins->map[j].sample - 1]) {
                            used[ins->map[j].sample - 1] = ins->nsamples + 1;
                            ins->nsamples++;
                        }
                        gal_insts_45c6fc[i]->map[j] = used[ins->map[j].sample - 1] - 1;
                    }
                }
                gal_insts_45c6fc[i]->fade = ins->fade;
                for (j = 0; j < 10; j++) {
                    gal_insts_45c6fc[i]->vol_env[j].time = ins->vol_env.points[j].time << 4;
                    gal_insts_45c6fc[i]->vol_env[j].value = ins->vol_env.points[j].value;
                }
                for (j = 0; j < 10; j++) {
                    gal_insts_45c6fc[i]->pan_env[j].time = ins->pan_env.points[j].time << 4;
                    gal_insts_45c6fc[i]->pan_env[j].value = ins->pan_env.points[j].value + 0x20;
                }
                gal_insts_45c6fc[i]->env_flags = (ins->vol_env.flags & 1) | ((ins->vol_env.flags >> 1) & 2) | ((ins->vol_env.flags & 2) << 1);
                gal_insts_45c6fc[i]->env_flags |= ((ins->pan_env.flags & 1) | ((ins->pan_env.flags >> 1) & 2) | ((ins->pan_env.flags & 2) << 1)) << 4;
                gal_insts_45c6fc[i]->env_last = ins->vol_env.npoints & 0xf;
                gal_insts_45c6fc[i]->env_last |= ins->pan_env.npoints << 4;
                gal_insts_45c6fc[i]->env_sustain = ins->vol_env.sustain_start & 0xf;
                gal_insts_45c6fc[i]->env_sustain |= ins->pan_env.sustain_end << 4;
                gal_insts_45c6fc[i]->env_loop_start = ins->vol_env.loop_start & 0xf;
                gal_insts_45c6fc[i]->env_loop_start |= ins->pan_env.loop_start << 4;
                gal_insts_45c6fc[i]->env_loop_end = ins->vol_env.loop_end & 0xf;
                gal_insts_45c6fc[i]->env_loop_end |= ins->pan_env.loop_end << 4;
                gal_insts_45c6fc[i] = gal_realloc_44e5cc(gal_insts_45c6fc[i], 0xe9 + ins->nsamples * sizeof(Sample));
                if (!gal_insts_45c6fc[i])
                    return 9;
                for (j = 0; j < ins->nsamples; j++) {
                    k = 0;
                    while (used[k] != j + 1)
                        k++;
                    gal_seek_44e5d4(f, gal_offsets_4dad80[k] + start, SEEK_SET);
                    gal_read_44e5d8(smp, 1, sizeof(ItSample), f);
                    memset(&gal_insts_45c6fc[i]->samples[j], 0, sizeof(Sample));
                    gal_insts_45c6fc[i]->size += sizeof(Sample);
                    gal_insts_45c6fc[i]->nsamples++;
                    memcpy(gal_insts_45c6fc[i]->samples[j].name, smp->name, 22);
                    if (smp->length) {
                        gal_insts_45c6fc[i]->samples[j].length = smp->length;
                        gal_insts_45c6fc[i]->samples[j].loop_start = smp->loop_start;
                        gal_insts_45c6fc[i]->samples[j].loop_end = smp->loop_end;
                        gal_insts_45c6fc[i]->samples[j].volume = smp->volume;
                        gal_insts_45c6fc[i]->samples[j].flags = 0x80 | ((smp->flags & 2) << 1) | ((smp->flags >> 1) & SF_LOOP);
                        gal_insts_45c6fc[i]->samples[j].flags |= ((smp->flags & 0x40) | (smp->pan & 0x80)) >> 2;
                        gal_insts_45c6fc[i]->samples[j].flags |= (~smp->convert & 1) << 1;
                        gal_insts_45c6fc[i]->samples[j].pan = smp->pan & 0x7f;
                        gal_insts_45c6fc[i]->samples[j].flags2 = 0;
                        gal_insts_45c6fc[i]->samples[j].rate = smp->rate;
                        gal_seek_44e5d4(f, smp->pos + start, SEEK_SET);
                        err = gal_read_sample(&gal_insts_45c6fc[i]->samples[j], f);
                        if (err)
                            return err;
                    }
                }
            }
        }
    } else {
        for (i = 0; i < h->nsamples; i++) {
            gal_seek_44e5d4(f, gal_offsets_4dad80[i] + start, SEEK_SET);
            gal_read_44e5d8(smp, 1, sizeof(ItSample), f);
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
            memcpy(gal_insts_45c6fc[i]->name, smp->name, 26);
            if (!memcmp(smp->id, "IMPS", 4)) {
                memset(&gal_insts_45c6fc[i]->samples[0], 0, sizeof(Sample));
                gal_insts_45c6fc[i]->size += sizeof(Sample);
                gal_insts_45c6fc[i]->nsamples = 1;
                memset(gal_insts_45c6fc[i]->map, 0, 120);
                memcpy(gal_insts_45c6fc[i]->samples[0].name, smp->name, 26);
                gal_insts_45c6fc[i]->samples[0].length = smp->length;
                gal_insts_45c6fc[i]->samples[0].loop_start = smp->loop_start;
                gal_insts_45c6fc[i]->samples[0].loop_end = smp->loop_end;
                gal_insts_45c6fc[i]->samples[0].volume = smp->volume;
                gal_insts_45c6fc[i]->samples[0].flags = 0x80 | ((smp->flags & 2) << 1) | ((smp->flags >> 1) & SF_LOOP);
                gal_insts_45c6fc[i]->samples[0].flags |= ((smp->flags & 0x40) | (smp->pan & 0x80)) >> 2;
                gal_insts_45c6fc[i]->samples[0].flags |= (~smp->convert & 1) << 1;
                gal_insts_45c6fc[i]->samples[0].pan = smp->pan & 0x7f;
                gal_insts_45c6fc[i]->samples[0].flags2 = 0;
                gal_insts_45c6fc[i]->samples[0].rate = smp->rate;
                gal_seek_44e5d4(f, smp->pos + start, SEEK_SET);
                err = gal_read_sample(&gal_insts_45c6fc[i]->samples[0], f);
                if (err)
                    return err;
            }
        }
    }
    memset(notemem, 0, 64);
    memset(fxmem, 0, 64);
    memset(parmem, 0, 64);
    memset(insmem, 0, 64);
    memset(volmem, 0, 64);
    memset(maskmem, 0, 64);
    for (j = 0; j < gal_last_45ce4d + 1; j++) {
        pat = gal_orders_45c8fc[j];
        if (pat < 254 && !gal_patterns_45c9fc[pat] && patterns[pat]) {
            src = data->notes;
            dst = gal_patterns_45c9fc[pat] = gal_malloc_44e5c8(0xc101);
            if (!dst)
                return 10;
            gal_seek_44e5d4(f, patterns[pat] + start, SEEK_SET);
            gal_read_44e5d8(data, 1, 8, f);
            gal_read_44e5d8(src, 1, data->size, f);
            row = data->nrows - 1;
            *dst++ = row;
            do {
                while ((c = *src) != 0) {
                    param = 0;
                    fx = 0;
                    inst = 0;
                    note = 0;
                    src++;
                    ch = (c - 1) & 0x3f;
                    vol = 0xff;
                    if (c & 0x80)
                        mask = *src++;
                    else
                        mask = maskmem[ch];
                    maskmem[ch] = mask;
                    if (mask & 1) {
                        note = *src++;
                        if (note < 120)
                            note++;
                        if (note == 254) {      /* cut the note */
                            vol = 0;
                            note = 0;
                        }
                        if (note == 255)
                            note = 0x80;
                        notemem[ch] = note;
                    }
                    if (mask & 2) {
                        inst = *src++;
                        insmem[ch] = inst;
                    }
                    if (mask & 4) {
                        x = *src++;
                        volmem[ch] = x;
                        if (x <= 0x40)
                            vol &= x;
                    }
                    if (mask & 8) {
                        fx = *src++;
                        fxmem[ch] = fx;
                        param = *src++;
                        if (fx != 1 && fx != 11 && fx != 12 && (fx < 4 || fx > 6))
                            parmem[ch] = param;
                    }
                    if (mask & 0x10)
                        note = notemem[ch];
                    if (mask & 0x20)
                        inst = insmem[ch];
                    if (mask & 0x40) {
                        if (volmem[ch] <= 0x40)
                            vol &= volmem[ch];
                    }
                    if (mask & 0x80) {
                        fx = fxmem[ch];
                        param = parmem[ch];
                    }
                    switch (fx) {
                    case 1:         /* A: speed */
                        if (!param)
                            param = parmem[ch];
                        parmem[ch] = param;
                        if (param > 0x20)
                            param = 0x20;
                        fx = 15;
                        break;
                    case 2:         /* B: go to an order */
                        fx = 11;
                        break;
                    case 3:         /* C: next pattern */
                        fx = 13;
                        break;
                    case 4:         /* D: slide the volume */
                        if (!param)
                            param = parmem[ch];
                        parmem[ch] = param;
                        if ((param & 0xf) == 0xf && (param & 0xf0)) {
                            fx = 14;
                            param = (param >> 4) | 0xa0;
                        } else if (param >= 0xf1) {
                            fx = 14;
                            param = (param & 0xf) | 0xb0;
                        } else {
                            fx = 10;
                            if (param & 0xf)
                                param &= 0xf;
                        }
                        break;
                    case 5:         /* E: slide down */
                        if (!param)
                            param = parmem[ch];
                        parmem[ch] = param;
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
                    case 6:         /* F: slide up */
                        if (!param)
                            param = parmem[ch];
                        parmem[ch] = param;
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
                    case 7:         /* G: slide to a note */
                        fx = 3;
                        break;
                    case 8:         /* H: vibrato */
                        fx = 4;
                        break;
                    case 10:        /* J: arpeggio */
                        fx = 0;
                        break;
                    case 11:        /* K: vibrato, and slide the volume */
                        if (!param)
                            param = parmem[ch];
                        parmem[ch] = param;
                        fx = 6;
                        break;
                    case 12:        /* L: slide to a note, and the volume */
                        if (!param)
                            param = parmem[ch];
                        parmem[ch] = param;
                        fx = 5;
                        break;
                    case 15:        /* O: start further in the sample */
                        fx = 9;
                        break;
                    case 17:        /* Q: play again */
                        fx = 14;
                        param = (param & 0xf) | 0x90;
                        break;
                    case 18:        /* R: tremolo */
                        fx = 7;
                        break;
                    case 19:        /* S */
                        fx = 14;
                        switch (param & 0xf0) {
                        case 0:
                            break;
                        case 0x10:
                            param = (param & 0xf) | 0x30;
                            break;
                        case 0x30:
                            param = (param & 0xf) | 0x40;
                            break;
                        case 0x40:
                            param = (param & 0xf) | 0x70;
                            break;
                        case 0x80:
                            break;
                        case 0x90:
                            fx = 8;
                            param = 0xa4;
                            break;
                        case 0xb0:
                            param = (param & 0xf) | 0x60;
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
                            param = fx = 0;
                            break;
                        }
                        break;
                    case 20:        /* T: tempo */
                        if (param >= 0x20)
                            fx = 15;
                        break;
                    case 24:        /* X: pan */
                        fx = 8;
                        break;
                    default:
                        fx = param = 0;
                        break;
                    }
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
                    if ((*p & 0xe0) && ch < 32)
                        gal_loaded_45ce57 = MAX(ch, gal_loaded_45ce57);
                    else
                        dst = p;
                }
                src++;
                *dst++ = 0;
            } while (row--);
            gal_patterns_45c9fc[pat] = gal_realloc_44e5cc(gal_patterns_45c9fc[pat], dst - (unsigned char *)gal_patterns_45c9fc[pat]);
        }
    }
    gal_45ce9e = (~(h->flags >> 3) & 1) | 2;
    gal_45cea8 = 0x1c5;
    gal_45ceaa = 0xff00;
    gal_loaded_45ce57++;
    gal_free_44e5d0(h);
    gal_free_44e5d0(ins);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
