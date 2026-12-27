/* What is in the file: samples from .wav files */
#pragma pack(1)
typedef struct WavFormat {
    short tag;                  /* 1: PCM */
    unsigned short channels;
    unsigned int rate;
    unsigned int bytes;         /* in a second */
    unsigned short align;
    unsigned short bits;
} WavFormat;

typedef struct WavLoop {
    unsigned int id;
    unsigned int type;          /* 1: ping-pong */
    unsigned int start;
    unsigned int end;
    unsigned int fraction;
    unsigned int count;
} WavLoop;

typedef struct WavSampler {
    unsigned int maker;
    unsigned int product;
    unsigned int period;
    unsigned int note;
    unsigned int fraction;
    unsigned int smpte;
    unsigned int offset;
    unsigned int loops;
    unsigned int extra;
    WavLoop loop;
} WavSampler;
#pragma pack()
