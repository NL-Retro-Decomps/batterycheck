/* GALAXY: the variables that have a value from the start */
#include "galaxy.h"

void *(*gal_malloc_44e5c8)(unsigned int) = gal_malloc;
void *(*gal_realloc_44e5cc)(void *, unsigned int) = gal_realloc;
void (*gal_free_44e5d0)(void *) = gal_free;
int (*gal_seek)(void *, int, int) = gal_fseek;
int (*gal_read)(void *, int, int, void *) = gal_fread;
int (*gal_write)(void *, int, int, void *) = gal_fwrite;
int (*gal_tell)(void *) = gal_ftell;

/* The heads of the blocks in the files. Not all are used: they are probably for writing too, which the game does not have. */
Chunk gal_aiff[2] = { { "RIFF", 0 }, { "AIFF", 0 } };
Chunk gal_amff[2] = { { "RIFF", 0 }, { "AMFF", 0 } };
Chunk gal_asff[2] = { { "RIFF", 0 }, { "ASFF", 0 } };
Chunk gal_main = { "MAIN", 0 };
Chunk gal_ordr = { "ORDR", 0 };
Chunk gal_patt = { "PATT", 0 };
Chunk gal_note = { "NOTE", 0 };
Chunk gal_inst = { "INST", 0 };
Chunk gal_samp = { "SAMP", 0 };
Chunk gal_wave[2] = { { "RIFF", 0 }, { "WAVE", 0 } };
Chunk gal_fmt = { "fmt ", 16 };
Chunk gal_data = { "data", 0 };

int gal_ms = 40;         /* gal_out.c: how far to mix ahead, in milliseconds */
