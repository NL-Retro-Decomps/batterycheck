/* sound.c: Sound and music (GALAXY glue).
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "screen.h"
#include "layers.h"
#include "anims.h"
#include "menu.h"
#include "files.h"
#include "input.h"
#include "masks.h"
#include "level.h"
#include "netnode.h"
#include "heap.h"
#include "sound.h"
#include "startup.h"
#include "events.h"
#include "display.h"
#include "player.h"
#include "stubs.h"
#include "window.h"
#include "particles.h"
#include "dialogs.h"
#include "objects.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x425d80 */
int sample_free(int a)
{
    return galaxy_sample_free(a);
}

/* 0x425d90 */
void music_unload(void)
{
    galaxy_music_free();
}

/* 0x425da0 */
int sample_play(int a, int b, int c, int d, int e)
{
    if (!sound_on)
        return 0;
    return galaxy_sample_play(0, a, b, c, d, e);
}

/* 0x425dd0: run the callback of a sound object with two arguments */
void sound_callback(SoundObject **h, int arg1, int arg2)
{
    SoundCallback *cb;

    cb = &(*h)->cb;
    if (cb == 0 || cb->fn == 0)
        error_dialog("Sound callback is NULL");
    cb->arg1 = arg1;
    cb->arg2 = arg2;
    cb->fn(cb);
}

/* 0x425e10 */
char sample_playing(Sample *s)
{
    if (!sound_on)
        return 0;
    return s->playing != 0;
}

/* 0x425e30 */
void sample_change(int a, int b, int c, int d)
{
    if (sound_on)
        galaxy_sample_change(a, b, c, d);
}

/* 0x425e60 */
void channel_stop(int a)
{
    if (sound_on)
        galaxy_channel_stop(a);
}

/* 0x425e80 */
void music_stop(void)
{
    if (music_on)
        galaxy_music_stop();
}

/* 0x425e90 */
void audio_output_stop(void)
{
    if (music_on)
        galaxy_output_stop();
}

/* 0x425ea0 */
int music_fread(void *buf, int size, int count, File *f)
{
    file_read(f, buf, size * count);
    return count;
}

/* 0x425ed0 */
int music_fwrite(const void *buf, int size, int count, File *f)
{
    file_write(f, buf, size * count);
    return count;
}

/* 0x425f00: whence 0 set, 2 end, else current */
int music_fseek(File *f, long offset, int whence)
{
    if (whence == 0) {
        file_seek(f, offset);
        return 0;
    }
    if (whence == 2) {
        file_seek_end(f, offset);
        return 0;
    }
    file_skip(f, offset);
    return 0;
}

/* 0x425f50 */
long music_ftell(File *f)
{
    return file_tell(f);
}

/* 0x425f60 */
void *music_malloc(unsigned int size)
{
    return mem_alloc1(size);
}

/* 0x425f70 */
void *music_realloc(void *p, unsigned int size)
{
    return mem_realloc(p, size);
}

/* 0x425f90 */
void music_free(void *p)
{
    mem_free1(p);
}

/* 0x425400: both GALAXY volumes (or channels) to 0 */
void volumes_mute(void)
{
    galaxy_music_volume(0, 0);
    galaxy_sample_volume(0, 0);
}

/* 0x427b40: put n in front of surface_list */
void surface_list_push(ListNode *n)
{
    if (surface_list) {
        surface_list->prev = n;
        n->next = surface_list;
    }
    surface_list = n;
}

/* 0x40fc30 */
char music_load(const char *name)
{
    if (!music_open(name)) {
        log_printf("Could not load music file \"%s\". Music disabled", name);
        return 0;
    }
    return 1;
}

/* 0x419560 */
void music_load_level(void)
{
    if (music_on) {
        log_printf("LoadLevelMusic \"%s\"", level_music);
        sound_shutdown();
        music_load(level_music);
    }
}

/* 0x418e70: stop every active channel */
void sound_stop_all(void)
{
    int i;

    for (i = 0; i < 32; i++)
        if (sound_channels[i].active && sound_channels[i].sample) {
            channel_stop(sound_channels[i].sample);
            sound_channels[i].active = 0;
        }
}

/* 0x425460 */
void sample_channels_set(int a)
{
    if (music_on) {
        music_param = a;
        music_result = galaxy_sample_channels(a & 0xff);
    }
}

/* 0x418e30: channels whose sample has finished are free again */
void sound_reap(void)
{
    int i;

    for (i = 0; i < 32; i++)
        if (sound_channels[i].active && sound_channels[i].sample)
            if (!sample_playing((Sample *)sound_channels[i].sample))
                sound_channels[i].active = 0;
}

/* 0x4194b0 */
void sounds_free_all(void)
{
    int i;

    for (i = 0; i < 67; i++)
        if (sounds_loaded[i])
            sample_free(sounds_loaded[i]);
    memset(sounds_loaded, 0, sizeof(sounds_loaded));
}

/* 0x419590 */
void music_play_level(void)
{
    if (music_on) {
        sample_channels_set(8);
        audio_output_start();
        volumes_mute();
        music_start();
        music_fade(1);
        cur_level.music_playing = 1;
    }
}

/* 0x428390: unlink n from surface_list */
void surface_list_remove(ListNode *n)
{
    if (n == surface_list) {
        surface_list = n->next;
        if (surface_list)
            surface_list->prev = 0;
    } else {
        n->prev->next = n->next;
        if (n->next)
            n->next->prev = n->prev;
    }
}

/* 0x425420: apply music and SFX volumes to GALAXY */
void volumes_apply(void)
{
    galaxy_music_volume((unsigned char)(music_volume_scale * music_volume), 0x2f);
    galaxy_sample_volume((unsigned char)(sfx_volume_scale * sfx_volume), 0x2f);
}

/* 0x425d30: install music file callbacks and call GALAXY loader 0x434ee0 */
int music_load_file(void *a, int mode)
{
    unsigned char flags[2];

    flags[0] = 4;
    flags[1] = 2;
    if (!music_on)
        return 0;
    galaxy_set_files(music_fread, music_fseek, music_ftell, music_fwrite);
    return galaxy_sample_load(a, flags[mode]);
}

/* 0x4194f0: audio shutdown (reap, stop music, stop channels, free samples) */
void sound_shutdown(void)
{
    int i;

    sound_reap();
    if (cur_level.music_playing) {
        music_fade(6);
        music_stop();
        cur_level.music_playing = 0;
    }
    for (i = 0; i < 32; i++) {
        if (sound_channels[i].active && sound_channels[i].sample)
            channel_stop(sound_channels[i].sample);
    }
    memset(sound_channels_base, 0, sizeof(sound_channels_base));
    sounds_free_all();
    music_unload();
    audio_output_stop();
}

/* 0x419070: duplicate sound channel into a free slot with attenuated volume */
void sound_echo(int src, int divisor)
{
    int i;

    for (i = 0; i < 32; i++)
        if (!sound_channels_base[i].active)
            break;
    if (i < 32 && i != src) {
        int vol;
        sound_channels_base[i] = sound_channels_base[src];
        vol = sound_channels_base[i].volume;
        if (vol > 63)
            vol = 63;
        sound_channels_base[i].volume = vol / divisor;
        if (divisor == 2 || divisor == 4)
            sound_channels_base[i].active = 5;
        else
            sound_channels_base[i].active = 1;
    }
}

/* 0x425350: step music fade interpolation */
void music_fade_step(void)
{
    if (music_fade_from != -1) {
        if (music_fade_last_tick != byte_45ce0b) {
            if (music_fade_pos + music_fade_inc <= 100) {
                byte_45ce06 = (unsigned char)((music_fade_from * (100 - (int)music_fade_pos) + music_fade_to * (int)music_fade_pos) / 100);
                music_fade_last_tick = byte_45ce0b;
                dword_45cea0 = (music_fade_from2 * (100 - (int)music_fade_pos) + music_fade_to2 * (int)music_fade_pos) / 100;
                music_fade_pos += music_fade_inc;
            }
        }
    }
}

/* 0x424fe0: initialize GALAXY sound system */
void sound_init(void)
{
    int info[2];

    if (!music_on)
        return;
    galaxy_set_memory((void *)music_malloc, (void *)music_realloc, (void *)music_free);
    if (sound_driver_pref == -1)
        sound_driver_pref = 1;
    sound_window = main_window;
    if (galaxy_init()) {
        log_printf("SND: Error initialising Sound System - Sound disabled");
        music_on = 0;
        return;
    }
    galaxy_version((char **)&info[0], &info[1]);
    log_printf("SND: %s", (char *)info[0]);
    music_result = galaxy_sample_channels(music_param);
    if (galaxy_detect(0, 0) || sound_driver_found == 0xe) {
        log_printf("SND: Sound card autodection failed - Sound disabled");
        music_on = 0;
        return;
    }
    if (sound_driver_found == 0xc)
        log_printf("SND: Detected DirectSound driver");
    else if (sound_driver_found == 0xd)
        log_printf("SND: Detected Windows Multimedia sound driver");
    galaxy_set_callback((void *)sound_callback);
    galaxy_set_rate(mix_rate);
}

/* 0x4255b0: start Galaxy audio output, handling busy-device dialog and logging errors */
unsigned char audio_output_start(void)
{
    int err;

    sound_on = 0;
    if (!music_on)
        return 0;
    galaxy_output_stop();
    if (sound_driver_pref == -1)
        sound_driver_pref = 1;
    err = galaxy_output_start(sound_driver_pref ? sound_window : 0, mix_flags, dword_44c624);
    galaxy_music_volume((unsigned char)(music_volume * music_volume_scale), 0x2f);
    galaxy_sample_volume((unsigned char)(sfx_volume * sfx_volume_scale), 0x2f);
    if (err == 0) {
        sound_on = 1;
        return 1;
    }
    if (err == 0xc && sound_busy_dialog_on) {
        err = dialog_show_param(0x95, dlg_sound_busy);
        if (err == 0) {
            sound_on = 1;
            return 1;
        }
    }
    log_printf("SND: Warning! Could not start output - %s", galaxy_err_str_4255b0(err));
    return 0;
}

/* 0x4252b0: fade both volumes to their settings (flags & 1) or to 0; flags & 4 waits for the fade */
void music_fade(int flags)
{
    unsigned char mask = 0;

    if (sound_on) {
        unsigned char v1, v2;
        if (flags & 1)
            mask = 0xff;
        v1 = (unsigned char)(music_volume * music_volume_scale) & mask;
        v2 = (unsigned char)(sfx_volume * sfx_volume_scale) & mask;
        galaxy_music_volume(v1, 3);
        galaxy_sample_volume(v2, 3);
        if (flags & 4)
            while (byte_45ce4f != v1 || byte_45ce52 != v2)
                idle();
    }
}

/* 0x425490: start the loaded music and set both volumes; 0 when sound is off or no music is loaded */
char music_start(void)
{
    char ret = 1;
    int err;

    if (!sound_on)
        return 0;
    err = galaxy_music_start();
    if (err == 3)
        ret = 0;
    else if (err)
        error_dialog("Could not start music - %s", galaxy_err_str_4255b0(err));
    galaxy_music_volume((unsigned char)(music_volume * music_volume_scale), 0x2f);
    galaxy_sample_volume((unsigned char)(sfx_volume * sfx_volume_scale), 0x2f);
    return ret;
}

/* 0x418f90: keep a looping sound going on its channel, or start it on a free one; returns the channel, -1 without sound */
int sound_loop(int x, int y, int sample, int volume, int freq, int channel)
{
    SoundChanFull *c;
    int i;

    if (!byte_44c618)
        return -1;
    if ((sound_channels_base[channel].active == 8 || sound_channels_base[channel].active == 7) && sound_channels_base[channel].field_0c == sample && channel >= 0) {
        sound_channels_base[channel].active = 7;
        i = channel;
    } else {
        for (i = 0; i < 32; i++)
            if (sound_channels_base[i].active == 0)
                break;
        if (i >= 32)
            return -1;
        sound_channels_base[i].active = 6;
    }
    sound_channels_base[i].field_00 = x;
    sound_channels_base[i].field_04 = y;
    sound_channels_base[i].field_0c = sample;
    c = &sound_channels_base[i];
    if (volume == 0)
        c->volume = 63;
    else
        c->volume = volume;
    if (y > cur_level.snd_far_y)
        c->field_10 = 5000;
    else
        c->field_10 = freq;
    return i;
}

/* 0x418ea0: play a sound once on a free channel; x = 0 is not placed in the level */
void sound_play(int x, int y, int sample, int volume, int freq)
{
    int i;

    if (!byte_44c618)
        return;
    for (i = 0; i < 32; i++)
        if (sound_channels_base[i].active == 0)
            break;
    if (i >= 32 && cur_level.snd_steal)
        for (i = 0; i < 32; i++)
            if (sound_channels_base[i].active >= 9)
                break;
    if (i >= 32)
        return;
    sound_channels_base[i].field_00 = x;
    sound_channels_base[i].field_04 = y;
    sound_channels_base[i].field_0c = sample;
    if (volume == 0)
        sound_channels_base[i].volume = 63;
    else
        sound_channels_base[i].volume = volume;
    if (x && y > cur_level.snd_far_y) {
        sound_channels_base[i].active = 4;
        sound_channels_base[i].field_10 = 5000;
    } else {
        sound_channels_base[i].field_10 = freq;
        if (cur_level.snd_steal && x)
            sound_channels_base[i].active = 4;
        else
            sound_channels_base[i].active = 1;
    }
}

/* 0x4250f0: load a music file (.am unless the name has an extension) */
char music_open(const char *name)
{
    char path[260];
    char *ext;
    File *f;
    int err;

    if (!byte_44c618)
        return 0;
    galaxy_music_free();
    strcpy(path, name);
    ext = strrchr(path, '.');
    if (ext <= strrchr(path, '\\'))
        strcat(path, ".am");
    f = file_open_read(path);
    if (!f)
        return 0;
    galaxy_set_files(music_fread, music_fseek, music_ftell, music_fwrite);
    err = galaxy_music_load(f, 4);
    if (err)
        error_dialog("Could not load music - %s", galaxy_err_str_4255b0(err));
    file_close(f);
    return 1;
}

/* 0x419100: once per tick: volume and panning of each sound channel from the players' places, start, stop and echo them */
void sounds_update(void)
{
    int i, p, dx, dy, v, vol, pan, freq, dur, t;

    if (!byte_44c618)
        return;
    for (i = 0; i < 32; i++) {
        SoundChanFull *c = &sound_channels_base[i];

        if (!c->active)
            continue;
        if (c->field_00 == 0) {
            vol = c->volume;
            pan = 32;
        } else {
            pan = 0;
            vol = 0;
            for (p = 0; p < dword_4daba4; p++) {
                dx = (c->field_00 - players[p].x) / 0x80000;
                dy = (c->field_04 - players[p].y) / 0x80000;
                v = dx * dx + dy * dy;
                if (v > 16)
                    v = c->volume - v / 16;
                else
                    v = c->volume;
                if (v > vol)
                    vol = v;
                if (v > 0) {
                    v = vol * dx / 128;
                    if (v < -31)
                        v = -31;
                    else if (v > 31)
                        v = 31;
                    pan += v;
                }
            }
            if (pan < -32)
                pan = 0;
            else if (pan > 32)
                pan = 64;
            else
                pan += 32;
        }
        if (vol > 63)
            vol = 63;
        else if (vol < 0)
            vol = 0;
        freq = c->field_10;
        if (freq == 0)
            freq = -1;
        dur = c->field_04 > cur_level.snd_far_y ? 20 : cur_level.snd_steal;
        switch (c->active) {
        case 6:
            if (vol < 4) {
                c->active = 0;
                break;
            }
            c->sample = sample_play(sounds_loaded[c->field_0c], freq, vol, pan, 0);
            c->active = 7;
            break;
        case 1:
            if (vol < 4) {
                c->active = 0;
                break;
            }
            c->sample = sample_play(sounds_loaded[c->field_0c], freq, vol, pan, 0);
            c->active = 2;
            break;
        case 5:
            if (vol < 4) {
                c->active = 0;
                break;
            }
            c->sample = sample_play(sounds_loaded[c->field_0c], freq, vol, 63 - pan, 0);
            c->active = 2;
            break;
        case 7:
            sample_change(c->sample, freq, vol, pan);
            c->active = 8;
            break;
        case 8:
            channel_stop(c->sample);
            c->active = 0;
            break;
        case 3:
            channel_stop(c->sample);
            c->active = 0;
            break;
        case 4:
            if (vol < 4) {
                c->active = 0;
                break;
            }
            c->sample = sample_play(sounds_loaded[c->field_0c], freq, vol, pan, 0);
            c->active = 9;
            c->field_18 = game_ticks & 0xff;
            break;
        case 9:
            t = (game_ticks & 0xff) - c->field_18;
            if (t < 0)
                t += 256;
            if (t > dur) {
                sound_echo(i, 2);
                if (dur / 2 > 0) {
                    c->active = 10;
                    c->field_18 = game_ticks & 0xff;
                } else {
                    c->active = 2;
                }
            }
            break;
        case 10:
            t = (game_ticks & 0xff) - c->field_18;
            if (t < 0)
                t += 256;
            if (t > dur / 2) {
                sound_echo(i, 4);
                if (dur / 4 > 0) {
                    c->active = 11;
                    c->field_18 = game_ticks & 0xff;
                } else {
                    c->active = 2;
                }
            }
            break;
        case 11:
            t = (game_ticks & 0xff) - c->field_18;
            if (t < 0)
                t += 256;
            if (t > dur / 4) {
                sound_echo(i, 8);
                c->active = 2;
            }
            break;
        case 2:
            break;
        default:
            c->active = 0;
            break;
        }
    }
}
