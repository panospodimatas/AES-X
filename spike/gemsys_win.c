/* AESVCL spike: what libvdi asks of the system, for Windows, in one process, with no server.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gemsys.h"
#include "osbind.h"
#include "mintbind.h"

/* ---- the screen: one XRGB8888 framebuffer the host window blits ---- */
static void *g_fb;
static unsigned g_w = 800, g_h = 600;
static struct gem_dirty *g_dirty;

void gemsys_set_size(unsigned w, unsigned h) { g_w = w; g_h = h; }

int gemsys_screen(void **fb, unsigned *w, unsigned *h, unsigned *bits, size_t *pitch)
{
    if (!g_fb) {
        g_fb = calloc((size_t)g_w * g_h, 4);
        if (!g_fb) return -1;
        memset(g_fb, 0xFF, (size_t)g_w * g_h * 4);
    }
    *fb = g_fb; *w = g_w; *h = g_h; *bits = 32; *pitch = (size_t)g_w * 4;
    return 0;
}

void *aesvcl_win_screen(unsigned *w, unsigned *h) { void *f; size_t p; unsigned b; gemsys_screen(&f, w, h, &b, &p); return f; }

struct gem_dirty *gemsys_dirty(void)
{
    if (!g_dirty) {
        unsigned cols = (g_w + GEM_TILE_W - 1) / GEM_TILE_W, rows = (g_h + GEM_TILE_H - 1) / GEM_TILE_H;
        g_dirty = calloc(1, sizeof(*g_dirty) + (size_t)cols * rows);
        g_dirty->magic = GEM_DIRTY_MAGIC; g_dirty->tile_w = GEM_TILE_W; g_dirty->tile_h = GEM_TILE_H;
        g_dirty->cols = (uint16_t)cols; g_dirty->rows = (uint16_t)rows;
    }
    return g_dirty;
}

/* ---- no server, no GEMVDI: shared memory by name is "not there"; the font folder is ours ---- */
void *gemsys_shm_open(const char *name, size_t *size) { (void)name; (void)size; return NULL; }
void  gemsys_shm_close(void *addr) { (void)addr; }
void  gemsys_wake(void) {}

/* ---- the TOS calls ---- */
static _DTA *g_dta;
static HANDLE g_find = INVALID_HANDLE_VALUE;
static void dta_fill(const WIN32_FIND_DATAA *d)
{
    memset(g_dta, 0, sizeof(*g_dta));
    g_dta->dta_size = d->nFileSizeLow;
    snprintf(g_dta->dta_name, sizeof(g_dta->dta_name), "%s", d->cFileName);
}
void Fsetdta(_DTA *dta) { g_dta = dta; }
long Fsfirst(const char *pattern, int attr)
{
    (void)attr;
    WIN32_FIND_DATAA d;
    if (g_find != INVALID_HANDLE_VALUE) FindClose(g_find);
    g_find = FindFirstFileA(pattern, &d);
    if (g_find == INVALID_HANDLE_VALUE) return -33;
    dta_fill(&d); return 0;
}
long Fsnext(void)
{
    WIN32_FIND_DATAA d;
    if (g_find == INVALID_HANDLE_VALUE || !FindNextFileA(g_find, &d)) return -49;
    dta_fill(&d); return 0;
}
long Fopen(const char *name, int mode) { (void)name; (void)mode; return -33; }   /* no MOUSE: device */
long Fread(int h, long n, void *buf) { (void)h; (void)n; (void)buf; return -1; }
long Fclose(int h) { (void)h; return 0; }
long Fselect(unsigned short ms, long *r, long *w, long *x) { (void)r; (void)w; (void)x; Sleep(ms); return 0; }
long Kbshift(int mode)
{
    (void)mode;
    long s = 0;
    if (GetKeyState(VK_RSHIFT) & 0x8000) s |= 1;
    if (GetKeyState(VK_LSHIFT) & 0x8000) s |= 2;
    if (GetKeyState(VK_CONTROL) & 0x8000) s |= 4;
    if (GetKeyState(VK_MENU) & 0x8000) s |= 8;
    return s;
}
long Setexc(int vec, long addr) { (void)vec; (void)addr; return 0; }
long Slbopen(const char *name, const char *path, long v, SHARED_LIB *sl, SLB_EXEC *fn) { (void)name; (void)path; (void)v; (void)sl; (void)fn; return -33; }
long Slbclose(SHARED_LIB sl) { (void)sl; return 0; }

/* a screenshot of the framebuffer: PNG through cairo, for logs and gates */
#include <cairo.h>
int aesvcl_win_png(const char *path)
{
    unsigned w, h;
    void *fb = aesvcl_win_screen(&w, &h);
    cairo_surface_t *s = cairo_image_surface_create_for_data(fb, CAIRO_FORMAT_RGB24, (int)w, (int)h, (int)w * 4);
    cairo_status_t r = cairo_surface_write_to_png(s, path);
    cairo_surface_destroy(s);
    return r == CAIRO_STATUS_SUCCESS ? 0 : 1;
}

/* no remote viewer; no console key (the Windows shell will feed the VDI's input) */
long Sremote(int op, void *p, long a, long b) { (void)op; (void)p; (void)a; (void)b; return 0; }
long Crawio(long w) { (void)w; return 0; }

long Syield(void) { Sleep(0); return 0; }
