/* GALAXY: sample data */
#include "galaxy.h"

/* 0x42e190: read the data of a sample and convert it to what the mixer wants: signed, no differences, left and right apart, and
 * the loop repeated for at least 31 samples after the end */
int gal_read_sample(Sample *s, void *f)
{
    unsigned int extra = 31, width = 1, n, i;
    unsigned char back = 0;
    short last = 0;
    char *p;

    if (s->flags2 & 1) {
        s->flags |= SF_LOOP;
        s->loop_start = 0;
        s->length = s->loop_end = 0x10000;
        if (s->flags & SF_STEREO)
            extra = 0x801f;
    }
    if (s->flags & SF_16BIT)
        width = 2;
    if (!(s->flags & SF_LOOP))
        s->flags &= ~(SF_LOOP | SF_PINGPONG);
    if (s->volume > 0x40)
        s->volume = 0x40;
    if (s->loop_end > s->length)
        s->loop_end = s->length;
    if (s->loop_end == s->loop_start)
        s->flags &= ~(SF_LOOP | SF_PINGPONG);
    n = s->loop_end - s->loop_start;
    if (s->flags & SF_PINGPONG)
        extra += n;
    if (s->length) {
        s->data = gal_malloc_44e5c8((s->length + extra) * width);
        if (!s->data)
            return 11;
        gal_read_44e5d8(s->data, width, s->length, f);
        if (s->flags & (SF_STEREO | SF_UNSIGNED | SF_DELTA)) {
            if ((s->flags & SF_STEREO) && !(s->flags2 & 0x80)) {
                char *t = gal_malloc_44e5c8(s->length * width);

                memcpy(t, s->data, s->length * width);
                for (i = 0; i < s->length / 2; i++) {
                    if (s->flags & SF_16BIT) {
                        ((short *)s->data)[i] = ((short *)t)[i * 2];
                        ((short *)s->data)[s->length / 2 + i] = ((short *)t)[i * 2 + 1];
                    } else {
                        s->data[i] = t[i * 2];
                        s->data[s->length / 2 + i] = t[i * 2 + 1];
                    }
                }
                gal_free_44e5d0(t);
            }
            for (i = 0; i < s->length; i++) {
                if (s->flags & SF_DELTA) {
                    if (s->flags & SF_16BIT) {
                        if (s->flags & SF_DELTA16) {
                            last += ((short *)s->data)[i];
                            ((short *)s->data)[i] = last;
                        } else {
                            last += s->data[i * 2];
                            s->data[i * 2] = (char)last;
                            last += s->data[i * 2 + 1];
                            s->data[i * 2 + 1] = (char)last;
                        }
                    } else {
                        last += s->data[i];
                        s->data[i] = (char)last;
                    }
                }
                if (s->flags & SF_UNSIGNED) {
                    if (s->flags & SF_16BIT)
                        ((unsigned short *)s->data)[i] += 0x8000;
                    else
                        s->data[i] += (char)0x80;
                }
            }
            if (!(s->flags2 & 1)) {
                s->flags &= ~(SF_UNSIGNED | SF_DELTA);
                s->flags2 |= 0x80;
            }
        }
        if (s->flags & SF_LOOP) {
            s->length = s->loop_end;
            n = s->loop_end - s->loop_start;
            p = s->data + s->loop_end * width;
            while (extra) {
                if (n > extra)
                    n = extra;
                back ^= s->flags & SF_PINGPONG;
                if (back) {
                    for (i = s->loop_end; i > s->loop_end - n; i--) {
                        if (s->flags & SF_16BIT) {
                            *(short *)p = ((short *)s->data)[i];
                            p += 2;
                        } else {
                            *p++ = s->data[i];
                        }
                    }
                } else {
                    for (i = s->loop_start; i < s->loop_start + n; i++) {
                        if (s->flags & SF_16BIT) {
                            *(short *)p = ((short *)s->data)[i];
                            p += 2;
                        } else {
                            *p++ = s->data[i];
                        }
                    }
                }
                extra -= n;
            }
        } else {
            memset(s->data + s->length * width, 0, extra * width);
        }
        s->id[0] = 'S';
        s->id[1] = 'A';
        s->id[2] = 'M';
        s->id[3] = 'P';
        s->size = 0x38;
    }
    return 0;
}
