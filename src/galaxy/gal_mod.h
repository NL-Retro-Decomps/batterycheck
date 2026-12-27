/* What is in the file: music from ProTracker and its relatives (.mod) */
#pragma pack(1)
typedef struct ModSample {      /* ProTracker; two bytes for each number, the high one first, in 2 samples */
    char name[22];
    unsigned char length[2];    /* 0x16 */
    unsigned char tune;         /* 0x18: -8 to 7 in four bits */
    unsigned char volume;
    unsigned char loop_start[2];        /* 0x1a */
    unsigned char loop_length[2];
} ModSample;

typedef struct ModOrders {
    unsigned char norders;
    unsigned char restart;
    unsigned char orders[128];
    char id[4];                 /* 0x82: M.K. and others, it gives the number of channels */
} ModOrders;
#pragma pack()
