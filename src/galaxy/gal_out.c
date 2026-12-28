/* GALAXY: the sound output, through DirectSound or else waveOut */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

#ifndef DSBCAPS_GLOBALFOCUS
#define DSBCAPS_GLOBALFOCUS 0x8000      /* DirectX 3 */
#endif

typedef HRESULT (WINAPI *DSCREATE)(GUID *, LPDIRECTSOUND *, IUnknown *);

extern HWAVEOUT gal_waveout;
extern DSBCAPS gal_pcaps;
extern WAVEHDR gal_hdr;
extern LPDIRECTSOUNDBUFFER gal_buffer_4daca0;
extern unsigned int gal_timer;
extern LPDIRECTSOUND gal_ds;
extern LPDIRECTSOUNDBUFFER gal_primary;
extern HINSTANCE gal_dll;
extern WAVEFORMATEX gal_format;
extern DSCREATE gal_create;
extern DSBCAPS gal_bcaps;
extern HGLOBAL gal_h_4dacf4;
extern DSCAPS gal_caps;
extern DSBUFFERDESC gal_desc;
extern int gal_ms;               /* how far to mix ahead */

/* the flags of the card from the format that was found; 0x80 is 8 bits */
#define SET_CARD_FLAGS() \
    gal_card.flags &= 4; \
    gal_card.flags |= gal_format.nChannels >> 1; \
    gal_card.flags |= (gal_format.wBitsPerSample >> 3) << 7; \
    gal_card.flags |= (gal_format.wBitsPerSample >> 3) & CF_16BIT

/* 0x4352a0: the timer with DirectSound */
void CALLBACK gal_timer_dsound(UINT id, UINT msg, DWORD user, DWORD x1, DWORD x2)
{
    void *p;
    DWORD n, play, write, size;
    HRESULT r;

    if (gal_on && !gal_busy) {
        gal_busy = 1;
        if (!gal_started) {
            gal_started = 1;
            gal_played = gal_ahead;
        }
        size = gal_bcaps.dwBufferBytes;
        r = IDirectSoundBuffer_Lock(gal_buffer_4daca0, 0, size, &p, &n, NULL, NULL, 0);
        if (r == DSERR_BUFFERLOST) {
            IDirectSoundBuffer_Restore(gal_buffer_4daca0);
            IDirectSoundBuffer_Play(gal_buffer_4daca0, 0, 0, DSBPLAY_LOOPING);
            r = IDirectSoundBuffer_Lock(gal_buffer_4daca0, 0, size, &p, &n, NULL, NULL, 0);
        }
        if (!r) {
            IDirectSoundBuffer_GetCurrentPosition(gal_buffer_4daca0, &play, &write);
            play &= ~(gal_format.nBlockAlign - 1);
            write &= ~(gal_format.nBlockAlign - 1);
            write = (write + gal_format.nAvgBytesPerSec * gal_ms / 1000) % size;
            write &= ~(gal_format.nBlockAlign - 1);
            if (play >= gal_played) {
                galaxy_mix_music(gal_mix_4dacac + gal_played, (play - gal_played) / gal_format.nBlockAlign);
                memcpy((char *)p + gal_played, gal_mix_4dacac + gal_played, play - gal_played);
            } else {
                galaxy_mix_music(gal_mix_4dacac + gal_played, (size - gal_played) / gal_format.nBlockAlign);
                galaxy_mix_music(gal_mix_4dacac, play / gal_format.nBlockAlign);
                memcpy((char *)p + gal_played, gal_mix_4dacac + gal_played, size - gal_played);
                memcpy(p, gal_mix_4dacac, play);
            }
            gal_played = play;
            if (write >= gal_ahead) {
                galaxy_mix_samples(gal_mix_4dacac + gal_ahead, (write - gal_ahead) / gal_format.nBlockAlign);
                memcpy((char *)p + gal_ahead, gal_mix_4dacac + gal_ahead, write - gal_ahead);
            } else {
                galaxy_mix_samples(gal_mix_4dacac + gal_ahead, (size - gal_ahead) / gal_format.nBlockAlign);
                galaxy_mix_samples(gal_mix_4dacac, write / gal_format.nBlockAlign);
                memcpy((char *)p + gal_ahead, gal_mix_4dacac + gal_ahead, size - gal_ahead);
                memcpy(p, gal_mix_4dacac, write);
            }
            gal_ahead = write;
            IDirectSoundBuffer_Unlock(gal_buffer_4daca0, p, n, NULL, 0);
        }
        gal_busy--;
    }
}

/* 0x4355a0: the timer with waveOut */
void CALLBACK gal_timer_waveout(UINT id, UINT msg, DWORD user, DWORD x1, DWORD x2)
{
    DWORD write, play, lag, size;
    MMTIME t;

    if (gal_on && !gal_busy) {
        gal_busy = 1;
        if (!gal_started) {
            gal_played = gal_ahead;
            gal_started = 1;
        }
        size = gal_hdr.dwBufferLength;
        t.wType = TIME_BYTES;
        if (!waveOutGetPosition(gal_waveout, &t, sizeof(t))) {
            lag = (gal_format.nAvgBytesPerSec << 11) / 11025;
            t.u.cb &= ~(gal_format.nBlockAlign - 1);
            play = (t.u.cb - lag) % size;
            write = ((t.u.cb + lag) % size + gal_ms * gal_format.nAvgBytesPerSec / 1000) % size;
            write &= ~(gal_format.nBlockAlign - 1);
            if (play >= gal_played) {
                galaxy_mix_music(gal_mix_4dacac + gal_played, (play - gal_played) / gal_format.nBlockAlign);
            } else {
                galaxy_mix_music(gal_mix_4dacac + gal_played, (size - gal_played) / gal_format.nBlockAlign);
                galaxy_mix_music(gal_mix_4dacac, play / gal_format.nBlockAlign);
            }
            gal_played = play;
            if (write >= gal_ahead) {
                galaxy_mix_samples(gal_mix_4dacac + gal_ahead, (write - gal_ahead) / gal_format.nBlockAlign);
            } else {
                galaxy_mix_samples(gal_mix_4dacac + gal_ahead, (size - gal_ahead) / gal_format.nBlockAlign);
                galaxy_mix_samples(gal_mix_4dacac, write / gal_format.nBlockAlign);
            }
            gal_ahead = write;
        }
        gal_busy--;
    }
}

/* 0x435770: get the memory for mixing, and look for DirectSound */
int galaxy_init(void)
{
    if (!galaxy_reset()) {
        gal_h_45ced4 = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, 0x26800);
        gal_p_45ced0 = GlobalLock(gal_h_45ced4);
        gal_h_45cebc = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, 0x8000);
        gal_p_45ceb8 = GlobalLock(gal_h_45cebc);
        gal_h_45cec4 = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, 0x2000);
        gal_p_45cec0 = GlobalLock(gal_h_45cec4);
        gal_h_45cecc = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, 0x2000);
        gal_p_45cec8 = GlobalLock(gal_h_45cecc);
        *(unsigned char *)gal_p_45cec8 = 0xc3;      /* ret */
        gal_h_4dacf4 = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, 0x2ee00);
        gal_45b2e0 = gal_mix_4dacac = GlobalLock(gal_h_4dacf4);
        gal_ds = NULL;
        gal_dll = LoadLibrary("DSOUND.DLL");
        gal_create = (DSCREATE)GetProcAddress(gal_dll, "DirectSoundCreate");
        gal_waveout = NULL;
        return 0;
    }
    return 1;
}

/* 0x435850: what can the sound card do? 0 is the best there is, 12 DirectSound, 13 waveOut, 14 no sound */
int galaxy_detect(int driver, int unused)
{
    WAVEFORMATEX format = { WAVE_FORMAT_PCM, 1, 22050, 22050, 1, 8, 0 };
    WAVEOUTCAPS caps;

    if (driver == 0 || driver == 12) {
        if (gal_create && !gal_create(NULL, &gal_ds, NULL)) {
            if (!IDirectSound_SetCooperativeLevel(gal_ds, GetActiveWindow(), DSSCL_PRIORITY)) {
                gal_caps.dwSize = sizeof(DSCAPS);
                IDirectSound_GetCaps(gal_ds, &gal_caps);
                if (!(gal_caps.dwFlags & DSCAPS_EMULDRIVER)) {
                    memset(&gal_desc, 0, sizeof(DSBUFFERDESC));
                    gal_desc.dwSize = sizeof(DSBUFFERDESC);
                    gal_desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
                    gal_desc.dwBufferBytes = 0;
                    gal_desc.lpwfxFormat = NULL;
                    if (!IDirectSound_CreateSoundBuffer(gal_ds, &gal_desc, &gal_primary, NULL)) {
                        memset(&gal_desc, 0, sizeof(DSBUFFERDESC));
                        gal_desc.dwSize = sizeof(DSBUFFERDESC);
                        gal_desc.dwFlags = DSBCAPS_GLOBALFOCUS;
                        gal_desc.dwBufferBytes = format.nAvgBytesPerSec;
                        gal_desc.lpwfxFormat = &format;
                        if (!IDirectSound_CreateSoundBuffer(gal_ds, &gal_desc, &gal_buffer_4daca0, NULL)) {
                            if (!IDirectSoundBuffer_Play(gal_buffer_4daca0, 0, 0, DSBPLAY_LOOPING)) {
                                memset(&gal_card, 0, sizeof(Card));
                                gal_card.driver = 12;
                                if (gal_caps.dwFlags & DSCAPS_PRIMARYSTEREO)
                                    gal_card.flags |= CF_STEREO;
                                if (gal_caps.dwFlags & DSCAPS_PRIMARY16BIT)
                                    gal_card.flags |= CF_16BIT;
                                gal_card.memory = gal_caps.dwTotalHwMemBytes;
                                IDirectSoundBuffer_Stop(gal_buffer_4daca0);
                                IDirectSoundBuffer_Release(gal_buffer_4daca0);
                                IDirectSoundBuffer_Release(gal_primary);
                                IDirectSound_Release(gal_ds);
                                gal_ds = NULL;
                                return 0;
                            }
                            IDirectSoundBuffer_Release(gal_buffer_4daca0);
                        }
                        IDirectSoundBuffer_Release(gal_primary);
                    }
                }
            }
            IDirectSound_Release(gal_ds);
            gal_ds = NULL;
        }
    }
    if (driver == 0 || driver == 13) {
        if (!waveOutGetDevCaps(WAVE_MAPPER, &caps, sizeof(caps))) {
            memset(&gal_card, 0, sizeof(Card));
            gal_card.driver = 13;
            if (caps.wChannels == 2)
                gal_card.flags |= CF_STEREO;
            if ((caps.dwFormats & 0xcc) || (caps.dwFormats & 0xc00))   /* one of the 16-bit formats */
                gal_card.flags |= CF_16BIT;
            return 0;
        }
    }
    if (driver == 0 || driver == 14) {
        memset(&gal_card, 0, sizeof(Card));
        gal_card.driver = 14;
        gal_card.flags = CF_STEREO | CF_16BIT;
        return 0;
    }
    return 14;
}

/* 0x435b10: give the memory back */
int galaxy_exit(void)
{
    FreeLibrary(gal_dll);
    GlobalUnlock(gal_h_4dacf4);
    GlobalFree(gal_h_4dacf4);
    GlobalUnlock(gal_h_45cecc);
    GlobalFree(gal_h_45cecc);
    GlobalUnlock(gal_h_45cec4);
    GlobalFree(gal_h_45cec4);
    GlobalUnlock(gal_h_45cebc);
    GlobalFree(gal_h_45cebc);
    GlobalUnlock(gal_h_45ced4);
    GlobalFree(gal_h_45ced4);
    return 0;
}

/* 0x435b90: start the output. hwnd is for DirectSound; without it, it is waveOut */
int galaxy_output_start(HWND hwnd, int flags, int ms)
{
    WAVEFORMATEX format;
    int err;

    if (ms < 5)
        ms = 5;
    if (ms > 995)
        ms = 995;
    gal_ms = ms;
    gal_card.flags = flags;
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 88200;
    format.nAvgBytesPerSec = 352800;
    format.nBlockAlign = 4;
    format.wBitsPerSample = 16;
    format.cbSize = 0;
    while (gal_rate < format.nSamplesPerSec - format.nSamplesPerSec / 4) {
        format.nSamplesPerSec /= 2;
        format.nAvgBytesPerSec /= 2;
    }
    gal_rate = format.nSamplesPerSec;
    format.nSamplesPerSec = gal_rate << 1;
    format.nAvgBytesPerSec <<= 1;
    /* halve the rate, then 16 bits, then stereo, until the card can do it */
    do {
        if (format.nSamplesPerSec == 11025) {
            if (format.wBitsPerSample == 16) {
                format.nBlockAlign >>= 1;
                format.nSamplesPerSec = gal_rate;
                format.wBitsPerSample = 8;
                format.nAvgBytesPerSec = format.nBlockAlign * gal_rate;
            } else {
                format.nChannels >>= 1;
                format.nSamplesPerSec = gal_rate;
                format.wBitsPerSample <<= 1;
                format.nAvgBytesPerSec = format.nBlockAlign * gal_rate;
            }
        } else {
            format.nSamplesPerSec >>= 1;
            format.nAvgBytesPerSec >>= 1;
        }
        if (!(gal_card.flags & CF_16BIT) && format.wBitsPerSample == 16)
            err = 1;
        else if (!(gal_card.flags & CF_STEREO) && format.nChannels == 2)
            err = 1;
        else
            err = waveOutOpen(NULL, WAVE_MAPPER, &format, 0, 0, WAVE_FORMAT_QUERY | WAVE_FORMAT_DIRECT);
    } while (err && format.nAvgBytesPerSec != 11025);
    if (err)
        return 15;
    gal_format = format;
    if (hwnd && gal_create && !gal_create(NULL, &gal_ds, NULL)) {
        if (!IDirectSound_SetCooperativeLevel(gal_ds, hwnd, DSSCL_PRIORITY)) {
            gal_caps.dwSize = sizeof(DSCAPS);
            IDirectSound_GetCaps(gal_ds, &gal_caps);
            if (!(gal_caps.dwFlags & DSCAPS_EMULDRIVER)) {
                memset(&gal_desc, 0, sizeof(DSBUFFERDESC));
                gal_desc.dwSize = sizeof(DSBUFFERDESC);
                gal_desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
                gal_desc.dwBufferBytes = 0;
                gal_desc.lpwfxFormat = NULL;
                if (!IDirectSound_CreateSoundBuffer(gal_ds, &gal_desc, &gal_primary, NULL)) {
                    if (!IDirectSoundBuffer_SetFormat(gal_primary, &gal_format)) {
                        gal_pcaps.dwSize = sizeof(DSBCAPS);
                        IDirectSoundBuffer_GetCaps(gal_primary, &gal_pcaps);
                        memset(&gal_desc, 0, sizeof(DSBUFFERDESC));
                        gal_desc.dwSize = sizeof(DSBUFFERDESC);
                        gal_desc.dwFlags = DSBCAPS_GLOBALFOCUS;
                        gal_desc.dwBufferBytes = gal_format.nAvgBytesPerSec;
                        gal_desc.lpwfxFormat = &gal_format;
                        if (!IDirectSound_CreateSoundBuffer(gal_ds, &gal_desc, &gal_buffer_4daca0, NULL)) {
                            gal_bcaps.dwSize = sizeof(DSBCAPS);
                            IDirectSoundBuffer_GetCaps(gal_buffer_4daca0, &gal_bcaps);
                            if (!IDirectSoundBuffer_Play(gal_buffer_4daca0, 0, 0, DSBPLAY_LOOPING)) {
                                gal_rate = gal_format.nSamplesPerSec;
                                SET_CARD_FLAGS();
                                if (!galaxy_output_prepare(hwnd, gal_card.flags, ms)) {
                                    gal_played = gal_ahead =
                                        gal_ms * gal_format.nAvgBytesPerSec / 1000 % gal_bcaps.dwBufferBytes;
                                    timeBeginPeriod(1);
                                    gal_timer = timeSetEvent((unsigned int)gal_ms / 2, 0, gal_timer_dsound, 0, TIME_PERIODIC);
                                    gal_driver = "DirectSound output driver v4.0";
                                    return 0;
                                }
                            }
                            IDirectSoundBuffer_Release(gal_buffer_4daca0);
                        }
                    }
                    IDirectSoundBuffer_Release(gal_primary);
                }
            }
        }
        IDirectSound_Release(gal_ds);
        gal_ds = NULL;
    }
    err = 12;
    if (!waveOutOpen(&gal_waveout, WAVE_MAPPER, &gal_format, 0, 0, 0)) {
        memset(&gal_hdr, 0, sizeof(WAVEHDR));
        memset(gal_mix_4dacac, (gal_format.wBitsPerSample & 8) << 4, gal_format.nAvgBytesPerSec);
        gal_hdr.lpData = gal_mix_4dacac;
        gal_hdr.dwBufferLength = gal_format.nAvgBytesPerSec;
        gal_hdr.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
        gal_hdr.dwLoops = -1;
        waveOutPrepareHeader(gal_waveout, &gal_hdr, sizeof(WAVEHDR));
        err = waveOutWrite(gal_waveout, &gal_hdr, sizeof(WAVEHDR));
        if (!err) {
            err = 5;
            gal_rate = gal_format.nSamplesPerSec;
            SET_CARD_FLAGS();
            if (!galaxy_output_prepare(hwnd, gal_card.flags, ms)) {
                gal_played = gal_ahead =
                    gal_ms * gal_format.nAvgBytesPerSec / 1000 % gal_hdr.dwBufferLength;
                timeBeginPeriod(1);
                gal_timer = timeSetEvent((unsigned int)gal_ms / 2, 0, gal_timer_waveout, 0, TIME_PERIODIC);
                gal_driver = "Windows Multimedia output driver 4.0";
                return 0;
            }
            waveOutReset(gal_waveout);
        }
        waveOutClose(gal_waveout);
        gal_waveout = NULL;
    }
    return err;
}

/* 0x436110: stop the output */
int galaxy_output_stop(void)
{
    if (!galaxy_output_stopped()) {
        timeKillEvent(gal_timer);
        timeEndPeriod(1);
        if (gal_ds) {
            IDirectSoundBuffer_Stop(gal_buffer_4daca0);
            IDirectSoundBuffer_Release(gal_buffer_4daca0);
            IDirectSoundBuffer_Release(gal_primary);
            IDirectSound_Release(gal_ds);
            gal_ds = NULL;
        } else {
            waveOutReset(gal_waveout);
            waveOutUnprepareHeader(gal_waveout, &gal_hdr, sizeof(WAVEHDR));
            waveOutClose(gal_waveout);
            gal_waveout = NULL;
        }
        gal_driver = NULL;
    }
    return 0;
}
