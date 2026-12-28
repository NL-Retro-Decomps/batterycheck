/* display.c: Display system: DirectDraw and GDI.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "masks.h"
#include "player.h"
#include "screen.h"
#include "particles.h"
#include "netnode.h"
#include "display.h"
#include "anims.h"
#include "startup.h"
#include "heap.h"
#include "sound.h"
#include "window.h"
#include "menu.h"
#include "dialogs.h"
#include "level.h"
#include "files.h"
#include "objects.h"
#include "input.h"
#include "stubs.h"
#include "layers.h"
#include "events.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x40edb0 */
void video_mode_error(VideoMode *m)
{
    error_fixable("Could not set video mode %ux%ux%u with %s\n\n"
                  "Make sure that this mode is supported by your adapter and that "
                  "drivers for your video board are properly installed. "
                  "If you have not installed DirectX, please do so.",
                  m->width, m->height, m->bpp, video_driver_name(m->driver));
}

/* 0x40ecd0: the mode, then the same with driver 0, else a fatal error */
int video_set_mode(VideoMode *m)
{
    if (!video_try_mode(m)) {
        m->driver = 0;
        if (!video_try_mode(m))
            video_mode_error(m);
    }
    if (!mode_option_set)
        viewports_setup();
    return 1;
}

/* 0x40ed70 */
int video_set_default_mode(void)
{
    VideoMode m;

    m = video_mode_default;
    if (video_system == 4)
        m.driver = 2;
    else
        m.driver = 1;
    video_set_mode(&m);
    return 0;
}

/* 0x426fb0: name of a video mode choice for the "Could not set video mode
 * (x, y) with %s" error (0x40edb0: the mode struct's driver byte at +0x1c).
 * 0 "Any compatible mode", 1 "Any windowed mode", 2 "Any fullscreen mode",
 * 4 "Window (DIB)", 5 "DirectDraw"; 3 and anything above 5: 0. Jump table
 * 0x426fe4, slots in value order, case bodies in source order 0, 1, 2,
 * default, 4, 5 (the default's body sits between case 2's and case 4's). */
const char *video_driver_name(int driver)
{
    switch (driver) {
    case 0:
        return "Any compatible mode";
    case 1:
        return "Any windowed mode";
    case 2:
        return "Any fullscreen mode";
    default:
        return 0;
    case 4:
        return "Window (DIB)";
    case 5:
        return "DirectDraw";
    }
}

/* 0x427b60: calls surface_create(p, video_system == 5) */
int surface_create_default(void *p)
{
    return surface_create(p, video_system == 5);
}

/* 0x428e20: call IDirectDrawSurface::IsLost (vtable +0x60) if DD surface active */
unsigned char surface_is_lost(void)
{
    void *s;

    if (!ddraw_object)
        return 0;
    if (!primary_surfaces)
        return 0;
    if (primary_surfaces->kind != 5)
        return 0;
    s = primary_surfaces->ddsurf;
    if (!s)
        return 0;
    return ((unsigned char (__stdcall **)(void *))(*(void ***)s))[0x18](s);
}

/* 0x4298e0: init 6 DDBLTFX structs and DirectDraw blitter callback pointers */
void dd_blitters_init(void)
{
    unsigned int i;

    for (i = 0; i < 6; i++) {
        memset(&dd_blt_fx[i], 0, sizeof(DdBltFx));
        dd_blt_fx[i].dwSize = sizeof(DdBltFx);
    }
    val_4db240 = 0;
    blt_opaque = dd_blt_opaque;
    blt_colorkey = dd_blt_colorkey;
    blt_alpha = dd_blt_alpha;
    val_4db254 = 0;
}

/* 0x4278e0: get surface pointer for kind 3 (0x454910) or kind 1 (0x454900) */
void *surface_get(int kind, int idx)
{
    if (kind == 3) {
        if (idx < offscreen_surface_count)
            return offscreen_surfaces[idx];
    } else if (kind == 1) {
        if (idx == 0 && video_system == 4)
            return primary_surfaces;
        if (idx < primary_surface_count)
            return (&primary_surfaces)[idx];
    }
    return 0;
}

/* 0x429af0: return 1 on DD_OK (0), else record DirectDraw error message and return 0 */
unsigned char ddraw_check(int hr)
{
    unsigned int i;

    if (hr == 0)
        return 1;
    if (!ddraw_err_silent) {
        for (i = 0; i < 96; i++)
            if (ddraw_errors[i].code == hr)
                break;
        if (i == 96) {
            sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
            ddraw_err_str = ddraw_err_buf;
            return 0;
        }
        ddraw_err_str = ddraw_errors[i].msg;
    }
    return 0;
}

/* 0x4277a0: DirectDraw WaitForVerticalBlank (vtable +0x58) */
void vblank_wait(void)
{
    int hr;
    unsigned int i;

    if (video_system == 5) {
        hr = ((int (__stdcall **)(void *, int, void *))(*(void ***)ddraw_object))[22](ddraw_object, 1, 0);
        if (hr != 0 && !ddraw_err_silent) {
            for (i = 0; i < 96; i++)
                if (ddraw_errors[i].code == hr)
                    break;
            if (i == 96) {
                sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
                ddraw_err_str = ddraw_err_buf;
                return;
            }
            ddraw_err_str = ddraw_errors[i].msg;
        }
    }
}

/* 0x429930: __fastcall DirectDraw Blt (DDBLT_WAIT, dd_blt_fx[1]) */
unsigned char __fastcall dd_blt_opaque(BltArgs *b)
{
    void *dst = b->dst->ddsurf;
    int hr;
    unsigned int i;

    hr = ((int (__stdcall **)(void *, RECT *, void *, RECT *, int, DdBltFx *))(*(void ***)dst))[5](
        dst, b->dst_rect, b->src->ddsurf, b->src_rect, 0x1000000, &dd_blt_fx[1]);
    if (hr == 0)
        return 1;
    if (!ddraw_err_silent) {
        for (i = 0; i < 96; i++)
            if (ddraw_errors[i].code == hr)
                break;
        if (i == 96) {
            sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
            ddraw_err_str = ddraw_err_buf;
            return 0;
        }
        ddraw_err_str = ddraw_errors[i].msg;
    }
    return 0;
}

/* 0x4299c0: __fastcall DirectDraw Blt (DDBLT_WAIT | DDBLT_KEYSRC, dd_blt_fx[2]) */
unsigned char __fastcall dd_blt_colorkey(BltArgs *b)
{
    void *dst = b->dst->ddsurf;
    int hr;
    unsigned int i;

    hr = ((int (__stdcall **)(void *, RECT *, void *, RECT *, int, DdBltFx *))(*(void ***)dst))[5](
        dst, b->dst_rect, b->src->ddsurf, b->src_rect, 0x1008000, &dd_blt_fx[2]);
    if (hr == 0)
        return 1;
    if (!ddraw_err_silent) {
        for (i = 0; i < 96; i++)
            if (ddraw_errors[i].code == hr)
                break;
        if (i == 96) {
            sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
            ddraw_err_str = ddraw_err_buf;
            return 0;
        }
        ddraw_err_str = ddraw_errors[i].msg;
    }
    return 0;
}

/* 0x429a50: __fastcall DirectDraw Blt (DDBLT_WAIT | DDBLT_ALPHA, dd_blt_fx[3]) */
unsigned char __fastcall dd_blt_alpha(BltArgs *b)
{
    void *dst = b->dst->ddsurf;
    int hr;
    unsigned int i;

    dd_blt_fx[3].field_40 = 8;
    dd_blt_fx[3].field_44 = 0x14;
    hr = ((int (__stdcall **)(void *, RECT *, void *, RECT *, int, DdBltFx *))(*(void ***)dst))[5](
        dst, b->dst_rect, b->src->ddsurf, b->src_rect, 0x1000002, &dd_blt_fx[3]);
    if (hr == 0)
        return 1;
    if (!ddraw_err_silent) {
        for (i = 0; i < 96; i++)
            if (ddraw_errors[i].code == hr)
                break;
        if (i == 96) {
            sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
            ddraw_err_str = ddraw_err_buf;
            return 0;
        }
        ddraw_err_str = ddraw_errors[i].msg;
    }
    return 0;
}

/* 0x426560: qsort order of video modes: by driver, then colour depth, then area, largest first */
int __cdecl video_mode_compare(const void *va, const void *vb)
{
    const VideoMode *a = va;
    const VideoMode *b = vb;

    if (a->driver != b->driver)
        return b->driver < a->driver ? -1 : 1;
    if (a->bpp != b->bpp)
        return b->bpp < a->bpp ? -1 : 1;
    if (a->width * a->height != b->width * b->height)
        return b->width * b->height < a->width * a->height ? -1 : 1;
    return 0;
}

/* 0x429310: call IDirectDrawSurface::Release (vtable +0x08) with inlined ddraw_check */
unsigned char dd_surface_release(SurfaceWrap *s)
{
    void *surf = s->ddsurf;
    int hr;
    unsigned int i;

    hr = ((int (__stdcall **)(void *))(*(void ***)surf))[2](surf);
    if (hr == 0)
        return 1;
    if (!ddraw_err_silent) {
        for (i = 0; i < 96; i++)
            if (ddraw_errors[i].code == hr)
                break;
        if (i == 96) {
            sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
            ddraw_err_str = ddraw_err_buf;
            return 0;
        }
        ddraw_err_str = ddraw_errors[i].msg;
    }
    return 0;
}

/* 0x4264f0: DirectDraw shutdown (releases ddobj_454930, ddraw_object, FreeLibrary(ddraw.dll)) */
void directdraw_shutdown(void)
{
    display_close(0);
    if (ddobj_454930) {
        ((int (__stdcall **)(void *))(*(void ***)ddobj_454930))[2](ddobj_454930);
        ddobj_454930 = 0;
    }
    if (ddraw_object) {
        if (((int (__stdcall **)(void *))(*(void ***)ddraw_object))[2](ddraw_object))
            ((int (__stdcall **)(void *))(*(void ***)ddraw_object))[2](ddraw_object);
        ddraw_object = 0;
    }
    if (hmod_ddraw) {
        FreeLibrary(hmod_ddraw);
        hmod_ddraw = 0;
    }
}

/* 0x4296e0: call IDirectDrawSurface::Unlock (vtable +0x80) with inlined ddraw_check */
unsigned char dd_surface_unlock(SurfaceWrap *s)
{
    int hr;
    unsigned int i;

    hr = ((int (__stdcall **)(void *, void *))(*(void ***)s->ddsurf))[0x20](s->ddsurf, s->pixels);
    if (hr != 0) {
        if (!ddraw_err_silent) {
            for (i = 0; i < 96; i++)
                if (ddraw_errors[i].code == hr)
                    break;
            if (i == 96) {
                sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
                ddraw_err_str = ddraw_err_buf;
                return 0;
            }
            ddraw_err_str = ddraw_errors[i].msg;
        }
        return 0;
    }
    return 1;
}

/* 0x429760: DirectDraw EnumDisplayModes callback */
int __stdcall dd_mode_callback(DdSurfaceDesc *desc, void *ctx)
{
    VideoMode38 *m;

    if (!(desc->pf_dwFlags & 0x40))
        return 1;
    if (desc->pf_dwRGBBitCount != 8 && desc->pf_dwRGBBitCount != 16 && desc->pf_dwRGBBitCount != 32)
        return 1;
    mode_count++;
    dd_modes = (VideoMode38 *)mem_resize(dd_modes, mode_count * sizeof(VideoMode38));
    m = &dd_modes[mode_count - 1];
    m->kind = 5;
    m->flag_1d = 1;
    m->flag_1e = 1;
    m->flag_1f = 0;
    m->width = desc->dwWidth;
    m->height = desc->dwHeight;
    m->bpp = (unsigned char)desc->pf_dwRGBBitCount;
    return 1;
}

/* 0x429800: query DirectDraw display mode and available video memory */
unsigned char dd_memory_query(unsigned int *out)
{
    DdSurfaceDesc ddsd;
    unsigned int caps;

    if (!ddraw_object)
        return 0;
    if (!byte_44c90c)
        return 0;
    memset(out, 0, 16);
    caps = 0x10004000;
    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    if (((int (__stdcall **)(void *, DdSurfaceDesc *))(*(void ***)ddraw_object))[0xc](ddraw_object, &ddsd) < 0)
        return 0;
    if (((int (__stdcall **)(void *, unsigned int *, unsigned int *, unsigned int *))(*(void ***)ddraw_object))[0x17](
            ddraw_object, &caps, &out[0], &out[1]) < 0)
        return 0;
    out[0] += ((ddsd.dwBackBufferCount + 1) * ddsd.dwWidth * ddsd.dwHeight * ddsd.pf_dwRGBBitCount) >> 3;
    caps = 0x20000000;
    ((int (__stdcall **)(void *, unsigned int *, unsigned int *, unsigned int *))(*(void ***)ddraw_object))[0x17](
        ddraw_object, &caps, &out[2], &out[3]);
    return 1;
}

/* 0x429610: IDirectDrawSurface::Lock (vtable +0x64) with DDLOCK_NOSYSLOCK fallback and inlined ddraw_check */
unsigned char dd_surface_lock(SurfaceWrap *s)
{
    void *surf = s->ddsurf;
    DdSurfaceDesc ddsd;
    int hr;
    unsigned int i;

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    hr = ((int (__stdcall **)(void *, void *, DdSurfaceDesc *, int, void *))(*(void ***)surf))[0x19](
        surf, 0, &ddsd, 0x801, 0);
    if (hr == (int)0x80070057)
        hr = ((int (__stdcall **)(void *, void *, DdSurfaceDesc *, int, void *))(*(void ***)surf))[0x19](
            surf, 0, &ddsd, 1, 0);
    if (hr != 0) {
        if (!ddraw_err_silent) {
            for (i = 0; i < 96; i++)
                if (ddraw_errors[i].code == hr)
                    break;
            if (i == 96) {
                sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
                ddraw_err_str = ddraw_err_buf;
                return 0;
            }
            ddraw_err_str = ddraw_errors[i].msg;
        }
        return 0;
    }
    s->pixels = ddsd.lpSurface;
    s->pitch = ddsd.lPitch;
    return 1;
}

/* 0x427640: compute RGB shift/bit-width fields from r/g/b masks */
void pixel_format_shifts(void)
{
    if (screen_bpp == 8) {
        red_mask = 0;
        green_mask = 0;
        blue_mask = 0;
        red_shift = 0;
        red_bits = 0;
        green_shift = 0;
        green_bits = 0;
        blue_shift = 0;
        blue_bits = 0;
        rgb_mode = 0;
    } else if (screen_bpp > 8) {
        unsigned int rm = rmask_src;
        unsigned int gm = gmask_src;
        unsigned int bm = bmask_src;
        unsigned int i, bit;

        red_mask = rm;
        green_mask = gm;
        blue_mask = bm;
        for (i = 0, bit = 1; i < 32; i++, bit <<= 1) {
            if ((rm & bit) == bit) {
                red_shift = i;
                break;
            }
        }
        for (; i < 32; i++, bit <<= 1) {
            if ((rm & bit) == 0) {
                red_bits = i - red_shift;
                break;
            }
        }
        for (i = 0, bit = 1; i < 32; i++, bit <<= 1) {
            if ((gm & bit) == bit) {
                green_shift = i;
                break;
            }
        }
        for (; i < 32; i++, bit <<= 1) {
            if ((gm & bit) == 0) {
                green_bits = i - green_shift;
                break;
            }
        }
        for (i = 0, bit = 1; i < 32; i++, bit <<= 1) {
            if ((bm & bit) == bit) {
                blue_shift = i;
                break;
            }
        }
        for (; i < 32; i++, bit <<= 1) {
            if ((bm & bit) == 0) {
                blue_bits = i - blue_shift;
                break;
            }
        }
        rgb_mode = (red_bits << 8) + (green_bits << 4) + blue_bits;
    }
}

/* 0x429380: attach DirectDraw backbuffer surfaces (1 and 2) to primary surface */
void dd_backbuffers_attach(VideoMode38 *m)
{
    void *primary = primary_surfaces->ddsurf;
    void *back1 = 0;
    void *back2 = 0;
    unsigned int caps;
    int hr;
    unsigned int i;

    if (m->flag_1e > 1) {
        caps = 4;
        hr = ((int (__stdcall **)(void *, unsigned int *, void **))(*(void ***)primary))[0xc](
            primary, &caps, &back1);
        if (hr != 0 && !ddraw_err_silent) {
            for (i = 0; i < 96; i++)
                if (ddraw_errors[i].code == hr)
                    break;
            if (i == 96) {
                sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
                ddraw_err_str = ddraw_err_buf;
            } else {
                ddraw_err_str = ddraw_errors[i].msg;
            }
        }
        (&primary_surfaces)[1]->ddsurf = back1;
        if (m->flag_1e > 2) {
            caps = 0x10;
            hr = ((int (__stdcall **)(void *, unsigned int *, void **))(*(void ***)back1))[0xc](
                back1, &caps, &back2);
            if (hr != 0 && !ddraw_err_silent) {
                for (i = 0; i < 96; i++)
                    if (ddraw_errors[i].code == hr)
                        break;
                if (i == 96) {
                    sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
                    ddraw_err_str = ddraw_err_buf;
                } else {
                    ddraw_err_str = ddraw_errors[i].msg;
                }
            }
            (&primary_surfaces)[2]->ddsurf = back2;
        }
    }
}

/* 0x427cd0: unlock, release, unlink, zero, and free a SurfaceWrap */
unsigned char surface_free(void *arg)
{
    SurfaceWrap *s = (SurfaceWrap *)arg;
    int hr;
    unsigned int i;

    if (!s)
        return 0;
    if (!s->kind)
        return 0;
    if (s->pixels) {
        if (s->kind == 5) {
            void *surf = s->ddsurf;
            hr = ((int (__stdcall **)(void *, void *))(*(void ***)surf))[0x20](surf, s->pixels);
            if (hr != 0 && !ddraw_err_silent) {
                for (i = 0; i < 96; i++)
                    if (ddraw_errors[i].code == hr)
                        break;
                if (i == 96) {
                    sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
                    ddraw_err_str = ddraw_err_buf;
                } else {
                    ddraw_err_str = ddraw_errors[i].msg;
                }
            }
        }
        s->pixels = 0;
        s->pitch = 0;
    }
    switch (s->kind) {
    case 4:
        break;
    case 5: {
        void *surf = s->ddsurf;
        hr = ((int (__stdcall **)(void *))(*(void ***)surf))[2](surf);
        if (hr != 0 && !ddraw_err_silent) {
            for (i = 0; i < 96; i++)
                if (ddraw_errors[i].code == hr)
                    break;
            if (i == 96) {
                sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
                ddraw_err_str = ddraw_err_buf;
            } else {
                ddraw_err_str = ddraw_errors[i].msg;
            }
        }
        break;
    }
    }
    if (s->extra_buf)
        mem_release(s->extra_buf);
    if ((ListNode *)s == surface_list) {
        surface_list = (ListNode *)s->next;
        if (surface_list)
            surface_list->prev = 0;
    } else {
        s->prev->next = s->next;
        if (s->next)
            s->next->prev = s->prev;
    }
    memset(s, 0, sizeof(SurfaceWrap));
    mem_release(s);
    return 1;
}

/* 0x429fc0: software surface-to-surface blit (BltArgs) */
unsigned char __fastcall soft_blt(BltArgs *a)
{
    SurfaceWrap *dst = a->dst;
    SurfaceWrap *src = a->src;
    RECT *dr = a->dst_rect;
    unsigned char *dp = (unsigned char *)dst->ddsurf;
    unsigned char *sp = (unsigned char *)src->ddsurf;
    int dpitch = dst->sw_pitch;
    int spitch = src->sw_pitch;
    unsigned char shift = (unsigned char)dst->bpp >> 4;
    int w, h;

    if (dr) {
        RECT *sr;
        w = (dr->right - dr->left) << shift;
        h = dr->bottom - dr->top;
        dp += dr->left << shift;
        if (dr->top)
            dp += dpitch * dr->top;
        sr = a->src_rect;
        sp += sr->left << shift;
        if (sr->top)
            sp += spitch * sr->top;
    } else {
        w = dst->width << shift;
        h = src->height;
        if (w == dpitch && dpitch == spitch) {
            fast_memcpy(dp, sp, h * w);
            return 1;
        }
    }
    while (h-- != 0) {
        memcpy(dp, sp, w);
        dp += dpitch;
        sp += spitch;
    }
    return 1;
}

/* 0x4265b0: enumerate, filter, and sort available DirectDraw and GDI video modes */
void video_modes_list(void)
{
    enum_video_modes_inline(mode_filter_cb);
}

/* 0x426ce0: apply VideoCfg settings and enumerate video modes */
unsigned char video_configure(VideoCfg *cfg)
{
    unsigned char *b = (unsigned char *)cfg;

    fullscreen_only = b[0];
    flag_4548b0 = b[1];
    flag_4548b4 = b[2];
    flag_4548b8 = b[3];
    flag_4548d8 = b[4];
    flag_4548bc = b[5];
    dword_4548c4 = cfg->field_08;
    dword_4548c8 = cfg->field_0c;
    window_scale_mode = cfg->scale_mode;
    mode_filter_cb = (int (__cdecl *)(VideoMode38 *))cfg->fn_18;
    switch_away_cb = cfg->fn_14;
    mode_change_cb = cfg->fn_1c;
    free_scale = 0;
    if (window_scale_mode == 1)
        free_scale = 1;
    enum_video_modes_inline(mode_filter_cb);
    menu_build();
    window_border_measure();
    window_resize();
    return 1;
}

/* 0x4283d0: handle alt-tab / minimize suspend and restore of DirectDraw + audio */
void display_switch_away(void)
{
    unsigned int t0;

    if (switch_away_cb) {
        ((void (*)(int))switch_away_cb)(0);
        return;
    }
    if (byte_45488d != 1 && !fullscreen_only) {
        if (byte_45488d == 0) {
            VideoMode m = video_mode_default;
            if (video_system == 4)
                m.driver = 2;
            else if (video_system == 5)
                m.driver = 1;
            if (mode_change_cb)
                ((void (*)(VideoMode *))mode_change_cb)(&m);
            else
                display_open(&m);
        }
        return;
    }
    suspend_flags |= 1;
    t0 = time_ms();
    flag_453bd4 = 1;
    if (ddraw_object && video_system == 5) {
        int hr;
        ShowWindow(main_window, SW_HIDE);
        SetWindowLongA(main_window, GWL_EXSTYLE, 0x300);
        hr = ((int (__stdcall **)(void *, HWND, int))(*(void ***)ddraw_object))[20](ddraw_object, main_window, 8);
        if (hr != 0 && !ddraw_err_silent) {
            unsigned int i;
            for (i = 0; i < 96; i++)
                if (ddraw_errors[i].code == hr)
                    break;
            if (i == 96) {
                sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
                ddraw_err_str = ddraw_err_buf;
            } else {
                ddraw_err_str = ddraw_errors[i].msg;
            }
        }
        ((int (__stdcall **)(void *))(*(void ***)ddraw_object))[10](ddraw_object);
    }
    ShowWindow(main_window, SW_SHOWMINIMIZED);
    suspend_flags &= ~1;
    flag_4548f4 = flag_45ce9b;
    if (flag_4548f4)
        galaxy_output_stop();
    message_wait(0x112, 0xf120, 0xfff0, 0, 0, 1);
    suspend_flags |= 2;
    if (video_system == 5) {
        SetWindowLongA(main_window, GWL_EXSTYLE, 8);
        ShowWindow(main_window, SW_RESTORE);
    }
    display_restore_lost(1);
    if (flag_4548f4)
        audio_output_start();
    flag_453bd4 = 0;
    suspend_flags &= ~2;
    timer_pause += time_ms() - t0;
}

/* 0x429190: create DirectDraw primary or offscreen surface for SurfaceWrap */
unsigned char dd_surface_create(SurfaceWrap *s, unsigned int back_count)
{
    DdSurfDesc108 ddsd;
    int hr;

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = 1;
    if (back_count == 0) {
        ddsd.dwWidth = s->width;
        ddsd.dwHeight = s->height;
        ddsd.dwFlags = 0x1007;
        ddsd.ddpf_size = 0x20;
        ddsd.ddsCaps = dd_caps[s->mem_type] | 0x40;
        ddsd.ddpf_flags = 0x40;
        ddsd.ddpf_bpp = s->bpp;
        if (s->bpp > 8) {
            ddsd.ddpf_r = s->r_mask;
            ddsd.ddpf_g = s->g_mask;
            ddsd.ddpf_b = s->b_mask;
            ddsd.ddpf_a = dd_alpha_mask;
        } else {
            ddsd.ddpf_flags = 0x60;
            ddsd.ddpf_r = 0;
            ddsd.ddpf_g = 0;
            ddsd.ddpf_b = 0;
        }
    }
    if (back_count != 0) {
        ddsd.ddsCaps = 0x200;
        if (back_count > 1) {
            ddsd.ddsCaps = 0x218;
            ddsd.dwFlags |= 0x20;
            ddsd.dwBackBufferCount = back_count - 1;
        }
    }
    hr = ((int (__stdcall **)(void *, DdSurfDesc108 *, void **, void *))(*(void ***)ddraw_object))[6](
        ddraw_object, &ddsd, &s->ddsurf, 0);
    {
        unsigned char ok = ddraw_check_in(hr);
        if (ok)
            s->kind = 5;
        return ok;
    }
}

/* 0x4294d0: update or create DirectDraw 8-bit palette and attach to primary surfaces */
void dd_palette_set(void)
{
    int hr;
    SurfaceWrap **p;

    if (!primary_surfaces || primary_surfaces->bpp != 8)
        return;
    if (dd_palette) {
        hr = ((int (__stdcall **)(void *, int, int, int, PALETTEENTRY *))(*(void ***)dd_palette))[6](
            dd_palette, 0, 0, 256, dd_pal_entries);
        ddraw_check_in(hr);
        return;
    }
    hr = ((int (__stdcall **)(void *, int, PALETTEENTRY *, void **, void *))(*(void ***)ddraw_object))[5](
        ddraw_object, 0x4c, dd_pal_entries, &dd_palette, 0);
    if (!ddraw_check_in(hr))
        return;
    p = &primary_surfaces;
    for (;;) {
        if (*p) {
            void *s = (*p)->ddsurf;
            hr = ((int (__stdcall **)(void *, void *))(*(void ***)s))[31](s, dd_palette);
            if (!ddraw_check_in(hr))
                return;
        }
        p++;
        if (p >= &primary_surfaces + 3)
            return;
    }
}

/* 0x4267f0: query DirectDraw hardware capability bitmask */
unsigned int directdraw_caps(int sys)
{
    unsigned int res = 0;

    if (sys == 4)
        return res;
    if (sys == 5) {
        unsigned int caps = 0;
        unsigned int hel[91];
        unsigned int hal[91];

        if (!ddraw_object)
            return 0;
        memset(hel, 0, sizeof(hel));
        memset(hal, 0, sizeof(hal));
        hel[0] = 0x16c;
        hal[0] = 0x16c;
        if (!ddraw_check_in(((int (__stdcall **)(void *, void *, void *))(*(void ***)ddraw_object))[11](ddraw_object, hal, hel)))
            return 0;
        if (!(hal[1] & 0x2000000))
            caps |= 1;
        if (hal[1] & 0x8000000)
            caps |= 2;
        if (hal[1] & 1)
            caps |= 4;
        if (hal[1] & 0x40)
            caps |= 8;
        if (hal[1] & 0x80)
            caps |= 0x10;
        if (hal[1] & 0x200)
            caps |= 0x20;
        if (hal[1] & 0x80000000)
            caps |= 0x40;
        if (hal[1] & 0x800000)
            caps |= 0x80;
        if (hal[2] & 0x200)
            caps |= 0x100;
        if (hal[2] & 0x800)
            caps |= 0x200;
        if (hal[2] & 0x1000)
            caps |= 0x400;
        res = caps;
    }
    return res;
}

/* 0x427b80: allocate and initialize a SurfaceWrap (software or DirectDraw) and push to list */
int __fastcall surface_create(void *p, unsigned char use_dd)
{
    SurfDescInit *desc = (SurfDescInit *)p;
    SurfDescInit d;
    SurfaceWrap *s;
    PixelFmt10 *pf;
    unsigned char mt;

    if (!desc->width || !desc->height)
        return 0;

    mt = 3;
    if (desc->mem_type)
        mt = desc->mem_type;
    d.mem_type = mt;
    d.width = desc->width;
    d.height = desc->height;
    pf = (PixelFmt10 *)&desc->bpp;
    if (!pf->bpp) {
        *(PixelFmt10 *)&d.bpp = dd_fmt;
    } else {
        *(PixelFmt10 *)&d.bpp = *pf;
    }

    if (use_dd) {
        s = (SurfaceWrap *)mem_alloc_zero(sizeof(SurfaceWrap));
        *(SurfDescInit *)s = d;
        if (!dd_surface_create(s, 0))
            return 0;
    } else {
        if (d.mem_type != 3)
            return 0;
        s = (SurfaceWrap *)mem_alloc_zero((((unsigned int)d.width * (unsigned int)d.height * d.bpp) >> 3) + 100);
        *(SurfDescInit *)s = d;
        s->ddsurf = (void *)(((unsigned int)((char *)s + 99)) & ~31);
        s->sw_pitch = ((unsigned int)d.width * d.bpp) >> 3;
        s->kind = *(unsigned int *)&video_system & 0xff;
    }
    s->pixels = 0;
    s->pitch = 0;
    if (surface_list) {
        ((SurfaceWrap *)surface_list)->prev = s;
        s->next = (SurfaceWrap *)surface_list;
    }
    surface_list = (ListNode *)s;
    return (int)s;
}

/* 0x427a80: unlock a surface (0: the screen) */
unsigned char surface_unlock(void *surf)
{
    SurfaceWrap *s = surf;

    if (!s) {
        if (!screen_pixels)
            return 0;
        surface_unlock(offscreen_surfaces[0]);
        screen_pixels = 0;
        screen_pitch = 0;
        return 1;
    }
    if (!s->pixels)
        return 0;
    if (s->kind == 5)
        ddraw_check_in(((int (__stdcall **)(void *, void *))(*(void ***)s->ddsurf))[32](s->ddsurf, s->pixels));
    s->pixels = 0;
    s->pitch = 0;
    return 1;
}

/* 0x427810: note the time of this flip and flip the primary surface */
int screen_flip(void)
{
    int hr;
    unsigned int ok;
    flip_times[flip_pos] = time_ms();
    if (++flip_pos == 256)
        flip_pos = 0;
    hr = ((int (__stdcall **)(void *, void *, int))(*(void ***)primary_surfaces->ddsurf))[11](primary_surfaces->ddsurf, 0, 1);
    if (hr == 0) { *(unsigned char *)&ok = 1; return ok & 0xff; }
    if (!ddraw_err_silent) {
        unsigned int i;
        for (i = 0; i < 96; i++)
            if (ddraw_errors[i].code == hr)
                break;
        if (i == 96) {
            sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
            ddraw_err_str = ddraw_err_buf;
            *(unsigned char *)&ok = 0; return ok & 0xff;
        }
        ddraw_err_str = ddraw_errors[i].msg;
        
    }
    *(unsigned char *)&ok = 0; return ok & 0xff;
}

/* 0x427e30: set a surface's source colour key */
unsigned char surface_set_colorkey(void *surf, int key)
{
    SurfaceWrap *s = surf;
    unsigned char ok = 0;
    int hr;

    if (s->ddsurf != (void *)0xdeadbeaf) {
        int ck[2];
        ck[0] = key;
        ck[1] = key;
        ok = ddraw_check_in(((int (__stdcall **)(void *, int, int *))(*(void ***)s->ddsurf))[29](s->ddsurf, 8, ck));
    }
    return ok;
}

/* 0x429b50: GDI present: stretch the back bitmap over the window and frame it */
unsigned char __fastcall gdi_present(BltArgs *blt)
{
    RECT rc;
    HDC dc = GetDC(main_window);
    HPALETTE old;

    SaveDC(dc);
    old = SelectPalette(dc, gdi_pal, 0);
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    SelectObject(dc, GetStockObject(BLACK_PEN));
    RealizePalette(dc);
    GetClientRect(main_window, &rc);
    rc.right--;
    rc.bottom--;
    StretchBlt(dc, 0, 0, rc.right, rc.bottom, gdi_dc, 0, 0, screen_width, screen_height, SRCCOPY);
    Rectangle(dc, rc.left - 1, rc.top - 1, rc.right + 1, rc.bottom + 1);
    RestoreDC(dc, -1);
    SelectPalette(dc, old, 0);
    ReleaseDC(main_window, dc);
    return 1;
}

/* 0x427940: lock a surface (0: the screen) and note its pixels and pitch */
unsigned char surface_lock(void *surf)
{
    SurfaceWrap *s = surf;
    DdSurfaceDesc sd;
    void *dd;
    int hr;

    if (!s) {
        if (screen_pixels)
            return 0;
        surface_lock(offscreen_surfaces[0]);
        screen_pixels = (int)((SurfaceWrap *)offscreen_surfaces[0])->pixels;
        screen_pitch = ((SurfaceWrap *)offscreen_surfaces[0])->pitch;
        return 1;
    }
    if (s->pixels)
        return 0;
    if (s->kind == 5) {
        dd = s->ddsurf;
        memset(&sd, 0, sizeof(sd));
        sd.dwSize = sizeof(sd);
        hr = ((int (__stdcall **)(void *, RECT *, DdSurfaceDesc *, int, HANDLE))(*(void ***)dd))[25](dd, 0, &sd, 0x801, 0);
        if (hr == E_INVALIDARG)
            hr = ((int (__stdcall **)(void *, RECT *, DdSurfaceDesc *, int, HANDLE))(*(void ***)dd))[25](dd, 0, &sd, 1, 0);
        if (hr != 0) {
    if (!ddraw_err_silent) {
        unsigned int i;
        for (i = 0; i < 96; i++)
            if (ddraw_errors[i].code == hr)
                break;
        if (i == 96) {
            sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
            ddraw_err_str = ddraw_err_buf;
            
        } else {
        ddraw_err_str = ddraw_errors[i].msg;
        return 0;
    } }
    return 0;
        }
        s->pixels = sd.lpSurface;
        s->pitch = sd.lPitch;
        return 1;
    }
    s->pixels = s->ddsurf;
    s->pitch = s->sw_pitch;
    return 1;
}

/* 0x428ca0: do blit b; 0: bring the back buffer to the screen, flipping when the system is 5 */
unsigned char display_blit(BltArgs *b)
{
    if (!b) {
        unsigned char flip;
        flip = video_system == 5;
        flip_blt.src = offscreen_surfaces[0];
        flip_blt.dst = surface_get_in(flip);
        if (flip) {
            unsigned char a = ((unsigned char (__fastcall *)(BltArgs *))blt_opaque)(&flip_blt);
            int ok = flip_in();
            a &= ok;
            return a;
        }
        flip_note_in();
        b = &flip_blt;
    }
    if (b->dst->ddsurf == (void *)0xdeadbeaf)
        return ((unsigned char (__fastcall *)(BltArgs *))blit_hook)(b);
    if (!(&val_4db240)[b->field_10])
        return 0;
    return ((unsigned char (__fastcall *)(BltArgs *))(&val_4db240)[b->field_10])(b);
}

/* 0x427000: set the 256 colours; the 20 system colours keep their places (system 4, or with keep = 1) */
void palette_set(void *colours, char keep)
{
    unsigned char (*pal)[4] = colours;
    HDC dc;
    HPALETTE old;
    int i;

    if (screen_pixels)
        return;
    for (i = 0; i < 256; i++) {
        log_pal.palPalEntry[i].peRed = pal[i][0];
        log_pal.palPalEntry[i].peGreen = pal[i][1];
        log_pal.palPalEntry[i].peBlue = pal[i][2];
    }
    if (video_system == 4 || keep == 1) {
        dc = GetDC(main_window);
        GetSystemPaletteEntries(dc, 0, 10, dd_pal_entries);
        GetSystemPaletteEntries(dc, 246, 10, &dd_pal_entries[246]);
        ReleaseDC(main_window, dc);
    }
    if (video_system == 4) {
        dc = GetDC(main_window);
        SetSystemPaletteUse(dc, SYSPAL_NOSTATIC);
        SetSystemPaletteUse(dc, SYSPAL_STATIC);
        ReleaseDC(main_window, dc);
        for (i = 0; i < 256; i++)
            dd_pal_entries[i].peFlags = i < 10 || i > 245 ? 0 : PC_NOCOLLAPSE;
        if (video_system == 4) {
            RGBQUAD rgb[256];
            SelectPalette(gdi_dc, 0, TRUE);
            if (gdi_pal)
                DeleteObject(gdi_pal);
            gdi_pal = CreatePalette(&log_pal);
            old = SelectPalette(gdi_dc, gdi_pal, FALSE);
            RealizePalette(gdi_dc);
            SelectPalette(gdi_dc, old, TRUE);
            for (i = 0; (unsigned int)i < 256; i++) {
                rgb[i].rgbRed = dd_pal_entries[i].peRed;
                rgb[i].rgbGreen = dd_pal_entries[i].peGreen;
                rgb[i].rgbBlue = dd_pal_entries[i].peBlue;
                rgb[i].rgbReserved = 0;
            }
            SetDIBColorTable(gdi_dc, 0, 256, rgb);
        }
    } else if (video_system == 5) {
        dd_palette_set();
    }
}

/* 0x40edf0: set video mode m, with two buffers or, if the card has the memory, three; no change when it is set already */
char video_try_mode(VideoMode *vm)
{
    VideoMode38 *m = (VideoMode38 *)vm;
    unsigned int mem[4];
    int ok;
    unsigned int caps;

    tile_cache_free();
    if (m->kind == 5 || m->kind == 2) {
        m->flag_1d = 1;
    } else {
        m->flag_1d = 0;
        m->flag_1f = 0;
        m->flag_1e = 0;
    }
    if (screen_width == m->width && screen_height == m->height && screen_bpp == m->bpp && video_driver_wanted == m->kind
        && byte_45488d == m->flag_1d && byte_45488e == m->flag_1e) {
        ok = 1;
    } else if (m->flag_1d == 1) {
        m->flag_1e = 2;
        m->flag_1f = 1;
        if (triple_ok && dd_memory_query(mem)
            && ((unsigned int)(m->bpp * m->height * m->width * 3) >> 2 & ~1) < (mem[0] & ~1))
            m->flag_1e = 3;
        if (!display_open(vm)) {
            log_printf("Could not set Mode!");
            ok = 0;
        } else {
            ok = 1;
        }
    } else {
        m->flag_1e = 0;
        ok = display_open(vm);
    }
    caps = directdraw_caps(5);
    tile_cache_on = 1;
    if ((caps & 2) || !(caps & 1) || !(caps & 8))
        tile_cache_on = 0;
    if (!mode_option_set)
        palette_apply();
    return ok;
}

/* 0x4289c0: back to full screen after 0x428650: window, mode, lost surfaces, palette, music */
void display_resume(void)
{
    SurfaceWrap *s;

    suspend_flags |= 2;
    if (video_system == 5) {
        SetWindowLongA(main_window, GWL_EXSTYLE, 8);
        ShowWindow(main_window, SW_RESTORE);
    }
    s = (SurfaceWrap *)surface_list;
    if (ddraw_object && video_system == 5) {
        {
            int flags = 0x11;
            if (!flag_4548d8)
                flags = 0x13;
            ddraw_check_in(((int (__stdcall **)(void *, HWND, int))(*(void ***)ddraw_object))[20](ddraw_object, main_window, flags));
            ddraw_check_in(((int (__stdcall **)(void *, int, int, int, int, int))(*(void ***)ddraw_object))[21](ddraw_object, mode_w, mode_h, dd_fmt.bpp, 0, 0));
        }
        SURF_RESTORE(primary_surfaces, ddraw_check_in)
        dd_palette_set();
        for (; s; s = s->next)
            SURF_RESTORE(s, ddraw_check_in)
        if ((&primary_surfaces)[1])
            SURF_RESTORE((&primary_surfaces)[1], ddraw_check)
        if ((&primary_surfaces)[2])
            SURF_RESTORE((&primary_surfaces)[2], ddraw_check)
    }
    if (flag_4548f4)
        audio_output_start();
    suspend_flags &= ~2;
    flag_453bd4 = 0;
}

/* 0x428e60: take the screen back when DirectDraw had lost it: mode (with set), surfaces, palette */
void display_restore_lost(char set)
{
    SurfaceWrap *s = (SurfaceWrap *)surface_list;

    if (ddraw_object && video_system == 5) {
        if (set) {
            int flags = 0x11;
            if (!flag_4548d8)
                flags = 0x13;
            ddraw_check_in(((int (__stdcall **)(void *, HWND, int))(*(void ***)ddraw_object))[20](ddraw_object, main_window, flags));
            ddraw_check_in(((int (__stdcall **)(void *, int, int, int, int, int))(*(void ***)ddraw_object))[21](ddraw_object, mode_w, mode_h, dd_fmt.bpp, 0, 0));
        }
        SURF_RESTORE(primary_surfaces, ddraw_check_in)
        dd_palette_set();
        for (; s; s = s->next)
            SURF_RESTORE(s, ddraw_check_in)
        if ((&primary_surfaces)[1])
            SURF_RESTORE((&primary_surfaces)[1], ddraw_check_in)
        if ((&primary_surfaces)[2])
            SURF_RESTORE((&primary_surfaces)[2], ddraw_check_in)
    }
}

/* 0x428650: leave the full screen; with back, wait until the window is opened again and restore it */
void __fastcall display_suspend(unsigned char back)
{
    unsigned int t0;
    SurfaceWrap *s;

    suspend_flags |= 1;
    t0 = time_ms();
    flag_453bd4 = 1;
    if (ddraw_object && video_system == 5) {
        ShowWindow(main_window, SW_HIDE);
        SetWindowLongA(main_window, GWL_EXSTYLE, 0x300);
        ddraw_check_in(((int (__stdcall **)(void *, HWND, int))(*(void ***)ddraw_object))[20](ddraw_object, main_window, 8));
        ((int (__stdcall **)(void *))(*(void ***)ddraw_object))[10](ddraw_object);
    }
    ShowWindow(main_window, SW_SHOWMINIMIZED);
    suspend_flags &= ~1;
    flag_4548f4 = flag_45ce9b;
    if (flag_4548f4)
        galaxy_output_stop();
    if (back) {
        message_wait(0x112, 0xf120, 0xfff0, 0, 0, 1);
        suspend_flags |= 2;
        if (video_system == 5) {
            SetWindowLongA(main_window, GWL_EXSTYLE, 8);
            ShowWindow(main_window, SW_RESTORE);
        }
        s = (SurfaceWrap *)surface_list;
        if (ddraw_object && video_system == 5) {
            {
                int flags = 0x11;
                if (!flag_4548d8)
                    flags = 0x13;
                ddraw_check_in(((int (__stdcall **)(void *, HWND, int))(*(void ***)ddraw_object))[20](ddraw_object, main_window, flags));
                ddraw_check_in(((int (__stdcall **)(void *, int, int, int, int, int))(*(void ***)ddraw_object))[21](ddraw_object, mode_w, mode_h, dd_fmt.bpp, 0, 0));
            }
            SURF_RESTORE(primary_surfaces, ddraw_check)
            dd_palette_set();
            for (; s; s = s->next)
                SURF_RESTORE(s, ddraw_check)
            if ((&primary_surfaces)[1])
                SURF_RESTORE((&primary_surfaces)[1], ddraw_check)
            if ((&primary_surfaces)[2])
                SURF_RESTORE((&primary_surfaces)[2], ddraw_check)
        }
        if (flag_4548f4)
            audio_output_start();
        suspend_flags &= ~2;
        flag_453bd4 = 0;
    }
    timer_pause += time_ms() - t0;
}

/* 0x426960: list the video modes that fit want (all of them without one) into out, at most max; returns how many */
int video_modes_find(VideoMode38 *want, VideoMode38 *out, int max)
{
    enum_video_modes_inline(mode_filter_cb);
    if (want) {
        VideoMode38 *m = video_modes;
        int n = 0, i;

        for (i = 0; i < mode_cnt; i++, m++) {
            if (!max)
                break;
            switch (want->kind) {
            case 0:
                break;
            case 1:
                if (m->kind != 4)
                    continue;
                break;
            case 2:
                if (m->kind != 5)
                    continue;
                break;
            default:
                if (m->kind != want->kind)
                    continue;
                break;
            }
            if (want->flag_1d == 1 && !m->flag_1d)
                continue;
            if (want->width && want->width != m->width)
                continue;
            if (want->height && want->height != m->height)
                continue;
            if (want->bpp && want->bpp != m->bpp)
                continue;
            if (want->has_masks && (want->r_mask != m->r_mask || want->g_mask != m->g_mask || want->b_mask != m->b_mask))
                continue;
            out[0] = *m;
            n++;
            out++;
            max--;
        }
        return n;
    } else {
        int n = max < mode_cnt ? max : mode_cnt;

        fast_memcpy(out, video_modes, n * sizeof(VideoMode38));
        return n;
    }
}

/* 0x429c40: set up video mode m on GDI: one DIB section that holds all buffers, and a surface for each */
void gdi_open(VideoMode38 *m)
{
    int i;
    unsigned int pitch, size;
    int usage = 0;
    char *bits = 0;

    memset(&dib_header.h, 0, sizeof(BITMAPINFOHEADER));
    dib_header.h.biSize = sizeof(BITMAPINFOHEADER);
    dib_header.h.biWidth = (m->width + 3) & ~3;
    dib_header.h.biHeight = -(m->flag_1f * m->height);
    dib_header.h.biPlanes = 1;
    dib_header.h.biBitCount = m->bpp;
    dib_header.h.biCompression = 0;
    pitch = (unsigned int)(((m->width + 3) & ~3) * m->bpp) >> 3;
    size = pitch * m->height;
    if (m->bpp == 8) {
        if (GetDeviceCaps(desktop_dc, BITSPIXEL) == 8) {
            unsigned short *q = dib_header.u.index;

            usage = DIB_PAL_COLORS;
            for (i = 0; i < 256; i++)
                *q++ = i;
        } else {
            RGBQUAD *q = dib_header.u.rgb;
            for (i = 0; i < 256; q++, i++) {
                (*q).rgbRed = dd_pal_entries[i].peRed;
                (*q).rgbGreen = dd_pal_entries[i].peGreen;
                (*q).rgbReserved = 0;
                (*q).rgbBlue = dd_pal_entries[i].peBlue;
            }
        }
    } else if (m->bpp > 8) {
        unsigned int masks[2][3] = { { 0xf800, 0x7e0, 0x1f }, { 0xff0000, 0xff00, 0xff } };
        unsigned char k = (m->bpp >> 4) - 1;
        dd_fmt.flags = 1;
        dib_header.h.biCompression = BI_BITFIELDS;
        dd_fmt.r_mask = masks[k][0];
        dd_fmt.g_mask = masks[k][1];
        dd_fmt.b_mask = masks[k][2];
        dib_header.u.mask[0] = dd_fmt.r_mask;
        dib_header.u.mask[1] = dd_fmt.g_mask;
        dib_header.u.mask[2] = dd_fmt.b_mask;
    }
    if (gdi_dc)
        DeleteDC(gdi_dc);
    gdi_dc = CreateCompatibleDC(0);
    if (m->bpp == 8) {
        if (!gdi_pal)
            gdi_pal = CreatePalette(&log_pal);
        SelectPalette(gdi_dc, gdi_pal, 0);
        RealizePalette(gdi_dc);
    }
    gdi_bmp = CreateDIBSection(gdi_dc, (BITMAPINFO *)&dib_header, usage, (void **)&bits, 0, 0);
    if (!gdi_bmp)
        error_dialog("Could not create DIBSection");
    memset(bits, 0, size * m->flag_1f);
    SelectObject(gdi_dc, gdi_bmp);
    for (i = 0; i < m->flag_1f; i++) {
        offscreen_surfaces[i] = mem_alloc_zero(sizeof(SurfaceWrap));
        fast_memcpy((SurfaceWrap *)offscreen_surfaces[i], m, 0x1c);
        ((SurfaceWrap *)offscreen_surfaces[i])->mem_type = 3;
        ((SurfaceWrap *)offscreen_surfaces[i])->pixels = 0;
        ((SurfaceWrap *)offscreen_surfaces[i])->pitch = 0;
        ((SurfaceWrap *)offscreen_surfaces[i])->kind = 4;
        ((SurfaceWrap *)offscreen_surfaces[i])->ddsurf = bits + i * size;
        ((SurfaceWrap *)offscreen_surfaces[i])->sw_pitch = pitch;
        surf_link_in((SurfaceWrap *)offscreen_surfaces[i]);
    }
    primary_surfaces = mem_alloc_zero(sizeof(SurfaceWrap));
    fast_memcpy(primary_surfaces, m, 0x1c);
    primary_surfaces->mem_type = 1;
    primary_surfaces->pixels = 0;
    primary_surfaces->pitch = 0;
    primary_surfaces->kind = 4;
    primary_surfaces->ddsurf = (void *)0xdeadbeaf;
    surf_link_in(primary_surfaces);
    val_4db240 = 0;
    blt_opaque = soft_blt;
    blt_colorkey = 0;
    val_4db254 = 0;
    blt_alpha = 0;
    val_4db250 = 0;
    blit_hook = (int (*)(void))gdi_present;
}

/* 0x427f60: close the display: free all surfaces and give the screen back (not when it is only resized) */
void __fastcall display_close(unsigned char resize)
{
    unsigned int w;
    char text[128] = "VID: ";
    SurfaceWrap *s;
    unsigned int i;
    int kind;

    strcat(text, resize ? "Resizing display " : "Closing display ");
    if ((suspend_flags & 8) || !primary_surfaces)
        return;
    kind = primary_surfaces->kind;
    for (i = 0; i < 3; i++) {
        surf_free_in((SurfaceWrap *)offscreen_surfaces[i]);
        if ((&primary_surfaces)[i] && kind == 5) {
            unsigned int y;
            int off;
            int pitch;

            s = (&primary_surfaces)[i];
            if (!s) {
                if (screen_pixels)
                    continue;
                surface_lock(offscreen_surfaces[0]);
                screen_pixels = (int)((SurfaceWrap *)offscreen_surfaces[0])->pixels;
                screen_pitch = ((SurfaceWrap *)offscreen_surfaces[0])->pitch;
            } else {
                if (s->pixels)
                    continue;
                if (s->kind == 5) {
                    if (!dd_surface_lock(s))
                        continue;
                } else {
                    s->pixels = s->ddsurf;
                    s->pitch = s->sw_pitch;
                }
            }
            s = primary_surfaces;
            w = ((unsigned int)primary_surfaces->width * s->bpp) >> 3;
            pitch = (&primary_surfaces)[i]->pitch;
            for (y = 0; y < (unsigned int)primary_surfaces->height; y++)
                memset((char *)(&primary_surfaces)[i]->pixels + y * pitch, 0, w);
            unlock_in((&primary_surfaces)[i]);
        }
    }
    surf_free2_in(primary_surfaces);
    for (i = 0; i < 3; i++) {
        (&primary_surfaces)[i] = 0;
        offscreen_surfaces[i] = 0;
    }
    suspend_flags |= 8;
    switch (kind) {
    case 5:
        strcat(text, "(DirectDraw)");
        log_printf(text);
        if (!resize && !flag_454920) {
            ((int (__stdcall **) (void *, HWND, int))*(void ***)ddraw_object)[20](ddraw_object, main_window, 8);
            ((int (__stdcall **) (void *))*(void ***)ddraw_object)[10](ddraw_object);
        }
        if (dd_clipper) {
            ((int (__stdcall **) (void *))*(void ***)dd_clipper)[2](dd_clipper);
            dd_clipper = 0;
        }
        if (dd_palette) {
            ((int (__stdcall **) (void *))*(void ***)dd_palette)[2](dd_palette);
            dd_palette = 0;
        }
        break;
    case 4:
        strcat(text, "(DIBSection)");
        log_printf(text);
        if (gdi_bmp) {
            DeleteObject(gdi_bmp);
            if (gdi_pal)
                DeleteObject(gdi_pal);
            if (gdi_dc)
                DeleteDC(gdi_dc);
            gdi_bmp = 0;
            gdi_pal = 0;
            gdi_dc = 0;
        }
        break;
    }
    suspend_flags &= ~8;
}

/* 0x427240: open the display in mode m; false when that fails */
unsigned char display_open(VideoMode *m)
{
    VideoMode38 v;
    SurfDesc desc;
    unsigned char same;
    int i;

    suspend_flags |= 4;
    if (!video_modes_find((VideoMode38 *)m, &v, 1)) {
        suspend_flags &= ~4;
        return 0;
    }
    if (screen_pixels) {
        surface_unlock(offscreen_surfaces[0]);
        screen_pixels = 0;
        screen_pitch = 0;
    }
    same = (unsigned char)video_system == v.kind;
    if (((VideoMode38 *)m)->flag_1d == 0) {
        v.flag_1f = 1;
        if (v.kind == 5)
            v.flag_1e = 2;
        else if (v.kind == 4)
            v.flag_1e = 0;
    } else if (((VideoMode38 *)m)->flag_1d == 1) {
        v.flag_1e = ((VideoMode38 *)m)->flag_1e;
        v.flag_1f = ((VideoMode38 *)m)->flag_1f;
    }
    if (!byte_454950) {
        splash_close();
        byte_454950 = 1;
    }
    screen_width = m->width;
    screen_height = m->height;
    screen_bpp = m->bpp;
    pixel_shift = screen_bpp >> 4;
    video_mode_default = *m;
    video_mode_cur = v;
    display_close(same);
    switch (v.kind) {
    case 4:
        gdi_open(&v);
        window_resize();
        window_set_fullscreen(0, 1);
        break;
    case 5:
        window_set_fullscreen(1, 1);
        if (!dd_open_in(&v, same)) {
            if (same) {
                if (dd_clipper) {
                    ((int (__stdcall **)(void *))(*(void ***)dd_clipper))[2](dd_clipper);
                    dd_clipper = 0;
                }
                if (dd_palette) {
                    ((int (__stdcall **)(void *))(*(void ***)dd_palette))[2](dd_palette);
                    dd_palette = 0;
                }
            }
            suspend_flags &= ~4;
            return 0;
        }
        break;
    }
    pixel_format_shifts();
    if (v.kind != 4) {
        desc = *(SurfDesc *)&video_mode_cur;
        desc.mem_type = 3;
        for (i = 0; i < v.flag_1f; i++) {
            offscreen_surfaces[i] = (void *)surface_create(&desc, v.kind == 5);
            if (!offscreen_surfaces[i]) {
                suspend_flags &= ~4;
                return 0;
            }
        }
    }
    SetForegroundWindow(main_window);
    suspend_flags &= ~4;
    byte_4548dc = 1;
    return 1;
}

/* 0x425fa0: look for DirectDraw and Direct3D, log what is found, and list the video modes
 *
 * STRONGLY SUPPORTED: __fastcall or __stdcall, not __cdecl. Without arguments the two give the same code, and so does __cdecl except for one
 * thing: only with the first two does the compiler hold a load from the stack back after a __stdcall call (docs/MATCHING.md, "The calling
 * convention of a function without arguments"). That is the late load of lang at 0x426060. __fastcall is a choice: the display functions around
 * it have it (0x427b80, 0x429930). Two result variables, one for DirectDraw and one for Direct3D, put every variable in the game's stack slot */
void __fastcall directdraw_detect(void)
{
    unsigned char dd, d3d;
    unsigned int len;
    unsigned int vid[4];
    DWORD dummy;
    unsigned int size;
    void *info;
    char text[128];
    char path[260];
    char key1[512];
    char key2[512];
    char version[512];

    log_printf("VID: Checking for available video modes");
    if (dd_ok == -1) {
        hmod_ddraw = LoadLibraryA("ddraw.dll");
        if (hmod_ddraw) {
            dd_create = (int (__stdcall *)(void *, void **, void *))GetProcAddress(hmod_ddraw, "DirectDrawCreate");
            GetModuleFileNameA(hmod_ddraw, path, 259);
            size = GetFileVersionInfoSizeA(path, &dummy);
            if (size) {
                char *value;
                unsigned short *lang;

                info = mem_alloc_zero(size + 32);
                GetFileVersionInfoA(path, 0, size + 32, info);
                VerQueryValueA(info, "\\VarFileInfo\\Translation", (void **)&lang, &len);
                sprintf(key1, "\\StringFileInfo\\%04X04E4\\ProductVersion", *lang);
                sprintf(key2, "\\StringFileInfo\\%04X04B0\\ProductVersion", *lang);
                if (VerQueryValueA(info, key1, (void **)&value, &len) || VerQueryValueA(info, key2, (void **)&value, &len))
                    sprintf(version, " v%s", value);
                mem_release(info);
            }
        }
        if (hmod_ddraw && dd_create && !dd_create(0, &ddobj_454930, 0)
            && !((int (__stdcall **)(void *, const GUID *, void **))(*(void ***)ddobj_454930))[0](ddobj_454930, &iid_dd2, &ddraw_object)) {
            log_printf("VID:     DirectDraw%s found", version);
            if (dd_memory_query(vid)) {
                sprintf(text, "VID:     Video memory %uKb (%uKb Free), AGP memory", vid[0] >> 10, vid[1] > 10);
                if (vid[2])
                    sprintf(text + strlen(text), " %uKb (%uKb Free)", vid[2] >> 10, vid[3] >> 10);
                else
                    strcat(text, " N/A");
                log_printf(text);
            }
            dd = 1;
        } else {
            log_printf("VID:     DirectDraw not found or too old - Disabled");
            FreeLibrary(hmod_ddraw);
            hmod_ddraw = 0;
            dd = 0;
        }
        dd_ok = dd;
        if (ddraw_object && !((int (__stdcall **)(void *, const GUID *, void **))(*(void ***)ddraw_object))[0](ddraw_object, &iid_d3d2, &d3d_454940)) {
            log_printf("VID:     Direct3D found");
            d3d = 1;
        } else {
            log_printf("VID:     Direct3D not found - Disabled");
            d3d = 0;
        }
        dd_alt = 0;
        d3d_ok = d3d;
    } else {
        log_printf("VID: DirectDraw check skipped on user request");
    }
    enum_video_modes_inline(mode_filter_cb);
}
