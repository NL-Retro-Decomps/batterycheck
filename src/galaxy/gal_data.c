/* GALAXY: the variables that have a value from the start */
#include "galaxy.h"

void *(*gal_malloc_44e5c8)(unsigned int) = gal_malloc;
void *(*gal_realloc_44e5cc)(void *, unsigned int) = gal_realloc;
void (*gal_free_44e5d0)(void *) = gal_free;
int (*gal_seek_44e5d4)(void *, int, int) = gal_fseek;
int (*gal_read_44e5d8)(void *, int, int, void *) = gal_fread;
int (*gal_write_44e5dc)(void *, int, int, void *) = gal_fwrite;
int (*gal_tell_44e5e0)(void *) = gal_ftell;

/* The heads of the blocks in the files. Not all are used: they are probably for writing too, which the game does not have. */
Chunk gal_aiff_44e5e8[2] = { { "RIFF", 0 }, { "AIFF", 0 } };
Chunk gal_amff_44e5f8[2] = { { "RIFF", 0 }, { "AMFF", 0 } };
Chunk gal_asff_44e608[2] = { { "RIFF", 0 }, { "ASFF", 0 } };
Chunk gal_main_44e618 = { "MAIN", 0 };
Chunk gal_ordr_44e620 = { "ORDR", 0 };
Chunk gal_patt_44e628 = { "PATT", 0 };
Chunk gal_note_44e630 = { "NOTE", 0 };
Chunk gal_inst_44e638 = { "INST", 0 };
Chunk gal_samp_44e640 = { "SAMP", 0 };
Chunk gal_wave_44e648[2] = { { "RIFF", 0 }, { "WAVE", 0 } };
Chunk gal_fmt_44e658 = { "fmt ", 16 };
Chunk gal_data_44e660 = { "data", 0 };

int gal_ms_44e758 = 40;         /* gal_out.c: how far to mix ahead, in milliseconds */
