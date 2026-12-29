/* aes_x11.c - AESXCL for Linux and the BSDs (A8, L2): the AES's server for one program, inside the program, on X11.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * spike\aes_win.c's counterpart (S2: native frames).  libaes writes each call that needs the server into slot 1 of
 * the shared state (gemshm.h), then calls gemsys_ask() and, until the slot is answered, gemsys_wait().  Here the
 * "server" is this process: gemsys_ask() answers at once what it can; evnt_multi and appl_read are held, and
 * gemsys_wait() runs the X event loop until they can be answered.  (GemX's own gemsys.c, built too, has its calls to
 * GEM.PRG renamed out of the way by linux\build.py: these are this file's.)
 *
 * The screen is one framebuffer, the X screen's size, that the VDI draws into (MIT-SHM's shared memory where the
 * display is this machine's, else the process's own); each AES window is a native X window -- the window manager's
 * frame, title, moving and sizing -- that shows its work area's rectangle of that framebuffer.  AES coordinates are
 * the root window's.  The menu bar is a bar at the top of each framed window, its menus drop-down windows of ours.
 * The keys come through the input method (XIM) as Unicode; the clipboard is the CLIPBOARD selection, exchanged with
 * the scrap's SCRAP.TXT both ways.
 *
 * As aes_win.c, this file includes neither vdi.h nor aes.h: the AES's constants are repeated here under AES_ names. */
#include <errno.h>
#include <locale.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/XKBlib.h>
#include <X11/extensions/XShm.h>
#include <cairo.h>
#include <cairo-ft.h>
#include "gemshm.h"
#include "gemsys.h"
#include "gemmenu.h"
#include "theme.h"

const struct theme *look(void);              /* libaes's look.c: the AES's theme (L4: the desktop's) */
void look_reload(void);

/* ---- the AES's constants ---- */
enum { AES_NAME = 1, AES_CLOSER = 2, AES_FULLER = 4, AES_MOVER = 8, AES_INFO = 0x10, AES_SIZER = 0x20,
       AES_UPARROW = 0x40, AES_DNARROW = 0x80, AES_VSLIDE = 0x100, AES_LFARROW = 0x200, AES_RTARROW = 0x400,
       AES_HSLIDE = 0x800, AES_SMALLER = 0x4000,
       AES_NOBAR = 0x8000 };                /* (AES-X's, AESXCL's AX_NOBAR: a dialog's window, without the menu bar) */
enum { AES_MU_KEYBD = 1, AES_MU_BUTTON = 2, AES_MU_M1 = 4, AES_MU_M2 = 8, AES_MU_MESAG = 16, AES_MU_TIMER = 32 };
enum { AM_REDRAW = 20, AM_TOPPED = 21, AM_CLOSED = 22, AM_FULLED = 23, AM_ARROWED = 24, AM_HSLID = 25,
       AM_VSLID = 26, AM_SIZED = 27, AM_MOVED = 28, AM_NEWTOP = 29, AM_WHEEL = 345 };
enum { AWF_KIND = 1, AWF_NAME = 2, AWF_INFO = 3, AWF_WORKXYWH = 4, AWF_CURRXYWH = 5, AWF_PREVXYWH = 6,
       AWF_FULLXYWH = 7, AWF_HSLIDE = 8, AWF_VSLIDE = 9, AWF_TOP = 10, AWF_FIRSTXYWH = 11, AWF_NEXTXYWH = 12,
       AWF_NEWDESK = 14, AWF_HSLSIZE = 15, AWF_VSLSIZE = 16, AWF_OWNER = 20, AWF_BOTTOM = 25 };

struct rect { short x, y, w, h; };

static int64_t now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* ---- the display ---- */
static Display *D;
static int g_scr;
static Window g_root;
static Visual *g_vis;
static GC g_gc;
static XIM g_im;
static XIC g_ic;
static int g_wm;                            /* a window manager runs (_NET_SUPPORTING_WM_CHECK) */
static int g_fl, g_fr, g_ft, g_fbt;         /* the window manager's frame round a framed window (_NET_FRAME_EXTENTS) */
static Time g_time;                         /* the last event's time (the selections') */
static Atom A_PROTOCOLS, A_DELETE, A_NET_NAME, A_UTF8, A_FRAME, A_REQ_FRAME, A_WM_CHECK, A_ACTIVE, A_WORKAREA,
            A_MOTIF, A_PID, A_TYPE, A_TYPE_NORMAL, A_CLIPBOARD, A_TARGETS, A_TEXT, A_CLIPPROP, A_MANAGER,
            A_SAVE_TARGETS, A_INCR, A_SUPPORTED;

/* ---- the screen: one framebuffer, the X screen's size ---- */
static void *g_fb;
static int g_fbw, g_fbh;
static XImage *g_img;
static XShmSegmentInfo g_shm;
static int g_use_shm;
static struct gem_dirty *g_dirty;
static struct gem_state *G;
static uint32_t g_form_seq;
static Cursor g_cursor;

static int shm_failed;
static int shm_error(Display *d, XErrorEvent *e)
{
    (void)d, (void)e;
    shm_failed = 1;
    return 0;
}

static Atom atom(const char *n) { return XInternAtom(D, n, False); }

/* a property of the root window, as 32-bit items: how many (at most max) */
static int root_longs(Atom prop, Atom type, long *out, int max)
{
    Atom t;
    int f;
    unsigned long n, after;
    unsigned char *p = NULL;
    if (XGetWindowProperty(D, g_root, prop, 0, max, False, type, &t, &f, &n, &after, &p) != Success || !p)
        return 0;
    int k = 0;
    if (f == 32)
        for (; k < (int)n && k < max; k++)
            out[k] = ((long *)(void *)p)[k];
    XFree(p);
    return k;
}

static void frame_extents_learn(void);

static void xsettings_watch(void);
static Window g_xs_win;                     /* L4: XSettings's manager's window, watched (look_tick) */
static Atom A_XSS;
static int64_t g_look_due;

static void x_open(void)
{
    if (D || !getenv("DISPLAY"))
        return;
    /* the input method wants the locale's character set: the system's, if the program kept C's */
    const char *lc = setlocale(LC_CTYPE, NULL);
    if (!lc || !strcmp(lc, "C") || !strcmp(lc, "POSIX")) {
        if (!setlocale(LC_CTYPE, "") || !XSupportsLocale())
            setlocale(LC_CTYPE, "C.UTF-8");
    }
    XSetLocaleModifiers("");
    D = XOpenDisplay(NULL);
    if (!D)
        return;
    g_scr = DefaultScreen(D);
    g_root = RootWindow(D, g_scr);
    g_vis = DefaultVisual(D, g_scr);
    if (DefaultDepth(D, g_scr) != 24 || g_vis->red_mask != 0xFF0000 || g_vis->blue_mask != 0xFF) {
        fprintf(stderr, "AESX11: the display's visual is not 24-bit RGB: no windows\n");
        XCloseDisplay(D);
        D = NULL;
        return;
    }
    g_gc = DefaultGC(D, g_scr);
    A_PROTOCOLS = atom("WM_PROTOCOLS");
    A_DELETE = atom("WM_DELETE_WINDOW");
    A_NET_NAME = atom("_NET_WM_NAME");
    A_UTF8 = atom("UTF8_STRING");
    A_FRAME = atom("_NET_FRAME_EXTENTS");
    A_REQ_FRAME = atom("_NET_REQUEST_FRAME_EXTENTS");
    A_WM_CHECK = atom("_NET_SUPPORTING_WM_CHECK");
    A_ACTIVE = atom("_NET_ACTIVE_WINDOW");
    A_WORKAREA = atom("_NET_WORKAREA");
    A_MOTIF = atom("_MOTIF_WM_HINTS");
    A_PID = atom("_NET_WM_PID");
    A_TYPE = atom("_NET_WM_WINDOW_TYPE");
    A_TYPE_NORMAL = atom("_NET_WM_WINDOW_TYPE_NORMAL");
    A_CLIPBOARD = atom("CLIPBOARD");
    A_TARGETS = atom("TARGETS");
    A_TEXT = atom("TEXT");
    A_CLIPPROP = atom("AESXCL_CLIP");
    A_MANAGER = atom("CLIPBOARD_MANAGER");
    A_SAVE_TARGETS = atom("SAVE_TARGETS");
    A_INCR = atom("INCR");
    A_SUPPORTED = atom("_NET_SUPPORTED");
    long wm = 0;
    g_wm = root_longs(A_WM_CHECK, XA_WINDOW, &wm, 1) == 1 && wm != 0;
    g_im = XOpenIM(D, NULL, NULL, NULL);
    frame_extents_learn();
    xsettings_watch();
}

static void screen_init(void)
{
    if (g_fb)
        return;
    x_open();
    g_fbw = 1024, g_fbh = 768;
    if (D) {
        g_fbw = DisplayWidth(D, g_scr);
        g_fbh = DisplayHeight(D, g_scr);
    } else {
        const char *m = getenv("GEM_MODE");
        unsigned mw, mh;
        if (m && sscanf(m, "%ux%u", &mw, &mh) == 2 && mw >= 320 && mh >= 200 && mw <= 8192 && mh <= 8192)
            g_fbw = (int)mw, g_fbh = (int)mh;
    }
    if (D && XShmQueryExtension(D) && !getenv("AXL_NOSHM")) {
        g_img = XShmCreateImage(D, g_vis, 24, ZPixmap, NULL, &g_shm, (unsigned)g_fbw, (unsigned)g_fbh);
        if (g_img && g_img->bytes_per_line == g_fbw * 4 && g_img->bits_per_pixel == 32) {
            g_shm.shmid = shmget(IPC_PRIVATE, (size_t)g_img->bytes_per_line * g_fbh, IPC_CREAT | 0600);
            g_shm.shmaddr = g_shm.shmid >= 0 ? shmat(g_shm.shmid, NULL, 0) : (char *)-1;
            if (g_shm.shmaddr != (char *)-1) {
                g_shm.readOnly = False;
                XErrorHandler old = XSetErrorHandler(shm_error);
                shm_failed = 0;
                XShmAttach(D, &g_shm);
                XSync(D, False);
                XSetErrorHandler(old);
                shmctl(g_shm.shmid, IPC_RMID, NULL);        /* gone with the last detach: the process's end */
                if (!shm_failed) {
                    g_img->data = g_shm.shmaddr;
                    g_fb = g_shm.shmaddr;
                    g_use_shm = 1;
                } else {
                    shmdt(g_shm.shmaddr);
                }
            } else if (g_shm.shmid >= 0) {
                shmctl(g_shm.shmid, IPC_RMID, NULL);
            }
        }
        if (!g_use_shm && g_img) {
            XDestroyImage(g_img);
            g_img = NULL;
        }
    }
    if (!g_fb) {                            /* (a display elsewhere, or none) */
        g_fb = malloc((size_t)g_fbw * g_fbh * 4);
        if (D)
            g_img = XCreateImage(D, g_vis, 24, ZPixmap, 0, g_fb, (unsigned)g_fbw, (unsigned)g_fbh, 32, g_fbw * 4);
    }
    memset(g_fb, 0xFF, (size_t)g_fbw * g_fbh * 4);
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
    *fb = g_fb;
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

void aesw_sync(void) { }

void *aesw_screen(unsigned *w, unsigned *h)
{
    screen_init();
    *w = (unsigned)g_fbw;
    *h = (unsigned)g_fbh;
    return g_fb;
}

/* the framebuffer (or a part of a window's picture) as a PNG: cairo's */
static int png_of(const char *path, void *px, int w, int h, int stride)
{
    cairo_surface_t *s = cairo_image_surface_create_for_data(px, CAIRO_FORMAT_RGB24, w, h, stride);
    int r = cairo_surface_write_to_png(s, path) == CAIRO_STATUS_SUCCESS ? 0 : 1;
    cairo_surface_destroy(s);
    return r;
}

int aesw_png(const char *path)
{
    screen_init();
    return png_of(path, g_fb, g_fbw, g_fbh, g_fbw * 4);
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

static int rect_eq(struct rect a, struct rect b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }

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
        { a.x, a.y, a.w, (short)(i.y - a.y) },
        { a.x, (short)(i.y + i.h), a.w, (short)(a.y + a.h - i.y - i.h) },
        { a.x, i.y, (short)(i.x - a.x), i.h },
        { (short)(i.x + i.w), i.y, (short)(a.x + a.w - i.x - i.w), i.h },
    };
    for (int k = 0; k < 4; k++)
        if (!rect_empty(parts[k]) && n < max)
            out[n++] = parts[k];
    return n;
}

/* ---- windows ---- */
#define WMAX 33
#define ASKED 8
struct win {
    int used, open;
    Window xw;
    int kind;
    struct rect cur, work, prev, full;
    struct rect client;                     /* the X window, in root coordinates: the menu bar, then the work area */
    struct rect asked[ASKED];               /* the places the program asked of X, their ConfigureNotify still to come:
                                             * those are not the user's moving or sizing */
    int nasked;
    int bar;                                /* the menu bar's height in it, 0 none */
    int exposed;                            /* shown once: an Expose after that is the program's to redraw too */
    int mapped;
    char name[128], info[128];
    int hsl, vsl, hsz, vsz;
};
static struct win W[WMAX];
static short order[WMAX];                   /* the open windows' handles, the top one first */
static int norder;

/* Overlays: what libaes draws on the screen in no window -- a form_dial dialog or an alert (kind 0, modal), a
 * pop-up menu of its own (kind 1) -- shown by a frameless window of ours (override-redirect) at the same place,
 * which shows that rectangle of the framebuffer.  libaes says when (ops 150 and 151, linux\build.py's patch). */
#define OMAX 8
struct ovl {
    Window xw;
    struct rect r;
    int kind;
};
static struct ovl O[OMAX];
static int novl;

static int g_menu_on;                       /* a menu bar is installed: every framed window shows it */
static int g_barh = 22;                     /* its height */

static int framed(int kind) { return (kind & (AES_NAME | AES_CLOSER | AES_FULLER | AES_MOVER)) != 0; }
/* a framed window that shows the menu bar: not a dialog's (AES_NOBAR, as on Windows: AESXCL's dialogs, modal forms) */
static int barred(int kind) { return framed(kind) && !(kind & AES_NOBAR); }

/* wind_calc: type 0 the frame round a work area, 1 the work area in a frame (libaes's wframe.h calls this) */
struct rect aesw_calc(int type, int kind, struct rect r)
{
    int f = framed(kind);
    int l = f ? g_fl : 0, t = (f ? g_ft : 0) + (barred(kind) && g_menu_on ? g_barh : 0), rr = f ? g_fr : 0, b = f ? g_fbt : 0;
    if (type == 0)
        return (struct rect){ (short)(r.x - l), (short)(r.y - t), (short)(r.w + l + rr), (short)(r.h + t + b) };
    return (struct rect){ (short)(r.x + l), (short)(r.y + t), (short)(r.w - l - rr), (short)(r.h - t - b) };
}

static int win_ok(int h) { return h >= 1 && h < WMAX && W[h].used; }

static int handle_of(Window xw)
{
    for (int h = 1; h < WMAX; h++)
        if (W[h].used && W[h].open && W[h].xw == xw)
            return h;
    return 0;
}

static int ovl_of(Window xw)
{
    for (int k = 0; k < novl; k++)
        if (O[k].xw == xw)
            return k;
    return -1;
}

/* the AES's rectangles from the X window's place */
static void sync_rects(int h)
{
    struct win *w = &W[h];
    w->work = (struct rect){ w->client.x, (short)(w->client.y + w->bar), w->client.w, (short)(w->client.h - w->bar) };
    w->cur = aesw_calc(0, w->kind, w->work);
}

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

static short *post_msg(int type, int h, struct rect r)
{
    static short none[8];
    if (mq_len == MQ)
        return none;
    int at = (mq_head + mq_len++) % MQ;
    short *m = mq[at].w;
    mq[at].seq = type == 10 || type == AM_CLOSED ? ++g_inseq : 0;    /* (10: MN_SELECTED) */
    m[0] = (short)type;
    m[1] = 1;                               /* the sender: the AES's slot, ap_id of this program */
    m[2] = 0;
    m[3] = (short)h;
    m[4] = r.x; m[5] = r.y; m[6] = r.w; m[7] = r.h;
    return m;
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
static short g_ks;                          /* the shift keys: GEM's bits (1 right shift, 2 left, 4 Control, 8 Alt) */
static short g_inj_ks = -1;                 /* a test script's keyboard state for the key it sends (AESW_INJECT) */

static void post_key(uint16_t word, uint32_t uc)
{
    if (kq_len == KQ)
        return;
    int i = (kq_head + kq_len++) % KQ;
    kq[i].word = word;
    kq[i].uc = uc;
    kq[i].kstate = g_inj_ks >= 0 ? g_inj_ks : g_ks;
    kq[i].seq = ++g_inseq;
}

#define BQ 32
static struct { short state, clicks, x, y; uint32_t seq; } bq[BQ];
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
    bq[i].seq = ++g_inseq;
}

static void mouse_to(short x, short y)
{
    g_mx = x, g_my = y;
    if (G) {
        G->mx = g_mx;
        G->my = g_my;
        G->mbutton = g_mb;
        G->kstate = g_ks;
    }
}

/* ---- text: the menus' (Noto Sans, the fonts libvdi has beside the program; else fontconfig's sans-serif) ---- */
static cairo_font_face_t *g_face;
static double g_fsize = 13.0;

static void font_init(void)
{
    static int done;
    if (done)
        return;
    done = 1;
    FT_Library ft;
    FT_Face f;
    if (!FT_Init_FreeType(&ft) && !FT_New_Face(ft, "fonts/NOTOSANS.TTF", 0, &f))
        g_face = cairo_ft_font_face_create_for_ft_face(f, 0);
    else
        g_face = cairo_toy_font_face_create("sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
}

static void text_set(cairo_t *c)
{
    font_init();
    cairo_set_font_face(c, g_face);
    cairo_set_font_size(c, g_fsize);
}

static double text_w(const char *s)
{
    cairo_surface_t *sf = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 1, 1);
    cairo_t *c = cairo_create(sf);
    text_set(c);
    cairo_text_extents_t e;
    cairo_text_extents(c, s, &e);
    cairo_destroy(c);
    cairo_surface_destroy(sf);
    return e.x_advance;
}

/* a cairo picture put into a window */
static void put_surface(Window xw, cairo_surface_t *s, int x, int y)
{
    cairo_surface_flush(s);
    int w = cairo_image_surface_get_width(s), h = cairo_image_surface_get_height(s);
    XImage *im = XCreateImage(D, g_vis, 24, ZPixmap, 0, (char *)cairo_image_surface_get_data(s), (unsigned)w,
                              (unsigned)h, 32, cairo_image_surface_get_stride(s));
    if (!im)
        return;
    XPutImage(D, xw, g_gc, im, 0, 0, x, y, (unsigned)w, (unsigned)h);
    im->data = NULL;
    XDestroyImage(im);
}

static void rgb(cairo_t *c, unsigned v)
{
    cairo_set_source_rgb(c, ((v >> 16) & 0xFF) / 255.0, ((v >> 8) & 0xFF) / 255.0, (v & 0xFF) / 255.0);
}

/* the menus' colours: the AES's theme's (L4: the desktop's, look_x11.c), read again before each drawing */
static unsigned C_BAR = 0xF0F0F0, C_BOX = 0xFFFFFF, C_TEXT = 0x202020, C_GRAY = 0xA0A0A0, C_HOT = 0x3584E4,
                C_HOTTEXT = 0xFFFFFF, C_LINE = 0xC8C8C8, C_FRAME = 0xC8C8C8, C_BARTEXT = 0x202020;

static unsigned c24(struct theme_rgba c)
{
    return (unsigned)c.r << 16 | (unsigned)c.g << 8 | c.b;
}

static void colours_now(void)
{
    const struct theme *t = look();
    C_BAR = c24(t->color[TC_BAR]), C_BARTEXT = c24(t->color[TC_BAR_TEXT]);
    C_BOX = c24(t->color[TC_MENU]), C_TEXT = c24(t->color[TC_MENU_TEXT]), C_GRAY = c24(t->color[TC_MENU_DISABLED]);
    C_HOT = c24(t->color[TC_SELECTION]), C_HOTTEXT = c24(t->color[TC_SELECTION_TEXT]);
    C_LINE = c24(t->color[TC_MENU_SEPARATOR]), C_FRAME = c24(t->color[TC_MENU_FRAME]);
}

/* ---- menus: the bar's (libaes's copy of the program's tree, gemmenu.h) and menu_popup's, as one kind of list ---- */
static struct gem_menu *g_copy;             /* the program's menu, flattened by libaes's menu.c */
static short g_item_title[4096];            /* a menu item's object: its title's object */

struct mitem {
    char label[128], key[32];               /* "Open...", "^O" */
    short state;                            /* OS_DISABLED 8, OS_CHECKED 4 */
    int sep;                                /* a row of dashes */
    int id;                                 /* the bar's: its object; a pop-up's: its index in the list */
    int sub;                                /* its submenu's list, -1 none */
};
#define MI_MAX 2048
#define ML_MAX 128
static struct mitem g_mi[MI_MAX];
static int g_nmi;
static struct { int first, n; } g_ml[ML_MAX];
static int g_nml;

/* "  Open...   ^O" -> "Open..." and "^O"; a row of dashes: a separator */
static void item_split(const char *s, struct mitem *m)
{
    memset(m, 0, sizeof(*m));
    m->sub = -1;
    while (*s == ' ')
        s++;
    if (*s == '-') {
        m->sep = 1;
        return;
    }
    int k = 0;
    for (; *s && k < 126; s++) {
        if (s[0] == ' ' && s[1] == ' ') {   /* two blanks: what follows is the shortcut */
            while (*s == ' ')
                s++;
            snprintf(m->key, sizeof(m->key), "%s", s);
            break;
        }
        m->label[k++] = *s;
    }
    while (k && m->label[k - 1] == ' ')
        k--;
    m->label[k] = 0;
    k = (int)strlen(m->key);
    while (k && m->key[k - 1] == ' ')
        m->key[--k] = 0;
}

static const char *mtext(const struct gem_mobj *o)
{
    return o->text ? (const char *)g_copy + o->text : "";
}

/* the list of a drop-down box of the copy (its submenus' lists after it) */
static int ml_from_box(int box, int title, int depth)
{
    if (g_nml == ML_MAX)
        return -1;
    int li = g_nml++, subs[256], n = 0;
    g_ml[li].first = g_nmi;
    for (int i = g_copy->o[box].head; i >= 0 && i != box && (uint32_t)i < g_copy->n && g_nmi < MI_MAX && n < 256;
         i = g_copy->o[i].next) {
        const struct gem_mobj *o = &g_copy->o[i];
        if (o->flags & 0x80)                /* OF_HIDETREE */
            continue;
        if (i < 4096)
            g_item_title[i] = (short)title;
        struct mitem *m = &g_mi[g_nmi++];
        const char *t = mtext(o);
        if (*t == '\x01')
            t++;                            /* a menu item's mark (D130) */
        item_split(t, m);
        m->state = (short)o->state;
        m->id = i;
        subs[n] = -1;
        for (uint32_t k = 0; k < g_copy->nsub; k++)
            if (g_copy->sub[k].at == i)
                subs[n] = g_copy->sub[k].root;
        n++;
    }
    g_ml[li].n = n;
    for (int k = 0; k < n; k++)
        if (subs[k] >= 0 && depth < 4)
            g_mi[g_ml[li].first + k].sub = ml_from_box(subs[k], title, depth + 1);
    return li;
}

/* the bar's titles: GEM's menu tree -- the root; the bar, its active part and the titles in it; the screen, and a
 * drop-down box under it for each title, in the same order (GEM.PRG's menu.c) */
#define TMAX 32
static struct { int obj, box, x, w, off; char label[64]; } g_t[TMAX];
static int g_nt;
static uint32_t g_copy_seq = 0xFFFFFFFF;

static void bar_layout(void)
{
    g_nt = 0;
    if (!g_copy || g_copy->magic != GEM_MENU_MAGIC || g_copy->n < 4)
        return;
    g_copy_seq = g_copy->seq;
    int barbox = g_copy->o[0].head;
    int titles = barbox >= 0 ? g_copy->o[barbox].head : -1;
    int screen = barbox >= 0 ? g_copy->o[barbox].next : -1;
    if (titles < 0 || screen < 0)
        return;
    int x = 4;
    int t = g_copy->o[titles].head, d = g_copy->o[screen].head;
    for (; t >= 0 && t != titles && d >= 0 && d != screen && g_nt < TMAX; t = g_copy->o[t].next, d = g_copy->o[d].next) {
        struct mitem m;
        item_split(mtext(&g_copy->o[t]), &m);
        g_t[g_nt].obj = t;
        g_t[g_nt].box = d;
        g_t[g_nt].off = (g_copy->o[t].state & 0x8) != 0;
        snprintf(g_t[g_nt].label, sizeof(g_t[g_nt].label), "%s", m.label[0] ? m.label : "?");
        g_t[g_nt].x = x;
        g_t[g_nt].w = (int)text_w(g_t[g_nt].label) + 18;
        x += g_t[g_nt].w;
        g_nt++;
    }
    for (int k = 0; k < g_nt; k++) {        /* each item's title (MN_SELECTED's), its menu not yet opened */
        g_nml = 0, g_nmi = 0;
        ml_from_box(g_t[k].box, g_t[k].obj, 0);
    }
}

static int g_bar_hot = -1;                  /* the title whose menu is open */

static void bar_paint(int h)
{
    struct win *w = &W[h];
    if (!D || !w->bar || w->client.w <= 0)
        return;
    if (g_copy && g_copy->seq != g_copy_seq)
        bar_layout();
    colours_now();
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w->client.w, w->bar);
    cairo_t *c = cairo_create(s);
    rgb(c, C_BAR);
    cairo_paint(c);
    rgb(c, C_LINE);
    cairo_rectangle(c, 0, w->bar - 1, w->client.w, 1);
    cairo_fill(c);
    text_set(c);
    cairo_font_extents_t fe;
    cairo_font_extents(c, &fe);
    double base = (w->bar - (fe.ascent + fe.descent)) / 2 + fe.ascent;
    for (int k = 0; k < g_nt; k++) {
        int hot = k == g_bar_hot && order[0] == h;
        if (hot) {
            rgb(c, C_HOT);
            cairo_rectangle(c, g_t[k].x, 1, g_t[k].w, w->bar - 3);
            cairo_fill(c);
        }
        rgb(c, hot ? C_HOTTEXT : g_t[k].off ? C_GRAY : C_BARTEXT);
        cairo_move_to(c, g_t[k].x + 9, base);
        cairo_show_text(c, g_t[k].label);
    }
    cairo_destroy(c);
    put_surface(w->xw, s, 0, 0);
    cairo_surface_destroy(s);
}

/* a drop-down box on the screen */
#define BOXMAX 6
static struct mbox {
    Window xw;
    int list, hot;
    int x, y, w, h;
    int item_h[256], item_y[256];
} g_box[BOXMAX];
static int g_nbox;

static const int ITEM_H = 24, SEP_H = 9, PAD = 4;

static void box_paint(struct mbox *b)
{
    colours_now();
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, b->w, b->h);
    cairo_t *c = cairo_create(s);
    rgb(c, C_BOX);
    cairo_paint(c);
    rgb(c, C_FRAME);
    cairo_rectangle(c, 0.5, 0.5, b->w - 1, b->h - 1);
    cairo_set_line_width(c, 1);
    cairo_stroke(c);
    text_set(c);
    cairo_font_extents_t fe;
    cairo_font_extents(c, &fe);
    int first = g_ml[b->list].first, n = g_ml[b->list].n;
    for (int k = 0; k < n && k < 256; k++) {
        struct mitem *m = &g_mi[first + k];
        int y = b->item_y[k], ih = b->item_h[k];
        if (m->sep) {
            rgb(c, C_LINE);
            cairo_rectangle(c, 6, y + ih / 2, b->w - 12, 1);
            cairo_fill(c);
            continue;
        }
        int off = (m->state & 0x8) != 0, hot = k == b->hot && !off;
        if (hot) {
            rgb(c, C_HOT);
            cairo_rectangle(c, 2, y, b->w - 4, ih);
            cairo_fill(c);
        }
        rgb(c, hot ? C_HOTTEXT : off ? C_GRAY : C_TEXT);
        double base = y + (ih - (fe.ascent + fe.descent)) / 2 + fe.ascent;
        if (m->state & 0x4) {               /* OS_CHECKED: a tick */
            cairo_set_line_width(c, 1.6);
            cairo_move_to(c, 8, y + ih / 2.0);
            cairo_line_to(c, 12, y + ih / 2.0 + 4);
            cairo_line_to(c, 19, y + ih / 2.0 - 5);
            cairo_stroke(c);
        }
        cairo_move_to(c, 26, base);
        cairo_show_text(c, m->label);
        if (m->key[0]) {
            cairo_move_to(c, b->w - 14 - text_w(m->key), base);
            cairo_show_text(c, m->key);
        }
        if (m->sub >= 0) {                  /* a submenu: an arrow */
            cairo_move_to(c, b->w - 14, y + ih / 2.0 - 4);
            cairo_line_to(c, b->w - 9, y + ih / 2.0);
            cairo_line_to(c, b->w - 14, y + ih / 2.0 + 4);
            cairo_close_path(c);
            cairo_fill(c);
        }
    }
    cairo_destroy(c);
    put_surface(b->xw, s, 0, 0);
    cairo_surface_destroy(s);
}

static void box_open(int list, int x, int y, int beside)
{
    if (g_nbox == BOXMAX || list < 0)
        return;
    struct mbox *b = &g_box[g_nbox];
    memset(b, 0, sizeof(*b));
    b->list = list;
    b->hot = -1;
    int first = g_ml[list].first, n = g_ml[list].n, wmax = 80, yy = PAD;
    for (int k = 0; k < n && k < 256; k++) {
        struct mitem *m = &g_mi[first + k];
        b->item_y[k] = yy;
        b->item_h[k] = m->sep ? SEP_H : ITEM_H;
        yy += b->item_h[k];
        int tw = (int)text_w(m->label) + (m->key[0] ? (int)text_w(m->key) + 32 : 0);
        if (tw > wmax)
            wmax = tw;
    }
    b->w = wmax + 26 + 30;
    b->h = yy + PAD;
    /* on the screen: to the left of the parent, or above, where it would run past it */
    if (x + b->w > g_fbw)
        x = beside ? beside - b->w : g_fbw - b->w;
    if (y + b->h > g_fbh)
        y = g_fbh - b->h;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    b->x = x, b->y = y;
    XSetWindowAttributes a;
    a.override_redirect = True;
    a.save_under = True;
    a.event_mask = ExposureMask;
    b->xw = XCreateWindow(D, g_root, x, y, (unsigned)b->w, (unsigned)b->h, 0, CopyFromParent, InputOutput,
                          CopyFromParent, CWOverrideRedirect | CWSaveUnder | CWEventMask, &a);
    XMapRaised(D, b->xw);
    g_nbox++;
    box_paint(b);
}

static void box_close_to(int n)             /* the boxes above the first n closed */
{
    while (g_nbox > n) {
        g_nbox--;
        XDestroyWindow(D, g_box[g_nbox].xw);
    }
}

/* the box and its item at a place of the screen: the box's index, -1 none */
static int box_at(int x, int y, int *item)
{
    for (int k = g_nbox - 1; k >= 0; k--) {
        struct mbox *b = &g_box[k];
        if (x < b->x || x >= b->x + b->w || y < b->y || y >= b->y + b->h)
            continue;
        *item = -1;
        int n = g_ml[b->list].n;
        for (int i = 0; i < n && i < 256; i++)
            if (y - b->y >= b->item_y[i] && y - b->y < b->item_y[i] + b->item_h[i])
                *item = i;
        return k;
    }
    return -1;
}

static struct mitem *box_item(int k, int i)
{
    return i >= 0 && i < g_ml[g_box[k].list].n ? &g_mi[g_ml[g_box[k].list].first + i] : NULL;
}

static int usable(const struct mitem *m) { return m && !m->sep && !(m->state & 0x8); }

static void box_hot(int k, int i)
{
    struct mbox *b = &g_box[k];
    if (b->hot == i)
        return;
    b->hot = i;
    box_close_to(k + 1);
    box_paint(b);
    struct mitem *m = box_item(k, i);
    if (usable(m) && m->sub >= 0)
        box_open(m->sub, b->x + b->w - 4, b->y + b->item_y[i] - PAD, b->x);
}

static int g_pick = -1;                     /* a test script's choice for the next menu (AESW_INJECT pick:) */
static char g_mshot[256];                   /* mshot:FILE -- the next menu's picture, saved before pick: chooses */
static void handle_event(XEvent *e);
static void flush_dirty(void);

static void save_window_png(Window xw, const char *path)
{
    XWindowAttributes wa;
    if (!XGetWindowAttributes(D, xw, &wa))
        return;
    XImage *im = XGetImage(D, xw, 0, 0, (unsigned)wa.width, (unsigned)wa.height, AllPlanes, ZPixmap);
    if (!im)
        return;
    png_of(path, im->data, wa.width, wa.height, im->bytes_per_line);
    XDestroyImage(im);
}

/* The menu's own loop (as Windows's TrackPopupMenu): the pointer and the keys ours until an item is chosen (its id)
 * or none (-1).  BARWIN: the bar's window, its title TITLE open first; else a pop-up's list at X, Y. */
static int menu_track(int barwin, int title, int list, int x, int y)
{
    if (!D)
        return -1;
    Window grab = barwin ? W[barwin].xw : (norder ? W[order[0]].xw : g_root);
    if (barwin) {
        g_bar_hot = title;
        bar_paint(barwin);
        box_open(g_t[title].box >= 0 ? list : -1, W[barwin].client.x + g_t[title].x, W[barwin].client.y + W[barwin].bar, 0);
    } else {
        box_open(list, x, y, 0);
    }
    XGrabPointer(D, grab, False, ButtonPressMask | ButtonReleaseMask | PointerMotionMask, GrabModeAsync, GrabModeAsync,
                 None, None, CurrentTime);
    XGrabKeyboard(D, grab, False, GrabModeAsync, GrabModeAsync, CurrentTime);
    XFlush(D);
    int64_t opened = now_ms();
    int chosen = -1, done = 0, moved = 0;
    while (!done && g_nbox) {
        if (g_pick >= 0 && now_ms() - opened > 300) {     /* a test's choice: the top box's item */
            if (g_mshot[0]) {
                save_window_png(g_box[g_nbox - 1].xw, g_mshot);
                fprintf(stderr, "AESX11: mshot %s\n", g_mshot);
                g_mshot[0] = 0;
            }
            struct mitem *m = box_item(g_nbox - 1, g_pick);
            chosen = barwin ? (usable(m) ? m->id : -1) : g_pick;
            g_pick = -1;
            break;
        }
        if (!XPending(D)) {
            struct pollfd p = { ConnectionNumber(D), POLLIN, 0 };
            poll(&p, 1, 50);
            continue;
        }
        XEvent e;
        XNextEvent(D, &e);
        if (e.type == MotionNotify || e.type == ButtonPress || e.type == ButtonRelease) {
            int rx = e.type == MotionNotify ? e.xmotion.x_root : e.xbutton.x_root;
            int ry = e.type == MotionNotify ? e.xmotion.y_root : e.xbutton.y_root;
            int item = -1, k = box_at(rx, ry, &item);
            if (e.type == MotionNotify)
                moved = 1;
            if (k >= 0) {
                if (e.type == MotionNotify)
                    box_hot(k, item);
                else if (e.type == ButtonRelease && (moved || now_ms() - opened > 400)) {
                    struct mitem *m = box_item(k, item);
                    if (usable(m) && m->sub < 0) {
                        chosen = m->id;
                        done = 1;
                    }
                }
                continue;
            }
            /* over the bar: another title's menu */
            if (barwin && ry >= W[barwin].client.y && ry < W[barwin].client.y + W[barwin].bar &&
                rx >= W[barwin].client.x && rx < W[barwin].client.x + W[barwin].client.w) {
                for (int t = 0; t < g_nt; t++)
                    if (rx - W[barwin].client.x >= g_t[t].x && rx - W[barwin].client.x < g_t[t].x + g_t[t].w &&
                        t != g_bar_hot && !g_t[t].off) {
                        box_close_to(0);
                        g_nml = 0, g_nmi = 0;
                        g_bar_hot = t;
                        bar_paint(barwin);
                        box_open(ml_from_box(g_t[t].box, g_t[t].obj, 0), W[barwin].client.x + g_t[t].x,
                                 W[barwin].client.y + W[barwin].bar, 0);
                    }
                if (e.type == ButtonPress && moved)
                    done = 1;                   /* the open title clicked again: closed */
                continue;
            }
            if (e.type == ButtonPress || (e.type == ButtonRelease && moved && now_ms() - opened > 400 && !barwin))
                done = 1;                       /* elsewhere: none */
            continue;
        }
        if (e.type == KeyPress) {
            KeySym ks = XLookupKeysym(&e.xkey, 0);
            struct mbox *b = &g_box[g_nbox - 1];
            int n = g_ml[b->list].n, k = g_nbox - 1;
            if (ks == XK_Escape) {
                if (g_nbox > 1)
                    box_close_to(g_nbox - 1);
                else
                    done = 1;
            } else if (ks == XK_Down || ks == XK_Up) {
                int i = b->hot;
                for (int step = 0; step < n; step++) {
                    i = ks == XK_Down ? (i + 1) % n : (i <= 0 ? n - 1 : i - 1);
                    if (usable(box_item(k, i)))
                        break;
                }
                box_hot(k, i);
            } else if (ks == XK_Right) {
                struct mitem *m = box_item(k, b->hot);
                if (usable(m) && m->sub >= 0 && g_nbox > k + 1)
                    box_hot(k + 1, 0);
                else if (barwin && g_nbox == 1 && g_nt > 1) {
                    int t = (g_bar_hot + 1) % g_nt;
                    box_close_to(0);
                    g_nml = 0, g_nmi = 0;
                    g_bar_hot = t;
                    bar_paint(barwin);
                    box_open(ml_from_box(g_t[t].box, g_t[t].obj, 0), W[barwin].client.x + g_t[t].x,
                             W[barwin].client.y + W[barwin].bar, 0);
                }
            } else if (ks == XK_Left) {
                if (g_nbox > 1)
                    box_close_to(g_nbox - 1);
                else if (barwin && g_nt > 1) {
                    int t = (g_bar_hot + g_nt - 1) % g_nt;
                    box_close_to(0);
                    g_nml = 0, g_nmi = 0;
                    g_bar_hot = t;
                    bar_paint(barwin);
                    box_open(ml_from_box(g_t[t].box, g_t[t].obj, 0), W[barwin].client.x + g_t[t].x,
                             W[barwin].client.y + W[barwin].bar, 0);
                }
            } else if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_space) {
                struct mitem *m = box_item(k, b->hot);
                if (usable(m) && m->sub < 0) {
                    chosen = m->id;
                    done = 1;
                } else if (usable(m))
                    box_hot(k + 1, 0);
            }
            continue;
        }
        if (e.type == Expose && e.xexpose.count == 0) {
            int k;
            for (k = 0; k < g_nbox && g_box[k].xw != e.xexpose.window; k++)
                ;
            if (k < g_nbox) {
                box_paint(&g_box[k]);
                continue;
            }
        }
        if (e.type == KeyRelease || e.type == ButtonPress || e.type == ButtonRelease)
            continue;
        handle_event(&e);                       /* the windows' Expose, ConfigureNotify, the selections */
    }
    box_close_to(0);
    XUngrabPointer(D, CurrentTime);
    XUngrabKeyboard(D, CurrentTime);
    g_bar_hot = -1;
    if (barwin)
        bar_paint(barwin);
    XFlush(D);
    g_mb = 0;                                   /* the menu took the button's release */
    if (G)
        G->mbutton = 0;
    return chosen;
}

static void menu_chosen(int item)
{
    int title = item >= 0 && item < 4096 ? g_item_title[item] : 0;
    short *m = post_msg(10, norder ? order[0] : 0, (struct rect){ (short)item, 0, 0, 0 });   /* MN_SELECTED */
    m[3] = (short)title;
    m[4] = (short)item;
    m[5] = m[6] = m[7] = 0;
}

/* the bar's title TITLE opened (a click on it, or a test's mbar:) */
static void bar_open(int h, int title)
{
    if (title < 0 || title >= g_nt || g_t[title].off)
        return;
    g_nml = 0, g_nmi = 0;
    int list = ml_from_box(g_t[title].box, g_t[title].obj, 0);
    int item = menu_track(h, title, list, 0, 0);
    if (item >= 0)
        menu_chosen(item);
}

/* menu_popup: the shell's pop-up menu (libaes's menu.c flattens the box, spike\aesx\menu_native.inc) */
struct aesw_mitem {
    const char *text;
    short state, kind;                      /* kind: 0 an item, 1 its submenu follows, 2 a submenu's end */
};

static int ml_from_flat(const struct aesw_mitem *it, int n, int *i, int depth)
{
    if (g_nml == ML_MAX)
        return -1;
    int li = g_nml++, starts[256], cnt = 0;
    g_ml[li].first = g_nmi;
    while (*i < n && g_nmi < MI_MAX && cnt < 256) {
        const struct aesw_mitem *e = &it[*i];
        if (e->kind == 2) {
            (*i)++;
            break;
        }
        int idx = (*i)++;
        struct mitem *m = &g_mi[g_nmi++];
        item_split(e->text ? e->text : "", m);
        m->state = e->state;
        m->id = idx;
        starts[cnt] = -1;
        if (e->kind == 1) {                 /* its submenu's items follow, to their end: skipped for now */
            starts[cnt] = *i;
            int d = 1;
            while (*i < n && d > 0) {
                if (it[*i].kind == 1)
                    d++;
                else if (it[*i].kind == 2)
                    d--;
                (*i)++;
            }
        }
        cnt++;
    }
    g_ml[li].n = cnt;
    for (int k = 0; k < cnt; k++)
        if (starts[k] >= 0 && depth < 4) {
            int j = starts[k];
            g_mi[g_ml[li].first + k].sub = ml_from_flat(it, n, &j, depth + 1);
        }
    return li;
}

int aesw_menu_popup(const struct aesw_mitem *it, int n, short x, short y)
{
    if (!D || !norder || n <= 0)
        return -2;                          /* no window of ours: the AES's own */
    g_nml = 0, g_nmi = 0;
    int i = 0, list = ml_from_flat(it, n, &i, 0);
    int r = menu_track(0, 0, list, x, y);
    return r >= 0 && r < n ? r : -1;
}

static void menu_attach_all(void)
{
    bar_layout();
    for (int h = 1; h < WMAX; h++) {
        struct win *w = &W[h];
        if (!w->used || !w->open || !barred(w->kind))
            continue;
        int bar = g_menu_on ? g_barh : 0;
        if (bar == w->bar) {
            bar_paint(h);
            continue;
        }
        struct rect was = w->work;
        w->bar = bar;                       /* the bar takes its height from the work area, as Windows's does */
        sync_rects(h);
        if (was.w != w->work.w || was.h != w->work.h)
            post_msg(AM_SIZED, h, w->cur);
        post_redraw(h, w->work);
        bar_paint(h);
    }
}

/* ---- the cursor: the AES's mouse form (vsc_form's 37 words: hot spot, planes, colours, mask, data) ---- */
static unsigned char bit_rev(unsigned char b)
{
    b = (unsigned char)((b & 0xF0) >> 4 | (b & 0x0F) << 4);
    b = (unsigned char)((b & 0xCC) >> 2 | (b & 0x33) << 2);
    return (unsigned char)((b & 0xAA) >> 1 | (b & 0x55) << 1);
}

static void cursor_update(void)
{
    if (!G || !D || G->form_seq == g_form_seq)
        return;
    g_form_seq = G->form_seq;
    const int16_t *f = G->cur_form;
    char src[32], msk[32];
    for (int y = 0; y < 16; y++) {
        uint16_t m = (uint16_t)f[5 + y], d = (uint16_t)f[21 + y], vis = (uint16_t)(m | d);
        src[y * 2] = (char)bit_rev((unsigned char)(d >> 8));       /* X's bitmaps: the first pixel the low bit */
        src[y * 2 + 1] = (char)bit_rev((unsigned char)d);
        msk[y * 2] = (char)bit_rev((unsigned char)(vis >> 8));
        msk[y * 2 + 1] = (char)bit_rev((unsigned char)vis);
    }
    Pixmap ps = XCreateBitmapFromData(D, g_root, src, 16, 16), pm = XCreateBitmapFromData(D, g_root, msk, 16, 16);
    XColor black = { 0, 0, 0, 0, DoRed | DoGreen | DoBlue, 0 }, white = { 0, 0xFFFF, 0xFFFF, 0xFFFF, DoRed | DoGreen | DoBlue, 0 };
    Cursor c = XCreatePixmapCursor(D, ps, pm, &black, &white, (unsigned)(f[0] & 15), (unsigned)(f[1] & 15));
    XFreePixmap(D, ps);
    XFreePixmap(D, pm);
    if (g_cursor)
        XFreeCursor(D, g_cursor);
    g_cursor = c;
    for (int h = 1; h < WMAX; h++)
        if (W[h].used && W[h].open)
            XDefineCursor(D, W[h].xw, c);
    for (int k = 0; k < novl; k++)
        XDefineCursor(D, O[k].xw, c);
}

void gemsys_wake(void)
{
    if (G) {
        G->cur_done = G->cur_seq;
        cursor_update();
    }
}

/* ---- the keys ---- */
static const struct { KeySym ks; uint16_t word; } special[] = {
    { XK_F1, 0x3B00 }, { XK_F2, 0x3C00 }, { XK_F3, 0x3D00 }, { XK_F4, 0x3E00 }, { XK_F5, 0x3F00 },
    { XK_F6, 0x4000 }, { XK_F7, 0x4100 }, { XK_F8, 0x4200 }, { XK_F9, 0x4300 }, { XK_F10, 0x4400 },
    { XK_F11, 0x5700 }, { XK_F12, 0x5800 },
    { XK_Up, 0x4800 }, { XK_Down, 0x5000 }, { XK_Left, 0x4B00 }, { XK_Right, 0x4D00 },
    { XK_Home, 0x4700 }, { XK_End, 0x4F00 }, { XK_Prior, 0x4900 }, { XK_Next, 0x5100 },
    { XK_Insert, 0x5200 }, { XK_Delete, 0x537F }, { XK_Help, 0x6200 },
    { XK_KP_Up, 0x4800 }, { XK_KP_Down, 0x5000 }, { XK_KP_Left, 0x4B00 }, { XK_KP_Right, 0x4D00 },
    { XK_KP_Home, 0x4700 }, { XK_KP_End, 0x4F00 }, { XK_KP_Prior, 0x4900 }, { XK_KP_Next, 0x5100 },
    { XK_KP_Insert, 0x5200 }, { XK_KP_Delete, 0x537F },
    { XK_ISO_Left_Tab, 0x0F09 }, { XK_KP_Enter, 0x720D },
};

void axl_set_shift(long s);                 /* (tos_posix.c: Kbshift's) */

/* L3: XBIOS's Keytbl(-1, -1, -1) -- the keyboard's tables, a scan code's character unshifted, shifted, with Caps Lock:
 * the X layout's own (its keycode the scan code plus 8), Latin-1's characters only, as TOS's tables hold them.
 * AESXCL's ax_key_norm reads it: Alt and a caption's letter on the layout in force */
void *Keytbl(void *unshift, void *shift, void *caps)
{
    (void)unshift, (void)shift, (void)caps;
    static unsigned char t[3][128];
    static unsigned char *p[3] = { t[0], t[1], t[2] };
    if (!D)
        return NULL;
    for (int s = 1; s < 128; s++)
        for (int l = 0; l < 2; l++) {
            KeySym k = XkbKeycodeToKeysym(D, (KeyCode)(s + 8), 0, l);
            t[l][s] = k >= 0x20 && k <= 0xFF ? (unsigned char)k : 0;
        }
    for (int s = 1; s < 128; s++)       /* (Caps Lock: a letter shifted, the rest as they are) */
        t[2][s] = t[0][s] >= 'a' && t[0][s] <= 'z' ? t[1][s] : t[0][s];
    return p;
}

static void ks_now(short k)
{
    g_ks = k;
    if (G)
        G->kstate = k;
    axl_set_shift(k);
}

static short modifier_bit(KeySym k)
{
    switch (k) {
    case XK_Shift_R: return 1;
    case XK_Shift_L: return 2;
    case XK_Control_L: case XK_Control_R: return 4;
    case XK_Alt_L: case XK_Alt_R: case XK_Meta_L: case XK_Meta_R: return 8;
    default: return 0;
    }
}

/* the shift keys from an event's state (which shift key: the one last pressed, else the left) */
static void ks_from_state(unsigned st)
{
    short k = 0;
    if (st & ShiftMask)
        k |= (g_ks & 3) ? (g_ks & 3) : 2;
    if (st & ControlMask)
        k |= 4;
    if (st & Mod1Mask)
        k |= 8;
    ks_now(k);
}

/* UTF-8's next character, *s past it */
static uint32_t utf8_next(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    uint32_t c = *p++;
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (more)
        c &= 0x3F >> more;
    while (more-- && (*p & 0xC0) == 0x80)
        c = c << 6 | (*p++ & 0x3F);
    *s = (const char *)p;
    return c;
}

static uint32_t keysym_uc(KeySym k)
{
    if ((k >= 0x20 && k <= 0x7E) || (k >= 0xA0 && k <= 0xFF))
        return (uint32_t)k;
    if ((k & 0xFF000000) == 0x01000000)
        return (uint32_t)(k & 0xFFFFFF);
    return 0;
}

static void key_event(XKeyEvent *e)
{
    char buf[64];
    KeySym ks = NoSymbol;
    Status st = XLookupNone;
    int n;
    if (g_ic) {
        n = Xutf8LookupString(g_ic, e, buf, sizeof(buf) - 1, &ks, &st);
        if (st == XBufferOverflow)
            n = 0;
        if (st != XLookupChars && st != XLookupBoth)
            n = 0;
        if (st != XLookupKeySym && st != XLookupBoth)
            ks = st == XLookupChars ? NoSymbol : ks;
    } else {
        n = XLookupString(e, buf, sizeof(buf) - 1, &ks, NULL);
        if (n == 1 && (unsigned char)buf[0] >= 0x80) {     /* (Latin-1 without an input method) */
            uint32_t c = (unsigned char)buf[0];
            buf[0] = (char)(0xC0 | c >> 6), buf[1] = (char)(0x80 | (c & 0x3F)), n = 2;
        }
    }
    buf[n < 0 ? 0 : n] = 0;
    short mb = modifier_bit(ks);
    if (mb) {                               /* a shift key pressed: the state after it */
        ks_now((short)(g_ks | mb));
        return;
    }
    ks_from_state(e->state);
    for (size_t k = 0; ks != NoSymbol && k < sizeof(special) / sizeof(special[0]); k++)
        if (special[k].ks == ks) {
            post_key(special[k].word, 0);
            return;
        }
    unsigned scan = e->keycode >= 8 && e->keycode - 8 < 0x59 ? e->keycode - 8 : 0;   /* the PC's: GEM's */
    if (!n && ks != NoSymbol && (e->state & (ControlMask | Mod1Mask))) {
        uint32_t c = keysym_uc(ks);         /* Control or Alt with a key that gives no character: the key's own */
        if (c && c < 0x80) {
            post_key((uint16_t)(scan << 8 | c), c);
            return;
        }
    }
    const char *p = buf;
    int count = 0;
    for (const char *q = buf; *q; utf8_next(&q))
        count++;
    while (*p) {
        uint32_t c = utf8_next(&p);
        unsigned sc = count == 1 ? scan : 0;    /* an input method's text: no key of its own */
        post_key((uint16_t)(sc << 8 | (c < 0x80 ? c : 0x7F)), c);
    }
}

/* ---- the clipboard: the CLIPBOARD selection; the scrap a folder of ours, its SCRAP.TXT the selection's text ---- */
static Window g_clipwin;
static char g_scrap[512];
static char *g_scrap_last;                  /* SCRAP.TXT's text as last exchanged with the selection */
static char *g_clip_text;                   /* the text we hold as the selection's owner */
static int g_clip_owned;
static int64_t g_scrap_check;

static void scrap_remember(const char *s)
{
    free(g_scrap_last);
    g_scrap_last = s ? strdup(s) : NULL;
}

static void mkdirs(const char *p)
{
    char b[512];
    snprintf(b, sizeof(b), "%s", p);
    for (char *s = b + 1; *s; s++)
        if (*s == '/') {
            *s = 0;
            mkdir(b, 0700);
            *s = '/';
        }
    mkdir(b, 0700);
}

static void scrap_dir(void)
{
    if (g_scrap[0])
        return;
    const char *x = getenv("XDG_CACHE_HOME"), *home = getenv("HOME");
    if (x && *x)
        snprintf(g_scrap, sizeof(g_scrap), "%s/AESXCL/scrap/", x);
    else
        snprintf(g_scrap, sizeof(g_scrap), "%s/.cache/AESXCL/scrap/", home && *home ? home : "/tmp");
    mkdirs(g_scrap);
}

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *s = n >= 0 ? malloc((size_t)n + 1) : NULL;
    if (s) {
        n = (long)fread(s, 1, (size_t)n, f);
        s[n] = 0;
    }
    fclose(f);
    return s;
}

static void clip_window(void)
{
    if (!g_clipwin && D) {
        g_clipwin = XCreateSimpleWindow(D, g_root, -10, -10, 1, 1, 0, 0, 0);
        XSelectInput(D, g_clipwin, PropertyChangeMask);
    }
}

/* SCRAP.TXT written by the program: the selection's, ours to give */
static void scrap_to_clip(void)
{
    if (!g_scrap[0] || !D)
        return;
    char p[600];
    snprintf(p, sizeof(p), "%sSCRAP.TXT", g_scrap);
    char *s = read_file(p);
    if (!s)
        return;
    if (g_scrap_last && !strcmp(s, g_scrap_last)) {     /* what was exchanged last: nothing new */
        free(s);
        return;
    }
    scrap_remember(s);
    free(g_clip_text);
    g_clip_text = s;
    clip_window();
    XSetSelectionOwner(D, A_CLIPBOARD, g_clipwin, g_time ? g_time : CurrentTime);
    g_clip_owned = XGetSelectionOwner(D, A_CLIPBOARD) == g_clipwin;
    XFlush(D);
}

static void selection_request(XSelectionRequestEvent *r)
{
    XSelectionEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SelectionNotify;
    ev.requestor = r->requestor;
    ev.selection = r->selection;
    ev.target = r->target;
    ev.time = r->time;
    Atom prop = r->property != None ? r->property : r->target;
    ev.property = None;
    if (r->selection == A_CLIPBOARD && g_clip_owned && g_clip_text) {
        if (r->target == A_TARGETS) {
            Atom t[4] = { A_TARGETS, A_UTF8, XA_STRING, A_TEXT };
            XChangeProperty(D, r->requestor, prop, XA_ATOM, 32, PropModeReplace, (unsigned char *)t, 4);
            ev.property = prop;
        } else if (r->target == A_UTF8 || r->target == A_TEXT || r->target == XA_STRING) {
            XChangeProperty(D, r->requestor, prop, r->target == XA_STRING ? XA_STRING : A_UTF8, 8, PropModeReplace,
                            (unsigned char *)g_clip_text, (int)strlen(g_clip_text));
            ev.property = prop;
        }
    }
    XSendEvent(D, r->requestor, False, 0, (XEvent *)&ev);
    XFlush(D);
}

/* the selection's text into SCRAP.TXT (scrp_read): asked of its owner, up to a second */
static void clip_to_scrap(void)
{
    if (!D || g_clip_owned)
        return;                             /* ours: SCRAP.TXT is it */
    Window owner = XGetSelectionOwner(D, A_CLIPBOARD);
    if (owner == None)
        return;
    clip_window();
    Atom tries[2] = { A_UTF8, XA_STRING };
    for (int t = 0; t < 2; t++) {
        XDeleteProperty(D, g_clipwin, A_CLIPPROP);
        XConvertSelection(D, A_CLIPBOARD, tries[t], A_CLIPPROP, g_clipwin, g_time ? g_time : CurrentTime);
        XFlush(D);
        int64_t end = now_ms() + 1000;
        XEvent e;
        int got = 0;
        while (now_ms() < end) {
            if (XCheckTypedWindowEvent(D, g_clipwin, SelectionNotify, &e)) {
                got = 1;
                break;
            }
            if (XCheckTypedEvent(D, SelectionRequest, &e)) {
                selection_request(&e.xselectionrequest);
                continue;
            }
            struct pollfd p = { ConnectionNumber(D), POLLIN, 0 };
            poll(&p, 1, 20);
        }
        if (!got)
            return;
        if (e.xselection.property == None)
            continue;                       /* not that kind: the next */
        Atom type;
        int fmt;
        unsigned long n, after;
        unsigned char *data = NULL;
        if (XGetWindowProperty(D, g_clipwin, A_CLIPPROP, 0, 4 << 20, True, AnyPropertyType, &type, &fmt, &n, &after,
                               &data) != Success || !data)
            return;
        if (type != A_INCR && fmt == 8) {   /* (a large one, INCR's in parts: not yet) */
            char p[600];
            snprintf(p, sizeof(p), "%sSCRAP.TXT", g_scrap);
            FILE *f = fopen(p, "wb");
            if (f) {
                fwrite(data, 1, n, f);
                fclose(f);
                char *s = malloc(n + 1);
                memcpy(s, data, n);
                s[n] = 0;
                scrap_remember(s);
                free(s);
            }
        }
        XFree(data);
        return;
    }
}

/* the program ends: the text it gave to the clipboard manager, if one runs, so it stays (SAVE_TARGETS) */
static void clip_hand_over(void)
{
    if (!D || !g_clip_owned || XGetSelectionOwner(D, A_MANAGER) == None)
        return;
    XConvertSelection(D, A_MANAGER, A_SAVE_TARGETS, None, g_clipwin, g_time ? g_time : CurrentTime);
    XFlush(D);
    int64_t end = now_ms() + 1000;
    while (now_ms() < end) {
        XEvent e;
        if (XCheckTypedWindowEvent(D, g_clipwin, SelectionNotify, &e))
            return;
        if (XCheckTypedEvent(D, SelectionRequest, &e)) {
            selection_request(&e.xselectionrequest);
            continue;
        }
        struct pollfd p = { ConnectionNumber(D), POLLIN, 0 };
        poll(&p, 1, 20);
    }
}

static void scrap_tick(void)
{
    int64_t now = now_ms();
    if (now < g_scrap_check)
        return;
    g_scrap_check = now + 300;
    scrap_to_clip();
}

/* ---- a test's answers to the next modal box (AESW_INJECT dlg:N, file:NAME) ---- */
/* the alert's buttons, as libaes's form_alert tells them (linux\build.py's patch): their words and places */
static struct { char word[64]; struct rect r; } g_ab[8];
static int g_nab, g_ab_new;

void aesw_alert_buttons(int n, const char *words, int room, const short *xywh)
{
    g_nab = n < 8 ? n : 8;
    for (int k = 0; k < g_nab; k++) {
        snprintf(g_ab[k].word, sizeof(g_ab[k].word), "%s", words + (size_t)k * room);
        g_ab[k].r = (struct rect){ xywh[4 * k], xywh[4 * k + 1], xywh[4 * k + 2], xywh[4 * k + 3] };
    }
    g_ab_new = 1;
}

static int g_dlg = -1;                      /* dlg:N -- Windows's button id: 1 OK, 2 Cancel, 6 Yes, 7 No */
static char g_file[256];                    /* file:NAME -- the file selector's name */
static int g_file_on;
static int64_t g_answer_at;                 /* the answer's time: the box up a moment */
static int g_answer_alert;                  /* that box an alert (its buttons told), else a dialog of the AES's */

static void answer_arm(void)
{
    if ((g_dlg >= 0 || g_file_on) && !g_answer_at) {
        g_answer_at = now_ms() + 400;
        g_answer_alert = g_ab_new;
    }
    g_ab_new = 0;
}

/* the alert's button with the id's word clicked (as GemX's gate ax0 does, by GEMTRACE's lines); a dialog's (GemX's
 * colour, font, file dialogs) Return for OK and Yes, Escape for Cancel and No; the file selector: its name field
 * cleared (Escape), the name typed, Return */
static void answer_tick(void)
{
    if (!g_answer_at || now_ms() < g_answer_at)
        return;
    g_answer_at = 0;
    if (g_file_on) {
        g_file_on = 0;
        post_key(0x011B, 0x1B);
        for (const char *p = g_file; *p;) {
            uint32_t c = utf8_next(&p);
            post_key((uint16_t)(c < 0x80 ? c : 0x7F), c);
        }
        post_key(0x1C0D, 0x0D);
        return;
    }
    int id = g_dlg;
    g_dlg = -1;
    const char *word = id == 1 ? "OK" : id == 2 ? "Cancel" : id == 6 ? "Yes" : id == 7 ? "No" : "";
    if (g_answer_alert)
        for (int k = 0; k < g_nab; k++) {
            const char *w = g_ab[k].word;
            while (*w == ' ')
                w++;
            size_t n = strlen(word);
            if (n && !strncasecmp(w, word, n) && (w[n] == 0 || w[n] == ' ')) {
                mouse_to((short)(g_ab[k].r.x + g_ab[k].r.w / 2), (short)(g_ab[k].r.y + g_ab[k].r.h / 2));
                g_mb = 1;
                post_button(1, 1);
                g_mb = 0;
                post_button(0, 1);
                return;
            }
        }
    if (id == 1 || id == 6)
        post_key(0x1C0D, 0x0D);
    else
        post_key(0x011B, 0x1B);
}

/* ---- overlays ---- */
static void ovl_open(int kind, struct rect r)
{
    if (kind == 0)
        answer_arm();
    if (novl == OMAX || !D || r.w <= 0 || r.h <= 0)
        return;
    XSetWindowAttributes a;
    a.override_redirect = True;
    a.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | KeyPressMask |
                   KeyReleaseMask;
    a.background_pixmap = None;
    struct ovl *o = &O[novl++];
    o->xw = XCreateWindow(D, g_root, r.x, r.y, (unsigned)r.w, (unsigned)r.h, 0, CopyFromParent, InputOutput,
                          CopyFromParent, CWOverrideRedirect | CWEventMask | CWBackPixmap, &a);
    o->r = r;
    o->kind = kind;
    if (g_cursor)
        XDefineCursor(D, o->xw, g_cursor);
    XMapRaised(D, o->xw);
    if (g_img)
        XPutImage(D, o->xw, g_gc, g_img, r.x, r.y, 0, 0, (unsigned)r.w, (unsigned)r.h);
    XFlush(D);
}

static void ovl_close(void)
{
    if (!novl)
        return;
    struct ovl *o = &O[--novl];
    XDestroyWindow(D, o->xw);               /* what was under it: an Expose */
    XFlush(D);
}

/* ---- what was drawn, to the windows ---- */
static int g_upd;                           /* wind_update's BEG_UPDATE..END_UPDATE: shown when the last ends */
static long g_nflush;

static void put_fb(Window xw, struct rect src, int dx, int dy)
{
    if (!g_img || src.w <= 0 || src.h <= 0)
        return;
    if (g_use_shm)
        XShmPutImage(D, xw, g_gc, g_img, src.x, src.y, dx, dy, (unsigned)src.w, (unsigned)src.h, False);
    else
        XPutImage(D, xw, g_gc, g_img, src.x, src.y, dx, dy, (unsigned)src.w, (unsigned)src.h);
}

static void flush_dirty(void)
{
    if (!g_dirty || g_upd > 0)
        return;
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
    if (x1 < 0 || !D)
        return;
    struct rect d = { (short)x0, (short)y0, (short)(x1 - x0), (short)(y1 - y0) };
    int put = 0;
    for (int k = 0; k < norder + novl; k++) {
        Window xw = k < norder ? W[order[k]].xw : O[k - norder].xw;
        struct rect src = k < norder ? W[order[k]].work : O[k - norder].r;
        int bar = k < norder ? W[order[k]].bar : 0;
        if (k < norder && !W[order[k]].mapped)
            continue;
        struct rect i = rect_and(src, d);
        if (rect_empty(i))
            continue;
        put_fb(xw, i, i.x - src.x, i.y - src.y + bar);  /* (X clips it to what is seen of the window) */
        put = 1;
        g_nflush++;
    }
    if (put)
        XSync(D, False);                    /* (the framebuffer read before the program draws on) */
}

/* ---- the windows' X side ---- */
static void frame_extents_set(long *e)
{
    if (e[0] == g_fl && e[1] == g_fr && e[2] == g_ft && e[3] == g_fbt)
        return;
    g_fl = (int)e[0], g_fr = (int)e[1], g_ft = (int)e[2], g_fbt = (int)e[3];
    for (int h = 1; h < WMAX; h++)
        if (W[h].used && W[h].open)
            sync_rects(h);
}

static void frame_extents_read(Window xw)
{
    Atom t;
    int f;
    unsigned long n, after;
    unsigned char *p = NULL;
    if (XGetWindowProperty(D, xw, A_FRAME, 0, 4, False, XA_CARDINAL, &t, &f, &n, &after, &p) == Success && p) {
        if (f == 32 && n == 4)
            frame_extents_set((long *)(void *)p);
        XFree(p);
    }
}

/* the window manager's frame, before any window is opened (wind_calc's sums): _NET_REQUEST_FRAME_EXTENTS asked for a
 * window not shown, its answer waited for a moment (a window manager that does not answer: no frame counted) */
static void frame_extents_learn(void)
{
    if (!g_wm)
        return;
    long sup[512];
    int n = root_longs(A_SUPPORTED, XA_ATOM, sup, 512), ok = 0;
    for (int k = 0; k < n; k++)
        ok |= (Atom)sup[k] == A_REQ_FRAME;
    if (!ok)
        return;
    Window w = XCreateSimpleWindow(D, g_root, 0, 0, 100, 100, 0, 0, 0);
    XSelectInput(D, w, PropertyChangeMask);
    XEvent e;
    memset(&e, 0, sizeof(e));
    e.xclient.type = ClientMessage;
    e.xclient.window = w;
    e.xclient.message_type = A_REQ_FRAME;
    e.xclient.format = 32;
    XSendEvent(D, g_root, False, SubstructureNotifyMask | SubstructureRedirectMask, &e);
    XFlush(D);
    int64_t end = now_ms() + 300;
    while (now_ms() < end) {
        if (XCheckTypedWindowEvent(D, w, PropertyNotify, &e) && e.xproperty.atom == A_FRAME) {
            frame_extents_read(w);
            break;
        }
        struct pollfd p = { ConnectionNumber(D), POLLIN, 0 };
        poll(&p, 1, 20);
    }
    XDestroyWindow(D, w);
}

static void set_hints(int h)
{
    struct win *w = &W[h];
    XSizeHints sh;
    memset(&sh, 0, sizeof(sh));
    sh.flags = USPosition | PPosition | PWinGravity;
    sh.x = w->client.x, sh.y = w->client.y;
    sh.win_gravity = StaticGravity;         /* its place is the window's own, not its frame's */
    if (!(w->kind & AES_SIZER)) {
        sh.flags |= PMinSize | PMaxSize;
        sh.min_width = sh.max_width = w->client.w;
        sh.min_height = sh.max_height = w->client.h;
    }
    XSetWMNormalHints(D, w->xw, &sh);
}

static void name_set(int h)
{
    struct win *w = &W[h];
    if (!D || !w->xw)
        return;
    XStoreName(D, w->xw, w->name);
    XChangeProperty(D, w->xw, A_NET_NAME, A_UTF8, 8, PropModeReplace, (unsigned char *)w->name, (int)strlen(w->name));
}

/* the X window to where the AES's work area is asked to be */
static void place(int h, struct rect work)
{
    struct win *w = &W[h];
    struct rect c = { work.x, (short)(work.y - w->bar), work.w, (short)(work.h + w->bar) };
    if (c.w < 1)
        c.w = 1;
    if (c.h < 1)
        c.h = 1;
    if (rect_eq(c, w->client))
        return;
    w->client = c;
    if (w->nasked == ASKED)
        memmove(w->asked, w->asked + 1, (ASKED - 1) * sizeof(w->asked[0])), w->nasked--;
    w->asked[w->nasked++] = c;
    if (!(w->kind & AES_SIZER))
        set_hints(h);
    XMoveResizeWindow(D, w->xw, c.x, c.y, (unsigned)c.w, (unsigned)c.h);
    sync_rects(h);
}

static void open_win(int h, struct rect outer)
{
    struct win *w = &W[h];
    w->bar = g_menu_on && barred(w->kind) ? g_barh : 0;
    if (getenv("AESW_INJECT"))              /* (a test's: whether the window has the menu bar -- a dialog's has none) */
        fprintf(stderr, "AESX11: window %d \"%s\" menu bar %s\n", h, w->name, w->bar ? "yes" : "no");
    struct rect work = aesw_calc(1, w->kind, outer);
    w->client = (struct rect){ work.x, (short)(work.y - w->bar), work.w, (short)(work.h + w->bar) };
    if (w->client.w < 1)
        w->client.w = 1;
    if (w->client.h < 1)
        w->client.h = 1;
    w->open = 1;
    w->nasked = 0;
    w->exposed = w->mapped = 0;
    sync_rects(h);
    w->prev = w->cur;
    order_top(h);
    if (!D)
        return;
    XSetWindowAttributes a;
    a.background_pixel = WhitePixel(D, g_scr);
    a.bit_gravity = NorthWestGravity;
    a.event_mask = ExposureMask | StructureNotifyMask | FocusChangeMask | ButtonPressMask | ButtonReleaseMask |
                   PointerMotionMask | KeyPressMask | KeyReleaseMask | PropertyChangeMask;
    w->xw = XCreateWindow(D, g_root, w->client.x, w->client.y, (unsigned)w->client.w, (unsigned)w->client.h, 0,
                          CopyFromParent, InputOutput, CopyFromParent, CWBackPixel | CWBitGravity | CWEventMask, &a);
    name_set(h);
    set_hints(h);
    XSetWMProtocols(D, w->xw, &A_DELETE, 1);
    XClassHint ch;
    const char *own = gemsys_own_path(), *base = own ? strrchr(own, '/') : NULL;
    ch.res_name = (char *)(base ? base + 1 : "aesxcl");
    ch.res_class = (char *)"AESXCL";
    XSetClassHint(D, w->xw, &ch);
    long pid = (long)getpid();
    XChangeProperty(D, w->xw, A_PID, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&pid, 1);
    XChangeProperty(D, w->xw, A_TYPE, XA_ATOM, 32, PropModeReplace, (unsigned char *)&A_TYPE_NORMAL, 1);
    /* the frame's buttons the window's kind's (Motif's hints: the functions, the decorations) */
    long mwm[5] = { 1 | 2, 0, 0, 0, 0 };
    mwm[1] = 4 | ((w->kind & AES_SIZER) ? 2 : 0) | ((w->kind & AES_SMALLER) ? 8 : 0) | ((w->kind & AES_FULLER) ? 16 : 0) |
             ((w->kind & AES_CLOSER) ? 32 : 0);    /* move, resize, minimize, maximize, close */
    mwm[2] = framed(w->kind) ? 1 : 0;                /* all decorations, or none */
    XChangeProperty(D, w->xw, A_MOTIF, A_MOTIF, 32, PropModeReplace, (unsigned char *)mwm, 5);
    XWMHints wh;
    wh.flags = InputHint | StateHint;
    wh.input = True;
    wh.initial_state = NormalState;
    XSetWMHints(D, w->xw, &wh);
    if (g_cursor)
        XDefineCursor(D, w->xw, g_cursor);
    if (g_im && !g_ic)
        g_ic = XCreateIC(g_im, XNInputStyle, XIMPreeditNothing | XIMStatusNothing, XNClientWindow, w->xw,
                         XNFocusWindow, w->xw, NULL);
    XMapRaised(D, w->xw);
    XFlush(D);
    post_redraw(h, w->work);
}

static void close_win(int h)
{
    struct win *w = &W[h];
    if (!w->open)
        return;
    struct rect was = w->cur;
    w->open = 0;
    order_remove(h);
    if (D && w->xw) {
        XDestroyWindow(D, w->xw);
        XFlush(D);
    }
    w->xw = 0;
    for (int i = 0; i < norder; i++)        /* what was under it */
        post_redraw(order[i], was);
}

static void activate(int h)
{
    struct win *w = &W[h];
    if (!D || !w->xw)
        return;
    if (g_wm) {
        XEvent e;
        memset(&e, 0, sizeof(e));
        e.xclient.type = ClientMessage;
        e.xclient.window = w->xw;
        e.xclient.message_type = A_ACTIVE;
        e.xclient.format = 32;
        e.xclient.data.l[0] = 1;            /* an application's */
        e.xclient.data.l[1] = (long)g_time;
        XSendEvent(D, g_root, False, SubstructureNotifyMask | SubstructureRedirectMask, &e);
    } else {
        XRaiseWindow(D, w->xw);
        if (w->mapped)
            XSetInputFocus(D, w->xw, RevertToParent, CurrentTime);
    }
    XFlush(D);
}

/* AESXCL's WindowState (A13 V3), the window manager's to do: 0 normal, 1 minimized, 2 maximized (_NET_WM_STATE) */
int aesw_window_state(int h)
{
    Atom type;
    int fmt, hidden = 0, vert = 0, horz = 0;
    unsigned long n = 0, left;
    unsigned char *data = NULL;
    if (!D || !win_ok(h) || !W[h].open)
        return -1;
    if (XGetWindowProperty(D, W[h].xw, atom("_NET_WM_STATE"), 0, 32, False, AnyPropertyType, &type, &fmt, &n, &left, &data) ==
            Success && data && fmt == 32) {
        Atom *a = (Atom *)data, hid = atom("_NET_WM_STATE_HIDDEN"), v = atom("_NET_WM_STATE_MAXIMIZED_VERT"),
             z = atom("_NET_WM_STATE_MAXIMIZED_HORZ");
        for (unsigned long i = 0; i < n; i++)
            hidden |= a[i] == hid, vert |= a[i] == v, horz |= a[i] == z;
    }
    if (data)
        XFree(data);
    return hidden ? 1 : vert && horz ? 2 : 0;
}

static void wm_state(Window w, int on, Atom a, Atom b)
{
    XEvent e;
    memset(&e, 0, sizeof(e));
    e.xclient.type = ClientMessage;
    e.xclient.window = w;
    e.xclient.message_type = atom("_NET_WM_STATE");
    e.xclient.format = 32;
    e.xclient.data.l[0] = on;
    e.xclient.data.l[1] = (long)a, e.xclient.data.l[2] = (long)b;
    e.xclient.data.l[3] = 1;
    XSendEvent(D, g_root, False, SubstructureNotifyMask | SubstructureRedirectMask, &e);
}

int aesw_set_window_state(int h, int state)
{
    if (!D || !g_wm || !win_ok(h) || !W[h].open)
        return 0;                           /* (no window manager: AESXCL does what the AES can) */
    int was = aesw_window_state(h);
    Window w = W[h].xw;
    if (state == 1)
        XIconifyWindow(D, w, DefaultScreen(D));
    else {
        if (was == 1) {
            XMapWindow(D, w);
            activate(h);
        }
        wm_state(w, state == 2, atom("_NET_WM_STATE_MAXIMIZED_VERT"), atom("_NET_WM_STATE_MAXIMIZED_HORZ"));
    }
    XFlush(D);
    return 1;
}

/* ---- the events ---- */
static int scripted(void)
{
    static int s = -1;
    if (s < 0) {
        const char *e = getenv("AESW_INJECT");
        s = e && *e;
    }
    return s;
}

static int modal_up(void)
{
    for (int k = 0; k < novl; k++)
        if (O[k].kind == 0)
            return 1;
    return 0;
}

static int64_t g_last_press;
static int g_last_button, g_last_px, g_last_py;

static void configure(int h, XConfigureEvent *ce)
{
    struct win *w = &W[h];
    int x = ce->x, y = ce->y;
    if (!ce->send_event) {                  /* (a real one: the place in its parent, the frame) */
        Window child;
        XTranslateCoordinates(D, w->xw, g_root, 0, 0, &x, &y, &child);
    }
    struct rect c = { (short)x, (short)y, (short)ce->width, (short)ce->height };
    for (int k = 0; k < w->nasked; k++)
        if (rect_eq(w->asked[k], c)) {      /* one the program asked: that and those before, done */
            memmove(w->asked, w->asked + k + 1, (size_t)(w->nasked - k - 1) * sizeof(w->asked[0]));
            w->nasked -= k + 1;
            return;
        }
    if (rect_eq(c, w->client))
        return;
    struct rect was = w->work;
    int moved = c.x != w->client.x || c.y != w->client.y, sized = c.w != w->client.w || c.h != w->client.h;
    w->client = c;
    w->nasked = 0;
    sync_rects(h);
    if (moved && !sized && g_fb && was.w > 0 && was.h > 0) {
        /* the pixels go with the window: copied across the framebuffer, then the program is told */
        struct rect src = rect_and(was, (struct rect){ 0, 0, (short)g_fbw, (short)g_fbh });
        int dx = w->work.x - was.x, dy = w->work.y - was.y;
        struct rect dst = rect_and((struct rect){ (short)(src.x + dx), (short)(src.y + dy), src.w, src.h },
                                   (struct rect){ 0, 0, (short)g_fbw, (short)g_fbh });
        if (!rect_empty(dst)) {
            uint32_t *fb = g_fb;
            int sx = dst.x - dx, sy = dst.y - dy;
            if (dy > 0)
                for (int r = dst.h - 1; r >= 0; r--)
                    memmove(fb + (size_t)(dst.y + r) * g_fbw + dst.x, fb + (size_t)(sy + r) * g_fbw + sx, (size_t)dst.w * 4);
            else
                for (int r = 0; r < dst.h; r++)
                    memmove(fb + (size_t)(dst.y + r) * g_fbw + dst.x, fb + (size_t)(sy + r) * g_fbw + sx, (size_t)dst.w * 4);
        }
    }
    if (moved && !sized)
        post_msg(AM_MOVED, h, w->cur);
    if (sized) {
        post_msg(AM_SIZED, h, w->cur);
        post_redraw(h, w->work);
        if (w->bar)
            bar_paint(h);
    }
}

static void handle_event(XEvent *e)
{
    switch (e->type) {
    case KeyPress: case KeyRelease:
        g_time = e->xkey.time;
        break;
    case ButtonPress: case ButtonRelease:
        g_time = e->xbutton.time;
        break;
    case MotionNotify:
        g_time = e->xmotion.time;
        break;
    case PropertyNotify:
        g_time = e->xproperty.time;
        break;
    }
    if (XFilterEvent(e, None))
        return;                             /* the input method's */
    int h = 0, ov = -1;
    if (e->type != SelectionRequest && e->type != SelectionClear) {
        h = handle_of(e->xany.window);
        if (!h)
            ov = ovl_of(e->xany.window);
    }
    switch (e->type) {
    case Expose: {
        if (h) {
            struct win *w = &W[h];
            struct rect r = { (short)e->xexpose.x, (short)e->xexpose.y, (short)e->xexpose.width, (short)e->xexpose.height };
            if (r.y < w->bar)
                bar_paint(h);
            struct rect wr = rect_and((struct rect){ (short)(r.x + w->work.x), (short)(r.y - w->bar + w->work.y), r.w, r.h },
                                      w->work);
            if (!rect_empty(wr)) {
                put_fb(w->xw, wr, wr.x - w->work.x, wr.y - w->work.y + w->bar);
                if (w->exposed)
                    post_redraw(h, wr);     /* (what was under another window: maybe not ours any more) */
            }
            if (e->xexpose.count == 0)
                w->exposed = 1;
        } else if (ov >= 0) {
            struct rect r = { (short)(O[ov].r.x + e->xexpose.x), (short)(O[ov].r.y + e->xexpose.y),
                              (short)e->xexpose.width, (short)e->xexpose.height };
            put_fb(O[ov].xw, r, e->xexpose.x, e->xexpose.y);
        }
        break;
    }
    case MapNotify:
        if (h) {
            W[h].mapped = 1;
            if (!g_wm && norder && order[0] == h)
                XSetInputFocus(D, W[h].xw, RevertToParent, CurrentTime);
            if (g_wm)
                frame_extents_read(W[h].xw);
        }
        break;
    case ConfigureNotify:
        if (h)
            configure(h, &e->xconfigure);
        break;
    case PropertyNotify:
        if (h && e->xproperty.atom == A_FRAME)
            frame_extents_read(W[h].xw);
        else if (g_xs_win && e->xproperty.window == g_xs_win && e->xproperty.atom == A_XSS)
            g_look_due = now_ms() + 150;    /* (the desktop's settings come in a burst: read once) */
        break;
    case FocusIn:
        if (h && (e->xfocus.mode == NotifyNormal || e->xfocus.mode == NotifyWhileGrabbed) &&
            e->xfocus.detail != NotifyPointer && e->xfocus.detail != NotifyInferior) {
            if (g_ic) {
                XSetICValues(g_ic, XNFocusWindow, W[h].xw, XNClientWindow, W[h].xw, NULL);
                XSetICFocus(g_ic);
            }
            if (norder && order[0] != h) {
                int was = order[0];
                order_top(h);
                post_msg(AM_NEWTOP, h, (struct rect){ 0, 0, 0, 0 });
                if (W[was].bar)
                    bar_paint(was);
            }
        }
        break;
    case FocusOut:
        if (h && g_ic && e->xfocus.mode == NotifyNormal)
            XUnsetICFocus(g_ic);
        break;
    case ClientMessage:
        if (h && e->xclient.message_type == A_PROTOCOLS && (Atom)e->xclient.data.l[0] == A_DELETE && !modal_up())
            post_msg(AM_CLOSED, h, (struct rect){ 0, 0, 0, 0 });   /* the program closes it with wind_close */
        break;
    case KeyPress:
        if (h || ov >= 0)
            key_event(&e->xkey);
        break;
    case KeyRelease: {
        KeySym ks = XLookupKeysym(&e->xkey, 0);
        short mb = modifier_bit(ks);
        if (mb)
            ks_now((short)(g_ks & ~mb));
        break;
    }
    case MotionNotify:
        if ((h || ov >= 0) && !scripted()) {
            ks_from_state(e->xmotion.state);
            mouse_to((short)e->xmotion.x_root, (short)e->xmotion.y_root);
        }
        break;
    case ButtonPress: case ButtonRelease: {
        if ((!h && ov < 0) || scripted())
            break;
        XButtonEvent *b = &e->xbutton;
        ks_from_state(b->state);
        mouse_to((short)b->x_root, (short)b->y_root);
        if (b->button >= 4 && b->button <= 7) {
            /* the wheel: GemX's WM_WHEEL (XaAES's number, 345): msg[4], msg[5] the mouse, msg[6] the keyboard's state
             * (0x100: the horizontal wheel), msg[7] the lines (3 a notch, as Windows's), down/right + */
            if (e->type != ButtonPress || !h || modal_up())
                break;
            int across = b->button >= 6, lines = (b->button == 4 || b->button == 6) ? -3 : 3;
            short *m = post_msg(AM_WHEEL, h, (struct rect){ g_mx, g_my, 0, 0 });
            m[6] = (short)(g_ks | (across ? 0x100 : 0));
            m[7] = (short)lines;
            break;
        }
        if (h && e->type == ButtonPress && b->y < W[h].bar) {   /* the menu bar */
            if (modal_up())
                break;
            for (int t = 0; t < g_nt; t++)
                if (b->x >= g_t[t].x && b->x < g_t[t].x + g_t[t].w)
                    bar_open(h, t);
            break;
        }
        if (h && e->type == ButtonPress && !g_wm && norder && order[0] != h) {
            order_top(h);                   /* (no window manager: a click brings it up) */
            activate(h);
            post_msg(AM_NEWTOP, h, (struct rect){ 0, 0, 0, 0 });
        }
        short bit = b->button == 1 ? 1 : b->button == 3 ? 2 : 0;
        if (!bit)
            break;
        if (e->type == ButtonPress) {
            int64_t t = (int64_t)b->time;
            int dbl = (int)b->button == g_last_button && t - g_last_press < 400 && abs(b->x_root - g_last_px) < 5 &&
                      abs(b->y_root - g_last_py) < 5;
            g_last_press = dbl ? 0 : t, g_last_button = (int)b->button, g_last_px = b->x_root, g_last_py = b->y_root;
            g_mb |= bit;
            post_button(g_mb, (short)(dbl && bit == 1 ? 2 : 1));     /* GEM's clicks: 2 the second of a double click */
        } else {
            g_mb &= (short)~bit;
            post_button(g_mb, 1);
        }
        if (G)
            G->mbutton = g_mb;
        break;
    }
    case SelectionRequest:
        selection_request(&e->xselectionrequest);
        break;
    case SelectionClear:
        if (e->xselectionclear.selection == A_CLIPBOARD)
            g_clip_owned = 0;
        break;
    }
}

/* ---- L4: the desktop's look changed (look_x11.c) ---- */
unsigned long look_xsettings_window(Display *x);
static int x_ignore(Display *d, XErrorEvent *e)
{
    (void)d, (void)e;
    return 0;
}

static void xsettings_watch(void)
{
    A_XSS = atom("_XSETTINGS_SETTINGS");
    g_xs_win = look_xsettings_window(D);
    if (!g_xs_win)
        return;
    XSync(D, False);
    XErrorHandler old = XSetErrorHandler(x_ignore);   /* (another program's window: it may be gone) */
    XSelectInput(D, g_xs_win, PropertyChangeMask | StructureNotifyMask);
    XSync(D, False);
    XSetErrorHandler(old);
}

/* the look read again, the program told (AP_THEME: its AES reads the look again, aes.c; AESXCL draws its forms anew),
 * every window drawn again, its bar too -- as GemX's server does when the theme is chosen (gem.c's theme_again) */
static void look_tick(void)
{
    if (!g_look_due || now_ms() < g_look_due)
        return;
    g_look_due = 0;
    look_reload();
    short *m = post_msg(0x4154 /* AP_THEME */, 0, (struct rect){ 0, 0, 0, 0 });
    m[3] = 0;
    for (int k = 0; k < norder; k++) {
        int h = order[k];
        if (W[h].bar)
            bar_paint(h);
        post_redraw(h, W[h].work);
    }
    if (getenv("AXTRACE")) {
        fprintf(stderr, "AESX11: theme %s\n", look()->name);
        fflush(stderr);
    }
}

/* ---- L5: the desktop's own dialogs (portal_x11.c's file chooser) over the program's windows ---- */
/* the program's top window (the dialog's parent: "x11:XID") */
unsigned long aesx_top_xid(void)
{
    return D && norder ? (unsigned long)W[order[0]].xw : 0;
}

/* while the dialog is up: the program's windows kept drawn (what was under it put back, the framebuffer's), the
 * clipboard answered; the keys and the mouse not the program's (the dialog is modal to it) */
void aesx_modal_pump(void)
{
    if (!D)
        return;
    flush_dirty();
    while (XPending(D)) {
        XEvent e;
        XNextEvent(D, &e);
        if (e.type == KeyPress || e.type == KeyRelease || e.type == ButtonPress || e.type == ButtonRelease ||
            e.type == MotionNotify)
            continue;
        handle_event(&e);
    }
    XFlush(D);
}

/* ---- the event loop ---- */
static void inject_tick(void);

static void pump(void)
{
    inject_tick();
    scrap_tick();
    look_tick();
    if (!D)
        return;
    while (XPending(D)) {
        XEvent e;
        XNextEvent(D, &e);
        handle_event(&e);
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
    s->intout[1] = g_mx; s->intout[2] = g_my; s->intout[3] = g_mb; s->intout[4] = g_ks;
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
        while (bq_len && !BQ_MATCH(bq[bq_head].state)) {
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
        } else if (BQ_MATCH(g_mb)) {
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
    if ((flags & AES_MU_TIMER) && now_ms() >= s->deadline)
        ev |= AES_MU_TIMER;
    s->intout[0] = ev;
    return ev != 0;
}

/* ---- the calls ---- */
static void do_wind_get(struct gem_slot *s)
{
    short *in = s->intin, *o = s->intout;
    int h = in[0], f = in[1];
    static struct rect list[64];
    static int nlist, ilist;
    o[0] = 1;
    o[1] = o[2] = o[3] = o[4] = 0;
    if (h == 0) {
        struct rect d = { 0, 0, (short)g_fbw, (short)g_fbh };
        long wa[4];
        if (D && root_longs(A_WORKAREA, XA_CARDINAL, wa, 4) == 4 && wa[2] > 0 && wa[3] > 0)
            d = (struct rect){ (short)wa[0], (short)wa[1], (short)wa[2], (short)wa[3] };
        switch (f) {
        case AWF_WORKXYWH: case AWF_CURRXYWH: case AWF_FULLXYWH: case AWF_PREVXYWH: case AWF_FIRSTXYWH:
            o[1] = d.x; o[2] = d.y; o[3] = d.w; o[4] = d.h;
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

static void do_wind_set(struct gem_slot *s)
{
    short *in = s->intin;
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
        if (f == AWF_NAME)
            name_set(h);
        break;
    }
    case AWF_CURRXYWH:
        w->prev = w->cur;
        if (w->open && D)
            place(h, aesw_calc(1, w->kind, (struct rect){ in[2], in[3], in[4], in[5] }));
        else
            w->cur = (struct rect){ in[2], in[3], in[4], in[5] };
        break;
    case AWF_FULLXYWH:
        w->full = (struct rect){ in[2], in[3], in[4], in[5] };
        break;
    case AWF_HSLIDE: w->hsl = in[2]; break;     /* (no scroll bars of the frame's here: the program's own) */
    case AWF_VSLIDE: w->vsl = in[2]; break;
    case AWF_HSLSIZE: w->hsz = in[2]; break;
    case AWF_VSLSIZE: w->vsz = in[2]; break;
    case AWF_TOP:
        if (w->open) {
            int was = norder ? order[0] : 0;
            order_top(h);
            activate(h);
            if (was && was != h && W[was].bar)
                bar_paint(was);
        }
        break;
    case AWF_BOTTOM:                        /* under the others; the next one on top then */
        if (w->open) {
            order_bottom(h);
            if (D && w->xw)
                XLowerWindow(D, w->xw);
            if (order[0] != h)
                activate(order[0]);
            if (w->bar)
                bar_paint(h);
        }
        break;
    default:
        break;
    }
}

/* shel_write's SWM_LAUNCH (0) and SWM_LAUNCHNOW (1): the program started beside this one, its arguments the tail's
 * words; the other modes are not here */
static char g_shelbuf[4096];
static int g_shellen;
static char g_defcmd[128], g_defdir[128];

static int launch(struct gem_slot *s)
{
    int mode = s->intin[0] & 0xFF;
    if ((mode != 0 && mode != 1) || s->ndata < 2)
        return 0;
    char *data = (char *)s->data, *cmd = data;
    size_t n = strnlen(cmd, (size_t)s->ndata) + 1;
    char line[1024] = "";
    const unsigned char *tail = (const unsigned char *)data + n;
    if (n < (size_t)s->ndata) {
        if (tail[0] == 0xFF)
            snprintf(line, sizeof(line), "%s", (const char *)tail + 1);
        else if (tail[0] != 0x7F)
            snprintf(line, sizeof(line), "%.*s", tail[0] < 126 ? tail[0] : 125, (const char *)tail + 1);
    }
    char *argv[64];
    int argc = 0;
    argv[argc++] = cmd;
    for (char *p = line; *p && argc < 63;) {
        while (*p == ' ')
            p++;
        if (!*p)
            break;
        char q = *p == '"' ? '"' : 0;
        if (q)
            p++;
        argv[argc++] = p;
        while (*p && (q ? *p != q : *p != ' '))
            p++;
        if (*p)
            *p++ = 0;
    }
    argv[argc] = NULL;
    pid_t pid = fork();                     /* the program's grandchild: no zombie of it here */
    if (pid < 0)
        return 0;
    if (pid == 0) {
        if (fork() == 0) {
            setsid();
            execvp(argv[0], argv);
            _exit(127);
        }
        _exit(0);
    }
    waitpid(pid, NULL, 0);
    return 1;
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
            fprintf(stderr, "AESX11: %ld window updates\n", g_nflush);
        scrap_to_clip();                        /* a scrap written last, still onto the clipboard */
        clip_hand_over();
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
    case 12:                                    /* appl_write: to this program's queue */
        if (s->ndata >= 16 && mq_len < MQ) {
            mq[(mq_head + mq_len) % MQ].seq = 0;
            memcpy(mq[(mq_head + mq_len++) % MQ].w, s->data, 16);
            s->intout[0] = 1;
        }
        break;
    case 16:                                    /* appl_bvset */
        s->intout[0] = 1;
        break;
    case 25:                                    /* evnt_multi */
        if (in[0] & AES_MU_TIMER)
            s->deadline = now_ms() + (int64_t)(uint16_t)in[14] + ((int64_t)(uint16_t)in[15] << 16);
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
    case 80:                                    /* scrp_read: the scrap's folder, the clipboard's text in it */
        scrap_dir();
        clip_to_scrap();
        memset(s->data, 0, 128);
        snprintf((char *)s->data, 128, "%s", g_scrap);
        s->intout[0] = 1;
        break;
    case 81:                                    /* scrp_write(dir) */
        if (s->ndata > 1) {
            size_t l = strnlen((const char *)s->data, (size_t)s->ndata);
            snprintf(g_scrap, sizeof(g_scrap), "%.*s%s", (int)l, (const char *)s->data,
                     l && s->data[l - 1] == '/' ? "" : "/");
        }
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
    case 121:                                   /* shel_write */
        s->intout[0] = (short)launch(s);
        break;
    case 122: {                                 /* shel_get(len): the buffer back */
        if (in[0] == -1) {
            s->intout[0] = (short)sizeof(g_shelbuf);
            break;
        }
        int n = (uint16_t)in[0] > sizeof(g_shelbuf) ? (int)sizeof(g_shelbuf) : (uint16_t)in[0];
        memset(s->data, 0, (size_t)n);
        memcpy(s->data, g_shelbuf, (size_t)(n < g_shellen ? n : g_shellen));
        s->intout[0] = 1;
        break;
    }
    case 123: {                                 /* shel_put(len; buffer) */
        int n = s->ndata < (int)sizeof(g_shelbuf) ? s->ndata : (int)sizeof(g_shelbuf);
        memcpy(g_shelbuf, s->data, (size_t)n);
        g_shellen = n;
        s->intout[0] = 1;
        break;
    }
    case 126:                                   /* shel_rdef: the command and its folder back */
        memset(s->data, 0, 256);
        memcpy(s->data, g_defcmd, 128);
        memcpy(s->data + 128, g_defdir, 128);
        s->intout[0] = 1;
        break;
    case 127: {                                 /* shel_wdef(cmd, dir) */
        const char *c = (const char *)s->data;
        snprintf(g_defcmd, sizeof(g_defcmd), "%s", c);
        snprintf(g_defdir, sizeof(g_defdir), "%s", c + strnlen(c, 127) + 1);
        s->intout[0] = 1;
        break;
    }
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

/* gemsys_wait: a held call's answer, the events run meanwhile */
int gemsys_wait(void)
{
    struct gem_slot *s = &G->slot[1];
    for (;;) {
        pump();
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
        int to = 20;
        if (s->op == 25 && (s->intin[0] & AES_MU_TIMER)) {
            int64_t left = s->deadline - now_ms();
            if (left < 0)
                left = 0;
            if (left < to)
                to = (int)left;
        }
        if (D) {
            XFlush(D);
            if (!XPending(D)) {
                struct pollfd p = { ConnectionNumber(D), POLLIN, 0 };
                poll(&p, 1, to);
            }
        } else {
            poll(NULL, 0, to);
        }
    }
}

struct gem_state *gemsys_gem(int *slot)
{
    if (!G) {
        G = calloc(1, sizeof(*G));
        memcpy(G->magic, GEM_MAGIC, sizeof(G->magic));
        G->size = sizeof(*G);
        screen_init();
        G->width = (uint32_t)g_fbw;
        G->height = (uint32_t)g_fbh;
    }
    if (slot)
        *slot = 1;
    return G;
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

/* xlate.c copies a message's pointed-to data into GEM's global memory for another process: one process here */
void aes_xlate_out(short *msg) { (void)msg; }
void aes_xlate_in(short *msg) { (void)msg; }

/* ---- scripted input, for tests: AESW_INJECT="wait:500;key:1C0D;click:100,80;menu:12;close;shot:a.png" ----
 * spike\aes_win.c's steps, those of the windows of the system's own (nclickw:, ntype:, nkey:) aside, dlg:N and
 * file:NAME answering the AES's own boxes (an alert, GemX's dialogs and file selector) as GemX's gate ax0 does; and mbar:N, the bar's Nth title opened (its menu's item then as pick: says), mshot:FILE
 * the next menu's picture, drag:DX,DY the top window moved as its frame moves it, scrap the clipboard read into the
 * scrap (its text written to stderr), scrapw:TEXT the scrap written (then the clipboard's), look the desktop's look
 * read again (L4) */
static char inj[8192];
static char *inj_at;
static int64_t inj_next;

static void inject_tick(void)
{
    if (!inj_at) {
        const char *e = getenv("AESW_INJECT");
        if (!e || !*e)
            return;
        snprintf(inj, sizeof(inj), "%s", e);
        inj_at = inj;
        inj_next = now_ms() + 300;
    }
    answer_tick();
    if (!*inj_at || now_ms() < inj_next)
        return;
again:;
    char *step = inj_at, *end = strchr(step, ';');
    if (end)
        *end = 0;
    inj_at = end ? end + 1 : step + strlen(step);
    inj_next = now_ms() + 200;
    int top = norder ? order[0] : 0;
    if (!strncmp(step, "wait:", 5))
        inj_next = now_ms() + atoi(step + 5);
    else if (!strncmp(step, "key:", 4)) {      /* key:WORD (hex, GEM's scan << 8 | ASCII)[,KSTATE] */
        char *more = NULL;
        unsigned w = (unsigned)strtoul(step + 4, &more, 16);
        g_inj_ks = more && *more == ',' ? (short)atoi(more + 1) : -1;
        post_key((uint16_t)w, w & 0xFF);
        g_inj_ks = -1;
    } else if (!strncmp(step, "type:", 5)) {   /* type:TEXT (UTF-8): each character as a key gives it */
        const char *p = step + 5;
        while (*p) {
            uint32_t c = utf8_next(&p);
            post_key((uint16_t)(c < 0x80 ? c : 0x7F), c);
        }
    } else if (!strncmp(step, "click:", 6) || !strncmp(step, "clickw:", 7) || !strncmp(step, "dclickw:", 8)) {
        int dbl = step[0] == 'd', rel = dbl || step[5] == 'w';  /* clickw: from the top window's work area */
        int x = 0, y = 0;
        sscanf(step + (dbl ? 8 : rel ? 7 : 6), "%d,%d", &x, &y);
        if (rel && top)
            x += W[top].work.x, y += W[top].work.y;
        mouse_to((short)x, (short)y);
        g_mb = 1;
        post_button(1, (short)(dbl ? 2 : 1));
        g_mb = 0;
        post_button(0, 1);
    } else if (!strncmp(step, "movew:", 6)) {  /* the mouse moved to a place in the top window's work area */
        int x = 0, y = 0;
        sscanf(step + 6, "%d,%d", &x, &y);
        if (top)
            mouse_to((short)(x + W[top].work.x), (short)(y + W[top].work.y));
    } else if (!strncmp(step, "wheelw:", 7) || !strncmp(step, "rclickw:", 8)) {
        int wheel = step[0] == 'w', x = 0, y = 0, n = 0;
        sscanf(step + (wheel ? 7 : 8), "%d,%d,%d", &x, &y, &n);
        if (top) {
            mouse_to((short)(x + W[top].work.x), (short)(y + W[top].work.y));
            if (wheel) {
                short *wm = post_msg(AM_WHEEL, top, (struct rect){ g_mx, g_my, 0, 0 });
                wm[6] = 0, wm[7] = (short)n;
            } else {
                g_mb = 2;
                post_button(2, 1);
                g_mb = 0;
                post_button(0, 1);
            }
        }
    } else if (!strncmp(step, "downw:", 6) || !strncmp(step, "upw:", 4)) {
        int down = step[0] == 'd', x = 0, y = 0;
        sscanf(step + (down ? 6 : 4), "%d,%d", &x, &y);
        if (top) {
            g_mb = down ? 1 : 0;
            mouse_to((short)(x + W[top].work.x), (short)(y + W[top].work.y));
            post_button(g_mb, 1);
        }
    } else if (!strncmp(step, "pick:", 5)) {   /* the next menu's item, by its place in the list */
        g_pick = atoi(step + 5);
    } else if (!strncmp(step, "dlg:", 4)) {    /* the next modal box answered (answer_tick) */
        g_dlg = atoi(step + 4);
        g_answer_at = 0;
    } else if (!strncmp(step, "file:", 5)) {   /* the next file selector given this name */
        snprintf(g_file, sizeof(g_file), "%s", step + 5);
        g_file_on = 1;
        g_answer_at = 0;
    } else if (!strncmp(step, "dlgshot:", 8)) {
        /* (a native dialog's picture on Windows: the AES's dialogs here are in the screen's shots) */
    } else if (!strncmp(step, "mshot:", 6)) {
        snprintf(g_mshot, sizeof(g_mshot), "%s", step + 6);
    } else if (!strncmp(step, "mbar:", 5)) {   /* the bar's title N opened, as a click on it opens it */
        if (top && W[top].bar) {
            if (g_copy && g_copy->seq != g_copy_seq)
                bar_layout();
            bar_open(top, atoi(step + 5));
        }
    } else if (!strncmp(step, "grow:", 5)) {   /* the top window made wider and taller (the frame's sizing) */
        int dw = 0, dh = 0;
        sscanf(step + 5, "%d,%d", &dw, &dh);
        if (top && D) {
            struct rect c = W[top].client;
            XResizeWindow(D, W[top].xw, (unsigned)(c.w + dw), (unsigned)(c.h + dh));
            XFlush(D);
        }
    } else if (!strncmp(step, "drag:", 5)) {   /* the top window moved by DX,DY (the frame's moving) */
        int dx = 0, dy = 0;
        sscanf(step + 5, "%d,%d", &dx, &dy);
        if (top && D) {
            XMoveWindow(D, W[top].xw, W[top].client.x + dx, W[top].client.y + dy);
            XFlush(D);
        }
    } else if (!strcmp(step, "scrap")) {       /* the clipboard read into SCRAP.TXT, as scrp_read does: its text said */
        scrap_dir();
        clip_to_scrap();
        char p[600];
        snprintf(p, sizeof(p), "%sSCRAP.TXT", g_scrap);
        char *s = read_file(p);
        fprintf(stderr, "AESX11: scrap \"%s\"\n", s ? s : "");
        free(s);
    } else if (!strncmp(step, "scrapw:", 7)) { /* SCRAP.TXT written, as a program writes it: the clipboard's */
        scrap_dir();
        char p[600];
        snprintf(p, sizeof(p), "%sSCRAP.TXT", g_scrap);
        FILE *f = fopen(p, "wb");
        if (f) {
            fputs(step + 7, f);
            fclose(f);
        }
        g_scrap_check = 0;
    } else if (!strcmp(step, "look")) {        /* the desktop's look read again, as a change of it does */
        g_look_due = now_ms();
    } else if (!strcmp(step, "press")) {       /* the left button pressed and let go where the mouse is */
        g_mb = 1;
        post_button(1, 1);
        g_mb = 0;
        post_button(0, 1);
    } else if (!strncmp(step, "menu:", 5))
        menu_chosen(atoi(step + 5));
    else if (!strcmp(step, "close")) {
        if (top)
            post_msg(AM_CLOSED, top, (struct rect){ 0, 0, 0, 0 });
    } else if (!strncmp(step, "shot:", 5)) {
        flush_dirty();
        aesw_png(step + 5);
        fprintf(stderr, "AESX11: shot %s\n", step + 5);
    } else if (!strncmp(step, "wshot:", 6) && top && D) {
        /* wshot:FILE -- the top window as X shows it, its menu bar too (the window manager's frame not) */
        flush_dirty();
        save_window_png(W[top].xw, step + 6);
        fprintf(stderr, "AESX11: wshot %s\n", step + 6);
    } else if (*step) {
        fprintf(stderr, "AESX11: step %s: not here\n", step);
    }
    if (*inj_at == '&') {                   /* "&STEP": at the same moment as the one before it */
        inj_at++;
        goto again;
    }
}

/* the file selector is GemX's own (libaes's fsel.c, built); L5 puts the desktop's in */
