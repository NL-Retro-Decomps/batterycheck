/* What is in the file: music from Scream Tracker 2 (.stm) */
#pragma pack(1)
typedef struct StmHeader {      /* Scream Tracker 2 */
    char name[20];
    char tracker[8];            /* 0x14 */
    char eof;
    unsigned char type;
    char version[2];
    unsigned char tempo;        /* 0x20 */
    unsigned char npatterns;
    unsigned char volume;       /* 0x22: 0 to 0x40 */
    char x23[13];
} StmHeader;

typedef struct StmSample {
    char name[12];
    char x0c;
    unsigned char disk;
    unsigned short segment;     /* 0x0e: where the data is, in 16 bytes */
    unsigned short length;
    unsigned short loop_start;
    unsigned short loop_end;    /* 0x14: 0xffff: no loop */
    unsigned char volume;
    char x17;
    unsigned short rate;        /* 0x18 */
    char x1a[6];
} StmSample;
#pragma pack()
