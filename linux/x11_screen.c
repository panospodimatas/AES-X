/* x11_screen.c - AESXCL for Linux and the BSDs (A8, L1): the VDI's framebuffer shown in an X window.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * L1's: one window the framebuffer's size (gemsys.c's private screen: GEM_MODE, else 1024x768), the framebuffer put
 * into it whole (XPutImage; its pixels XRGB8888, an X TrueColor visual's own order).  axw_present() -- the name the
 * web's vditest.c calls -- shows it; with AXL_SHOT=FILE it is written to a PNG too (cairo), with AXL_HOLD=S the
 * window stays S seconds.  L2's aes_x11.c makes a window for each AES window instead. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cairo.h>
#include "gemsys.h"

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

/* the screen white from the start, as the web's and Windows's are (gemsys.c's private memfd starts black: on GemX
 * GEM.PRG paints the desktop over it at once) -- before main, so before the VDI draws */
__attribute__((constructor)) static void screen_white(void)
{
    void *fb;
    unsigned w, h, bits;
    size_t pitch;
    if (!gemsys_screen(&fb, &w, &h, &bits, &pitch))
        memset(fb, 0xFF, pitch * h);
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
