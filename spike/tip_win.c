/* AESXCL (A6b): a tool tip on Windows -- the system's own (tooltips_class32, since 2027-01-01), at a place of the AES's
 * screen (the virtual desktop's coordinates from its top left), kept on the monitor; it takes no focus.
 * aesw_tooltip(text, x, y) shows it, aesw_tooltip(NULL, ...) hides it.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <stdlib.h>
#include <string.h>

extern HWND aesw_common(DWORD ex, const wchar_t *cls, DWORD style, HWND parent, DWORD icc);    /* (aes_win.c) */

void aesw_tooltip(const char *utf8, short x, short y)
{
    static HWND tip;
    static wchar_t *text;
    TTTOOLINFOW ti;
    memset(&ti, 0, sizeof(ti));
    ti.cbSize = TTTOOLINFOW_V1_SIZE;
    ti.uFlags = TTF_TRACK | TTF_ABSOLUTE | TTF_TRANSPARENT;     /* (where we say; the mouse goes through it) */
    if (!utf8 || !*utf8) {
        if (tip)
            SendMessageW(tip, TTM_TRACKACTIVATE, FALSE, (LPARAM)&ti);
        return;
    }
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    wchar_t *w = calloc((size_t)(n > 0 ? n : 1), sizeof(wchar_t));
    if (!w)
        return;
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, n);
    free(text);
    text = w;
    ti.lpszText = text;
    if (!tip) {
        tip = aesw_common(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, TOOLTIPS_CLASSW,
                          WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP, NULL, ICC_BAR_CLASSES);
        if (!tip)
            return;
        SendMessageW(tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
        SendMessageW(tip, TTM_SETMAXTIPWIDTH, 0, 400);          /* (a long hint wraps, and its own line ends count) */
    } else
        SendMessageW(tip, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
    LRESULT size = SendMessageW(tip, TTM_GETBUBBLESIZE, 0, (LPARAM)&ti);
    int tw = LOWORD(size), th = HIWORD(size);
    POINT p = { x + GetSystemMetrics(SM_XVIRTUALSCREEN), y + GetSystemMetrics(SM_YVIRTUALSCREEN) };
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi)) {
        if (p.x + tw > mi.rcWork.right)
            p.x = mi.rcWork.right - tw;
        if (p.y + th > mi.rcWork.bottom)
            p.y = p.y - th - 24;
        if (p.x < mi.rcWork.left)
            p.x = mi.rcWork.left;
    }
    SendMessageW(tip, TTM_TRACKPOSITION, 0, MAKELPARAM(p.x, p.y));
    SendMessageW(tip, TTM_TRACKACTIVATE, TRUE, (LPARAM)&ti);
}
