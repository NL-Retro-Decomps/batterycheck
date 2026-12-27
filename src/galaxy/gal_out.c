/* GALAXY: the sound output, through DirectSound or else waveOut */
#include "galaxy.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

#ifndef DSBCAPS_GLOBALFOCUS
#define DSBCAPS_GLOBALFOCUS 0x8000      /* DirectX 3 */
#endif

typedef HRESULT (WINAPI *DSCREATE)(GUID *, LPDIRECTSOUND *, IUnknown *);

extern HWAVEOUT gal_waveout_4dac50;
extern DSBCAPS gal_pcaps_4dac60;
extern WAVEHDR gal_hdr_4dac80;
extern LPDIRECTSOUNDBUFFER gal_buffer_4daca0;
extern unsigned int gal_timer_4daca4;
extern LPDIRECTSOUND gal_ds_4daca8;
extern LPDIRECTSOUNDBUFFER gal_primary_4dacb0;
extern HINSTANCE gal_dll_4dacb4;
extern WAVEFORMATEX gal_format_4dacc0;
extern DSCREATE gal_create_4dacd4;
extern DSBCAPS gal_bcaps_4dace0;
extern HGLOBAL gal_h_4dacf4;
extern DSCAPS gal_caps_4dad00;
extern DSBUFFERDESC gal_desc_4dad60;
extern int gal_ms_44e758;               /* how far to mix ahead */

/* the flags of the card from the format that was found; 0x80 is 8 bits */
#define SET_CARD_FLAGS() \
    gal_card_45b2d0.flags &= 4; \
    gal_card_45b2d0.flags |= gal_format_4dacc0.nChannels >> 1; \
    gal_card_45b2d0.flags |= (gal_format_4dacc0.wBitsPerSample >> 3) << 7; \
    gal_card_45b2d0.flags |= (gal_format_4dacc0.wBitsPerSample >> 3) & CF_16BIT

/* 0x4352a0: the timer with DirectSound */
void CALLBACK gal_timer_dsound(UINT id, UINT msg, DWORD user, DWORD x1, DWORD x2)
{
    void *p;
    DWORD n, play, write, size;
    HRESULT r;

    if (gal_on_45ce9b && !gal_busy_45b2c4) {
        gal_busy_45b2c4 = 1;
        if (!gal_started_44f2cd) {
            gal_started_44f2cd = 1;
            gal_played_45b2bc = gal_ahead_45b2b8;
        }
        size = gal_bcaps_4dace0.dwBufferBytes;
        r = IDirectSoundBuffer_Lock(gal_buffer_4daca0, 0, size, &p, &n, NULL, NULL, 0);
        if (r == DSERR_BUFFERLOST) {
            IDirectSoundBuffer_Restore(gal_buffer_4daca0);
            IDirectSoundBuffer_Play(gal_buffer_4daca0, 0, 0, DSBPLAY_LOOPING);
            r = IDirectSoundBuffer_Lock(gal_buffer_4daca0, 0, size, &p, &n, NULL, NULL, 0);
        }
        if (!r) {
            IDirectSoundBuffer_GetCurrentPosition(gal_buffer_4daca0, &play, &write);
            play &= ~(gal_format_4dacc0.nBlockAlign - 1);
            write &= ~(gal_format_4dacc0.nBlockAlign - 1);
            write = (write + gal_format_4dacc0.nAvgBytesPerSec * gal_ms_44e758 / 1000) % size;
            write &= ~(gal_format_4dacc0.nBlockAlign - 1);
            if (play >= gal_played_45b2bc) {
                galaxy_437e7f(gal_mix_4dacac + gal_played_45b2bc, (play - gal_played_45b2bc) / gal_format_4dacc0.nBlockAlign);
                memcpy((char *)p + gal_played_45b2bc, gal_mix_4dacac + gal_played_45b2bc, play - gal_played_45b2bc);
            } else {
                galaxy_437e7f(gal_mix_4dacac + gal_played_45b2bc, (size - gal_played_45b2bc) / gal_format_4dacc0.nBlockAlign);
                galaxy_437e7f(gal_mix_4dacac, play / gal_format_4dacc0.nBlockAlign);
                memcpy((char *)p + gal_played_45b2bc, gal_mix_4dacac + gal_played_45b2bc, size - gal_played_45b2bc);
                memcpy(p, gal_mix_4dacac, play);
            }
            gal_played_45b2bc = play;
            if (write >= gal_ahead_45b2b8) {
                galaxy_437eea(gal_mix_4dacac + gal_ahead_45b2b8, (write - gal_ahead_45b2b8) / gal_format_4dacc0.nBlockAlign);
                memcpy((char *)p + gal_ahead_45b2b8, gal_mix_4dacac + gal_ahead_45b2b8, write - gal_ahead_45b2b8);
            } else {
                galaxy_437eea(gal_mix_4dacac + gal_ahead_45b2b8, (size - gal_ahead_45b2b8) / gal_format_4dacc0.nBlockAlign);
                galaxy_437eea(gal_mix_4dacac, write / gal_format_4dacc0.nBlockAlign);
                memcpy((char *)p + gal_ahead_45b2b8, gal_mix_4dacac + gal_ahead_45b2b8, size - gal_ahead_45b2b8);
                memcpy(p, gal_mix_4dacac, write);
            }
            gal_ahead_45b2b8 = write;
            IDirectSoundBuffer_Unlock(gal_buffer_4daca0, p, n, NULL, 0);
        }
        gal_busy_45b2c4--;
    }
}

/* 0x4355a0: the timer with waveOut */
void CALLBACK gal_timer_waveout(UINT id, UINT msg, DWORD user, DWORD x1, DWORD x2)
{
    DWORD write, play, lag, size;
    MMTIME t;

    if (gal_on_45ce9b && !gal_busy_45b2c4) {
        gal_busy_45b2c4 = 1;
        if (!gal_started_44f2cd) {
            gal_played_45b2bc = gal_ahead_45b2b8;
            gal_started_44f2cd = 1;
        }
        size = gal_hdr_4dac80.dwBufferLength;
        t.wType = TIME_BYTES;
        if (!waveOutGetPosition(gal_waveout_4dac50, &t, sizeof(t))) {
            lag = (gal_format_4dacc0.nAvgBytesPerSec << 11) / 11025;
            t.u.cb &= ~(gal_format_4dacc0.nBlockAlign - 1);
            play = (t.u.cb - lag) % size;
            write = ((t.u.cb + lag) % size + gal_ms_44e758 * gal_format_4dacc0.nAvgBytesPerSec / 1000) % size;
            write &= ~(gal_format_4dacc0.nBlockAlign - 1);
            if (play >= gal_played_45b2bc) {
                galaxy_437e7f(gal_mix_4dacac + gal_played_45b2bc, (play - gal_played_45b2bc) / gal_format_4dacc0.nBlockAlign);
            } else {
                galaxy_437e7f(gal_mix_4dacac + gal_played_45b2bc, (size - gal_played_45b2bc) / gal_format_4dacc0.nBlockAlign);
                galaxy_437e7f(gal_mix_4dacac, play / gal_format_4dacc0.nBlockAlign);
            }
            gal_played_45b2bc = play;
            if (write >= gal_ahead_45b2b8) {
                galaxy_437eea(gal_mix_4dacac + gal_ahead_45b2b8, (write - gal_ahead_45b2b8) / gal_format_4dacc0.nBlockAlign);
            } else {
                galaxy_437eea(gal_mix_4dacac + gal_ahead_45b2b8, (size - gal_ahead_45b2b8) / gal_format_4dacc0.nBlockAlign);
                galaxy_437eea(gal_mix_4dacac, write / gal_format_4dacc0.nBlockAlign);
            }
            gal_ahead_45b2b8 = write;
        }
        gal_busy_45b2c4--;
    }
}

/* 0x435770: get the memory for mixing, and look for DirectSound */
int galaxy_435770(void)
{
    if (!galaxy_43843d()) {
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
        gal_ds_4daca8 = NULL;
        gal_dll_4dacb4 = LoadLibrary("DSOUND.DLL");
        gal_create_4dacd4 = (DSCREATE)GetProcAddress(gal_dll_4dacb4, "DirectSoundCreate");
        gal_waveout_4dac50 = NULL;
        return 0;
    }
    return 1;
}

/* 0x435850: what can the sound card do? 0 is the best there is, 12 DirectSound, 13 waveOut, 14 no sound */
int galaxy_435850(int driver, int unused)
{
    WAVEFORMATEX format = { WAVE_FORMAT_PCM, 1, 22050, 22050, 1, 8, 0 };
    WAVEOUTCAPS caps;

    if (driver == 0 || driver == 12) {
        if (gal_create_4dacd4 && !gal_create_4dacd4(NULL, &gal_ds_4daca8, NULL)) {
            if (!IDirectSound_SetCooperativeLevel(gal_ds_4daca8, GetActiveWindow(), DSSCL_PRIORITY)) {
                gal_caps_4dad00.dwSize = sizeof(DSCAPS);
                IDirectSound_GetCaps(gal_ds_4daca8, &gal_caps_4dad00);
                if (!(gal_caps_4dad00.dwFlags & DSCAPS_EMULDRIVER)) {
                    memset(&gal_desc_4dad60, 0, sizeof(DSBUFFERDESC));
                    gal_desc_4dad60.dwSize = sizeof(DSBUFFERDESC);
                    gal_desc_4dad60.dwFlags = DSBCAPS_PRIMARYBUFFER;
                    gal_desc_4dad60.dwBufferBytes = 0;
                    gal_desc_4dad60.lpwfxFormat = NULL;
                    if (!IDirectSound_CreateSoundBuffer(gal_ds_4daca8, &gal_desc_4dad60, &gal_primary_4dacb0, NULL)) {
                        memset(&gal_desc_4dad60, 0, sizeof(DSBUFFERDESC));
                        gal_desc_4dad60.dwSize = sizeof(DSBUFFERDESC);
                        gal_desc_4dad60.dwFlags = DSBCAPS_GLOBALFOCUS;
                        gal_desc_4dad60.dwBufferBytes = format.nAvgBytesPerSec;
                        gal_desc_4dad60.lpwfxFormat = &format;
                        if (!IDirectSound_CreateSoundBuffer(gal_ds_4daca8, &gal_desc_4dad60, &gal_buffer_4daca0, NULL)) {
                            if (!IDirectSoundBuffer_Play(gal_buffer_4daca0, 0, 0, DSBPLAY_LOOPING)) {
                                memset(&gal_card_45b2d0, 0, sizeof(Card));
                                gal_card_45b2d0.driver = 12;
                                if (gal_caps_4dad00.dwFlags & DSCAPS_PRIMARYSTEREO)
                                    gal_card_45b2d0.flags |= CF_STEREO;
                                if (gal_caps_4dad00.dwFlags & DSCAPS_PRIMARY16BIT)
                                    gal_card_45b2d0.flags |= CF_16BIT;
                                gal_card_45b2d0.memory = gal_caps_4dad00.dwTotalHwMemBytes;
                                IDirectSoundBuffer_Stop(gal_buffer_4daca0);
                                IDirectSoundBuffer_Release(gal_buffer_4daca0);
                                IDirectSoundBuffer_Release(gal_primary_4dacb0);
                                IDirectSound_Release(gal_ds_4daca8);
                                gal_ds_4daca8 = NULL;
                                return 0;
                            }
                            IDirectSoundBuffer_Release(gal_buffer_4daca0);
                        }
                        IDirectSoundBuffer_Release(gal_primary_4dacb0);
                    }
                }
            }
            IDirectSound_Release(gal_ds_4daca8);
            gal_ds_4daca8 = NULL;
        }
    }
    if (driver == 0 || driver == 13) {
        if (!waveOutGetDevCaps(WAVE_MAPPER, &caps, sizeof(caps))) {
            memset(&gal_card_45b2d0, 0, sizeof(Card));
            gal_card_45b2d0.driver = 13;
            if (caps.wChannels == 2)
                gal_card_45b2d0.flags |= CF_STEREO;
            if ((caps.dwFormats & 0xcc) || (caps.dwFormats & 0xc00))   /* one of the 16-bit formats */
                gal_card_45b2d0.flags |= CF_16BIT;
            return 0;
        }
    }
    if (driver == 0 || driver == 14) {
        memset(&gal_card_45b2d0, 0, sizeof(Card));
        gal_card_45b2d0.driver = 14;
        gal_card_45b2d0.flags = CF_STEREO | CF_16BIT;
        return 0;
    }
    return 14;
}

/* 0x435b10: give the memory back */
int galaxy_435b10(void)
{
    FreeLibrary(gal_dll_4dacb4);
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
int galaxy_435b90(HWND hwnd, int flags, int ms)
{
    WAVEFORMATEX format;
    int err;

    if (ms < 5)
        ms = 5;
    if (ms > 995)
        ms = 995;
    gal_ms_44e758 = ms;
    gal_card_45b2d0.flags = flags;
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 88200;
    format.nAvgBytesPerSec = 352800;
    format.nBlockAlign = 4;
    format.wBitsPerSample = 16;
    format.cbSize = 0;
    while (gal_rate_45cea0 < format.nSamplesPerSec - format.nSamplesPerSec / 4) {
        format.nSamplesPerSec /= 2;
        format.nAvgBytesPerSec /= 2;
    }
    gal_rate_45cea0 = format.nSamplesPerSec;
    format.nSamplesPerSec = gal_rate_45cea0 << 1;
    format.nAvgBytesPerSec <<= 1;
    /* halve the rate, then 16 bits, then stereo, until the card can do it */
    do {
        if (format.nSamplesPerSec == 11025) {
            if (format.wBitsPerSample == 16) {
                format.nBlockAlign >>= 1;
                format.nSamplesPerSec = gal_rate_45cea0;
                format.wBitsPerSample = 8;
                format.nAvgBytesPerSec = format.nBlockAlign * gal_rate_45cea0;
            } else {
                format.nChannels >>= 1;
                format.nSamplesPerSec = gal_rate_45cea0;
                format.wBitsPerSample <<= 1;
                format.nAvgBytesPerSec = format.nBlockAlign * gal_rate_45cea0;
            }
        } else {
            format.nSamplesPerSec >>= 1;
            format.nAvgBytesPerSec >>= 1;
        }
        if (!(gal_card_45b2d0.flags & CF_16BIT) && format.wBitsPerSample == 16)
            err = 1;
        else if (!(gal_card_45b2d0.flags & CF_STEREO) && format.nChannels == 2)
            err = 1;
        else
            err = waveOutOpen(NULL, WAVE_MAPPER, &format, 0, 0, WAVE_FORMAT_QUERY | WAVE_FORMAT_DIRECT);
    } while (err && format.nAvgBytesPerSec != 11025);
    if (err)
        return 15;
    gal_format_4dacc0 = format;
    if (hwnd && gal_create_4dacd4 && !gal_create_4dacd4(NULL, &gal_ds_4daca8, NULL)) {
        if (!IDirectSound_SetCooperativeLevel(gal_ds_4daca8, hwnd, DSSCL_PRIORITY)) {
            gal_caps_4dad00.dwSize = sizeof(DSCAPS);
            IDirectSound_GetCaps(gal_ds_4daca8, &gal_caps_4dad00);
            if (!(gal_caps_4dad00.dwFlags & DSCAPS_EMULDRIVER)) {
                memset(&gal_desc_4dad60, 0, sizeof(DSBUFFERDESC));
                gal_desc_4dad60.dwSize = sizeof(DSBUFFERDESC);
                gal_desc_4dad60.dwFlags = DSBCAPS_PRIMARYBUFFER;
                gal_desc_4dad60.dwBufferBytes = 0;
                gal_desc_4dad60.lpwfxFormat = NULL;
                if (!IDirectSound_CreateSoundBuffer(gal_ds_4daca8, &gal_desc_4dad60, &gal_primary_4dacb0, NULL)) {
                    if (!IDirectSoundBuffer_SetFormat(gal_primary_4dacb0, &gal_format_4dacc0)) {
                        gal_pcaps_4dac60.dwSize = sizeof(DSBCAPS);
                        IDirectSoundBuffer_GetCaps(gal_primary_4dacb0, &gal_pcaps_4dac60);
                        memset(&gal_desc_4dad60, 0, sizeof(DSBUFFERDESC));
                        gal_desc_4dad60.dwSize = sizeof(DSBUFFERDESC);
                        gal_desc_4dad60.dwFlags = DSBCAPS_GLOBALFOCUS;
                        gal_desc_4dad60.dwBufferBytes = gal_format_4dacc0.nAvgBytesPerSec;
                        gal_desc_4dad60.lpwfxFormat = &gal_format_4dacc0;
                        if (!IDirectSound_CreateSoundBuffer(gal_ds_4daca8, &gal_desc_4dad60, &gal_buffer_4daca0, NULL)) {
                            gal_bcaps_4dace0.dwSize = sizeof(DSBCAPS);
                            IDirectSoundBuffer_GetCaps(gal_buffer_4daca0, &gal_bcaps_4dace0);
                            if (!IDirectSoundBuffer_Play(gal_buffer_4daca0, 0, 0, DSBPLAY_LOOPING)) {
                                gal_rate_45cea0 = gal_format_4dacc0.nSamplesPerSec;
                                SET_CARD_FLAGS();
                                if (!galaxy_4385a3(hwnd, gal_card_45b2d0.flags, ms)) {
                                    gal_played_45b2bc = gal_ahead_45b2b8 =
                                        gal_ms_44e758 * gal_format_4dacc0.nAvgBytesPerSec / 1000 % gal_bcaps_4dace0.dwBufferBytes;
                                    timeBeginPeriod(1);
                                    gal_timer_4daca4 = timeSetEvent((unsigned int)gal_ms_44e758 / 2, 0, gal_timer_dsound, 0, TIME_PERIODIC);
                                    gal_driver_44e7c8 = "DirectSound output driver v4.0";
                                    return 0;
                                }
                            }
                            IDirectSoundBuffer_Release(gal_buffer_4daca0);
                        }
                    }
                    IDirectSoundBuffer_Release(gal_primary_4dacb0);
                }
            }
        }
        IDirectSound_Release(gal_ds_4daca8);
        gal_ds_4daca8 = NULL;
    }
    err = 12;
    if (!waveOutOpen(&gal_waveout_4dac50, WAVE_MAPPER, &gal_format_4dacc0, 0, 0, 0)) {
        memset(&gal_hdr_4dac80, 0, sizeof(WAVEHDR));
        memset(gal_mix_4dacac, (gal_format_4dacc0.wBitsPerSample & 8) << 4, gal_format_4dacc0.nAvgBytesPerSec);
        gal_hdr_4dac80.lpData = gal_mix_4dacac;
        gal_hdr_4dac80.dwBufferLength = gal_format_4dacc0.nAvgBytesPerSec;
        gal_hdr_4dac80.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
        gal_hdr_4dac80.dwLoops = -1;
        waveOutPrepareHeader(gal_waveout_4dac50, &gal_hdr_4dac80, sizeof(WAVEHDR));
        err = waveOutWrite(gal_waveout_4dac50, &gal_hdr_4dac80, sizeof(WAVEHDR));
        if (!err) {
            err = 5;
            gal_rate_45cea0 = gal_format_4dacc0.nSamplesPerSec;
            SET_CARD_FLAGS();
            if (!galaxy_4385a3(hwnd, gal_card_45b2d0.flags, ms)) {
                gal_played_45b2bc = gal_ahead_45b2b8 =
                    gal_ms_44e758 * gal_format_4dacc0.nAvgBytesPerSec / 1000 % gal_hdr_4dac80.dwBufferLength;
                timeBeginPeriod(1);
                gal_timer_4daca4 = timeSetEvent((unsigned int)gal_ms_44e758 / 2, 0, gal_timer_waveout, 0, TIME_PERIODIC);
                gal_driver_44e7c8 = "Windows Multimedia output driver 4.0";
                return 0;
            }
            waveOutReset(gal_waveout_4dac50);
        }
        waveOutClose(gal_waveout_4dac50);
        gal_waveout_4dac50 = NULL;
    }
    return err;
}

/* 0x436110: stop the output */
int galaxy_436110(void)
{
    if (!galaxy_43861d()) {
        timeKillEvent(gal_timer_4daca4);
        timeEndPeriod(1);
        if (gal_ds_4daca8) {
            IDirectSoundBuffer_Stop(gal_buffer_4daca0);
            IDirectSoundBuffer_Release(gal_buffer_4daca0);
            IDirectSoundBuffer_Release(gal_primary_4dacb0);
            IDirectSound_Release(gal_ds_4daca8);
            gal_ds_4daca8 = NULL;
        } else {
            waveOutReset(gal_waveout_4dac50);
            waveOutUnprepareHeader(gal_waveout_4dac50, &gal_hdr_4dac80, sizeof(WAVEHDR));
            waveOutClose(gal_waveout_4dac50);
            gal_waveout_4dac50 = NULL;
        }
        gal_driver_44e7c8 = NULL;
    }
    return 0;
}
