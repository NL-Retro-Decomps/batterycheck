/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* registry.c: what the game keeps in the registry of Windows, in settings.txt in the folder of the saved games: a line "key|name=bytes" for each
 * value. */
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include "windows.h"
#include "port.h"

#define FILE_NAME "settings.txt"
typedef struct Value { char *key, *name; unsigned char *data; DWORD size; } Value;
static Value values[128];
static int count, changed, loaded;

static Value *find(const char *key, const char *name)
{
    for (int i = 0; i < count; i++)
        if (SDL_strcasecmp(values[i].key, key) == 0 && SDL_strcasecmp(values[i].name, name) == 0)
            return &values[i];
    return NULL;
}

static int put(const char *key, const char *name, const void *data, DWORD size)
{
    Value *v = find(key, name);
    unsigned char *copy = malloc(size + 1);

    if (!copy || (!v && count == (int)SDL_arraysize(values))) {
        free(copy);
        return 0;
    }
    memcpy(copy, data, size);
    if (!v) {
        v = &values[count++];
        v->key = SDL_strdup(key);
        v->name = SDL_strdup(name);
        v->data = NULL;
    }
    free(v->data);
    v->data = copy;
    v->size = size;
    return 1;
}

static void load(void)
{
    static char line[4096];
    FILE *f;

    if (loaded++ || !(f = files_open(FILE_NAME, 0)))
        return;
    while (fgets(line, sizeof line, f)) {
        char *name = strchr(line, '|'), *data = name ? strchr(name, '=') : NULL;
        unsigned char bytes[sizeof line / 2];
        unsigned int byte;
        DWORD n = 0;

        if (!data)
            continue;
        *name++ = *data++ = 0;
        while (sscanf(data, "%2x", &byte) == 1 && data[1]) {
            bytes[n++] = (unsigned char)byte;
            data += 2;
        }
        put(line, name, bytes, n);
    }
    fclose(f);
}

static void save(void)
{
    FILE *f;

    if (!changed || !(f = files_open(FILE_NAME, 1)))
        return;
    for (int i = 0; i < count; i++) {
        fprintf(f, "%s|%s=", values[i].key, values[i].name);
        for (DWORD k = 0; k < values[i].size; k++)
            fprintf(f, "%02x", values[i].data[k]);
        fputc('\n', f);
    }
    fclose(f);
    changed = 0;
}

/* a key that is open is a copy of its path */
LONG port_RegOpenKeyExA(HKEY root, LPCSTR path, DWORD c, DWORD d, HKEY *key)
{
    size_t n = strlen(path);

    (void)root; (void)c; (void)d;
    load();
    *key = 0;
    for (int i = 0; i < count && !*key; i++)
        if (SDL_strncasecmp(values[i].key, path, n) == 0 && (!values[i].key[n] || values[i].key[n] == '\\'))
            *key = (HKEY)SDL_strdup(path);
    return *key ? 0 : 2;
}
LONG port_RegCreateKeyExA(HKEY root, LPCSTR path, DWORD c, LPSTR d, DWORD e, DWORD f, void *g, HKEY *key, DWORD *i)
{
    (void)root; (void)c; (void)d; (void)e; (void)f; (void)g; (void)i;
    load();
    *key = (HKEY)SDL_strdup(path);
    return *key ? 0 : 8;
}
LONG port_RegQueryValueExA(HKEY key, LPCSTR name, DWORD *c, DWORD *type, BYTE *to, DWORD *size)
{
    Value *v = key ? find((const char *)key, name) : NULL;
    DWORD room = *size;

    (void)c;
    if (!v)
        return 2;
    *type = REG_BINARY;
    *size = v->size;
    if (v->size > room)
        return 234;
    memcpy(to, v->data, v->size);
    return 0;
}
LONG port_RegSetValueExA(HKEY key, LPCSTR name, DWORD c, DWORD type, const BYTE *from, DWORD size)
{
    Value *v = key ? find((const char *)key, name) : NULL;

    (void)c; (void)type;
    if (!key)
        return 6;
    if (v && v->size == size && memcmp(v->data, from, size) == 0)
        return 0;
    changed = 1;
    return put((const char *)key, name, from, size) ? 0 : 8;
}
LONG port_RegFlushKey(HKEY key) { (void)key; save(); return 0; }
LONG port_RegCloseKey(HKEY key) { save(); SDL_free((void *)key); return 0; }
