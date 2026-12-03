/* AESXCL (A6b): a tool tip on Windows -- a small window of the system's tool tip colours and font, at a place of the
 * AES's screen (the virtual desktop's coordinates from its top left), kept on the monitor; it takes no focus.
 * aesw_tooltip(text, x, y) shows it, aesw_tooltip(NULL, ...) hides it.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>

static HWND g_tip;
static HFONT g_font;
static wchar_t *g_text;

static LRESULT CALLBACK tip_proc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
    if (m == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hw, &ps);
        RECT r;
        GetClientRect(hw, &r);
        HBRUSH bg = CreateSolidBrush(GetSysColor(COLOR_INFOBK)), fr = CreateSolidBrush(GetSysColor(COLOR_3DSHADOW));
        FillRect(dc, &r, bg);
        FrameRect(dc, &r, fr);
        DeleteObject(bg), DeleteObject(fr);
        HGDIOBJ o = SelectObject(dc, g_font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, GetSysColor(COLOR_INFOTEXT));
        RECT t = { r.left + 6, r.top + 3, r.right - 6, r.bottom - 3 };
        if (g_text)
            DrawTextW(dc, g_text, -1, &t, DT_LEFT | DT_NOPREFIX | DT_WORDBREAK);
        SelectObject(dc, o);
        EndPaint(hw, &ps);
        return 0;
    }
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (m == WM_NCHITTEST)
        return HTTRANSPARENT;
    return DefWindowProcW(hw, m, wp, lp);
}

void aesw_tooltip(const char *utf8, short x, short y)
{
    if (!utf8 || !*utf8) {
        if (g_tip)
            ShowWindow(g_tip, SW_HIDE);
        return;
    }
    if (!g_tip) {
        WNDCLASSW wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = tip_proc;
        wc.hInstance = GetModuleHandleW(NULL);
        wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
        wc.lpszClassName = L"AESXCL_TIP";
        wc.style = CS_DROPSHADOW;
        RegisterClassW(&wc);
        NONCLIENTMETRICSW ncm;
        ncm.cbSize = sizeof(ncm);
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
        g_font = CreateFontIndirectW(&ncm.lfStatusFont);
        g_tip = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, L"AESXCL_TIP", L"", WS_POPUP, 0, 0,
                                10, 10, NULL, NULL, GetModuleHandleW(NULL), NULL);
    }
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    free(g_text);
    g_text = calloc((size_t)(n > 0 ? n : 1), sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, g_text, n);
    HDC dc = GetDC(g_tip);
    HGDIOBJ o = SelectObject(dc, g_font);
    RECT t = { 0, 0, 400, 0 };              /* (a long hint wraps at 400 pixels) */
    DrawTextW(dc, g_text, -1, &t, DT_LEFT | DT_NOPREFIX | DT_WORDBREAK | DT_CALCRECT);
    SelectObject(dc, o);
    ReleaseDC(g_tip, dc);
    int w = t.right - t.left + 12, h = t.bottom - t.top + 6;
    POINT p = { x + GetSystemMetrics(SM_XVIRTUALSCREEN), y + GetSystemMetrics(SM_YVIRTUALSCREEN) };
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi)) {
        if (p.x + w > mi.rcWork.right)
            p.x = mi.rcWork.right - w;
        if (p.y + h > mi.rcWork.bottom)
            p.y = p.y - h - 24;
        if (p.x < mi.rcWork.left)
            p.x = mi.rcWork.left;
    }
    SetWindowPos(g_tip, HWND_TOPMOST, p.x, p.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(g_tip, NULL, TRUE);
}
