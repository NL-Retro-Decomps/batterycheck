/* input.c: Input.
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

/* 0x41f9f0: the next byte of the key queue, 0 when empty */
char key_queue_pop(void)
{
    if (key_queue_read < key_queue_count)
        return key_queue[key_queue_read++ & 0xff];
    return 0;
}

/* 0x41fa20: the next word of the second queue, 0 when empty */
short key2_queue_pop(void)
{
    if (key2_queue_read < key2_queue_count)
        return key2_queue[key2_queue_read++ & 0xff];
    return 0;
}

/* 0x423a50: joystick n answers joyGetPos */
char joystick_present(UINT n)
{
    JOYINFO ji;

    if (!joystick_enabled)
        return 0;
    return joyGetPos(n, &ji) == JOYERR_NOERROR;
}

/* 0x40f270 */
void joystick_init(void)
{
    key_set = 1;
    if (joystick_present(0))
        joystick_found = 1;
}

/* 0x40f210: nonzero if either bound key for (key_set - 1, ctrl) is pressed */
int action_held(int unused, int ctrl)
{
    int s;
    int k;

    if (key_set) {
        s = key_set - 1;
        k = key_binds[(s << 4) + ctrl];
        if (k != 0 && k < 0x400 && keys_held[k])
            return 1;
        k = key_binds[(s << 4) + ctrl + 1];
        if (k != 0 && k < 0x400 && keys_held[k])
            return 1;
    }
    return 0;
}

/* 0x41f770: install WH_KEYBOARD hook and initialize key state table */
void keyboard_hook_install(void)
{
    int i;

    kbd_hook = SetWindowsHookExA(WH_KEYBOARD, (HOOKPROC)keyboard_hook, 0, GetCurrentThreadId());
    if (!kbd_hook)
        error_dialog("Could not obtain keyboard hook!");
    memset(keys_held, 0, 0x203);
    for (i = 2; i < 256; i++)
        keys_held[i] = (char)(((unsigned int)GetAsyncKeyState(i) >> 15) & 1);
    keys_held[0x200] = (char)(GetKeyState(VK_CAPITAL) & 1);
    keys_held[0x202] = (char)(GetKeyState(VK_SCROLL) & 1);
    keys_held[0x201] = (char)(GetKeyState(VK_NUMLOCK) & 1);
}

/* 0x423a80: poll joystick via joyGetPosEx, reset idle timers on movement/buttons */
unsigned char joystick_poll(int joy_id, JoyState *out)
{
    LARGE_INTEGER cnt;
    JOYINFOEX ji;

    if (!joystick_enabled)
        return 0;
    memset(&ji, 0, sizeof(ji));
    ji.dwSize = sizeof(ji);
    ji.dwFlags = 0xcaf;
    if (joyGetPosEx(joy_id, &ji) != 0)
        return 0;
    out->x = ji.dwXpos - 0x8000;
    out->y = ji.dwYpos - 0x8000;
    out->r = ji.dwRpos - 0x8000;
    out->z = ji.dwZpos - 0x8000;
    out->buttons = ji.dwButtons;
    if (abs(joy_prev[joy_id].x - out->x) >= 0x800 ||
        abs(joy_prev[joy_id].y - out->y) >= 0x800 ||
        joy_prev[joy_id].buttons != out->buttons) {
        unsigned int now;
        if (timer_qpc_ok) {
            QueryPerformanceCounter(&cnt);
            __asm {
                mov edx, cnt.HighPart
                mov eax, cnt.LowPart
                div timer_freq
                mov cnt.LowPart, eax
            }
            now = cnt.LowPart;
        } else {
            now = timeGetTime();
        }
        now -= timer_base_ms;
        ss_next = now + ss_timeout;
        pwr_next = now + pwr_timeout;
    }
    joy_prev[joy_id] = *out;
    return 1;
}

/* 0x424770: mouse message: scale the position to the screen, note moves and buttons, queue an event */
void mouse_message(unsigned int wParam, unsigned int lParam)
{
    unsigned char type = 0;
    int x = lParam & 0xffff;
    int y = lParam >> 16;
    int b = ((wParam >> 2) & 4) | (wParam & 3);

    if (!flag_453bd4) {
        int diff;
        int i;
        if (x != 0xffff && video_system == 4) {
            x = x * screen_width / (win_w + 1);
            y = y * screen_height / (win_h + 1);
        }
        mouse_buttons = b;
        if (x != mouse_x || y != mouse_y) {
            type = 1;
            mouse_x = x;
            mouse_y = y;
        }
        diff = b ^ mouse_prev;
        mouse_prev = b;
        for (i = 0; i < 3; i++) {
            if (diff & (1 << i)) {
                type = i * 2 - ((b >> i) & 1) + 3;
                break;
            }
        }
        if (type) {
            MouseEvent *e;
            if (mouse_head > mouse_tail && mouse_queue[(mouse_head - 1) & 0x3f].type == 1)
                mouse_head--;
            e = &mouse_queue[mouse_head & 0x3f];
            e->type = type;
            e->buttons = b;
            e->x = x;
            e->y = y;
            mouse_head++;
        }
    }
}

/* 0x40f100: is one of the two joystick bindings of an action held */
int joystick_action_held(int player, int action)
{
    int key;

    if (joystick_found) {
        JoyDev *j = &joy_devs[joystick_found];
        int s = joystick_found + 1;
        int buttons = joy_devs[joystick_found].buttons;
        key = key_binds[s * 16 + action];
        if (key >= 0x400) {
            if (key >= 0x800) {
                key -= 0x800;
                if ((buttons & key) == key)
                    return 1;
            } else {
                if (key == 0x401 && j->x == -1)
                    return 1;
                if (key == 0x402 && j->x == 1)
                    return 1;
                if (key == 0x403 && j->y == -1)
                    return 1;
                if (key == 0x404 && j->y == 1)
                    return 1;
            }
        }
        key = key_binds[s * 16 + action + 1];
        if (key >= 0x400) {
            if (key >= 0x800) {
                key -= 0x800;
                if ((buttons & key) == key)
                    return 1;
            } else {
                if (key == 0x401 && j->x == -1)
                    return 1;
                if (key == 0x402 && j->x == 1)
                    return 1;
                if (key == 0x403 && j->y == -1)
                    return 1;
                if (key == 0x404 && j->y == 1)
                    return 1;
            }
        }
    }
    return 0;
}

/* 0x41f810: keyboard hook: marks keys up and down, queues them for the game, Pause, Alt+F4 and Alt+Enter */
LRESULT CALLBACK keyboard_hook(int code, WPARAM wParam, LPARAM lParam)
{
    if (code < 0)
        return CallNextHookEx(kbd_hook, code, wParam, lParam);
    return key_in(wParam, lParam);
}
