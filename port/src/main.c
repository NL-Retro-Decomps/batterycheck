/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* main.c: options, the player's files, and then the original's WinMain. */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>          /* on Windows: the names on the command line in UTF-8 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"

extern char flag_453b58;
extern int game_WinMain(void *instance, void *previous, char *command_line, int show);

static const char help[] =
    "Battery Check\n\n"
    "  --game FOLDER   the folder with Battery.exe. It is only read. Without it: the current one, the program's own, or else the program\n"
    "                  asks for it once and copies the game to its own folder\n"
    "  --save FOLDER   where saved games and settings go; without it a folder of your own (--help names it)\n"
    "  --fullscreen    start on the whole screen; Alt+Enter switches\n"
    "  --scene NAME    start at an interesting place; --scene list names them. F5 starts it again, F6 and F7 go to the next and the last\n"
    "  --help          this text\n\n"
    "Anything else goes to the game as its own command line.\n\n"
    "Based on the Battery Check decompilation by NL Retro Decomps\n"
    "https://github.com/NL-Retro-Decomps/batterycheck\n"
    "Copyright (C) 2026 The batterycheck contributors. Licensed under GPL-3.0-or-later\n"
    "with section 7(b) attribution (see LICENSE and NOTICE.md). WITHOUT ANY WARRANTY.\n";

int main(int argc, char **argv)
{
    /* What the port doesn't have: DirectDraw, the network, the look at the processor and the crash dialog. */
    static char line[1024] = "-noddraw -noddrawwin -nonetwork -nocpucheck -noerrtrap";
    static char why[1536];
    const char *game = NULL, *save = NULL, *level = NULL;
    char *own = SDL_GetPrefPath("", "batterycheck");
    int fullscreen = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--game") == 0 && i + 1 < argc) {
            game = argv[++i];
        } else if (strcmp(argv[i], "--save") == 0 && i + 1 < argc) {
            save = argv[++i];
        } else if (strcmp(argv[i], "--fullscreen") == 0) {
            fullscreen = 1;
        } else if (strcmp(argv[i], "--scene") == 0) {
            const char *name = i + 1 < argc ? argv[++i] : "list";

            level = scene_choose(name);
            if (!level) {
                if (strcmp(name, "list") != 0)
                    fprintf(stderr, "There is no scene %s.\n", name);
                scene_list();
                return strcmp(name, "list") != 0;
            }
        } else if (strcmp(argv[i], "--help") == 0) {
            printf("%s\nSaved games: %s\n", help, own ? own : ".");
            return 0;
        } else {
            size_t n = strlen(line);

            snprintf(line + n, sizeof line - n, " %s", argv[i]);
        }
    }
    if (level)                                  /* the original's own way to start with a level, without its menu */
        snprintf(line + strlen(line), sizeof line - strlen(line), " %s", level);
    if (!save)
        save = own ? own : ".";
    files_init(game ? game : ".", save);
    if (!game && !files_exists("Battery.exe") && SDL_GetBasePath())
        files_init(SDL_GetBasePath(), save);
#ifndef __EMSCRIPTEN__                          /* there the page asks */
    if (!game && !files_exists("Battery.exe") && own) {
        static char copy[1024];

        snprintf(copy, sizeof copy, "%sGame", own);
        files_init(copy, save);
        if ((!files_has_game(copy) || !data_load("Battery.exe", why, sizeof why)) && !SDL_getenv("PORT_QUIET")) {
            if (chooser_run(copy, save) == 0)
                return 0;
            files_init(copy, save);
        }
    }
#endif
    if (!data_load("Battery.exe", why, sizeof why)) {
        size_t n = strlen(why);

        snprintf(why + n, sizeof why - n, "\nStart the port with --game and the folder of your copy of the game.");
        video_message("Battery Check", why);
        return 1;
    }
    flag_453b58 = 1;                            /* a processor with MMX: there the floor of the second level has other pixels (draw.c) */
    if (!video_start(fullscreen)) {
        video_message("Battery Check", SDL_GetError());
        return 1;
    }
    return game_WinMain(NULL, NULL, line, 1);
}
