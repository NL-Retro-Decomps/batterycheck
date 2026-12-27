/* GALAXY: loading, freeing, and the functions the game can set */
#include "galaxy.h"

/* where the data comes from: 1 a FILE *, 2 memory, else what galaxy_435240 set */
#define SET_SOURCE(f, flags) \
    if (flags & 1) { \
        gal_seek_44e5d4 = gal_fseek; \
        gal_read_44e5d8 = gal_fread; \
        gal_write_44e5dc = gal_fwrite; \
        gal_tell_44e5e0 = gal_ftell; \
    } \
    if (flags & 2) { \
        gal_mem_4db180.start = f; \
        gal_mem_4db180.pos = f; \
        gal_seek_44e5d4 = gal_mem_seek; \
        gal_read_44e5d8 = gal_mem_read; \
        gal_write_44e5dc = gal_mem_write; \
        gal_tell_44e5e0 = gal_mem_tell; \
        f = &gal_mem_4db180; \
    }

/* 0x434c70: load music; the first 0x30 bytes tell the format */
int galaxy_434c70(void *f, int flags)
{
    char h[0x30];

    if (!f)
        return 16;
    if (gal_loaded_45ce57)
        return 1;
    galaxy_4386f3();
    SET_SOURCE(f, flags)
    gal_read_44e5d8(h, 1, 0x30, f);
    gal_seek_44e5d4(f, -0x30, SEEK_CUR);
    if (!memcmp(h, "MTM", 3))
        return gal_load_mtm_432370(f);
    if (!memcmp(h, "FAR\xfe", 4))
        return gal_load_far_431460(f);
    if (!memcmp(h, "IMPM", 4))
        return gal_load_it_42f0c0(f);
    if (!memcmp(h + 8, "AMFF", 4))
        return gal_load_amff_42e9e0(f);
    if (!memcmp(h + 0x2c, "SCRM", 4))
        return gal_load_s3m(f);
    if (!memcmp(h + 0x2c, "PTMF", 4))
        return gal_load_ptm(f);
    if (!memcmp(h, "MAS_UTrack_V00", 14))
        return gal_load_ult_434190(f);
    if (!memcmp(h, "Extended Module: ", 17))
        return gal_load_xm_430200(f);
    if (!memcmp(h, "if", 2) || !memcmp(h, "JN", 2))
        return gal_load_669_42e4b0(f);
    if (!memcmp(h + 20, "!Scream!", 8) || !memcmp(h + 20, "BMOD2STM", 8))
        return gal_load_stm_433c60(f);
    return gal_load_mod_431990(f);
}

/* 0x434ee0: load a sample. flags: as for music, and 8: do not read all of it, but play it from the file */
Sample *galaxy_434ee0(void *f, int flags)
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
            gal_read_44e5d8(h, 1, 0x50, f);
            gal_seek_44e5d4(f, -0x50, SEEK_CUR);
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
int galaxy_435050(Sample *s)
{
    int i;

    if (s && !memcmp(s->id, "SAMP", 4) && s->data) {
        GAL_ENTER();
        for (i = 0; i < 64; i++)
            if (gal_channels_45b2fc[i].sample == s)
                galaxy_438cfd(&gal_channels_45b2fc[i]);
        gal_free_44e5d0(s->data);
        s->data = NULL;
        gal_free_44e5d0(s);
        GAL_LEAVE();
        return 0;
    }
    return 16;
}

/* 0x435100: stop the music and free it */
int galaxy_435100(void)
{
    int i, j, err;

    err = galaxy_4387c2();
    if (!err) {
        GAL_ENTER();
        for (i = 0; i < 256; i++) {
            if (gal_patterns_45c9fc[i]) {
                gal_free_44e5d0(gal_patterns_45c9fc[i]);
                gal_patterns_45c9fc[i] = NULL;
            }
        }
        for (i = 0; i < 128; i++) {
            if (gal_insts_45c6fc[i] && !memcmp(gal_insts_45c6fc[i]->id, "INST", 4)) {
                for (j = 0; j < gal_insts_45c6fc[i]->nsamples; j++) {
                    if (gal_insts_45c6fc[i]->samples[j].data) {
                        gal_free_44e5d0(gal_insts_45c6fc[i]->samples[j].data);
                        gal_insts_45c6fc[i]->samples[j].data = NULL;
                    }
                }
                gal_free_44e5d0(gal_insts_45c6fc[i]);
                gal_insts_45c6fc[i] = NULL;
            }
        }
        GAL_LEAVE();
        gal_loaded_45ce57 = 0;
    }
    return err;
}

/* 0x4351f0: the functions for memory; NULL is the default */
int galaxy_4351f0(void *(*alloc)(unsigned int), void *(*re)(void *, unsigned int), void (*release)(void *))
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
int galaxy_435240(int (*rd)(void *, int, int, void *), int (*seek)(void *, int, int), int (*tell)(void *), int (*wr)(void *, int, int, void *))
{
    gal_read_44e5d8 = rd;
    if (!rd)
        gal_read_44e5d8 = gal_fread;
    gal_seek_44e5d4 = seek;
    if (!seek)
        gal_seek_44e5d4 = gal_fseek;
    gal_tell_44e5e0 = tell;
    if (!tell)
        gal_tell_44e5e0 = gal_ftell;
    gal_write_44e5dc = wr;
    if (!wr)
        gal_write_44e5dc = gal_fwrite;
    return 0;
}
