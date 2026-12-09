/* AESXCL for the web (A10, W1): what libvdi asks of the system, in the browser -- one process, no server.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The screen is one framebuffer in WebAssembly's memory (XRGB8888, the display's size; W6: the page its top left
 * part, the view), which
 * the VDI draws into with cairo; libvdi marks the tiles it draws (struct gem_dirty) and axw_present() copies the
 * marked ones to the page's canvas (#screen), its pixels' bytes put in the canvas's order (B, G, R, X to R, G, B, A).
 * The TOS calls libvdi makes are POSIX's here (Emscripten's file system: the fonts preloaded in /System/Fonts).
 * The AES's server (gemsys_gem, gemsys_ask ...) is gem_web.c's (W2, libaxaes.a); a page without it has none. */
#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <emscripten.h>
#include "gemsys.h"
#include "osbind.h"
#include "mintbind.h"

/* ---- the screen ---- */

EM_JS(int, axw_page_width, (void), { return Math.max(320, Math.floor(window.innerWidth)); });
EM_JS(int, axw_page_height, (void), { return Math.max(200, Math.floor(window.innerHeight)); });
/* (W6) the most a page can grow to: the display's size, or the page's if it is larger (a page zoomed out) */
EM_JS(int, axw_page_max_width, (void), {
    return Math.min(4096, Math.max(320, Math.floor(window.innerWidth), (window.screen && screen.width) | 0));
});
EM_JS(int, axw_page_max_height, (void), {
    return Math.min(4096, Math.max(200, Math.floor(window.innerHeight), (window.screen && screen.height) | 0));
});

/* the canvas the size of the view (the framebuffer's top left part), an ImageData of it kept for the copies */
EM_JS(void, axw_canvas_init, (int w, int h), {
    var c = document.getElementById("screen");
    c.width = w;
    c.height = h;
    Module.axwCtx = c.getContext("2d");
    Module.axwImage = Module.axwCtx.createImageData(w, h);
});

/* a rectangle of the framebuffer (BGRX words) to the canvas (RGBA) */
EM_JS(void, axw_canvas_put, (const void *fb, int pitch, int x, int y, int w, int h), {
    var img = Module.axwImage, d = img.data, W = img.width;
    var src = HEAPU8;
    for (var j = y; j < y + h; j++) {
        var s = fb + j * pitch + x * 4, o = (j * W + x) * 4;
        for (var i = 0; i < w; i++, s += 4, o += 4) {
            d[o] = src[s + 2];
            d[o + 1] = src[s + 1];
            d[o + 2] = src[s];
            d[o + 3] = 255;
        }
    }
    Module.axwCtx.putImageData(img, 0, 0, x, y, w, h);
});

/* (W6) The framebuffer is the display's size, made once: the VDI's screen, which does not change while a
 * workstation is open.  The view is its top left part, the page's size: the canvas, and the AES's screen (gem_web.c:
 * gs->width and height, the desktop and the menu bar).  The page resized, the view follows (axw_view_set). */
static void *g_fb;
static unsigned g_w, g_h;                       /* the framebuffer */
static unsigned g_vw, g_vh;                     /* the view: the page */
static struct gem_dirty *g_dirty;

static void screen_init(void)
{
    if (g_fb)
        return;
    g_w = (unsigned)axw_page_max_width();
    g_h = (unsigned)axw_page_max_height();
    g_vw = (unsigned)axw_page_width();
    g_vh = (unsigned)axw_page_height();
    if (getenv("AXW_FIXED"))                    /* (the framebuffer the page's size alone, as before W6) */
        g_w = g_vw, g_h = g_vh;
    g_vw = g_vw < g_w ? g_vw : g_w;
    g_vh = g_vh < g_h ? g_vh : g_h;
    g_fb = malloc((size_t)g_w * g_h * 4);
    memset(g_fb, 0xFF, (size_t)g_w * g_h * 4);
    unsigned cols = (g_w + GEM_TILE_W - 1) / GEM_TILE_W, rows = (g_h + GEM_TILE_H - 1) / GEM_TILE_H;
    g_dirty = calloc(1, sizeof(*g_dirty) + (size_t)cols * rows);
    g_dirty->magic = GEM_DIRTY_MAGIC;
    g_dirty->tile_w = GEM_TILE_W;
    g_dirty->tile_h = GEM_TILE_H;
    g_dirty->cols = (uint16_t)cols;
    g_dirty->rows = (uint16_t)rows;
    axw_canvas_init((int)g_vw, (int)g_vh);
    memset(g_dirty->tile, 1, (size_t)cols * rows);
}

/* the view's size: the AES's screen */
void gemsys_view(unsigned *w, unsigned *h)
{
    screen_init();
    *w = g_vw;
    *h = g_vh;
}

/* the page resized to W by H: the view that size (at most the framebuffer's), the canvas with it, all of it to be
 * copied again; the size taken back in *W, *H */
void axw_view_set(unsigned *w, unsigned *h)
{
    screen_init();
    g_vw = *w < 320 ? 320 : *w > g_w ? g_w : *w;
    g_vh = *h < 200 ? 200 : *h > g_h ? g_h : *h;
    *w = g_vw;
    *h = g_vh;
    axw_canvas_init((int)g_vw, (int)g_vh);
    memset(g_dirty->tile, 1, (size_t)g_dirty->cols * g_dirty->rows);
}

int gemsys_screen(void **fb, unsigned *w, unsigned *h, unsigned *bits, size_t *pitch)
{
    screen_init();
    *fb = g_fb;
    *w = g_w;
    *h = g_h;
    *bits = 32;
    *pitch = (size_t)g_w * 4;
    return 0;
}

struct gem_dirty *gemsys_dirty(void)
{
    screen_init();
    return g_dirty;
}

/* the marked tiles to the canvas, each row's run of them as one rectangle */
void axw_present(void)
{
    if (!g_fb || g_dirty->hold)
        return;
    unsigned cols = g_dirty->cols, rows = g_dirty->rows;
    for (unsigned r = 0; r < rows; r++)
        for (unsigned c = 0; c < cols;) {
            if (!g_dirty->tile[r * cols + c]) {
                c++;
                continue;
            }
            unsigned c0 = c;
            while (c < cols && g_dirty->tile[r * cols + c])
                g_dirty->tile[r * cols + c++] = 0;
            int x = (int)(c0 * GEM_TILE_W), y = (int)(r * GEM_TILE_H);
            int w = (int)((c - c0) * GEM_TILE_W), h = GEM_TILE_H;
            if (x + w > (int)g_vw)              /* (the view's part alone: the canvas) */
                w = (int)g_vw - x;
            if (y + h > (int)g_vh)
                h = (int)g_vh - y;
            if (w > 0 && h > 0)
                axw_canvas_put(g_fb, (int)g_w * 4, x, y, w, h);
        }
}

/* ---- the AES's server: gem_web.c's (W2); none without it ---- */

__attribute__((weak)) struct gem_state *gemsys_gem(int *slot) { if (slot) *slot = -1; return NULL; }
__attribute__((weak)) int gemsys_ask(void) { return -1; }
__attribute__((weak)) int gemsys_wait(void) { return -1; }
__attribute__((weak)) void gemsys_wake(void) { }

/* the program's file, as GEM's programs know theirs (appl_find's name, the menu bar's first title: GemX's D127): the
 * page's own name -- its folder's, "aestest" for /aestest/index.html -- as a program in the file system's root */
EM_JS_DEPS(axw_page_name_deps, "$stringToUTF8");
EM_JS(void, axw_page_name, (char *out, int n), {
    var parts = location.pathname.split("/").filter(function (s) { return s.length; });
    if (parts.length && /^index\.html?$/i.test(parts[parts.length - 1]))
        parts.pop();                                    /* a folder's index.html: the folder's name */
    var name = parts.length ? parts[parts.length - 1].replace(/\.html?$/i, "") : "";
    stringToUTF8("/" + (name || "program") + ".prg", out, n);
});

const char *gemsys_own_path(void)
{
    static char path[512];
    if (!path[0]) {
        ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1);    /* (W4) an app's, in its bundle */
        if (n > 0)
            path[n] = 0;
        else
            axw_page_name(path, sizeof(path));
    }
    return path;
}

/* TOS's basepage: libaes's shel_read takes the command line from it -- a page's is empty */
#include "basepage.h"
static BASEPAGE page_base;
BASEPAGE *_base = &page_base;

/* _IDT, the date and time format: none set (the menu bar's clock as the locale has it) */
long gemsys_idt_get(void) { return -1; }
void *Keytbl(void *unshift, void *shift, void *caps) { (void)unshift, (void)shift, (void)caps; return NULL; }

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

/* ---- the TOS calls libvdi makes ---- */

static _DTA *g_dta;
static DIR *g_dir;
static char g_dirname[256], g_pat[96];

void Fsetdta(_DTA *dta) { g_dta = dta; }

/* GEMDOS's search: a folder and a pattern ("/System/Fonts/*.TTF"), its case ignored as on a FAT disk */
long Fsnext(void)
{
    struct dirent *e;
    while (g_dir && (e = readdir(g_dir)) != NULL) {
        if (e->d_name[0] == '.' || fnmatch(g_pat, e->d_name, FNM_CASEFOLD))
            continue;
        memset(g_dta, 0, sizeof(*g_dta));
        snprintf(g_dta->dta_name, sizeof(g_dta->dta_name), "%s", e->d_name);
        return 0;
    }
    return -49;                                 /* ENMFIL */
}

long Fsfirst(const char *pattern, int attr)
{
    (void)attr;
    if (g_dir)
        closedir(g_dir);
    const char *slash = strrchr(pattern, '/');
    snprintf(g_dirname, sizeof(g_dirname), "%.*s", slash ? (int)(slash - pattern) : 1, slash ? pattern : ".");
    snprintf(g_pat, sizeof(g_pat), "%s", slash ? slash + 1 : pattern);
    g_dir = opendir(g_dirname[0] ? g_dirname : "/");
    if (!g_dir)
        return -33;                             /* EFILNF */
    return Fsnext() ? -33 : 0;
}

long Fopen(const char *name, int mode) { (void)name; (void)mode; return -33; }   /* (no MOUSE: device) */
long Fread(int h, long n, void *buf) { (void)h; (void)n; (void)buf; return -1; }
long Fclose(int h) { (void)h; return 0; }
long Fselect(unsigned short ms, long *r, long *w, long *x) { (void)r; (void)w; (void)x; emscripten_sleep(ms); return 0; }

static long g_shift;                            /* the shift keys, as the page's last event had them */
void axw_set_shift(long s) { g_shift = s; }
long Kbshift(int mode) { (void)mode; return g_shift; }

long Setexc(int vec, long addr) { (void)vec; (void)addr; return 0; }
long Slbopen(const char *name, const char *path, long v, SHARED_LIB *sl, SLB_EXEC *fn)
{
    (void)name; (void)path; (void)v; (void)sl; (void)fn;
    return -33;
}
long Slbclose(SHARED_LIB sl) { (void)sl; return 0; }
long Syield(void) { axw_present(); emscripten_sleep(0); return 0; }
long Sremote(int op, void *p, long a, long b) { (void)op; (void)p; (void)a; (void)b; return 0; }
long Crawio(long w) { (void)w; return 0; }
