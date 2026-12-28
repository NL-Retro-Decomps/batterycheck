/* screen.c: Screen, colours and screenshots.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "menu.h"
#include "particles.h"
#include "player.h"
#include "masks.h"
#include "screen.h"
#include "heap.h"
#include "dialogs.h"
#include "input.h"
#include "anims.h"
#include "startup.h"
#include "behaviours.h"
#include "sound.h"
#include "level.h"
#include "layers.h"
#include "stubs.h"
#include "events.h"
#include "objects.h"
#include "netnode.h"
#include "window.h"
#include "display.h"
#include "files.h"
#include "helpers.h"

/* 0x4271d0: frames per second: how many of the last 256 flips fell in the last 1000 ms
 * (the counting loop is assembly in the original too: an unrolled sbb chain) */
int fps_get(void)
{
    unsigned int t = time_ms() - 1000;
    unsigned int *p = flip_times;

    __asm {
        mov ebx, t
        mov eax, 256
        xor edx, edx
        mov esi, p
        lea edi, [esi + 1024]
    again:
        cmp [esi], ebx
        sbb eax, edx
        cmp [esi + 4], ebx
        sbb eax, edx
        cmp [esi + 8], ebx
        sbb eax, edx
        cmp [esi + 12], ebx
        sbb eax, edx
        cmp [esi + 16], ebx
        sbb eax, edx
        cmp [esi + 20], ebx
        sbb eax, edx
        cmp [esi + 24], ebx
        sbb eax, edx
        cmp [esi + 28], ebx
        sbb eax, edx
        add esi, 32
        cmp esi, edi
        jb again
        mov t, eax
    }
    return t;
}

/* 0x418a00: write 8-bit RLE-compressed PCX image with optional 256-color palette */
void pcx_write(char *name, void *pixels, int width, int height, int pitch, void *pal)
{
    File *f;
    unsigned char *row_ptr;
    int rows_left;
    PcxHdr hdr;
    unsigned char buf[0x1000];
    unsigned char *out;
    unsigned char *p;
    int rem;
    int run;
    int c;
    int i;

    out = buf;
    f = ((File *(*)(const char *, int))file_open_write)(name, 0);
    memset(&hdr, 0, sizeof(hdr));
    hdr.manuf = 10;
    hdr.version = 5;
    hdr.encoding = 1;
    hdr.bpp = 8;
    hdr.xmax = (unsigned short)(width - 1);
    hdr.ymax = (unsigned short)(height - 1);
    hdr.hdpi = (unsigned short)width;
    hdr.vdpi = (unsigned short)height;
    hdr.planes = 1;
    hdr.bytes_per_line = (unsigned short)width;
    file_write(f, &hdr, sizeof(hdr));

    for (rows_left = 0; rows_left < height; rows_left++) {
        p = (unsigned char *)pixels + rows_left * pitch;
        rem = width;
        while (rem != 0) {
            c = *p++;
            rem--;
            run = 1;
            while (rem > 0 && *p == c && run < 63) {
                p++;
                rem--;
                run++;
            }
            if (run != 1 || c >= 0xc0)
                *out++ = (unsigned char)(run + 0xc0);
            *out++ = (unsigned char)c;
            if (out - buf >= 0xc00) {
                file_write(f, buf, out - buf);
                out = buf;
            }
        }
    }

    if (pal) {
        unsigned char *pp = (unsigned char *)pal;
        *out++ = 12;
        for (i = 0; i < 256; i++) {
            memcpy(out, pp, 3);
            pp += 4;
            out += 3;
        }
    }
    file_write(f, buf, out - buf);
    file_close(f);
}

/* 0x40de80: the frame rate, at most 70, at the top left */
void fps_draw(void)
{
    char buf[32];
    int fps;

    fps = fps_get();
    if (fps > 70)
        fps = 70;
    sprintf(buf, "%2u", fps);
    figures_draw(0, 0, buf);
}

/* 0x40e390 */
void screen_clear(void)
{
    if (screen_lock(0)) {
        screen_fill(value_4c5434);
        screen_unlock(0);
        screen_present(0);
    }
}

/* 0x40ef40: lock backbuffer surface and store pixels/pitch */
char screen_lock(int unused)
{
    if (byte_45488d == 1) {
        SurfaceWrap *surf;
        if (tile_cache_on && hw_accel && !dword_4b00fc) {
            screen_lock_kind = 1;
            surf = (SurfaceWrap *)surface_get(1, 1);
        } else {
            screen_lock_kind = 2;
            surf = (SurfaceWrap *)surface_get(3, 0);
        }
        if (surface_lock(surf)) {
            screen_pixels = (int)surf->pixels;
            screen_pitch = surf->pitch;
            return 1;
        }
        return 0;
    }
    if (byte_45488d == 0) {
        screen_lock_kind = 3;
        return (char)surface_lock(0);
    }
    screen_lock_kind = 0;
    return 0;
}

/* 0x40f060: present/flip backbuffer */
void screen_present(int unused)
{
    BltArgs blt;

    if (byte_45488d == 1) {
        if (screen_lock_kind == 2) {
            SurfaceWrap *src = (SurfaceWrap *)surface_get(3, 0);
            SurfaceWrap *dst = (SurfaceWrap *)surface_get(1, 1);
            blt.dst = dst;
            blt.dst_rect = 0;
            blt.src = src;
            blt.src_rect = 0;
            blt.field_10 = 1;
            blt.field_14 = 0;
            if (video_system == 5)
                ((void (__fastcall *)(BltArgs *))blt_opaque)(&blt);
            else
                display_blit(&blt);
        }
        screen_flip();
    } else {
        display_blit(0);
    }
}

/* 0x40e2e0: fill backbuffer with byte color */
void screen_fill(int color)
{
    extern int screen_height;           /* 0x4db258 */

    if (screen_pitch == screen_width) {
        memset((void *)screen_pixels, color, screen_width * screen_height);
    } else {
        int stride = (screen_bpp >> 3) * screen_width;
        unsigned char *dst = (unsigned char *)screen_pixels;
        int y;

        for (y = 0; y < screen_height; y++) {
            memset(dst, color, stride);
            dst += screen_pitch;
        }
    }
}

/* 0x40efe0: unlock backbuffer surface */
unsigned char screen_unlock(int unused)
{
    void *surf;

    if (byte_45488d == 1) {
        if (screen_lock_kind == 1)
            surf = surface_get(1, 1);
        else if (screen_lock_kind == 2)
            surf = surface_get(3, 0);
        if (!surface_unlock(surf)) {
            log_printf("Could not unlock backbuffer");
            return 0;
        }
        screen_pixels = 0;
        screen_pitch = 0;
        return 1;
    }
    return surface_unlock(0);
}

/* 0x40e9f0: configure 1/2/3/4-player splitscreen viewport rectangles */
void viewports_setup(void)
{
    extern int screen_height;           /* 0x4db258 */
    int p;

    if (player_count == 1) {
        dword_4d7d00 = 0;
        dword_4d58e0 = 0;
        player_view_w = screen_width;
        player_view_h = screen_height;
        p = ((int (*)(int))zero_40e970)(1);
        players[p].vp_x = 0;
        players[p].vp_x0 = 0;
        players[p].vp_y = 0;
        players[p].vp_y0 = 0;
    } else if (player_count == 2) {
        if (!cur_level.split_vert) {
            player_view_w = screen_width;
            player_view_h = screen_height / 2;
            p = ((int (*)(int))zero_40e970)(1);
            players[p].vp_x = 0;
            players[p].vp_x0 = 0;
            players[p].vp_y = 0;
            players[p].vp_y0 = 0;
            p = ((int (*)(int))zero_40e970)(2);
            players[p].vp_x = 0;
            players[p].vp_x0 = 0;
            players[p].vp_y = screen_height / 2;
            players[p].vp_y0 = screen_height / 2;
        } else {
            player_view_w = screen_width / 2;
            player_view_h = screen_height;
            p = ((int (*)(int))zero_40e970)(1);
            players[p].vp_x = 0;
            players[p].vp_x0 = 0;
            players[p].vp_y = 0;
            players[p].vp_y0 = 0;
            p = ((int (*)(int))zero_40e970)(2);
            players[p].vp_x = screen_width / 2;
            players[p].vp_x0 = screen_width / 2;
            players[p].vp_y = 0;
            players[p].vp_y0 = 0;
        }
    } else {
        player_view_w = screen_width / 2;
        player_view_h = screen_height / 2;
        p = ((int (*)(int))zero_40e970)(1);
        players[p].vp_x = 0;
        players[p].vp_x0 = 0;
        players[p].vp_y = 0;
        players[p].vp_y0 = 0;
        p = ((int (*)(int))zero_40e970)(2);
        players[p].vp_x = player_view_w;
        players[p].vp_x0 = player_view_w;
        players[p].vp_y = 0;
        players[p].vp_y0 = 0;
        p = ((int (*)(int))zero_40e970)(3);
        players[p].vp_x = 0;
        players[p].vp_x0 = 0;
        players[p].vp_y = screen_height / 2;
        players[p].vp_y0 = screen_height / 2;
        if (player_count > 3) {
            p = ((int (*)(int))zero_40e970)(4);
            players[p].vp_x = player_view_w;
            players[p].vp_x0 = player_view_w;
            players[p].vp_y = screen_height / 2;
            players[p].vp_y0 = screen_height / 2;
        }
    }
}

/* 0x40ed10: register video callbacks and initialize video subsystem */
void video_init(void)
{
    VideoCfg cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.field_08 = 0;
    cfg.field_0c = 1;
    cfg.fn_18 = video_mode_wanted;
    cfg.fn_1c = video_set_mode;
    cfg.scale_mode = 3;
    cfg.fn_14 = video_set_default_mode;
    video_configure(&cfg);
    video_modes_list();
}

/* 0x418ba0: write 16-bit pixels as a 24-bit Targa file */
void tga_write(char *path, void *pixels, int w, int h, int pitch)
{
    File *f = ((File *(*)(const char *, int))file_open_write)(path, 0);
    TgaHdr hdr;
    unsigned char *line, *p;
    unsigned short *s;
    int x, y;

    memset(&hdr, 0, sizeof(hdr));
    hdr.type = 2;
    hdr.width = w;
    hdr.height = h;
    hdr.bpp = 24;
    file_write(f, &hdr, sizeof(hdr));
    line = malloc(w * 3);
    for (y = 0; y < h; y++) {
        s = (unsigned short *)((char *)pixels + (h - y - 1) * pitch);
        p = line;
        for (x = 0; x < w; x++) {
            unsigned int c = *s++;
            *p++ = (c >> blue_shift) << (8 - blue_bits);
            *p++ = (c >> green_shift) << (8 - green_bits);
            *p++ = (c >> red_shift) << (8 - red_bits);
        }
        file_write(f, line, w * 3);
    }
    free(line);
    file_close(f);
}

/* 0x40d290: a * b in 16.16 */
int fixmul(int a, int b)
{
    int r;

    __asm {
        mov eax, a
        imul b
        shrd eax, edx, 16
        mov r, eax
    }
    return r;
}

/* 0x40ec40: video mode filter callback */
int video_mode_wanted(void *arg)
{
    VideoMode38 *m = (VideoMode38 *)arg;
    extern int screen_height;           /* 0x4db258 */

    if (mode_option_set) {
        if (m->width == mode_option_w && m->height == mode_option_h && m->bpp == mode_option_bpp)
            return 1;
        return 0;
    }
    if (byte_452278) {
        if (m->width == screen_width && m->height == screen_height && m->bpp == screen_bpp)
            return 1;
        return 0;
    }
    if (m->width == 640 && m->bpp == 8)
        return 1;
    return 0;
}
