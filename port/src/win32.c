/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* win32.c: the functions of Windows that the game calls (compat/winfunc.h), as far as a game in one window needs them. Everything it draws goes
 * through GDI: a bitmap of 8 bits per pixel with a palette, that gdi_present (0x429b50) copies to the window. */
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include "windows.h"
#include "port.h"
#undef rand

/* ---- memory, handles, time */
static char some_handle[1];                     /* what has nothing behind it */

HLOCAL port_LocalAlloc(UINT flags, UINT size) { (void)flags; return calloc(1, size ? size : 1); }
HLOCAL port_LocalFree(HLOCAL p) { free(p); return 0; }
HLOCAL port_LocalReAlloc(HLOCAL p, UINT size, UINT flags) { (void)flags; return realloc(p, size ? size : 1); }
HANDLE port_CreateMutexA(void *a, BOOL b, LPCSTR c) { (void)a; (void)b; (void)c; return some_handle; }
DWORD port_WaitForSingleObject(HANDLE h, DWORD ms) { (void)h; (void)ms; return 0; }
BOOL port_ReleaseMutex(HANDLE h) { (void)h; return 1; }
HANDLE port_CreateFileMappingA(HANDLE a, void *b, DWORD c, DWORD d, DWORD e, LPCSTR f)
{ (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return some_handle; }
HANDLE port_GetCurrentProcess(void) { return some_handle; }
HANDLE port_GetCurrentThread(void) { return some_handle; }
DWORD port_GetCurrentThreadId(void) { return 1; }
BOOL port_DuplicateHandle(HANDLE a, HANDLE b, HANDLE c, HANDLE *to, DWORD d, BOOL e, DWORD f)
{ (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; *to = some_handle; return 1; }
DWORD port_SuspendThread(HANDLE h) { (void)h; return 0; }
LPTOP_LEVEL_EXCEPTION_FILTER port_SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER f) { (void)f; return 0; }
void port_ExitProcess(UINT code) { exit(code); }
void port_Sleep(DWORD ms) { SDL_Delay(ms); }
DWORD port_timeGetTime(void) { return (DWORD)SDL_GetTicks(); }
BOOL port_QueryPerformanceFrequency(LARGE_INTEGER *f) { f->QuadPart = 1000000; return 1; }
BOOL port_QueryPerformanceCounter(LARGE_INTEGER *c) { c->QuadPart = SDL_GetTicksNS() / 1000; return 1; }

/* ---- files */
static DWORD last_error;

HANDLE port_CreateFileA(LPCSTR name, DWORD access, DWORD b, void *c, DWORD d, DWORD e, HANDLE g)
{
    FILE *f = files_open(name, (access & GENERIC_WRITE) != 0);

    (void)b; (void)c; (void)d; (void)e; (void)g;
    last_error = f ? 0 : 2;
    return f ? (HANDLE)f : INVALID_HANDLE_VALUE;
}
/* only files are closed by it: the game's other handles are some_handle */
BOOL port_CloseHandle(HANDLE h) { if (h && h != some_handle && h != INVALID_HANDLE_VALUE) fclose(h); return 1; }
BOOL port_FlushFileBuffers(HANDLE h) { return fflush(h) == 0; }
BOOL port_ReadFile(HANDLE h, void *to, DWORD n, DWORD *got, void *o)
{ (void)o; *got = (DWORD)fread(to, 1, n, h); return !ferror((FILE *)h); }
BOOL port_WriteFile(HANDLE h, const void *from, DWORD n, DWORD *put, void *o)
{ (void)o; *put = (DWORD)fwrite(from, 1, n, h); return *put == n; }
DWORD port_SetFilePointer(HANDLE h, LONG to, LONG *high, DWORD from)
{
    (void)high;
    if (fseek(h, to, from == FILE_BEGIN ? SEEK_SET : from == FILE_CURRENT ? SEEK_CUR : SEEK_END) != 0)
        return ~0u;
    return (DWORD)ftell(h);
}
DWORD port_GetFileAttributesA(LPCSTR name) { return files_exists(name) ? 0x20 : ~0u; }
DWORD port_GetLastError(void) { return last_error; }
DWORD port_FormatMessageA(DWORD a, const void *b, DWORD error, DWORD d, LPSTR to, DWORD size, void *e)
{ (void)a; (void)b; (void)d; (void)e; return (DWORD)snprintf(to, size, "Error %u", error); }
DWORD port_GetModuleFileNameA(HMODULE m, LPSTR to, DWORD size) { (void)m; return (DWORD)snprintf(to, size, "%s", "Battery.exe"); }
HMODULE port_LoadLibraryA(LPCSTR name) { (void)name; return 0; }
BOOL port_FreeLibrary(HMODULE m) { (void)m; return 1; }
FARPROC port_GetProcAddress(HMODULE m, LPCSTR name) { (void)m; (void)name; return 0; }
DWORD port_GetFileVersionInfoSizeA(LPCSTR a, DWORD *b) { (void)a; (void)b; return 0; }
BOOL port_GetFileVersionInfoA(LPCSTR a, DWORD b, DWORD c, void *d) { (void)a; (void)b; (void)c; (void)d; return 0; }
BOOL port_VerQueryValueA(const void *a, LPCSTR b, void **c, UINT *d) { (void)a; (void)b; (void)c; (void)d; return 0; }

/* ---- the registry: not there yet, so the game takes its own settings each time */
LONG port_RegOpenKeyExA(HKEY a, LPCSTR b, DWORD c, DWORD d, HKEY *e) { (void)a; (void)b; (void)c; (void)d; *e = 0; return 2; }
LONG port_RegCreateKeyExA(HKEY a, LPCSTR b, DWORD c, LPSTR d, DWORD e, DWORD f, void *g, HKEY *h, DWORD *i)
{ (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)i; *h = 0; return 5; }
LONG port_RegQueryValueExA(HKEY a, LPCSTR b, DWORD *c, DWORD *d, BYTE *e, DWORD *f)
{ (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return 2; }
LONG port_RegSetValueExA(HKEY a, LPCSTR b, DWORD c, DWORD d, const BYTE *e, DWORD f)
{ (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return 5; }
LONG port_RegFlushKey(HKEY a) { (void)a; return 0; }
LONG port_RegCloseKey(HKEY a) { (void)a; return 0; }

/* ---- drawing. A DC is the window's or a bitmap's. */
typedef struct Bitmap { int width, height, pitch; unsigned char *pixels; } Bitmap;
typedef struct Dc { Bitmap *bitmap; uint32_t colours[256]; } Dc;
static Dc window_dc;

HDC port_GetDC(HWND w) { (void)w; return &window_dc; }
int port_ReleaseDC(HWND w, HDC dc) { (void)w; (void)dc; return 1; }
HDC port_CreateCompatibleDC(HDC dc) { (void)dc; return calloc(1, sizeof(Dc)); }
BOOL port_DeleteDC(HDC dc) { if (dc != &window_dc) free(dc); return 1; }
int port_SaveDC(HDC dc) { (void)dc; return 1; }
BOOL port_RestoreDC(HDC dc, int n) { (void)dc; (void)n; return 1; }
int port_GetDeviceCaps(HDC dc, int what) { (void)dc; return what == BITSPIXEL ? 32 : 0; }

UINT port_SetDIBColorTable(HDC h, UINT from, UINT n, const RGBQUAD *q)
{
    Dc *dc = h;

    for (UINT i = 0; i < n && from + i < 256; i++)
        dc->colours[from + i] = 0xff000000u | (uint32_t)q[i].rgbRed << 16 | (uint32_t)q[i].rgbGreen << 8 | q[i].rgbBlue;
    return n;
}

HBITMAP port_CreateDIBSection(HDC h, const BITMAPINFO *info, UINT usage, void **bits, HANDLE s, DWORD o)
{
    Bitmap *b;

    (void)usage; (void)s; (void)o;
    if (info->bmiHeader.biBitCount != 8 || !(b = calloc(1, sizeof *b)))
        return 0;                               /* the port draws in 256 colours only */
    b->width = info->bmiHeader.biWidth;
    b->height = abs(info->bmiHeader.biHeight);
    b->pitch = (b->width + 3) & ~3;
    /* 64 lines more on both sides: the original drew a little next to its screen without harm */
    b->pixels = calloc(b->height + 128, b->pitch);
    if (!b->pixels) {
        free(b);
        return 0;
    }
    *bits = b->pixels + 64 * b->pitch;
    port_SetDIBColorTable(h, 0, 256, info->bmiColors);
    return b;
}

/* SelectObject gets bitmaps, and brushes and pens that do nothing: those are &nothing */
static Bitmap nothing;

HGDIOBJ port_GetStockObject(int n) { (void)n; return &nothing; }
HGDIOBJ port_SelectObject(HDC h, HGDIOBJ o) { if (o != &nothing) ((Dc *)h)->bitmap = o; return &nothing; }
HPALETTE port_CreatePalette(const void *p) { (void)p; return calloc(1, sizeof(Bitmap)); }
HPALETTE port_SelectPalette(HDC h, HPALETTE p, BOOL b) { (void)h; (void)b; return p; }
UINT port_RealizePalette(HDC h) { (void)h; return 0; }
UINT port_SetSystemPaletteUse(HDC h, UINT n) { (void)h; (void)n; return 0; }
UINT port_GetSystemPaletteEntries(HDC h, UINT a, UINT b, PALETTEENTRY *p) { (void)h; (void)a; (void)b; (void)p; return 0; }
HRGN port_CreateRectRgnIndirect(const RECT *r) { (void)r; return calloc(1, sizeof(Bitmap)); }
BOOL port_DeleteObject(HGDIOBJ o)
{
    if (o && o != &nothing) {
        free(((Bitmap *)o)->pixels);
        free(o);
    }
    return 1;
}
BOOL port_StretchBlt(HDC to, int x, int y, int w, int h, HDC from, int sx, int sy, int sw, int sh, DWORD op)
{
    Dc *dc = from;

    (void)x; (void)y; (void)w; (void)h; (void)sx; (void)sy; (void)op;
    if (to == &window_dc && dc->bitmap && dc->bitmap->pixels)
        video_show(dc->bitmap->pixels + 64 * dc->bitmap->pitch, dc->bitmap->pitch, sw, sh, dc->colours);
    return 1;
}
BOOL port_Rectangle(HDC a, int b, int c, int d, int e) { (void)a; (void)b; (void)c; (void)d; (void)e; return 1; }
int port_FillRect(HDC a, const RECT *b, HBRUSH c) { (void)a; (void)b; (void)c; return 1; }
HDC port_BeginPaint(HWND w, PAINTSTRUCT *p) { (void)w; memset(p, 0, sizeof *p); return p->hdc = &window_dc; }
BOOL port_EndPaint(HWND w, const PAINTSTRUCT *p) { (void)w; (void)p; return 1; }

/* ---- the window and its messages */
extern int win_border_w, win_border_h;
static WNDPROC window_proc_of_game;
static HOOKPROC key_hook;
static char the_window[1];
static MSG queue[256];
static unsigned int queue_read, queue_write;
static unsigned char key_down[256];

WORD port_RegisterClassA(const WNDCLASSA *c)
{
    if (strcmp(c->lpszClassName, "DDWndClass") == 0)
        window_proc_of_game = c->lpfnWndProc;
    return 1;
}
HWND port_CreateWindowExA(DWORD a, LPCSTR b, LPCSTR c, DWORD d, int e, int f, int g, int h, HWND i, HMENU j, HINSTANCE k, void *l)
{
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)i; (void)j; (void)k; (void)l;
    window_proc_of_game(the_window, WM_CREATE, 0, 0);
    return the_window;
}
BOOL port_DestroyWindow(HWND w) { (void)w; return 1; }
LRESULT port_DefWindowProcA(HWND w, UINT m, WPARAM a, LPARAM b) { (void)w; (void)m; (void)a; (void)b; return 0; }
LRESULT port_SendMessageA(HWND w, UINT m, WPARAM a, LPARAM b) { return w == the_window ? window_proc_of_game(w, m, a, b) : 0; }
BOOL port_MoveWindow(HWND w, int x, int y, int cx, int cy, BOOL r)
{ (void)w; (void)x; (void)y; (void)r; video_size(cx - win_border_w, cy - win_border_h); return 1; }
BOOL port_GetClientRect(HWND w, RECT *r) { (void)w; r->left = r->top = 0; video_client(&r->right, &r->bottom); return 1; }
BOOL port_GetWindowRect(HWND w, RECT *r) { return port_GetClientRect(w, r); }
BOOL port_SetWindowTextA(HWND w, LPCSTR t) { (void)w; (void)t; return 1; }
BOOL port_SetWindowPos(HWND a, HWND b, int c, int d, int e, int f, UINT g) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; return 1; }
LONG port_SetWindowLongA(HWND a, int b, LONG c) { (void)a; (void)b; (void)c; return 0; }
BOOL port_ShowWindow(HWND a, int b) { (void)a; (void)b; return 1; }
BOOL port_UpdateWindow(HWND a) { (void)a; return 1; }
BOOL port_RedrawWindow(HWND a, const RECT *b, HRGN c, UINT d) { (void)a; (void)b; (void)c; (void)d; return 1; }
BOOL port_InvalidateRect(HWND a, const RECT *b, BOOL c) { (void)a; (void)b; (void)c; return 1; }
BOOL port_LockWindowUpdate(HWND a) { (void)a; return 1; }
BOOL port_SetForegroundWindow(HWND a) { (void)a; return 1; }
HWND port_GetActiveWindow(void) { return the_window; }
HWND port_GetDesktopWindow(void) { return 0; }
BOOL port_IsIconic(HWND a) { (void)a; return 0; }
BOOL port_IsZoomed(HWND a) { (void)a; return 0; }
int port_GetSystemMetrics(int n) { (void)n; return 0; }
BOOL port_SystemParametersInfoA(UINT a, UINT b, void *c, UINT d) { (void)a; (void)b; (void)c; (void)d; return 0; }
int port_ShowCursor(BOOL on) { static int n; return n += on ? 1 : -1; }
HCURSOR port_SetCursor(HCURSOR c) { return c; }
HCURSOR port_LoadCursorA(HINSTANCE a, LPCSTR b) { (void)a; (void)b; return some_handle; }
HICON port_LoadIconA(HINSTANCE a, LPCSTR b) { (void)a; (void)b; return some_handle; }
void port_InitCommonControls(void) {}
HMENU port_CreateMenu(void) { return some_handle; }
BOOL port_DestroyMenu(HMENU a) { (void)a; return 1; }
BOOL port_DeleteMenu(HMENU a, UINT b, UINT c) { (void)a; (void)b; (void)c; return 0; }
BOOL port_RemoveMenu(HMENU a, UINT b, UINT c) { (void)a; (void)b; (void)c; return 0; }
BOOL port_InsertMenuItemA(HMENU a, UINT b, BOOL c, const MENUITEMINFO *d) { (void)a; (void)b; (void)c; (void)d; return 1; }
BOOL port_SetMenu(HWND a, HMENU b) { (void)a; (void)b; return 1; }
BOOL port_DrawMenuBar(HWND a) { (void)a; return 1; }
int port_DialogBoxParamA(HINSTANCE a, LPCSTR b, HWND c, DLGPROC d, LPARAM e) { (void)a; (void)b; (void)c; (void)d; (void)e; return 0; }
int port_MessageBoxA(HWND a, LPCSTR text, LPCSTR title, UINT b) { (void)a; (void)b; video_message(title ? title : "Battery Check", text); return 1; }
HINSTANCE port_ShellExecuteA(HWND a, LPCSTR b, LPCSTR c, LPCSTR d, LPCSTR e, int f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return 0; }
BOOL port_GetVersionExA(OSVERSIONINFO *v)
{
    v->dwMajorVersion = 4;
    v->dwMinorVersion = 0;
    v->dwBuildNumber = 950;
    v->dwPlatformId = VER_PLATFORM_WIN32_WINDOWS;
    v->szCSDVersion[0] = 0;
    return 1;
}

void win_post(unsigned int message, unsigned int wParam, int lParam)
{
    MSG *m;

    if (queue_write - queue_read == 256)
        return;
    m = &queue[queue_write++ & 255];
    memset(m, 0, sizeof *m);
    m->hwnd = the_window;
    m->message = message;
    m->wParam = wParam;
    m->lParam = lParam;
}

/* a key goes to the game's keyboard hook at once, as the hook of Windows is called when the message is taken */
void win_key(int vk, int extended, int down, int repeat)
{
    key_down[vk & 255] = down != 0;
    if (key_hook)
        key_hook(0, vk, (LPARAM)((extended ? 1u << 24 : 0) | (down ? 0 : 1u << 31) | (repeat || !down ? 1u << 30 : 0) | 1));
}

HHOOK port_SetWindowsHookExA(int a, HOOKPROC f, HINSTANCE b, DWORD c) { (void)a; (void)b; (void)c; key_hook = f; return some_handle; }
BOOL port_UnhookWindowsHookEx(HHOOK h) { (void)h; key_hook = 0; return 1; }
LRESULT port_CallNextHookEx(HHOOK h, int a, WPARAM b, LPARAM c) { (void)h; (void)a; (void)b; (void)c; return 0; }
short port_GetAsyncKeyState(int vk) { return key_down[vk & 255] ? (short)0x8000 : 0; }
short port_GetKeyState(int vk) { return port_GetAsyncKeyState(vk); }

BOOL port_PeekMessageA(MSG *m, HWND w, UINT a, UINT b, UINT c)
{
    (void)w; (void)a; (void)b; (void)c;
    if (queue_read == queue_write)
        video_events();
    if (queue_read == queue_write)
        return 0;
    *m = queue[queue_read++ & 255];
    return 1;
}
BOOL port_TranslateMessage(const MSG *m) { (void)m; return 0; }
LRESULT port_DispatchMessageA(const MSG *m) { return window_proc_of_game(m->hwnd, m->message, m->wParam, m->lParam); }

/* ---- joysticks: not yet */
MMRESULT port_joyGetPos(UINT n, JOYINFO *j) { (void)n; (void)j; return 167; }
MMRESULT port_joyGetPosEx(UINT n, JOYINFOEX *j) { (void)n; (void)j; return 167; }

/* ---- of Microsoft's C library */
int port_stricmp(const char *a, const char *b) { return SDL_strcasecmp(a, b); }
int port_strnicmp(const char *a, const char *b, size_t n) { return SDL_strncasecmp(a, b, n); }
char *port_strlwr(char *s) { return SDL_strlwr(s); }
char *port_strupr(char *s) { return SDL_strupr(s); }

/* 0x440bf0: the same numbers as the original's rand(); nothing in the game calls srand */
int port_rand(void)
{
    static unsigned int seed = 1;

    seed = seed * 214013 + 2531011;
    return seed >> 16 & 0x7fff;
}
