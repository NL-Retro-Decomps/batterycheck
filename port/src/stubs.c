/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* stubs.c: parts of the original that the port does without, or not has yet. */
#include <stdarg.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "windows.h"
#include "port.h"

/* ---- messages: src/dialogs.c. An error ends the program, as in the original. */
static void message(const char *title, const char *f, va_list a)
{
    char text[2048];

    vsnprintf(text, sizeof text, f, a);
    video_message(title, text);
}
#define FATAL(name) void name(const char *f, ...) { va_list a; va_start(a, f); message("Battery Check", f, a); va_end(a); exit(1); }
FATAL(error_dialog)
FATAL(error_reinstall)
FATAL(error_fixable)
FATAL(error_internal)
void info_dialog(const char *f, ...) { va_list a; va_start(a, f); message("Battery Check", f, a); va_end(a); }

/* 0x41fea0's lines, with PORT_LOG=1 */
void log_printf(const char *f, ...)
{
    va_list a;

    if (!SDL_getenv("PORT_LOG"))
        return;
    va_start(a, f);
    vfprintf(stderr, f, a);
    va_end(a);
    fputc('\n', stderr);
}

int dialog_show(unsigned short id, DLGPROC p, LPARAM a) { (void)id; (void)p; (void)a; return 0; }
int dialog_show_param(unsigned short id, DLGPROC p) { (void)id; (void)p; return 0; }
int port_one(void *mode) { (void)mode; return 1; }             /* one_4264e0 as a filter of modes: all are good */
int crash_filter(void **e) { (void)e; return 0; }
#define DIALOG(name) BOOL name(HWND w, UINT m, WPARAM a, LPARAM b) { (void)w; (void)m; (void)a; (void)b; return 0; }
DIALOG(dlg_about) DIALOG(dlg_options_help) DIALOG(dlg_memory_proc) DIALOG(dlg_sound_busy) DIALOG(dlg_sound_proc) DIALOG(dlg_viewer_proc)

/* ---- the title bar, the splash screen, the debug window, the network */
void window_update_title(HWND w, void *t) { (void)w; (void)t; }
void title_bar_draw(HWND w, void *t, int a, HRGN r) { (void)w; (void)t; (void)a; (void)r; }
void splash_show(void) {}
void splash_close(void) {}
void spy_start(void) {}
void spy_close(void) {}
void spy_save_position(void) {}
void net_init(void) {}
void net_shutdown(void) {}
LRESULT net_window_proc(HWND w, UINT m, WPARAM a, LPARAM b) { (void)w; (void)m; (void)a; (void)b; return 0; }

/* ---- the processor: main.c starts the game with -nocpucheck, so it copies with memcpy */
void cpu_id(void) {}
void fpu_id(void) {}
void *memcpy_fpu(void *to, const void *from, size_t n) { return memcpy(to, from, n); }

/* 0x412160: the tiles, for a processor with MMX: the same pixels (tools/replay.py) */
extern void layers_draw_soft(void *s);
void layers_draw_mmx(void *s) { layers_draw_soft(s); }
