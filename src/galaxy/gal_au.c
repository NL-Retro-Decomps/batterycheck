/* GALAXY: samples from Sun and NeXT .au files */
#include "galaxy.h"
#include "gal_au.h"

#define SWAP32(x) ((((x) & 0xff00) | ((x) << 16)) << 8 | (((x) & 0xff0000) | ((x) >> 16)) >> 8)

/* 0x42ef40: a sample from a Sun/NeXT .au file */
Sample *gal_load_au(Sample *s, void *f)
{
    Sample *result = NULL;
    AuHeader h;

    gal_read_44e5d8(&h, 1, 0x18, f);
    h.offset = SWAP32(h.offset);
    h.size = SWAP32(h.size);
    h.coding = SWAP32(h.coding);
    h.rate = SWAP32(h.rate);
    h.channels = SWAP32(h.channels);
    gal_seek_44e5d4(f, h.offset - 0x18, SEEK_CUR);
    if (h.channels < 3 && h.coding < 4) {
        s->pan = 0x20;
        s->volume = 0x40;
        s->length = h.size;
        s->loop_start = 0;
        s->loop_end = 0;
        s->rate = h.rate;
        switch (h.coding) {
        case 1:
            s->flags = 0x84;
            break;
        case 2:
            s->flags = 0;
            break;
        case 3:
            s->flags = SF_16BIT;
            break;
        }
        s->flags |= (h.channels & 2) << 5;
        if (!gal_read_sample(s, f))
            result = s;
    }
    return result;
}
