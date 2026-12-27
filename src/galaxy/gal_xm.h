/* What is in the file: music from FastTracker 2 (.xm) */
#pragma pack(1)
typedef struct XmHeader {       /* FastTracker 2 */
    char id[17];                /* Extended Module: */
    char name[20];              /* 0x11 */
    char eof;
    char tracker[20];
    unsigned short version;     /* 0x3a: 0x104 */
} XmHeader;

typedef struct XmSong {         /* after its size */
    unsigned short norders;
    unsigned short restart;
    unsigned short nchannels;   /* 0x04 */
    unsigned short npatterns;
    unsigned short ninstruments;
    unsigned short flags;       /* 0x0a: 1: periods in equal steps */
    unsigned short speed;
    unsigned short tempo;
    unsigned char orders[256];  /* 0x10 */
} XmSong;

typedef struct XmPattern {
    unsigned char packing;
    unsigned short nrows;
    unsigned short size;
    unsigned char notes[0xc000];
} XmPattern;

typedef struct XmEnvPoint {
    unsigned short time;
    unsigned short value;
} XmEnvPoint;

typedef struct XmInstrument {   /* after its size */
    char name[22];
    unsigned char type;
    unsigned short nsamples;    /* 0x17 */
    unsigned int sample_size;   /* 0x19: of XmSample */
    unsigned char map[96];      /* 0x1d */
    XmEnvPoint vol_env[12];     /* 0x7d */
    XmEnvPoint pan_env[12];     /* 0xad */
    unsigned char vol_points;   /* 0xdd */
    unsigned char pan_points;
    unsigned char vol_sustain;
    unsigned char vol_loop_start;
    unsigned char vol_loop_end;
    unsigned char pan_sustain;
    unsigned char pan_loop_start;
    unsigned char pan_loop_end;
    unsigned char vol_flags;    /* 0xe5 */
    unsigned char pan_flags;
    unsigned char vib_type;
    unsigned char vib_sweep;
    signed char vib_depth;
    signed char vib_rate;
    unsigned short fade;        /* 0xeb */
    short xed;
} XmInstrument;

typedef struct XmSample {
    unsigned int length;
    unsigned int loop_start;
    unsigned int loop_length;
    unsigned char volume;       /* 0x0c */
    signed char fine;
    unsigned char type;         /* 0x0e: 1 loop, 2 back and forth, 0x10 16 bits */
    unsigned char pan;
    signed char note;           /* 0x10: added to the note */
    char x11;
    char name[22];
} XmSample;
#pragma pack()
