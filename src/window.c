/* window.c: Window, messages and time.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

#include <windows.h>
#include <ddraw.h>
/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "masks.h"
#include "heap.h"
#include "menu.h"
#include "behaviours.h"
#include "files.h"
#include "anims.h"
#include "dialogs.h"
#include "objects.h"
#include "startup.h"
#include "stubs.h"
#include "screen.h"
#include "window.h"
#include "netnode.h"
#include "display.h"
#include "input.h"
#include "particles.h"
#include "sound.h"
#include "events.h"
#include "level.h"
#include "layers.h"
#include "player.h"
#include "helpers.h"

extern int win_border_w;                /* 0x452c60: here, not in window.h: window_proc needs it after the others */

/* 0x424cd0: query screensaver and power-off timeouts and schedule next deadlines */
void screensaver_deadlines(void)
{
    LARGE_INTEGER cnt;
    unsigned int now;

    ss_timeout = 300;
    SystemParametersInfoA(SPI_GETSCREENSAVETIMEOUT, 0, &ss_timeout, 0);
    pwr_timeout = ss_timeout * 2;
    SystemParametersInfoA(SPI_GETLOWPOWERTIMEOUT, 0, &pwr_timeout, 0);
    dword_4539c8 = 0;
    ss_timeout *= 1000;
    pwr_timeout *= 1000;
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
    now -= timer_base_ms;
    ss_next = now + ss_timeout;
    pwr_next = now + pwr_timeout;
}

/* 0x41e610: the window procedure: title bar, cursor, keys and mouse into their queues, menu commands, sizing in whole multiples
 *
 * CONFIRMED by experiment: screen_height and win_border_w have to be declared where they are now, the compiler orders the terms of a sum by it.
 * SPECULATIVE: the spelling of the last entry as (&window_scales[scale_count])[-1], and border used in the vertical half only. Other
 * spellings match too ((window_scales - 1)[scale_count]); window_scales[scale_count - 1] does not. i has to be an int */
LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int border;
    extern int screen_height;           /* 0x4db258 */
    RECT rc;
    LRESULT res;
    RECT work;
    VideoMode m;

    if (flag_453b74)
        return DefWindowProc(hwnd, LOWORD(msg), wParam, lParam);
    switch (LOWORD(msg)) {
    case WM_CREATE:
        WINSTATE.pad_08[0] = 0;
        WINSTATE.pad_08[1] = 0;
        WINSTATE.field_00 = (int)window_icon;
        WINSTATE.field_04 = 7;
        WINSTATE.field_19 = 1;
        tile_strip_buf = 0;
        window_update_title(hwnd, window_state);
        break;
    case WM_SIZE:
        GetClientRect(hwnd, &win_rect);
        GetWindowRect(hwnd, &rc);
        if (rc.right - rc.left != WINSTATE.width) {
            window_update_title(hwnd, window_state);
            WINSTATE.width = rc.right - rc.left;
        }
        if (video_system == 4 && !IsIconic(main_window) && !(suspend_flags & 3) && window_scale_mode == 4) {
            m = video_mode_default;
            m.width = win_w - 1;
            m.height = win_h - 1;
            VIDEO_SET(&m);
        }
        return 0;
    case WM_KILLFOCUS:
        memset(keys_held, 0, 0x200);
        break;
    case WM_SETFOCUS: {
        int i;

        memset(keys_held, 0, 0x203);
        for (i = 2; i < 0x100; i++)
            keys_held[i] = ((unsigned)GetAsyncKeyState(i) >> 15) & 1;
        keys_held[0x200] = GetKeyState(VK_CAPITAL) & 1;
        keys_held[0x202] = GetKeyState(VK_SCROLL) & 1;
        keys_held[0x201] = GetKeyState(VK_NUMLOCK) & 1;
        break;
    }
    case WM_CLOSE:
        quit_flag = 1;
        return 0;
    case WM_ACTIVATEAPP:
        byte_453bcc = wParam == 0;
        break;
    case WM_SETTEXT:
        if (win_mode == 2 || !WINSTATE.active_flag)
            break;
        LockWindowUpdate(hwnd);
        DefWindowProc(hwnd, WM_SETTEXT, wParam, lParam);
        LockWindowUpdate(0);
        title_bar_draw(hwnd, window_state, GetActiveWindow() == hwnd, 0);
        return 1;
    case WM_SYSCOLORCHANGE:
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:
        desktop_bpp = GetDeviceCaps(desktop_dc, BITSPIXEL);
        win_border_w = GetSystemMetrics(SM_CXFRAME) * 2 + 5;
        win_border_h = GetSystemMetrics(SM_CYFRAME) * 2 + GetSystemMetrics(SM_CYCAPTION) + 5;
        if (!flag_4548b0)
            win_border_h += GetSystemMetrics(SM_CYMENU);
        window_resize();
        video_modes_list();
        window_update_title(hwnd, window_state);
        return 0;
    case WM_PAINT:
        if (video_system == 5) {
            PAINTSTRUCT ps;

            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
            return 1;
        }
        window_paint(hwnd);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SETCURSOR: {
        unsigned short hit = (unsigned short)lParam;

        if (hit == HTCLIENT) {
            if (cursor_mode && (cursor_mode != 2 || video_system != 5)) {
                if (cursor_cnt < 0)
                    cursor_cnt = ShowCursor(1);
                SetCursor(LoadCursor(0, IDC_ARROW));
                return 1;
            }
            if (cursor_cnt >= 0)
                cursor_cnt = ShowCursor(0);
            return 1;
        }
        if (cursor_cnt < 0)
            cursor_cnt = ShowCursor(1);
        if (hit == HTBOTTOM || hit == HTTOP)
            SetCursor(LoadCursor(0, IDC_SIZENS));
        else if (hit == HTLEFT || hit == HTRIGHT)
            SetCursor(LoadCursor(0, IDC_SIZEWE));
        else if (hit == HTTOPLEFT || hit == HTBOTTOMRIGHT)
            SetCursor(LoadCursor(0, IDC_SIZENWSE));
        else if (hit == HTTOPRIGHT || hit == HTBOTTOMLEFT)
            SetCursor(LoadCursor(0, IDC_SIZENESW));
        else
            SetCursor(LoadCursor(0, IDC_ARROW));
        return 1;
    }
    case WM_GETMINMAXINFO:
        if (screen_width <= 0 || screen_height <= 0)
            return 1;
        if (window_scale_mode != 4) {
            {
                MINMAXINFO *m = (MINMAXINFO *)lParam;

                m->ptMinTrackSize.x = win_border_w + screen_width;
                m->ptMinTrackSize.y = win_border_h + screen_height;
            }
        }
        return 0;
    case WM_NCPAINT:
        if (video_system != 4 || IsIconic(main_window) || (suspend_flags & 3))
            return 0;
        GetWindowRect(hwnd, &rc);
        if (rc.right - rc.left != WINSTATE.width) {
            window_update_title(hwnd, window_state);
            WINSTATE.width = rc.right - rc.left;
        }
        if (!WINSTATE.active_flag)
            break;
        if (wParam <= 1) {
            HRGN rgn = CreateRectRgnIndirect(&rc);

            title_bar_draw(hwnd, window_state, GetActiveWindow() == hwnd, rgn);
            res = DefWindowProc(hwnd, WM_NCPAINT, (WPARAM)rgn, lParam);
            DeleteObject(rgn);
        } else {
            title_bar_draw(hwnd, window_state, GetActiveWindow() == hwnd, (HRGN)wParam);
            res = DefWindowProc(hwnd, WM_NCPAINT, wParam, lParam);
        }
        return res;
    case WM_NCACTIVATE:
        if (video_system != 4 || IsIconic(main_window) || (suspend_flags & 3))
            break;
        if (!WINSTATE.active_flag)
            break;
        title_bar_draw(hwnd, window_state, wParam, 0);
        return 1;
    case WM_NCLBUTTONDOWN:
        if (win_mode == 2 || !WINSTATE.active_flag)
            break;
        DefWindowProc(hwnd, WM_NCLBUTTONDOWN, wParam, lParam);
        title_bar_draw(hwnd, window_state, GetActiveWindow() == hwnd, 0);
        return 1;
    case WM_CHAR:
    case WM_DEADCHAR:
        if (!in_menu)
            key_queue[key_queue_count++ & 0xff] = (char)wParam;
        return 0;
    case WM_COMMAND: {
        unsigned int cmd = wParam & 0xffff;
        VideoMode m;

        if (cmd >= 0xa032 && cmd <= 0xa095) {
            if (mode_change_cb) {
                unsigned int dim = menu_modes[cmd - 0xa032];
                m = video_mode_default;

                m.width = dim & 0xffff;
                m.height = (dim >> 16) & 0xfff;
                m.driver = (dim >> 28) & 0xf;
                VIDEO_SET(&m);
            }
        } else if (cmd >= 0x9dd0 && cmd < 0x9ed0) {
            MenuDef *item = &menu_table[cmd - 0x9dd0];

            switch (item->id & 0xff) {
            case 0x46:
                byte_453bcc ^= 4;
                break;
            case 0x45:
                quit_flag = 3;
                break;
            case 0x40:
                if ((unsigned int)ShellExecuteA(main_window, "open", (char *)item->ptr, "", "", SW_SHOWNORMAL) <= 32)
                    info_dialog(no_browser);
                break;
            case 0x41:
                dialog_in(0x89, dlg_viewer_proc, (LPARAM)item->ptr);
                break;
            case 0x42: {
                unsigned int t = timer_now_in();

                dialog_in(0x77, dlg_sound_proc, 0);
                timer_pause += timer_now_in() - t;
                break;
            }
            case 0x43:
                music_volume_scale ^= 1;
                volumes_apply();
                break;
            case 0x44:
                sfx_volume_scale ^= 1;
                volumes_apply();
                break;
            case 0x21:
                ((void (*)(int))item->ptr)(item->value);
                break;
            case 0x22:
                *(char *)item->ptr = !*(char *)item->ptr;
                break;
            case 0x23:
                *(char *)item->ptr ^= (char)item->value;
                break;
            case 0x24:
                *(int *)item->ptr ^= item->value;
                break;
            case 0x25:
                *(int *)item->ptr = item->value;
                break;
            case 0x33:
                free_scale ^= 1;
                if (!free_scale)
                    window_resize();
                break;
            }
        } else {
            switch (cmd) {
            case 0xa028:
            case 0xa029:
            case 0xa02b: {
                cmd = (cmd - 0xa027) * 8;
                log_printf("WIN: Switch to bit depth %u BPP", cmd);
                m = video_mode_default;
                m.bpp = (unsigned char)cmd;
                m.has_masks = 0;
                VIDEO_SET(&m);
                break;
            }
            }
        }
        break;
    }
    case WM_SYSCOMMAND:
        switch (wParam & 0xfff0) {
        case SC_MINIMIZE:
            if (flag_4548bc && video_system == 4)
                break;
            display_suspend(1);
            return 0;
        case SC_KEYMENU:
            if (!flag_4548b4)
                break;
            return 0;
        case SC_MONITORPOWER:
            if ((dword_4539c8 & 1) || timer_now_in() < pwr_next)
                return 0;
            log_printf("WIN: Monitor low-power activating");
            pause_wanted = 1;
            break;
        case SC_SCREENSAVE:
            if ((dword_4539c8 & 1) || timer_now_in() < ss_next)
                return 0;
            log_printf("WIN: Screensaver activating");
            pause_wanted = 1;
            break;
        }
        break;
    case WM_INITMENU:
        menu_build();
        return 0;
    case WM_ENTERMENULOOP:
        in_menu = 1;
        return 0;
    case WM_EXITMENULOOP: {
        int i;

        in_menu = 0;
        for (i = 0; i < 0x200; i++) {
            if (keys_held[i]) {
                keys_held[i] = 0;
                ((unsigned short *)key2_queue)[key2_queue_count++ & 0xff] = i | 0x8000;
            }
        }
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        SetForegroundWindow(hwnd);
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
        mouse_message(wParam, lParam);
        break;
    case WM_SIZING: {
        RECT *r = (RECT *)lParam;
        unsigned int sx, sy;
        int i;
        int w, h;

        if (free_scale == 1 || screen_width <= 0 || screen_height <= 0)
            return 1;
        SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0);
        if (window_scale_mode == 0) {
            if (wParam == WMSZ_LEFT || wParam == WMSZ_BOTTOMLEFT || wParam == WMSZ_TOPLEFT)
                r->left = r->right - win_border_w - screen_width;
            if (wParam == WMSZ_RIGHT || wParam == WMSZ_BOTTOMRIGHT || wParam == WMSZ_TOPRIGHT)
                r->right = r->left + win_border_w + screen_width;
            if (wParam == WMSZ_TOP || wParam == WMSZ_TOPLEFT || wParam == WMSZ_TOPRIGHT)
                r->top = r->bottom - win_border_h - screen_height;
            if (wParam == WMSZ_BOTTOM || wParam == WMSZ_BOTTOMLEFT || wParam == WMSZ_BOTTOMRIGHT)
                r->bottom = r->top + win_border_h + screen_height;
            return 1;
        }
        if (window_scale_mode == 4)
            return 1;
        if (wParam == WMSZ_LEFT || wParam == WMSZ_BOTTOMLEFT || wParam == WMSZ_TOPLEFT) {
            w = (r->right - r->left - win_border_w + screen_width / 2) / (unsigned int)screen_width * screen_width + win_border_w;
            while (r->right - w < work.left)
                w -= screen_width;
            r->left = r->right - w;
        }
        if (wParam == WMSZ_RIGHT || wParam == WMSZ_BOTTOMRIGHT || wParam == WMSZ_TOPRIGHT) {
            w = (r->right - r->left - win_border_w + screen_width / 2) / (unsigned int)screen_width * screen_width + win_border_w;
            while (r->left + w > work.right)
                w -= screen_width;
            r->right = r->left + w;
        }
        if (wParam == WMSZ_TOP || wParam == WMSZ_TOPLEFT || wParam == WMSZ_TOPRIGHT) {
            border = win_border_h;
            h = (r->bottom - r->top - border + screen_height / 2) / (unsigned int)screen_height * screen_height + border;
            while (r->bottom - h < work.top)
                h -= screen_height;
            r->top = r->bottom - h;
        }
        if (wParam == WMSZ_BOTTOM || wParam == WMSZ_BOTTOMLEFT || wParam == WMSZ_BOTTOMRIGHT) {
            border = win_border_h;
            h = (r->bottom - r->top - border + screen_height / 2) / (unsigned int)screen_height * screen_height + border;
            while (r->top + h > work.bottom)
                h -= screen_height;
            r->bottom = r->top + h;
        }
        sx = (r->right - win_border_w - r->left) / (unsigned int)screen_width;
        sy = (r->bottom - r->top - win_border_h) / (unsigned int)screen_height;
        if (sx == 1 && sy == 1) {
            for (i = 0; i < scale_count; i++) {
                if (MAKELONG(screen_width, screen_height) == window_scales[i].dim) {
                    if (i != scale_count - 1) {
                        ScaleEntry *e = &window_scales[i];

                        e->dim = (&window_scales[scale_count])[-1].dim;
                        e->scale = (&window_scales[scale_count])[-1].scale;
                    }
                    scale_count--;
                }
            }
        } else {
            for (i = 0; i < scale_count; i++) {
                if (MAKELONG(screen_width, screen_height) == window_scales[i].dim) {
                    window_scales[i].scale = MAKELONG(sx, sy);
                    break;
                }
            }
            if (i == scale_count && scale_count < 32) {
                window_scales[i].dim = MAKELONG(screen_width, screen_height);
                window_scales[i].scale = MAKELONG(sx, sy);
                scale_count++;
            }
        }
        return 1;
    }
    }
    return DefWindowProc(hwnd, LOWORD(msg), wParam, lParam);
}

/* 0x41d9f0: register DDWndClass and DDWinSock window classes */
void window_classes_register(void)
{
    WNDCLASSA wc;

    memset(&wc, 0, sizeof(wc));
    window_menu = CreateMenu();
    window_icon = LoadIconA(app_instance, MAKEINTRESOURCEA(0x66));
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = app_instance;
    wc.hIcon = window_icon;
    wc.lpszClassName = "DDWndClass";
    if (!RegisterClassA(&wc))
        error_dialog("Could not register window class");
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = net_window_proc;
    wc.hInstance = app_instance;
    wc.lpszClassName = "DDWinSock";
    if (!RegisterClassA(&wc))
        error_dialog("Could not register window class");
}

/* 0x420bc0: pump messages, music fade, and periodic timer callback until matching msg arrives */
void message_wait(int msg_id, int wval, int wmask, int lval, int lmask, int stop_if_not_iconic)
{
    MSG msg;
    LARGE_INTEGER cnt;

    for (;;) {
        music_fade_step();
        net_dispatch();
        if (timer_cb) {
            for (;;) {
                unsigned int raw, now;
                if (timer_qpc_ok) {
                    QueryPerformanceCounter(&cnt);
                    __asm {
                        mov edx, cnt.HighPart
                        mov eax, cnt.LowPart
                        div timer_freq
                        mov cnt.LowPart, eax
                    }
                    raw = cnt.LowPart;
                } else {
                    raw = timeGetTime();
                }
                now = raw - timer_base_ms;
                if (now <= timer_last + timer_period)
                    break;
                ((void (*)(unsigned int))timer_cb)(timer_last);
                if (timer_flag) {
                    timer_last += ((now - timer_last) / (unsigned int)timer_period) * (unsigned int)timer_period;
                    break;
                }
                timer_last += timer_period;
            }
        }
        if ((unsigned char)stop_if_not_iconic && !IsIconic(main_window))
            return;
        if (!PeekMessageA(&msg, main_window, 0, 0, PM_REMOVE)) {
            Sleep(2);
            continue;
        }
        if (msg.message == (unsigned int)(msg_id & 0xffff)
            && (int)(msg.wParam & wmask) == wval
            && (int)(msg.lParam & lmask) == lval)
            return;
    }
}

/* 0x41fb80: resize main_window to match screen_width/screen_height and scale table */
void window_resize(void)
{
    extern int win_border_w;            /* 0x452c60 */
    extern int screen_height;           /* 0x4db258 */
    RECT rc;
    unsigned int sx = 1, sy = 1;

    if (free_scale == 1)
        return;
    if (!main_window)
        return;
    if (IsZoomed(main_window))
        return;
    if (IsIconic(main_window))
        return;
    if (window_scale_mode == 2 || (window_scale_mode == 3 && !free_scale)) {
        unsigned int i;
        for (i = 0; i < scale_count; i++) {
            if (MAKELONG(screen_width, screen_height) == window_scales[i].dim) {
                sx = LOWORD(window_scales[i].scale);
                sy = HIWORD(window_scales[i].scale);
            }
        }
    }
    GetWindowRect(main_window, &rc);
    MoveWindow(main_window, rc.left, rc.top,
               sx * screen_width + win_border_w,
               sy * screen_height + win_border_h, 1);
    RedrawWindow(main_window, 0, 0, RDW_INVALIDATE);
}

/* 0x4285f0: pause audio/timer while running message_wait(0xf, ...), accumulate elapsed */
void pause_until_active(void)
{
    unsigned int t0;

    t0 = time_ms();
    flag_453bd4 = 1;
    if (flag_45ce9b)
        galaxy_output_stop();
    message_wait(0xf, 0, 0, 0, 0, 0);
    if (flag_4548f4)
        audio_output_start();
    flag_453bd4 = 0;
    timer_pause += time_ms() - t0;
}

/* 0x41c010 */
void window_set_title(const char *text)
{
    SetWindowText(main_window, text);
    window_update_title(main_window, window_state);
}

/* 0x420570 */
void sleep_ms(DWORD ms)
{
    Sleep(ms);
}

/* 0x420420: idle work: sound, the periodic callback, window messages, lost surfaces */
void idle(void)
{
    MSG msg;

    if (idle_busy)
        return;
    idle_busy = 1;
    music_fade_step();
    net_dispatch();
    if (timer_cb) for (;;) {
        unsigned int now = timer_now_in();
        if (now <= timer_last + timer_period)
            break;
        ((void (*)(unsigned int))timer_cb)(timer_last);
        if (timer_flag) {
            timer_last += (now - timer_last) / timer_period * timer_period;
            break;
        }
        timer_last += timer_period;
    }
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (pause_wanted)
        pause_until_active();
    else if (display_lost || surface_is_lost())
        display_switch_away();
    display_lost = 0;
    pause_wanted = 0;
    idle_busy = 0;
}

/* 0x41dab0: switch main_window between fullscreen (1) and windowed (0) */
void window_set_fullscreen(unsigned char fullscreen, unsigned char show)
{
    RECT rc;

    if (fullscreen) {
        if (win_mode == 1) {
            GetWindowRect(main_window, &rc);
            saved_x = rc.left;
            saved_y = rc.top;
            saved_w = rc.right - rc.left;
            saved_h = rc.bottom - rc.top;
            saved_rect_ok = 1;
        }
        SetMenu(main_window, 0);
        SetWindowLongA(main_window, GWL_STYLE, WS_POPUP);
        SetWindowLongA(main_window, GWL_EXSTYLE, WS_EX_TOPMOST);
        win_mode = 2;
        if (show)
            SetWindowPos(main_window, HWND_TOPMOST, 0, 0,
                         GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
                         SWP_FRAMECHANGED);
        if (show && !IsZoomed(main_window))
            ShowWindow(main_window, SW_SHOW);
        return;
    }
    if (win_mode == 2 && saved_rect_ok) {
        ShowWindow(main_window, SW_HIDE);
        MoveWindow(main_window, saved_x, saved_y, saved_w, saved_h, 1);
        window_resize();
        window_update_title(main_window, window_state);
    }
    SetWindowLongA(main_window, GWL_STYLE, WS_OVERLAPPEDWINDOW);
    SetWindowLongA(main_window, GWL_EXSTYLE, WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE);
    menu_build();
    SetWindowPos(main_window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    win_mode = 1;
    ShowWindow(main_window, SW_SHOW);
    SetForegroundWindow(main_window);
    UpdateWindow(main_window);
    InvalidateRect(GetDesktopWindow(), 0, 1);
}

/* 0x427ed0: WM_PAINT handler for main window (GDI present or black fill) */
void __fastcall window_paint(HWND hwnd)
{
    RECT rc;
    BltArgs blt;
    PAINTSTRUCT ps;

    blt.dst = primary_surfaces;
    blt.dst_rect = 0;
    blt.src = (SurfaceWrap *)offscreen_surfaces[0];
    blt.src_rect = 0;
    blt.field_10 = 1;
    blt.field_14 = 0;
    if (GetClientRect(hwnd, &rc)) {
        HDC dc = BeginPaint(hwnd, &ps);
        if (video_system != 4)
            FillRect(dc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
        else
            gdi_present(&blt);
        EndPaint(hwnd, &ps);
    }
}

/* 0x420580: configure periodic timer callback */
void timer_callback_set(int period, int cb, int flag)
{
    LARGE_INTEGER cnt;
    unsigned int now;

    if (!period || !cb) {
        timer_cb = 0;
        timer_period = 0;
        timer_flag = 0;
        return;
    }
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
    timer_cb = cb;
    timer_last = now - timer_base_ms;
    timer_period = period;
    timer_flag = (unsigned char)flag;
}

/* 0x41fc90: compute window border/chrome width and height via GetSystemMetrics */
void window_border_measure(void)
{
    extern int win_border_w;            /* 0x452c60 */
    win_border_w = GetSystemMetrics(SM_CXFRAME) * 2 + 5;
    win_border_h = GetSystemMetrics(SM_CYFRAME) * 2 + GetSystemMetrics(SM_CYCAPTION) + 5;
    if (!flag_4548b0)
        win_border_h += GetSystemMetrics(SM_CYMENU);
}

/* 0x41fcd0: milliseconds since the game's timer base, by the performance counter or timeGetTime */
unsigned int time_ms(void)
{
    if (timer_qpc_ok) {
        LARGE_INTEGER cnt;
        QueryPerformanceCounter(&cnt);
        __asm {
            mov edx, cnt.HighPart
            mov eax, cnt.LowPart
            div timer_freq
            mov cnt.LowPart, eax
        }
        return cnt.LowPart - timer_base_ms;
    }
    return timeGetTime() - timer_base_ms;
}

/* 0x41fd20: current 70 Hz tick count (QueryPerformanceCounter or timeGetTime / 14) */
unsigned int timer_get(void)
{
    LARGE_INTEGER cnt;

    if (timer_qpc_ok) {
        QueryPerformanceCounter(&cnt);
        __asm {
            mov edx, cnt.HighPart
            mov eax, cnt.LowPart
            div timer_qpc_div
            mov cnt.LowPart, eax
        }
        return cnt.LowPart - timer_base;
    }
    cnt.LowPart = timeGetTime() / 14;
    return cnt.LowPart - timer_base;
}
