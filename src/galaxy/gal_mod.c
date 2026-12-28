/* GALAXY: music from ProTracker and its relatives (.mod) */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include "gal_mod.h"

/* 0x431990: music from a .mod file */
int gal_load_mod(void *f)
{
    unsigned short periods[97] = {
        4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095,
        4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095,
        4095, 1712, 1616, 1525, 1440, 1357, 1281, 1209, 1141, 1077, 1017, 961,
        907, 856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480,
        453, 428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240,
        226, 214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120,
        113, 107, 101, 95, 90, 85, 80, 76, 71, 67, 64, 60,
        57, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0
    };
    unsigned short rates[16] = {
        8363, 8413, 8463, 8529, 8581, 8651, 8723, 8757, 7895, 7941, 7985, 8046, 8107, 8169, 8232, 8280
    };
    unsigned char pans[4] = { 0xd, 0x33, 0x33, 0xd };
    char *title;
    ModOrders *h;
    ModSample *smp;
    unsigned char *data, *src, *dst, *p;
    unsigned char note, ins, fx, param;
    unsigned short period;
    int nch, npat, i, j, pat, row, ch, err;

    title = gal_malloc_44e5c8(20);
    if (!title)
        return 9;
    h = gal_malloc_44e5c8(sizeof(ModOrders));
    if (!h)
        return 9;
    smp = gal_malloc_44e5c8(31 * sizeof(ModSample));
    if (!smp)
        return 9;
    data = gal_malloc_44e5c8(0x2000);
    if (!data)
        return 9;
    gal_read(title, 1, 20, f);
    gal_read(smp, sizeof(ModSample), 31, f);
    gal_read(h, 1, sizeof(ModOrders), f);
    err = 15;
    if (!memcmp(h->id, "M.K.", 4)) {
        err = 0;
        nch = 4;
    }
    if (!memcmp(h->id, "M!K!", 4)) {
        err = 0;
        nch = 4;
    }
    if (!memcmp(h->id, "FLT4", 4)) {
        err = 0;
        nch = 4;
    }
    if (!memcmp(h->id, "CD81", 4)) {
        err = 0;
        nch = 8;
    }
    if (!memcmp(h->id + 1, "CHN", 3)) {
        err = 0;
        nch = (unsigned char)h->id[0] - '0';
    }
    if (!memcmp(h->id + 2, "CH", 2)) {
        err = 0;
        nch = ((unsigned char)h->id[0] - '0') * 10 + (unsigned char)h->id[1] - '0';
    }
    if (err == 15)
        return err;
    memcpy(gal_name, title, 20);
    gal_last = h->norders - 1;
    memcpy(gal_orders, h->orders, 128);
    for (i = 0, npat = 0; i < 128; i++)
        if (npat < gal_orders[i])
            npat = gal_orders[i];
    npat++;
    for (i = 0; i < 31; i++) {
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
        memcpy(gal_insts[i]->name, smp[i].name, 22);
        memset(gal_insts[i]->map, 0, 120);
        gal_insts[i]->nsamples = 1;
        gal_insts[i]->samples[0].length = (smp[i].length[0] * 256 + smp[i].length[1]) * 2;
        gal_insts[i]->samples[0].rate = rates[smp[i].tune & 0xf];
        gal_insts[i]->samples[0].volume = smp[i].volume;
        gal_insts[i]->samples[0].loop_end = (smp[i].loop_start[0] * 256 + smp[i].loop_start[1]) * 2;
        gal_insts[i]->samples[0].loop_start = gal_insts[i]->samples[0].loop_end;
        gal_insts[i]->samples[0].loop_end += (smp[i].loop_length[0] * 256 + smp[i].loop_length[1]) * 2;
        if (gal_insts[i]->samples[0].loop_end > 2)
            gal_insts[i]->samples[0].flags = 0x80 | SF_LOOP;
        else
            gal_insts[i]->samples[0].flags = 0;
        gal_insts[i]->samples[0].flags2 = 0;
    }
    for (pat = 0; pat < npat; pat++) {
        src = data;
        dst = gal_patterns[pat] = gal_malloc_44e5c8(0x3041);
        if (!dst)
            return 10;
        *dst++ = 63;
        gal_read(data, 1, nch * 256, f);
        for (row = 0; row < 64; row++) {
            for (ch = 0; ch < nch; ch++) {
                period = ((src[0] & 0xf) << 8) + src[1];
                ins = (src[0] & 0x10) + (src[2] >> 4);
                fx = src[2] & 0xf;
                param = src[3];
                note = 0;
                if (period) {
                    while (period < periods[note])
                        note++;
                    note += 12;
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
                src += 4;
            }
            *dst++ = 0;
        }
        gal_patterns[pat] = gal_realloc_44e5cc(gal_patterns[pat], dst - (unsigned char *)gal_patterns[pat]);
    }
    for (i = 0; i < 31; i++) {
        for (j = 0; j < gal_insts[i]->nsamples; j++) {
            err = gal_read_sample(&gal_insts[i]->samples[j], f);
            if (err)
                return err;
        }
    }
    for (i = 0; i < nch; i++)
        gal_pan[i] = pans[i & 3];
    gal_45ce9e = 3;
    gal_speed = 6;
    gal_tempo = 125;
    gal_loaded++;
    gal_45cea8 = 0x716;
    gal_45ceaa = 0x3580;
    gal_free_44e5d0(title);
    gal_free_44e5d0(h);
    gal_free_44e5d0(smp);
    gal_free_44e5d0(data);
    return 0;
}
