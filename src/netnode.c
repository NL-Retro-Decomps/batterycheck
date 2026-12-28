/* netnode.c: Network.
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

/* 0x42d050: dispatch pending state-4 network node callbacks under mutex. It belongs to net.c (NetNode is NetSock there): taking its
   declarations out of this file changes the code of six functions further down */
void net_dispatch(void)
{
    if (!net_pending)
        return;
    WaitForSingleObject(net_mutex, INFINITE);
    for (;;) {
        NetNode *n = net_list;
        NetNode *found;
        while (n && n->next && n->state != 4)
            n = n->next;
        if (n->state == 4)
            found = n;
        else
            found = 0;
        if (!found)
            break;
        found->state = 3;
        ReleaseMutex(net_mutex);
        found->cb(found);
        WaitForSingleObject(net_mutex, INFINITE);
    }
    net_pending = 0;
    ReleaseMutex(net_mutex);
}
