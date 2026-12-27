/* GALAXY: samples from .wav files */
#include "galaxy.h"
#include "gal_wav.h"

/* 0x434a30: a sample from a .wav file
 * differs: 9 rows: the original shifts fmt.bits as 16 bits, not as 8.
 * Tried, none changes the load width (nearmiss.txt): no-var, mask-first, int/char bits, casts, decl order, flags. */
Sample *gal_load_wav(Sample *s, void *f)
{
    Sample *result = NULL;
    Chunk ck, riff;
    WavFormat fmt;
    WavSampler smpl;
    int done;
    unsigned short bits;

    gal_read_44e5d8(&riff, 1, 8, f);
    riff.size = (riff.size + 1) & ~1;
    gal_seek_44e5d4(f, 4, SEEK_CUR);
    riff.size -= 4;
    while (riff.size > 8) {
        done = 0;
        if (gal_read_44e5d8(&ck, 1, 8, f)) {
            if (!memcmp(ck.id, "fmt ", 4)) {
                gal_read_44e5d8(&fmt, 1, 0x10, f);
                gal_seek_44e5d4(f, ck.size - 0x10, SEEK_CUR);
                done = 1;
            }
            if (!memcmp(ck.id, "data", 4) && fmt.tag == 1) {
                s->pan = 0x20;
                s->volume = 0x40;
                s->length = ck.size / fmt.align * fmt.channels;
                s->loop_start = 0;
                s->loop_end = 0;
                s->rate = fmt.rate;
                bits = (fmt.bits >> 2) & 6;         /* 16 bits: SF_16BIT, 8 bits: SF_UNSIGNED */
                s->flags = (fmt.channels & 2) << 5 | bits;
                if (!gal_read_sample(s, f)) {
                    result = s;
                    done = 1;
                    if (s->flags2 & 1)
                        return s;
                }
            }
            if (!memcmp(ck.id, "smpl", 4)) {
                gal_read_44e5d8(&smpl, 1, 0x3c, f);
                gal_seek_44e5d4(f, ck.size - 0x3c, SEEK_CUR);
                if (smpl.loops) {
                    s->loop_start = smpl.loop.start;
                    s->length = smpl.loop.end;
                    s->loop_end = smpl.loop.end;
                    s->flags |= SF_LOOP | (smpl.loop.type & 1) << 4;
                }
                done = 1;
            }
            if (!done)
                gal_seek_44e5d4(f, ck.size, SEEK_CUR);
            if (ck.size & 1)
                gal_seek_44e5d4(f, 1, SEEK_CUR);
            riff.size += -8 - ((ck.size + 1) & ~1);
        }
    }
    return result;
}
