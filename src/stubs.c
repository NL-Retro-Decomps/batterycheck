/* stubs.c: Small helpers.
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

/* 0x401560: 0x401570 passes it an object index */
void nothing_401560(int n)
{
}

/* 0x40e970 */
int zero_40e970(void)
{
    return 0;
}

/* 0x41b130 */
int one_41b130(void)
{
    return 1;
}

/* 0x4264e0 */
int one_4264e0(void)
{
    return 1;
}

/* 0x4061a0: -1, 0 or 1 */
int sign(int x)
{
    if (x < 0)
        return -1;
    return x > 0;
}
