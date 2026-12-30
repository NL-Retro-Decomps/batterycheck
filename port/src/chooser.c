/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* chooser.c: a window that asks the player where the installed game is, and copies it once to a folder of our own. */
#include <SDL3/SDL.h>
#include "port.h"

#define ARCHIVE "https://archive.org/details/BATTERYCHECK"

/* the text is SDL's own small font, 8 by 8 pixels */
enum { WIDTH = 512, HEIGHT = 320, MARGIN = 13, COLUMNS = (WIDTH - 2 * MARGIN) / SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE };

static SDL_Renderer *renderer;
static Uint32 answer;                           /* the event with the chosen folder */

/* SDL may call this from another thread, so it only passes the answer on */
static void SDLCALL answered(void *user, const char *const *files, int filter)
{
    SDL_Event e;

    (void)user; (void)filter;
    SDL_zero(e);
    e.type = answer;
    e.user.code = files != NULL;
    e.user.data1 = !files ? SDL_strdup(SDL_GetError()) : *files ? SDL_strdup(*files) : NULL;
    SDL_PushEvent(&e);
}

/* text from y down; gives where the next goes */
static float text_draw(float y, const char *text)
{
    while (*text) {
        char line[COLUMNS + 1];
        size_t n = SDL_strlen(text);

        if (n > COLUMNS) {
            for (n = COLUMNS; n && text[n] != ' '; n--)
                ;
            if (!n)
                n = COLUMNS;                    /* a long path */
        }
        SDL_memcpy(line, text, n);
        line[n] = 0;
        SDL_RenderDebugText(renderer, MARGIN, y, line);
        y += 12;
        text += n;
        if (*text == ' ')
            text++;
    }
    return y + 8;
}

static void draw(int waiting, const char *message)
{
    float y = 40;

    SDL_SetRenderDrawColor(renderer, 0, 62, 62, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_SetRenderScale(renderer, 2, 2);
    SDL_RenderDebugText(renderer, MARGIN / 2.0f, MARGIN / 2.0f, "Battery Check");
    SDL_SetRenderScale(renderer, 1, 1);
    y = text_draw(y, "You need your own copy of the game, installed. No game files come with this program.");
    y = text_draw(y, "Choose the folder where it is installed: the one with Battery.exe in it. The game is copied from there, about 7 MB. "
                  "Your own folder stays as it is.");
    y = text_draw(y, "No copy? The Internet Archive keeps an image of the CD, with the installer: " ARCHIVE);
    y = text_draw(y, waiting ? "Choose the folder in the other window." : "A, Enter or a click: choose the folder");
    y = text_draw(y, "L: open the Internet Archive.   B or Escape: stop");
    SDL_SetRenderDrawColor(renderer, 255, 212, 0, 255);
    text_draw(y, message);
    SDL_SetRenderDrawColor(renderer, 190, 220, 220, 255);
    text_draw(HEIGHT - 42, "Based on the Battery Check decompilation by NL Retro Decomps");
    text_draw(HEIGHT - 30, "https://github.com/NL-Retro-Decomps/batterycheck");
    text_draw(HEIGHT - 18, "GPL-3.0-or-later, no warranty: LICENSE, NOTICE.md");
    SDL_RenderPresent(renderer);
}

int chooser_run(const char *to, const char *save)
{
    static char message[1536];
    SDL_Window *window = NULL;
    SDL_Gamepad *pad = NULL;
    int waiting = 0, done = 0, stopped = 0;

    if (!SDL_Init(SDL_INIT_VIDEO))
        return -1;
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);        /* the keyboard and the mouse work without it */
    answer = SDL_RegisterEvents(1);
    window = SDL_CreateWindow("Battery Check", WIDTH * 2, HEIGHT * 2, SDL_WINDOW_RESIZABLE);
    renderer = window ? SDL_CreateRenderer(window, SDL_SOFTWARE_RENDERER) : NULL;
    if (!renderer || !answer) {
        SDL_Quit();
        return -1;
    }
    SDL_SetRenderLogicalPresentation(renderer, WIDTH, HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    while (!done && !stopped) {
        SDL_Event e;
        int ask = 0;

        draw(waiting, message);
        if (!SDL_WaitEventTimeout(&e, 100))
            continue;
        if (e.type == answer) {
            char *text = e.user.data1;

            waiting = 0;
            if (!e.user.code)
                SDL_snprintf(message, sizeof message, "Can't open a window to choose a folder. Put this program in the folder of the game. (%s)",
                             text ? text : "");
            else if (text)
                done = files_copy_game(text, to, save, message, sizeof message);
            SDL_free(text);
        } else if (e.type == SDL_EVENT_QUIT) {
            stopped = 1;
        } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
            stopped = e.key.key == SDLK_ESCAPE;
            if (e.key.key == SDLK_L && !SDL_OpenURL(ARCHIVE))
                SDL_snprintf(message, sizeof message, "Can't open a browser: %s", SDL_GetError());
            ask = (e.key.key == SDLK_RETURN && !(e.key.mod & SDL_KMOD_ALT)) || e.key.key == SDLK_KP_ENTER;
        } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            ask = 1;
        } else if (e.type == SDL_EVENT_GAMEPAD_ADDED && !pad) {
            pad = SDL_OpenGamepad(e.gdevice.which);
        } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            stopped = e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST;
            ask = e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH;
        }
        if (ask && !waiting) {
            waiting = 1;
            message[0] = 0;
            SDL_ShowOpenFolderDialog(answered, NULL, window, NULL, false);
        }
    }
    SDL_CloseGamepad(pad);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();                                 /* the game starts it again for itself */
    return done;
}
