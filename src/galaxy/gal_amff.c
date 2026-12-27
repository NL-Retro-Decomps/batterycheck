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

    gal_read_44e5d8(&riff, 1, 12, f);
    riff.size -= 4;
    while (riff.size && !err) {
        if (gal_read_44e5d8(&ck, 1, 8, f) == 8) {
            done = 0;
            if (!memcmp(ck.id, gal_main_44e618.id, 4)) {
                gal_read_44e5d8(gal_name_45ce2d, 1, 32, f);
                gal_read_44e5d8(gal_45ce0d, 1, 32, f);
                gal_read_44e5d8(&gal_45ce9e, 1, 1, f);
                gal_read_44e5d8(&gal_loaded_45ce57, 1, 1, f);
                gal_read_44e5d8(&gal_speed_45ce99, 1, 1, f);
                gal_read_44e5d8(&gal_tempo_45ce9a, 1, 1, f);
                gal_read_44e5d8(&gal_45cea8, 1, 2, f);
                gal_read_44e5d8(&gal_45ceaa, 1, 2, f);
                gal_read_44e5d8(&gal_volume_45ce4f, 1, 1, f);
                gal_read_44e5d8(gal_pan_45ce59, 1, gal_loaded_45ce57, f);
                done = 1;
            }
            if (!memcmp(ck.id, gal_ordr_44e620.id, 4)) {
                gal_read_44e5d8(&gal_last_45ce4d, 1, 1, f);
                gal_read_44e5d8(gal_orders_45c8fc, 1, gal_last_45ce4d + 1, f);
                done = 1;
            }
            if (!memcmp(ck.id, gal_patt_44e628.id, 4)) {
                gal_read_44e5d8(&pat, 1, 1, f);
                gal_read_44e5d8(&patsize, 1, 4, f);
                gal_patterns_45c9fc[pat] = gal_malloc_44e5c8(patsize + 1);
                gal_read_44e5d8(gal_patterns_45c9fc[pat], 1, patsize + 1, f);
                done = 1;
            }
            if (!memcmp(ck.id, gal_note_44e630.id, 4)) {
                gal_read_44e5d8(&note, 1, 1, f);
                gal_read_44e5d8(&notesize, 1, 4, f);
                gal_patterns_45c9fc[note] = gal_malloc_44e5c8(notesize);
                gal_read_44e5d8(gal_patterns_45c9fc[note], 1, notesize, f);
                done = 1;
            }
            if (!memcmp(ck.id, gal_inst_44e638.id, 4)) {
                gal_read_44e5d8(&kind, 1, 1, f);
                gal_read_44e5d8(&ins, 1, 1, f);
                gal_insts_45c6fc[ins] = gal_malloc_44e5c8(0xe9);
                gal_insts_45c6fc[ins]->id[0] = 'I';
                gal_insts_45c6fc[ins]->id[1] = 'N';
                gal_insts_45c6fc[ins]->id[2] = 'S';
                gal_insts_45c6fc[ins]->id[3] = 'T';
                gal_insts_45c6fc[ins]->size = 0xe1;
                gal_insts_45c6fc[ins]->x08 = kind;
                gal_insts_45c6fc[ins]->number = ins;
                gal_read_44e5d8(gal_insts_45c6fc[ins]->name, 1, 0xe9 - 10, f);
                gal_insts_45c6fc[ins] = gal_realloc_44e5cc(gal_insts_45c6fc[ins], 0xe9 + gal_insts_45c6fc[ins]->nsamples * sizeof(Sample));
                for (j = 0; j < gal_insts_45c6fc[ins]->nsamples; j++) {
                    gal_insts_45c6fc[ins]->size += sizeof(Sample);
                    gal_read_44e5d8(&gal_insts_45c6fc[ins]->samples[j], 1, sizeof(Sample), f);
                    err = gal_read_sample(&gal_insts_45c6fc[ins]->samples[j], f);
                }
                done = 1;
            }
            if (!done)
                gal_seek_44e5d4(f, ck.size, SEEK_CUR);
            riff.size += -8 - ck.size;
        } else {
            err = 15;
        }
    }
    return err;
}
