/* AESXCL A1a: the AES's server for one program on Windows (S2: native frames).
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * libaes writes each call that needs the server into slot 1 of the shared state (gemshm.h), then calls
 * gemsys_ask() and, until the slot is answered, gemsys_wait().  Here the "server" is this process:
 * gemsys_ask() answers at once what it can; evnt_multi and appl_read are held, and gemsys_wait() runs the
 * Win32 message loop until they can be answered.
 *
 * The screen is one framebuffer, the virtual desktop's size, a DIB section that the VDI draws into; each
 * AES window is a native Win32 window that shows its work area's rectangle of that framebuffer.  AES
 * coordinates are Windows screen coordinates less the virtual desktop's origin.
 *
 * This file must not include vdi.h or aes.h (windows.h and vdi.h both define MEDIA_TYPE): the AES's own
 * constants are repeated here under AES_ names. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gemshm.h"
#include "gemsys.h"
#include "gemmenu.h"

/* ---- the AES's constants ---- */
enum { AES_NAME = 1, AES_CLOSER = 2, AES_FULLER = 4, AES_MOVER = 8, AES_INFO = 0x10, AES_SIZER = 0x20,
       AES_UPARROW = 0x40, AES_DNARROW = 0x80, AES_VSLIDE = 0x100, AES_LFARROW = 0x200, AES_RTARROW = 0x400,
       AES_HSLIDE = 0x800, AES_SMALLER = 0x4000,
       AES_NOBAR = 0x8000 };                /* (AES-X's, AESXCL's AX_NOBAR: a dialog's window, without the menu bar) */
enum { AES_MU_KEYBD = 1, AES_MU_BUTTON = 2, AES_MU_M1 = 4, AES_MU_M2 = 8, AES_MU_MESAG = 16, AES_MU_TIMER = 32 };
enum { AM_REDRAW = 20, AM_TOPPED = 21, AM_CLOSED = 22, AM_FULLED = 23, AM_ARROWED = 24, AM_HSLID = 25,
       AM_VSLID = 26, AM_SIZED = 27, AM_MOVED = 28, AM_NEWTOP = 29 };
enum { AWF_KIND = 1, AWF_NAME = 2, AWF_INFO = 3, AWF_WORKXYWH = 4, AWF_CURRXYWH = 5, AWF_PREVXYWH = 6,
       AWF_FULLXYWH = 7, AWF_HSLIDE = 8, AWF_VSLIDE = 9, AWF_TOP = 10, AWF_FIRSTXYWH = 11, AWF_NEXTXYWH = 12,
       AWF_NEWDESK = 14, AWF_HSLSIZE = 15, AWF_VSLSIZE = 16, AWF_OWNER = 20, AWF_BOTTOM = 25,
       AWF_STATUSBAR = 0x4758 };            /* (GemX's: the last rows of the window its program's status bar) */
/* the desktop's work area in AES coordinates: Windows's (the main monitor's, less the task bar); form_center centres
 * on it, as wind_get(0, WF_WORKXYWH) answers it (on two monitors the AES's screen is both) */
void aesw_desk_work(short *x, short *y, short *w, short *h);

struct rect { short x, y, w, h; };

/* ---- the screen: a DIB section over the virtual desktop ---- */
static HDC g_dc;
static HBITMAP g_bmp;
static void *g_bits;
static int g_fbw, g_fbh;                    /* the framebuffer's size */
static int g_ox, g_oy;                      /* the virtual desktop's origin: AES (0, 0) is Windows (g_ox, g_oy) */
static int g_sw, g_sh;                      /* the AES's screen: the primary monitor's size */
static struct gem_dirty *g_dirty;
static struct gem_state *G;
static HCURSOR g_cursor;                    /* the AES's mouse form, as a Windows cursor */
static HCURSOR g_over;                      /* AESXCL's: Windows's own sizing cursor over a splitter, over g_cursor */
static uint32_t g_form_seq;
static DWORD g_main_thread;

static void screen_init(void)
{
    if (g_bits)
        return;
    SetProcessDPIAware();
    g_ox = GetSystemMetrics(SM_XVIRTUALSCREEN);
    g_oy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    g_fbw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    g_fbh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    g_sw = GetSystemMetrics(SM_CXSCREEN);
    g_sh = GetSystemMetrics(SM_CYSCREEN);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = g_fbw;
    bi.bmiHeader.biHeight = -g_fbh;         /* top down */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC sdc = GetDC(NULL);
    g_dc = CreateCompatibleDC(sdc);
    g_bmp = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &g_bits, NULL, 0);
    ReleaseDC(NULL, sdc);
    SelectObject(g_dc, g_bmp);
    memset(g_bits, 0xFF, (size_t)g_fbw * g_fbh * 4);
#ifdef AESXCL_GDI
    {   /* the VDI draws into this DIB section with GDI (gdi\cairo_gdi.c) */
        extern void cairo_gdi_register(void *bits, void *hdc, int width, int height);
        cairo_gdi_register(g_bits, g_dc, g_fbw, g_fbh);
    }
#endif
    unsigned cols = ((unsigned)g_fbw + GEM_TILE_W - 1) / GEM_TILE_W, rows = ((unsigned)g_fbh + GEM_TILE_H - 1) / GEM_TILE_H;
    g_dirty = calloc(1, sizeof(*g_dirty) + (size_t)cols * rows);
    g_dirty->magic = GEM_DIRTY_MAGIC;
    g_dirty->tile_w = GEM_TILE_W;
    g_dirty->tile_h = GEM_TILE_H;
    g_dirty->cols = (uint16_t)cols;
    g_dirty->rows = (uint16_t)rows;
}

int gemsys_screen(void **fb, unsigned *w, unsigned *h, unsigned *bits, size_t *pitch)
{
    screen_init();
    *fb = g_bits;
    *w = (unsigned)g_fbw;
    *h = (unsigned)g_fbh;
    *bits = 32;
    *pitch = (size_t)g_fbw * 4;
    return 0;
}

struct gem_dirty *gemsys_dirty(void)
{
    screen_init();
    return g_dirty;
}

void aesw_sync(void)                        /* GDI's drawing finished before the pixels are read */
{
    GdiFlush();
}

void *aesw_dc(void)                         /* the framebuffer's DC: the native look draws into it (look_win.c) */
{
    screen_init();
    return g_dc;
}

void *aesw_screen(unsigned *w, unsigned *h)
{
    screen_init();
    *w = (unsigned)g_fbw;
    *h = (unsigned)g_fbh;
    return g_bits;
}

/* ---- rectangles ---- */
static int rect_empty(struct rect r) { return r.w <= 0 || r.h <= 0; }

static struct rect rect_and(struct rect a, struct rect b)
{
    int x0 = a.x > b.x ? a.x : b.x, y0 = a.y > b.y ? a.y : b.y;
    int x1 = a.x + a.w < b.x + b.w ? a.x + a.w : b.x + b.w, y1 = a.y + a.h < b.y + b.h ? a.y + a.h : b.y + b.h;
    struct rect r = { (short)x0, (short)y0, (short)(x1 - x0), (short)(y1 - y0) };
    if (r.w <= 0 || r.h <= 0)
        r.w = r.h = 0;
    return r;
}

/* the rectangles of a minus b, appended to out; the count after */
static int rect_sub(struct rect a, struct rect b, struct rect *out, int n, int max)
{
    struct rect i = rect_and(a, b);
    if (rect_empty(i)) {
        if (n < max)
            out[n++] = a;
        return n;
    }
    struct rect parts[4] = {
        { a.x, a.y, a.w, (short)(i.y - a.y) },                                         /* above */
        { a.x, (short)(i.y + i.h), a.w, (short)(a.y + a.h - i.y - i.h) },              /* below */
        { a.x, i.y, (short)(i.x - a.x), i.h },                                         /* left */
        { (short)(i.x + i.w), i.y, (short)(a.x + a.w - i.x - i.w), i.h },              /* right */
    };
    for (int k = 0; k < 4; k++)
        if (!rect_empty(parts[k]) && n < max)
            out[n++] = parts[k];
    return n;
}

/* ---- windows ---- */
#define WMAX 33
struct win {
    int used, open;
    HWND hwnd;
    int kind;
    struct rect cur, work, prev, full;
    char name[128], info[128];
    struct rect told;                       /* the work area the program knows of: AM_SIZED and AM_MOVED come of what is
                                             * another than this (work may have been read again before WM_SIZE comes:
                                             * by WM_MOVE, which is first, or as another program sized the window) */
    int foot, grip;                         /* WF_STATUSBAR: its height; it has a grip */
    HWND bar[2];                            /* its sliders then, [0] the vertical one */
    int hsl, vsl, hsz, vsz;
    int extra;                              /* the real frame's height beyond wind_calc's (a menu bar that wraps:
                                             * its more lines); the AES is told its window without it */
};
static struct win W[WMAX];
static char g_dlgshot[260];                 /* dlgshot:FILE -- the next native dialog dlg: answers, saved first */
static short order[WMAX];                   /* the open windows' handles, the top one first */
static int norder;
static const wchar_t *CLASS = L"AESXCLWindow";

/* Overlays: what libaes draws on the screen in no window -- a form_dial dialog or an alert (kind 0, modal), a
 * pop-up menu (kind 1) -- shown by a frameless native window at the same place, which shows that rectangle of
 * the framebuffer.  libaes says when (ops 150 and 151, from aes_screen_keep and aes_screen_back, patched in by
 * build.ps1).  Not movable, as in the AES: the program's tree is at those coordinates. */
#define OMAX 8
#define OVL_BASE 1000                       /* an overlay's window data: OVL_BASE + its index */
struct ovl {
    HWND hwnd;
    struct rect r;
    int kind;
};
static struct ovl O[OMAX];
static int novl;

static DWORD style_of(int kind)
{
    DWORD s = 0;
    if (kind & (AES_NAME | AES_CLOSER | AES_FULLER | AES_MOVER)) {
        s |= WS_CAPTION;
        if (kind & AES_CLOSER)
            s |= WS_SYSMENU;
        if (kind & AES_FULLER)
            s |= WS_MAXIMIZEBOX | WS_SYSMENU;
        if (kind & AES_SMALLER)
            s |= WS_MINIMIZEBOX | WS_SYSMENU;
    } else {
        s |= WS_POPUP | WS_BORDER;
    }
    s |= WS_CLIPCHILDREN;                   /* a native component's window (TCodeEdit) is not painted over */
    if (kind & AES_SIZER)
        s |= WS_THICKFRAME;
    if (kind & (AES_HSLIDE | AES_LFARROW | AES_RTARROW))
        s |= WS_HSCROLL;
    if (kind & (AES_VSLIDE | AES_UPARROW | AES_DNARROW))
        s |= WS_VSCROLL;
    return s;
}

static int g_menu_on;                       /* a menu bar is installed: every captioned window shows it */

/* the window kind's menu bar: a bar installed, a caption, and not a dialog's (AES_NOBAR: on Windows a dialog has no
 * menu; AESXCL asks for it for bsDialog, bsToolWindow, bsSizeToolWin and modal forms) */
static int barred(int kind)
{
    return g_menu_on && (style_of(kind) & WS_CAPTION) && !(kind & AES_NOBAR);
}

/* wind_calc: type 0 the frame round a work area, 1 the work area in a frame (libaes's wframe.h calls this) */
struct rect aesw_calc(int type, int kind, struct rect r)
{
    DWORD st = style_of(kind);
    RECT rc = { 0, 0, 0, 0 };
    AdjustWindowRectEx(&rc, st, barred(kind), 0);
    int l = -rc.left, t = -rc.top, rr = rc.right, b = rc.bottom;
    if (st & WS_VSCROLL)
        rr += GetSystemMetrics(SM_CXVSCROLL);
    if (st & WS_HSCROLL)
        b += GetSystemMetrics(SM_CYHSCROLL);
    if (type == 0)
        return (struct rect){ (short)(r.x - l), (short)(r.y - t), (short)(r.w + l + rr), (short)(r.h + t + b) };
    return (struct rect){ (short)(r.x + l), (short)(r.y + t), (short)(r.w - l - rr), (short)(r.h - t - b) };
}

/* a window with a status bar (WF_STATUSBAR): its sliders are two controls in its client area, above the bar */
#define AES_HBITS (AES_HSLIDE | AES_LFARROW | AES_RTARROW)
#define AES_VBITS (AES_VSLIDE | AES_UPARROW | AES_DNARROW)
static int kind_now(const struct win *w) { return w->foot ? w->kind & ~(AES_HBITS | AES_VBITS) : w->kind; }

static struct rect bar_rect(const struct win *w, int horz, int cw, int ch)
{
    int vb = w->kind & AES_VBITS ? GetSystemMetrics(SM_CXVSCROLL) : 0;
    int hb = w->kind & AES_HBITS ? GetSystemMetrics(SM_CYHSCROLL) : 0;
    int top = ch - w->foot - hb;
    struct rect r = { 0, 0, 0, 0 };
    if (w->foot && top > 0 && (horz ? hb : vb))
        r = horz ? (struct rect){ 0, (short)top, (short)cw, (short)hb } : (struct rect){ (short)(cw - vb), 0, (short)vb, (short)top };
    return r;
}

/* the system's present look for what is made between these two (a control, a dialog, a message box): a program without
 * a manifest for comctl32's sixth version has Windows 2000's else.  The manifest is shell32's own */
int aesw_look_on(ULONG_PTR *key)
{
    static HANDLE ctx = INVALID_HANDLE_VALUE;
    static int asked;
    if (!asked) {
        asked = 1;
        wchar_t dir[MAX_PATH];
        ACTCTXW a;
        memset(&a, 0, sizeof(a));
        a.cbSize = sizeof(a);
        a.dwFlags = ACTCTX_FLAG_RESOURCE_NAME_VALID | ACTCTX_FLAG_ASSEMBLY_DIRECTORY_VALID;
        a.lpSource = L"shell32.dll";
        a.lpResourceName = MAKEINTRESOURCEW(124);
        a.lpAssemblyDirectory = dir;
        if (GetSystemDirectoryW(dir, MAX_PATH))
            ctx = CreateActCtxW(&a);
    }
    if (ctx == INVALID_HANDLE_VALUE || !ActivateActCtx(ctx, key))
        return 0;
    LoadLibraryW(L"comctl32.dll");
    return 1;
}

void aesw_look_off(ULONG_PTR key) { DeactivateActCtx(0, key); }

/* a control of Windows's own in that look; ICC: its set for InitCommonControlsEx (0: user32's own class) */
HWND aesw_common(DWORD ex, const wchar_t *cls, DWORD style, HWND parent, DWORD icc)
{
    ULONG_PTR key = 0;
    int on = aesw_look_on(&key);
    HMODULE cc = icc ? LoadLibraryW(L"comctl32.dll") : NULL;
    if (cc) {
        BOOL (WINAPI *init)(const DWORD *) = (BOOL (WINAPI *)(const DWORD *))(void *)GetProcAddress(cc, "InitCommonControlsEx");
        DWORD set[2] = { 8, icc };          /* INITCOMMONCONTROLSEX */
        if (init)
            init(set);
    }
    HWND b = CreateWindowExW(ex, cls, L"", style, 0, 0, 0, 0, parent, NULL, GetModuleHandleW(NULL), NULL);
    if (on)
        aesw_look_off(key);
    return b;
}

/* a function of comctl32's in that look: no program is linked with it */
void *aesw_common_proc(const char *name)
{
    ULONG_PTR key = 0;
    int on = aesw_look_on(&key);
    HMODULE cc = LoadLibraryW(L"comctl32.dll");
    void *p = cc ? (void *)GetProcAddress(cc, name) : NULL;
    if (on)
        aesw_look_off(key);
    return p;
}

static HWND new_bar(HWND parent, int horz)
{
    return aesw_common(0, L"SCROLLBAR", WS_CHILD | (horz ? SBS_HORZ : SBS_VERT), parent, 0);
}

static void place_bars(struct win *w)
{
    RECT c;
    GetClientRect(w->hwnd, &c);
    for (int k = 0; k < 2; k++) {
        struct rect r = bar_rect(w, k, c.right, c.bottom);
        if (r.w > 0 && !w->bar[k])
            w->bar[k] = new_bar(w->hwnd, k);
        if (w->bar[k])
            SetWindowPos(w->bar[k], NULL, r.x, r.y, r.w, r.h, SWP_NOZORDER | SWP_NOACTIVATE | (r.w > 0 ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
    }
}

static int win_ok(int h) { return h >= 1 && h < WMAX && W[h].used; }

static void sync_rects(int h)
{
    struct win *w = &W[h];
    RECT r, c;
    GetWindowRect(w->hwnd, &r);
    GetClientRect(w->hwnd, &c);
    POINT p = { 0, 0 };
    ClientToScreen(w->hwnd, &p);
    w->work = (struct rect){ (short)(p.x - g_ox), (short)(p.y - g_oy), (short)(c.right - c.left), (short)(c.bottom - c.top) };
    /* the outer size as wind_calc makes it of this work area: the AES's sums hold, whatever the bar takes */
    struct rect calc = aesw_calc(0, kind_now(w), (struct rect){ 0, 0, 0, 0 });
    w->extra = (int)(r.bottom - r.top) - w->work.h - calc.h;
    w->cur = (struct rect){ (short)(r.left - g_ox), (short)(r.top - g_oy), (short)(r.right - r.left),
                            (short)(r.bottom - r.top - w->extra) };
}

/* the program's own wind_set and wind_open move and size its windows: as GEM's, no WM_SIZED or WM_MOVED comes of
 * that (they are the user's), or a program that answers them with wind_set goes round for ever */
static int g_quiet;

static void order_remove(int h)
{
    int k = 0;
    for (int i = 0; i < norder; i++)
        if (order[i] != h)
            order[k++] = order[i];
    norder = k;
}

static void order_bottom(int h)
{
    order_remove(h);
    order[norder++] = (short)h;
}

static void order_top(int h)
{
    order_remove(h);
    memmove(order + 1, order, (size_t)norder * sizeof(order[0]));
    order[0] = (short)h;
    norder++;
}

/* a window's visible work area: less the windows above it */
static int vis_rects(int h, struct rect *out, int max)
{
    struct rect cur[64], nxt[64];
    int n = 0;
    struct rect scr = { 0, 0, (short)g_fbw, (short)g_fbh };
    struct rect w = rect_and(W[h].work, scr);
    if (rect_empty(w))
        return 0;
    cur[n++] = w;
    for (int i = 0; i < norder && order[i] != h; i++) {
        struct rect above = W[order[i]].cur;
        int m = 0;
        for (int k = 0; k < n; k++)
            m = rect_sub(cur[k], above, nxt, m, 64);
        memcpy(cur, nxt, (size_t)m * sizeof(cur[0]));
        n = m;
    }
    for (int i = 0; i < 2; i++) {           /* its sliders, in its work area with a status bar */
        struct rect b = bar_rect(&W[h], i, W[h].work.w, W[h].work.h);
        if (b.w <= 0)
            continue;
        b.x = (short)(b.x + W[h].work.x), b.y = (short)(b.y + W[h].work.y);
        int m = 0;
        for (int k = 0; k < n; k++)
            m = rect_sub(cur[k], b, nxt, m, 64);
        memcpy(cur, nxt, (size_t)m * sizeof(cur[0]));
        n = m;
    }
    if (n > max)
        n = max;
    memcpy(out, cur, (size_t)n * sizeof(out[0]));
    return n;
}

/* ---- the program's queues ---- */
#define MQ 256
static uint32_t g_inseq;                    /* the input's order: keys, buttons, choices in the order they came */
/* (seq: a menu's item chosen, a window's closer: what the user did, after the keys typed before; 0 the others) */
static struct { short w[8]; uint32_t seq; } mq[MQ];
static int mq_head, mq_len;

static void post_msg(int type, int h, struct rect r)
{
    if (mq_len == MQ)
        return;
    int at = (mq_head + mq_len++) % MQ;
    short *m = mq[at].w;
    mq[at].seq = type == 10 || type == AM_CLOSED ? ++g_inseq : 0;    /* (10: MN_SELECTED) */
    m[0] = (short)type;
    m[1] = 1;                               /* the sender: the AES's slot, ap_id of this program */
    m[2] = 0;
    m[3] = (short)h;
    m[4] = r.x; m[5] = r.y; m[6] = r.w; m[7] = r.h;
}

static void post_redraw(int h, struct rect r)
{
    struct rect v[64];
    int n = vis_rects(h, v, 64);
    for (int k = 0; k < n; k++) {
        struct rect i = rect_and(v[k], r);
        if (!rect_empty(i))
            post_msg(AM_REDRAW, h, i);
    }
}

#define KQ 64
static struct { uint16_t word; uint32_t uc; short kstate; uint32_t seq; } kq[KQ];
static int kq_head, kq_len;

static short g_inj_held;                    /* (a test's: Shift, Ctrl, Alt held down, keys:KSTATE) */

static short kstate_now(void)
{
    if (g_inj_held)
        return g_inj_held;
    short k = 0;
    if (GetKeyState(VK_RSHIFT) & 0x8000) k |= 1;
    if (GetKeyState(VK_LSHIFT) & 0x8000) k |= 2;
    if (GetKeyState(VK_CONTROL) & 0x8000) k |= 4;
    if (GetKeyState(VK_MENU) & 0x8000) k |= 8;
    return k;
}

static short g_inj_ks = -1;                 /* a test script's keyboard state for the key it sends (AESW_INJECT) */

static void post_key(uint16_t word, uint32_t uc)
{
    if (kq_len == KQ)
        return;
    int i = (kq_head + kq_len++) % KQ;
    kq[i].word = word;
    kq[i].uc = uc;
    kq[i].kstate = g_inj_ks >= 0 ? g_inj_ks : kstate_now();
    kq[i].seq = ++g_inseq;
}

#define BQ 32
static struct { short state, clicks, x, y; uint32_t seq; } bq[BQ];
static int bq_head, bq_len;
static short g_mx, g_my, g_mb;              /* the mouse as last seen */

/* a change of the buttons (g_mb already its new state): queued for evnt_multi, and graf_mkstate's answer (the
 * shared state's) the new one at once -- a drop-down list asks it right after the press that opened it, and
 * waits for the release while it says the button is held */
static void post_button(short state, short clicks)
{
    if (G)
        G->mbutton = g_mb;
    if (bq_len == BQ)
        return;
    int i = (bq_head + bq_len++) % BQ;
    bq[i].state = state;
    bq[i].clicks = clicks;
    bq[i].x = g_mx;
    bq[i].y = g_my;
    bq[i].seq = ++g_inseq;
}

/* ---- the menu bar: native menus built from libaes's copy (gemmenu.h) ---- */
static struct gem_menu *g_copy;             /* the program's menu, flattened by libaes's menu.c */
static short g_item_title[4096];            /* a menu item's object: its title's object */
static void sync_rects(int h);

static const char *mtext(const struct gem_mobj *o)
{
    return o->text ? (const char *)g_copy + o->text : "";
}

/* "  Open...   ^O" -> "Open...\t^O"; a row of dashes: a separator (NULL) */
static const wchar_t *item_label(const char *s, wchar_t *out, int n)
{
    while (*s == ' ')
        s++;
    if (*s == '-')
        return NULL;
    char buf[256];
    int k = 0;
    for (; *s && k < 250; s++) {
        if (s[0] == ' ' && s[1] == ' ') {   /* two blanks: what follows is the shortcut */
            while (*s == ' ')
                s++;
            if (!*s)
                break;
            buf[k++] = '\t';
        }
        if (*s == '&')
            buf[k++] = '&';                 /* a literal ampersand */
        buf[k++] = *s;
    }
    while (k && buf[k - 1] == ' ')
        k--;
    buf[k] = 0;
    if (!MultiByteToWideChar(CP_UTF8, 0, buf, -1, out, n))
        MultiByteToWideChar(CP_ACP, 0, buf, -1, out, n);
    return out;
}

/* what GEM's menu trees have no place for, asked of the program (AESXCL's ax_menu.c) as each menu is made: an item's
 * caption with its '&' (Windows underlines the letter, and Alt and it open the menu), its shortcut, a dot for its
 * tick, the menu's default item in bold, its picture (0xAARRGGBB, not premultiplied).  OBJ: the item's object, POPUP: in
 * the pop-up menu being shown, else in the bar; 0: nothing known (a GEM program's own menu), its text alone */
struct aesw_mmore {
    const char *caption, *shortcut;
    int radio, dflt;
    const uint32_t *px;
    int pw, ph;
};
int (*aesw_menu_more)(int obj, int popup, struct aesw_mmore *out);
extern int aesw_popup_obj(int k);

/* an item's picture as Windows wants it: premultiplied; a grayed item's gray and half there */
static HBITMAP menu_picture(const struct aesw_mmore *e, int gray)
{
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = e->pw, bi.bmiHeader.biHeight = -e->ph;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HBITMAP b = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!b)
        return NULL;
    for (int i = 0; i < e->pw * e->ph; i++) {
        uint32_t p = e->px[i], a = p >> 24, r = p >> 16 & 255, g = p >> 8 & 255, bl = p & 255;
        if (gray)
            r = g = bl = (r * 299 + g * 587 + bl * 114) / 1000, a /= 2;
        ((uint32_t *)bits)[i] = a << 24 | (r * a / 255) << 16 | (g * a / 255) << 8 | bl * a / 255;
    }
    return b;
}

/* a menu gone, its pictures with it (Windows leaves them) */
static void menu_drop(HMENU m)
{
    for (int i = GetMenuItemCount(m) - 1; i >= 0; i--) {
        MENUITEMINFOW mi = { sizeof(mi) };
        mi.fMask = MIIM_BITMAP | MIIM_SUBMENU;
        if (!GetMenuItemInfoW(m, (UINT)i, TRUE, &mi))
            continue;
        HMENU sub = mi.hSubMenu;
        HBITMAP b = mi.hbmpItem;
        if (b) {
            mi.fMask = MIIM_BITMAP, mi.hbmpItem = NULL;
            SetMenuItemInfoW(m, (UINT)i, TRUE, &mi);
            DeleteObject(b);
        }
        if (sub) {
            RemoveMenu(m, (UINT)i, MF_BYPOSITION);
            menu_drop(sub);
        }
    }
    DestroyMenu(m);
}

/* an item: F and ID as AppendMenu's, LABEL its text when the program knows no more of it */
static void menu_append(HMENU m, UINT f, UINT_PTR id, const wchar_t *label, int obj, int popup)
{
    struct aesw_mmore e;
    memset(&e, 0, sizeof(e));
    if (!aesw_menu_more || obj < 0 || !aesw_menu_more(obj, popup, &e)) {
        AppendMenuW(m, f, id, label);
        return;
    }
    wchar_t text[320];
    int n = MultiByteToWideChar(CP_UTF8, 0, e.caption ? e.caption : "", -1, text, 256);
    if (n > 0 && e.shortcut && *e.shortcut) {
        text[n - 1] = L'\t';
        if (!MultiByteToWideChar(CP_UTF8, 0, e.shortcut, -1, text + n, 320 - n))
            text[n - 1] = 0;
    }
    AppendMenuW(m, f, id, n > 0 ? text : label);
    MENUITEMINFOW mi = { sizeof(mi) };
    UINT at = (UINT)GetMenuItemCount(m) - 1;
    if (e.radio) {
        mi.fMask = MIIM_FTYPE, mi.fType = MFT_STRING | MFT_RADIOCHECK;
        SetMenuItemInfoW(m, at, TRUE, &mi);
    }
    if (e.dflt)
        SetMenuDefaultItem(m, at, TRUE);
    if (e.px && e.pw > 0 && e.ph > 0 && (mi.hbmpItem = menu_picture(&e, (f & MF_GRAYED) != 0)) != NULL) {
        mi.fMask = MIIM_BITMAP;
        SetMenuItemInfoW(m, at, TRUE, &mi);
    }
}

static HMENU build_box(int box, int title, int depth)
{
    HMENU m = CreatePopupMenu();
    for (int i = g_copy->o[box].head; i >= 0 && i != box && (uint32_t)i < g_copy->n; i = g_copy->o[i].next) {
        const struct gem_mobj *o = &g_copy->o[i];
        if (o->flags & 0x80)                /* OF_HIDETREE */
            continue;
        if (i < 4096)
            g_item_title[i] = (short)title;
        wchar_t lab[256];
        const wchar_t *l = item_label(mtext(o), lab, 256);
        if (!l) {
            AppendMenuW(m, MF_SEPARATOR, 0, NULL);
            continue;
        }
        UINT f = MF_STRING | ((o->state & 0x8) ? MF_GRAYED : 0) | ((o->state & 0x4) ? MF_CHECKED : 0);
        int sub = -1;
        for (uint32_t k = 0; k < g_copy->nsub; k++)
            if (g_copy->sub[k].at == i)
                sub = g_copy->sub[k].root;
        if (sub >= 0 && depth < 4)
            menu_append(m, f | MF_POPUP, (UINT_PTR)build_box(sub, title, depth + 1), l, i, 0);
        else
            menu_append(m, f, (UINT_PTR)i, l, i, 0);
    }
    return m;
}

/* GEM's menu tree: the root; the bar, its active part and the titles in it; the screen, and a drop-down box
 * under it for each title, in the same order (GEM.PRG's menu.c) */
static HMENU build_bar(void)
{
    if (!g_copy || g_copy->magic != GEM_MENU_MAGIC || g_copy->n < 4)
        return NULL;
    int barbox = g_copy->o[0].head;
    int titles = barbox >= 0 ? g_copy->o[barbox].head : -1;
    int screen = barbox >= 0 ? g_copy->o[barbox].next : -1;
    if (titles < 0 || screen < 0)
        return NULL;
    HMENU bar = CreateMenu();
    int t = g_copy->o[titles].head, d = g_copy->o[screen].head;
    for (; t >= 0 && t != titles && d >= 0 && d != screen; t = g_copy->o[t].next, d = g_copy->o[d].next) {
        wchar_t lab[256];
        const wchar_t *l = item_label(mtext(&g_copy->o[t]), lab, 256);
        UINT f = MF_POPUP | ((g_copy->o[t].state & 0x8) ? MF_GRAYED : 0);
        menu_append(bar, f, (UINT_PTR)build_box(d, t, 0), l ? l : L"?", t, 0);
    }
    return bar;
}

static void menu_attach_all(void)
{
    for (int h = 1; h < WMAX; h++) {
        if (!W[h].used || !W[h].open || !(style_of(W[h].kind) & WS_CAPTION) || (W[h].kind & AES_NOBAR))
            continue;
        HMENU old = GetMenu(W[h].hwnd), m = g_menu_on ? build_bar() : NULL;
        struct rect was = W[h].work;
        SetMenu(W[h].hwnd, m);             /* (its work area smaller: AM_SIZED below; a program that sizes its
                                             * window for the bar installs the bar first, as AESXCL's forms do) */
        if (old)
            menu_drop(old);
        sync_rects(h);
        W[h].told = W[h].work;
        if (was.w != W[h].work.w || was.h != W[h].work.h)
            post_msg(AM_SIZED, h, W[h].cur);
    }
}

/* menu_popup: the system's own pop-up menu (libaes's menu.c flattens the box, aesx\menu_native.inc) */
struct aesw_mitem {
    const char *text;
    short state, kind;                      /* kind: 0 an item, 1 its submenu follows, 2 a submenu's end */
};

static int g_pick = -1, g_picked = -1;      /* a test script's choice for the next pop-up (AESW_INJECT pick:) */

static HMENU pop_build(const struct aesw_mitem *it, int n, int *i, int depth)
{
    HMENU m = CreatePopupMenu();
    while (*i < n) {
        const struct aesw_mitem *e = &it[*i];
        if (e->kind == 2) {
            (*i)++;
            break;
        }
        int idx = (*i)++;
        wchar_t lab[256];
        const wchar_t *l = item_label(e->text, lab, 256);
        UINT f = MF_STRING | ((e->state & 0x8) ? MF_GRAYED : 0) | ((e->state & 0x4) ? MF_CHECKED : 0);
        if (e->kind == 1) {
            HMENU sub = pop_build(it, n, i, depth + 1);
            if (l)
                menu_append(m, f | MF_POPUP, (UINT_PTR)sub, l, aesw_popup_obj(idx), 1);
            else
                menu_drop(sub);
        } else if (!l) {
            AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        } else {
            menu_append(m, f, (UINT_PTR)(idx + 1), l, aesw_popup_obj(idx), 1);
        }
    }
    return m;
}

static VOID CALLBACK pick_now(HWND hw, UINT msg, UINT_PTR id, DWORD t)
{
    (void)msg, (void)t;
    KillTimer(hw, id);
    g_picked = g_pick;
    g_pick = -1;
    EndMenu();
}

void *aesw_popup_owner;                     /* (A13) a notification area icon's (tray_win.c), for its menu; NULL none */

void aesw_origin(int *x, int *y) { *x = g_ox, *y = g_oy; }

int aesw_menu_popup(const struct aesw_mitem *it, int n, short x, short y)
{
    static HWND none;                       /* its owner when the program has no window open: one never shown */
    HWND tray = aesw_popup_owner;
    if (n <= 0)
        return -2;
    if (!norder && !tray) {
        if (!none)
            none = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 0, 0, NULL, NULL, GetModuleHandleW(NULL), NULL);
        tray = none;
        if (!tray)
            return -2;                      /* (the AES's own) */
    }
    int i = 0;
    HMENU m = pop_build(it, n, &i, 0);
    HWND owner = tray ? tray : W[order[0]].hwnd;
    aesw_popup_owner = NULL;
    if (tray)
        SetForegroundWindow(tray);          /* (else the menu stays when another program is clicked) */
    g_picked = -1;
    if (g_pick >= 0)
        SetTimer(owner, 0xA5E1, 300, pick_now);
    UINT r = (UINT)TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_LEFTBUTTON,
                                    x + g_ox, y + g_oy, owner, NULL);
    menu_drop(m);
    if (tray)
        PostMessageW(tray, WM_NULL, 0, 0);
    g_mb = 0;                               /* the menu took the button's release */
    if (G)
        G->mbutton = 0;
    if (g_pick >= 0) {                      /* closed before the script chose (a click elsewhere on the PC): its choice still */
        KillTimer(owner, 0xA5E1);
        g_picked = g_pick;
        g_pick = -1;
    }
    if (g_picked >= 0) {
        int p = g_picked;
        g_picked = -1;
        return p < n ? p : -1;
    }
    return r ? (int)r - 1 : -1;
}

/* Alt and a title's letter, or F10 (LETTER 0), which the program had no use for: the window's menu bar takes the keys,
 * as Windows has it.  1: the window has one */
int aesw_menu_keys(int wh, unsigned letter)
{
    if (!win_ok(wh) || !W[wh].open || !GetMenu(W[wh].hwnd))
        return 0;
    PostMessageW(W[wh].hwnd, WM_SYSCOMMAND, SC_KEYMENU, (LPARAM)letter);
    return 1;
}

static void menu_chosen(int item)
{
    int title = item >= 0 && item < 4096 ? g_item_title[item] : 0;
    POINT cp;                               /* the mouse where the item was chosen (over the native menu, not ours) */
    if (GetCursorPos(&cp)) {
        g_mx = (short)(cp.x - g_ox), g_my = (short)(cp.y - g_oy);
        if (G) { G->mx = g_mx; G->my = g_my; }
    }
    post_msg(10, norder ? order[0] : 0, (struct rect){ (short)item, 0, 0, 0 });   /* MN_SELECTED */
    short *m = mq[(mq_head + mq_len - 1) % MQ].w;
    m[3] = (short)title;
    m[4] = (short)item;
    m[5] = m[6] = m[7] = 0;
}

/* ---- the window procedure ---- */
static int hwnd_handle(HWND h) { return (int)GetWindowLongPtrW(h, GWLP_USERDATA); }

int aesw_window_state(int h)                /* AESXCL's WindowState: 0 normal, 1 minimized, 2 maximized; -1 no window */
{
    if (!win_ok(h) || !W[h].open)
        return -1;
    return IsIconic(W[h].hwnd) ? 1 : IsZoomed(W[h].hwnd) ? 2 : 0;
}

int aesw_set_window_state(int h, int state)
{
    if (!win_ok(h) || !W[h].open)
        return 0;
    ShowWindow(W[h].hwnd, state == 1 ? SW_MINIMIZE : state == 2 ? SW_MAXIMIZE : SW_RESTORE);
    return 1;                               /* (WM_SIZE: a WM_SIZED comes of it, as of the user's) */
}

/* ---- native components: a window of the system's own inside an AES window (AESXCL's TCodeEdit: Scintilla) ----
 * The component makes its window a child of the AES window's (aesw_window_hwnd: and where that window's work area
 * is on the AES's screen) and keeps it at its control's place.  Its keys are its own, except those it gives the AES
 * (aesw_child_keys: a menu's shortcut, F-keys, Escape), which go to the AES window as if typed there. */
int (*aesw_child_keys)(void *hwnd, unsigned vk, int ks);
/* the native window that has an AES window's keys (its HWND; NULL: the AES itself), asked as it gets them */
void *(*aesw_focus_child)(int wh);
static int g_child_mouse;                   /* the mouse message is a native window's, its own too (aesw_child_mouse) */
static int g_inj_now;                       /* a step of AESW_INJECT is at work: its messages are not the real mouse's */

void *aesw_window_hwnd(int wh, short *wx, short *wy)
{
    if (!win_ok(wh) || !W[wh].open)
        return NULL;
    if (wx)
        *wx = W[wh].work.x;
    if (wy)
        *wy = W[wh].work.y;
    return W[wh].hwnd;
}

/* a message to the program, as the AES sends one (a native component's news: AESXCL's AX_WM_NATIVE) */
void aesw_post(short type, int wh, short a, short b, short c, short d)
{
    post_msg(type, wh, (struct rect){ a, b, c, d });
}

static int scripted(void);
/* the real mouse is not a scripted program's (AESW_INJECT) */
int aesw_mouse_off(void) { return scripted() && !g_inj_now; }

/* the mouse on a native window: the AES's too (its events, the mouse's place), the capture and the focus stay there */
void aesw_child_mouse(void *child, unsigned m, uintptr_t wp, intptr_t lp)
{
    HWND root = GetAncestor((HWND)child, GA_ROOT);
    if (!root || root == (HWND)child)
        return;
    if (m != WM_MOUSEWHEEL && m != WM_MOUSEHWHEEL) {
        POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
        MapWindowPoints((HWND)child, root, &p, 1);
        lp = MAKELPARAM(p.x, p.y);
    }
    g_child_mouse++;
    SendMessageW(root, m, wp, lp);
    g_child_mouse--;
}

/* a key for a native child: 1 when the AES should have it (the message retargeted to the AES window) */
static int child_key(MSG *m)
{
    if (!aesw_child_keys || (m->message != WM_KEYDOWN && m->message != WM_SYSKEYDOWN))
        return 0;
    HWND root = GetAncestor(m->hwnd, GA_ROOT);
    if (!root || root == m->hwnd || !win_ok(hwnd_handle(root)))
        return 0;
    if (!aesw_child_keys(m->hwnd, (unsigned)m->wParam, kstate_now()))
        return 0;
    m->hwnd = root;
    return 1;
}

static void mouse_at(HWND hw, LPARAM lp)
{
    POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
    ClientToScreen(hw, &p);
    g_mx = (short)(p.x - g_ox);
    g_my = (short)(p.y - g_oy);
    if (G) {
        G->mx = g_mx;
        G->my = g_my;
        G->mbutton = g_mb;
    }
}

static const struct { WORD vk; WORD word; } special[] = {
    { VK_F1, 0x3B00 }, { VK_F2, 0x3C00 }, { VK_F3, 0x3D00 }, { VK_F4, 0x3E00 }, { VK_F5, 0x3F00 },
    { VK_F6, 0x4000 }, { VK_F7, 0x4100 }, { VK_F8, 0x4200 }, { VK_F9, 0x4300 }, { VK_F10, 0x4400 },
    { VK_UP, 0x4800 }, { VK_DOWN, 0x5000 }, { VK_LEFT, 0x4B00 }, { VK_RIGHT, 0x4D00 },
    { VK_HOME, 0x4700 }, { VK_END, 0x4F00 }, { VK_PRIOR, 0x4900 }, { VK_NEXT, 0x5100 },
    { VK_INSERT, 0x5200 }, { VK_DELETE, 0x537F }, { VK_HELP, 0x6200 }, { VK_F11, 0x5700 }, { VK_F12, 0x5800 },
};

/* a test's script (AESW_INJECT) drives the mouse: the real one is not heard meanwhile, or a hand on it (or a
 * window going by under the cursor) moves the script's drags */
static int scripted(void)
{
    static int s = -1;
    if (s < 0) {
        const char *e = getenv("AESW_INJECT");
        s = e && *e;
    }
    return s;
}

static LRESULT CALLBACK wproc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
    int h = hwnd_handle(hw);
    if (scripted() && !g_child_mouse && ((m >= WM_MOUSEMOVE && m <= WM_MBUTTONDBLCLK) || m == WM_MOUSEWHEEL || m == WM_MOUSEHWHEEL))
        return 0;
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hw, &ps);
        struct rect src = { 0, 0, 0, 0 };
        if (win_ok(h) && W[h].open)
            src = W[h].work;
        else if (h >= OVL_BASE && h < OVL_BASE + OMAX)
            src = O[h - OVL_BASE].r;
        if (src.w > 0)
            BitBlt(dc, ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right - ps.rcPaint.left,
                   ps.rcPaint.bottom - ps.rcPaint.top, g_dc, src.x + ps.rcPaint.left, src.y + ps.rcPaint.top, SRCCOPY);
        EndPaint(hw, &ps);
        return 0;
    }
    case WM_COMMAND:
        if (HIWORD(wp) == 0 && lp == 0)       /* a menu item: MN_SELECTED */
            menu_chosen(LOWORD(wp));
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && g_over) {
            SetCursor(g_over);
            return TRUE;
        }
        if (LOWORD(lp) == HTCLIENT && g_cursor) {
            SetCursor(g_cursor);
            return TRUE;
        }
        break;
    case WM_MOUSEACTIVATE:
        if (h >= OVL_BASE && O[h - OVL_BASE].kind == 1)
            return MA_NOACTIVATE;           /* a pop-up takes the mouse, not the focus */
        break;
    case WM_NCHITTEST: {                    /* the status bar's grip: the window's corner */
        LRESULT at = DefWindowProcW(hw, m, wp, lp);
        if (at == HTCLIENT && win_ok(h) && W[h].foot && W[h].grip && (W[h].kind & AES_SIZER) && !IsZoomed(hw)) {
            RECT c;
            POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
            GetClientRect(hw, &c);
            ScreenToClient(hw, &p);
            if (p.x >= c.right - GetSystemMetrics(SM_CXVSCROLL) && p.y >= c.bottom - W[h].foot)
                return HTBOTTOMRIGHT;
        }
        return at;
    }
    case WM_CLOSE:
        if (win_ok(h))
            post_msg(AM_CLOSED, h, (struct rect){ 0, 0, 0, 0 });
        return 0;                           /* the program closes it with wind_close */
    case WM_ACTIVATE:
        if (LOWORD(wp) != WA_INACTIVE && win_ok(h) && W[h].open && (norder == 0 || order[0] != h)) {
            order_top(h);
            post_msg(AM_NEWTOP, h, (struct rect){ 0, 0, 0, 0 });
        }
        if (LOWORD(wp) != WA_INACTIVE && win_ok(h) && aesw_focus_child && aesw_focus_child(h))
            SetFocus((HWND)aesw_focus_child(h));
        return 0;
    case WM_SETFOCUS: {
        HWND ch = aesw_focus_child && win_ok(h) ? (HWND)aesw_focus_child(h) : NULL;
        if (ch)
            SetFocus(ch);
        return 0;
    }
    case WM_SIZE:
        if (win_ok(h) && W[h].open && wp != SIZE_MINIMIZED) {
            struct rect *told = &W[h].told;
            if (W[h].foot)
                place_bars(&W[h]);
            sync_rects(h);
            if (told->w != W[h].work.w || told->h != W[h].work.h) {
                told->w = W[h].work.w, told->h = W[h].work.h;
                if (!g_quiet)
                    post_msg(AM_SIZED, h, W[h].cur);
                post_redraw(h, W[h].work);
            }
        }
        return 0;
    case WM_MOVE:
        if (win_ok(h) && W[h].open) {
            struct rect was = W[h].told, seen = W[h].work;
            sync_rects(h);
            if (was.x != W[h].work.x || was.y != W[h].work.y) {
                W[h].told.x = W[h].work.x, W[h].told.y = W[h].work.y;
                /* the pixels go with the window: copied across the framebuffer, then the program is told */
                if (seen.x != was.x || seen.y != was.y)
                    post_redraw(h, W[h].work);  /* (it may have drawn at the new place already) */
                else
                    BitBlt(g_dc, W[h].work.x, W[h].work.y, was.w, was.h, g_dc, was.x, was.y, SRCCOPY);
                if (!g_quiet)
                    post_msg(AM_MOVED, h, W[h].cur);
                InvalidateRect(hw, NULL, FALSE);
            }
        }
        return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        if (!g_child_mouse && GetFocus() != hw && IsChild(hw, GetFocus()))
            SetFocus(hw);                   /* a click beside a native component: the keys the AES's again */
        mouse_at(hw, lp);
        if (!g_child_mouse)
            SetCapture(hw);
        g_mb |= 1;
        post_button(g_mb, (short)(m == WM_LBUTTONDBLCLK ? 2 : 1));   /* GEM's clicks: 2 the second of a double click */
        return 0;
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
        if (!g_child_mouse && GetFocus() != hw && IsChild(hw, GetFocus()))
            SetFocus(hw);
        mouse_at(hw, lp);
        if (!g_child_mouse)
            SetCapture(hw);
        g_mb |= 2;
        post_button(g_mb, 1);
        return 0;
    case WM_LBUTTONUP:
        mouse_at(hw, lp);
        g_mb &= ~1;
        post_button(g_mb, 1);
        if (!g_mb && !g_child_mouse)
            ReleaseCapture();
        return 0;
    case WM_RBUTTONUP:
        mouse_at(hw, lp);
        g_mb &= ~2;
        post_button(g_mb, 1);
        if (!g_mb && !g_child_mouse)
            ReleaseCapture();
        return 0;
    case WM_MOUSEMOVE:
        mouse_at(hw, lp);
        return 0;
    case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: {
        /* the wheel: GemX's WM_WHEEL (XaAES's number, 345): msg[4], msg[5] the mouse, msg[6] the keyboard's state
         * (0x100: the horizontal wheel), msg[7] the lines (Windows's 120 a notch, 3 lines a notch), down/right + */
        if (!win_ok(h))
            return 0;
        int px = (short)LOWORD(lp), py = (short)HIWORD(lp);   /* screen coordinates */
        int d = (short)HIWORD(wp), lines = -d * 3 / 120;
        if (m == WM_MOUSEHWHEEL)
            lines = -lines;
        if (!lines)
            lines = d > 0 ? -1 : 1;
        post_msg(345, h, (struct rect){ (short)(px - g_ox), (short)(py - g_oy), 0, 0 });
        short *wm = mq[(mq_head + mq_len - 1) % MQ].w;
        wm[6] = (short)(kstate_now() | (m == WM_MOUSEHWHEEL ? 0x100 : 0));
        wm[7] = (short)lines;
        return 0;
    }
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        for (size_t k = 0; k < sizeof(special) / sizeof(special[0]); k++)
            if (special[k].vk == wp) {
                post_key(special[k].word, 0);
                return 0;
            }
        break;                              /* a character: WM_CHAR follows */
    case WM_CHAR: case WM_SYSCHAR: {
        unsigned scan = (unsigned)(lp >> 16) & 0xFF;
        uint32_t uc = (uint32_t)wp;
        static uint32_t high;               /* a character in two halves (an emoji): one */
        if (uc >= 0xD800 && uc < 0xDC00) {
            high = uc;
            return 0;
        }
        if (uc >= 0xDC00 && uc < 0xE000) {
            if (!high)
                return 0;
            uc = 0x10000 + ((high - 0xD800) << 10) + (uc - 0xDC00);
        }
        high = 0;
        post_key((uint16_t)(scan << 8 | (uc < 0x80 ? uc : 0x7F)), uc);
        return 0;
    }
    case WM_HSCROLL: case WM_VSCROLL: {
        if (!win_ok(h))
            return 0;
        int horz = m == WM_HSCROLL, code = LOWORD(wp);
        struct rect r = { 0, 0, 0, 0 };
        int arrow = -1;
        switch (code) {
        case SB_PAGEUP:    arrow = horz ? 4 : 0; break;
        case SB_PAGEDOWN:  arrow = horz ? 5 : 1; break;
        case SB_LINEUP:    arrow = horz ? 6 : 2; break;
        case SB_LINEDOWN:  arrow = horz ? 7 : 3; break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION: {
            post_msg(horz ? AM_HSLID : AM_VSLID, h, r);
            mq[(mq_head + mq_len - 1) % MQ].w[4] = (short)HIWORD(wp);
            return 0;
        }
        }
        if (arrow >= 0) {
            post_msg(AM_ARROWED, h, r);
            mq[(mq_head + mq_len - 1) % MQ].w[4] = (short)arrow;
        }
        return 0;
    }
    }
    return DefWindowProcW(hw, m, wp, lp);
}

static void class_init(void)
{
    static int done;
    if (done)
        return;
    done = 1;
    WNDCLASSW wc;
    memset(&wc, 0, sizeof(wc));
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = wproc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = CLASS;
    RegisterClassW(&wc);
}

static void to_wide(const char *s, wchar_t *out, int n)
{
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, out, n))
        MultiByteToWideChar(CP_ACP, 0, s, -1, out, n);
}

/* ---- the message loop ---- */
static int g_quit;

/* wind_update's BEG_UPDATE..END_UPDATE: a program draws a window's rectangles; what it drew goes to the windows
 * when the last END_UPDATE comes, never halfway (a form's background filled, its controls not yet: a flicker) */
static int g_upd;
static long g_nflush;                       /* (AESW_STATS: how many times the windows were given what was drawn) */

static void flush_dirty(void)
{
    if (!g_dirty || g_upd > 0)
        return;
    /* the drawn tiles' bounding box */
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
    for (int r = 0; r < g_dirty->rows; r++)
        for (int c = 0; c < g_dirty->cols; c++) {
            uint8_t *t = &g_dirty->tile[r * g_dirty->cols + c];
            if (!*t)
                continue;
            *t = 0;
            if (c * GEM_TILE_W < x0) x0 = c * GEM_TILE_W;
            if (r * GEM_TILE_H < y0) y0 = r * GEM_TILE_H;
            if ((c + 1) * GEM_TILE_W > x1) x1 = (c + 1) * GEM_TILE_W;
            if ((r + 1) * GEM_TILE_H > y1) y1 = (r + 1) * GEM_TILE_H;
        }
    if (x1 < 0)
        return;
    struct rect d = { (short)x0, (short)y0, (short)(x1 - x0), (short)(y1 - y0) };
    for (int k = 0; k < norder + novl; k++) {
        HWND hw = k < norder ? W[order[k]].hwnd : O[k - norder].hwnd;
        struct rect src = k < norder ? W[order[k]].work : O[k - norder].r;
        struct rect i = rect_and(src, d);
        if (rect_empty(i))
            continue;
        RECT rc = { i.x - src.x, i.y - src.y, i.x - src.x + i.w, i.y - src.y + i.h };
        InvalidateRect(hw, &rc, FALSE);
        UpdateWindow(hw);
        g_nflush++;
    }
}

/* ---- overlays ---- */
static void ovl_open(int kind, struct rect r)
{
    if (novl == OMAX)
        return;
    class_init();
    HWND owner = norder ? W[order[0]].hwnd : NULL;
    DWORD ex = WS_EX_TOOLWINDOW | (kind ? WS_EX_NOACTIVATE | WS_EX_TOPMOST : 0);
    HWND hw = CreateWindowExW(ex, CLASS, L"", WS_POPUP, r.x + g_ox, r.y + g_oy, r.w, r.h, owner, NULL,
                              GetModuleHandleW(NULL), NULL);
    struct ovl *o = &O[novl];
    o->hwnd = hw;
    o->r = r;
    o->kind = kind;
    SetWindowLongPtrW(hw, GWLP_USERDATA, OVL_BASE + novl);
    novl++;
    if (kind == 0) {                        /* modal: the program's windows wait */
        for (int i = 0; i < norder; i++)
            EnableWindow(W[order[i]].hwnd, FALSE);
        ShowWindow(hw, SW_SHOW);
        SetForegroundWindow(hw);
        SetFocus(hw);
    } else {
        ShowWindow(hw, SW_SHOWNOACTIVATE);
    }
}

static void ovl_close(void)
{
    if (!novl)
        return;
    struct ovl *o = &O[--novl];
    int modal = 0;
    for (int k = 0; k < novl; k++)
        modal |= O[k].kind == 0;
    if (o->kind == 0 && !modal) {           /* the windows back before the dialog goes, so the focus stays ours */
        for (int i = 0; i < norder; i++)
            EnableWindow(W[order[i]].hwnd, TRUE);
        if (norder)
            SetForegroundWindow(W[order[0]].hwnd);
    }
    /* a press on it (a drop-down list's row) still held: the capture to the top window, so the release comes to
     * the AES (else to the window under the mouse -- a native child, Scintilla's -- and the button stays down) */
    if (g_mb && GetCapture() == o->hwnd && norder)
        SetCapture(W[order[0]].hwnd);
    DestroyWindow(o->hwnd);
    o->hwnd = NULL;
    for (int i = 0; i < norder; i++)        /* what was under it, shown again */
        InvalidateRect(W[order[i]].hwnd, NULL, FALSE);
}

static void inject_tick(void);
static void scrap_tick(void);
static void scrap_to_clip(void);
static void start_file_answer(const char *path);
static void start_dlg_answer(int id);

extern int aesw_find_message(void *msg);     /* (dialogs_win.c) */
extern void aesw_find_answer(int id, const char *text);

static void pump(void)
{
    MSG m;
    inject_tick();
    scrap_tick();
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
        if (m.message == WM_QUIT) {
            g_quit = 1;
            return;
        }
        if (aesw_find_message(&m))
            continue;
        child_key(&m);                      /* a native child's key the AES should have: retargeted */
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}

void aesw_pump(void)
{
    pump();
    flush_dirty();
}

/* an evnt_multi's answer, if what it waits for has come: the events in intout, a message in the slot's data */
static int try_multi(struct gem_slot *s)
{
    short *in = s->intin, flags = in[0], ev = 0;
    s->intout[1] = g_mx; s->intout[2] = g_my; s->intout[3] = g_mb; s->intout[4] = kstate_now();
    s->intout[5] = 0; s->intout[6] = 0;
    /* a menu's item or the closer waits for the keys typed before it (they all waited while the program was busy) */
    int keys_first = (flags & AES_MU_KEYBD) && kq_len && mq_len && mq[mq_head].seq &&
                     (int32_t)(mq[mq_head].seq - kq[kq_head].seq) > 0;
    if ((flags & AES_MU_MESAG) && mq_len && !keys_first) {
        memcpy(s->data, mq[mq_head].w, 16);
        mq_head = (mq_head + 1) % MQ;
        mq_len--;
        ev |= AES_MU_MESAG;
    }
    if ((flags & AES_MU_KEYBD) && kq_len) {
        s->intout[5] = (short)kq[kq_head].word;
        s->ukey = kq[kq_head].uc;
        s->ukey_word = (int16_t)kq[kq_head].word;
        s->intout[4] = kq[kq_head].kstate;
        kq_head = (kq_head + 1) % KQ;
        kq_len--;
        ev |= AES_MU_KEYBD;
    }
    if (flags & AES_MU_BUTTON) {
        short mask = in[2], want = in[3];
        /* bit 8 of the clicks (TOS 4's, MagiC's, GemX's AES): the buttons NOT in the state -- with 3, 0 any pressed */
        int any = (in[1] & 0x100) != 0;
#define BQ_MATCH(st) (any ? ((st) & mask) != (want & mask) : ((st) & mask) == (want & mask))
        while (bq_len && !BQ_MATCH(bq[bq_head].state)) {     /* a change that is not the one asked for */
            bq_head = (bq_head + 1) % BQ;
            bq_len--;
        }
        if (bq_len && (flags & AES_MU_KEYBD) && kq_len && (int32_t)(bq[bq_head].seq - kq[kq_head].seq) > 0) {
            /* a key typed before it waits: the key first, the button in the next answer */
        } else if (bq_len) {
            s->intout[1] = bq[bq_head].x; s->intout[2] = bq[bq_head].y;
            s->intout[3] = bq[bq_head].state; s->intout[6] = bq[bq_head].clicks;
            bq_head = (bq_head + 1) % BQ;
            bq_len--;
            ev |= AES_MU_BUTTON;
        } else if (BQ_MATCH(g_mb)) {      /* the buttons are in that state already */
            s->intout[6] = 1;
            ev |= AES_MU_BUTTON;
        }
    }
    for (int k = 0; k < 2; k++) {
        int bit = k ? AES_MU_M2 : AES_MU_M1;
        if (!(flags & bit))
            continue;
        const short *r = in + 4 + 5 * k;
        int inside = g_mx >= r[1] && g_mx < r[1] + r[3] && g_my >= r[2] && g_my < r[2] + r[4];
        if (inside != (r[0] != 0))
            ev |= bit;
    }
    if ((flags & AES_MU_TIMER) && (int64_t)GetTickCount64() >= s->deadline)
        ev |= AES_MU_TIMER;
    s->intout[0] = ev;
    return ev != 0;
}

/* ---- the calls ---- */
static short *in_of(struct gem_slot *s) { return s->intin; }

void aesw_desk_work(short *x, short *y, short *w, short *h)
{
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    *x = (short)(wa.left - g_ox), *y = (short)(wa.top - g_oy);
    *w = (short)(wa.right - wa.left), *h = (short)(wa.bottom - wa.top);
}

static void do_wind_get(struct gem_slot *s)
{
    short *in = in_of(s), *o = s->intout;
    int h = in[0], f = in[1];
    static struct rect list[64];
    static int nlist, ilist;
    o[0] = 1;
    o[1] = o[2] = o[3] = o[4] = 0;
    if (h == 0) {               /* the desktop: Windows's work area (the main monitor's, less the task bar) */
        RECT wa;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        struct rect d = { (short)(wa.left - g_ox), (short)(wa.top - g_oy), (short)(wa.right - wa.left), (short)(wa.bottom - wa.top) };
        switch (f) {
        case AWF_WORKXYWH: case AWF_CURRXYWH: case AWF_FULLXYWH: case AWF_PREVXYWH: case AWF_FIRSTXYWH:
            o[1] = d.x; o[2] = d.y; o[3] = d.w; o[4] = d.h;
            break;
        case AWF_NEXTXYWH:
            break;
        case AWF_STATUSBAR:
            o[1] = 2;
            break;
        case AWF_TOP:
            o[1] = norder ? order[0] : 0;
            break;
        default:
            break;
        }
        return;
    }
    if (!win_ok(h)) {
        o[0] = 0;
        return;
    }
    struct win *w = &W[h];
    if (w->open)
        sync_rects(h);
    switch (f) {
    case AWF_KIND:     o[1] = (short)w->kind; break;
    case AWF_WORKXYWH: o[1] = w->work.x; o[2] = w->work.y; o[3] = w->work.w; o[4] = w->work.h; break;
    case AWF_CURRXYWH: o[1] = w->cur.x; o[2] = w->cur.y; o[3] = w->cur.w; o[4] = w->cur.h; break;
    case AWF_PREVXYWH: o[1] = w->prev.x; o[2] = w->prev.y; o[3] = w->prev.w; o[4] = w->prev.h; break;
    case AWF_FULLXYWH: o[1] = w->full.x; o[2] = w->full.y; o[3] = w->full.w; o[4] = w->full.h; break;
    case AWF_HSLIDE:   o[1] = (short)w->hsl; break;
    case AWF_VSLIDE:   o[1] = (short)w->vsl; break;
    case AWF_HSLSIZE:  o[1] = (short)w->hsz; break;
    case AWF_VSLSIZE:  o[1] = (short)w->vsz; break;
    case AWF_TOP:      o[1] = norder ? order[0] : 0; break;
    case AWF_BOTTOM:   o[1] = norder ? order[norder - 1] : 0; break;
    case AWF_OWNER:    o[1] = 1; break;
    case AWF_FIRSTXYWH:
        nlist = w->open ? vis_rects(h, list, 64) : 0;
        ilist = 0;
        /* fall through */
    case AWF_NEXTXYWH:
        if (ilist < nlist) {
            struct rect r = list[ilist++];
            o[1] = r.x; o[2] = r.y; o[3] = r.w; o[4] = r.h;
        }
        break;
    default:
        break;
    }
}

static void set_scroll(int h)
{
    struct win *w = &W[h];
    if (!w->hwnd)
        return;
    for (int horz = 0; horz < 2; horz++) {
        int pos = horz ? w->hsl : w->vsl, size = horz ? w->hsz : w->vsz;
        SCROLLINFO si;
        memset(&si, 0, sizeof(si));
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
        si.nMin = 1;
        si.nMax = 1000;
        si.nPage = size > 0 ? (UINT)size : 1;
        si.nPos = 1 + pos * (1000 - (int)si.nPage) / 1000;
        if (w->foot) {
            si.fMask |= SIF_DISABLENOSCROLL;
            if (w->bar[horz])
                SetScrollInfo(w->bar[horz], SB_CTL, &si, TRUE);
        } else
            SetScrollInfo(w->hwnd, horz ? SB_HORZ : SB_VERT, &si, TRUE);
    }
}

static void do_wind_set(struct gem_slot *s)
{
    short *in = in_of(s);
    int h = in[0], f = in[1];
    s->intout[0] = 1;
    if (h == 0 || !win_ok(h))
        return;
    struct win *w = &W[h];
    switch (f) {
    case AWF_NAME: case AWF_INFO: {
        char *dst = f == AWF_NAME ? w->name : w->info;
        size_t n = (size_t)s->ndata < 127 ? (size_t)s->ndata : 127;
        memcpy(dst, s->data, n);
        dst[n] = 0;
        if (f == AWF_NAME && w->hwnd) {
            wchar_t ws[256];
            to_wide(dst, ws, 256);
            SetWindowTextW(w->hwnd, ws);
        }
        break;
    }
    case AWF_CURRXYWH:
        w->prev = w->cur;
        if (w->hwnd && w->open)
        {
            g_quiet++;
            SetWindowPos(w->hwnd, NULL, in[2] + g_ox, in[3] + g_oy, in[4], in[5] + w->extra, SWP_NOZORDER | SWP_NOACTIVATE);
            g_quiet--;
        }
        else
            w->cur = (struct rect){ in[2], in[3], in[4], in[5] };
        if (w->open)
            sync_rects(h);
        break;
    case AWF_FULLXYWH:
        w->full = (struct rect){ in[2], in[3], in[4], in[5] };
        break;
    case AWF_HSLIDE: w->hsl = in[2]; set_scroll(h); break;
    case AWF_VSLIDE: w->vsl = in[2]; set_scroll(h); break;
    case AWF_HSLSIZE: w->hsz = in[2]; set_scroll(h); break;
    case AWF_VSLSIZE: w->vsz = in[2]; set_scroll(h); break;
    case AWF_STATUSBAR:                     /* its height (0 none), its grip */
        w->foot = in[2] > 0 ? in[2] : 0, w->grip = in[3];
        if (w->hwnd) {
            DWORD st = (DWORD)GetWindowLongPtrW(w->hwnd, GWL_STYLE), bars = WS_HSCROLL | WS_VSCROLL;
            g_quiet++;
            SetWindowLongPtrW(w->hwnd, GWL_STYLE, (LONG_PTR)((st & ~bars) | (style_of(kind_now(w)) & bars)));
            SetWindowPos(w->hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            place_bars(w);
            g_quiet--;
            set_scroll(h);
            sync_rects(h);
            post_redraw(h, w->work);
        }
        break;
    case AWF_TOP:
        if (w->open) {
            order_top(h);
            SetForegroundWindow(w->hwnd);
            BringWindowToTop(w->hwnd);
        }
        break;
    case AWF_BOTTOM:                        /* under the others; the next one on top then */
        if (w->open) {
            order_bottom(h);
            SetWindowPos(w->hwnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            if (order[0] != h)
                SetForegroundWindow(W[order[0]].hwnd);
        }
        break;
    default:
        break;
    }
}

static void close_win(int h)
{
    struct win *w = &W[h];
    if (!w->open)
        return;
    w->open = 0;
    order_remove(h);
    if (w->hwnd) {
        HMENU bar = GetMenu(w->hwnd);
        if (bar) {
            SetMenu(w->hwnd, NULL);
            menu_drop(bar);
        }
        DestroyWindow(w->hwnd);
        w->hwnd = NULL;
        w->bar[0] = w->bar[1] = NULL;       /* (gone with it) */
    }
    if (norder)
        post_redraw(order[0], W[order[0]].work);
}

static void open_win(int h, struct rect outer)
{
    struct win *w = &W[h];
    class_init();
    wchar_t ws[256];
    to_wide(w->name, ws, 256);
    w->hwnd = CreateWindowExW(0, CLASS, ws, style_of(kind_now(w)), outer.x + g_ox, outer.y + g_oy, outer.w, outer.h,
                              NULL, NULL, GetModuleHandleW(NULL), NULL);
    SetWindowLongPtrW(w->hwnd, GWLP_USERDATA, h);
    w->open = 1;
    if (w->foot)
        place_bars(w);
    set_scroll(h);
    sync_rects(h);
    w->prev = w->cur;
    order_top(h);
    if (barred(w->kind)) {
        /* the menu bar takes height from the window, as wind_calc counted it: the window grows to keep its work area */
        g_quiet++;                          /* (wind_open's own: no WM_SIZED) */
        SetMenu(w->hwnd, build_bar());
        SetWindowPos(w->hwnd, NULL, outer.x + g_ox, outer.y + g_oy, outer.w, outer.h, SWP_NOZORDER | SWP_FRAMECHANGED);
        g_quiet--;
        /* wind_calc counted a bar of one line: one that wraps (a narrow window, many titles) takes more, and the
         * window grows by that too */
        RECT fr = { 0, 0, 0, 0 }, cr;
        AdjustWindowRectEx(&fr, style_of(kind_now(w)), TRUE, 0);
        GetClientRect(w->hwnd, &cr);
        int want = outer.h - (fr.bottom - fr.top);
        if (cr.bottom < want) {
            g_quiet++;
            SetWindowPos(w->hwnd, NULL, 0, 0, outer.w, outer.h + (want - cr.bottom), SWP_NOZORDER | SWP_NOMOVE);
            g_quiet--;
        }
        sync_rects(h);
    }
    w->told = w->work;
    ShowWindow(w->hwnd, SW_SHOW);
    SetForegroundWindow(w->hwnd);
    post_redraw(h, w->work);
}

/* gemsys_ask: the call in slot 1, answered at once, or held (state GEM_HELD) for gemsys_wait */
int gemsys_ask(void)
{
    struct gem_slot *s = &G->slot[1];
    short *in = s->intin;
    memset(s->intout, 0, sizeof(s->intout));
    flush_dirty();
    switch (s->op) {
    case 10:                                    /* appl_init */
        memcpy(s->name, s->data, 8);
        s->name[8] = 0;
        s->intout[0] = 1;
        screen_init();
        break;
    case 19:                                    /* appl_exit */
        if (getenv("AESW_STATS"))
            fprintf(stderr, "AESW: %ld window updates\n", g_nflush);
        scrap_to_clip();                        /* a scrap written last, still onto the clipboard */
        for (int h = 1; h < WMAX; h++)
            if (W[h].used) {
                close_win(h);
                W[h].used = 0;
            }
        s->intout[0] = 1;
        break;
    case 13:                                    /* appl_find: this program only */
        s->intout[0] = memcmp(s->data, s->name, 8) == 0 ? 1 : -1;
        break;
    case 11:                                    /* appl_read: held until a message comes */
        if (mq_len) {
            memset(s->data, 0, 16);
            memcpy(s->data, mq[mq_head].w, 16);
            mq_head = (mq_head + 1) % MQ;
            mq_len--;
            s->intout[0] = 1;
            break;
        }
        s->state = GEM_HELD;
        return 0;
    case 12: {                                  /* appl_write: to this program's queue */
        if (s->ndata >= 16 && mq_len < MQ) {
            mq[(mq_head + mq_len) % MQ].seq = 0;
            memcpy(mq[(mq_head + mq_len++) % MQ].w, s->data, 16);
            s->intout[0] = 1;
        }
        break;
    }
    case 25:                                    /* evnt_multi */
        if (in[0] & AES_MU_TIMER)
            s->deadline = (int64_t)GetTickCount64() + (int64_t)(uint16_t)in[14] + ((int64_t)(uint16_t)in[15] << 16);
        pump();
        if (try_multi(s))
            break;
        s->state = GEM_HELD;
        return 0;
    case 51:                                    /* form_dial(FMD_FINISH): the area drawn again */
        for (int i = 0; i < norder; i++)
            post_redraw(order[i], (struct rect){ in[0], in[1], in[2], in[3] });
        s->intout[0] = 1;
        break;
    case 100: {                                 /* wind_create(kind, full rect) */
        s->intout[0] = -1;
        for (int h = 1; h < WMAX; h++)
            if (!W[h].used) {
                memset(&W[h], 0, sizeof(W[h]));
                W[h].used = 1;
                W[h].kind = in[0];
                W[h].full = (struct rect){ in[1], in[2], in[3], in[4] };
                W[h].hsz = W[h].vsz = 1000;
                s->intout[0] = (short)h;
                break;
            }
        break;
    }
    case 101:                                   /* wind_open(h, outer rect) */
        if (win_ok(in[0]) && !W[in[0]].open) {
            open_win(in[0], (struct rect){ in[1], in[2], in[3], in[4] });
            s->intout[0] = 1;
        }
        break;
    case 102:                                   /* wind_close */
        s->intout[0] = win_ok(in[0]) && W[in[0]].open;
        if (s->intout[0])
            close_win(in[0]);
        break;
    case 103:                                   /* wind_delete */
        s->intout[0] = win_ok(in[0]);
        if (s->intout[0]) {
            close_win(in[0]);
            W[in[0]].used = 0;
        }
        break;
    case 104: do_wind_get(s); break;
    case 105: do_wind_set(s); break;
    case 106:                                   /* wind_find(x, y) */
        for (int i = 0; i < norder; i++) {
            struct rect c = W[order[i]].cur;
            if (in[0] >= c.x && in[0] < c.x + c.w && in[1] >= c.y && in[1] < c.y + c.h) {
                s->intout[0] = order[i];
                break;
            }
        }
        break;
    case 107:                                   /* wind_update: BEG_UPDATE (1) and END_UPDATE (0) counted */
        if ((in[0] & 0xFF) == 1)
            g_upd++;
        else if ((in[0] & 0xFF) == 0 && g_upd > 0 && --g_upd == 0)
            flush_dirty();
        s->intout[0] = 1;
        break;
    case 109:                                   /* wind_new */
        for (int h = 1; h < WMAX; h++)
            if (W[h].used) {
                close_win(h);
                W[h].used = 0;
            }
        s->intout[0] = 1;
        break;
    case 30:                                    /* menu_bar(mode): the copy is libaes's shared "GEM MENU 01" */
        if (in[0] == -1) {                      /* MENU_INQUIRE: this program's, if it has one */
            s->intout[0] = g_menu_on ? 1 : -1;
            break;
        }
        if (!g_copy)
            g_copy = gemsys_shm_open("GEM MENU 01", NULL);
        g_menu_on = in[0] != 0 && g_copy != NULL;
        menu_attach_all();
        s->intout[0] = 1;
        break;
    case 35:                                    /* menu_register: the accessory's name; this program's ap_id */
        s->intout[0] = 1;
        break;
    case 150:                                   /* (AESXCL) the screen drawn in no window: an overlay */
        flush_dirty();
        ovl_open(in[0], (struct rect){ in[1], in[2], in[3], in[4] });
        s->intout[0] = 1;
        break;
    case 151:                                   /* (AESXCL) the overlay gone, what was under it back */
        ovl_close();
        s->intout[0] = 1;
        break;
    default:
        s->intout[0] = 0;
        break;
    }
    s->state = GEM_ANSWERED;
    return 0;
}

/* gemsys_wait: a held call's answer, the messages run meanwhile */
int gemsys_wait(void)
{
    struct gem_slot *s = &G->slot[1];
    for (;;) {
        pump();
        if (g_quit)
            return -1;
        flush_dirty();
        int done = 0;
        if (s->op == 25)
            done = try_multi(s);
        else if (s->op == 11 && mq_len) {
            memset(s->data, 0, 16);
            memcpy(s->data, mq[mq_head].w, 16);
            mq_head = (mq_head + 1) % MQ;
            mq_len--;
            s->intout[0] = 1;
            done = 1;
        }
        if (done) {
            s->state = GEM_ANSWERED;
            return 0;
        }
        DWORD to = 20;
        if (s->op == 25 && (s->intin[0] & AES_MU_TIMER)) {
            int64_t left = s->deadline - (int64_t)GetTickCount64();
            if (left < 0)
                left = 0;
            if (left < to)
                to = (DWORD)left;
        }
        MsgWaitForMultipleObjects(0, NULL, FALSE, to, QS_ALLINPUT);
    }
}

struct gem_state *gemsys_gem(int *slot)
{
    if (!G) {
        G = calloc(1, sizeof(*G));
        memcpy(G->magic, GEM_MAGIC, sizeof(G->magic));
        G->size = sizeof(*G);
        screen_init();
        G->width = (uint32_t)g_sw;
        G->height = (uint32_t)g_sh;
        g_main_thread = GetCurrentThreadId();
    }
    if (slot)
        *slot = 1;
    return G;
}

/* libvdi asked for a cursor change (v_hide_c, v_show_c, vsc_form: cur_seq counted up) and waits for cur_done.
 * The cursor is Windows's own: the change is acknowledged at once.  (The shape, cur_form, comes later.) */
/* the AES's mouse form (vsc_form's 37 words: hot spot, planes, colours, mask, data) as a Windows cursor:
 * data black, mask without data white, the rest transparent */
static void cursor_update(void)
{
    if (!G || G->form_seq == g_form_seq)
        return;
    g_form_seq = G->form_seq;
    const int16_t *f = G->cur_form;
    BYTE andm[128], xorm[128];
    memset(andm, 0xFF, sizeof(andm));
    memset(xorm, 0, sizeof(xorm));
    for (int y = 0; y < 16; y++) {
        uint16_t m = (uint16_t)f[5 + y], d = (uint16_t)f[21 + y];
        uint16_t a = (uint16_t)~(m | d), x = (uint16_t)(m & ~d);
        andm[y * 4] = (BYTE)(a >> 8);
        andm[y * 4 + 1] = (BYTE)a;
        xorm[y * 4] = (BYTE)(x >> 8);
        xorm[y * 4 + 1] = (BYTE)x;
    }
    HCURSOR c = CreateCursor(GetModuleHandleW(NULL), f[0] & 15, f[1] & 15, 32, 32, andm, xorm);
    if (!c)
        return;
    if (g_cursor)
        DestroyCursor(g_cursor);
    g_cursor = c;
    SetCursor(c);
}

/* AESXCL's trace (ax_trace.c): the window's menu bar, NULL none */
void *aesw_has_menu(void *hwnd)
{
    return hwnd ? (void *)GetMenu((HWND)hwnd) : NULL;
}

/* AESXCL's (ax_form.c): the control's own cursor (AX_CR*), Windows's; 0 the AES's mouse form again */
static LPCTSTR cursor_id(int which)
{
    static const struct { int cr; LPCTSTR id; } t[] = {     /* AX_CR* (the VCL's numbers) */
        { -3, IDC_CROSS }, { -4, IDC_IBEAM }, { -6, IDC_SIZENESW }, { -7, IDC_SIZENS }, { -8, IDC_SIZENWSE },
        { -9, IDC_SIZEWE }, { -10, IDC_UPARROW }, { -11, IDC_WAIT }, { -12, IDC_HAND }, { -13, IDC_NO }, { -14, IDC_SIZEWE }, { -15, IDC_SIZENS },
        { -18, IDC_NO }, { -19, IDC_APPSTARTING }, { -20, IDC_HELP }, { -21, IDC_HAND }, { -22, IDC_SIZEALL } };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++)
        if (t[i].cr == which)
            return t[i].id;
    return IDC_ARROW;
}

/* a program's own pointer over the AES's; NULL the AES's again */
void aesw_cursor_shape(void *hcursor)
{
    g_over = hcursor;
    SetCursor(g_over ? g_over : g_cursor ? g_cursor : LoadCursor(NULL, IDC_ARROW));
}

void *aesw_cursor_of(int which) { return LoadCursor(NULL, cursor_id(which)); }

void aesw_cursor(int which)
{
    aesw_cursor_shape(which ? aesw_cursor_of(which) : NULL);
}

void *aesw_cursor_new(const uint32_t *argb, int w, int h, int hotx, int hoty)
{
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 } };
    void *bits = NULL;
    BYTE *none = calloc((size_t)(w + 15) / 16 * 2, (size_t)h);
    HBITMAP color = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0), mask = CreateBitmap(w, h, 1, 1, none);
    if (bits)
        memcpy(bits, argb, (size_t)w * (size_t)h * 4);
    ICONINFO ii = { FALSE, (DWORD)(hotx < 0 ? 0 : hotx), (DWORD)(hoty < 0 ? 0 : hoty), mask, color };
    HCURSOR c = bits && mask ? CreateIconIndirect(&ii) : NULL;
    if (color)
        DeleteObject(color);
    if (mask)
        DeleteObject(mask);
    free(none);
    return c;
}

void aesw_cursor_free(void *hcursor)
{
    if (hcursor && hcursor != g_over)
        DestroyCursor(hcursor);
}

void gemsys_wake(void)
{
    if (G) {
        G->cur_done = G->cur_seq;
        cursor_update();
    }
}

const char *gemsys_own_path(void)
{
    static char path[MAX_PATH];
    if (!path[0])
        GetModuleFileNameA(NULL, path, sizeof(path));
    return path;
}

/* ---- named shared memory, within the one process (libaes's menu copy, "GEM MENU 01") ---- */
static struct { char name[32]; void *p; size_t size; } shm[8];

void *gemsys_shm_create(const char *name, size_t size)
{
    for (int k = 0; k < 8; k++)
        if (shm[k].p && !strcmp(shm[k].name, name))
            return NULL;                        /* taken */
    for (int k = 0; k < 8; k++)
        if (!shm[k].p) {
            shm[k].p = calloc(1, size);
            shm[k].size = size;
            snprintf(shm[k].name, sizeof(shm[k].name), "%s", name);
            return shm[k].p;
        }
    return NULL;
}

void *gemsys_shm_open(const char *name, size_t *size)
{
    for (int k = 0; k < 8; k++)
        if (shm[k].p && !strcmp(shm[k].name, name)) {
            if (size)
                *size = shm[k].size;
            return shm[k].p;
        }
    return NULL;
}

void gemsys_shm_close(void *addr) { (void)addr; }

/* ---- the file selector: Windows's own ---- */
static void to_utf8(const wchar_t *w, char *out, int n)
{
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL))
        out[0] = 0;
}

/* GEM's path is a folder and a pattern ("C:\SRC\*.C"), its file a name: the chosen ones back in them.  A path
 * longer than GEM's 128 bytes comes back in its short (8.3) form. */
short aes_fsel_exinput(char *path, char *file, short *button, const char *label)
{
    char dir[MAX_PATH] = "", pat[64] = "*.*";
    const char *slash = NULL;
    for (const char *p = path ? path : ""; *p; p++)
        if (*p == '\\' || *p == '/')
            slash = p;
    if (slash) {
        snprintf(dir, sizeof(dir), "%.*s", (int)(slash - path), path);
        if (slash[1])
            snprintf(pat, sizeof(pat), "%s", slash + 1);
    }
    wchar_t wdir[MAX_PATH], wpat[64], wfile[MAX_PATH] = L"", wtitle[128] = L"", filter[160];
    to_wide(dir, wdir, MAX_PATH);
    to_wide(pat, wpat, 64);
    if (file && *file)
        to_wide(file, wfile, MAX_PATH);
    if (label)
        to_wide(label, wtitle, 128);
    int n = swprintf(filter, 150, L"%ls", wpat) + 1;    /* "pattern\0pattern\0All files\0*.*\0\0" */
    n += swprintf(filter + n, 150 - n, L"%ls", wpat) + 1;
    n += swprintf(filter + n, 150 - n, L"All files") + 1;
    n += swprintf(filter + n, 150 - n, L"*.*") + 1;
    filter[n] = 0;
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = norder ? W[order[0]].hwnd : NULL;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = wfile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrInitialDir = wdir[0] ? wdir : NULL;
    ofn.lpstrTitle = wtitle[0] ? wtitle : NULL;
    ofn.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    BOOL ok = GetOpenFileNameW(&ofn);
    if (button)
        *button = ok ? 1 : 0;
    if (ok) {
        wchar_t shortp[MAX_PATH];
        char full[MAX_PATH * 3];
        to_utf8(wfile, full, sizeof(full));
        if (strlen(full) > 120 && GetShortPathNameW(wfile, shortp, MAX_PATH))
            to_utf8(shortp, full, sizeof(full));
        char *s = strrchr(full, '\\');
        if (s && path && file) {
            *s = 0;
            snprintf(path, 128, "%s\\%s", full, pat);
            snprintf(file, 64, "%s", s + 1);
        }
    }
    return 1;
}

short aes_fsel_input(char *path, char *file, short *button)
{
    return aes_fsel_exinput(path, file, button, NULL);
}

/* ---- scripted input, for tests: AESW_INJECT="wait:500;key:1C0D;click:100,80;menu:12;close;shot:a.png" ----
 * (a step with '&' before it, "type:abc;&menu:12", at the same moment as the one before)
 * (a native modal box -- form_alert, a file or colour dialog -- stops the script while it is up: queue the dlg: that
 * answers it, and dlgshot:, before the step that opens it) */
extern int aesw_png(const char *path);
static char inj[8192];
static char *inj_at;
static ULONGLONG inj_next;

/* the window a test's native key goes to: the one with the keys; when this program is not the active one (a
 * program it started is), the keys' window is none: then the top window's native child that last had them, else
 * its first visible one */
static HWND g_inj_last;
static BOOL CALLBACK inj_child(HWND hw, LPARAM lp)
{
    if (IsWindowVisible(hw) && GetWindow(hw, GW_CHILD) == NULL) {
        *(HWND *)lp = hw;
        return FALSE;
    }
    return TRUE;
}

static HWND inj_focus(void)
{
    HWND f = GetFocus();
    if (f && GetAncestor(f, GA_ROOT) != f)
        g_inj_last = f;
    if (f)
        return f;
    if (g_inj_last && IsWindow(g_inj_last) && IsWindowVisible(g_inj_last))
        return g_inj_last;
    HWND c = NULL;
    if (norder)
        EnumChildWindows(W[order[0]].hwnd, inj_child, (LPARAM)&c);
    return c;
}

static void inject_step(void)
{    if (!inj_at) {
        const char *e = getenv("AESW_INJECT");
        if (!e || !*e)
            return;
        snprintf(inj, sizeof(inj), "%s", e);
        inj_at = inj;
        inj_next = GetTickCount64() + 300;
    }
    if (!*inj_at || GetTickCount64() < inj_next)
        return;
again:;
    char *step = inj_at, *end = strchr(step, ';');
    if (end)
        *end = 0;
    inj_at = end ? end + 1 : step + strlen(step);
    inj_next = GetTickCount64() + 200;
    if (!strncmp(step, "wait:", 5))
        inj_next = GetTickCount64() + (ULONGLONG)atoi(step + 5);
    else if (!strncmp(step, "key:", 4)) {      /* key:WORD (hex, GEM's scan << 8 | ASCII)[,KSTATE] */
        char *more = NULL;
        unsigned w = (unsigned)strtoul(step + 4, &more, 16);
        g_inj_ks = more && *more == ',' ? (short)atoi(more + 1) : -1;
        post_key((uint16_t)w, w & 0xFF);
        g_inj_ks = -1;
    } else if (!strncmp(step, "keys:", 5)) {   /* keys:KSTATE -- Shift (1), Ctrl (4), Alt (8) held from now on; 0 none */
        g_inj_held = (short)atoi(step + 5);
    } else if (!strncmp(step, "type:", 5)) {   /* type:TEXT (UTF-8): each character as WM_CHAR gives it */
        wchar_t wt[256];
        int n = MultiByteToWideChar(CP_UTF8, 0, step + 5, -1, wt, 256);
        for (int k = 0; k < n - 1; k++)
            post_key((uint16_t)(wt[k] < 0x80 ? wt[k] : 0x7F), wt[k]);
    } else if (!strncmp(step, "click:", 6) || !strncmp(step, "clickw:", 7) || !strncmp(step, "dclickw:", 8)) {
        int dbl = step[0] == 'd', rel = dbl || step[5] == 'w';  /* clickw: from the top window's work area */
        int x = 0, y = 0;
        sscanf(step + (dbl ? 8 : rel ? 7 : 6), "%d,%d", &x, &y);
        if (rel && norder) {
            x += W[order[0]].work.x;
            y += W[order[0]].work.y;
        }
        g_mx = (short)x, g_my = (short)y;
        if (G) { G->mx = g_mx; G->my = g_my; }
        g_mb = 1;
        post_button(1, (short)(dbl ? 2 : 1));
        g_mb = 0;
        post_button(0, 1);
    } else if (!strncmp(step, "movew:", 6)) {  /* the mouse moved to a place in the top window's work area */
        int x = 0, y = 0;
        sscanf(step + 6, "%d,%d", &x, &y);
        if (norder) {
            g_mx = (short)(x + W[order[0]].work.x);
            g_my = (short)(y + W[order[0]].work.y);
            if (G) { G->mx = g_mx; G->my = g_my; }
        }
    } else if (!strncmp(step, "wheelw:", 7) || !strncmp(step, "rclickw:", 8)) {
        /* wheelw:X,Y,LINES (the wheel turned with the mouse there), rclickw:X,Y (the right button), X and Y in
         * the top window's work area */
        int wheel = step[0] == 'w', x = 0, y = 0, n = 0;
        sscanf(step + (wheel ? 7 : 8), "%d,%d,%d", &x, &y, &n);
        if (norder) {
            int h = order[0];
            g_mx = (short)(x + W[h].work.x), g_my = (short)(y + W[h].work.y);
            if (G) { G->mx = g_mx; G->my = g_my; }
            if (wheel) {
                post_msg(345, h, (struct rect){ g_mx, g_my, 0, 0 });
                short *wm = mq[(mq_head + mq_len - 1) % MQ].w;
                wm[6] = 0, wm[7] = (short)n;
            } else {
                g_mb = 2;
                post_button(2, 1);
                g_mb = 0;
                post_button(0, 1);
            }
        }
    } else if (!strncmp(step, "downw:", 6) || !strncmp(step, "upw:", 4)) {
        /* downw:X,Y the left button pressed there, upw:X,Y let go there (a drag, with movew: between) */
        int down = step[0] == 'd', x = 0, y = 0;
        sscanf(step + (down ? 6 : 4), "%d,%d", &x, &y);
        if (norder) {
            int h = order[0];
            g_mx = (short)(x + W[h].work.x), g_my = (short)(y + W[h].work.y);
            if (G) { G->mx = g_mx; G->my = g_my; }
            g_mb = down ? 1 : 0;
            post_button(g_mb, 1);
        }
    } else if (!strncmp(step, "nclickw:", 8)) {
        /* nclickw:X,Y -- a click on the native window there (a TCodeEdit's Scintilla), X and Y in the top window's
         * work area */
        int x = 0, y = 0;
        sscanf(step + 8, "%d,%d", &x, &y);
        if (norder) {
            HWND hw = W[order[0]].hwnd, at;
            POINT p = { x, y };
            while ((at = ChildWindowFromPointEx(hw, p, CWP_SKIPINVISIBLE)) && at != hw) {
                MapWindowPoints(hw, at, &p, 1);
                hw = at;
            }
            LPARAM lp = MAKELPARAM(p.x, p.y);
            SendMessageW(hw, WM_LBUTTONDOWN, MK_LBUTTON, lp);
            SendMessageW(hw, WM_LBUTTONUP, 0, lp);
        }
    } else if (!strncmp(step, "ntype:", 6)) {  /* ntype:TEXT -- typed into the window with the keys (native) */
        wchar_t wt[256];
        int n = MultiByteToWideChar(CP_UTF8, 0, step + 6, -1, wt, 256);
        HWND f = inj_focus();
        for (int k = 0; f && k < n - 1; k++)
            SendMessageW(f, WM_CHAR, wt[k], 1);
    } else if (!strncmp(step, "nchar:", 6)) {  /* nchar:HEX -- a character (an emoji: its two halves) as an input method gives it */
        unsigned u = (unsigned)strtoul(step + 6, NULL, 16);
        HWND f = inj_focus();
        if (f && u >= 0x10000) {
            SendMessageW(f, WM_CHAR, 0xD800 + ((u - 0x10000) >> 10), 1);
            SendMessageW(f, WM_CHAR, 0xDC00 + ((u - 0x10000) & 0x3FF), 1);
        } else if (f)
            SendMessageW(f, WM_CHAR, u, 1);
    } else if (!strncmp(step, "nkey:", 5)) {
        /* nkey:VK,KSTATE,WORD (hex, decimal, hex) -- a key in the window with the keys: the AES's (as WORD) when
         * that native window gives it the AES, else the window's own WM_KEYDOWN */
        unsigned vk = 0, word = 0;
        int ks = 0;
        sscanf(step + 5, "%x,%d,%x", &vk, &ks, &word);
        HWND f = inj_focus();
        if (f && (GetAncestor(f, GA_ROOT) == f || (aesw_child_keys && aesw_child_keys(f, vk, ks)))) {
            g_inj_ks = (short)ks;
            post_key((uint16_t)word, word & 0xFF);
            g_inj_ks = -1;
        } else if (f) {
            SendMessageW(f, WM_KEYDOWN, vk, 1);
        }
    } else if (!strncmp(step, "pick:", 5)) {   /* the next pop-up menu's item, by its place in the list */
        g_pick = atoi(step + 5);
    } else if (!strncmp(step, "grow:", 5)) {   /* the top window made wider and taller (its native frame's sizing) */
        int dw = 0, dh = 0;
        sscanf(step + 5, "%d,%d", &dw, &dh);
        if (norder) {
            RECT r;
            GetWindowRect(W[order[0]].hwnd, &r);
            SetWindowPos(W[order[0]].hwnd, NULL, 0, 0, r.right - r.left + dw, r.bottom - r.top + dh,
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    } else if (!strcmp(step, "press")) {       /* the left button pressed and let go where the mouse is */
        g_mb = 1;
        post_button(1, 1);
        g_mb = 0;
        post_button(0, 1);
    } else if (!strncmp(step, "menu:", 5))
        menu_chosen(atoi(step + 5));
    else if (!strcmp(step, "close")) {
        if (norder)
            post_msg(AM_CLOSED, order[0], (struct rect){ 0, 0, 0, 0 });
    } else if (!strncmp(step, "shot:", 5)) {
        flush_dirty();
        aesw_png(step + 5);
        fprintf(stderr, "AESW: shot %s\n", step + 5);
    } else if (!strncmp(step, "tray:", 5)) {   /* tray:left, right, dbl, balloon: on the program's notification icon */
        extern void aesw_tray_inject(const char *what);
        aesw_tray_inject(step + 5);
    } else if (!strncmp(step, "file:", 5)) {
        start_file_answer(step + 5);
    } else if (!strncmp(step, "dlg:", 4)) {
        start_dlg_answer(atoi(step + 4));
    } else if (!strncmp(step, "find:", 5)) {   /* find:ID[,TEXT] -- the open find or replace dialog's button or field */
        const char *text = strchr(step, ',');
        aesw_find_answer(atoi(step + 5), text ? text + 1 : NULL);
    } else if (!strncmp(step, "dlgshot:", 8)) {
        snprintf(g_dlgshot, sizeof(g_dlgshot), "%s", step + 8);
    } else if (!strncmp(step, "wshot:", 6) && norder) {
        /* wshot:FILE -- the top window as Windows shows it, frame, menu and native children too (PrintWindow) */
        extern int aesw_png_bgrx(const char *path, const unsigned char *fb, unsigned w, unsigned h);
        flush_dirty();
        HWND hw = W[order[0]].hwnd;
        RECT r;
        GetWindowRect(hw, &r);
        int w = r.right - r.left, h = r.bottom - r.top;
        BITMAPINFO bi;
        memset(&bi, 0, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
        void *bits = NULL;
        HDC dc = CreateCompatibleDC(NULL);
        HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        HGDIOBJ old = SelectObject(dc, bm);
        PrintWindow(hw, dc, 2);             /* PW_RENDERFULLCONTENT */
        GdiFlush();
        aesw_png_bgrx(step + 6, bits, (unsigned)w, (unsigned)h);
        SelectObject(dc, old);
        DeleteObject(bm);
        DeleteDC(dc);
        fprintf(stderr, "AESW: wshot %s\n", step + 6);
    }
    if (*inj_at == '&') {                   /* "&STEP": at the same moment as the one before it */
        inj_at++;
        goto again;
    }
}

static void inject_tick(void)
{
    g_inj_now++;
    inject_step();
    g_inj_now--;
}

/* ---- the scrap: a folder of ours; its SCRAP.TXT is the Windows clipboard's text, both ways ---- */
static char g_scrap[MAX_PATH];
static char *g_scrap_last;                  /* SCRAP.TXT's text as last exchanged with the clipboard */
static DWORD g_clip_seq;

static void scrap_remember(const char *s)
{
    free(g_scrap_last);
    g_scrap_last = s ? _strdup(s) : NULL;
}
static ULONGLONG g_scrap_check;

static void scrap_dir(void)
{
    if (g_scrap[0])
        return;
    wchar_t base[MAX_PATH], d[MAX_PATH];
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH))
        GetTempPathW(MAX_PATH, base);
    swprintf(d, MAX_PATH, L"%ls\\AESXCL", base);
    CreateDirectoryW(d, NULL);
    swprintf(d, MAX_PATH, L"%ls\\AESXCL\\scrap\\", base);
    CreateDirectoryW(d, NULL);
    to_utf8(d, g_scrap, MAX_PATH);
}

static void scrap_file(wchar_t *out)
{
    wchar_t d[MAX_PATH];
    to_wide(g_scrap, d, MAX_PATH);
    swprintf(out, MAX_PATH, L"%lsSCRAP.TXT", d);
}

/* the Windows clipboard's text into SCRAP.TXT, when it changed */
static void clip_to_scrap(void)
{
    DWORD seq = GetClipboardSequenceNumber();
    if (seq == g_clip_seq)
        return;
    g_clip_seq = seq;
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !OpenClipboard(NULL))
        return;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    const wchar_t *w = h ? GlobalLock(h) : NULL;
    if (w) {
        int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
        char *s = malloc((size_t)n + 1);
        if (s) {
            WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
            wchar_t f[MAX_PATH];
            scrap_file(f);
            FILE *fp = _wfopen(f, L"wb");
            if (fp) {
                fwrite(s, 1, strlen(s), fp);
                fclose(fp);
                scrap_remember(s);
            }
            free(s);
        }
        GlobalUnlock(h);
    }
    CloseClipboard();
}

/* SCRAP.TXT written by the program: onto the Windows clipboard */
static void scrap_to_clip(void)
{
    if (!g_scrap[0])
        return;
    wchar_t f[MAX_PATH];
    scrap_file(f);
    FILE *fp = _wfopen(f, L"rb");
    if (!fp)
        return;
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *s = malloc((size_t)n + 1);
    if (!s) {
        fclose(fp);
        return;
    }
    n = (long)fread(s, 1, (size_t)n, fp);
    s[n] = 0;
    fclose(fp);
    if (g_scrap_last && !strcmp(s, g_scrap_last)) {     /* what was exchanged last: nothing new */
        free(s);
        return;
    }
    scrap_remember(s);
    UINT cp = CP_UTF8;
    int wn = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0);
    if (!wn) {
        cp = CP_ACP;
        wn = MultiByteToWideChar(CP_ACP, 0, s, -1, NULL, 0);
    }
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (size_t)wn * sizeof(wchar_t));
    if (g) {
        MultiByteToWideChar(cp, 0, s, -1, GlobalLock(g), wn);
        GlobalUnlock(g);
        if (OpenClipboard(norder ? W[order[0]].hwnd : NULL)) {
            EmptyClipboard();
            SetClipboardData(CF_UNICODETEXT, g);
            CloseClipboard();
            g_clip_seq = GetClipboardSequenceNumber();
        } else {
            GlobalFree(g);
        }
    }
    free(s);
}

static void scrap_tick(void)
{
    ULONGLONG now = GetTickCount64();
    if (now < g_scrap_check)
        return;
    g_scrap_check = now + 300;
    scrap_to_clip();
}

short aes_scrp_read(char *dir)
{
    scrap_dir();
    clip_to_scrap();
    if (dir)
        snprintf(dir, 128, "%s", g_scrap);
    return 1;
}

short aes_scrp_write(const char *dir)
{
    if (dir && *dir) {
        size_t l = strlen(dir);
        snprintf(g_scrap, sizeof(g_scrap), "%s%s", dir, dir[l - 1] == '\\' || dir[l - 1] == '/' ? "" : "\\");
    }
    return 1;
}

short aes_scrp_clear(void)
{
    scrap_dir();
    wchar_t d[MAX_PATH], pat[MAX_PATH], f[MAX_PATH];
    to_wide(g_scrap, d, MAX_PATH);
    swprintf(pat, MAX_PATH, L"%lsSCRAP.*", d);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            swprintf(f, MAX_PATH, L"%ls%ls", d, fd.cFileName);
            DeleteFileW(f);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return 1;
}

/* ---- the shell: this program's command, other programs started, files found, the environment ---- */
short aes_shel_read(char *cmd, char *tail)
{
    if (cmd)
        GetModuleFileNameA(NULL, cmd, 128);
    if (tail) {
        const char *c = GetCommandLineA();
        if (*c == '"') {                        /* the program's name, quoted or not, then its arguments */
            c = strchr(c + 1, '"');
            c = c ? c + 1 : "";
        } else {
            while (*c && *c != ' ')
                c++;
        }
        while (*c == ' ')
            c++;
        size_t n = strlen(c) > 125 ? 125 : strlen(c);
        tail[0] = (char)n;                      /* GEM's: a length byte, then the text */
        memcpy(tail + 1, c, n);
        tail[n + 1] = 0;
    }
    return 1;
}

/* SWM_LAUNCH (0) and SWM_LAUNCHNOW (1): the program started beside this one; the other modes are not here */
short aes_shel_write(short doex, short isgr, short iscr, const void *cmd, const char *tail)
{
    (void)isgr;
    (void)iscr;
    int mode = doex & 0xFF;
    if ((mode != 0 && mode != 1) || !cmd)
        return 0;
    const char *prog = (doex & 0xFF00) ? *(const char *const *)cmd : (const char *)cmd;  /* extended: SHELW's first field */
    char line[1024];
    int n = tail ? (unsigned char)tail[0] : 0;
    if (n == 0x7F || n == 0xFF)                 /* ARGV: the arguments are in the environment */
        n = 0;
    snprintf(line, sizeof(line), "\"%s\" %.*s", prog, n, tail ? tail + 1 : "");
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcessA(NULL, line, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
        return 0;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 1;
}

short aes_shel_find(char *buf)
{
    if (!buf || !*buf)
        return 0;
    if (GetFileAttributesA(buf) != INVALID_FILE_ATTRIBUTES)
        return 1;
    char out[MAX_PATH];
    if (!SearchPathA(NULL, buf, NULL, MAX_PATH, out, NULL) || strlen(out) > 127)
        return 0;
    strcpy(buf, out);
    return 1;
}

/* "PATH=" or "PATH": *value the text after the '=' */
short aes_shel_envrn(char **value, const char *name)
{
    char n[64];
    snprintf(n, sizeof(n), "%s", name ? name : "");
    char *eq = strchr(n, '=');
    if (eq)
        *eq = 0;
    if (value)
        *value = getenv(n);
    return 1;
}

/* ---- test steps for the Open dialog (a modal loop of Windows's own): a thread fills it in ---- */
/* a window as Windows shows it, to a PNG (PrintWindow): wshot's, and dlgshot's for a native dialog */
static void save_window(HWND hw, const char *path)
{
    extern int aesw_png_bgrx(const char *path, const unsigned char *fb, unsigned w, unsigned h);
    RECT r;
    GetWindowRect(hw, &r);
    int w = r.right - r.left, h = r.bottom - r.top;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    HGDIOBJ old = SelectObject(dc, bm);
    PrintWindow(hw, dc, 2);                 /* PW_RENDERFULLCONTENT */
    GdiFlush();
    aesw_png_bgrx(path, bits, (unsigned)w, (unsigned)h);
    SelectObject(dc, old);
    DeleteObject(bm);
    DeleteDC(dc);
}

/* the main thread's dialog on the screen: any, or one with the control id (0: any) */
struct dialog_want {
    int id;
    HWND found;
};

static BOOL CALLBACK find_dialog(HWND h, LPARAM lp)
{
    struct dialog_want *w = (struct dialog_want *)lp;
    wchar_t cls[32];
    GetClassNameW(h, cls, 32);
    if (!wcscmp(cls, L"#32770") && IsWindowVisible(h) && (!w->id || GetDlgItem(h, w->id))) {
        w->found = h;
        return FALSE;
    }
    return TRUE;
}

/* the dialog once it has come: up to 10 s waited for it */
static HWND await_dialog(int id)
{
    for (int k = 0; k < 100; k++) {
        struct dialog_want w = { id, NULL };
        Sleep(100);
        EnumThreadWindows(g_main_thread, find_dialog, (LPARAM)&w);
        if (w.found)
            return w.found;
    }
    return NULL;
}

static BOOL CALLBACK find_view(HWND h, LPARAM lp)
{
    wchar_t cls[32];
    GetClassNameW(h, cls, 32);
    if (!wcscmp(cls, L"SHELLDLL_DefView") && IsWindowVisible(h)) {
        *(int *)lp = 1;
        return FALSE;
    }
    return TRUE;
}

/* until the dialog is loaded: its thread has answered at once four times in a row (0.4 s), and the Open dialog has
 * its list of files, which comes last -- a name typed before that is lost, or ends the program inside Windows's
 * comdlg32.  20 s at most, then as it is; 0: the dialog has gone */
static int await_loaded(HWND dlg, int files)
{
    ULONGLONG end = GetTickCount64() + 20000;
    int quick = 0;
    while (quick < 4 && GetTickCount64() < end) {
        ULONGLONG t;
        DWORD_PTR r;
        int view = !files;
        Sleep(100);
        if (!IsWindow(dlg))
            return 0;
        if (!view)
            EnumChildWindows(dlg, find_view, (LPARAM)&view);
        t = GetTickCount64();
        if (SendMessageTimeoutW(dlg, WM_NULL, 0, 0, SMTO_NORMAL, 1000, &r) && GetTickCount64() - t < 50 && view)
            quick++;
        else
            quick = 0;
    }
    return IsWindow(dlg);
}

/* the answer taken: the dialog gone within 3 s, or waiting for a box of its own (disabled) */
static int answered(HWND dlg)
{
    for (int k = 0; k < 30; k++) {
        Sleep(100);
        if (!IsWindow(dlg) || !IsWindowVisible(dlg) || !IsWindowEnabled(dlg))
            return 1;
    }
    return 0;
}

static DWORD WINAPI file_answer(LPVOID p)
{
    wchar_t *name = p, got[MAX_PATH];       /* its own: the next file: step may come while this one ends */
    HWND dlg = await_dialog(1148);          /* the file name's box (cmb13) */
    for (int k = 0; dlg && k < 5 && await_loaded(dlg, 1); k++) {
        if (name[0]) {
            SetDlgItemTextW(dlg, 1148, name);
            if (!GetDlgItemTextW(dlg, 1148, got, MAX_PATH) || wcscmp(got, name))
                continue;                   /* not taken: once more */
        }
        PostMessageW(dlg, WM_COMMAND, name[0] ? IDOK : IDCANCEL, 0);
        if (answered(dlg))
            break;
    }
    free(name);
    return 0;
}

static void start_file_answer(const char *path)
{
    wchar_t *name = calloc(MAX_PATH, sizeof(*name));
    HANDLE t = NULL;
    if (name) {
        to_wide(path, name, MAX_PATH);
        t = CreateThread(NULL, 0, file_answer, name, 0, NULL);
    }
    if (t)
        CloseHandle(t);
    else
        free(name);
}

/* dlg:ID -- the next dialog of Windows's (a message box, the colour or the font dialog) answered with that
 * button: IDOK 1, IDCANCEL 2, IDYES 6, IDNO 7 */
static DWORD WINAPI dlg_answer(LPVOID p)
{
    int id = (int)(intptr_t)p;
    HWND dlg = await_dialog(0);
    for (int k = 0; dlg && k < 5 && await_loaded(dlg, 0); k++) {
        if (g_dlgshot[0]) {
            save_window(dlg, g_dlgshot);
            g_dlgshot[0] = 0;
        }
        HWND b = GetDlgItem(dlg, id);
        if (!b && id == IDOK)               /* (a message box with OK alone: its button is IDCANCEL) */
            b = GetDlgItem(dlg, IDCANCEL);
        if (b)
            PostMessageW(b, BM_CLICK, 0, 0);
        else
            PostMessageW(dlg, WM_COMMAND, (WPARAM)id, 0);
        if (answered(dlg))
            break;
    }
    return 0;
}

static void start_dlg_answer(int id)
{
    HANDLE t = CreateThread(NULL, 0, dlg_answer, (LPVOID)(intptr_t)id, 0, NULL);
    if (t)
        CloseHandle(t);
}

void *aesw_owner(void)                      /* the top AES window: what Windows's dialogs belong to */
{
    return norder ? W[order[0]].hwnd : NULL;
}
