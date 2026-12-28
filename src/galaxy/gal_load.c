/* GALAXY: loading, freeing, and the functions the game can set */
#include "galaxy.h"

/* where the data comes from: 1 a FILE *, 2 memory, else what galaxy_set_files set */
#define SET_SOURCE(f, flags) \
    if (flags & 1) { \
        gal_seek = gal_fseek; \
        gal_read = gal_fread; \
        gal_write = gal_fwrite; \
        gal_tell = gal_ftell; \
    } \
    if (flags & 2) { \
        gal_mem.start = f; \
        gal_mem.pos = f; \
        gal_seek = gal_mem_seek; \
        gal_read = gal_mem_read; \
        gal_write = gal_mem_write; \
        gal_tell = gal_mem_tell; \
        f = &gal_mem; \
    }

/* 0x434c70: load music; the first 0x30 bytes tell the format */
int galaxy_music_load(void *f, int flags)
{
    char h[0x30];

    if (!f)
        return 16;
    if (gal_loaded)
        return 1;
    galaxy_music_reset();
    SET_SOURCE(f, flags)
    gal_read(h, 1, 0x30, f);
    gal_seek(f, -0x30, SEEK_CUR);
    if (!memcmp(h, "MTM", 3))
        return gal_load_mtm(f);
    if (!memcmp(h, "FAR\xfe", 4))
        return gal_load_far(f);
    if (!memcmp(h, "IMPM", 4))
        return gal_load_it(f);
    if (!memcmp(h + 8, "AMFF", 4))
        return gal_load_amff(f);
    if (!memcmp(h + 0x2c, "SCRM", 4))
        return gal_load_s3m(f);
    if (!memcmp(h + 0x2c, "PTMF", 4))
        return gal_load_ptm(f);
    if (!memcmp(h, "MAS_UTrack_V00", 14))
        return gal_load_ult(f);
    if (!memcmp(h, "Extended Module: ", 17))
        return gal_load_xm(f);
    if (!memcmp(h, "if", 2) || !memcmp(h, "JN", 2))
        return gal_load_669(f);
    if (!memcmp(h + 20, "!Scream!", 8) || !memcmp(h + 20, "BMOD2STM", 8))
        return gal_load_stm(f);
    return gal_load_mod(f);
}

/* 0x434ee0: load a sample. flags: as for music, and 8: do not read all of it, but play it from the file */
Sample *galaxy_sample_load(void *f, int flags)
{
    char h[0x50];
    Sample *s;

    if (f) {
        SET_SOURCE(f, flags)
        s = gal_malloc_44e5c8(sizeof(Sample));
        if (s) {
            memset(s, 0, sizeof(Sample));
            if (flags & 8)
                s->flags2 = 1;
            gal_read(h, 1, 0x50, f);
            gal_seek(f, -0x50, SEEK_CUR);
            if (!memcmp(h + 8, "ASFF", 4))
                return gal_load_asff(s, f);
            if (!memcmp(h, ".snd", 4))
                return gal_load_au(s, f);
            if (!memcmp(h + 8, "WAVE", 4))
                return gal_load_wav(s, f);
            if (!memcmp(h + 0x4c, "SCRS", 4))
                return gal_load_s3i(s, f);
        }
    }
    return NULL;
}

/* 0x435050: free a sample, after stopping the channels that play it */
int galaxy_sample_free(Sample *s)
{
    int i;

    if (s && !memcmp(s->id, "SAMP", 4) && s->data) {
        GAL_ENTER();
        for (i = 0; i < 64; i++)
            if (gal_channels[i].sample == s)
                galaxy_channel_stop(&gal_channels[i]);
        gal_free_44e5d0(s->data);
        s->data = NULL;
        gal_free_44e5d0(s);
        GAL_LEAVE();
        return 0;
    }
    return 16;
}

/* 0x435100: stop the music and free it */
int galaxy_music_free(void)
{
    int i, j, err;

    err = galaxy_music_stop();
    if (!err) {
        GAL_ENTER();
        for (i = 0; i < 256; i++) {
            if (gal_patterns[i]) {
                gal_free_44e5d0(gal_patterns[i]);
                gal_patterns[i] = NULL;
            }
        }
        for (i = 0; i < 128; i++) {
            if (gal_insts[i] && !memcmp(gal_insts[i]->id, "INST", 4)) {
                for (j = 0; j < gal_insts[i]->nsamples; j++) {
                    if (gal_insts[i]->samples[j].data) {
                        gal_free_44e5d0(gal_insts[i]->samples[j].data);
                        gal_insts[i]->samples[j].data = NULL;
                    }
                }
                gal_free_44e5d0(gal_insts[i]);
                gal_insts[i] = NULL;
            }
        }
        GAL_LEAVE();
        gal_loaded = 0;
    }
    return err;
}

/* 0x4351f0: the functions for memory; NULL is the default */
int galaxy_set_memory(void *(*alloc)(unsigned int), void *(*re)(void *, unsigned int), void (*release)(void *))
{
    gal_malloc_44e5c8 = alloc;
    if (!alloc)
        gal_malloc_44e5c8 = gal_malloc;
    gal_realloc_44e5cc = re;
    if (!re)
        gal_realloc_44e5cc = gal_realloc;
    gal_free_44e5d0 = release;
    if (!release)
        gal_free_44e5d0 = gal_free;
    return 0;
}

/* 0x435240: the functions for files; NULL is the default */
int galaxy_set_files(int (*rd)(void *, int, int, void *), int (*seek)(void *, int, int), int (*tell)(void *), int (*wr)(void *, int, int, void *))
{
    gal_read = rd;
    if (!rd)
        gal_read = gal_fread;
    gal_seek = seek;
    if (!seek)
        gal_seek = gal_fseek;
    gal_tell = tell;
    if (!tell)
        gal_tell = gal_ftell;
    gal_write = wr;
    if (!wr)
        gal_write = gal_fwrite;
    return 0;
}
