/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* video.c: the window, by SDL3. The game's picture is stretched to the window in its own proportions. */
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"

#define WM_CLOSE 0x0010
#define WM_ACTIVATEAPP 0x001c
#define WM_KILLFOCUS 0x0008
#define WM_CHAR 0x0102

#ifdef __EMSCRIPTEN__
#define WINDOW SDL_WINDOW_FILL_DOCUMENT        /* the whole page */
#else
#define WINDOW SDL_WINDOW_RESIZABLE
#endif

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static int width, height;               /* of the texture */
static uint32_t *picture;               /* the last one shown, for a screenshot */

/* For tests: PORT_KEYS=ms:vk,... presses keys (hexadecimal, as Windows numbers them) for 100 ms, PORT_PAD=ms:bits,... holds buttons of a
 * gamepad (hexadecimal, pad_test) until the next one, PORT_SHOTS=ms:file.bmp,... saves the game's
 * picture, PORT_EXIT=ms ends the program. */
typedef struct { Uint64 at; int down, vk, pad; char file[256]; } Event;
static Event events[1024];
static int event_count;

static int by_time(const void *a, const void *b)
{
    Uint64 x = ((const Event *)a)->at, y = ((const Event *)b)->at;

    return (x > y) - (x < y);
}

static void events_read(void)
{
    static const char *const names[4] = { "PORT_KEYS", "PORT_SHOTS", "PORT_EXIT", "PORT_PAD" };

    for (int kind = 0; kind < 4; kind++) {
        const char *s = SDL_getenv(names[kind]);

        while (s && *s && event_count < 1022) {
            char *end;
            Event *e = &events[event_count];

            e->at = SDL_strtoull(s, &end, 10);
            e->down = -1;
            if (*end == ':')
                end++;
            if (kind == 3) {
                e->vk = (int)SDL_strtol(end, &end, 16);
                e->pad = 1;
            } else if (kind == 0) {
                e->vk = (int)SDL_strtol(end, &end, 16);
                e->down = 1;
                events[++event_count] = *e;
                events[event_count].at += 100;
                events[event_count].down = 0;
            } else if (kind == 1) {
                size_t n = strcspn(end, ",");

                snprintf(e->file, sizeof e->file, "%.*s", (int)n, end);
                end += n;
            }
            event_count++;
            s = *end == ',' ? end + 1 : NULL;
        }
    }
    qsort(events, event_count, sizeof *events, by_time);
}

static void events_play(void)
{
    static int next;

    for (; next < event_count && events[next].at <= SDL_GetTicks(); next++) {
        Event *e = &events[next];

        if (e->pad) {
            pad_test(e->vk);
        } else if (e->down >= 0) {
            if (!replay_started())
                win_key(e->vk, e->vk >= 0x21 && e->vk <= 0x2e, e->down, 0);
        } else if (e->file[0]) {
            SDL_Surface *s = picture ? SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_ARGB8888, picture, width * 4) : NULL;

            if (!s || !SDL_SaveBMP(s, e->file))
                SDL_Log("no picture in %s: %s", e->file, SDL_GetError());
            SDL_DestroySurface(s);
        } else {
            exit(0);
        }
    }
}

int video_start(int fullscreen)
{
    events_read();
    if (!SDL_Init(SDL_INIT_VIDEO)
        || !SDL_CreateWindowAndRenderer("Battery Check", 640, 480, WINDOW | (fullscreen ? SDL_WINDOW_FULLSCREEN : 0), &window, &renderer))
        return 0;
    SDL_SetRenderVSync(renderer, SDL_getenv("PORT_REPLAY") ? 0 : 1);
    pad_start();
    atexit(video_stop);
    return 1;
}

void video_stop(void)
{
    SDL_Quit();
}

void video_size(int w, int h)
{
    if (w > 0 && h > 0 && !(SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED)))
        SDL_SetWindowSize(window, w, h);
}

void video_client(int *w, int *h)
{
    SDL_GetWindowSize(window, w, h);
}

void video_show(const void *pixels, int pitch, int w, int h, const uint32_t *colours)
{
    if (!texture || w != width || h != height) {
        SDL_DestroyTexture(texture);
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
        picture = realloc(picture, (size_t)w * h * 4);
        if (!texture || !picture) {
            video_message("Battery Check", SDL_GetError());
            exit(1);
        }
        width = w;
        height = h;
        SDL_SetRenderLogicalPresentation(renderer, w, h, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    }
    for (int y = 0; y < h; y++) {
        const unsigned char *s = (const unsigned char *)pixels + y * pitch;

        for (int x = 0; x < w; x++)
            picture[y * w + x] = colours[s[x]];
    }
    SDL_UpdateTexture(texture, NULL, picture, w * 4);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

void video_message(const char *title, const char *text)
{
    fprintf(stderr, "%s: %s\n", title, text);
    if (!SDL_getenv("PORT_QUIET"))
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, text, window);
}

/* the number Windows gives a key; *extended for those that its keyboard messages mark */
static int virtual_key(SDL_Scancode s, int *extended)
{
    static const struct { SDL_Scancode from; int vk, extended; } table[] = {
        { SDL_SCANCODE_BACKSPACE, 0x08, 0 }, { SDL_SCANCODE_TAB, 0x09, 0 }, { SDL_SCANCODE_RETURN, 0x0d, 0 },
        { SDL_SCANCODE_KP_ENTER, 0x0d, 1 }, { SDL_SCANCODE_LSHIFT, 0x10, 0 }, { SDL_SCANCODE_RSHIFT, 0x10, 0 },
        { SDL_SCANCODE_LCTRL, 0x11, 0 }, { SDL_SCANCODE_RCTRL, 0x11, 1 }, { SDL_SCANCODE_LALT, 0x12, 0 },
        { SDL_SCANCODE_RALT, 0x12, 1 }, { SDL_SCANCODE_PAUSE, 0x13, 0 }, { SDL_SCANCODE_CAPSLOCK, 0x14, 0 },
        { SDL_SCANCODE_ESCAPE, 0x1b, 0 }, { SDL_SCANCODE_SPACE, 0x20, 0 }, { SDL_SCANCODE_PAGEUP, 0x21, 1 },
        { SDL_SCANCODE_PAGEDOWN, 0x22, 1 }, { SDL_SCANCODE_END, 0x23, 1 }, { SDL_SCANCODE_HOME, 0x24, 1 },
        { SDL_SCANCODE_LEFT, 0x25, 1 }, { SDL_SCANCODE_UP, 0x26, 1 }, { SDL_SCANCODE_RIGHT, 0x27, 1 }, { SDL_SCANCODE_DOWN, 0x28, 1 },
        { SDL_SCANCODE_INSERT, 0x2d, 1 }, { SDL_SCANCODE_DELETE, 0x2e, 1 }, { SDL_SCANCODE_0, '0', 0 },
    };

    *extended = 0;
    if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z)
        return 'A' + (s - SDL_SCANCODE_A);
    if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_9)
        return '1' + (s - SDL_SCANCODE_1);
    if (s >= SDL_SCANCODE_F1 && s <= SDL_SCANCODE_F12)
        return 0x70 + (s - SDL_SCANCODE_F1);
    for (size_t i = 0; i < SDL_arraysize(table); i++)
        if (table[i].from == s) {
            *extended = table[i].extended;
            return table[i].vk;
        }
    return 0;
}

void video_events(void)
{
    SDL_Event e;
    int vk, extended;

    events_play();
    while (SDL_PollEvent(&e)) {
        pad_event(&e);
        switch (e.type) {
        case SDL_EVENT_QUIT:
            win_post(WM_CLOSE, 0, 0);
            break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            if (e.key.down && !e.key.repeat && e.key.scancode == SDL_SCANCODE_RETURN && e.key.mod & SDL_KMOD_ALT) {
                SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
                break;
            }
            vk = virtual_key(e.key.scancode, &extended);
            if (vk)
                win_key(vk, extended, e.key.down, e.key.repeat);
            if (e.key.down && e.key.key < 0x80)         /* what Windows makes a WM_CHAR of: the cheats */
                win_post(WM_CHAR, e.key.key, 0);
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            win_post(WM_KILLFOCUS, 0, 0);
            win_post(WM_ACTIVATEAPP, 0, 0);
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            win_post(WM_ACTIVATEAPP, 1, 0);
            break;
        }
    }
    pad_keys();
}
