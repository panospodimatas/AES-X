/* AESXCL (A13): icons in Windows's notification area (Shell_NotifyIcon), for ax_tray.c.  Their messages come to a
 * window of ours nobody sees; what they say waits here till the program's loop takes it (aesw_tray_next), as the program
 * may show a menu or a dialog then.  Explorer started again (TaskbarCreated): they are put back.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define TRAY_MSG        (WM_APP + 0x51)
#define AX_WM_NATIVE    0x5A58              /* (aesxcl\ax_int.h's) */

void aesw_post(short type, int wh, short a, short b, short c, short d);         /* aes_win.c */
void aesw_origin(int *x, int *y);           /* the AES's screen's corner in Windows's */
extern void *aesw_popup_owner;              /* the window a pop-up menu belongs to, when no form is open */

enum { CLICK, DBLCLICK, DOWN, UP, MOVE, BALLOON };      /* aesxcl.h's AX_TR */

static HWND g_hw;
static UINT g_again;                        /* TaskbarCreated */
static struct trayicon { int id; HICON icon; wchar_t tip[128]; } *g_icons;
static int g_nicons;
#define NEWS 32
static struct { int id, what, button, x, y; } g_news[NEWS];
static int g_first, g_n, g_pressed;

static void news(int id, int what, int button)
{
    POINT p;
    int ox, oy;
    if (!GetCursorPos(&p))
        p.x = p.y = 0;
    aesw_origin(&ox, &oy);
    if (what == MOVE && g_n && g_news[(g_first + g_n - 1) % NEWS].what == MOVE)
        g_n--;                              /* (the last place alone) */
    if (g_n == NEWS)
        return;
    int i = (g_first + g_n++) % NEWS;
    g_news[i].id = id, g_news[i].what = what, g_news[i].button = button;
    g_news[i].x = p.x - ox, g_news[i].y = p.y - oy;
    aesw_post(AX_WM_NATIVE, 0, 0, 0, 0, 0);
}

int aesw_tray_next(int *id, int *what, int *button, int *x, int *y)
{
    if (!g_n) {
        aesw_popup_owner = NULL;
        return 0;
    }
    *id = g_news[g_first].id, *what = g_news[g_first].what, *button = g_news[g_first].button;
    *x = g_news[g_first].x, *y = g_news[g_first].y;
    g_first = (g_first + 1) % NEWS, g_n--;
    aesw_popup_owner = g_hw;                /* a menu now: the notification area's */
    return 1;
}

static void data_of(const struct trayicon *t, NOTIFYICONDATAW *d)
{
    memset(d, 0, sizeof(*d));
    d->cbSize = sizeof(*d);
    d->hWnd = g_hw;
    d->uID = (UINT)t->id;
    d->uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    d->uCallbackMessage = TRAY_MSG;
    d->hIcon = t->icon;
    memcpy(d->szTip, t->tip, sizeof(d->szTip));
}

static LRESULT CALLBACK tray_proc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
    if (m == TRAY_MSG) {
        int id = (int)wp;
        switch (LOWORD(lp)) {
        case WM_MOUSEMOVE: news(id, MOVE, 0); break;
        case WM_LBUTTONDOWN: g_pressed = id; news(id, DOWN, 0); break;
        case WM_LBUTTONUP:
            if (g_pressed == id)
                news(id, CLICK, 0);
            g_pressed = 0;
            news(id, UP, 0);
            break;
        case WM_LBUTTONDBLCLK: news(id, DBLCLICK, 0); break;
        case WM_RBUTTONDOWN: news(id, DOWN, 1); break;
        case WM_RBUTTONUP: news(id, UP, 1); break;
        case WM_MBUTTONDOWN: news(id, DOWN, 2); break;
        case WM_MBUTTONUP: news(id, UP, 2); break;
        case NIN_BALLOONUSERCLICK: news(id, BALLOON, 0); break;
        }
        return 0;
    }
    if (g_again && m == g_again)
        for (int i = 0; i < g_nicons; i++) {
            NOTIFYICONDATAW d;
            data_of(&g_icons[i], &d);
            Shell_NotifyIconW(NIM_ADD, &d);
        }
    return DefWindowProcW(hw, m, wp, lp);
}

static int ready(void)
{
    if (!g_hw) {
        WNDCLASSW wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = tray_proc;
        wc.hInstance = GetModuleHandleW(NULL);
        wc.lpszClassName = L"AESXCL_TRAY";
        RegisterClassW(&wc);
        g_again = RegisterWindowMessageW(L"TaskbarCreated");
        g_hw = CreateWindowExW(WS_EX_TOOLWINDOW, L"AESXCL_TRAY", L"", WS_POPUP, 0, 0, 0, 0, NULL, NULL, GetModuleHandleW(NULL), NULL);
    }
    return g_hw != NULL;
}

void aesw_tray_icon_size(int *w, int *h)
{
    *w = GetSystemMetrics(SM_CXSMICON), *h = GetSystemMetrics(SM_CYSMICON);
}

static HICON icon_of(const uint32_t *argb, int w, int h)
{
    BITMAPV5HEADER bi;
    memset(&bi, 0, sizeof(bi));
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = w, bi.bV5Height = -h, bi.bV5Planes = 1, bi.bV5BitCount = 32, bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0xFF0000, bi.bV5GreenMask = 0xFF00, bi.bV5BlueMask = 0xFF, bi.bV5AlphaMask = 0xFF000000;
    void *bits = NULL;
    ICONINFO ii = { TRUE, 0, 0, NULL, NULL };
    ii.hbmColor = CreateDIBSection(NULL, (BITMAPINFO *)&bi, DIB_RGB_COLORS, &bits, NULL, 0);
    ii.hbmMask = CreateBitmap(w, h, 1, 1, NULL);
    HICON icon = NULL;
    if (ii.hbmColor && ii.hbmMask) {
        memcpy(bits, argb, (size_t)w * h * 4);
        icon = CreateIconIndirect(&ii);
    }
    DeleteObject(ii.hbmColor), DeleteObject(ii.hbmMask);
    return icon;
}

/* the program's own icon: its first, else Windows's for a program */
static BOOL CALLBACK first_icon(HMODULE mod, LPCWSTR type, LPWSTR name, LONG_PTR to)
{
    (void)type;
    *(HICON *)to = LoadImageW(mod, name, IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    return FALSE;
}

static HICON own_icon(void)
{
    HICON i = NULL;
    EnumResourceNamesW(GetModuleHandleW(NULL), (LPCWSTR)RT_GROUP_ICON, first_icon, (LONG_PTR)&i);
    return i ? i : CopyIcon(LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION));
}

int aesw_tray(int id, int on, const char *hint, const uint32_t *argb, int w, int h)
{
    int i = 0;
    while (i < g_nicons && g_icons[i].id != id)
        i++;
    NOTIFYICONDATAW d;
    if (!on) {
        if (i == g_nicons)
            return 0;
        data_of(&g_icons[i], &d);
        Shell_NotifyIconW(NIM_DELETE, &d);
        DestroyIcon(g_icons[i].icon);
        g_icons[i] = g_icons[--g_nicons];
        return 0;
    }
    if (!ready())
        return 0;
    int is_new = i == g_nicons;
    if (is_new) {
        g_icons = realloc(g_icons, (size_t)(g_nicons + 1) * sizeof(*g_icons));
        memset(&g_icons[g_nicons++], 0, sizeof(*g_icons));
        g_icons[i].id = id;
    }
    HICON old = g_icons[i].icon;
    g_icons[i].icon = argb ? icon_of(argb, w, h) : own_icon();
    wchar_t *tip = g_icons[i].tip;
    if (!MultiByteToWideChar(CP_UTF8, 0, hint, -1, tip, 128)) {     /* too long: what goes in (127) */
        int n = MultiByteToWideChar(CP_UTF8, 0, hint, -1, NULL, 0);
        wchar_t *all = calloc((size_t)n + 1, sizeof(wchar_t));
        MultiByteToWideChar(CP_UTF8, 0, hint, -1, all, n);
        memcpy(tip, all, 127 * sizeof(wchar_t)), tip[127] = 0;
        free(all);
    }
    data_of(&g_icons[i], &d);
    BOOL ok = Shell_NotifyIconW(is_new ? NIM_ADD : NIM_MODIFY, &d);
    if (old)
        DestroyIcon(old);
    if (!ok && is_new) {
        DestroyIcon(g_icons[i].icon);
        g_nicons--;
    }
    return ok != 0;
}

int aesw_tray_balloon(int id, const char *title, const char *text, int icon, int ms)
{
    for (int i = 0; i < g_nicons; i++)
        if (g_icons[i].id == id) {
            NOTIFYICONDATAW d;
            data_of(&g_icons[i], &d);
            d.uFlags = NIF_INFO;
            if (!MultiByteToWideChar(CP_UTF8, 0, title, -1, d.szInfoTitle, 64))
                d.szInfoTitle[63] = 0;
            if (!MultiByteToWideChar(CP_UTF8, 0, text, -1, d.szInfo, 256))
                d.szInfo[255] = 0;
            d.uTimeout = (UINT)ms;
            d.dwInfoFlags = icon == 1 ? NIIF_INFO : icon == 2 ? NIIF_WARNING : icon == 3 ? NIIF_ERROR : NIIF_NONE;
            return Shell_NotifyIconW(NIM_MODIFY, &d) != 0;
        }
    return 0;
}

/* AESW_INJECT's tray:left, right, dbl, balloon: as the shell tells it of the first icon */
void aesw_tray_inject(const char *what)
{
    if (!g_nicons)
        return;
    WPARAM id = (WPARAM)g_icons[0].id;
    if (!strcmp(what, "left")) {
        PostMessageW(g_hw, TRAY_MSG, id, WM_LBUTTONDOWN);
        PostMessageW(g_hw, TRAY_MSG, id, WM_LBUTTONUP);
    } else if (!strcmp(what, "right")) {
        PostMessageW(g_hw, TRAY_MSG, id, WM_RBUTTONDOWN);
        PostMessageW(g_hw, TRAY_MSG, id, WM_RBUTTONUP);
    } else if (!strcmp(what, "dbl")) {
        PostMessageW(g_hw, TRAY_MSG, id, WM_LBUTTONDBLCLK);
    } else if (!strcmp(what, "balloon")) {
        PostMessageW(g_hw, TRAY_MSG, id, NIN_BALLOONUSERCLICK);
    }
}
