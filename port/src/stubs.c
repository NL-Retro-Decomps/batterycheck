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

/* ---- the processor: main.c starts the game with -nocpucheck, so it copies with memcpy and draws without MMX */
void cpu_id(void) {}
void fpu_id(void) {}
void *memcpy_fpu(void *to, const void *from, size_t n) { return memcpy(to, from, n); }

/* ---- GALAXY, the sound library: to do. main.c starts the game with -nosound. */
void galaxy_set_memory(void *a, void *b, void *c) { (void)a; (void)b; (void)c; }
void galaxy_set_files(void *a, void *b, void *c, void *d) { (void)a; (void)b; (void)c; (void)d; }
int galaxy_init(void) { return 1; }
void galaxy_exit(void) {}
int galaxy_detect(int a, int b) { (void)a; (void)b; return 1; }
void galaxy_version(char **a, int *b) { *a = ""; *b = 0; }
void galaxy_set_callback(void *a) { (void)a; }
void galaxy_set_rate(int a) { (void)a; }
int galaxy_output_start(HWND w, int a, int b) { (void)w; (void)a; (void)b; return 1; }
void galaxy_output_stop(void) {}
int galaxy_music_load(void *f, int a) { (void)f; (void)a; return 1; }
int galaxy_music_start(void) { return 0; }
void galaxy_music_stop(void) {}
void galaxy_music_free(void) {}
void galaxy_music_volume(int a, int b) { (void)a; (void)b; }
int galaxy_sample_load(void *a, int b) { (void)a; (void)b; return 0; }
int galaxy_sample_free(int a) { (void)a; return 0; }
int galaxy_sample_play(int z, int a, int b, int c, int d, int e) { (void)z; (void)a; (void)b; (void)c; (void)d; (void)e; return 0; }
void galaxy_sample_change(int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; }
int galaxy_sample_channels(int a) { (void)a; return 1; }
void galaxy_sample_volume(int a, int b) { (void)a; (void)b; }
void galaxy_channel_stop(int a) { (void)a; }

/* ---- the MMX versions of two drawing routines: only called when cpu_id has found MMX */
void layers_draw_mmx(void *s) { (void)s; error_internal("MMX"); }
int layer_draw_persp_mmx(int a, int b) { (void)a; (void)b; error_internal("MMX"); return 0; }
