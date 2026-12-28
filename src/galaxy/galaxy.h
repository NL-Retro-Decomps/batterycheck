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
extern int (*gal_seek)(void *, int, int);
extern int (*gal_read)(void *, unsigned int, unsigned int, void *);
extern int (*gal_write)(void *, int, int, void *);
extern int (*gal_tell)(void *);
extern Chunk gal_aiff[2];
extern Chunk gal_amff[2];
extern Chunk gal_asff[2];
extern Chunk gal_main;
extern Chunk gal_ordr;
extern Chunk gal_patt;
extern Chunk gal_note;
extern Chunk gal_inst;
extern Chunk gal_samp;
extern Chunk gal_wave[2];
extern Chunk gal_fmt;
extern Chunk gal_data;
extern char *gal_mix_4dacac;            /* one second of sound */
extern char *gal_banner;
extern char *gal_driver;
extern unsigned char gal_started;
extern int gal_44f2ce;
extern int gal_44f2d2;
extern unsigned short gal_cpu_44f2d8;   /* what cpu_id and fpu_id found */
extern unsigned char gal_cpu_44f2da;    /* 4: 486, 5: Pentium, ... */
extern unsigned char gal_fpu;
extern unsigned char gal_cpu_44f2dc;
extern unsigned char gal_cpu_44f2dd;
extern char gal_cpu_44f2de[2];
extern int gal_cpu_44f2e0;
extern int gal_cpu_44f2e4;
extern int gal_cpu_44f2e8;
extern int gal_cpu_44f2f0;
extern unsigned int gal_ahead;   /* place in the mix buffer: mixed up to */
extern unsigned int gal_played;  /* played up to */
extern int gal_busy;             /* the timer does nothing while this is not 0 */
extern Card gal_card;
extern int gal_45b2dc;
extern void *gal_45b2e0;
extern int gal_45b2ec;
extern short gal_45b2f0;
extern int gal_45b2f2;
extern short gal_45b2f6;
extern unsigned char gal_45b2f8;
extern Channel gal_channels[64];
extern Instrument *gal_insts[128];
extern unsigned char gal_orders[256];
extern unsigned int gal_offsets[256];     /* gal_stm.c, gal_it.c: where each sample is */
extern void *gal_patterns[256];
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
extern char gal_name[32];        /* of the music */
extern unsigned char gal_last;   /* the number of the last order */
extern unsigned char gal_45ce4e;
extern unsigned char gal_volume_45ce4f; /* of the music */
extern unsigned char gal_45ce50;        /* the change to volume 45ce51 */
extern unsigned char gal_45ce51;
extern unsigned char gal_volume_45ce52; /* of the samples */
extern unsigned char gal_45ce53;        /* the change to volume 45ce54 */
extern unsigned char gal_45ce54;
extern unsigned char gal_45ce55;
extern unsigned char gal_45ce56;
extern unsigned char gal_loaded; /* number of channels of the music, 0 without music */
extern unsigned char gal_sfx;    /* number of channels for samples */
extern unsigned char gal_pan[64];
extern unsigned char gal_speed;  /* ticks in a row */
extern unsigned char gal_tempo;
extern unsigned char gal_on;     /* the output runs */
extern unsigned char gal_45ce9c;
extern unsigned char gal_45ce9d;
extern unsigned char gal_45ce9e;
extern unsigned char gal_45ce9f;
extern unsigned int gal_rate;    /* of the output */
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
extern void *gal_callback;
extern MemFile gal_mem;

/* the assembler: the mixer and the player */
extern void galaxy_mix_music(char *, unsigned int);
extern void galaxy_mix_samples(char *, unsigned int);
extern int galaxy_set_rate(int);
extern int galaxy_reset(void);
extern int galaxy_output_prepare(void *, int, int);
extern int galaxy_output_stopped(void);
extern int galaxy_music_start(void);
extern int galaxy_music_reset(void);
extern int galaxy_music_stop(void);
extern int galaxy_sample_play(int, Sample *, int, int, int, int);    /* play a sample */
extern int galaxy_sample_change(Channel *, int, int, int);     /* rate, volume, pan; -1 leaves it */
extern int galaxy_channel_stop(Channel *);                    /* stop it */
extern int galaxy_main_volume(int, int);
extern int galaxy_music_volume(int, int);
extern int galaxy_sample_volume(int, int);
extern int galaxy_set_callback(void *);
extern int galaxy_set_silent(Channel *, int);               /* mute it */
extern int galaxy_version(char **, char **);
extern int galaxy_sample_channels(int);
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
    gal_busy++; \
    while (*(volatile int *)&gal_busy > 1) \
        ;
#define GAL_LEAVE() gal_busy--
