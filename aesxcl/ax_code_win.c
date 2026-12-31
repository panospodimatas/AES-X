/* AESXCL: TCodeEdit on Windows -- Scintilla's Win32 window, in a box of ours that is a child of the AES window's
 * (aes_win.c gives its HWND).  The box is parked in a hidden window while its form has no window, so the
 * document and its undo stay.  Scintilla tells its parent (the box) what happens; the box tells ax_code.c.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef _WIN32
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "ax_code_int.h"
#include <Scintilla.h>

extern void *aesw_window_hwnd(int wh, short *wx, short *wy);
extern void aesw_post(short type, int wh, short a, short b, short c, short d);
extern void aesw_origin(int *x, int *y);
extern int (*aesw_child_keys)(void *hwnd, unsigned vk, int ks);

struct axc_native {
    AxControl *c;
    HWND box, sci;
    short wh;                       /* the AES window it is in; 0 parked */
    int x, y, w, h, shown;
    int nclip;                      /* axc_clip's, as they were last; -1 none */
    short clip[32][4];
};

static HWND g_home;                 /* the parked boxes' parent: never shown */
static const wchar_t BOX[] = L"AESXCLCodeBox";

static int sci_window(HWND hw)
{
    wchar_t cls[32];
    return GetClassNameW(hw, cls, 32) && !lstrcmpW(cls, L"Scintilla");
}

/* the keys the AES gets from Scintilla's window: shortcuts (Ctrl and a key Scintilla does not edit with, Alt and
 * a letter), F-keys, Escape, the menu key; the rest are Scintilla's */
static int child_keys(void *hwnd, unsigned vk, int ks)
{
    if (!sci_window((HWND)hwnd))
        return 0;
    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN)
        return 0;
    if (vk == VK_ESCAPE && (SendMessageW((HWND)hwnd, SCI_AUTOCACTIVE, 0, 0) || SendMessageW((HWND)hwnd, SCI_CALLTIPACTIVE, 0, 0)))
        return 0;                           /* Escape closes Scintilla's own list or tip */
    if ((vk >= VK_F1 && vk <= VK_F24) || vk == VK_ESCAPE || vk == VK_APPS)
        return 1;
    int nav = vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN || vk == VK_HOME || vk == VK_END ||
              vk == VK_PRIOR || vk == VK_NEXT || vk == VK_BACK || vk == VK_DELETE || vk == VK_INSERT;
    if (ks & 8)                             /* Alt: Scintilla keeps Alt+Shift+arrows (a rectangle selection) and
                                             * Alt+Back; Alt and an arrow alone is the program's (Delphi's Alt+Up) */
        return !(nav && ((ks & 3) || vk == VK_BACK));
    if (ks & 4) {                           /* Ctrl: the editing ones stay */
        if (nav || vk == 'A' || vk == 'C' || vk == 'V' || vk == 'X' || vk == 'Y' || vk == 'Z')
            return 0;
        return 1;
    }
    return 0;
}

static LRESULT CALLBACK box_proc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
    struct axc_native *n = (struct axc_native *)GetWindowLongPtrW(hw, GWLP_USERDATA);
    switch (m) {
    case WM_SIZE:
        if (n && n->sci)
            MoveWindow(n->sci, 0, 0, LOWORD(lp), HIWORD(lp), TRUE);
        return 0;
    case WM_NOTIFY: {
        const SCNotification *s = (const SCNotification *)lp;
        if (!n || s->nmhdr.hwndFrom != n->sci)
            break;
        switch (s->nmhdr.code) {
        case SCN_MODIFIED:
            if (s->modificationType & (SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT))
                axc_news(n->c, AXC_N_CHANGED);
            break;
        case SCN_UPDATEUI:
        case SCN_SAVEPOINTREACHED:
        case SCN_SAVEPOINTLEFT:
            axc_news(n->c, AXC_N_STATUS);
            break;
        case SCN_FOCUSIN:
            axc_news(n->c, AXC_N_FOCUSIN);
            break;
        case SCN_FOCUSOUT:
            axc_news(n->c, AXC_N_FOCUSOUT);
            break;
        case SCN_CHARADDED:
            axc_notify(n->c, SCN_CHARADDED, s->ch, 0);
            break;
        case SCN_DWELLSTART:
            axc_notify(n->c, SCN_DWELLSTART, s->position, (intptr_t)(s->x << 16 | (s->y & 0xFFFF)));
            break;
        case SCN_DWELLEND:
        case SCN_AUTOCCOMPLETED:
        case SCN_AUTOCCANCELLED:
            axc_notify(n->c, (int)s->nmhdr.code, s->position, 0);
            break;
        case SCN_CALLTIPCLICK:
            axc_notify(n->c, SCN_CALLTIPCLICK, s->position, 0);
            break;
        case SCN_MARGINCLICK:
            axc_notify(n->c, SCN_MARGINCLICK, s->position, s->margin);
            break;
        }
        return 0;
    }
    case WM_COMMAND:                        /* (Scintilla's SCEN_SETFOCUS, SCEN_KILLFOCUS: as SCN_FOCUSIN/OUT) */
        if (n && (HWND)lp == n->sci) {
            if (HIWORD(wp) == SCEN_SETFOCUS)
                axc_news(n->c, AXC_N_FOCUSIN);
            else if (HIWORD(wp) == SCEN_KILLFOCUS)
                axc_news(n->c, AXC_N_FOCUSOUT);
        }
        return 0;
    case WM_CONTEXTMENU:                    /* (SC_POPUP_NEVER: Scintilla leaves it to its parent) */
        if (n) {
            int ox, oy;
            aesw_origin(&ox, &oy);
            axc_context(n->c, (short)LOWORD(lp) - ox, (short)HIWORD(lp) - oy);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcW(hw, m, wp, lp);
}

static int ready(void)
{
    static int done;
    if (done)
        return done > 0;
    HINSTANCE hi = GetModuleHandleW(NULL);
    if (!Scintilla_RegisterClasses(hi)) {
        done = -1;
        return 0;
    }
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = box_proc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(NULL, IDC_IBEAM);
    wc.lpszClassName = BOX;
    RegisterClassW(&wc);
    g_home = CreateWindowExW(WS_EX_TOOLWINDOW, BOX, L"", WS_POPUP, 0, 0, 1, 1, NULL, NULL, hi, NULL);
    aesw_child_keys = child_keys;
    done = 1;
    return 1;
}

void *axc_create(AxControl *c, int width, int height)
{
    if (!ready())
        return NULL;
    struct axc_native *n = calloc(1, sizeof(*n));
    n->c = c, n->nclip = -1;
    HINSTANCE hi = GetModuleHandleW(NULL);
    n->box = CreateWindowExW(0, BOX, L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, width, height, g_home, NULL, hi,
                             NULL);
    SetWindowLongPtrW(n->box, GWLP_USERDATA, (LONG_PTR)n);
    n->sci = CreateWindowExW(0, L"Scintilla", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS, 0, 0,
                             width, height, n->box, NULL, hi, NULL);
    if (!n->sci) {
        DestroyWindow(n->box);
        free(n);
        return NULL;
    }
    return n;
}

void axc_destroy(void *nh)
{
    struct axc_native *n = nh;
    SetWindowLongPtrW(n->box, GWLP_USERDATA, 0);
    DestroyWindow(n->box);
    free(n);
}

void axc_place(void *nh, short whandle, int shown, short x, short y, short w, short h)
{
    struct axc_native *n = nh;
    short wx = 0, wy = 0;
    HWND parent = shown ? aesw_window_hwnd(whandle, &wx, &wy) : NULL;
    if (!parent || w <= 0 || h <= 0) {
        if (n->shown) {
            if (GetFocus() == n->sci && n->wh)
                SetFocus(aesw_window_hwnd(n->wh, NULL, NULL));
            ShowWindow(n->box, SW_HIDE);
            n->shown = 0;
        }
        if (!aesw_window_hwnd(whandle, NULL, NULL) && n->wh) {   /* the form's window goes: parked */
            SetParent(n->box, g_home);
            n->wh = 0;
        }
        return;
    }
    if (n->wh != whandle) {
        SetParent(n->box, parent);
        n->wh = whandle;
        n->x = -1;
    }
    int cx = x - wx, cy = y - wy;
    if (cx != n->x || cy != n->y || w != n->w || h != n->h || !n->shown) {
        SetWindowPos(n->box, HWND_TOP, cx, cy, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        n->x = cx, n->y = cy, n->w = w, n->h = h;
        n->shown = 1;
    }
}

void axc_clip(void *nh, const short (*r)[4], int n)
{
    struct axc_native *w = nh;
    if (n == w->nclip && (n <= 0 || !memcmp(r, w->clip, (size_t)n * sizeof(*r))))
        return;
    w->nclip = n;
    HRGN all = NULL;
    if (n >= 0)
        all = CreateRectRgn(0, 0, 0, 0);
    for (int i = 0; i < n; i++) {
        HRGN one = CreateRectRgn(r[i][0], r[i][1], r[i][0] + r[i][2], r[i][1] + r[i][3]);
        memcpy(w->clip[i], r[i], sizeof(*r));
        CombineRgn(all, all, one, RGN_OR);
        DeleteObject(one);
    }
    SetWindowRgn(w->box, all, TRUE);        /* (the region is the window's now) */
}

void axc_focus(void *nh, int on)
{
    struct axc_native *n = nh;
    if (on) {
        if (n->shown && GetFocus() != n->sci)
            SetFocus(n->sci);
    } else if (GetFocus() == n->sci && n->wh) {
        SetFocus(aesw_window_hwnd(n->wh, NULL, NULL));
    }
}

intptr_t axc_send(void *nh, unsigned msg, uintptr_t wp, intptr_t lp)
{
    return (intptr_t)SendMessageW(((struct axc_native *)nh)->sci, msg, (WPARAM)wp, (LPARAM)lp);
}

static intptr_t bgr(int index)
{
    return (intptr_t)GetSysColor(index);   /* COLORREF is 0x00BBGGRR, as Scintilla's colours */
}

static intptr_t mix(intptr_t a, intptr_t b, int pa)    /* a over b, pa of 100 */
{
    intptr_t r = 0;
    for (int s = 0; s < 24; s += 8)
        r |= ((((a >> s) & 255) * pa + ((b >> s) & 255) * (100 - pa)) / 100) << s;
    return r;
}

void axc_look(struct axc_look *lk)
{
    HIGHCONTRASTW hc = { sizeof(hc) };
    SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0);
    lk->high_contrast = (hc.dwFlags & HCF_HIGHCONTRASTON) != 0;
    lk->font = "Consolas";
    lk->size100 = 1000;
    lk->fore = bgr(COLOR_WINDOWTEXT);
    lk->back = bgr(COLOR_WINDOW);
    lk->sel_fore = bgr(COLOR_HIGHLIGHTTEXT);
    lk->sel_back = bgr(COLOR_HIGHLIGHT);
    lk->margin_fore = bgr(COLOR_GRAYTEXT);
    lk->margin_back = bgr(COLOR_BTNFACE);
    lk->line_back = lk->high_contrast ? lk->back : mix(bgr(COLOR_HIGHLIGHT), lk->back, 8);
}

/* Scintilla's own window has its own scroll bars: the AES window's are not taken */
void axc_window_bars(void *nh, int on) { (void)nh, (void)on; }

int axc_eol(void)
{
    return SC_EOL_CRLF;
}

void axc_post(short whandle)
{
    aesw_post(AX_WM_NATIVE, whandle, 0, 0, 0, 0);
}

/* (Scintilla's window draws itself and has its own mouse and keys) */
void axc_draw(void *nh, short x, short y, short w, short h) { (void)nh, (void)x, (void)y, (void)w, (void)h; }
void axc_mouse(void *nh, int ev, int x, int y, int clicks, int ks)
{
    (void)nh, (void)ev, (void)x, (void)y, (void)clicks, (void)ks;
}
void axc_wheel(void *nh, int lines, int ks) { (void)nh, (void)lines, (void)ks; }
int axc_key(void *nh, uint16_t key, int ks, uint32_t ch) { (void)nh, (void)key, (void)ks, (void)ch; return -1; }

#endif
