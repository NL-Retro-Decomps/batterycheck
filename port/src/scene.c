/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* scene.c: --scene starts the game at an interesting place, for a film or to try something. Nothing here runs without that option. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../../src/structs.h"
#include "port.h"

extern Player players[];
extern Object *objects;
extern int object_count;
extern GameLevel cur_level;
extern int game_exit_state;
extern unsigned char charge_levels[], trigger_counts[];

/* A holder's scene puts him before that holder, on the side where space swaps the battery. dx and dy are pixels from the middle of the tile. */
typedef struct {
    const char *name, *level;
    int x, y, dx, dy, direction;                /* 0: the direction of the holder on that tile */
    int energy, full, empty, supers;
    unsigned char on[2];                        /* ids that are charged already */
    const char *text;
} Scene;

static const Scene scenes[] = {
#define HOLDER(name, level, x, y, text) { name, level, x, y, 0, -8, 0, ENERGY_FULL, 15, 0, 0, { 0, 0 }, text }
    { "charge", "binnen", 86, 43, -150, 0, 1, 500, 9, 0, 0, { 0, 0 }, "nearly empty: walk right into the charging gate" },
    { "freddy", "binnen", 159, 56, -150, 0, 1, ENERGY_FULL, 3, 12, 0, { 0, 0 }, "bring 12 empty batteries to Freddy the dragon" },
    HOLDER("lifts", "binnen", 78, 26, "space: three lifts set off"),
    HOLDER("stampers", "binnen", 160, 43, "space: a stamper pushes up; the conveyor belt is on the left"),
    HOLDER("crushers", "binnen", 190, 61, "space: the big stampers on the right"),
    HOLDER("tube", "binnen", 304, 35, "space, then walk right: the suction tube shoots him up"),
    HOLDER("pump", "binnen", 320, 74, "space: the pump fills the basin above, and the rafts rise"),
    { "suckers", "binnen", 280, 95, 0, 0, -1, ENERGY_FULL, 9, 0, 0, { 0, 0 }, "three energy-suckers in a row" },
    { "tv", "binnen", 87, 49, -120, 0, 1, ENERGY_FULL, 9, 0, 0, { 0, 0 }, "the boss watches from a television" },
    { "empty", "binnen", 207, 14, 0, 0, 1, 350, 9, 0, 0, { 0, 0 }, "his battery runs out in a few seconds" },
    { "rain", "rain", 79, 72, 0, 0, 1, ENERGY_FULL, 9, 0, 0, { 0, 0 }, "out in the rain" },
    HOLDER("umbrella", "rain", 70, 68, "space: a flying umbrella"),
    HOLDER("belts", "rain", 21, 69, "space: the conveyor belts"),
    HOLDER("machines", "rain", 244, 33, "space: belts, umbrellas and a stamper at once"),
    HOLDER("platform", "rain", 292, 51, "space: the flying platforms"),
    HOLDER("crush", "rain", 246, 62, "space: a stamper comes down on an energy-sucker"),
    { "swarm", "rain", 390, 44, -150, 0, 1, ENERGY_FULL, 9, 0, 0, { 0, 0 }, "24 red energy-suckers" },
    { "exit", "rain", 470, 70, -320, 0, 1, ENERGY_FULL, 9, 0, 3, { 0, 0 }, "the end of the second level, then the boss" },
    { "boss", "boss", 0, 11, 0, 0, 1, ENERGY_FULL, 0, 0, 3, { 0, 0 }, "the boss: three holders, each time the red button" },
    { "boss-finish", "boss", 18, 8, 0, -8, 0, ENERGY_FULL, 0, 0, 1, { 1, 2 }, "space, then the red button on the left (space again) beats him" },
};
#define COUNT ((int)(sizeof scenes / sizeof *scenes))

static Scene own;                               /* LEVEL,X,Y */
static char own_level[16];
static const Scene *scene;                      /* 0: no scenes */
static int wanted, ticks;

void scene_list(void)
{
    printf("Scenes:\n");
    for (int i = 0; i < COUNT; i++)
        printf("  %-12s %-7s %s\n", scenes[i].name, scenes[i].level, scenes[i].text);
    printf("  %-12s %-7s any of these\n  LEVEL,X,Y            a tile of binnen, rain or boss, like rain,228,27\n"
           "In the game: F5 the scene again, F6 the next one, F7 the one before.\n", "random", "");
}

/* the level to start with, or 0 when there is no such scene */
const char *scene_choose(const char *name)
{
    int x, y;

    if (strcmp(name, "random") == 0) {
        srand((unsigned)time(NULL));
        scene = &scenes[rand() % COUNT];
        printf("scene: %s, %s\n", scene->name, scene->text);
    }
    for (int i = 0; i < COUNT && !scene; i++)
        if (strcmp(name, scenes[i].name) == 0)
            scene = &scenes[i];
    if (!scene && sscanf(name, "%15[a-z],%d,%d", own_level, &x, &y) == 3
        && (strcmp(own_level, "binnen") == 0 || strcmp(own_level, "rain") == 0 || strcmp(own_level, "boss") == 0)) {
        own = (Scene){ name, own_level, x, y, 0, 0, 1, ENERGY_FULL, 15, 0, 3, { 0, 0 }, "" };
        scene = &own;
    }
    wanted = scene != NULL;
    return scene ? scene->level : NULL;
}

/* step 0: the scene again, 1 the next, -1 the one before. The level is loaded again, so that everything in it is as it was. */
void scene_again(int step)
{
    if (!scene)
        return;
    if (step)
        scene = scene == &own ? scenes : &scenes[(scene - scenes + step + COUNT) % COUNT];
    wanted = 2;
}

static void place(void)
{
    Player *p = &players[0];
    int x = (scene->x * 32 + 15 + scene->dx) << 16, y = (scene->y * 32 + 15 + scene->dy) << 16, direction = scene->direction;

    for (int i = 1; i < object_count && !scene->direction; i++) {
        Object *o = &objects[i];

        if (o->event == EVENT_BATTERY_HOLDER && o->x >> 21 == scene->x && abs((o->y >> 16) - scene->y * 32 - 11) < 32) {
            direction = o->direction;
            x = o->x - direction * (48 << 16);
        }
    }
    p->x = p->start_x = x;
    p->y = p->start_y = y;
    p->xspeed = p->yspeed = 0;
    if (direction)
        p->direction = direction;
    p->energy = scene->energy;
    p->full_batteries = scene->full;
    p->empty_batteries = scene->empty;
    p->super_batteries = scene->supers;
    p->lives = 5;
    p->fly_cheat = 0;
    p->view_snap = 1;
    p->blink_ticks = 0;                         /* the original lets him flicker for three seconds */
    for (int i = 0; i < 2; i++)
        if (scene->on[i]) {
            charge_levels[scene->on[i]] = 255;
            trigger_counts[scene->on[i]] = 1;
        }
}

/* port_stop's kinds: 1 a level starts, 2 a tick */
void scene_stop(int kind)
{
    if (!wanted)
        return;
    if (wanted == 2 && kind == 2) {
        snprintf(cur_level.name, sizeof cur_level.name, "%s.j2l", scene->level);
        game_exit_state = EXIT_LEVEL;
        wanted = 1;
        ticks = -1;                             /* what is left of the old level */
    } else if (kind == 1) {
        ticks = 0;
    } else if (kind == 2 && ticks >= 0) {
        place();                                /* the first time the holders don't know their direction yet */
        if (++ticks == 2)
            wanted = 0;
    }
}
