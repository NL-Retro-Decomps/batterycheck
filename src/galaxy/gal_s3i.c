/* GALAXY: samples from Scream Tracker 3 */
#include "galaxy.h"
#include "gal_s3m.h"

/* 0x433bd0: a sample from a Scream Tracker 3 instrument file */
Sample *gal_load_s3i(Sample *s, void *f)
{
    Sample *result = NULL;
    S3iHeader h;

    gal_read_44e5d8(&h, 1, 0x50, f);
    if (h.type == 1) {
        s->length = h.length;
        s->loop_start = h.loop_start;
        s->loop_end = h.loop_end;
        s->rate = h.rate;
        s->volume = h.volume;
        s->flags = SF_UNSIGNED | (h.flags & 4) | (h.flags & 1) << 3;
        if (!(h.flags & 2) && !gal_read_sample(s, f))
            result = s;
    }
    return result;
}
