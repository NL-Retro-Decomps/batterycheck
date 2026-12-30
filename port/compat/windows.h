/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
/* What the game uses of Windows, for every target of the port (on Windows too: SDL3 is what talks to the system there).
 * The functions are in port/src/win32.c and gdi.c; the structures have the layout of Win32, 4-byte packing where it matters. */
#ifndef PORT_WINDOWS_H
#define PORT_WINDOWS_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* everything is one calling convention here */
#undef __stdcall
#undef __cdecl
#undef __fastcall
#undef __declspec
#undef WINAPI
#define __stdcall
#define __cdecl
#define __fastcall
#define __declspec(x)
#define WINAPI
#define CALLBACK
#define __int64 long long

typedef int BOOL, INT;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int DWORD, UINT, WPARAM, COLORREF;
typedef int LONG, LPARAM, LRESULT, HRESULT, MMRESULT;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef void *HANDLE, *HWND, *HDC, *HMENU, *HICON, *HCURSOR, *HBRUSH, *HBITMAP, *HPALETTE, *HFONT, *HRGN, *HGDIOBJ,
    *HINSTANCE, *HMODULE, *HHOOK, *HKEY, *HLOCAL, *HGLOBAL, *LPVOID;
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL (*DLGPROC)(HWND, UINT, WPARAM, LPARAM);
typedef LRESULT (*HOOKPROC)(int, WPARAM, LPARAM);
typedef int (*FARPROC)();
typedef LONG (*LPTOP_LEVEL_EXCEPTION_FILTER)(void *);

typedef union { struct { DWORD LowPart; LONG HighPart; }; long long QuadPart; } LARGE_INTEGER;
typedef struct { LONG x, y; } POINT;
typedef struct tagRECT { LONG left, top, right, bottom; } RECT;
typedef struct tagMSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; } MSG;
typedef struct { HDC hdc; BOOL fErase; RECT rcPaint; BOOL fRestore, fIncUpdate; BYTE rgbReserved[32]; } PAINTSTRUCT;
typedef struct {
    UINT style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance; HICON hIcon; HCURSOR hCursor;
    HBRUSH hbrBackground; LPCSTR lpszMenuName, lpszClassName;
} WNDCLASSA;
typedef struct {
    UINT cbSize, fMask, fType, fState, wID; HMENU hSubMenu; HBITMAP hbmpChecked, hbmpUnchecked; DWORD dwItemData;
    LPSTR dwTypeData; UINT cch;
} MENUITEMINFO;
typedef struct { POINT ptReserved, ptMaxSize, ptMaxPosition, ptMinTrackSize, ptMaxTrackSize; } MINMAXINFO;
typedef struct { UINT CtlType, CtlID, itemID, itemWidth, itemHeight; DWORD itemData; } MEASUREITEMSTRUCT;
typedef struct {
    UINT CtlType, CtlID, itemID, itemAction, itemState; HWND hwndItem; HDC hDC; RECT rcItem; DWORD itemData;
} DRAWITEMSTRUCT, *LPDRAWITEMSTRUCT;
typedef struct { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD;
typedef struct { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY;
typedef struct { WORD palVersion, palNumEntries; PALETTEENTRY palPalEntry[1]; } LOGPALETTE;
typedef struct {
    DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression, biSizeImage;
    LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER;
typedef struct { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; } BITMAPINFO;
typedef struct { DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId; char szCSDVersion[128]; } OSVERSIONINFO;
typedef struct { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; } GUID;
typedef struct { UINT wXpos, wYpos, wZpos, wButtons; } JOYINFO;
typedef struct {
    DWORD dwSize, dwFlags, dwXpos, dwYpos, dwZpos, dwRpos, dwUpos, dwVpos, dwButtons, dwButtonNumber, dwPOV, dwReserved1, dwReserved2;
} JOYINFOEX;
typedef struct { DWORD dwLength, dwMemoryLoad, dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual; } MEMORYSTATUS;

#define LOWORD(l) ((WORD)(l))
#define HIWORD(l) ((WORD)(((DWORD)(l) >> 16) & 0xffff))
#define LOBYTE(w) ((BYTE)(w))
#define HIBYTE(w) ((BYTE)(((WORD)(w) >> 8) & 0xff))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define MAKEINTRESOURCEA(i) ((LPSTR)(uintptr_t)(WORD)(i))
#define MAKEINTRESOURCE MAKEINTRESOURCEA
#define RGB(r, g, b) ((COLORREF)((BYTE)(r) | (WORD)((BYTE)(g)) << 8 | (DWORD)(BYTE)(b) << 16))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))

#define BITSPIXEL 12
#define BI_BITFIELDS 3
#define BLACK_BRUSH 4
#define BLACK_PEN 7
#define CREATE_ALWAYS 2
#define CS_HREDRAW 0x0002
#define CS_VREDRAW 0x0001
#define CW_USEDEFAULT ((int)0x80000000)
#define DIB_PAL_COLORS 1
#define DUPLICATE_SAME_ACCESS 0x00000002
#define ERROR_ALREADY_EXISTS 183
#define E_INVALIDARG 0x80070057
#define FALSE 0
#define FILE_ATTRIBUTE_NORMAL 0x00000080
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define FILE_FLAG_SEQUENTIAL_SCAN 0x08000000
#define FILE_SHARE_READ 0x00000001
#define FORMAT_MESSAGE_FROM_SYSTEM 0x00001000
#define GENERIC_READ (0x80000000L)
#define GENERIC_WRITE (0x40000000L)
#define GWL_EXSTYLE (-20)
#define GWL_STYLE (-16)
#define HKEY_CURRENT_USER ((( HKEY ) 0x80000001 ))
#define HKEY_LOCAL_MACHINE ((( HKEY ) 0x80000002 ))
#define HTBOTTOM 15
#define HTBOTTOMLEFT 16
#define HTBOTTOMRIGHT 17
#define HTCLIENT 1
#define HTLEFT 10
#define HTRIGHT 11
#define HTTOP 12
#define HTTOPLEFT 13
#define HTTOPRIGHT 14
#define HWND_TOP ((HWND)0)
#define HWND_TOPMOST ((HWND)-1)
#define IDC_ARROW MAKEINTRESOURCE(32512)
#define IDC_SIZENESW MAKEINTRESOURCE(32643)
#define IDC_SIZENS MAKEINTRESOURCE(32645)
#define IDC_SIZENWSE MAKEINTRESOURCE(32642)
#define IDC_SIZEWE MAKEINTRESOURCE(32644)
#define IMAGE_ICON 1
#define INFINITE 0xFFFFFFFF
#define INVALID_HANDLE_VALUE (HANDLE)-1
#define JOYERR_NOERROR (0)
#define KEY_ALL_ACCESS 0xf003f
#define LMEM_MOVEABLE 0x0002
#define LMEM_ZEROINIT 0x0040
#define LPTR ((LMEM_FIXED | LMEM_ZEROINIT))
#define MAX_PATH 260
#define MB_ICONERROR 0x10
#define MB_SETFOREGROUND 0x00010000
#define MFT_SEPARATOR 0x800
#define MF_BYPOSITION 0x00000400
#define MIIM_DATA 0x00000020
#define MIIM_ID 0x00000002
#define MIIM_STATE 0x00000001
#define MIIM_SUBMENU 0x00000004
#define MIIM_TYPE 0x00000010
#define NULL_BRUSH 5
#define OPEN_EXISTING 3
#define PAGE_READONLY 0x02
#define PC_NOCOLLAPSE 0x04
#define PM_REMOVE 0x0001
#define RDW_INVALIDATE 0x0001
#define REG_BINARY (( 3 ))
#define SC_KEYMENU 0xF100
#define SC_MINIMIZE 0xF020
#define SC_MONITORPOWER 0xF170
#define SC_SCREENSAVE 0xF140
#define SM_CXFRAME 32
#define SM_CXSCREEN 0
#define SM_CYCAPTION 4
#define SM_CYFRAME 33
#define SM_CYMENU 15
#define SM_CYSCREEN 1
#define SPI_GETLOWPOWERTIMEOUT 79
#define SPI_GETSCREENSAVETIMEOUT 14
#define SPI_GETWORKAREA 48
#define SRCCOPY (DWORD)0x00CC0020
#define STM_SETIMAGE 0x0172
#define SWP_FRAMECHANGED 0x0020
#define SWP_NOMOVE 0x0002
#define SWP_NOSIZE 0x0001
#define SW_HIDE 0
#define SW_RESTORE 9
#define SW_SHOW 5
#define SW_SHOWMINIMIZED 2
#define SW_SHOWNORMAL 1
#define SYSPAL_NOSTATIC 2
#define SYSPAL_STATIC 1
#define TRUE 1
#define VER_PLATFORM_WIN32_NT 2
#define VER_PLATFORM_WIN32_WINDOWS 1
#define VER_PLATFORM_WIN32s 0
#define VK_BACK 0x08
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1B
#define VK_F1 0x70
#define VK_F12 0x7B
#define VK_F4 0x73
#define VK_MENU 0x12
#define VK_NUMLOCK 0x90
#define VK_PAUSE 0x13
#define VK_RETURN 0x0D
#define VK_SCROLL 0x91
#define VK_SPACE 0x20
#define VK_TAB 0x09
#define WH_KEYBOARD 2
#define WMSZ_BOTTOM 6
#define WMSZ_BOTTOMLEFT 7
#define WMSZ_BOTTOMRIGHT 8
#define WMSZ_LEFT 1
#define WMSZ_RIGHT 2
#define WMSZ_TOP 3
#define WMSZ_TOPLEFT 4
#define WMSZ_TOPRIGHT 5
#define WM_ACTIVATEAPP 0x001C
#define WM_CHAR 0x0102
#define WM_CLOSE 0x0010
#define WM_COMMAND 0x0111
#define WM_CREATE 0x0001
#define WM_DEADCHAR 0x0103
#define WM_DEVMODECHANGE 0x001B
#define WM_ENTERMENULOOP 0x0211
#define WM_ERASEBKGND 0x0014
#define WM_EXITMENULOOP 0x0212
#define WM_GETMINMAXINFO 0x0024
#define WM_INITMENU 0x0116
#define WM_KILLFOCUS 0x0008
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MOUSEMOVE 0x0200
#define WM_NCACTIVATE 0x0086
#define WM_NCLBUTTONDOWN 0x00A1
#define WM_NCPAINT 0x0085
#define WM_PAINT 0x000F
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_SETCURSOR 0x0020
#define WM_SETFOCUS 0x0007
#define WM_SETTEXT 0x000C
#define WM_SIZE 0x0005
#define WM_SIZING 0x0214
#define WM_SYSCOLORCHANGE 0x0015
#define WM_SYSCOMMAND 0x0112
#define WM_WININICHANGE 0x001A
#define WS_EX_CLIENTEDGE 0x00000200
#define WS_EX_TOPMOST 0x00000008
#define WS_EX_WINDOWEDGE 0x00000100
#define WS_MAXIMIZE 0x01000000
#define WS_OVERLAPPEDWINDOW 0x00cf0000
#define WS_POPUP 0x80000000
#define WS_VISIBLE 0x10000000
#define LMEM_FIXED 0
#define WM_KEYDOWN 0x0100

/* ---- the functions, port/src/win32.c. The names get a prefix, or they would be those of Windows itself there. */
#define WIN(type, name, args) type port_##name args;
#include <stdlib.h>
#include "winfunc.h"
#undef WIN

#define BeginPaint port_BeginPaint
#define CallNextHookEx port_CallNextHookEx
#define CloseHandle port_CloseHandle
#define CreateCompatibleDC port_CreateCompatibleDC
#define CreateDIBSection port_CreateDIBSection
#define CreateFileA port_CreateFileA
#define CreateFileMappingA port_CreateFileMappingA
#define CreateMenu port_CreateMenu
#define CreateMutexA port_CreateMutexA
#define CreatePalette port_CreatePalette
#define CreateRectRgnIndirect port_CreateRectRgnIndirect
#define CreateWindowExA port_CreateWindowExA
#define DefWindowProcA port_DefWindowProcA
#define DeleteDC port_DeleteDC
#define DeleteMenu port_DeleteMenu
#define DeleteObject port_DeleteObject
#define DestroyMenu port_DestroyMenu
#define DestroyWindow port_DestroyWindow
#define DialogBoxParamA port_DialogBoxParamA
#define DispatchMessageA port_DispatchMessageA
#define DrawMenuBar port_DrawMenuBar
#define DuplicateHandle port_DuplicateHandle
#define EndPaint port_EndPaint
#define ExitProcess port_ExitProcess
#define FillRect port_FillRect
#define FlushFileBuffers port_FlushFileBuffers
#define FormatMessageA port_FormatMessageA
#define FreeLibrary port_FreeLibrary
#define GetActiveWindow port_GetActiveWindow
#define GetAsyncKeyState port_GetAsyncKeyState
#define GetClientRect port_GetClientRect
#define GetCurrentProcess port_GetCurrentProcess
#define GetCurrentThread port_GetCurrentThread
#define GetCurrentThreadId port_GetCurrentThreadId
#define GetDC port_GetDC
#define GetDesktopWindow port_GetDesktopWindow
#define GetDeviceCaps port_GetDeviceCaps
#define GetFileAttributesA port_GetFileAttributesA
#define GetFileVersionInfoA port_GetFileVersionInfoA
#define GetFileVersionInfoSizeA port_GetFileVersionInfoSizeA
#define GetKeyState port_GetKeyState
#define GetLastError port_GetLastError
#define GetModuleFileNameA port_GetModuleFileNameA
#define GetProcAddress port_GetProcAddress
#define GetStockObject port_GetStockObject
#define GetSystemMetrics port_GetSystemMetrics
#define GetSystemPaletteEntries port_GetSystemPaletteEntries
#define GetVersionExA port_GetVersionExA
#define GetWindowRect port_GetWindowRect
#define InitCommonControls port_InitCommonControls
#define InsertMenuItemA port_InsertMenuItemA
#define InvalidateRect port_InvalidateRect
#define IsIconic port_IsIconic
#define IsZoomed port_IsZoomed
#define LoadCursorA port_LoadCursorA
#define LoadIconA port_LoadIconA
#define LoadLibraryA port_LoadLibraryA
#define LocalAlloc port_LocalAlloc
#define LocalFree port_LocalFree
#define LocalReAlloc port_LocalReAlloc
#define LockWindowUpdate port_LockWindowUpdate
#define MessageBoxA port_MessageBoxA
#define MoveWindow port_MoveWindow
#define PeekMessageA port_PeekMessageA
#define QueryPerformanceCounter port_QueryPerformanceCounter
#define QueryPerformanceFrequency port_QueryPerformanceFrequency
#define ReadFile port_ReadFile
#define RealizePalette port_RealizePalette
#define Rectangle port_Rectangle
#define RedrawWindow port_RedrawWindow
#define RegCloseKey port_RegCloseKey
#define RegCreateKeyExA port_RegCreateKeyExA
#define RegFlushKey port_RegFlushKey
#define RegOpenKeyExA port_RegOpenKeyExA
#define RegQueryValueExA port_RegQueryValueExA
#define RegSetValueExA port_RegSetValueExA
#define RegisterClassA port_RegisterClassA
#define ReleaseDC port_ReleaseDC
#define ReleaseMutex port_ReleaseMutex
#define RemoveMenu port_RemoveMenu
#define RestoreDC port_RestoreDC
#define SaveDC port_SaveDC
#define SelectObject port_SelectObject
#define SelectPalette port_SelectPalette
#define SendMessageA port_SendMessageA
#define SetCursor port_SetCursor
#define SetDIBColorTable port_SetDIBColorTable
#define SetFilePointer port_SetFilePointer
#define SetForegroundWindow port_SetForegroundWindow
#define SetMenu port_SetMenu
#define SetSystemPaletteUse port_SetSystemPaletteUse
#define SetUnhandledExceptionFilter port_SetUnhandledExceptionFilter
#define SetWindowLongA port_SetWindowLongA
#define SetWindowPos port_SetWindowPos
#define SetWindowTextA port_SetWindowTextA
#define SetWindowsHookExA port_SetWindowsHookExA
#define ShellExecuteA port_ShellExecuteA
#define ShowCursor port_ShowCursor
#define ShowWindow port_ShowWindow
#define Sleep port_Sleep
#define StretchBlt port_StretchBlt
#define SuspendThread port_SuspendThread
#define SystemParametersInfoA port_SystemParametersInfoA
#define TranslateMessage port_TranslateMessage
#define UnhookWindowsHookEx port_UnhookWindowsHookEx
#define UpdateWindow port_UpdateWindow
#define VerQueryValueA port_VerQueryValueA
#define WaitForSingleObject port_WaitForSingleObject
#define WriteFile port_WriteFile
#define joyGetPos port_joyGetPos
#define joyGetPosEx port_joyGetPosEx
#define timeGetTime port_timeGetTime
#define DefWindowProc port_DefWindowProcA
#define SetWindowText port_SetWindowTextA
#define SystemParametersInfo port_SystemParametersInfoA
#define InsertMenuItem port_InsertMenuItemA
#define LoadLibrary port_LoadLibraryA
#define LoadCursor port_LoadCursorA
#define stricmp port_stricmp
#define _stricmp port_stricmp
#define _strnicmp port_strnicmp
#define _strlwr port_strlwr
#define strupr port_strupr
#define rand port_rand
#define qsort port_qsort
void port_qsort(void *, size_t, size_t, int (*)(const void *, const void *));

#endif
