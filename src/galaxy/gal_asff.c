/* GALAXY: samples in GALAXY's own format */
#include "galaxy.h"

/* 0x42ee60: a sample from GALAXY's own file */
Sample *gal_load_asff(Sample *s, void *f)
{
    Sample *result = NULL;
    Chunk ck;
    Riff riff;
    unsigned char done;

    gal_read_44e5d8(&riff, 1, 12, f);
    riff.size -= 4;
    while (riff.size && !result) {
        if (gal_read_44e5d8(&ck, 1, 8, f) == 8) {
            done = 0;
            if (!memcmp(ck.id, gal_samp_44e640.id, 4)) {
                gal_read_44e5d8(s->name, 1, 0x38, f);
                if (!gal_read_sample(s, f)) {
                    result = s;
                    done = 1;
                }
            }
            if (!done)
                gal_seek_44e5d4(f, ck.size, SEEK_CUR);
            riff.size += -8 - ck.size;
        }
    }
    return result;
}
