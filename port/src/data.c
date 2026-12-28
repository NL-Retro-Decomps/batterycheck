/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* data.c: the first values of the game's variables. They are the game's, so they come from the player's own Battery.exe. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"

#define EXE_SIZE 359936
#define EXE_CRC 0x674bbc94u

static uint32_t crc(const unsigned char *p, size_t n)
{
    uint32_t c = ~0u;

    while (n--) {
        c ^= *p++;
        for (int i = 0; i < 8; i++)
            c = c >> 1 ^ (0xedb88320u & -(c & 1));
    }
    return ~c;
}

#define AT(address) (game_memory + ((address) - GAME_MEMORY_START))

/* a pointer in the original's data points into the original's program: make it point to the same thing here */
static void set_pointer(uint32_t at, void *to)
{
    memcpy(AT(at), &to, 4);
}

int data_load(const char *exe, char *why, size_t size)
{
    FILE *f = files_open(exe, 0);
    unsigned char *b = malloc(EXE_SIZE + 1);
    size_t n;

    if (!f || !b) {
        snprintf(why, size, "%s is not in the folder %s.", exe, files_game());
        if (f)
            fclose(f);
        free(b);
        return 0;
    }
    n = fread(b, 1, EXE_SIZE + 1, f);
    fclose(f);
    if (n != EXE_SIZE || crc(b, n) != EXE_CRC) {
        snprintf(why, size, "This %s is not the version the port knows (17 April 1998, 359936 bytes).", exe);
        free(b);
        return 0;
    }
    memset(game_memory, 0, GAME_MEMORY_SIZE);
    memcpy(AT(0x446000), b + 0x45200, 0x19c4);          /* .rdata */
    memcpy(AT(0x448000), b + 0x46c00, 0xa200);          /* .data */
    free(b);
#define DATA(at, to) set_pointer(at, AT(to));
#define CODE(at, to) set_pointer(at, (void *)to);
#include "pointers.h"
    return 1;
}
