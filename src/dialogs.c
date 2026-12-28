/* dialogs.c: Errors and dialogs.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "window.h"
#include "dialogs.h"
#include "stubs.h"
#include "anims.h"
#include "particles.h"
#include "netnode.h"
#include "menu.h"
#include "level.h"
#include "sound.h"
#include "layers.h"
#include "player.h"
#include "events.h"
#include "input.h"
#include "masks.h"
#include "objects.h"
#include "heap.h"
#include "display.h"
#include "screen.h"
#include "startup.h"
#include "files.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x408850: a problem with the installation */
void error_reinstall(const char *fmt, ...)
{
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    error_dialog("%s\n\nMake sure Jazz Jackrabbit 2 has been installed correctly and retry. "
                 "If the problem persists, please reinstall Jazz Jackrabbit 2.", buf);
}

/* 0x408890: a problem the player can fix (video mode, sound, memory) */
void error_fixable(const char *fmt, ...)
{
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    error_dialog("%s\n\nPlease solve this problem and restart Jazz Jackrabbit 2.", buf);
}

/* 0x4088d0: a bug in the game */
void error_internal(const char *fmt, ...)
{
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    error_dialog("%s\n\nThis is an internal error and cannot be solved.", buf);
}

/* 0x41fd80: format message, log it, call splash_close, show Information MessageBox */
void info_dialog(const char *fmt, ...)
{
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    log_printf("WIN: Application notified message: %s", buf);
    splash_close();
    MessageBoxA(main_window, buf, "Information", MB_SETFOREGROUND | MB_ICONINFORMATION);
}

/* 0x424f00: show modal dialog, suspending DirectDraw and pausing game timer */
int dialog_show(unsigned short res_id, DLGPROC proc, LPARAM param)
{
    LARGE_INTEGER cnt;
    int ret;
    unsigned int now, t0;
    unsigned char was_dd;

    if (timer_qpc_ok) {
        QueryPerformanceCounter(&cnt);
        __asm {
            mov edx, cnt.HighPart
            mov eax, cnt.LowPart
            div timer_freq
            mov cnt.LowPart, eax
        }
        now = cnt.LowPart;
    } else {
        now = timeGetTime();
    }
    t0 = now - timer_base_ms;
    was_dd = (unsigned char)(video_system == 5);
    if (was_dd)
        display_suspend(0);
    ret = DialogBoxParamA(app_instance, MAKEINTRESOURCEA(res_id), main_window, proc, param);
    if (was_dd)
        display_resume();
    if (timer_qpc_ok) {
        QueryPerformanceCounter(&cnt);
        __asm {
            mov edx, cnt.HighPart
            mov eax, cnt.LowPart
            div timer_freq
            mov cnt.LowPart, eax
        }
        now = cnt.LowPart;
    } else {
        now = timeGetTime();
    }
    timer_pause += (now - t0) - timer_base_ms;
    return ret;
}

/* 0x41d8e0: SEH exception filter showing crash dialog 0x93 */
int crash_filter(void **ep)
{
    unsigned int code;
    LARGE_INTEGER cnt1, cnt2;
    unsigned int raw, t0;
    int ret;

    code = **(unsigned int **)ep;
    if (code != 0xc0000005 && code != 0xc000008e && code != 0xc0000092 &&
        code != 0xc000001d && code != 0xc0000006 && code != 0xc0000094 &&
        code != 0xc0000096 && code != 0xc00000fd)
        return 0;

    if (timer_qpc_ok) {
        QueryPerformanceCounter(&cnt1);
        __asm {
            mov edx, cnt1.HighPart
            mov eax, cnt1.LowPart
            div timer_freq
            mov cnt1.LowPart, eax
        }
        raw = cnt1.LowPart;
    } else {
        raw = timeGetTime();
    }
    t0 = raw - timer_base_ms;
    display_close(0);
    ShowWindow(main_window, 0);
    ret = DialogBoxParamA(app_instance, MAKEINTRESOURCEA(0x93), NULL, dlg_crash_proc, (LPARAM)ep);
    if (timer_qpc_ok) {
        QueryPerformanceCounter(&cnt2);
        __asm {
            mov edx, cnt2.HighPart
            mov eax, cnt2.LowPart
            div timer_freq
            mov cnt2.LowPart, eax
        }
        raw = cnt2.LowPart;
    } else {
        raw = timeGetTime();
    }
    timer_pause += (raw - t0) - timer_base_ms;
    return ret;
}

/* 0x422ea0: DialogProc for command-line options help dialog */
BOOL CALLBACK dlg_options_help(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        return 0;
    case WM_INITDIALOG:
        {
            char buf[512];
            SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
            SetForegroundWindow(hwnd);
            while (cursor_cnt < 0)
                cursor_cnt = ShowCursor(1);
            memset(&dlg_title_shared, 0, sizeof(dlg_title_shared));
            dlg_title_shared.field_04 = 1;
            dlg_title_shared.field_00 = 0;
            dlg_title_shared.field_19 = 0;
            window_update_title(hwnd, &dlg_title_shared);
            sprintf(buf, "%s Command-Line Options\n\nUsage: %s [options] %s",
                    default_title, str_449aec, str_449acc);
            SendDlgItemMessageA(hwnd, 0x411, WM_SETTEXT, 0, (LPARAM)buf);
            if (!dlg_message_icon)
                dlg_message_icon = LoadIconA(0, IDI_ASTERISK);
            SendDlgItemMessageA(hwnd, 0x41d, STM_SETICON, (WPARAM)dlg_message_icon, 0);
            return 1;
        }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 1:
            EndDialog(hwnd, 1);
            return 0;
        }
        break;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_title_shared);
        return 1;
    case WM_NCACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_title_shared.active_flag) {
            RECT rc;
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_title_shared.width) {
                window_update_title(hwnd, &dlg_title_shared);
                dlg_title_shared.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_title_shared.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, 0);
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

/* 0x4242b0: DialogProc for message/exclamation dialog with custom title bar */
BOOL CALLBACK dlg_message(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_message_title.active_flag) {
            title_bar_draw(hwnd, &dlg_message_title, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        return 0;
    case WM_INITDIALOG:
        SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
        SetForegroundWindow(hwnd);
        while (cursor_cnt < 0)
            cursor_cnt = ShowCursor(1);
        memset(&dlg_message_title, 0, sizeof(dlg_message_title));
        dlg_message_title.field_04 = 1;
        dlg_message_title.field_00 = 0;
        dlg_message_title.field_19 = 0;
        window_update_title(hwnd, &dlg_message_title);
        SendDlgItemMessageA(hwnd, 0x40e, WM_SETTEXT, 0, lParam);
        if (!dlg_message_icon)
            dlg_message_icon = LoadIconA(0, IDI_ASTERISK);
        SendDlgItemMessageA(hwnd, 0x41d, STM_SETICON, (WPARAM)dlg_message_icon, 0);
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 1:
            EndDialog(hwnd, 1);
            return 0;
        }
        break;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_message_title);
        return 1;
    case WM_NCACTIVATE:
        if (dlg_message_title.active_flag) {
            title_bar_draw(hwnd, &dlg_message_title, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_message_title.active_flag) {
            RECT rc;
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_message_title.width) {
                window_update_title(hwnd, &dlg_message_title);
                dlg_message_title.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_message_title, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_message_title, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_message_title.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_message_title, GetActiveWindow() == hwnd, 0);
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

/* 0x41c1d0: dialog for a failed allocation: shows the memory of the machine and tries again on demand
 *
 * STRONGLY SUPPORTED: the size asked for and the last memory status were static variables of this function (nothing else uses them). With
 * mem_need declared here the plain sum of field 0x41c matches; declared at file level about 300 forms of that sum did not. They are
 * externs because the addresses are the game's */
BOOL CALLBACK dlg_memory_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    extern int mem_need;
    extern MEMORYSTATUS mem_last;
    RECT rc;

    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        return 0;
    case WM_INITDIALOG: {
        char text[0x200];

        mem_need = lParam;
        sprintf(text, "%s has run out of memory!\nCould not allocate %s KB memory block", default_title, num_kb_in(mem_need));
        SendDlgItemMessageA(hwnd, 0x413, WM_SETTEXT, 0, (LPARAM)text);
        SendDlgItemMessageA(hwnd, 0x41b, WM_SETTEXT, 0, (LPARAM)num_kb_in(mem_need));
        SetTimer(hwnd, 0xcafe, 250, 0);
        SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
        SetForegroundWindow(hwnd);
        while (cursor_cnt < 0)
            cursor_cnt = ShowCursor(1);
        memset(&dlg_title_shared, 0, sizeof(dlg_title_shared));
        dlg_title_shared.field_04 = 1;
        dlg_title_shared.field_00 = 0;
        dlg_title_shared.field_19 = 0;
        window_update_title(hwnd, &dlg_title_shared);
        return 1;
    }
    case WM_TIMER:
        if (wParam == 0xcafe) {
            MEMORYSTATUS ms;
            char text[0x200];

            GlobalMemoryStatus(&ms);
            if (memcmp(&ms, &mem_last, sizeof(ms))) {
                ((void (*)(void *, void *, int))fast_memcpy)(&mem_last, &ms, sizeof(ms));
                SendDlgItemMessageA(hwnd, 0x414, WM_SETTEXT, 0, (LPARAM)num_kb_in(ms.dwTotalPhys));
                SendDlgItemMessageA(hwnd, 0x417, WM_SETTEXT, 0, (LPARAM)num_kb_in(ms.dwAvailPhys));
                SendDlgItemMessageA(hwnd, 0x415, WM_SETTEXT, 0, (LPARAM)num_kb_in(ms.dwTotalPageFile));
                SendDlgItemMessageA(hwnd, 0x418, WM_SETTEXT, 0, (LPARAM)num_kb_in(ms.dwAvailPageFile));
                SendDlgItemMessageA(hwnd, 0x41a, WM_SETTEXT, 0, (LPARAM)num_kb_in(ms.dwAvailPhys + ms.dwAvailPageFile));
                SendDlgItemMessageA(hwnd, 0x41c, WM_SETTEXT, 0, (LPARAM)num_kb_in(ms.dwAvailPageFile - mem_need + ms.dwAvailPhys));
                sprintf(text, "%u%%", ms.dwMemoryLoad);
                SendDlgItemMessageA(hwnd, 0x416, WM_SETTEXT, 0, (LPARAM)text);
                return 0;
            }
        }
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 0x412: {
            void *p = LocalAlloc(LPTR, mem_need);

            if (p)
                EndDialog(hwnd, (int)p);
            return 1;
        }
        case 0x3f2:
            EndDialog(hwnd, 0);
            return 1;
        }
        break;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_title_shared);
        return 1;
    case WM_NCACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_title_shared.active_flag) {
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_title_shared.width) {
                window_update_title(hwnd, &dlg_title_shared);
                dlg_title_shared.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_title_shared.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, 0);
            return 1;
        }
        break;
    case WM_SETCURSOR: {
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

/* 0x4229f0: DialogProc for simple info/about dialog with custom title bar */
BOOL CALLBACK dlg_about(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        return 0;
    case WM_INITDIALOG:
        {
            HWND ctrl;
            SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
            SetForegroundWindow(hwnd);
            while (cursor_cnt < 0)
                cursor_cnt = ShowCursor(1);
            memset(&dlg_title_shared, 0, sizeof(dlg_title_shared));
            dlg_title_shared.field_04 = 1;
            dlg_title_shared.field_00 = 0;
            dlg_title_shared.field_19 = 0;
            window_update_title(hwnd, &dlg_title_shared);
            ctrl = GetDlgItem(hwnd, 0x41d);
            if (ctrl) {
                if (!dlg_message_icon)
                    dlg_message_icon = LoadIconA(0, IDI_ASTERISK);
                SendMessageA(ctrl, STM_SETICON, (WPARAM)dlg_message_icon, 0);
            }
            return 1;
        }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 1:
            EndDialog(hwnd, 1);
            return 0;
        }
        break;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_title_shared);
        return 1;
    case WM_NCACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_title_shared.active_flag) {
            RECT rc;
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_title_shared.width) {
                window_update_title(hwnd, &dlg_title_shared);
                dlg_title_shared.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_title_shared.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, 0);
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

/* 0x422430: DialogProc for Fatal Application Error dialog */
BOOL CALLBACK dlg_fatal_error(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_fatal_title.active_flag) {
            title_bar_draw(hwnd, &dlg_fatal_title, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        return 0;
    case WM_INITDIALOG:
        {
            char buf[512];
            sprintf(buf, "%s signaled the following internal error:\n\n%s",
                    default_title, (const char *)lParam);
            SendDlgItemMessageA(hwnd, 0x3ff, WM_SETTEXT, 0, (LPARAM)buf);
            SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
            SetForegroundWindow(hwnd);
            while (cursor_cnt < 0)
                cursor_cnt = ShowCursor(1);
            memset(&dlg_fatal_title, 0, sizeof(dlg_fatal_title));
            dlg_fatal_title.field_04 = 1;
            dlg_fatal_title.field_00 = 0;
            dlg_fatal_title.field_19 = 0;
            window_update_title(hwnd, &dlg_fatal_title);
            return 1;
        }
    case WM_DRAWITEM:
        if (wParam == 0x42f) {
            LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
            HFONT font = CreateFontA(GetDeviceCaps(dis->hDC, LOGPIXELSY) / 3,
                                     0, 0, 0, 700, 0, 0, 0, 0, 0, 1, 0, 0x20, "Arial");
            HGDIOBJ old = SelectObject(dis->hDC, font);
            DrawTextA(dis->hDC, fatal_error_text, strlen(fatal_error_text),
                      &dis->rcItem, 0x825);
            SelectObject(dis->hDC, old);
            return 1;
        }
        break;
    case WM_COMMAND:
        if (LOWORD(wParam) == 0x3eb) {
            EndDialog(hwnd, 0);
            return 1;
        }
        break;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_fatal_title);
        return 1;
    case WM_NCACTIVATE:
        if (dlg_fatal_title.active_flag) {
            title_bar_draw(hwnd, &dlg_fatal_title, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_fatal_title.active_flag) {
            RECT rc;
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_fatal_title.width) {
                window_update_title(hwnd, &dlg_fatal_title);
                dlg_fatal_title.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_fatal_title, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_fatal_title, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_fatal_title.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_fatal_title, GetActiveWindow() == hwnd, 0);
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

/* 0x424da0: show modal dialog (param=0), suspending DirectDraw and pausing game timer */
int dialog_show_param(unsigned short res_id, DLGPROC proc)
{
    LARGE_INTEGER cnt2;
    unsigned int now, t0, t1;
    unsigned char was_dd;
    int ret;

    if (timer_qpc_ok) {
        LARGE_INTEGER cnt1;
        QueryPerformanceCounter(&cnt1);
        __asm {
            mov edx, cnt1.HighPart
            mov eax, cnt1.LowPart
            div timer_freq
            mov cnt1.LowPart, eax
        }
        now = cnt1.LowPart;
    } else {
        now = timeGetTime();
    }
    t0 = now - timer_base_ms;

    if (timer_qpc_ok) {
        QueryPerformanceCounter(&cnt2);
        __asm {
            mov edx, cnt2.HighPart
            mov eax, cnt2.LowPart
            div timer_freq
            mov cnt2.LowPart, eax
        }
        now = cnt2.LowPart;
    } else {
        now = timeGetTime();
    }
    t1 = now - timer_base_ms;
    was_dd = (unsigned char)(video_system == 5);
    if (was_dd)
        display_suspend(0);
    ret = DialogBoxParamA(app_instance, MAKEINTRESOURCEA(res_id), main_window, proc, 0);
    if (was_dd)
        display_resume();
    if (timer_qpc_ok) {
        QueryPerformanceCounter(&cnt2);
        __asm {
            mov edx, cnt2.HighPart
            mov eax, cnt2.LowPart
            div timer_freq
            mov cnt2.LowPart, eax
        }
        now = cnt2.LowPart;
    } else {
        now = timeGetTime();
    }
    timer_pause += (now - t1) - timer_base_ms;

    if (timer_qpc_ok) {
        QueryPerformanceCounter(&cnt2);
        __asm {
            mov edx, cnt2.HighPart
            mov eax, cnt2.LowPart
            div timer_freq
            mov cnt2.LowPart, eax
        }
        now = cnt2.LowPart;
    } else {
        now = timeGetTime();
    }
    timer_pause += (now - t0) - timer_base_ms;
    return ret;
}

/* 0x420d00: write a line to the log */
void log_printf(const char *fmt, ...)
{
    char text[0x800];
    char line[0x800];
    va_list va;

    WaitForSingleObject(log_mutex, INFINITE);
    va_start(va, fmt);
    vsprintf(text, fmt, va);
    sprintf(line, "%s\r\n", text);
    spy_line(text);
    if (log_file) {
        file_write(log_file, line, strlen(line));
        if (log_flush)
            file_flush(log_file);
    }
    ReleaseMutex(log_mutex);
}

/* 0x41fa50: leave full screen, show an error in a dialog, and quit */
void error_dialog(const char *fmt, ...)
{
    char text[0x200];
    va_list va;
    unsigned int t;

    if (in_error)
        return;
    in_error = 1;
    va_start(va, fmt);
    vsprintf(text, fmt, va);
    log_printf("WIN: Application notified error: %s", text);
    if (video_system == 5)
        display_close(0);
    splash_close();
    ShowWindow(main_window, SW_HIDE);
    t = timer_now_in();
    display_close(0);
    ShowWindow(main_window, SW_HIDE);
    DialogBoxParamA(app_instance, MAKEINTRESOURCE(0x7b), 0, (DLGPROC)dlg_fatal_error, (LPARAM)text);
    timer_pause += timer_now_in() - t;
    program_exit();
}

/* 0x423bf0: dialog that shows a text file (lParam: its name) in a rich edit control */
BOOL CALLBACK dlg_viewer_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc;

    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_SIZE:
        GetClientRect(hwnd, &rc);
        SetWindowPos(viewer_edit, 0, 0, 0, rc.right, rc.bottom, SWP_NOZORDER);
        return 0;
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        return 0;
    case WM_INITDIALOG: {
        char title[128];
        EditStream es;
        File *f;
        HANDLE icon;

        f = file_open_read((const char *)lParam);
        if (!f) {
            dialog_in(0x8c, dlg_message, lParam);
            EndDialog(hwnd, 0);
            return 1;
        }
        sprintf(title, "Viewing File: %s", (const char *)lParam);
        SendMessageA(hwnd, WM_SETTEXT, 0, (LPARAM)title);
        LoadLibraryA("RICHED32.DLL");
        GetClientRect(hwnd, &rc);
        viewer_edit = CreateWindowExA(0, "RichEdit", "", 0x50310a84, 1, 1, rc.right - 2, rc.bottom - 2,
                                             hwnd, 0, app_instance, 0);
        es.cookie = f;
        es.error = 0;
        es.read = memory_file_read;
        SendMessageA(viewer_edit, 0x449, 2, (LPARAM)&es);
        SendMessageA(viewer_edit, EM_SETREADONLY, 1, 0);
        HideCaret(viewer_edit);
        icon = LoadImageA(app_instance, MAKEINTRESOURCEA(0x8a), IMAGE_ICON, 16, 16, LR_SHARED);
        SendMessageA(hwnd, WM_SETICON, 1, (LPARAM)icon);
        SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
        SetForegroundWindow(hwnd);
        while (cursor_cnt < 0)
            cursor_cnt = ShowCursor(1);
        memset(&dlg_title_shared, 0, sizeof(dlg_title_shared));
        dlg_title_shared.field_04 = 7;
        dlg_title_shared.field_00 = (int)icon;
        dlg_title_shared.field_19 = 1;
        window_update_title(hwnd, &dlg_title_shared);
        return 1;
    }
    case WM_COMMAND:
        if ((wParam & 0xffff) == 1) {
            EndDialog(hwnd, wParam & 0xffff);
            return 0;
        }
        break;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_title_shared);
        return 1;
    case WM_NCACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_title_shared.active_flag) {
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_title_shared.width) {
                window_update_title(hwnd, &dlg_title_shared);
                dlg_title_shared.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_title_shared.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, 0);
            return 1;
        }
        break;
    case WM_SETCURSOR: {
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

/* 0x4218b0: the crash dialog: the registers, what went wrong and where */
int __stdcall dlg_crash_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char rw[2][16] = { "\"read\" from", "\"write\" to" };
    RECT rc;

    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_crash_title.active_flag) {
            title_bar_draw(hwnd, &dlg_crash_title, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, 1);
        return 0;
    case WM_INITDIALOG: {
        CONTEXT *ctx = ((EXCEPTION_POINTERS *)lParam)->ContextRecord;
        EXCEPTION_RECORD *rec = ((EXCEPTION_POINTERS *)lParam)->ExceptionRecord;
        char text[0x200];

        sprintf(text, "%Xh\n%Xh\n%Xh\n%Xh\n%Xh\n%Xh\n%Xh", ctx->Eax, ctx->Ebx, ctx->Ecx, ctx->Edx, ctx->Esi, ctx->Edi, ctx->Ebp);
        SendDlgItemMessageA(hwnd, 0x422, WM_SETTEXT, 0, (LPARAM)text);
        sprintf(text, "%04Xh\n%04Xh\n%04Xh\n%04Xh", ctx->SegDs, ctx->SegEs, ctx->SegFs, ctx->SegGs);
        SendDlgItemMessageA(hwnd, 0x423, WM_SETTEXT, 0, (LPARAM)text);
        sprintf(text, "%04Xh:%08Xh\n%04Xh:%08Xh\n%04Xh:%08Xh", ctx->SegCs, ctx->Eip, ctx->SegSs, ctx->Esp, ctx->SegSs, ctx->Ebp);
        SendDlgItemMessageA(hwnd, 0x424, WM_SETTEXT, 0, (LPARAM)text);
        sprintf(text, "%s has ", default_title);
        switch (rec->ExceptionCode) {
        case EXCEPTION_BREAKPOINT:
            strcpy(err_name, "Breakpoint");
            strcat(text, "caused a Breakpoint Exception");
            break;
        case EXCEPTION_ACCESS_VIOLATION:
            strcpy(err_name, "Access Violation");
            strcat(text, "caused an access violation");
            break;
        case EXCEPTION_FLT_STACK_CHECK:
            strcpy(err_name, "Stack Overflow");
            strcat(text, "caused a (floating point) Stack Overflow");
            break;
        case EXCEPTION_STACK_OVERFLOW:
            strcpy(err_name, "Stack Overflow");
            strcat(text, "caused a Stack Overflow");
            break;
        case EXCEPTION_IN_PAGE_ERROR:
            strcpy(err_name, "Page Fault");
            strcat(text, "caused a Page Fault");
            break;
        case EXCEPTION_ILLEGAL_INSTRUCTION:
            strcpy(err_name, "Illegal Opcode");
            strcat(text, "attempted to execute an Illegal Instruction");
            break;
        case EXCEPTION_PRIV_INSTRUCTION:
            strcpy(err_name, "Private Instruction");
            strcat(text, "attempted to execute a Priviledged Instruction");
            break;
        case EXCEPTION_INT_DIVIDE_BY_ZERO:
            strcpy(err_name, "Divide by Zero");
            strcat(text, "performed a Divide by Zero");
            break;
        case EXCEPTION_FLT_DIVIDE_BY_ZERO:
            strcpy(err_name, "Divide by Zero");
            strcat(text, "performed a floating-point Divide by Zero");
            break;
        }
        sprintf(text + strlen(text), " at address %08Xh", rec->ExceptionAddress);
        if (rec->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
            sprintf(text + strlen(text), " by attempting to %s address %08Xh", rw[rec->ExceptionInformation[0]], rec->ExceptionInformation[1]);
        log_printf("WIN: %s", text);
        strcat(text, ".");
        SendDlgItemMessageA(hwnd, 0x421, WM_SETTEXT, 0, (LPARAM)text);
        sprintf(text, "Application Error - %s", err_name);
        SendMessageA(hwnd, WM_SETTEXT, 0, (LPARAM)text);
        SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
        SetForegroundWindow(hwnd);
        while (cursor_cnt < 0)
            cursor_cnt = ShowCursor(1);
        memset(&dlg_crash_title, 0, sizeof(dlg_crash_title));
        dlg_crash_title.field_04 = 1;
        dlg_crash_title.field_00 = 0;
        dlg_crash_title.field_19 = 0;
        window_update_title(hwnd, &dlg_crash_title);
        return 1;
    }
    case WM_DRAWITEM:
        if (wParam == 0x41e) {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lParam;
            HGDIOBJ old = SelectObject(dis->hDC, CreateFontA(GetDeviceCaps(dis->hDC, LOGPIXELSY) / 3, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 1, 0, 0x20, "Arial"));

            DrawTextA(dis->hDC, err_name, strlen(err_name), &dis->rcItem, 0x825);
            SelectObject(dis->hDC, old);
            return 1;
        }
        break;
    case WM_COMMAND:
        if (LOWORD(wParam) == 0x41f)
            EndDialog(hwnd, 0);
        return 1;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_crash_title);
        return 1;
    case WM_NCACTIVATE:
        if (dlg_crash_title.active_flag) {
            title_bar_draw(hwnd, &dlg_crash_title, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_crash_title.active_flag) {
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_crash_title.width) {
                window_update_title(hwnd, &dlg_crash_title);
                dlg_crash_title.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_crash_title, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_crash_title, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_crash_title.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_crash_title, GetActiveWindow() == hwnd, 0);
            return 1;
        }
        break;
    case WM_SETCURSOR: {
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

/* 0x425830: DialogProc for "Sound Device Busy" retry dialog */
BOOL CALLBACK dlg_sound_busy(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_sound_busy_title.active_flag) {
            title_bar_draw(hwnd, &dlg_sound_busy_title, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, 0xc);
        return 0;
    case WM_INITDIALOG:
        SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
        SetForegroundWindow(hwnd);
        while (cursor_cnt < 0)
            cursor_cnt = ShowCursor(1);
        memset(&dlg_sound_busy_title, 0, sizeof(dlg_sound_busy_title));
        dlg_sound_busy_title.field_04 = 1;
        dlg_sound_busy_title.field_00 = 0;
        dlg_sound_busy_title.field_19 = 0;
        window_update_title(hwnd, &dlg_sound_busy_title);
        return 1;
    case WM_COMMAND:
        if (LOWORD(wParam) == 2) {
            sound_busy_dialog_on = (unsigned char)(SendDlgItemMessageA(hwnd, 0x42d, BM_GETCHECK, 0, 0) == 0);
            EndDialog(hwnd, 0xc);
            return 0;
        }
        if (LOWORD(wParam) == 4) {
            if (galaxy_output_start(sound_driver_pref ? sound_window : 0, mix_flags, dword_44c624) == 0) {
                sound_on = 1;
                sound_busy_dialog_on = (unsigned char)(SendDlgItemMessageA(hwnd, 0x42d, BM_GETCHECK, 0, 0) == 0);
                EndDialog(hwnd, 0);
                return 0;
            }
        }
        break;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_sound_busy_title);
        return 1;
    case WM_NCACTIVATE:
        if (dlg_sound_busy_title.active_flag) {
            title_bar_draw(hwnd, &dlg_sound_busy_title, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_sound_busy_title.active_flag) {
            RECT rc;
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_sound_busy_title.width) {
                window_update_title(hwnd, &dlg_sound_busy_title);
                dlg_sound_busy_title.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_sound_busy_title, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_sound_busy_title, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_sound_busy_title.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_sound_busy_title, GetActiveWindow() == hwnd, 0);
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

/* 0x420dc0: dialog with the sound settings: volumes, on and off, mixing rate and options */
BOOL CALLBACK dlg_sound_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc;

    if (snd_icon_on == -1) {
        snd_icons[0] = LoadIconA(app_instance, MAKEINTRESOURCEA(0x7a));
        snd_icons[1] = LoadIconA(app_instance, MAKEINTRESOURCEA(0x78));
        mus_icons[0] = LoadIconA(app_instance, MAKEINTRESOURCEA(0x8c));
        mus_icons[1] = LoadIconA(app_instance, MAKEINTRESOURCEA(0x8b));
    }
    if (snd_dialog == hwnd) {
        snd_icon_in(hwnd);
        mus_icon_in(hwnd);
    }
    switch (msg) {
    case WM_ACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, (wParam == 1 || wParam == 2) ? 1 : 0, 0);
            return 1;
        }
        break;
    case WM_CLOSE:
        sfx_volume_scale = old_sound;
        music_volume_scale = old_music;
        *(int *)&sfx_volume = old_sound_vol;
        *(int *)&music_volume = old_music_vol;
        volumes_apply();
        EndDialog(hwnd, 0);
        return 0;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        window_update_title(hwnd, &dlg_title_shared);
        return 1;
    case WM_INITDIALOG:
        old_sound = sfx_volume_scale;
        old_music = music_volume_scale;
        old_sound_vol = *(int *)&sfx_volume;
        old_music_vol = *(int *)&music_volume;
        old_rate = mix_rate;
        snd_dialog = hwnd;
        SendDlgItemMessageA(hwnd, 0x3f9, 0x413, 0, 0);
        SendDlgItemMessageA(hwnd, 0x3f9, 0x409, 0, 0);
        SendDlgItemMessageA(hwnd, 0x3f9, 0x406, 0, 0x800000);
        SendDlgItemMessageA(hwnd, 0x3f9, 0x414, 0x13, 0);
        SendDlgItemMessageA(hwnd, 0x3f9, 0x405, 1, 0x80 - *(int *)&music_volume);
        SendDlgItemMessageA(hwnd, 0x3fb, 0x413, 0, 0);
        SendDlgItemMessageA(hwnd, 0x3fb, 0x409, 0, 0);
        SendDlgItemMessageA(hwnd, 0x3fb, 0x406, 0, 0x800000);
        SendDlgItemMessageA(hwnd, 0x3fb, 0x414, 0x13, 0);
        SendDlgItemMessageA(hwnd, 0x3fb, 0x405, 1, 0x80 - *(int *)&sfx_volume);
        SendDlgItemMessageA(hwnd, 0x3fa, BM_SETCHECK, (unsigned char)*(int *)&music_volume_scale ^ 1, 0);
        SendDlgItemMessageA(hwnd, 0x3fd, BM_SETCHECK, (unsigned char)*(int *)&sfx_volume_scale ^ 1, 0);
        SendDlgItemMessageA(hwnd, 0x3fc, BM_SETCHECK, mix_rate == 11025, 0);
        SendDlgItemMessageA(hwnd, 0x3fe, BM_SETCHECK, mix_rate == 22050, 0);
        SendDlgItemMessageA(hwnd, 0x3ff, BM_SETCHECK, mix_rate == 44100, 0);
        SendDlgItemMessageA(hwnd, 0x411, BM_SETCHECK, ((unsigned int)mix_flags >> 2) & 1, 0);
        SendDlgItemMessageA(hwnd, 0x40f, BM_SETCHECK, ((unsigned int)mix_flags >> 1) & 1, 0);
        SendDlgItemMessageA(hwnd, 0x410, BM_SETCHECK, mix_flags & 1, 0);
        SendDlgItemMessageA(hwnd, 0x412, BM_SETCHECK, sound_driver_pref != 0, 0);
        snd_icon_on = -10;
        SetWindowLongA(hwnd, GWL_EXSTYLE, 0x300);
        SetForegroundWindow(hwnd);
        while (cursor_cnt < 0)
            cursor_cnt = ShowCursor(1);
        memset(&dlg_title_shared, 0, sizeof(dlg_title_shared));
        dlg_title_shared.field_04 = 1;
        dlg_title_shared.field_00 = 0;
        dlg_title_shared.field_19 = 0;
        window_update_title(hwnd, &dlg_title_shared);
        return 1;
    case WM_VSCROLL:
        if ((HWND)lParam == GetDlgItem(hwnd, 0x3f9)) {
            *(int *)&music_volume = 0x80 - SendDlgItemMessageA(hwnd, 0x3f9, 0x400, 0, 0);
            volumes_apply();
            mus_icon_in(hwnd);
            return 0;
        }
        if ((HWND)lParam == GetDlgItem(hwnd, 0x3fb)) {
            *(int *)&sfx_volume = 0x80 - SendDlgItemMessageA(hwnd, 0x3fb, 0x400, 0, 0);
            volumes_apply();
            snd_icon_in(hwnd);
            return 0;
        }
        return 1;
    case WM_COMMAND:
        switch (wParam & 0xffff) {
        case 0x3fd:
            sfx_volume_scale = (char)SendDlgItemMessageA(hwnd, 0x3fd, BM_GETCHECK, 0, 0) ^ 1;
            volumes_apply();
            return 0;
        case 0x3fa:
            music_volume_scale = (char)SendDlgItemMessageA(hwnd, 0x3fa, BM_GETCHECK, 0, 0) ^ 1;
            volumes_apply();
            return 0;
        case 0x3f2:
            sfx_volume_scale = old_sound;
            music_volume_scale = old_music;
            *(int *)&sfx_volume = old_sound_vol;
            *(int *)&music_volume = old_music_vol;
            if (byte_44c618) {
                galaxy_output_stop();
                mix_rate = old_rate;
                galaxy_set_rate((unsigned short)mix_rate);
                audio_output_start();
            }
            volumes_apply();
        case 0x3f3:
            EndDialog(hwnd, 0);
            return 1;
        case 0x3ff:
            if (byte_44c618) {
                galaxy_output_stop();
                mix_rate = 44100;
                galaxy_set_rate(44100);
                audio_output_start();
                return 0;
            }
            break;
        case 0x3fe:
            if (byte_44c618) {
                galaxy_output_stop();
                mix_rate = 22050;
                galaxy_set_rate(22050);
                audio_output_start();
                return 0;
            }
            break;
        case 0x3fc:
            if (byte_44c618) {
                galaxy_output_stop();
                mix_rate = 11025;
                galaxy_set_rate(11025);
                audio_output_start();
                return 0;
            }
            break;
        case 0x411:
            if (byte_44c618) {
                galaxy_output_stop();
                mix_flags ^= 4;
                audio_output_start();
                return 0;
            }
            break;
        case 0x40f:
            if (byte_44c618) {
                galaxy_output_stop();
                mix_flags ^= 2;
                audio_output_start();
                return 0;
            }
            break;
        case 0x410:
            if (byte_44c618) {
                galaxy_output_stop();
                mix_flags ^= 1;
                audio_output_start();
                return 0;
            }
            break;
        case 0x412:
            if (byte_44c618) {
                galaxy_output_stop();
                sound_driver_pref ^= 1;
                audio_output_start();
                return 0;
            }
            break;
        }
        break;
    case WM_NCACTIVATE:
        if (dlg_title_shared.active_flag) {
            title_bar_draw(hwnd, &dlg_title_shared, wParam, 0);
            return wParam;
        }
        break;
    case WM_NCPAINT:
        if (dlg_title_shared.active_flag) {
            GetWindowRect(hwnd, &rc);
            if (rc.right - rc.left != dlg_title_shared.width) {
                window_update_title(hwnd, &dlg_title_shared);
                dlg_title_shared.width = rc.right - rc.left;
            }
            if (wParam <= 1) {
                HRGN rgn = CreateRectRgnIndirect(&rc);
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, rgn);
                DefWindowProcA(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
                DeleteObject(rgn);
                return 1;
            } else {
                title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, (HRGN)wParam);
                DefWindowProcA(hwnd, WM_NCPAINT, wParam, lParam);
                return 1;
            }
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (dlg_title_shared.active_flag) {
            DefWindowProcA(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
            title_bar_draw(hwnd, &dlg_title_shared, GetActiveWindow() == hwnd, 0);
            return 1;
        }
        break;
    case WM_SETCURSOR: {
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
