/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* libc.c: two functions of the original's C library whose results the player can see. port/tests/drawtest.c compares them with the original's. */
#include <stddef.h>
#include <string.h>

/* 0x440bf0: rand(); nothing in the game calls srand */
int port_rand(void)
{
    static unsigned int seed = 1;

    seed = seed * 214013 + 2531011;
    return seed >> 16 & 0x7fff;
}

static void swap(char *a, char *b, size_t size)
{
    if (a != b)
        while (size--) {
            char c = *a;

            *a++ = *b;
            *b++ = c;
        }
}

/* 0x4408b0: qsort. The order of items that are equal has to be the original's: colour_nearest (0x4110b0) takes the first of two colours that are
 * equally near, and the candidates are sorted by brightness only. Up to 8 items: the largest goes to the end, again and again. More: they are
 * split around the middle one. */
void port_qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *))
{
    char *first = base;

    while (count > 8) {
        char *last = first + (count - 1) * size, *up = first, *down = last + size;
        size_t left;

        swap(first + count / 2 * size, first, size);
        for (;;) {
            do
                up += size;
            while (up <= last && compare(up, first) <= 0);
            do
                down -= size;
            while (down > first && compare(down, first) >= 0);
            if (down < up)
                break;
            swap(up, down, size);
        }
        swap(first, down, size);
        left = (size_t)(down - first) / size;
        port_qsort(first, left, size, compare);
        count = up > last ? 0 : (size_t)(last - up) / size + 1;
        first = up;
    }
    for (; count > 1; count--) {
        char *last = first + (count - 1) * size, *most = first;

        for (char *p = first + size; p <= last; p += size)
            if (compare(p, most) > 0)
                most = p;
        swap(most, last, size);
    }
}

/* 0x4413d0 and memcpy: they are the same code in VC5's library, so the places may overlap. fast_memcpy (0x44b860) points to it, and has no result */
void port_copy(void *to, const void *from, unsigned int size)
{
    memmove(to, from, size);
}
