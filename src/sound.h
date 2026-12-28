/* sound.h: Sound and music (GALAXY glue). The variables with their address, then the functions.
 * The calls into GALAXY are guarded by sound_on and music_on; it gets stdio-style callbacks for files and memory. */

extern char sound_on;                   /* 0x453c94 */
extern char music_on;                   /* 0x44c618 */
extern char level_music[];              /* 0x49f4f3 */
extern int music_param;                 /* 0x44c638 */
extern int music_result;                /* 0x453c90 */
extern SoundChannel sound_channels[32]; /* 0x452858 */
extern int sounds_loaded[67];           /* 0x4af400 */
extern char music_volume_scale;                                /* 0x44b89c */
extern char sfx_volume_scale;                                /* 0x44b898 */
extern SoundChanFull sound_channels_base[32]; /* 0x452850 */
extern int music_fade_from;                /* 0x44c628 */
extern int music_fade_from2;                /* 0x44c62c */
extern int music_fade_to;                /* 0x44c630 */
extern int music_fade_to2;                /* 0x44c634 */
extern int music_fade_last_tick;                /* 0x44c63c */
extern unsigned int music_fade_inc;       /* 0x453c88 */
extern unsigned int music_fade_pos;       /* 0x453c8c */
extern unsigned char byte_45ce0b;       /* 0x45ce0b */
extern unsigned char byte_45ce06;       /* 0x45ce06 */
extern int dword_45cea0;                /* 0x45cea0 */
extern HWND sound_window;                /* 0x453c84 */
extern unsigned char sound_driver_found;       /* 0x45b2d0 */
extern void galaxy_set_memory(void *, void *, void *); /* 0x4351f0 */
extern int galaxy_init(void);         /* 0x435770 */
extern void galaxy_version(char **, int *); /* 0x438e4f */
extern int galaxy_detect(int, int);     /* 0x435850 */
extern void galaxy_set_callback(void *);      /* 0x438df0 */
extern void galaxy_set_rate(int);         /* 0x4383a0 */
extern unsigned char byte_44c618;       /* 0x44c618 */
extern volatile unsigned char byte_45ce4f; /* 0x45ce4f: volatile: the wait loop needs it to match */
extern volatile unsigned char byte_45ce52; /* 0x45ce52 */
extern int galaxy_music_start(void);         /* 0x438642 */
extern int galaxy_music_load(File *, int);  /* 0x434c70 */
void *mem_realloc(void *p, unsigned int size);          /* 0x42a620 */
/* GALAXY music system entry points (library code, names open) */
int galaxy_sample_free(int a);                               /* 0x435050 */
void galaxy_music_free(void);                               /* 0x435100 */
int galaxy_sample_play(int z, int a, int b, int c, int d, int e); /* 0x438a5c */
void galaxy_sample_change(int a, int b, int c, int d);         /* 0x438c7d */
void galaxy_channel_stop(int a);                              /* 0x438cfd */
void galaxy_music_stop(void);                               /* 0x4387c2 */
void galaxy_output_stop(void);                               /* 0x436110 */
void galaxy_music_volume(int a, int b);                       /* 0x438d52 */
void galaxy_sample_volume(int a, int b);                       /* 0x438da1 */
char music_open(const char *name);                      /* 0x4250f0 */
void sound_shutdown(void);                                   /* 0x4194f0 */
int galaxy_sample_channels(int a);                                /* 0x438e83 */
char music_start(void);                                 /* 0x425490 */
void music_fade(int a);                               /* 0x4252b0 */
int sample_free(int a);
void music_unload(void);
int sample_play(int a, int b, int c, int d, int e);
void sound_callback(SoundObject **h, int arg1, int arg2);
char sample_playing(Sample *s);
void sample_change(int a, int b, int c, int d);
void channel_stop(int a);
void music_stop(void);
void audio_output_stop(void);
int music_fread(void *buf, int size, int count, File *f);
int music_fwrite(const void *buf, int size, int count, File *f);
int music_fseek(File *f, long offset, int whence);
long music_ftell(File *f);
void *music_malloc(unsigned int size);
void *music_realloc(void *p, unsigned int size);
void music_free(void *p);
void volumes_mute(void);
void surface_list_push(ListNode *n);
char music_load(const char *name);
void music_load_level(void);
void sound_stop_all(void);
void sample_channels_set(int a);
void sound_reap(void);
void sounds_free_all(void);
void music_play_level(void);
void surface_list_remove(ListNode *n);
void volumes_apply(void);
void galaxy_set_files(void *r, void *s, void *t, void *w); /* 0x435240 */
int galaxy_sample_load(void *a, int flags);                  /* 0x434ee0 */
int music_load_file(void *a, int mode);
void sound_shutdown(void);
void sound_echo(int src, int divisor);
void music_fade_step(void);
void sound_init(void);
unsigned char audio_output_start(void);
void music_fade(int flags);
char music_start(void);
int sound_loop(int x, int y, int sample, int volume, int freq, int channel);
void sound_play(int x, int y, int sample, int volume, int freq);
char music_open(const char *name);
void sounds_update(void);
