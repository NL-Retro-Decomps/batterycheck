/* What is in the file: music from Impulse Tracker (.it) */
#pragma pack(1)
typedef struct ItHeader {       /* Impulse Tracker */
    char id[4];                 /* IMPM */
    char name[26];
    unsigned char beat;
    unsigned char bar;
    unsigned short norders;     /* 0x20 */
    unsigned short ninstruments;
    unsigned short nsamples;
    unsigned short npatterns;
    unsigned short made_with;   /* 0x28 */
    unsigned short made_for;
    unsigned short flags;       /* 0x2c: 4 with instruments, 8 periods in equal steps */
    unsigned short special;
    unsigned char volume;       /* 0x30 */
    unsigned char mix_volume;
    unsigned char speed;
    unsigned char tempo;
    unsigned char separation;
    unsigned char wheel;
    unsigned short text_size;
    unsigned int text;
    int x3c;
    unsigned char pan[64];      /* 0x40 */
    unsigned char volumes[64];
} ItHeader;

typedef struct ItEnvPoint {
    unsigned char value;
    unsigned short time;
} ItEnvPoint;

typedef struct ItEnvelope {
    unsigned char flags;        /* 1 on, 2 loop, 4 sustain */
    unsigned char npoints;
    unsigned char loop_start;
    unsigned char loop_end;
    unsigned char sustain_start;
    unsigned char sustain_end;
    ItEnvPoint points[25];
    char x51;
} ItEnvelope;

typedef struct ItMap {
    unsigned char note;
    unsigned char sample;       /* 0: none */
} ItMap;

typedef struct ItInstrument {
    char id[4];                 /* IMPI */
    char file[13];
    unsigned char new_note;     /* 0x11: what happens to the old note */
    unsigned char dup_check;
    unsigned char dup_action;
    unsigned short fade;        /* 0x14 */
    signed char pitch_pan;      /* 0x16 */
    unsigned char pitch_pan_centre;
    unsigned char global_volume;
    unsigned char pan;
    unsigned char random_volume;        /* 0x1a */
    unsigned char random_pan;
    unsigned short made_with;
    unsigned char nsamples;     /* 0x1e */
    char x1f;
    char name[26];              /* 0x20 */
    unsigned char midi_in[2];
    unsigned char midi_channel; /* 0x3c */
    unsigned char midi_program;
    unsigned short midi_bank;
    ItMap map[120];             /* 0x40 */
    ItEnvelope vol_env;         /* 0x130 */
    ItEnvelope pan_env;         /* 0x182 */
    ItEnvelope pitch_env;       /* 0x1d4 */
} ItInstrument;

typedef struct ItSample {
    char id[4];                 /* IMPS */
    char file[13];
    unsigned char global_volume;
    unsigned char flags;        /* 0x12: 2 16 bits, 0x10 loop, 0x40 back and forth */
    unsigned char volume;
    char name[26];              /* 0x14 */
    unsigned char convert;      /* 0x2e: 1 signed */
    unsigned char pan;          /* 0x2f: 0x80 use it */
    unsigned int length;        /* 0x30 */
    unsigned int loop_start;
    unsigned int loop_end;
    unsigned int rate;          /* 0x3c */
    unsigned int sustain_start;
    unsigned int sustain_end;
    unsigned int pos;           /* 0x48 */
    unsigned char vib_speed;
    unsigned char vib_depth;
    unsigned char vib_rate;
    unsigned char vib_type;
} ItSample;

typedef struct ItPattern {
    unsigned short size;
    unsigned short nrows;
    int x04;
    unsigned char notes[0xe000];
} ItPattern;
#pragma pack()
