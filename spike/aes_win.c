/* AESVCL A1a: the AES's server for one program on Windows (S2: native frames).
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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gemshm.h"
#include "gemsys.h"

/* ---- the AES's constants ---- */
enum { AES_NAME = 1, AES_CLOSER = 2, AES_FULLER = 4, AES_MOVER = 8, AES_INFO = 0x10, AES_SIZER = 0x20,
       AES_UPARROW = 0x40, AES_DNARROW = 0x80, AES_VSLIDE = 0x100, AES_LFARROW = 0x200, AES_RTARROW = 0x400,
       AES_HSLIDE = 0x800, AES_SMALLER = 0x4000 };
enum { AES_MU_KEYBD = 1, AES_MU_BUTTON = 2, AES_MU_M1 = 4, AES_MU_M2 = 8, AES_MU_MESAG = 16, AES_MU_TIMER = 32 };
enum { AM_REDRAW = 20, AM_TOPPED = 21, AM_CLOSED = 22, AM_FULLED = 23, AM_ARROWED = 24, AM_HSLID = 25,
       AM_VSLID = 26, AM_SIZED = 27, AM_MOVED = 28, AM_NEWTOP = 29 };
enum { AWF_KIND = 1, AWF_NAME = 2, AWF_INFO = 3, AWF_WORKXYWH = 4, AWF_CURRXYWH = 5, AWF_PREVXYWH = 6,
       AWF_FULLXYWH = 7, AWF_HSLIDE = 8, AWF_VSLIDE = 9, AWF_TOP = 10, AWF_FIRSTXYWH = 11, AWF_NEXTXYWH = 12,
       AWF_NEWDESK = 14, AWF_HSLSIZE = 15, AWF_VSLSIZE = 16, AWF_OWNER = 20, AWF_BOTTOM = 25 };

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
    int hsl, vsl, hsz, vsz;
};
static struct win W[WMAX];
static short order[WMAX];                   /* the open windows' handles, the top one first */
static int norder;
static const wchar_t *CLASS = L"AESVCLWindow";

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
    if (kind & AES_SIZER)
        s |= WS_THICKFRAME;
    if (kind & (AES_HSLIDE | AES_LFARROW | AES_RTARROW))
        s |= WS_HSCROLL;
    if (kind & (AES_VSLIDE | AES_UPARROW | AES_DNARROW))
        s |= WS_VSCROLL;
    return s;
}

/* wind_calc: type 0 the frame round a work area, 1 the work area in a frame (libaes's wframe.h calls this) */
struct rect aesw_calc(int type, int kind, struct rect r)
{
    DWORD st = style_of(kind);
    RECT rc = { 0, 0, 0, 0 };
    AdjustWindowRectEx(&rc, st, FALSE, 0);
    int l = -rc.left, t = -rc.top, rr = rc.right, b = rc.bottom;
    if (st & WS_VSCROLL)
        rr += GetSystemMetrics(SM_CXVSCROLL);
    if (st & WS_HSCROLL)
        b += GetSystemMetrics(SM_CYHSCROLL);
    if (type == 0)
        return (struct rect){ (short)(r.x - l), (short)(r.y - t), (short)(r.w + l + rr), (short)(r.h + t + b) };
    return (struct rect){ (short)(r.x + l), (short)(r.y + t), (short)(r.w - l - rr), (short)(r.h - t - b) };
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
    w->cur = (struct rect){ (short)(r.left - g_ox), (short)(r.top - g_oy), (short)(r.right - r.left), (short)(r.bottom - r.top) };
    w->work = (struct rect){ (short)(p.x - g_ox), (short)(p.y - g_oy), (short)(c.right - c.left), (short)(c.bottom - c.top) };
}

static void order_remove(int h)
{
    int k = 0;
    for (int i = 0; i < norder; i++)
        if (order[i] != h)
            order[k++] = order[i];
    norder = k;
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
    if (n > max)
        n = max;
    memcpy(out, cur, (size_t)n * sizeof(out[0]));
    return n;
}

/* ---- the program's queues ---- */
#define MQ 256
static struct { short w[8]; } mq[MQ];
static int mq_head, mq_len;

static void post_msg(int type, int h, struct rect r)
{
    if (mq_len == MQ)
        return;
    short *m = mq[(mq_head + mq_len++) % MQ].w;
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
static struct { uint16_t word; uint32_t uc; short kstate; } kq[KQ];
static int kq_head, kq_len;

static short kstate_now(void)
{
    short k = 0;
    if (GetKeyState(VK_RSHIFT) & 0x8000) k |= 1;
    if (GetKeyState(VK_LSHIFT) & 0x8000) k |= 2;
    if (GetKeyState(VK_CONTROL) & 0x8000) k |= 4;
    if (GetKeyState(VK_MENU) & 0x8000) k |= 8;
    return k;
}

static void post_key(uint16_t word, uint32_t uc)
{
    if (kq_len == KQ)
        return;
    int i = (kq_head + kq_len++) % KQ;
    kq[i].word = word;
    kq[i].uc = uc;
    kq[i].kstate = kstate_now();
}

#define BQ 32
static struct { short state, clicks, x, y; } bq[BQ];
static int bq_head, bq_len;
static short g_mx, g_my, g_mb;              /* the mouse as last seen */

static void post_button(short state, short clicks)
{
    if (bq_len == BQ)
        return;
    int i = (bq_head + bq_len++) % BQ;
    bq[i].state = state;
    bq[i].clicks = clicks;
    bq[i].x = g_mx;
    bq[i].y = g_my;
}

/* ---- the window procedure ---- */
static int hwnd_handle(HWND h) { return (int)GetWindowLongPtrW(h, GWLP_USERDATA); }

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

static LRESULT CALLBACK wproc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
    int h = hwnd_handle(hw);
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hw, &ps);
        if (win_ok(h) && W[h].open) {
            BitBlt(dc, ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right - ps.rcPaint.left,
                   ps.rcPaint.bottom - ps.rcPaint.top, g_dc, W[h].work.x + ps.rcPaint.left,
                   W[h].work.y + ps.rcPaint.top, SRCCOPY);
        }
        EndPaint(hw, &ps);
        return 0;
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
        return 0;
    case WM_SIZE:
        if (win_ok(h) && W[h].open && wp != SIZE_MINIMIZED) {
            struct rect was = W[h].work;
            sync_rects(h);
            if (was.w != W[h].work.w || was.h != W[h].work.h) {
                post_msg(AM_SIZED, h, W[h].cur);
                post_redraw(h, W[h].work);
            }
        }
        return 0;
    case WM_MOVE:
        if (win_ok(h) && W[h].open) {
            struct rect was = W[h].work;
            sync_rects(h);
            if (was.x != W[h].work.x || was.y != W[h].work.y) {
                /* the pixels go with the window: copied across the framebuffer, then the program is told */
                BitBlt(g_dc, W[h].work.x, W[h].work.y, was.w, was.h, g_dc, was.x, was.y, SRCCOPY);
                post_msg(AM_MOVED, h, W[h].cur);
                InvalidateRect(hw, NULL, FALSE);
            }
        }
        return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        mouse_at(hw, lp);
        SetCapture(hw);
        g_mb |= 1;
        post_button(g_mb, 1);
        return 0;
    case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
        mouse_at(hw, lp);
        SetCapture(hw);
        g_mb |= 2;
        post_button(g_mb, 1);
        return 0;
    case WM_LBUTTONUP:
        mouse_at(hw, lp);
        g_mb &= ~1;
        post_button(g_mb, 1);
        if (!g_mb)
            ReleaseCapture();
        return 0;
    case WM_RBUTTONUP:
        mouse_at(hw, lp);
        g_mb &= ~2;
        post_button(g_mb, 1);
        if (!g_mb)
            ReleaseCapture();
        return 0;
    case WM_MOUSEMOVE:
        mouse_at(hw, lp);
        return 0;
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
        if (uc >= 0xD800 && uc < 0xE000)
            return 0;                       /* surrogates: not yet */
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

static void flush_dirty(void)
{
    if (!g_dirty)
        return;
    unsigned n = (unsigned)g_dirty->cols * g_dirty->rows;
    int any = 0;
    for (unsigned i = 0; i < n; i++)
        if (g_dirty->tile[i]) {
            any = 1;
            g_dirty->tile[i] = 0;
        }
    if (!any)
        return;
    for (int i = 0; i < norder; i++)
        InvalidateRect(W[order[i]].hwnd, NULL, FALSE);
    for (int i = 0; i < norder; i++)
        UpdateWindow(W[order[i]].hwnd);
}

static void pump(void)
{
    MSG m;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
        if (m.message == WM_QUIT) {
            g_quit = 1;
            return;
        }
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
    if ((flags & AES_MU_MESAG) && mq_len) {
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
        while (bq_len && (bq[bq_head].state & mask) != (want & mask)) {     /* a change that is not the one asked for */
            bq_head = (bq_head + 1) % BQ;
            bq_len--;
        }
        if (bq_len) {
            s->intout[1] = bq[bq_head].x; s->intout[2] = bq[bq_head].y;
            s->intout[3] = bq[bq_head].state; s->intout[6] = bq[bq_head].clicks;
            bq_head = (bq_head + 1) % BQ;
            bq_len--;
            ev |= AES_MU_BUTTON;
        } else if ((g_mb & mask) == (want & mask)) {      /* the buttons are in that state already */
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

static void do_wind_get(struct gem_slot *s)
{
    short *in = in_of(s), *o = s->intout;
    int h = in[0], f = in[1];
    static struct rect list[64];
    static int nlist, ilist;
    o[0] = 1;
    o[1] = o[2] = o[3] = o[4] = 0;
    if (h == 0) {
        RECT wa;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        struct rect d = { (short)(wa.left - g_ox), (short)(wa.top - g_oy), (short)(wa.right - wa.left), (short)(wa.bottom - wa.top) };
        switch (f) {
        case AWF_WORKXYWH: case AWF_CURRXYWH: case AWF_FULLXYWH: case AWF_PREVXYWH: case AWF_FIRSTXYWH:
            o[1] = d.x; o[2] = d.y; o[3] = d.w; o[4] = d.h;
            break;
        case AWF_NEXTXYWH:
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
            SetWindowPos(w->hwnd, NULL, in[2] + g_ox, in[3] + g_oy, in[4], in[5], SWP_NOZORDER | SWP_NOACTIVATE);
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
    case AWF_TOP:
        if (w->open) {
            order_top(h);
            SetForegroundWindow(w->hwnd);
            BringWindowToTop(w->hwnd);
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
        DestroyWindow(w->hwnd);
        w->hwnd = NULL;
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
    w->hwnd = CreateWindowExW(0, CLASS, ws, style_of(w->kind), outer.x + g_ox, outer.y + g_oy, outer.w, outer.h,
                              NULL, NULL, GetModuleHandleW(NULL), NULL);
    SetWindowLongPtrW(w->hwnd, GWLP_USERDATA, h);
    w->open = 1;
    set_scroll(h);
    sync_rects(h);
    w->prev = w->cur;
    order_top(h);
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
    case 107:                                   /* wind_update */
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
    case 30: case 35:                           /* menu_bar, menu_register: A1b */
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
    }
    if (slot)
        *slot = 1;
    return G;
}

/* libvdi asked for a cursor change (v_hide_c, v_show_c, vsc_form: cur_seq counted up) and waits for cur_done.
 * The cursor is Windows's own: the change is acknowledged at once.  (The shape, cur_form, comes later.) */
void gemsys_wake(void)
{
    if (G)
        G->cur_done = G->cur_seq;
}

const char *gemsys_own_path(void)
{
    static char path[MAX_PATH];
    if (!path[0])
        GetModuleFileNameA(NULL, path, sizeof(path));
    return path;
}
