/* What is in the file: music from MultiTracker (.mtm) */
#pragma pack(1)
typedef struct MtmHeader {      /* MultiTracker */
    char id[3];                 /* MTM */
    unsigned char version;
    char name[20];              /* 0x04 */
    unsigned short ntracks;     /* 0x18 */
    unsigned char last_pattern; /* 0x1a */
    unsigned char last_order;
    unsigned short comment;     /* 0x1c: its length */
    unsigned char nsamples;     /* 0x1e */
    unsigned char attributes;
    unsigned char nrows;        /* 0x20 */
    unsigned char nchannels;
    unsigned char pan[32];      /* 0x22 */
} MtmHeader;

typedef struct MtmSample {
    char name[22];
    unsigned int length;        /* 0x16 */
    unsigned int loop_start;
    unsigned int loop_end;
    unsigned char tune;         /* 0x22: -8 to 7 in four bits */
    unsigned char volume;
    unsigned char attributes;   /* 0x24: 1: 16 bits */
} MtmSample;
#pragma pack()
