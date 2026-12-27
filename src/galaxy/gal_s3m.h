/* What is in the file: music from Scream Tracker 3 (.s3m) */
#pragma pack(1)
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
#pragma pack()
