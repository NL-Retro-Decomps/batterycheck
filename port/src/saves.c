/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* saves.c: an object's behaviour in a saved game. The original writes the distance between two of its functions (0x41b240); the port writes the
 * same number, so that a saved game of one can be read by the other, and by a later version of the port. */
#include <stddef.h>

typedef void Behaviour(int);
#define BEHAVIOUR(address, name) extern Behaviour name;
#include "behaviour_list.h"
#undef BEHAVIOUR
extern void error_dialog(const char *f, ...);

static const struct { int number; Behaviour *function; } list[] = {
#define BEHAVIOUR(address, name) { address - 0x401560, name },
#include "behaviour_list.h"
};
#define COUNT (sizeof list / sizeof *list)

const void *saves_list(void)
{
    return list;
}

int saves_number(Behaviour *f)
{
    for (size_t i = 0; i < COUNT; i++)
        if (list[i].function == f)
            return list[i].number;
    error_dialog("An object does something that a saved game can't hold.");
    return 0;
}

Behaviour *saves_behaviour(int number)
{
    for (size_t i = 0; i < COUNT; i++)
        if (list[i].number == number)
            return list[i].function;
    error_dialog("The saved game is damaged.");
    return NULL;
}
