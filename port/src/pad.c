/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* pad.c: a gamepad or joystick, on SDL3. In a level the game asks for it itself, as joystick 1 of Windows. Its menus only know the keyboard, so
 * there a pad presses the keys. */
#include <SDL3/SDL.h>
#include "port.h"

extern int joystick_found;
extern char joystick_enabled;

/* the game's buttons (config_defaults, 0x408460), and two more that only press a key */
enum { FIRE = 1, JUMP = 2, PAUSE = 0x100, MENU = 0x10000, BACK = 0x20000 };
enum { UP = 0x100000, DOWN = 0x200000 };
#define FAR 16000                               /* where the game takes a stick for pushed (0x40f2a0) */

static SDL_Gamepad *pad;                        /* a pad whose buttons SDL knows */
static SDL_Joystick *stick;                     /* any other: its buttons as they are numbered */
static Uint64 asked;                            /* when the game last looked */

static int toward(int less, int more)
{
    return more ? 32767 : less ? -32768 : 0;
}

static int pad_read(int *x, int *y)
{
    static const struct { SDL_GamepadButton button; int is; } table[] = {
        { SDL_GAMEPAD_BUTTON_SOUTH, JUMP }, { SDL_GAMEPAD_BUTTON_WEST, FIRE }, { SDL_GAMEPAD_BUTTON_EAST, FIRE | BACK },
        { SDL_GAMEPAD_BUTTON_BACK, PAUSE }, { SDL_GAMEPAD_BUTTON_START, MENU },
    };
    int buttons = 0;

    *x = *y = 0;
    if (pad) {
        *x = toward(SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT), SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT));
        *y = toward(SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP), SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN));
        if (!*x)
            *x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
        if (!*y)
            *y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
        for (size_t i = 0; i < SDL_arraysize(table); i++)
            if (SDL_GetGamepadButton(pad, table[i].button))
                buttons |= table[i].is;
    } else if (stick) {
        Uint8 hat = SDL_GetJoystickHat(stick, 0);

        *x = toward(hat & SDL_HAT_LEFT, hat & SDL_HAT_RIGHT);
        *y = toward(hat & SDL_HAT_UP, hat & SDL_HAT_DOWN);
        if (!*x)
            *x = SDL_GetJoystickAxis(stick, 0);
        if (!*y)
            *y = SDL_GetJoystickAxis(stick, 1);
        for (int i = 0; i < 9 && i < SDL_GetNumJoystickButtons(stick); i++)
            if (SDL_GetJoystickButton(stick, i))
                buttons |= 1 << i;
        if (SDL_GetJoystickButton(stick, 9))            /* often called start */
            buttons |= MENU;
    }
    return buttons;
}

static void pad_find(void)
{
    int n = 0;
    SDL_JoystickID *all = SDL_GetJoysticks(&n);

    for (int i = 0; i < n && !pad && !stick; i++) {
        if (SDL_IsGamepad(all[i]))
            pad = SDL_OpenGamepad(all[i]);
        else
            stick = SDL_OpenJoystick(all[i]);
    }
    SDL_free(all);
    if ((pad || stick) && joystick_enabled)
        joystick_found = 1;                     /* what the game does at the start of a level (0x40f270), for one that comes later */
}

void pad_start(void)
{
    if (!SDL_getenv("PORT_REPLAY") && !SDL_InitSubSystem(SDL_INIT_GAMEPAD))
        SDL_Log("no gamepads: %s", SDL_GetError());
}

void pad_event(const SDL_Event *e)
{
    if (e->type == SDL_EVENT_JOYSTICK_REMOVED) {
        if (pad && !SDL_GamepadConnected(pad)) {
            SDL_CloseGamepad(pad);
            pad = NULL;
        }
        if (stick && !SDL_JoystickConnected(stick)) {
            SDL_CloseJoystick(stick);
            stick = NULL;
        }
    }
    if (e->type == SDL_EVENT_JOYSTICK_REMOVED || e->type == SDL_EVENT_JOYSTICK_ADDED)
        pad_find();
}

static void press(int vk, int extended)
{
    win_key(vk, extended, 1, 0);
    win_key(vk, extended, 0, 0);
}

/* the keys for what was pushed since the last time */
void pad_keys(void)
{
    static int before;
    int x, y, now, new;

    if (!joystick_enabled)
        return;
    now = pad_read(&x, &y);
    now |= y < -FAR ? UP : y > FAR ? DOWN : 0;
    new = now & ~before;
    before = now;
    if (new & MENU)
        press(0x1b, 0);
    if (joystick_found && SDL_GetTicks() - asked < 250)         /* in a level: the game looks every third tick, 23 times a second */
        return;
    if (new & UP)
        press(0x26, 1);
    if (new & DOWN)
        press(0x28, 1);
    if (new & BACK)
        press(0x1b, 0);
    else if (new & (FIRE | JUMP))
        press(0x0d, 0);
}

int pad_get(int *x, int *y, unsigned int *buttons)
{
    if (!pad && !stick)
        return 0;
    asked = SDL_GetTicks();
    *buttons = pad_read(x, y) & 0x1ff;
    return 1;
}

/* For tests: a pad that isn't there. bits: 1 to 0x40 the buttons A, B, X, Y, back, guide and start of SDL, 0x800 to 0x4000 (doubling) the cross: up, down, left, right */
void pad_test(int bits)
{
    static SDL_Joystick *made;

    if (!made) {
        SDL_VirtualJoystickDesc d;

        SDL_INIT_INTERFACE(&d);
        d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        d.naxes = SDL_GAMEPAD_AXIS_COUNT;
        d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        made = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&d));
    }
    for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; i++)
        SDL_SetJoystickVirtualButton(made, i, bits >> i & 1);
}
