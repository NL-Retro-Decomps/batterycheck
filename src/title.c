/* The title bar of the game's windows: a gradient, with a picture and dithering */
#include <windows.h>
#include <string.h>
#include "title.h"

/* 0x42ba30: draw the title bar over the one of Windows */
void title_bar_draw(HWND wnd, TitleBar *t, unsigned char active, HRGN rgn)
{
    NONCLIENTMETRICSA ncm;
    RECT rc;
    HDC dc;
    int x, y, border = 3;
    if (!IsWindowVisible(wnd) || IsIconic(wnd))
        return;
    ncm.cbSize = sizeof ncm;
    SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, 0, &ncm, 0);
    if (!GetWindowRect(wnd, &rc))
        return;
    x = rc.left;
    y = rc.top;
    if (t->sizable)
        border = ncm.iBorderWidth + 3;
    rc.right -= border;
    rc.left += border;
    rc.top += border;
    rc.bottom = rc.top + ncm.iCaptionHeight;
    OffsetRect(&rc, -x, -y);
    dc = GetWindowDC(wnd);
    if (rgn) {
        SelectClipRgn(dc, rgn);
        OffsetClipRgn(dc, -x, -y);
    }
    BitBlt(dc, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, t->dc, 0, (active != 0) * ncm.iCaptionHeight,
           SRCCOPY);
    if (rgn) {
        ExcludeClipRect(dc, rc.left, rc.top, rc.right, rc.bottom);
        OffsetClipRgn(dc, x, y);
        GetClipRgn(dc, rgn);
    }
    ReleaseDC(wnd, dc);
}

extern int bpp_453b7c;                  /* 0x453b7c */
extern void (__cdecl *fnptr_44b860)(void *, const void *, unsigned int); /* 0x44b860 */
extern unsigned char title_dither_44dea8[64];   /* 0x44dea8: 8 rows of 8, 0 to 15 */
extern unsigned char title_level_456b10[16];    /* 0x456b10 */
extern unsigned char title_quot_456b20[256];    /* 0x456b20: a colour rounded down to a multiple of 17 */
extern unsigned char title_rem_456c20[256];     /* 0x456c20: what is left of it */
extern unsigned char title_ready_456d20;        /* 0x456d20 */

/* 0x42bbb0: make the picture of the title bar, for an inactive and an active window
 * Which loops share a counter decides the stack slots, and the number of variables the order of two loads (MATCHING.md). */
void window_update_title(HWND wnd, TitleBar *t)
{
    char text[256];
    NONCLIENTMETRICSA ncm;
    BITMAPINFO bmi;
    COLORREF back[2], fore[2];
    RECT rc, box;
    HDC dc;
    HFONT font;
    HGDIOBJ old;
    unsigned int *p, *q, *r;
    int i, x, y, row, color, line, left, c, state, dither, buttons, bytes, text_y, border = 3;

    back[0] = GetSysColor(COLOR_INACTIVECAPTION);
    back[1] = GetSysColor(COLOR_ACTIVECAPTION);
    fore[0] = GetSysColor(COLOR_INACTIVECAPTIONTEXT);
    fore[1] = GetSysColor(COLOR_CAPTIONTEXT);
    for (row = 0; row < 2; row++) {
        int light;
        if (!fore[row])
            fore[row] = 0xffffff;
        light = (fore[row] & 0xff) * 0x3887 + (fore[row] >> 8 & 0xff) * 0x8a8e + (fore[row] >> 16 & 0xff) * 0x44bb;
        if (light < 0x300000) {
            int scale = 0x30000000 / light;
            fore[row] = (fore[row] & 0xffff00) | min(255, (fore[row] & 0xff) * scale >> 8);
            fore[row] = (fore[row] & 0xff00ff) | (min(255, (fore[row] >> 8 & 0xff) * scale >> 8) << 8);
            fore[row] = (fore[row] & 0xffff) | (min(255, (fore[row] >> 16 & 0xff) * scale >> 8) << 16);
        }
    }
    ncm.cbSize = sizeof ncm;
    SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, 0, &ncm, 0);
    t->drawn = 0;
    if (bpp_453b7c == 8)
        return;
    dc = GetDC(wnd);
    if (t->dc) {
        DeleteDC(t->dc);
        DeleteObject(t->bmp);
    }
    buttons = 0;
    if (t->buttons & 1)
        buttons++;
    if (t->buttons & 2)
        buttons++;
    if (t->buttons & 4)
        buttons++;
    if (t->sizable)
        border = ncm.iBorderWidth + 3;
    if (!GetWindowRect(wnd, &rc))
        return;
    OffsetRect(&rc, -rc.left, -rc.top);
    rc.bottom = ncm.iCaptionHeight;
    rc.right -= border * 2;
    t->pitch = (rc.right + 3) & ~3;
    bytes = t->pitch * 4;
    memset(&bmi, 0, sizeof bmi);
    bmi.bmiHeader.biSize = sizeof bmi.bmiHeader;
    bmi.bmiHeader.biWidth = t->pitch;
    bmi.bmiHeader.biHeight = -1 - ncm.iCaptionHeight * 2;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    t->dc = CreateCompatibleDC(dc);
    t->bmp = CreateDIBSection(dc, &bmi, DIB_PAL_COLORS, (void **)&t->bits, 0, 0);
    SelectObject(t->dc, t->bmp);
    ReleaseDC(wnd, dc);
    ncm.lfCaptionFont.lfQuality = 4;    /* ANTIALIASED_QUALITY */
    ncm.lfCaptionFont.lfOutPrecision = OUT_TT_PRECIS;
    font = CreateFontIndirectA(&ncm.lfCaptionFont);
    text_y = (ncm.iCaptionHeight + ncm.lfCaptionFont.lfHeight) / 2 - ncm.iCaptionHeight / 20;
    old = SelectObject(t->dc, GetStockObject(SYSTEM_FONT));
    for (row = 0; row < 2; row++) {
        rc.top = row * ncm.iCaptionHeight;
        rc.bottom = (row + 1) * ncm.iCaptionHeight;
        p = t->bits + row * ncm.iCaptionHeight * t->pitch;
        if (t->tex)
            color = 0xffffff;
        else
            color = back[row];
        p = (unsigned int *)((char *)p + 2);
        for (y = 0; y < 3; y++) {
            __asm {
                mov eax, color
                mov edx, eax
                and eax, 0xff
                push eax
                shr edx, 8
                mov color, edx
                shl eax, 16
                xor edx, edx
                mov ebx, ncm.iCaptionWidth
                imul ebx, buttons
                neg ebx
                add ebx, rc.right
                push ebx
                div ebx
                mov ebx, eax
                mov esi, eax
                shl ebx, 16
                shr esi, 16
                xor ecx, ecx
                xor eax, eax
                mov edi, p
                dec p
                pop edx
            fade:
                add ecx, ebx
                adc eax, esi
                add edi, 4
                dec edx
                mov [edi], al
                jg fade
                mov edx, ncm.iCaptionWidth
                pop eax
                imul edx, buttons
                add edx, 4
            flat:
                add edi, 4
                dec edx
                mov [edi], al
                jg flat
            }
        }
        for (y = 1; y < ncm.iCaptionHeight; y++)
            fnptr_44b860(t->bits + (row * ncm.iCaptionHeight + y) * t->pitch, t->bits + row * ncm.iCaptionHeight * t->pitch,
                         bytes);
        SetBkMode(t->dc, TRANSPARENT);
        SelectObject(t->dc, font);
        SetTextColor(t->dc, 0);
        GetWindowTextA(wnd, text, sizeof text);
        TextOutA(t->dc, (t->icon != 0) * ncm.iCaptionWidth + 4, rc.top + text_y, text, strlen(text));

        q = t->bits + row * ncm.iCaptionHeight * t->pitch;
        if (t->tex)
            for (x = 0; x < t->pitch - 1; x++)
                q[x] = 0x3f3f3f;
        else
            for (x = 0; x < t->pitch - 1; x++)
                q[x] = (q[x] >> 1) & 0x7f7f7f;
        p = q;
        for (line = 1; line < ncm.iCaptionHeight; line++) {
            p += t->pitch;
            for (i = 0; i < 3; i++)
                for (x = i + 4; x < t->pitch * 4 + i; x += 4) {
                    unsigned char *b = (unsigned char *)p;
                    b[x] = (b[x - 4] + b[x - 4 - bytes] + b[x] + b[x - bytes]) / 4;
                }
        }
        if (t->tex)
            for (line = 0; line < ncm.iCaptionHeight; line++) {
                unsigned char *d = (unsigned char *)(t->bits + (row * ncm.iCaptionHeight + line) * t->pitch);
                r = t->tex + (line & 31) * t->tex_width;
                for (left = 0; left < t->pitch; left += t->tex_width) {
                    int n = t->pitch - left < t->tex_width ? t->pitch - left : t->tex_width;
                    unsigned char *s;
                    if (n > 0) {
                        s = (unsigned char *)r;
                        do {
                            if (row)
                                d[0] = d[0] * s[0] >> 9;
                            else
                                d[0] = d[0] * s[0] >> 8;
                            d[1] = s[1] * d[1] >> 8;
                            d[2] = s[2] * d[2] >> 8;
                            d += 4;
                            s += 4;
                        } while (--n);
                    }
                }
            }
        SetTextColor(t->dc, fore[row]);
        TextOutA(t->dc, (t->icon != 0) * ncm.iCaptionWidth + 3, rc.top + text_y - 1, text, strlen(text));

        if (bpp_453b7c < 24) {
            unsigned char *d = (unsigned char *)(t->bits + row * ncm.iCaptionHeight * t->pitch);
            int n;
            if (!title_ready_456d20) {
                unsigned char b = 0, v = 0;
                for (c = 0; c < 256; c++) {
                    title_quot_456b20[c] = v;
                    if (++b == 17) {
                        b = 0;
                        v += 17;
                    }
                }
                b = 0;
                for (i = 0; i < 256; i++) {
                    title_rem_456c20[i] = b;
                    if (++b == 17)
                        b = 0;
                }
                b = 0;
                for (i = 0; i < 16; i++) {
                    title_level_456b10[i] = b;
                    b += 17;
                }
                title_ready_456d20 = 1;
            }
            dither = 0;
            for (n = ncm.iCaptionHeight; n > 0; n--) {
                unsigned char *m;
                x = 0;
                m = title_dither_44dea8 + dither;
                while (x < t->pitch) {
                    unsigned char r, g, b, *q;
                    while (t->pitch - x >= 8) {
                        for (i = 0; i < 8; i++) {
                            b = d[0];
                            g = d[1];
                            r = d[2];
                            d[0] = title_quot_456b20[b] + (title_rem_456c20[b] > *m ? 17 : 0);
                            d[1] = title_quot_456b20[g] + (title_rem_456c20[g] > *m ? 17 : 0);
                            d[2] = title_quot_456b20[r] + (title_rem_456c20[r] > *m ? 17 : 0);
                            d += 4;
                            m++;
                        }
                        x += 8;
                        m -= 8;
                    }
                    if (x < t->pitch) {
                        q = m;
                        do {
                            b = d[0];
                            g = d[1];
                            r = d[2];
                            d[0] = title_quot_456b20[b] + (title_rem_456c20[b] > *q ? 17 : 0);
                            d[1] = title_quot_456b20[g] + (title_rem_456c20[g] > *q ? 17 : 0);
                            d[2] = title_quot_456b20[r] + (title_rem_456c20[r] > *q ? 17 : 0);
                            d += 4;
                            q++;
                            x += 2;
                        } while (x < t->pitch);
                    }
                }
                dither = (dither + 8) & 63;
            }
        }
        box.top = rc.top + 2;
        box.bottom = rc.top + ncm.iCaptionHeight - 2;
        box.left = rc.right - ncm.iCaptionWidth;
        box.right = rc.right - 2;
        if (t->buttons & 1)
            DrawFrameControl(t->dc, &box, DFC_CAPTION, DFCS_CAPTIONCLOSE);
        box.left -= ncm.iCaptionWidth;
        box.right -= ncm.iCaptionWidth;
        state = DFCS_CAPTIONMAX;
        if (IsZoomed(wnd))
            state = DFCS_CAPTIONRESTORE;
        if (t->buttons & 2)
            DrawFrameControl(t->dc, &box, DFC_CAPTION, state);
        box.left += 2 - ncm.iCaptionWidth;
        box.right += 2 - ncm.iCaptionWidth;
        if (t->buttons & 4)
            DrawFrameControl(t->dc, &box, DFC_CAPTION, DFCS_CAPTIONMIN);
        if (t->icon)
            DrawIconEx(t->dc, 1, rc.top + 1, t->icon, ncm.iCaptionWidth - 2, ncm.iCaptionHeight - 2, 0, 0, DI_NORMAL);
    }
    SelectObject(t->dc, old);
    DeleteObject(font);
    t->drawn = 1;
    PostMessageA(wnd, WM_NCPAINT, 1, 0);
}
