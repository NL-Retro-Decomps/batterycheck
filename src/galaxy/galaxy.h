/* The GALAXY Music System 4.00b by Carlo Vogelsang: the part that was C. The mixer is assembler.
 *
 * Music and samples are read through function pointers, so the game can give its own files. Results: 0 is good, else a number (11 no memory,
 * 16 wrong argument). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 81 names that nothing uses. The compiler's choice of registers depends on how many names it has seen: with 80 to 83 more than the ones below
 * gal_far.c and gal_au.c both match, with fewer gal_far.c does not and with more gal_au.c does not. The original's header had about that many: probably the
 * functions for the game and their parameters. What they were called is not known. */
extern int
    gal_x01, gal_x02, gal_x03, gal_x04, gal_x05, gal_x06, gal_x07, gal_x08, gal_x09, gal_x10, gal_x11, gal_x12,
    gal_x13, gal_x14, gal_x15, gal_x16, gal_x17, gal_x18, gal_x19, gal_x20, gal_x21, gal_x22, gal_x23, gal_x24,
    gal_x25, gal_x26, gal_x27, gal_x28, gal_x29, gal_x30, gal_x31, gal_x32, gal_x33, gal_x34, gal_x35, gal_x36,
    gal_x37, gal_x38, gal_x39, gal_x40, gal_x41, gal_x42, gal_x43, gal_x44, gal_x45, gal_x46, gal_x47, gal_x48,
    gal_x49, gal_x50, gal_x51, gal_x52, gal_x53, gal_x54, gal_x55, gal_x56, gal_x57, gal_x58, gal_x59, gal_x60,
    gal_x61, gal_x62, gal_x63, gal_x64, gal_x65, gal_x66, gal_x67, gal_x68, gal_x69, gal_x70, gal_x71, gal_x72,
    gal_x73, gal_x74, gal_x75, gal_x76, gal_x77, gal_x78, gal_x79, gal_x80, gal_x81;

#pragma pack(1)
typedef struct Sample {
    char id[4];                 /* 0x00: SAMP */
    unsigned int size;          /* 0x04: 0x38, what follows in a file */
    char name[28];              /* 0x08 */
    unsigned char pan;          /* 0x24: 0 to 0x40, 0x20 is the middle */
    unsigned char volume;       /* 0x25: 0 to 0x40 */
    unsigned char flags;        /* 0x26: SF_ */
    unsigned char flags2;       /* 0x27: 1 not read whole, 0x80 already converted */
    unsigned int length;        /* 0x28: in samples */
    unsigned int loop_start;    /* 0x2c */
    unsigned int loop_end;      /* 0x30 */
    unsigned int rate;          /* 0x34 */
    char *data;                 /* 0x38 */
    int pad3c;
} Sample;

#define SF_DELTA 1              /* each value is the difference with the one before */
#define SF_UNSIGNED 2
#define SF_16BIT 4
#define SF_LOOP 8
#define SF_PINGPONG 0x10
#define SF_DELTA16 0x20         /* with SF_DELTA: differences of 16 bits */
#define SF_STEREO 0x40

typedef struct EnvPoint {
    unsigned short time;        /* in 1/16 of a tick */
    unsigned char value;
} EnvPoint;

typedef struct Instrument {
    char id[4];                 /* 0x00: INST */
    unsigned int size;          /* 0x04: what follows in a file */
    unsigned char x08;
    unsigned char number;       /* 0x09 */
    char name[28];              /* 0x0a */
    unsigned char nsamples;     /* 0x26 */
    unsigned char map[120];     /* 0x27: the sample for each note */
    unsigned char vib_type;     /* 0x9f */
    unsigned short vib_sweep;   /* 0xa0 */
    short vib_depth;
    short vib_rate;
    unsigned char env_flags;    /* 0xa6: in this and the next four: volume in the low half, pan in the high half */
    unsigned char env_last;     /* 0xa7: the last point */
    unsigned char env_sustain;
    unsigned char env_loop_start;
    unsigned char env_loop_end; /* 0xaa */
    EnvPoint vol_env[10];       /* 0xab */
    EnvPoint pan_env[10];       /* 0xc9 */
    unsigned short fade;        /* 0xe7 */
    Sample samples[1];          /* 0xe9 */
} Instrument;

typedef struct Channel {
    Sample *sample;             /* 0x00 */
    int start;                  /* 0x04: where the data starts */
    int loop_start;             /* 0x08: the part that repeats, to `end` */
    int end;                    /* 0x0c: where it ends */
    int pos;                    /* 0x10: now */
    short pos_frac;             /* 0x14 */
    unsigned short step_frac;   /* 0x16: rate / the rate of the output */
    unsigned char step;         /* 0x18 */
    unsigned char pan;          /* 0x19 */
    unsigned char volume;       /* 0x1a */
    unsigned char volume2;      /* 0x1b: set together with volume */
    short period;               /* 0x1c: as it sounds, with vibrato and the like */
    short period2;              /* 0x1e: of the note */
    unsigned int rate;          /* 0x20 */
    unsigned char flags;        /* 0x24: SF_, of the sample */
    unsigned char inst;         /* 0x25: number of the instrument; 0x80 none */
    unsigned char inst_sample;  /* 0x26 */
    unsigned char fx;           /* 0x27: effect */
    unsigned char param;        /* 0x28 */
    unsigned char vib_pos;      /* 0x29 */
    unsigned char vib_param;    /* 0x2a */
    unsigned char vib_wave;     /* 0x2b */
    unsigned char vib_keep;     /* 0x2c */
    unsigned char trem_pos;     /* 0x2d */
    unsigned char trem_param;   /* 0x2e */
    unsigned char trem_wave;    /* 0x2f */
    unsigned char trem_keep;    /* 0x30 */
    unsigned char slide_param;  /* 0x31 */
    short slide_to;             /* 0x32: period to slide to */
    unsigned char offset_param; /* 0x34: of effect 9 */
    unsigned char main_volume;  /* 0x35: half of the main volume that counts for it */
    unsigned char loop_row;     /* 0x36: effect E6 */
    unsigned char loop_count;   /* 0x37 */
    unsigned char note;         /* 0x38: 0x7f: let go */
    unsigned char playing;      /* 0x39 */
    char muted;                 /* 0x3a: negative: free for the game's own samples */
    unsigned char started;      /* 0x3b: only written */
    short vol_env;              /* 0x3c: volume from the envelope, * 256 */
    short vol_env_step;         /* 0x3e */
    short vol_env_time;         /* 0x40 */
    unsigned char vol_env_point;/* 0x42 */
    unsigned char pan_env_point;/* 0x43 */
    short pan_env_time;         /* 0x44 */
    short pan_env_step;         /* 0x46 */
    short pan_env;              /* 0x48: pan from the envelope, * 256 */
    short fade;                 /* 0x4a: goes down after the note is let go */
    int since;                  /* 0x4c: 0 music; a sample of the game: the tick it began, -1 not whole in memory, -2 not to be replaced */
} Channel;

typedef struct Card {           /* the sound output */
    unsigned char driver;       /* 12 DirectSound, 13 waveOut, 14 none */
    unsigned char flags;        /* CF_ */
    short pad02;
    int pad04;
    unsigned int memory;        /* on the card */
} Card;

#define CF_STEREO 1
#define CF_16BIT 2

/* A pattern in memory: the number of the last row, then the rows. A row is notes and a 0; a note is a byte with the channel and
 * NOTE_, then the effect and its parameter, the instrument and the note, the volume, each only if its bit is there. */
#define NOTE_EFFECT 0x80
#define NOTE_NOTE 0x40
#define NOTE_VOLUME 0x20

typedef struct MemFile {
    char *start;
    char *pos;
} MemFile;
/* what stands in the files of others */
typedef struct Chunk {
    char id[4];
    unsigned int size;
} Chunk;

typedef struct Riff {
    char id[4];
    unsigned int size;
    char type[4];
} Riff;

#pragma pack()

/* the variables, in the order of their addresses */
extern void *(*gal_malloc_44e5c8)(unsigned int);
extern void *(*gal_realloc_44e5cc)(void *, unsigned int);
extern void (*gal_free_44e5d0)(void *);
extern int (*gal_seek_44e5d4)(void *, int, int);
extern int (*gal_read_44e5d8)(void *, int, int, void *);
extern int (*gal_write_44e5dc)(void *, int, int, void *);
extern int (*gal_tell_44e5e0)(void *);
extern Chunk gal_aiff_44e5e8[2];
extern Chunk gal_amff_44e5f8[2];
extern Chunk gal_asff_44e608[2];
extern Chunk gal_main_44e618;
extern Chunk gal_ordr_44e620;
extern Chunk gal_patt_44e628;
extern Chunk gal_note_44e630;
extern Chunk gal_inst_44e638;
extern Chunk gal_samp_44e640;
extern Chunk gal_wave_44e648[2];
extern Chunk gal_fmt_44e658;
extern Chunk gal_data_44e660;
extern char *gal_mix_4dacac;            /* one second of sound */
extern char *gal_banner_44e7c4;
extern char *gal_driver_44e7c8;
extern unsigned char gal_started_44f2cd;
extern int gal_44f2ce;
extern int gal_44f2d2;
extern unsigned short gal_cpu_44f2d8;   /* what cpu_id and fpu_id found */
extern unsigned char gal_cpu_44f2da;    /* 4: 486, 5: Pentium, ... */
extern unsigned char gal_fpu_44f2db;
extern unsigned char gal_cpu_44f2dc;
extern unsigned char gal_cpu_44f2dd;
extern char gal_cpu_44f2de[2];
extern int gal_cpu_44f2e0;
extern int gal_cpu_44f2e4;
extern int gal_cpu_44f2e8;
extern int gal_cpu_44f2f0;
extern unsigned int gal_ahead_45b2b8;   /* place in the mix buffer: mixed up to */
extern unsigned int gal_played_45b2bc;  /* played up to */
extern int gal_busy_45b2c4;             /* the timer does nothing while this is not 0 */
extern Card gal_card_45b2d0;
extern int gal_45b2dc;
extern void *gal_45b2e0;
extern int gal_45b2ec;
extern short gal_45b2f0;
extern int gal_45b2f2;
extern short gal_45b2f6;
extern unsigned char gal_45b2f8;
extern Channel gal_channels_45b2fc[64];
extern Instrument *gal_insts_45c6fc[128];
extern unsigned char gal_orders_45c8fc[256];
extern unsigned int gal_offsets_4dad80[256];     /* gal_stm.c, gal_it.c: where each sample is */
extern void *gal_patterns_45c9fc[256];
extern void *gal_45cdfc;
extern unsigned short gal_45ce00;
extern unsigned char gal_45ce04;
extern unsigned char gal_45ce05;
extern unsigned char gal_45ce06;
extern unsigned char gal_45ce07;
extern unsigned char gal_45ce08;
extern unsigned char gal_45ce09;
extern unsigned char gal_45ce0a;
extern unsigned char gal_45ce0b;
extern unsigned char gal_45ce0c;
extern char gal_45ce0d[32];             /* in an AMFF file after the name: the author? */
extern char gal_name_45ce2d[32];        /* of the music */
extern unsigned char gal_last_45ce4d;   /* the number of the last order */
extern unsigned char gal_45ce4e;
extern unsigned char gal_volume_45ce4f; /* of the music */
extern unsigned char gal_45ce50;        /* the change to volume 45ce51 */
extern unsigned char gal_45ce51;
extern unsigned char gal_volume_45ce52; /* of the samples */
extern unsigned char gal_45ce53;        /* the change to volume 45ce54 */
extern unsigned char gal_45ce54;
extern unsigned char gal_45ce55;
extern unsigned char gal_45ce56;
extern unsigned char gal_loaded_45ce57; /* number of channels of the music, 0 without music */
extern unsigned char gal_sfx_45ce58;    /* number of channels for samples */
extern unsigned char gal_pan_45ce59[64];
extern unsigned char gal_speed_45ce99;  /* ticks in a row */
extern unsigned char gal_tempo_45ce9a;
extern unsigned char gal_on_45ce9b;     /* the output runs */
extern unsigned char gal_45ce9c;
extern unsigned char gal_45ce9d;
extern unsigned char gal_45ce9e;
extern unsigned char gal_45ce9f;
extern unsigned int gal_rate_45cea0;    /* of the output */
extern unsigned short gal_45cea4;
extern unsigned short gal_45cea6;
extern unsigned short gal_45cea8;                /* the lowest period */
extern unsigned short gal_45ceaa;                /* the highest */
extern int gal_45ceac;
extern short gal_45ceb0;
extern short gal_45ceb2;
extern int gal_45ceb4;
extern void *gal_p_45ceb8;
extern void *gal_h_45cebc;
extern void *gal_p_45cec0;
extern void *gal_h_45cec4;
extern void *gal_p_45cec8;
extern void *gal_h_45cecc;
extern void *gal_p_45ced0;
extern void *gal_h_45ced4;
extern int gal_45ced8;
extern int gal_45cedc;
extern int gal_45cee0;
extern short gal_45cee4;
extern unsigned char gal_45cee6;
extern unsigned char gal_45cee7;
extern void *gal_callback_45cef4;
extern MemFile gal_mem_4db180;

/* the assembler: the mixer and the player */
extern void galaxy_437e7f(char *, unsigned int);
extern void galaxy_437eea(char *, unsigned int);
extern int galaxy_4383a0(int);
extern int galaxy_43843d(void);
extern int galaxy_4385a3(void *, int, int);
extern int galaxy_43861d(void);
extern int galaxy_438642(void);
extern int galaxy_4386f3(void);
extern int galaxy_4387c2(void);
extern int galaxy_438a5c(int, Sample *, int, int, int, int);    /* play a sample */
extern int galaxy_438c7d(Channel *, int, int, int);     /* rate, volume, pan; -1 leaves it */
extern int galaxy_438cfd(Channel *);                    /* stop it */
extern int galaxy_438d27(int, int);
extern int galaxy_438d52(int, int);
extern int galaxy_438da1(int, int);
extern int galaxy_438df0(void *);
extern int galaxy_438e14(Channel *, int);               /* mute it */
extern int galaxy_438e4f(char **, char **);
extern int galaxy_438e83(int);
extern int cpu_id(void);
extern int fpu_id(void);
extern void memcpy_fpu(void *, void *, int);

/* the loaders, one for each kind of music */
extern int gal_load_669(void *);
extern int gal_load_amff(void *);
extern int gal_load_it(void *);
extern int gal_load_xm(void *);
extern int gal_load_far(void *);
extern int gal_load_mod(void *);
extern int gal_load_mtm(void *);
extern int gal_load_ptm(void *);
extern int gal_load_s3m(void *);
extern int gal_load_stm(void *);
extern int gal_load_ult(void *);

/* gal_file.c, gal_sample.c */
extern void *gal_malloc(unsigned int);
extern void *gal_realloc(void *, unsigned int);
extern void gal_free(void *);
extern int gal_fseek(void *, int, int), gal_fread(void *, int, int, void *), gal_fwrite(void *, int, int, void *), gal_ftell(void *);
extern int gal_mem_seek(MemFile *, int, int), gal_mem_read(void *, int, int, MemFile *), gal_mem_write(void *, int, int, MemFile *);
extern int gal_mem_tell(MemFile *);
extern int gal_read_sample(Sample *, void *);
extern Sample *gal_load_asff(Sample *, void *), *gal_load_au(Sample *, void *), *gal_load_s3i(Sample *, void *), *gal_load_wav(Sample *, void *);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* keeps the timer out: it does nothing while the counter is not 0 */
#define GAL_ENTER() \
    gal_busy_45b2c4++; \
    while (*(volatile int *)&gal_busy_45b2c4 > 1) \
        ;
#define GAL_LEAVE() gal_busy_45b2c4--
