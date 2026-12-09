/* x11_screen.c - AESXCL for Linux and the BSDs (A8, L1): a VDI program's framebuffer shown in an X window.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * For a program of the VDI alone (the web's vditest.c), no AES: the server's calls gemsys.c makes to GEM.PRG
 * (renamed out of the way by linux\build.py) answered here as "no server", and the screen a framebuffer of the
 * process's own (GEM_MODE's size, else 1024x768), white from the start.  axw_present() -- the name the web's vditest.c
 * calls -- shows it whole in one window (XPutImage; its pixels XRGB8888, an X TrueColor visual's own order); with
 * AXL_SHOT=FILE it is written to a PNG too (cairo), with AXL_HOLD=S the window stays S seconds.  An AES program has
 * linux\aes_x11.c instead: a window for each AES window. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cairo.h>
#include "gemshm.h"
#include "gemsys.h"

static void *g_fb;
static unsigned g_w, g_h;
static struct gem_dirty *g_dirty;

int gemsys_screen(void **fb, unsigned *w, unsigned *h, unsigned *bits, size_t *pitch)
{
    if (!g_fb) {
        unsigned mw = 1024, mh = 768;
        const char *m = getenv("GEM_MODE");
        if (m && (sscanf(m, "%ux%u", &mw, &mh) != 2 || mw < 320 || mh < 200 || mw > 8192 || mh > 8192))
            mw = 1024, mh = 768;
        g_fb = malloc((size_t)mw * mh * 4);
        if (!g_fb)
            return -1;
        memset(g_fb, 0xFF, (size_t)mw * mh * 4);   /* white, as the web's and Windows's are */
        g_w = mw, g_h = mh;
        unsigned cols = (mw + GEM_TILE_W - 1) / GEM_TILE_W, rows = (mh + GEM_TILE_H - 1) / GEM_TILE_H;
        g_dirty = calloc(1, sizeof(*g_dirty) + (size_t)cols * rows);
        g_dirty->magic = GEM_DIRTY_MAGIC;
        g_dirty->tile_w = GEM_TILE_W;
        g_dirty->tile_h = GEM_TILE_H;
        g_dirty->cols = (uint16_t)cols;
        g_dirty->rows = (uint16_t)rows;
    }
    *fb = g_fb;
    *w = g_w;
    *h = g_h;
    *bits = 32;
    *pitch = (size_t)g_w * 4;
    return 0;
}

struct gem_dirty *gemsys_dirty(void) { return g_dirty; }

/* no server */
struct gem_state *gemsys_gem(int *slot) { if (slot) *slot = 0; return NULL; }
int gemsys_ask(void) { return -1; }
int gemsys_wait(void) { return -1; }
void gemsys_wake(void) { }
void *gemsys_shm_create(const char *name, size_t size) { (void)name; (void)size; return NULL; }
void *gemsys_shm_open(const char *name, size_t *size) { (void)name; (void)size; return NULL; }
void gemsys_shm_close(void *addr) { (void)addr; }

static Display *g_dpy;
static Window g_win;
static GC g_gc;
static XImage *g_img;

static int open_window(void *fb, unsigned w, unsigned h, size_t pitch)
{
    if (!getenv("DISPLAY") || !(g_dpy = XOpenDisplay(NULL)))
        return -1;
    int scr = DefaultScreen(g_dpy);
    Visual *v = DefaultVisual(g_dpy, scr);
    if (DefaultDepth(g_dpy, scr) != 24 || v->red_mask != 0xFF0000 || v->blue_mask != 0xFF) {
        fprintf(stderr, "x11: the display's visual is not 24-bit RGB\n");
        XCloseDisplay(g_dpy);
        g_dpy = NULL;
        return -1;
    }
    g_win = XCreateSimpleWindow(g_dpy, RootWindow(g_dpy, scr), 0, 0, w, h, 0, 0, WhitePixel(g_dpy, scr));
    XStoreName(g_dpy, g_win, "AESXCL");
    XSelectInput(g_dpy, g_win, ExposureMask);
    XMapWindow(g_dpy, g_win);
    g_gc = XCreateGC(g_dpy, g_win, 0, NULL);
    g_img = XCreateImage(g_dpy, v, 24, ZPixmap, 0, fb, w, h, 32, (int)pitch);
    XEvent e;
    do                                          /* (drawn once it is mapped) */
        XNextEvent(g_dpy, &e);
    while (e.type != Expose);
    return 0;
}

void axw_present(void)
{
    void *fb;
    unsigned w, h, bits;
    size_t pitch;
    if (gemsys_screen(&fb, &w, &h, &bits, &pitch))
        return;
    if (g_dpy || !open_window(fb, w, h, pitch)) {
        XPutImage(g_dpy, g_win, g_gc, g_img, 0, 0, 0, 0, w, h);
        XSync(g_dpy, False);
    }
    const char *shot = getenv("AXL_SHOT");
    if (shot) {
        cairo_surface_t *s = cairo_image_surface_create_for_data(fb, CAIRO_FORMAT_RGB24, (int)w, (int)h, (int)pitch);
        if (cairo_surface_write_to_png(s, shot) == CAIRO_STATUS_SUCCESS)
            printf("x11: picture %s\n", shot);
        cairo_surface_destroy(s);
    }
    const char *hold = getenv("AXL_HOLD");
    if (hold && g_dpy)
        sleep((unsigned)atoi(hold));
    fflush(stdout);
}
