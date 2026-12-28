/* The picture on the screen while the game loads */
#include <windows.h>

typedef struct SplashPalette {
    WORD version, count;
    PALETTEENTRY e[256];
} SplashPalette;

extern unsigned char splash_on_449ae4;  /* 0x449ae4 */
extern char *splash_title_449ae8;       /* 0x449ae8 */
extern HINSTANCE hinst_453b60;          /* 0x453b60 */
extern SplashPalette splash_pal_45aea8; /* 0x45aea8 */
extern HWND splash_window_45b2ac;       /* 0x45b2ac */
extern HBITMAP splash_bmp_45b2b0;       /* 0x45b2b0 */
extern HPALETTE splash_hpal_45b2b4;     /* 0x45b2b4 */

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
    if (splash_on_449ae4) {
        splash_bmp_45b2b0 = LoadImageA(hinst_453b60, MAKEINTRESOURCE(0x70), IMAGE_BITMAP, 0, 0, 0);
        GetObjectA(splash_bmp_45b2b0, sizeof bm, &bm);
        GetWindowRect(GetDesktopWindow(), &rc);
        x = rc.left / 2 + rc.right / 2 - bm.bmWidth / 2;
        y = rc.top / 2 + rc.bottom / 2 - bm.bmHeight / 2;
        dc = CreateCompatibleDC(0);
        SetSystemPaletteUse(dc, SYSPAL_NOSTATIC);
        SetSystemPaletteUse(dc, SYSPAL_STATIC);
        SaveDC(dc);
        SelectObject(dc, splash_bmp_45b2b0);
        GetDIBColorTable(dc, 0, 256, pal);
        splash_pal_45aea8.version = 0x300;
        splash_pal_45aea8.count = 256;
        GetSystemPaletteEntries(dc, 0, 256, splash_pal_45aea8.e);
        for (i = 10; i < 246; i++) {
            splash_pal_45aea8.e[i].peRed = pal[i].rgbRed;
            splash_pal_45aea8.e[i].peGreen = pal[i].rgbGreen;
            splash_pal_45aea8.e[i].peBlue = pal[i].rgbBlue;
        }
        for (i = 0; i < 256; i++)
            splash_pal_45aea8.e[i].peFlags = PC_NOCOLLAPSE;
        splash_hpal_45b2b4 = CreatePalette((LOGPALETTE *)&splash_pal_45aea8);
        RestoreDC(dc, -1);
        DeleteDC(dc);
        memset(&wc, 0, sizeof wc);
        wc.hCursor = LoadCursorA(0, IDC_ARROW);
        wc.lpszClassName = "DDSplashClass";
        wc.hbrBackground = GetStockObject(BLACK_BRUSH);
        wc.hInstance = hinst_453b60;
        wc.style = CS_SAVEBITS | CS_NOCLOSE | CS_DBLCLKS;
        wc.lpfnWndProc = splash_window_proc;
        RegisterClassA(&wc);
        splash_window_45b2ac = CreateWindowExA(0, "DDSplashClass", splash_title_449ae8, WS_POPUP | WS_VISIBLE | WS_DISABLED, x, y,
                                              bm.bmWidth, bm.bmHeight, 0, 0, hinst_453b60, 0);
        UpdateWindow(splash_window_45b2ac);
    }
}

/* 0x42ded0: take the splash screen away */
void splash_close(void)
{
    if (!splash_on_449ae4 || !splash_window_45b2ac)
        return;
    if (splash_hpal_45b2b4)
        DeleteObject(splash_hpal_45b2b4);
    if (splash_bmp_45b2b0)
        DeleteObject(splash_bmp_45b2b0);
    DestroyWindow(splash_window_45b2ac);
    splash_window_45b2ac = 0;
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
            HPALETTE oldp = SelectPalette(dc, splash_hpal_45b2b4, 0);
            HGDIOBJ old;
            RealizePalette(dc);
            mem = CreateCompatibleDC(dc);
            old = SelectObject(mem, splash_bmp_45b2b0);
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
