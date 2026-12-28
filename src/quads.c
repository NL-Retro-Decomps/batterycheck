/* cflags: /O2 /FR */
/* quads.c: Textured quads.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it.
 *
 * /FR (browse information) does nothing to the code itself, but changes how many symbols the compiler numbers. Without it both
 * functions only match in a file with nearly the whole game. Not an option of the original: zlib stops matching with it (docs/MATCHING.md). */

#include <windows.h>
#include <commctrl.h>
/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#define NO_NUMBERS
#include "structs.h"
#include "particles.h"
#include "heap.h"
#include "sound.h"
#include "menu.h"
#include "stubs.h"
#include "display.h"
#include "files.h"
#include "window.h"
#include "screen.h"
#include "player.h"
#include "dialogs.h"
#include "input.h"
#include "objects.h"
#include "behaviours.h"
#include "startup.h"
#include "netnode.h"
#include "masks.h"
#include "level.h"
#include "layers.h"
#include "events.h"
#include "anims.h"
#include "helpers.h"

/* 0x417cc0: draw a textured quad (128 by 128 picture, colour 0 see-through)
 *
 * SPECULATIVE: num_in(tv >> 9) and the test on row + x. They leave no code; without the first the compiler adds the column before the row,
 * without the second the end of the flat half gets a jump more. What the original had there is unknown */
void quad_draw(Quad *q)
{
    int i, first, y, y0, y1, ly, ry, left, right, k, n, x, w;
    int lx, rx, u, v, dlx, drx, du, dv, tu, tv, dx, dy;
    unsigned char *row, *d, *data, *s, c;

    first = 0;
    y = q->v[0].y;
    for (i = 1; i < 4; i++) {
        if (q->v[i].y < y) {
            first = i;
            y = q->v[i].y;
        }
    }
    y0 = y / 65536;
    if (y0 >= screen_height)
        return;
    y = q->v[0].y;
    for (i = 1; i < 4; i++) {
        if (q->v[i].y > y)
            y = q->v[i].y;
    }
    y1 = y / 65536;
    if (y1 < 0)
        return;
    if (y1 > screen_height)
        y1 = screen_height;
    y = y0;
    row = (unsigned char *)(y0 * screen_pitch + screen_pixels);
    ly = y0 - 255;
    ry = y0 - 255;
    dx = q->dx;
    left = right = first;
    dy = q->dy;
    data = q->data;
    if (dy == 0) {
        do {
            if (y > ly) {
                k = left;
                left--;
                if (left < 0)
                    left += 4;
                ly = q->v[left].y / 65536;
                if (ly >= 0) {
                    lx = q->v[k].x;
                    u = q->v[k].u;
                    v = q->v[k].v;
                    n = ly - y;
                    if (n > 0)
                        dv = (q->v[left].v - v) / n;
                    x = lx >> 16;
                    if (x < 0)
                        u -= dx * x;
                }
            }
            if (y > ry) {
                k = right;
                right++;
                if (right >= 4)
                    right -= 4;
                ry = q->v[right].y / 65536;
                rx = q->v[k].x;
            }
            if (y >= 0) {
                x = lx >> 16;
                if (x < screen_width) {
                    w = (rx >> 16) - x;
                    if (w > 0) {
                        if (w + x > screen_width)
                            w = screen_width - x;
                        if (x < 0) {
                            w += x;
                            if (w < 0)
                                goto next1;
                            x = 0;
                        }
                        if (row + x)
                            d = row + x;
                        else
                            d = 0;
                        tu = u;
                        s = ((v >> 9) & 0x7f80) + data;
                        do {
                            c = s[(tu >> 16) & 0x7f];
                            if (c)
                                *d = c;
                            d++;
                            tu += dx;
                            w--;
                        } while (w > 0);
                    }
                }
            }
            next1:
            v += dv;
            y++;
            row += screen_pitch;
        } while (y < y1);
    } else {
        do {
            if (y > ly) {
                k = left;
                left--;
                if (left < 0)
                    left += 4;
                ly = q->v[left].y / 65536;
                if (ly >= 0) {
                    lx = q->v[k].x;
                    u = q->v[k].u;
                    v = q->v[k].v;
                    n = ly - y;
                    if (n > 0) {
                        dlx = q->v[left].x - lx;
                        if (dlx)
                            dlx /= n;
                        du = q->v[left].u - u;
                        if (du)
                            du /= n;
                        dv = (q->v[left].v - v) / n;
                    }
                }
            }
            if (y > ry) {
                k = right;
                right++;
                if (right >= 4)
                    right -= 4;
                ry = q->v[right].y / 65536;
                if (ry >= 0) {
                    rx = q->v[k].x;
                    n = ry - y;
                    if (n > 0) {
                        drx = q->v[right].x - rx;
                        if (drx)
                            drx /= n;
                    }
                }
            }
            if (y >= 0) {
                x = lx >> 16;
                if (x < screen_width) {
                    w = (rx >> 16) - x;
                    if (w > 0) {
                        tu = u;
                        tv = v;
                        if (w + x > screen_width)
                            w = screen_width - x;
                        if (x < 0) {
                            w += x;
                            if (w < 0)
                                goto next2;
                            tu -= dx * x;
                            tv -= dy * x;
                            x = 0;
                        }
                        d = row + x;
                        do {
                            if (tv < 0)
                                c = data[(tu >> 16) & 0x7f];
                            else
                                c = data[((tu >> 16) & 0x7f) + (num_in(tv >> 9) & 0x7f80)];
                            if (c)
                                *d = c;
                            d++;
                            tu += dx;
                            tv += dy;
                            w--;
                        } while (w > 0);
                    }
                }
            }
            next2:
            lx += dlx;
            u += du;
            v += dv;
            rx += drx;
            y++;
            row += screen_pitch;
        } while (y < y1);
    }
}

/* 0x418230: draw a textured quad (128 by 128 picture, colour 0 see-through) through the translucency table of its colour
 *
 * SPECULATIVE: num_in() and ptr_in(), tests without code as in its twin quad_draw; here also on dy and in both halves */
void quad_draw_translucent(Quad *q)
{
    int i, first, y, y0, y1, ly, ry, left, right, k, n, x, w;
    int lx, rx, u, v, dlx, drx, du, dv, tu, tv, dx, dy;
    unsigned char *row, *d, *data, *s, c, *lut;

    first = 0;
    y = q->v[0].y;
    for (i = 1; i < 4; i++) {
        if (q->v[i].y < y) {
            first = i;
            y = q->v[i].y;
        }
    }
    y0 = y / 65536;
    if (y0 >= screen_height)
        return;
    y = q->v[0].y;
    for (i = 1; i < 4; i++) {
        if (q->v[i].y > y)
            y = q->v[i].y;
    }
    y1 = y / 65536;
    if (y1 < 0)
        return;
    if (y1 > screen_height)
        y1 = screen_height;
    y = y0;
    row = (unsigned char *)(y0 * screen_pitch + screen_pixels);
    ly = y0 - 255;
    ry = y0 - 255;
    dx = q->dx;
    left = right = first;
    dy = num_in(q->dy);
    data = q->data;
    lut = trans_lut[q->colour];
    if (dy == 0) {
        do {
            if (y > ly) {
                k = left;
                left--;
                if (left < 0)
                    left += 4;
                ly = q->v[left].y / 65536;
                if (ly >= 0) {
                    lx = q->v[k].x;
                    u = q->v[k].u;
                    v = q->v[k].v;
                    n = ly - y;
                    if (n > 0)
                        dv = (q->v[left].v - v) / n;
                    x = lx >> 16;
                    if (x < 0)
                        u -= dx * x;
                }
            }
            if (y > ry) {
                k = right;
                right++;
                if (right >= 4)
                    right -= 4;
                ry = q->v[right].y / 65536;
                rx = q->v[k].x;
            }
            if (y >= 0) {
                x = lx >> 16;
                if (x < screen_width) {
                    w = (rx >> 16) - x;
                    if (w > 0) {
                        if (w + x > screen_width)
                            w = screen_width - x;
                        if (x < 0) {
                            w += x;
                            if (w < 0)
                                goto next1;
                            x = 0;
                        }
                        d = ptr_in(row + x);
                        tu = u;
                        s = ((v >> 9) & 0x7f80) + data;
                        do {
                            c = s[(tu >> 16) & 0x7f];
                            if (c)
                                *d = lut[c];
                            d++;
                            tu += dx;
                            w--;
                        } while (w > 0);
                    }
                }
            }
            next1:
            v += dv;
            y++;
            row += screen_pitch;
        } while (y < y1);
    } else {
        do {
            if (y > ly) {
                k = left;
                left--;
                if (left < 0)
                    left += 4;
                ly = q->v[left].y / 65536;
                if (ly >= 0) {
                    lx = q->v[k].x;
                    u = q->v[k].u;
                    v = q->v[k].v;
                    n = ly - y;
                    if (n > 0) {
                        dlx = q->v[left].x - lx;
                        if (dlx)
                            dlx /= n;
                        du = q->v[left].u - u;
                        if (du)
                            du /= n;
                        dv = (q->v[left].v - v) / n;
                    }
                }
            }
            if (y > ry) {
                k = right;
                right++;
                if (right >= 4)
                    right -= 4;
                ry = q->v[right].y / 65536;
                if (ry >= 0) {
                    rx = q->v[k].x;
                    n = ry - y;
                    if (n > 0) {
                        drx = q->v[right].x - rx;
                        if (drx)
                            drx /= n;
                    }
                }
            }
            if (y >= 0) {
                x = lx >> 16;
                if (x < screen_width) {
                    w = (rx >> 16) - x;
                    if (w > 0) {
                        tu = u;
                        tv = v;
                        if (w + x > screen_width)
                            w = screen_width - x;
                        if (x < 0) {
                            w += x;
                            if (w < 0)
                                goto next2;
                            tu -= dx * x;
                            tv -= dy * x;
                            x = 0;
                        }
                        d = ptr_in(row + x);
                        do {
                            if (tv < 0)
                                c = data[(tu >> 16) & 0x7f];
                            else
                                c = data[((tu >> 16) & 0x7f) + (num_in(tv >> 9) & 0x7f80)];
                            if (c)
                                *d = lut[c];
                            d++;
                            tu += dx;
                            tv += dy;
                            w--;
                        } while (w > 0);
                    }
                }
            }
            next2:
            lx += dlx;
            u += du;
            v += dv;
            rx += drx;
            y++;
            row += screen_pitch;
        } while (y < y1);
    }
}
