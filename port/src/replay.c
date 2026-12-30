/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* replay.c: lets tools/replay.py play the port tick by tick, as it does the original. port/tools/source.py puts a call of port_stop in three
 * functions of the game. Only with PORT_REPLAY=1. */
#include <SDL3/SDL.h>
#include "port.h"

/* at the unused end of the page of .data, where replay.py has them in the original too */
typedef struct {
    uint32_t enabled, mode, seq, ack, kind, unused;
    int64_t clock;
} Replay;
#define SHARED ((volatile Replay *)(game_memory + 0x4dc800 - GAME_MEMORY_START))

/* kind 1: a level starts (rnd_seed), 2: a tick (game_tick), 3: a frame is ready (screen_unlock) */
void port_stop(int kind)
{
    volatile Replay *r = SHARED;
    static int on = -1;
    uint32_t n;

    if (on < 0) {
        on = SDL_getenv("PORT_REPLAY") != NULL;
        if (on)
            r->enabled = 1;
    }
    if (!on || !(kind == 1 ? r->enabled : r->mode))
        return;
    r->kind = kind;
    n = r->seq + 1;
    SDL_MemoryBarrierRelease();
    r->seq = n;
    while (r->ack != n)
        SDL_CPUPauseInstruction();
    SDL_MemoryBarrierAcquire();
}

int replay_clock(int64_t *count)
{
    if (!SHARED->mode)
        return 0;
    *count = SHARED->clock;
    return 1;
}
