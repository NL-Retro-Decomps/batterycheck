/* What is in the file: samples from Sun and NeXT .au files */
#pragma pack(1)
typedef struct AuHeader {       /* the high byte first */
    char id[4];                 /* .snd */
    unsigned int offset;
    unsigned int size;
    unsigned int coding;
    unsigned int rate;
    unsigned int channels;
} AuHeader;
#pragma pack()
