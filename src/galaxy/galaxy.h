/* The GALAXY Music System 4.00b by Carlo Vogelsang: the part that was C. The mixer is assembler.
 *
 * Music and samples are read through function pointers, so the game can give its own files. Results: 0 is good, else a number (11 no memory,
 * 16 wrong argument). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

typedef struct Instrument {
    char id[4];                 /* 0x00: INST */
    unsigned int size;          /* 0x04: what follows in a file */
    unsigned char x08;
    unsigned char number;       /* 0x09 */
    char name[28];              /* 0x0a */
    unsigned char nsamples;     /* 0x26 */
    unsigned char map[120];     /* 0x27: the sample for each note */
    char x9f[0xe9 - 0x9f];
    Sample samples[1];          /* 0xe9 */
} Instrument;

typedef struct Channel {        /* xNN: not known yet; the assembler uses it */
    Sample *sample;             /* 0x00 */
    int x04;
    int x08;
    int x0c;
    int x10;
    short x14;
    unsigned short step_frac;   /* 0x16: rate / the rate of the output */
    unsigned char step;         /* 0x18 */
    unsigned char pan;          /* 0x19 */
    unsigned char volume;       /* 0x1a */
    unsigned char volume2;      /* 0x1b: set together with volume */
    short x1c;
    short x1e;
    unsigned int rate;          /* 0x20 */
    unsigned char x24;
    unsigned char x25;
    unsigned char x26;
    unsigned char x27;
    unsigned char x28;
    unsigned char x29;
    unsigned char x2a;
    unsigned char x2b;
    unsigned char x2c;
    unsigned char x2d;
    unsigned char x2e;
    unsigned char x2f;
    unsigned char x30;
    unsigned char x31;
    short x32;
    unsigned char x34;
    unsigned char x35;
    unsigned char x36;
    unsigned char x37;
    unsigned char x38;
    unsigned char playing;      /* 0x39 */
    char muted;                 /* 0x3a: negative: free for the game's own samples */
    unsigned char x3b;
    short x3c;
    short x3e;
    short x40;
    unsigned char x42;
    unsigned char x43;
    short x44;
    short x46;
    short x48;
    short x4a;
    int x4c;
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

typedef struct WavFormat {
    short tag;                  /* 1: PCM */
    unsigned short channels;
    unsigned int rate;
    unsigned int bytes;         /* in a second */
    unsigned short align;
    unsigned short bits;
} WavFormat;

typedef struct WavLoop {
    unsigned int id;
    unsigned int type;          /* 1: ping-pong */
    unsigned int start;
    unsigned int end;
    unsigned int fraction;
    unsigned int count;
} WavLoop;

typedef struct WavSampler {
    unsigned int maker;
    unsigned int product;
    unsigned int period;
    unsigned int note;
    unsigned int fraction;
    unsigned int smpte;
    unsigned int offset;
    unsigned int loops;
    unsigned int extra;
    WavLoop loop;
} WavSampler;

typedef struct AuHeader {       /* the high byte first */
    char id[4];                 /* .snd */
    unsigned int offset;
    unsigned int size;
    unsigned int coding;
    unsigned int rate;
    unsigned int channels;
} AuHeader;

typedef struct S3iHeader {
    unsigned char type;         /* 1: a sample */
    char dos_name[12];
    char x0d;
    unsigned short segment;     /* 0x0e: where the data is, in 16 bytes */
    unsigned int length;
    unsigned int loop_start;
    unsigned int loop_end;
    unsigned char volume;
    unsigned char x1d;
    unsigned char packed;
    unsigned char flags;        /* 1 loop, 2 stereo, 4 16 bits */
    unsigned int rate;
    char pad24[12];
    char name[28];
    char id[4];                 /* SCRS */
} S3iHeader;

typedef struct S3mHeader {      /* Scream Tracker 3 */
    char name[28];
    char x1c;
    unsigned char type;         /* 0x1d: 16 */
    short x1e;
    unsigned short norders;     /* 0x20 */
    unsigned short nsamples;    /* 0x22 */
    unsigned short npatterns;   /* 0x24 */
    unsigned short flags;       /* 0x26: 0x10: the periods of the Amiga */
    unsigned short tracker;
    unsigned short version;     /* 0x2a: 2: unsigned samples */
    char id[4];                 /* 0x2c: SCRM */
    unsigned char volume;       /* 0x30 */
    unsigned char speed;
    unsigned char tempo;
    unsigned char master;       /* 0x33: 0x80: stereo */
    unsigned char clicks;
    unsigned char panning;      /* 0x35: 0xfc: the file has pan positions */
    char x36[8];
    unsigned short special;
    unsigned char channels[32]; /* 0x40: 0 to 7 left, 8 to 15 right, 255 the end */
} S3mHeader;

typedef struct PtmHeader {      /* PolyTracker */
    char name[28];
    char x1c;
    unsigned short version;     /* 0x1d: 0x203 */
    char x1f;
    unsigned short norders;     /* 0x20 */
    unsigned short nsamples;    /* 0x22 */
    unsigned short npatterns;   /* 0x24 */
    unsigned short nchannels;   /* 0x26 */
    unsigned short flags;
    short x2a;
    char id[4];                 /* 0x2c: PTMF */
    char x30[16];
    unsigned char pan[32];      /* 0x40 */
    unsigned char orders[256];  /* 0x60 */
    unsigned short patterns[128];       /* 0x160: where they are, in 16 bytes */
} PtmHeader;

typedef struct PtmSample {
    unsigned char type;         /* 1 a sample, 4 loop, 8 ping-pong, 0x10 16 bits */
    char dos_name[12];
    unsigned char volume;       /* 0x0d */
    unsigned short rate;        /* 0x0e */
    unsigned short segment;
    unsigned int offset;        /* 0x12: in the file */
    unsigned int length;        /* 0x16: in bytes */
    unsigned int loop_start;    /* 0x1a */
    unsigned int loop_end;      /* 0x1e */
    char x22[14];
    char name[28];              /* 0x30 */
    char id[4];                 /* 0x4c: PTMS */
} PtmSample;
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
extern int galaxy_438a5c(void);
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
extern int gal_load_669_42e4b0(void *);
extern int gal_load_amff_42e9e0(void *);
extern int gal_load_it_42f0c0(void *);
extern int gal_load_xm_430200(void *);
extern int gal_load_far_431460(void *);
extern int gal_load_mod_431990(void *);
extern int gal_load_mtm_432370(void *);
extern int gal_load_ptm(void *);
extern int gal_load_s3m(void *);
extern int gal_load_stm_433c60(void *);
extern int gal_load_ult_434190(void *);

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
