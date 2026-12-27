/* What is in the file: music from PolyTracker (.ptm) */
#pragma pack(1)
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
