/* GALAXY: music in GALAXY's own format */
#include "galaxy.h"

/* 0x42e9e0: a RIFF file with blocks; an unknown block is skipped */
int gal_load_amff(void *f)
{
    unsigned char err = 0;
    Chunk ck;
    Riff riff;
    unsigned int patsize, notesize;
    unsigned char done, pat, note, kind, ins, j;

    gal_read(&riff, 1, 12, f);
    riff.size -= 4;
    while (riff.size && !err) {
        if (gal_read(&ck, 1, 8, f) == 8) {
            done = 0;
            if (!memcmp(ck.id, gal_main.id, 4)) {
                gal_read(gal_name, 1, 32, f);
                gal_read(gal_45ce0d, 1, 32, f);
                gal_read(&gal_45ce9e, 1, 1, f);
                gal_read(&gal_loaded, 1, 1, f);
                gal_read(&gal_speed, 1, 1, f);
                gal_read(&gal_tempo, 1, 1, f);
                gal_read(&gal_45cea8, 1, 2, f);
                gal_read(&gal_45ceaa, 1, 2, f);
                gal_read(&gal_volume_45ce4f, 1, 1, f);
                gal_read(gal_pan, 1, gal_loaded, f);
                done = 1;
            }
            if (!memcmp(ck.id, gal_ordr.id, 4)) {
                gal_read(&gal_last, 1, 1, f);
                gal_read(gal_orders, 1, gal_last + 1, f);
                done = 1;
            }
            if (!memcmp(ck.id, gal_patt.id, 4)) {
                gal_read(&pat, 1, 1, f);
                gal_read(&patsize, 1, 4, f);
                gal_patterns[pat] = gal_malloc_44e5c8(patsize + 1);
                gal_read(gal_patterns[pat], 1, patsize + 1, f);
                done = 1;
            }
            if (!memcmp(ck.id, gal_note.id, 4)) {
                gal_read(&note, 1, 1, f);
                gal_read(&notesize, 1, 4, f);
                gal_patterns[note] = gal_malloc_44e5c8(notesize);
                gal_read(gal_patterns[note], 1, notesize, f);
                done = 1;
            }
            if (!memcmp(ck.id, gal_inst.id, 4)) {
                gal_read(&kind, 1, 1, f);
                gal_read(&ins, 1, 1, f);
                gal_insts[ins] = gal_malloc_44e5c8(0xe9);
                gal_insts[ins]->id[0] = 'I';
                gal_insts[ins]->id[1] = 'N';
                gal_insts[ins]->id[2] = 'S';
                gal_insts[ins]->id[3] = 'T';
                gal_insts[ins]->size = 0xe1;
                gal_insts[ins]->x08 = kind;
                gal_insts[ins]->number = ins;
                gal_read(gal_insts[ins]->name, 1, 0xe9 - 10, f);
                gal_insts[ins] = gal_realloc_44e5cc(gal_insts[ins], 0xe9 + gal_insts[ins]->nsamples * sizeof(Sample));
                for (j = 0; j < gal_insts[ins]->nsamples; j++) {
                    gal_insts[ins]->size += sizeof(Sample);
                    gal_read(&gal_insts[ins]->samples[j], 1, sizeof(Sample), f);
                    err = gal_read_sample(&gal_insts[ins]->samples[j], f);
                }
                done = 1;
            }
            if (!done)
                gal_seek(f, ck.size, SEEK_CUR);
            riff.size += -8 - ck.size;
        } else {
            err = 15;
        }
    }
    return err;
}
