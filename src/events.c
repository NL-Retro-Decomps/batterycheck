/* events.c: Events: the level's event map.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "startup.h"
#include "dialogs.h"
#include "window.h"
#include "level.h"
#include "menu.h"
#include "player.h"
#include "objects.h"
#include "masks.h"
#include "events.h"
#include "particles.h"
#include "layers.h"
#include "anims.h"
#include "screen.h"
#include "display.h"
#include "input.h"
#include "sound.h"
#include "heap.h"
#include "files.h"
#include "netnode.h"
#include "stubs.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x408910: bits 8-9 of the word, as 0x00/0x40/0x80/0xc0 */
unsigned int event_difficulty(unsigned int x, unsigned int y)
{
    if (x < cur_level.map_w && y < cur_level.map_h)
        return (event_map_rows[y][x] >> 2) & 0xc0;
    return 0;
}

/* 0x408950: parameter field at bit 12 + pos, bits wide; bits < 0 reads it
 * signed. */
int event_param(unsigned int x, unsigned int y, int pos, int bits)
{
    unsigned int v;
    unsigned int m;

    pos += 12;
    if (x < cur_level.map_w && y < cur_level.map_h) {
        v = event_map_rows[y][x];
        if (bits < 0) {
            bits = -bits;
            m = 1 << bits;
            v = (v >> pos) & (m - 1);
            m >>= 1;
            if ((v & m) == m)
                return v - (1 << bits);
            return v;
        }
        return (v >> pos) & ((1 << bits) - 1);
    }
    return 0;
}

/* 0x4089d0: the event in the low byte */
unsigned int event_get(unsigned int x, unsigned int y)
{
    if (x < cur_level.map_w && y < cur_level.map_h)
        return event_map_rows[y][x] & 0xff;
    return 0;
}

/* 0x408a00: write the whole word */
void event_set(unsigned int x, unsigned int y, unsigned int word)
{
    if (x < cur_level.map_w && y < cur_level.map_h)
        event_map_rows[y][x] = word;
}

/* 0x408a30: spawn the object of one event cell, once (bit 11 marks it done).
 * Event 1 spawns only with bit 12 set; events below 32 never spawn here. */
void event_spawn(unsigned int x, unsigned int y)
{
    unsigned int word;
    int event;

    if (x < cur_level.map_w && y < cur_level.map_h) {
        word = event_map_rows[y][x];
        event = word & 0xff;
        if (event == 1) {
            if (word & 0x1000) {
                object_create((x << 21) + 0xf0000, (y << 21) + 0xf0000, event, 0x4000);
                event_set(x, y, word | 0x800);
            }
        } else if (event >= 32 && !(word & 0x800) && event_info[event].behavior) {
            object_create((x << 21) + 0xf0000, (y << 21) + 0xf0000, event, 0x4000);
            event_set(x, y, word | 0x800);
        }
    }
}

/* 0x408ad0: spawn every cell of the event map; logs "InitEvents w h" */
void events_init(int player)
{
    Player *p;
    int x;
    int y;

    log_printf("InitEvents %i %i", cur_level.map_w, cur_level.map_h);
    p = &players[player];
    for (x = 0; x < cur_level.map_w; x++)
        for (y = 0; y < cur_level.map_h; y++)
            event_spawn(x, y);
    p->field_0c0 = 0;
    p->field_0c4 = 0;
}
