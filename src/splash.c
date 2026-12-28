/* The picture on the screen while the game loads */
#include <windows.h>

typedef struct SplashPalette {
    WORD version, count;
    PALETTEENTRY e[256];
} SplashPalette;

extern unsigned char splash_on;  /* 0x449ae4 */
extern char *splash_title;       /* 0x449ae8 */
extern HINSTANCE app_instance;          /* 0x453b60 */
extern SplashPalette splash_pal; /* 0x45aea8 */
extern HWND splash_window;       /* 0x45b2ac */
extern HBITMAP splash_bmp;       /* 0x45b2b0 */
extern HPALETTE splash_hpal;     /* 0x45b2b4 */

LRESULT CALLBACK splash_window_proc(HWND wnd, UINT msg, WPARAM wParam, LPARAM lParam);

/* 0x42dcc0: show the splash screen */
void splash_show(void)
{
    int i, x, y;
    HDC dc;
    RGBQUAD pal[256];
    WNDCLASSA wc;
    BITMAP bm;
    RECT rc;
    if (splash_on) {
        splash_bmp = LoadImageA(app_instance, MAKEINTRESOURCE(0x70), IMAGE_BITMAP, 0, 0, 0);
        GetObjectA(splash_bmp, sizeof bm, &bm);
        GetWindowRect(GetDesktopWindow(), &rc);
        x = rc.left / 2 + rc.right / 2 - bm.bmWidth / 2;
        y = rc.top / 2 + rc.bottom / 2 - bm.bmHeight / 2;
        dc = CreateCompatibleDC(0);
        SetSystemPaletteUse(dc, SYSPAL_NOSTATIC);
        SetSystemPaletteUse(dc, SYSPAL_STATIC);
        SaveDC(dc);
        SelectObject(dc, splash_bmp);
        GetDIBColorTable(dc, 0, 256, pal);
        splash_pal.version = 0x300;
        splash_pal.count = 256;
        GetSystemPaletteEntries(dc, 0, 256, splash_pal.e);
        for (i = 10; i < 246; i++) {
            splash_pal.e[i].peRed = pal[i].rgbRed;
            splash_pal.e[i].peGreen = pal[i].rgbGreen;
            splash_pal.e[i].peBlue = pal[i].rgbBlue;
        }
        for (i = 0; i < 256; i++)
            splash_pal.e[i].peFlags = PC_NOCOLLAPSE;
        splash_hpal = CreatePalette((LOGPALETTE *)&splash_pal);
        RestoreDC(dc, -1);
        DeleteDC(dc);
        memset(&wc, 0, sizeof wc);
        wc.hCursor = LoadCursorA(0, IDC_ARROW);
        wc.lpszClassName = "DDSplashClass";
        wc.hbrBackground = GetStockObject(BLACK_BRUSH);
        wc.hInstance = app_instance;
        wc.style = CS_SAVEBITS | CS_NOCLOSE | CS_DBLCLKS;
        wc.lpfnWndProc = splash_window_proc;
        RegisterClassA(&wc);
        splash_window = CreateWindowExA(0, "DDSplashClass", splash_title, WS_POPUP | WS_VISIBLE | WS_DISABLED, x, y,
                                              bm.bmWidth, bm.bmHeight, 0, 0, app_instance, 0);
        UpdateWindow(splash_window);
    }
}

/* 0x42ded0: take the splash screen away */
void splash_close(void)
{
    if (!splash_on || !splash_window)
        return;
    if (splash_hpal)
        DeleteObject(splash_hpal);
    if (splash_bmp)
        DeleteObject(splash_bmp);
    DestroyWindow(splash_window);
    splash_window = 0;
}

/* 0x42df20: the window procedure of DDSplashClass */
LRESULT CALLBACK splash_window_proc(HWND wnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_PAINT:
        {
            RECT rc;
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(wnd, &ps), mem;
            HPALETTE oldp = SelectPalette(dc, splash_hpal, 0);
            HGDIOBJ old;
            RealizePalette(dc);
            mem = CreateCompatibleDC(dc);
            old = SelectObject(mem, splash_bmp);
            GetClientRect(wnd, &rc);
            BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
            SelectObject(mem, old);
            DeleteObject(mem);
            SelectPalette(dc, oldp, 0);
            EndPaint(wnd, &ps);
            return 0;
        }
    case WM_CLOSE:
        EndDialog(wnd, 0);
    }
    return DefWindowProcA(wnd, msg, wParam, lParam);
}
