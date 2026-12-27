/* What is in the file: music from Farandole Composer (.far) */
#pragma pack(1)
typedef struct FarHeader {      /* Farandole Composer */
    char id[4];                 /* FAR and 0xfe */
    char name[40];              /* 0x04 */
    char eof[3];
    unsigned short size;        /* 0x2f: of all headers */
    unsigned char version;
    unsigned char on[16];       /* 0x32: which channels play */
    char x42[9];
    unsigned char tempo;        /* 0x4b */
    unsigned char pan[16];      /* 0x4c */
    char x5c[4];
    unsigned short text;        /* 0x60: the length of the text that follows */
} FarHeader;

typedef struct FarOrders {
    unsigned char orders[256];
    unsigned char npatterns;    /* 0x100 */
    unsigned char norders;
    unsigned char restart;
    unsigned short sizes[256];  /* 0x103: of the patterns, 0: not there */
} FarOrders;

typedef struct FarSample {
    char name[32];
    unsigned int length;        /* 0x20 */
    unsigned char tune;
    unsigned char volume;
    unsigned int loop_start;    /* 0x26 */
    unsigned int loop_end;
    unsigned char type;         /* 0x2e: 1: 16 bits */
    unsigned char loop;         /* 0x2f: 8: loop */
} FarSample;
#pragma pack()
