/* The spy window: the game's log in a list, in a thread of its own */
/* cflags: /O2 /Ob2 */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include "title.h"

extern unsigned int mem_get_heap_size(void);    /* 0x42a7d0 */
extern unsigned int mem_free_total(void);       /* 0x42a7e0 */
extern void mem_dump(void);                    /* 0x42a0c0 */

extern int spy_on_44b868;               /* 0x44b868 */
extern LV_ITEM spy_item_44e550;         /* 0x44e550 */
extern unsigned int spy_total_44e578;   /* 0x44e578 */
extern unsigned int spy_free_44e57c;    /* 0x44e57c */
extern LV_COLUMN spy_column_44e580;     /* 0x44e580 */
extern HINSTANCE hinst_453b60;          /* 0x453b60 */
extern HDC hdc_453b64;                  /* 0x453b64 */
extern HICON hicon_453b68;              /* 0x453b68 */
extern int bpp_453b7c;                  /* 0x453b7c */
extern int cursor_cnt_453b88;           /* 0x453b88 */
extern int spy_dx_45ae60;               /* 0x45ae60 */
extern UINT spy_timer_45ae64;           /* 0x45ae64 */
extern TitleBar spy_title_45ae68;       /* 0x45ae68 */
extern DWORD spy_thread_id_45ae90;      /* 0x45ae90 */
extern int spy_dy_45ae94;               /* 0x45ae94 */
extern HWND spy_window_45ae98;          /* 0x45ae98 */
extern HANDLE spy_thread_45ae9c;        /* 0x45ae9c */
extern int spy_lines_45aea0;            /* 0x45aea0 */
extern int saved_field_4db294;          /* 0x4db294: left */
extern int saved_field_4db298;          /* 0x4db298: top */
extern int saved_field_4db29c;          /* 0x4db29c: width */
extern int saved_field_4db2a0;          /* 0x4db2a0: height */
extern int saved_field_4db2a4;          /* 0x4db2a4: 1 maximized, 2 minimized */

DWORD spy_thread(HANDLE ready);

/* 0x42d0e0: start the thread of the spy window, when the option is on */
void spy_start(void)
{
    HANDLE ready;
    if (!spy_on_44b868)
        return;
    ready = CreateEventA(0, 0, 0, 0);
    spy_thread_45ae9c = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)spy_thread, ready, 0, &spy_thread_id_45ae90);
    WaitForSingleObject(ready, INFINITE);
    CloseHandle(ready);
}

/* 0x42d130: close the spy window */
void spy_close(void)
{
    if (spy_window_45ae98) {
        HWND w = spy_window_45ae98;
        spy_window_45ae98 = 0;
        DestroyWindow(w);
    }
    if (spy_thread_45ae9c) {
        CloseHandle(spy_thread_45ae9c);
        spy_thread_45ae9c = 0;
    }
}

/* 0x42d170: add a line of the log to the list */
void spy_line_42d170(char *text)
{
    HWND list;
    if (!spy_window_45ae98)
        return;
    list = GetDlgItem(spy_window_45ae98, 0x3ea);
    spy_item_44e550.iItem = spy_lines_45aea0;
    spy_item_44e550.pszText = text;
    ListView_InsertItem(list, &spy_item_44e550);
    PostMessageA(list, LVM_ENSUREVISIBLE, spy_lines_45aea0, 0);
    spy_lines_45aea0++;
}

BOOL CALLBACK spy_dialog_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

/* 0x42d1e0: the thread of the spy window */
DWORD spy_thread(HANDLE ready)
{
    MSG msg;
    spy_window_45ae98 = CreateDialogParamA(hinst_453b60, MAKEINTRESOURCE(0x66), 0, spy_dialog_proc, 0);
    SetEvent(ready);
    while (GetMessageA(&msg, spy_window_45ae98, 0, 0))
        DispatchMessageA(&msg);
    spy_close();
    return 0;
}

/* 0x42d290: remember where the spy window is */
void spy_save_position(void)
{
    RECT rc;
    if (!spy_window_45ae98)
        return;
    saved_field_4db2a4 = (GetWindowLongA(spy_window_45ae98, GWL_STYLE) & WS_MAXIMIZE) != 0;
    saved_field_4db2a4 |= IsIconic(spy_window_45ae98) << 1;
    if (!saved_field_4db2a4) {
        GetWindowRect(spy_window_45ae98, &rc);
        saved_field_4db294 = rc.left;
        saved_field_4db298 = rc.top;
        saved_field_4db29c = rc.right - rc.left;
        saved_field_4db2a0 = rc.bottom - rc.top;
    }
}

/* 0x42d310: the dialog procedure of the spy window */
BOOL CALLBACK spy_dialog_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc, list_rc, in;
    HWND list;
    char mem[32], line[256];
    switch (msg) {
    case WM_ACTIVATE:
        if (spy_title_45ae68.drawn) {
            title_bar_draw(hwnd, &spy_title_45ae68, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_SIZE:
        {
            GetWindowRect(hwnd, &rc);
            list = GetDlgItem(hwnd, 0x3ea);
            SetWindowPos(list, 0, 0, 0, rc.right - rc.left - spy_dx_45ae60, rc.bottom - rc.top - spy_dy_45ae94,
                         SWP_NOMOVE | SWP_NOZORDER);
            GetClientRect(list, &in);
            spy_column_44e580.cx = in.right - GetSystemMetrics(SM_CXVSCROLL);
            ListView_SetColumn(list, 0, &spy_column_44e580);
            spy_save_position();
            return 1;
        }
    case WM_CLOSE:
        spy_window_45ae98 = 0;
        EndDialog(hwnd, 0);
        KillTimer(hwnd, spy_timer_45ae64);
        spy_save_position();
        PostQuitMessage(0);
        return 0;
    case WM_INITDIALOG:
        {
            spy_timer_45ae64 = SetTimer(hwnd, 1, 250, 0);
            list = GetDlgItem(hwnd, 0x3ea);
            GetWindowRect(hwnd, &rc);
            GetWindowRect(list, &list_rc);
            spy_dy_45ae94 = (rc.bottom - rc.top) - (list_rc.bottom - list_rc.top);
            spy_dx_45ae60 = (rc.right - rc.left) - (list_rc.right - list_rc.left);
            list = GetDlgItem(hwnd, 0x3ea);
            ListView_InsertColumn(list, 0, &spy_column_44e580);
            SendMessageA(hwnd, WM_SIZE, 0, 0);
            memset(&spy_title_45ae68, 0, sizeof spy_title_45ae68);
            SetWindowLongA(hwnd, GWL_EXSTYLE, WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE);
            SetForegroundWindow(hwnd);
            while (cursor_cnt_453b88 < 0)
                cursor_cnt_453b88 = ShowCursor(1);
            memset(&spy_title_45ae68, 0, sizeof spy_title_45ae68);
            spy_title_45ae68.buttons = 7;
            spy_title_45ae68.icon = hicon_453b68;
            spy_title_45ae68.sizable = 1;
            window_update_title(hwnd, &spy_title_45ae68);
            if (saved_field_4db294 != 0x90000000)
                SetWindowPos(hwnd, 0, saved_field_4db294, saved_field_4db298, saved_field_4db29c, saved_field_4db2a0,
                             SWP_SHOWWINDOW);
            return 1;
        }
    case WM_TIMER:
        if (wParam == 1) {
            unsigned int total = mem_get_heap_size() >> 10;
            unsigned int avail = mem_free_total() >> 10;
            if (total != spy_total_44e578 || avail != spy_free_44e57c) {
                sprintf(mem, "%uKB (%uKB free)", total, avail);
                spy_total_44e578 = total;
                spy_free_44e57c = avail;
                SetWindowTextA(GetDlgItem(hwnd, 0x413), mem);
            }
            return 1;
        }
        break;
    case WM_MEASUREITEM:
        if (((MEASUREITEMSTRUCT *)lParam)->CtlID == 0x3ea) {
            ((MEASUREITEMSTRUCT *)lParam)->itemHeight = 14;
            return 1;
        }
        break;
    case WM_DRAWITEM:
        {
            DRAWITEMSTRUCT *d = (DRAWITEMSTRUCT *)lParam;
            if (d->itemID != -1) {
                if (wParam == 0x3ea && d->CtlType == ODT_LISTVIEW) {
                    COLORREF c;
                    list = GetDlgItem(hwnd, 0x3ea);
                    c = GetSysColor(COLOR_WINDOWTEXT);
                    SetBkColor(d->hDC, GetSysColor(COLOR_WINDOW));
                    line[0] = 0;
                    ListView_GetItemText(list, d->itemID, 0, line, 256);
                    if (*(int *)line == ':DIV')
                        c = RGB(0, 0, 0xcc);
                    if (*(int *)line == ':YPS')
                        c = RGB(0xbb, 0, 0xbb);
                    if (*(int *)line == ':TEN')
                        c = RGB(0xcc, 0, 0);
                    if (*(int *)line == ':NIW')
                        c = RGB(0x80, 0x80, 0);
                    if (*(int *)line == ':MEM')
                        c = RGB(0x70, 0, 0xa0);
                    if (*(int *)line == ':DNS')
                        c = RGB(0, 0xa0, 0x70);
                    SetTextColor(d->hDC, c);
                    ExtTextOutA(d->hDC, d->rcItem.left + 4, d->rcItem.top + 1, ETO_OPAQUE | ETO_CLIPPED, &d->rcItem, line,
                                strlen(line), 0);
                }
                return 1;
            }
        }
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 0x3e8:
            ListView_DeleteAllItems(GetDlgItem(hwnd, 0x3ea));
            spy_lines_45aea0 = 0;
            return 1;
        case 0x414:
            mem_dump();
            return 1;
        }
        break;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        bpp_453b7c = GetDeviceCaps(hdc_453b64, BITSPIXEL);
        window_update_title(hwnd, &spy_title_45ae68);
        return 1;
    case WM_NCACTIVATE:
        if (spy_title_45ae68.drawn) {
            title_bar_draw(hwnd, &spy_title_45ae68, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (spy_title_45ae68.drawn) {
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != spy_title_45ae68.width) {
                window_update_title(hwnd, &spy_title_45ae68);
                spy_title_45ae68.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &spy_title_45ae68, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &spy_title_45ae68, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (spy_title_45ae68.drawn) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &spy_title_45ae68, GetActiveWindow() == hwnd, 0);
            return 1;
        }
        break;
    case WM_SETCURSOR:
        {
            unsigned short ht = LOWORD(lParam);
            if (ht == 0x0f || ht == 0x0c)
                SetCursor(LoadCursorA(0, IDC_SIZENS));
            else if (ht == 0x0a || ht == 0x0b)
                SetCursor(LoadCursorA(0, IDC_SIZEWE));
            else if (ht == 0x0d || ht == 0x11)
                SetCursor(LoadCursorA(0, IDC_SIZENWSE));
            else if (ht == 0x0e || ht == 0x10)
                SetCursor(LoadCursorA(0, IDC_SIZENESW));
            else
                SetCursor(LoadCursorA(0, IDC_ARROW));
            return 1;
        }
    }
    return 0;
}
