/* masks.c: Level masks: what is solid.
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

/* 0x407990: test whether 16.16 point (x, y) hits a solid tile mask pixel (-2 if out of bounds) */
int mask_solid_at(int x, int y)
{
    int px, py, tx, ty, tile;

    px = x >> 16;
    py = y >> 16;
    tx = px >> 5;
    ty = py >> 5;
    if ((unsigned int)px > (unsigned int)cur_level.px_w || (unsigned int)py > (unsigned int)cur_level.px_h)
        return -2;
    tile = layer_words[layer_rows[ty][tx >> 2] * 4 + (tx & 3)];
    if (tile) {
        last_event = event_get(tx, ty);
        return (tile_mask[tile][py & 31] & (1 << (px & 31))) != 0;
    }
    return 0;
}

/* 0x407ba0: pixels from (x, y) down to the first solid one, looking h pixels far; 0 outside the level */
int mask_floor_distance(int x, int y, int h)
{
    int cur = y;
    int end = y + h;
    int hit = 0;
    int first = 1;
    int tx = x / 32;
    int bit = x & 31;
    int tile;

    if (tx < 0 || tx > cur_level.map_w) {
        last_event = 0;
        return 0;
    }
    do {
        int row = cur & 31;
        if (row == 0 || first) {
            int ty = cur / 32;
            if (ty >= 0 && ty <= cur_level.map_h)
                tile = layer_words[layer_rows[ty][tx >> 2] * 4 + (tx & 3)];
            else
                tile = 0;
            if (tile) {
                first = 0;
                last_event = event_get(tx, ty);
            }
        }
        if (tile)
            hit = (tile_mask[tile][row] & (1 << bit)) != 0;
        cur++;
    } while (!hit && cur <= end);
    return cur - y;
}

/* 0x407a40: is any pixel of the row (x..x+w, y) solid */
int mask_solid_row(int x, int w, int y)
{
    int cx = x;
    int hit = 0;
    int ty = y / 32;
    int row = y & 31;

    if (ty < 0 || ty > cur_level.map_h)
        return 0;
    do {
        int bit = cx & 31;
        int tx = cx / 32;
        int tile;
        if (tx >= 0 && tx <= cur_level.map_w)
            tile = layer_words[layer_rows[ty][tx >> 2] * 4 + (tx & 3)];
        else
            tile = 0;
        if (tile)
            last_event = event_get(tx, ty);
        if (bit + w >= 31) {
            if (tile)
                hit = (tile_mask[tile][row] & (0xffffffff << bit)) != 0;
            w = bit + w - 32;
            cx += 32 - bit;
        } else {
            int e = bit + w;
            if (bit == 0) {
                if (tile)
                    hit = (tile_mask[tile][row] & (0xffffffffu >> (31 - e))) != 0;
            } else {
                if (tile)
                    hit = (tile_mask[tile][row] & (0xffffffffu >> (31 - e)) & (0xffffffff << bit)) != 0;
            }
            w = 0;
        }
    } while (!hit && w > 0);
    return hit;
}
