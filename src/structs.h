/* structs.h: the structures of the game, and what it includes of Windows and C. */
#ifndef STRUCTS_H
#define STRUCTS_H

#include <windows.h>
#include <mmsystem.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "battery.h"

typedef struct Player {                 /* 0x1e0 bytes */
    char pad_000[4];
    int start_x;                        /* 0x004: set to x by a checkpoint (obj_checkpoint) */
    int start_y;                        /* 0x008 */
    int x;                              /* 0x00c: 16.16 pixels */
    int y;                              /* 0x010 */
    int xspeed;                         /* 0x014 */
    int yspeed;                         /* 0x018 */
    int accel;                      /* 0x01c */
    int accel_y;                      /* 0x020 */
    char pad_024[0x28 - 0x24];
    int frame;                          /* 0x028 */
    char pad_02c[0x34 - 0x2c];
    unsigned short anim;                /* 0x034: index into anims */
    char pad_036[0x3c - 0x36];
    char anim_frame;                     /* 0x03c: obj_stamper raises it towards counter / 100 */
    char pad_03d;
    char health;                     /* 0x03e: 5 at reset */
    char pad_03f[0x41 - 0x3f];
    unsigned char state;            /* 0x041: 0x3a and 0x3b tested by obj_suction_tube */
    char pad_042[0x45 - 0x42];
    char direction;                     /* 0x045: 1 at reset */
    char pad_046;
    unsigned char prev_state;            /* 0x047: state before the last change */
    int side_hit_ticks;                      /* 0x048: at least 60 after hitting the side of a platform */
    char pad_04c[4];
    int side_object;                      /* 0x050: the platform whose side the player touches */
    char pad_054[4];
    int state_wanted;                      /* 0x058: animation asked for (player_anim_set) */
    int resting;                      /* 0x05c */
    int energy;                         /* 0x060: 7000 is full; obj_charging_gate refills it */
    int energy_prev;                    /* 0x064: energy at the last tick (player_input_anim) */
    char pad_068[0x70 - 0x68];
    int fly_cheat;                      /* 0x070 */
    char pad_074[0x7c - 0x74];
    int look_y;                      /* 0x07c: the camera looks so many pixels up or down (0x401000) */
    char pad_080[0xa0 - 0x80];
    int field_0a0;                      /* 0x0a0 */
    char pad_0a4[0xac - 0xa4];
    int free_above;                      /* 0x0ac: free above (player_move) */
    int free_below;                      /* 0x0b0: free below */
    int free_left;                      /* 0x0b4: free to the left */
    int free_right;                      /* 0x0b8: free to the right */
    int at_ledge;                      /* 0x0bc */
    int field_0c0;                      /* 0x0c0: 0 after events_init */
    int field_0c4;                      /* 0x0c4 */
    char pad_0c8[0xd0 - 0xc8];
    int field_0d0;                      /* 0x0d0 */
    int idle_ticks;                      /* 0x0d4 */
    int idle_state;                      /* 0x0d8 */
    char pad_0dc[0xe4 - 0xdc];
    int anim_sound_channel;                      /* 0x0e4: sound channel of an animation's looped noise */
    int fall_sound_channel;                      /* 0x0e8: sound channel of the falling noise */
    int fall_ticks;                      /* 0x0ec: ticks spent falling fast */
    char pad_0f0[0xf8 - 0xf0];
    int anim_period;                      /* 0x0f8: ticks per animation frame */
    int anim_ticks;                      /* 0x0fc */
    int anim_once;                      /* 0x100 */
    int anim_done;                      /* 0x104 */
    int launch_ticks;                      /* 0x108 */
    int in_tube;                      /* 0x10c */
    char pad_110[0x118 - 0x110];
    int lives;                          /* 0x118: 5 at reset; below 0 the game is over (0x409e30) */
    int hurt_ticks;                      /* 0x11c */
    int jezus_ticks;                      /* 0x120: 21000 after cheat hhjezus; nothing reads it */
    int blink_ticks;                      /* 0x124 */
    int pad_128;
    unsigned int hud_tick;             /* 0x12c: fade_tick at the last HUD drawing (0x40beb0) */
    int score;                          /* 0x130 */
    int pad_134;
    int in_water;                       /* 0x138: the water object the player is in */
    int near_water;                     /* 0x13c: the water object the player is at */
    int full_batteries;                 /* 0x140: 15 at reset */
    int super_batteries;                /* 0x144 */
    int empty_batteries;                /* 0x148: handed in at obj_freddy, Freddy */
    int head_object;                      /* 0x14c: the platform the player hit from below */
    int crushed_by;                      /* 0x150: an object index (compared with n by obj_stamper) */
    int grabbed_by;                      /* 0x154 */
    int station;                        /* 0x158: the obj_charging_gate last used */
    int belt_jump_ticks;                      /* 0x15c */
    int standing_on;                    /* 0x160: object the player stands on (obj_float) */
    int platform_kind;                      /* 0x164 */
    int pad_168;
    int stand_dx;                      /* 0x16c: x from the platform stood on (0x40b6b0) */
    int stand_dy;                      /* 0x170: minus the platform height, 16.16 (0x40b6b0) */
    int belt_speed;                      /* 0x174: a conveyor belt sets its speed << 16 here (obj_conveyor) */
    int platform_vy;                      /* 0x178 */
    int shake_ticks;                      /* 0x17c */
    int shake_x;                      /* 0x180 */
    int shake_y;                      /* 0x184 */
    int view_x;                         /* 0x188: camera, 16.16 (obj_rain) */
    int view_y;                         /* 0x18c */
    int prev_view_x;                      /* 0x190 */
    int prev_view_y;                      /* 0x194 */
    int look_ahead_x;                      /* 0x198 */
    int look_ahead_y;                      /* 0x19c */
    int view_snap;                      /* 0x1a0: 1 at reset */
    int field_1a4;                      /* 0x1a4 */
    int left_limit;                      /* 0x1a8 */
    int view_left_limit;                      /* 0x1ac */
    int vp_x;                           /* 0x1b0 */
    int vp_y;                           /* 0x1b4 */
    int vp_x0;                          /* 0x1b8 */
    int vp_y0;                          /* 0x1bc */
    int field_1c0;                      /* 0x1c0: under 70 the level is drawn (0x401650) */
    int view_pan_ticks;                      /* 0x1c4 */
    int view_pan_dx;                      /* 0x1c8 */
    int view_pan_dy;                      /* 0x1cc */
    signed char xdir : 4;               /* 0x1d0: the input of player_input_poll: -1 left, 1 right */
    signed char ydir : 4;               /* -1 up, 1 down */
    unsigned char in_bit0 : 1;          /* 0x1d1 */
    unsigned char fire : 1;
    unsigned char enter : 1;
    unsigned char jump : 1;
    unsigned char in_bits4 : 4;
    char pad_1d2[0x1d4 - 0x1d2];
    int cheats_used;                    /* 0x1d4 */
    int levels_finished;                      /* 0x1d8: levels finished (player_move) */
    int smoke_cheat;                      /* 0x1dc */
} Player;

typedef struct MemBlock {               /* header before each block of the heap */
    struct MemBlock *next;              /* 0x00 */
    struct MemBlock *prev;              /* 0x04 */
    unsigned int size;                  /* 0x08 */
    char tag;                           /* 0x0c: 0 = free */
    char pad_0d[3];
} MemBlock;

typedef struct File {                   /* 0x110 bytes */
    int magic;                          /* 0x000: 'FHND' */
    unsigned char mode;                 /* 0x004: 0 = read, 1 = write */
    char flag_05;                       /* 0x005: suppress fatal error */
    char flag_06;                       /* 0x006: error occurred */
    char path[0x105];                   /* 0x007..0x10b */
    HANDLE handle;                      /* 0x10c */
} File;

typedef struct SoundCallback {
    void (*fn)(struct SoundCallback *);  /* 0x00 */
    int arg1;                           /* 0x04 */
    int arg2;                           /* 0x08 */
} SoundCallback;

typedef struct SoundObject {
    int field_00;
    int field_04;
    SoundCallback cb;                   /* 0x08 */
} SoundObject;

typedef struct Sample {
    char pad_00[0x39];
    char playing;                       /* 0x39 */
} Sample;

typedef struct ListNode {               /* only the link fields are known */
    char pad_00[0x3c];
    struct ListNode *prev;              /* 0x3c */
    struct ListNode *next;              /* 0x40 */
} ListNode;

typedef struct SoundChannel {           /* 32 of them at 0x452858 */
    int sample;                         /* 0x00 */
    char pad_04[0x14 - 4];
    int active;                         /* 0x14 */
    char pad_18[0x20 - 0x18];
} SoundChannel;

typedef struct VideoMode {              /* 0x38 bytes */
    int field_00;
    unsigned int width;                 /* 0x04 */
    unsigned int height;                /* 0x08 */
    unsigned char bpp;                  /* 0x0c */
    unsigned char has_masks;            /* 0x0d */
    char pad_0e[0x1c - 0xe];
    unsigned char driver;               /* 0x1c: 1 or 2 */
    char pad_1d[0x38 - 0x1d];
} VideoMode;

typedef struct Frame {                  /* 0x18 bytes, at 0x481f80 */
    unsigned short width;               /* 0x0: passed as a width by obj_float */
    unsigned short height;              /* 0x2 (obj_battery_holder) */
    short pad_04;
    short ground_y;                     /* 0x6 */
    short pad_08;
    short hotspot_y;                     /* 0xa */
    int pad_0c;
    void *data;                         /* 0x10 */
    int pad_14;
} Frame;

typedef struct Slot {                   /* 0x20 bytes, 512 of them at 0x4c1420 */
    int x;                              /* 0x00 */
    int y;                              /* 0x04 */
    int vx;                             /* 0x08 */
    int vy;                             /* 0x0c */
    int pad_10;
    unsigned char used;                          /* 0x14 */
    unsigned char field_15;                      /* 0x15 */
    unsigned char draws;                      /* 0x16 */
    unsigned char field_17;                      /* 0x17 */
    unsigned char field_18;                      /* 0x18 */
    unsigned char field_19;                      /* 0x19 */
    char pad_1a[0x20 - 0x1a];
} Slot;

typedef struct GameLevel {              /* 0x4d82e0: the level being played (one struct: 0x40af90's stores after the copy of its name) */
    int field_00;                       /* 0x00: 0x2000 at level load (0x407670) */
    int snd_far_y;                      /* 0x04: sounds below this y play at frequency 5000 */
    int snd_far;                        /* 0x08 */
    int map_w;                          /* 0x0c: event map size in tiles */
    int map_h;                          /* 0x10 */
    int px_w;                           /* 0x14: size in pixels - 1 */
    int px_h;                           /* 0x18 */
    int fx_w;                           /* 0x1c: the same in 16.16 */
    int fx_h;                           /* 0x20 */
    int won;                            /* 0x24: the end of the level was reached (0x40af90) */
    int won_ticks;                      /* 0x28: counts up from then */
    char pad_2c[0x34 - 0x2c];
    int field_34;                       /* 0x34: 0 at level load */
    int field_38;                       /* 0x38 */
    int snd_steal;                      /* 0x3c: let sounds take channels in state 9 and up */
    int field_40;                       /* 0x40: 2 when a level is given (0x4091c0) */
    char pad_44[4];
    int split_vert;                     /* 0x48: 2 players side by side */
    int field_4c;                       /* 0x4c: level info byte 9 */
    int field_50;                       /* 0x50: level info byte 10 */
    int field_54;                       /* 0x54 */
    int field_58;                       /* 0x58: 1 at level load */
    char pad_5c[4];
    char name[0x40];                    /* 0x60: file name */
    int music_playing;                  /* 0xa0 */
    int in_level;                       /* 0xa4 */
    int skip_frame;                     /* 0xa8 */
} GameLevel;

typedef struct VideoCfg {               /* 0x20 bytes */
    int field_00;
    int field_04;
    int field_08;
    int field_0c;
    int scale_mode;
    void *fn_14;
    void *fn_18;
    void *fn_1c;
} VideoCfg;

typedef struct Entry34 {                /* 0x34 bytes */
    char name[0x24];                    /* 0x00 */
    int offset;                         /* 0x24 */
    int field_28;                       /* 0x28: CRC-32 of the unpacked data, not checked */
    int comp_size;                      /* 0x2c */
    int uncomp_size;                    /* 0x30 */
} Entry34;

typedef struct SurfaceWrap {            /* 0x44 bytes */
    unsigned char mem_type;             /* 0x00 */
    char pad_01[3];
    int width;                          /* 0x04 */
    int height;                         /* 0x08 */
    unsigned char bpp;                  /* 0x0c */
    char pad_0d[3];
    unsigned int r_mask;                /* 0x10 */
    unsigned int g_mask;                /* 0x14 */
    unsigned int b_mask;                /* 0x18 */
    void *pixels;                       /* 0x1c: locked surface pointer */
    int pitch;                          /* 0x20: locked surface pitch */
    void *ddsurf;                       /* 0x24: IDirectDrawSurface * or software pixels */
    int sw_pitch;                       /* 0x28: software surface pitch */
    int kind;                           /* 0x2c: 5 = DirectDraw */
    int pad_30;
    void *extra_buf;                    /* 0x34 */
    int pad_38;
    struct SurfaceWrap *prev;           /* 0x3c */
    struct SurfaceWrap *next;           /* 0x40 */
} SurfaceWrap;

typedef struct DdBltFx {                /* 0x64 bytes (DDBLTFX) */
    int dwSize;
    char pad_04[0x40 - 4];
    int field_40;                       /* 0x40 */
    int field_44;                       /* 0x44 */
    char pad_48[0x64 - 0x48];
} DdBltFx;

typedef struct BltArgs {                /* 0x18 bytes */
    SurfaceWrap *dst;                   /* 0x00 */
    RECT *dst_rect;                     /* 0x04 */
    SurfaceWrap *src;                   /* 0x08 */
    RECT *src_rect;                     /* 0x0c */
    int field_10;                       /* 0x10 */
    int field_14;                       /* 0x14 */
} BltArgs;

typedef struct DdErrorEntry {           /* 8 bytes, 96 entries at 0x44cdb8 */
    int code;
    const char *msg;
} DdErrorEntry;

typedef struct Pool454970 {             /* 0x184 bytes */
    int count;                          /* 0x000 */
    int free_size[32];                  /* 0x004 */
    int total_size[32];                 /* 0x084 */
    void *ptr[32];                      /* 0x104 */
} Pool454970;

typedef struct SoundChanFull {          /* 0x20 bytes, 32 of them at 0x452850 */
    int field_00;                       /* 0x00 */
    int field_04;                       /* 0x04 */
    int sample;                         /* 0x08 */
    int field_0c;                       /* 0x0c */
    int field_10;                       /* 0x10 */
    int volume;                         /* 0x14 */
    int field_18;                       /* 0x18 */
    int active;                         /* 0x1c */
} SoundChanFull;

typedef struct VideoMode38 {            /* 0x38 bytes */
    int field_00;                       /* 0x00 */
    int width;                          /* 0x04 */
    int height;                         /* 0x08 */
    unsigned char bpp;                  /* 0x0c */
    unsigned char has_masks;            /* 0x0d */
    char pad_0e[2];
    unsigned int r_mask;                /* 0x10 */
    unsigned int g_mask;                /* 0x14 */
    unsigned int b_mask;                /* 0x18 */
    unsigned char kind;                 /* 0x1c */
    unsigned char flag_1d;              /* 0x1d */
    unsigned char flag_1e;              /* 0x1e */
    unsigned char flag_1f;              /* 0x1f */
    char pad_20[0x38 - 0x20];
} VideoMode38;

typedef struct DdSurfaceDesc {          /* 0x6c bytes (DDSURFACEDESC) */
    unsigned int dwSize;                /* 0x00 */
    unsigned int dwFlags;               /* 0x04 */
    unsigned int dwHeight;              /* 0x08 */
    unsigned int dwWidth;               /* 0x0c */
    unsigned int lPitch;                /* 0x10 */
    unsigned int dwBackBufferCount;     /* 0x14 */
    char pad_18[0x24 - 0x18];
    void *lpSurface;                    /* 0x24 */
    char pad_28[0x48 - 0x28];
    unsigned int pf_dwSize;             /* 0x48 */
    unsigned int pf_dwFlags;            /* 0x4c */
    unsigned int pf_dwFourCC;           /* 0x50 */
    unsigned int pf_dwRGBBitCount;      /* 0x54 */
    unsigned int pf_dwRBitMask;         /* 0x58 */
    unsigned int pf_dwGBitMask;         /* 0x5c */
    unsigned int pf_dwBBitMask;         /* 0x60 */
    unsigned int pf_dwRGBAlphaBitMask;  /* 0x64 */
    unsigned int ddsCaps;               /* 0x68 */
} DdSurfaceDesc;

typedef struct ScaleEntry {             /* 8 bytes at 0x453660 */
    unsigned int dim;                   /* 0x00: MAKELONG(w, h) */
    unsigned int scale;                 /* 0x04: MAKELONG(sx, sy) */
} ScaleEntry;

typedef struct NetNode {
    int pad_00;                         /* 0x00 */
    struct NetNode *next;               /* 0x04 */
    int pad_08;                         /* 0x08 */
    unsigned char state;                /* 0x0c */
    char pad_0d[0x1c - 0x0d];
    void (*cb)(struct NetNode *);       /* 0x1c */
} NetNode;

typedef struct DdCaps {                 /* 0x16c bytes (DDCAPS) */
    unsigned int dwSize;                /* 0x00 */
    unsigned int dwCaps;                /* 0x04 */
    unsigned int dwCaps2;               /* 0x08 */
    unsigned int pad[0x5b - 3];
} DdCaps;

typedef struct AnimsInfo {              /* at 0x446408 */
    char name[12];                      /* 0x00: "Anims.j2a" */
    unsigned int size;                  /* 0x0c: 0x446414 */
    unsigned int crc;                   /* 0x10: 0x446418 */
} AnimsInfo;

typedef struct AnimsHdr {
    char magic[8];                      /* 0x00 */
    unsigned int hdr_size;              /* 0x08 */
    unsigned short version;             /* 0x0c */
    unsigned char field_0e;             /* 0x0e */
    unsigned char field_0f;             /* 0x0f */
    unsigned int file_len;              /* 0x10 */
    unsigned int crc;                   /* 0x14 */
    unsigned int field_18;              /* 0x18 */
} AnimsHdr;

typedef struct StartPos {
    int x;
    int y;
} StartPos;

typedef struct PlibHdr {                /* 0x1c bytes, at 0x452288 */
    char magic[8];                      /* 0x00 */
    unsigned int version;               /* 0x08: 0x100 */
    unsigned int file_len;              /* 0x0c */
    unsigned int crc;                   /* 0x10 */
    unsigned int dir_comp;              /* 0x14 */
    unsigned int dir_uncomp;            /* 0x18 */
} PlibHdr;

typedef struct TileCache1c {            /* 0x1c bytes */
    int field_00;                       /* 0x00 */
    int field_04;                       /* 0x04 */
    unsigned int timestamp;             /* 0x08 */
    int field_0c;                       /* 0x0c */
    int slot_a;                         /* 0x10 */
    int slot_b;                         /* 0x14 */
    unsigned char flag_18;              /* 0x18 */
    unsigned char pad[3];
} TileCache1c;

typedef struct TileFree8 {              /* 8 bytes */
    int slot_a;                         /* 0x00 */
    int slot_b;                         /* 0x04 */
} TileFree8;

typedef struct CacheState1c {           /* 0x1c bytes, at 0x4527e8 */
    TileFree8 *free_slots;              /* 0x00: 0x4527e8 */
    void **surfaces;                    /* 0x04: 0x4527ec */
    int surf_count;                     /* 0x08: 0x4527f0 */
    int free_count;                     /* 0x0c: 0x4527f4 */
    int total;                          /* 0x10: 0x4527f8 */
    int count;                          /* 0x14: 0x4527fc */
    TileCache1c *tbl;                   /* 0x18: 0x452800 */
} CacheState1c;

typedef struct SurfDescInit {           /* 0x1c bytes */
    unsigned char mem_type;             /* 0x00 */
    char pad_01[3];
    int width;                          /* 0x04 */
    int height;                         /* 0x08 */
    unsigned char bpp;                  /* 0x0c */
    unsigned char flags;                /* 0x0d */
    char pad_0e[2];
    unsigned int r_mask;                /* 0x10 */
    unsigned int g_mask;                /* 0x14 */
    unsigned int b_mask;                /* 0x18 */
} SurfDescInit;

typedef struct PcxHdr {                 /* 128 bytes */
    unsigned char manuf;                /* 0x00 */
    unsigned char version;              /* 0x01 */
    unsigned char encoding;             /* 0x02 */
    unsigned char bpp;                  /* 0x03 */
    unsigned short xmin;                /* 0x04 */
    unsigned short ymin;                /* 0x06 */
    unsigned short xmax;                /* 0x08 */
    unsigned short ymax;                /* 0x0a */
    unsigned short hdpi;                /* 0x0c */
    unsigned short vdpi;                /* 0x0e */
    unsigned char ega_pal[48];          /* 0x10 */
    unsigned char reserved;             /* 0x40 */
    unsigned char planes;               /* 0x41 */
    unsigned short bytes_per_line;      /* 0x42 */
    unsigned char pad[128 - 0x44];
} PcxHdr;

typedef struct TitleState {             /* 0x28 bytes (e.g. 0x4533d0, 0x4533f8, 0x453a28) */
    int field_00;                       /* 0x00 */
    int field_04;                       /* 0x04 */
    int pad_08[3];                      /* 0x08..0x13 */
    int width;                          /* 0x14 */
    char active_flag;                   /* 0x18 */
    char field_19;                      /* 0x19 */
    char pad_1a[0x28 - 0x1a];           /* 0x1a..0x27 */
} TitleState;

typedef struct JoyState {               /* 20 bytes, array at 0x453018 */
    int x;                              /* 0x00 */
    int y;                              /* 0x04 */
    int buttons;                        /* 0x08 */
    int r;                              /* 0x0c */
    int z;                              /* 0x10 */
} JoyState;

typedef struct DdSurfDesc108 {          /* 0x6c bytes */
    unsigned int dwSize;                /* 0x00 */
    unsigned int dwFlags;               /* 0x04 */
    unsigned int dwHeight;              /* 0x08 */
    unsigned int dwWidth;               /* 0x0c */
    unsigned int lPitch;                /* 0x10 */
    unsigned int dwBackBufferCount;     /* 0x14 */
    unsigned int pad_18[12];            /* 0x18..0x47 */
    unsigned int ddpf_size;             /* 0x48 */
    unsigned int ddpf_flags;            /* 0x4c */
    unsigned int ddpf_fourcc;           /* 0x50 */
    unsigned int ddpf_bpp;              /* 0x54 */
    unsigned int ddpf_r;                /* 0x58 */
    unsigned int ddpf_g;                /* 0x5c */
    unsigned int ddpf_b;                /* 0x60 */
    unsigned int ddpf_a;                /* 0x64 */
    unsigned int ddsCaps;               /* 0x68 */
} DdSurfDesc108;

/* CONFIRMED (docs/research/input.md): only these four are used; nothing reads the bits of Enter (bindings 10, 11) and Shift (14, 15) */
typedef struct PlayerInput2 {
    signed char xdir : 4;
    signed char ydir : 4;
    unsigned char pad0 : 1;
    unsigned char fire : 1;
    unsigned char enter : 1;
    unsigned char jump : 1;
    unsigned char shift : 1;
    unsigned char pad5 : 1;
    unsigned char pad6 : 2;
} PlayerInput2;

typedef struct PixelFmt10 {             /* 0x10 bytes */
    unsigned char bpp;
    unsigned char flags;
    char pad[2];
    unsigned int r_mask;
    unsigned int g_mask;
    unsigned int b_mask;
} PixelFmt10;

typedef struct LayerFlags {
    unsigned int tile_x : 1;
    unsigned int flag_1 : 1;
    unsigned int flag_2 : 1;
    unsigned int textured : 1;
    unsigned int flag_4 : 1;
} LayerFlags;

typedef struct LevelLayers {            /* the layer part of the level header */
    LayerFlags flags[8];                /* 0x00 */
    char field_20[8];                   /* 0x20 */
    char visible[8];                    /* 0x28 */
    char pad_30[0x50 - 0x30];
    unsigned int width[8];              /* 0x50: in tiles */
    int height[8];                      /* 0x70 */
    int field_90[8];                    /* 0x90 */
    char field_b0[8];                   /* 0xb0 */
    char pad_b8[0xf8 - 0xb8];
    int speed_x[8];                    /* 0xf8 */
    int speed_y[8];                   /* 0x118 */
    int autox[8];                       /* 0x138: movement per tick, 16.16 */
    int autoy[8];                       /* 0x158 */
} LevelLayers;

typedef struct MouseEvent {             /* 6 bytes */
    unsigned char type;                 /* 0: 1 = moved, 2/4/6 = button down, 3/5/7 = up */
    unsigned char buttons;              /* 1 */
    unsigned short x;                   /* 2 */
    unsigned short y;                   /* 4 */
} MouseEvent;

typedef struct PalCand {                /* 0x10 bytes */
    int r, g, b;                        /* 0x0 */
    unsigned char index;                /* 0xc */
    char pad_d[3];
} PalCand;

typedef struct DrawEnt {                /* 0x10 bytes, 256 of them at 0x4b0120 */
    int x;                              /* 0x0: screen pixels */
    int y;                              /* 0x4 */
    unsigned short frame;               /* 0x8 */
    unsigned char param;             /* 0xa */
    unsigned char angle;             /* 0xb */
    unsigned char mode : 5;         /* 0xc */
    unsigned char pad_0c : 3;
    unsigned char pad_0d;
    unsigned char layer : 3;            /* 0xe */
    unsigned char pad_0e : 5;
    unsigned char field_0f;             /* 0xf */
} DrawEnt;

typedef struct JoyDev {                 /* 0x20 bytes, at 0x4daba0 */
    char pad_00[0x14];
    int x;                              /* 0x14: -1, 0, 1 */
    int y;                              /* 0x18 */
    int buttons;                        /* 0x1c */
} JoyDev;
#pragma pack(push, 1)

typedef struct AnimDef {                /* 0x89 bytes: an animated tile as it is in the file, at 0x4a32ad */
    unsigned short wait;                /* 0x00: extra frames on the last tile */
    unsigned short wait_random;         /* 0x02: plus or minus so much */
    unsigned short turn_wait;           /* 0x04: extra frames before going back */
    unsigned char ping_pong;            /* 0x06 */
    unsigned char fps;                  /* 0x07 */
    unsigned char count;                /* 0x08 */
    unsigned short frames[64];          /* 0x09: replaced by a pointer to the unrolled list */
} AnimDef;

typedef struct LevelInfo {              /* 0x49f440: the first unpacked block of a level */
    char pad_00[9];
    unsigned char field_09;             /* 0x09 */
    unsigned char field_0a;             /* 0x0a */
    unsigned short anim_count;          /* 0x0b */
    unsigned char split_vert;           /* 0x0d */
    char pad_0e[0x33 - 0x0e];
    char tileset[0x226b - 0x33];        /* 0x33 */
    unsigned short anim_first;          /* 0x226b: tile number of the first animated tile */
    char pad_226d[0x366d - 0x226d];
    unsigned char tile_type[1024];      /* 0x366d */
    char pad_3a6d[0x3e6d - 0x3a6d];
    AnimDef anim[128];                  /* 0x3e6d */
} LevelInfo;
#pragma pack(pop)

typedef struct TsetInfo {               /* 0x6c04 bytes: a tileset's first part, as in the file */
    unsigned char pal[0x400];           /* 0x0000 */
    unsigned int count;                 /* 0x0400: 0x4a8be0 */
    unsigned char flag[0x400];          /* 0x0404: 0x4a8be4 */
    unsigned char pad_0804[0x400];
    int gfx[0x800];                     /* 0x0c04: 0x4a93e4, the second half mirrored */
    int alt[0x800];                     /* 0x2c04: 0x4ab3e4 */
    int mask[0x800];                    /* 0x4c04: 0x4ad3e4 */
} TsetInfo;
#pragma pack(push, 1)

typedef struct TgaHdr {                 /* 0x12 bytes */
    unsigned char id_len;
    unsigned char map_type;
    unsigned char type;                 /* 0x02: 2 = true colour */
    unsigned char map[5];
    unsigned short x;
    unsigned short y;
    unsigned short width;               /* 0x0c */
    unsigned short height;              /* 0x0e */
    unsigned char bpp;                  /* 0x10 */
    unsigned char desc;
} TgaHdr;
#pragma pack(pop)
#pragma pack(push, 1)

typedef struct TsetHdr {                /* 0x52 bytes */
    char magic[8];                      /* 0x00 */
    char pad_08[0x2a - 8];
    int file_len;                       /* 0x2a */
    int crc;                            /* 0x2e: of the rest */
    int info_comp;                      /* 0x32 */
    int info_len;                       /* 0x36 */
    int gfx_comp;                       /* 0x3a */
    int gfx_len;                        /* 0x3e */
    int alt_comp;                       /* 0x42 */
    int alt_len;                        /* 0x46 */
    int mask_comp;                      /* 0x4a */
    int mask_len;                       /* 0x4e */
} TsetHdr;
#pragma pack(pop)

typedef struct QuadVert {
    int x, y;                           /* screen, 8 bits of fraction */
    int u, v;                           /* picture, 16.16 */
} QuadVert;

typedef struct Quad {                   /* 0x50 bytes */
    int dx;                             /* 0x00 */
    int dy;                             /* 0x04 */
    int colour;                         /* 0x08 */
    void *data;                         /* 0x0c */
    QuadVert v[4];                      /* 0x10 */
} Quad;

typedef struct AnimSetHdr {             /* 0x2c bytes, in the animation library */
    char magic[4];                      /* 0x0: "ANIM" */
    unsigned char anims;                /* 0x4 */
    unsigned char samples;              /* 0x5 */
    unsigned short frames;              /* 0x6 */
    int first_sample;                   /* 0x8 */
    int anims_comp, anims_len;          /* 0xc */
    int frames_comp, frames_len;        /* 0x14 */
    int data_comp, data_len;            /* 0x1c */
    int samples_comp, samples_len;      /* 0x24 */
} AnimSetHdr;

typedef struct DibInfo {
    BITMAPINFOHEADER h;
    union {
        RGBQUAD rgb[256];
        unsigned short index[256];
        unsigned int mask[3];
    } u;
} DibInfo;
#pragma pack(push, 1)

typedef struct LevelFileHdr {           /* 0x52 bytes at the start of a .j2l file */
    char magic[8];                      /* 0x00 */
    char name[32];                      /* 0x08 */
    unsigned short version;             /* 0x28: 0x202 */
    int file_len;                       /* 0x2a */
    unsigned int crc;                   /* 0x2e: of the rest */
    int info_comp;                      /* 0x32 */
    int info_len;                       /* 0x36 */
    int events_comp;                    /* 0x3a */
    int events_len;                     /* 0x3e */
    int words_comp;                     /* 0x42 */
    int words_len;                      /* 0x46 */
    int map_comp;                       /* 0x4a */
    int map_len;                        /* 0x4e */
} LevelFileHdr;
#pragma pack(pop)

typedef struct SurfDesc {               /* the first 0x1c bytes of a SurfaceWrap or VideoMode38 */
    unsigned char mem_type;
    char pad_01[0x1b];
} SurfDesc;

typedef struct Span {                   /* 8 bytes: one of the slanted top rows of a translucent box */
    int x;
    int w;
} Span;

/* the bits at Player 0x1d0 (xdir to jump), as the game's helper below takes them */
typedef struct InputBits {
    signed char xdir : 4;
    signed char ydir : 4;
    unsigned char bit0 : 1;
    unsigned char fire : 1;
    unsigned char bit2 : 1;
    unsigned char jump : 1;
    unsigned char bits4 : 4;
} InputBits;

typedef struct MenuDef {                /* 0x10 bytes: an entry of the window's menu */
    unsigned short id;                  /* 0x00: low byte: 1 opens a submenu, 2 closes it, 0x10 a line, 0x11 the end, 0x22-0x25 a tick on a variable,
                                         * others a command; 0x1000 grey, 0x2000/0x4000 ticked, 0x4000 with a dot, 0x8000 left out */
    unsigned short group;               /* 0x02 */
    char *text;                         /* 0x04 */
    void *ptr;                          /* 0x08: the variable behind 0x22-0x25 */
    int value;                          /* 0x0c: its bit or value */
} MenuDef;

typedef struct EditStream {             /* 0x0c bytes: EDITSTREAM */
    File *cookie;                       /* 0x00 */
    int error;                          /* 0x04 */
    int (__stdcall *read)(File *, void *, int, int *); /* 0x08 */
} EditStream;

#endif
