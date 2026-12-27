/* What is in the file: music from UltraTracker (.ult) */
#pragma pack(1)
typedef struct UltHeader {      /* UltraTracker */
    char id[14];                /* MAS_UTrack_V00 */
    unsigned char version;      /* 0x0e: 1 to 4, as a character */
    char name[32];
    unsigned char text;         /* 0x2f: lines of 32 characters that follow */
} UltHeader;

typedef struct UltSample {
    char name[32];
    char file[12];
    unsigned int loop_start;    /* 0x2c */
    unsigned int loop_end;
    unsigned int start;         /* 0x34: in the memory of a Gravis Ultrasound */
    unsigned int end;
    unsigned char volume;       /* 0x3c */
    unsigned char type;         /* 4 16 bits, 8 loop, 0x10 back and forth */
    short tune;
    unsigned short rate;        /* 0x40: only in version 4 */
} UltSample;

typedef struct UltOrders {
    unsigned char orders[256];
    unsigned char last_channel; /* 0x100 */
    unsigned char last_pattern;
    unsigned char pan[32];      /* 0x102: only from version 3 on */
} UltOrders;

typedef struct UltTrack {       /* where the notes of a channel in a pattern are */
    int pos;
    int size;
} UltTrack;
#pragma pack()
