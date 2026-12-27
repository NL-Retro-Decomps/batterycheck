/* What is in the file: music from Composer 669 (.669) */
#pragma pack(1)
typedef struct SongHeader669 {  /* Composer 669 */
    char id[2];                 /* if or JN */
    char name[108];
    unsigned char nsamples;     /* 0x6e */
    unsigned char npatterns;    /* 0x6f */
    unsigned char restart;
    unsigned char orders[128];  /* 0x71 */
    unsigned char tempos[128];  /* 0xf1: per pattern */
    unsigned char breaks[128];  /* 0x171: the last row of each pattern */
} SongHeader669;

typedef struct Sample669 {
    char name[13];
    unsigned int length;
    unsigned int loop_start;
    unsigned int loop_end;      /* 0xfffff: no loop */
} Sample669;
#pragma pack()
