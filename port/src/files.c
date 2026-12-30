/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* files.c: the two folders. Windows doesn't look at capitals in a file name, so a name is looked for without them. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"

#ifdef _WIN32
/* the names here are UTF-8, and fopen would take them for the code page of Windows */
static FILE *open_file(const char *path, const char *mode)
{
    wchar_t *p = (wchar_t *)SDL_iconv_string("UTF-16LE", "UTF-8", path, strlen(path) + 1);
    wchar_t m[3] = { mode[0], mode[1], 0 };
    FILE *f = p ? _wfopen(p, m) : NULL;

    SDL_free(p);
    return f;
}
#else
#define open_file fopen
#endif

static char game_folder[1024], save_folder[1024];

const char *files_game(void)
{
    return game_folder;
}

void files_init(const char *game, const char *save)
{
    snprintf(game_folder, sizeof game_folder, "%s", game);
    snprintf(save_folder, sizeof save_folder, "%s", save);
}

typedef struct { const char *want; char found[256]; } Search;

static SDL_EnumerationResult SDLCALL compare(void *user, const char *folder, const char *name)
{
    Search *s = user;

    (void)folder;
    if (SDL_strcasecmp(name, s->want) != 0)
        return SDL_ENUM_CONTINUE;
    snprintf(s->found, sizeof s->found, "%s", name);
    return SDL_ENUM_SUCCESS;
}

static int find(const char *folder, const char *name, char *path, size_t size)
{
    Search s = { name, "" };

    SDL_EnumerateDirectory(folder, compare, &s);
    if (!s.found[0])
        return 0;
    snprintf(path, size, "%s/%s", folder, s.found);
    return 1;
}

/* The game only names files of its own folder. A name with a folder in it is not followed: there is nothing of the game there. */
static int plain(const char *name)
{
    return name[0] && !strpbrk(name, "/\\:") && strcmp(name, "..") != 0 && strcmp(name, ".") != 0;
}

FILE *files_open(const char *name, int writing)
{
    char path[2048];

    if (!plain(name))
        return NULL;
    if (writing) {
        if (!find(save_folder, name, path, sizeof path)) {
            SDL_CreateDirectory(save_folder);
            snprintf(path, sizeof path, "%s/%s", save_folder, name);
        }
        return open_file(path, "wb");
    }
    if (find(save_folder, name, path, sizeof path) || find(game_folder, name, path, sizeof path))
        return open_file(path, "rb");
    return NULL;
}

int files_exists(const char *name)
{
    char path[2048];

    return plain(name) && (find(save_folder, name, path, sizeof path) || find(game_folder, name, path, sizeof path));
}
