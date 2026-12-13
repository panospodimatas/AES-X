/* cairo.h - AES-X A12: TCodeEdit on TOS -- the few of cairo's calls that AESXCL's Scintilla editor
 * (aesxcl\ax_code_sci.cxx) and its pop-ups (aesxcl\ax_code_plat.cxx's) make, over a picture of 0xAARRGGBB pixels:
 * an image surface, a context with its translation and a rectangular clip, a colour or a surface painted, saved
 * and restored.  No cairo on the Atari: Scintilla's own drawing is ax_code_soft.inc's, into the same picture
 * (axsoft_target).  Found before any other cairo.h by tos\build.py's -I tos\scicompat; nowhere else.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESX_SOFT_CAIRO_H
#define AESX_SOFT_CAIRO_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

typedef enum { CAIRO_FORMAT_ARGB32 = 0, CAIRO_FORMAT_RGB24 = 1 } cairo_format_t;
typedef enum { CAIRO_OPERATOR_SOURCE = 1, CAIRO_OPERATOR_OVER = 2 } cairo_operator_t;

typedef struct axsoft_surface {
    int w, h;
    uint32_t *data;                     /* w * h pixels, a row each w */
} cairo_surface_t;

struct axsoft_state {
    double tx, ty;                      /* the translation */
    int x0, y0, x1, y1;                 /* the clip, in the surface's pixels: [x0, x1) [y0, y1) */
};

typedef struct axsoft_context {
    cairo_surface_t *s;
    struct axsoft_state st, saved[8];
    int nsaved;
    int path;                           /* a rectangle given (cairo_rectangle), not yet used */
    double px, py, pw, ph;
    int from_surface;                   /* the source: a surface (at sx, sy) or a colour */
    cairo_surface_t *src;
    double sx, sy;
    uint32_t colour;
    cairo_operator_t op;
} cairo_t;

static inline cairo_surface_t *cairo_image_surface_create(cairo_format_t f, int w, int h)
{
    (void)f;
    cairo_surface_t *s = (cairo_surface_t *)calloc(1, sizeof(*s));
    if (!s)
        return NULL;
    s->w = w > 0 ? w : 1, s->h = h > 0 ? h : 1;
    s->data = (uint32_t *)calloc((size_t)s->w * (size_t)s->h, sizeof(uint32_t));
    if (!s->data) {
        free(s);
        return NULL;
    }
    return s;
}

static inline void cairo_surface_destroy(cairo_surface_t *s)
{
    if (s)
        free(s->data), free(s);
}

static inline int cairo_image_surface_get_width(cairo_surface_t *s) { return s ? s->w : 0; }
static inline int cairo_image_surface_get_height(cairo_surface_t *s) { return s ? s->h : 0; }
static inline unsigned char *cairo_image_surface_get_data(cairo_surface_t *s)
{
    return s ? (unsigned char *)s->data : NULL;
}
static inline void cairo_surface_flush(cairo_surface_t *s) { (void)s; }

static inline cairo_t *cairo_create(cairo_surface_t *s)
{
    cairo_t *cr = (cairo_t *)calloc(1, sizeof(*cr));
    if (!cr)
        return NULL;
    cr->s = s;
    cr->st.x1 = s ? s->w : 0, cr->st.y1 = s ? s->h : 0;
    cr->colour = 0xFF000000u;
    cr->op = CAIRO_OPERATOR_OVER;
    return cr;
}

static inline void cairo_destroy(cairo_t *cr) { free(cr); }

static inline void cairo_set_source_rgb(cairo_t *cr, double r, double g, double b)
{
    cr->from_surface = 0;
    cr->colour = 0xFF000000u | (uint32_t)lround(r * 255) << 16 | (uint32_t)lround(g * 255) << 8 |
                 (uint32_t)lround(b * 255);
}

static inline void cairo_set_source_surface(cairo_t *cr, cairo_surface_t *s, double x, double y)
{
    cr->from_surface = 1, cr->src = s, cr->sx = x + cr->st.tx, cr->sy = y + cr->st.ty;
}

static inline void cairo_set_operator(cairo_t *cr, cairo_operator_t op) { cr->op = op; }

static inline void cairo_translate(cairo_t *cr, double x, double y) { cr->st.tx += x, cr->st.ty += y; }

static inline void cairo_save(cairo_t *cr)
{
    if (cr->nsaved < 8)
        cr->saved[cr->nsaved] = cr->st;
    cr->nsaved++;
}

static inline void cairo_restore(cairo_t *cr)
{
    if (cr->nsaved > 0 && --cr->nsaved < 8)
        cr->st = cr->saved[cr->nsaved];
}

static inline void cairo_rectangle(cairo_t *cr, double x, double y, double w, double h)
{
    cr->path = 1, cr->px = x + cr->st.tx, cr->py = y + cr->st.ty, cr->pw = w, cr->ph = h;
}

static inline void cairo_new_path(cairo_t *cr) { cr->path = 0; }

/* the clip: what of it the rectangle given covers (its edges rounded to pixels) */
static inline void cairo_clip(cairo_t *cr)
{
    if (!cr->path)
        return;
    int x0 = (int)lround(cr->px), y0 = (int)lround(cr->py);
    int x1 = (int)lround(cr->px + cr->pw), y1 = (int)lround(cr->py + cr->ph);
    struct axsoft_state *c = &cr->st;
    c->x0 = x0 > c->x0 ? x0 : c->x0, c->y0 = y0 > c->y0 ? y0 : c->y0;
    c->x1 = x1 < c->x1 ? x1 : c->x1, c->y1 = y1 < c->y1 ? y1 : c->y1;
    cr->path = 0;
}

/* a pixel of a source (0xAARRGGBB, its colour not multiplied by its alpha) over another */
static inline uint32_t axsoft_over(uint32_t dst, uint32_t src)
{
    unsigned a = src >> 24;
    if (a == 255)
        return src;
    if (a == 0)
        return dst;
    unsigned r = ((src >> 16 & 255) * a + (dst >> 16 & 255) * (255 - a)) / 255;
    unsigned g = ((src >> 8 & 255) * a + (dst >> 8 & 255) * (255 - a)) / 255;
    unsigned b = ((src & 255) * a + (dst & 255) * (255 - a)) / 255;
    return 0xFF000000u | r << 16 | g << 8 | b;
}

/* the clip filled with the source */
static inline void cairo_paint(cairo_t *cr)
{
    cairo_surface_t *d = cr->s;
    const struct axsoft_state *c = &cr->st;
    if (!d)
        return;
    for (int y = c->y0 > 0 ? c->y0 : 0; y < c->y1 && y < d->h; y++) {
        uint32_t *row = d->data + (size_t)y * (size_t)d->w;
        for (int x = c->x0 > 0 ? c->x0 : 0; x < c->x1 && x < d->w; x++) {
            uint32_t p = cr->colour;
            if (cr->from_surface) {
                int sx = x - (int)lround(cr->sx), sy = y - (int)lround(cr->sy);
                if (!cr->src || sx < 0 || sy < 0 || sx >= cr->src->w || sy >= cr->src->h)
                    continue;
                p = cr->src->data[(size_t)sy * (size_t)cr->src->w + (size_t)sx];
            }
            row[x] = cr->op == CAIRO_OPERATOR_SOURCE ? p : axsoft_over(row[x], p);
        }
    }
}

/* (ax_code_soft.inc's) the context's picture, translation and clip, for Scintilla's Surface to draw with */
static inline cairo_surface_t *axsoft_target(cairo_t *cr, double *tx, double *ty, int clip[4])
{
    *tx = cr->st.tx, *ty = cr->st.ty;
    clip[0] = cr->st.x0, clip[1] = cr->st.y0, clip[2] = cr->st.x1, clip[3] = cr->st.y1;
    return cr->s;
}

#endif
