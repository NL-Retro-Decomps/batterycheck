/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* audio.c: the output of the sound, on SDL3, for src/galaxy/gal_out.c (DirectSound and waveOut). The original mixes the music almost a second before
 * it is heard, and the game's own samples just before; here SDL asks for both a moment before it plays them. */
#include <SDL3/SDL.h>
#include "../../src/galaxy/galaxy.h"
#include "port.h"

static SDL_AudioStream *output;

/* SDL holds the same lock while it calls fill */
void audio_lock(void) { if (output) SDL_LockAudioStream(output); }
void audio_unlock(void) { if (output) SDL_UnlockAudioStream(output); }

static void SDLCALL fill(void *user, SDL_AudioStream *stream, int more, int total)
{
    static char mixed[1024 * 4];

    (void)user; (void)total;
    while (more > 0) {
        int n = SDL_min((more + 3) / 4, 1024);

        galaxy_mix_music(mixed, n);
        galaxy_mix_samples(mixed, n);
        if (!SDL_PutAudioStreamData(stream, mixed, n * 4))
            break;
        more -= n * 4;
    }
}

/* 0x435770 */
int galaxy_init(void)
{
    return galaxy_reset() != 0;
}

/* 0x435850: 12 is DirectSound; 14 is no sound, and then the game goes on without */
int galaxy_detect(int driver, int unused)
{
    (void)driver; (void)unused;
    gal_card.driver = SDL_InitSubSystem(SDL_INIT_AUDIO) ? 12 : 14;
    if (gal_card.driver == 14)
        SDL_Log("no sound: %s", SDL_GetError());
    gal_card.flags = CF_STEREO | CF_16BIT;
    return 0;
}

/* 0x435b10 */
int galaxy_exit(void)
{
    return 0;
}

/* 0x435b90: gal_rate becomes 11025, 22050, 44100 or 88200, whichever is near. Always 16 bits and stereo: that needs no choice any more */
int galaxy_output_start(void *window, int flags, int ms)
{
    SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 88200 };
    int err;

    while ((int)gal_rate < spec.freq - spec.freq / 4)
        spec.freq /= 2;
    if (spec.freq > 44100)                      /* galaxy_set_rate takes 48000 at most */
        spec.freq = 44100;
    gal_rate = spec.freq;
    err = galaxy_output_prepare(window, (flags & 4) | CF_STEREO | CF_16BIT, ms);
    if (err)
        return err;
    /* A sample keeps the tick it began, and 0 means music. The original has mixed ahead before the game's first sample, 40 ms after this; a browser
     * asks for its first sound later than that, and the sound of the menu opening stayed silent. */
    if (!gal_45ceac)
        gal_45ceac = 1;
    output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, fill, NULL);
    if (!output) {
        SDL_Log("no sound: %s", SDL_GetError());
        galaxy_output_stopped();
        return 14;
    }
    gal_driver = "SDL3";
    SDL_ResumeAudioStreamDevice(output);
    return 0;
}

/* 0x436110 */
int galaxy_output_stop(void)
{
    if (!galaxy_output_stopped()) {
        SDL_DestroyAudioStream(output);
        output = NULL;
        gal_driver = NULL;
    }
    return 0;
}
