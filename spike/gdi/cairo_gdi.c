/* AESVCL: cairo's calls that libvdi uses, on GDI (A1b).  See cairo.h.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * A path is kept in device coordinates (the transform applied as it is built), curves and arcs flattened.
 * Fills: the path's polygons as a region (even-odd or winding), painted with the source -- a colour (a solid
 * brush, or an inversion for the difference operator) or a 16x16 surface repeating from the origin (a pattern
 * brush; its transparent pixels kept by two raster operations: D & mask, then D | colour).  A pixel is filled
 * when its centre is inside, as cairo without antialiasing: a coordinate v becomes ceil(v - 0.5).
 * Strokes: GDI's pens through the pixels the path's points are in (floor), 1-pixel lines cosmetic with user
 * dashes, wider ones geometric; the difference operator draws with R2_NOT. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "cairo.h"

struct _cairo_surface {
    int refs, w, h, stride;
    unsigned char *bits;                    /* the DIB section's pixels */
    HDC dc;
    HBITMAP bmp, old;
    unsigned char *ext;                     /* create_for_data on memory of the caller's: copied to and from */
    int ext_stride, own_dc;
};

struct _cairo_pattern {
    int refs;
    int kind;                               /* 0 a colour, 1 a surface */
    double r, g, b, a;
    cairo_surface_t *s;
};

#define MAXSAVE 16
struct gstate {
    double m[6];                            /* xx, yx, xy, yy, x0, y0 */
    cairo_pattern_t *src;
    cairo_operator_t op;
    double lw;
    cairo_line_cap_t cap;
    cairo_line_join_t join;
    double dash[20];
    int ndash;
    double dash_off;
    cairo_fill_rule_t rule;
    int clip;                               /* a clip rectangle, device pixels */
    RECT cr;
};

struct _cairo {
    cairo_surface_t *s;
    struct gstate g, stack[MAXSAVE];
    int depth;
    /* the path: points, the subpaths' starts and whether each is closed */
    POINTFLOAT *pt;
    int npt, cap_pt;
    int sub[512], closed[512], nsub;
    double cx, cy;
    int has_cp;
};

/* ---- the shell's DIB sections ---- */
static struct { void *bits; HDC dc; int w, h; } known[8];

void cairo_gdi_register(void *bits, void *hdc, int width, int height)
{
    for (int k = 0; k < 8; k++)
        if (!known[k].bits || known[k].bits == bits) {
            known[k].bits = bits;
            known[k].dc = (HDC)hdc;
            known[k].w = width;
            known[k].h = height;
            return;
        }
}

/* ---- surfaces ---- */
static cairo_surface_t *dib(int w, int h)
{
    cairo_surface_t *s = calloc(1, sizeof(*s));
    if (!s)
        return NULL;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w > 0 ? w : 1;
    bi.bmiHeader.biHeight = -(h > 0 ? h : 1);
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    s->bmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!s->bmp) {
        free(s);
        return NULL;
    }
    s->dc = CreateCompatibleDC(NULL);
    s->old = SelectObject(s->dc, s->bmp);
    s->own_dc = 1;
    s->bits = bits;
    s->w = w;
    s->h = h;
    s->stride = w * 4;
    s->refs = 1;
    memset(bits, 0, (size_t)s->stride * (h > 0 ? h : 1));
    return s;
}

cairo_surface_t *cairo_image_surface_create(cairo_format_t format, int width, int height)
{
    (void)format;
    return dib(width, height);
}

static void ext_in(cairo_surface_t *s)      /* the caller's memory into the DIB */
{
    GdiFlush();
    for (int y = 0; y < s->h; y++)
        memcpy(s->bits + (size_t)y * s->stride, s->ext + (size_t)y * s->ext_stride, (size_t)s->w * 4);
}

static void ext_out(cairo_surface_t *s)     /* the DIB into the caller's memory */
{
    GdiFlush();
    for (int y = 0; y < s->h; y++)
        memcpy(s->ext + (size_t)y * s->ext_stride, s->bits + (size_t)y * s->stride, (size_t)s->w * 4);
}

cairo_surface_t *cairo_image_surface_create_for_data(unsigned char *data, cairo_format_t format, int width,
                                                     int height, int stride)
{
    (void)format;
    for (int k = 0; k < 8; k++)
        if (known[k].bits && known[k].bits == data) {   /* the shell's own: drawn into directly */
            cairo_surface_t *s = calloc(1, sizeof(*s));
            s->refs = 1;
            s->bits = data;
            s->dc = known[k].dc;
            s->w = width;
            s->h = height;
            s->stride = stride;
            return s;
        }
    cairo_surface_t *s = dib(width, height);
    if (!s)
        return NULL;
    s->ext = data;
    s->ext_stride = stride;
    ext_in(s);
    return s;
}

unsigned char *cairo_image_surface_get_data(cairo_surface_t *s)
{
    return s ? (s->ext ? s->ext : s->bits) : NULL;
}

int cairo_image_surface_get_stride(cairo_surface_t *s)
{
    return s ? (s->ext ? s->ext_stride : s->stride) : 0;
}

cairo_status_t cairo_surface_status(cairo_surface_t *s)
{
    return s ? CAIRO_STATUS_SUCCESS : CAIRO_STATUS_NO_MEMORY;
}

void cairo_surface_flush(cairo_surface_t *s)
{
    if (!s)
        return;
    if (s->ext)
        ext_out(s);
    else
        GdiFlush();
}

void cairo_surface_mark_dirty(cairo_surface_t *s)
{
    if (s && s->ext)
        ext_in(s);
}

void cairo_surface_finish(cairo_surface_t *s)
{
    if (s && s->ext)
        ext_out(s);
}

void cairo_surface_destroy(cairo_surface_t *s)
{
    if (!s || --s->refs > 0)
        return;
    if (s->own_dc) {
        SelectObject(s->dc, s->old);
        DeleteDC(s->dc);
        DeleteObject(s->bmp);
    }
    free(s);
}

/* ---- patterns ---- */
static cairo_pattern_t *rgba(double r, double g, double b, double a)
{
    cairo_pattern_t *p = calloc(1, sizeof(*p));
    p->refs = 1;
    p->r = r, p->g = g, p->b = b, p->a = a;
    return p;
}

cairo_pattern_t *cairo_pattern_create_for_surface(cairo_surface_t *s)
{
    cairo_pattern_t *p = calloc(1, sizeof(*p));
    p->refs = 1;
    p->kind = 1;
    p->s = s;
    s->refs++;
    return p;
}

void cairo_pattern_set_extend(cairo_pattern_t *p, cairo_extend_t e) { (void)p; (void)e; }
void cairo_pattern_set_filter(cairo_pattern_t *p, cairo_filter_t f) { (void)p; (void)f; }

void cairo_pattern_destroy(cairo_pattern_t *p)
{
    if (!p || --p->refs > 0)
        return;
    if (p->s)
        cairo_surface_destroy(p->s);
    free(p);
}

/* ---- the context ---- */
static void g_init(struct gstate *g)
{
    memset(g, 0, sizeof(*g));
    g->m[0] = g->m[3] = 1;
    g->src = rgba(0, 0, 0, 1);
    g->op = CAIRO_OPERATOR_OVER;
    g->lw = 2;
}

cairo_t *cairo_create(cairo_surface_t *target)
{
    cairo_t *cr = calloc(1, sizeof(*cr));
    cr->s = target;
    target->refs++;
    g_init(&cr->g);
    return cr;
}

void cairo_destroy(cairo_t *cr)
{
    if (!cr)
        return;
    while (cr->depth)
        cairo_restore(cr);
    cairo_pattern_destroy(cr->g.src);
    cairo_surface_destroy(cr->s);
    free(cr->pt);
    free(cr);
}

void cairo_save(cairo_t *cr)
{
    if (cr->depth == MAXSAVE)
        return;
    cr->stack[cr->depth++] = cr->g;
    cr->g.src->refs++;
}

void cairo_restore(cairo_t *cr)
{
    if (!cr->depth)
        return;
    cairo_pattern_destroy(cr->g.src);
    cr->g = cr->stack[--cr->depth];
}

void cairo_set_antialias(cairo_t *cr, cairo_antialias_t a) { (void)cr; (void)a; }
void cairo_set_operator(cairo_t *cr, cairo_operator_t op) { cr->g.op = op; }

void cairo_set_source(cairo_t *cr, cairo_pattern_t *p)
{
    p->refs++;
    cairo_pattern_destroy(cr->g.src);
    cr->g.src = p;
}

void cairo_set_source_rgba(cairo_t *cr, double r, double g, double b, double a)
{
    cairo_pattern_destroy(cr->g.src);
    cr->g.src = rgba(r, g, b, a);
}

void cairo_set_source_rgb(cairo_t *cr, double r, double g, double b) { cairo_set_source_rgba(cr, r, g, b, 1); }
void cairo_set_fill_rule(cairo_t *cr, cairo_fill_rule_t rule) { cr->g.rule = rule; }
void cairo_set_line_width(cairo_t *cr, double w) { cr->g.lw = w; }
void cairo_set_line_cap(cairo_t *cr, cairo_line_cap_t cap) { cr->g.cap = cap; }
void cairo_set_line_join(cairo_t *cr, cairo_line_join_t join) { cr->g.join = join; }

void cairo_set_dash(cairo_t *cr, const double *dashes, int n, double offset)
{
    cr->g.ndash = n > 20 ? 20 : n;
    for (int i = 0; i < cr->g.ndash; i++)
        cr->g.dash[i] = dashes[i];
    cr->g.dash_off = offset;
}

static void m_mul(double *m, const double *n)      /* m = n * m (n applied first) */
{
    double r[6] = { n[0] * m[0] + n[1] * m[2], n[0] * m[1] + n[1] * m[3], n[2] * m[0] + n[3] * m[2],
                    n[2] * m[1] + n[3] * m[3], n[4] * m[0] + n[5] * m[2] + m[4], n[4] * m[1] + n[5] * m[3] + m[5] };
    memcpy(m, r, sizeof(r));
}

void cairo_translate(cairo_t *cr, double tx, double ty) { double n[6] = { 1, 0, 0, 1, tx, ty }; m_mul(cr->g.m, n); }
void cairo_scale(cairo_t *cr, double sx, double sy) { double n[6] = { sx, 0, 0, sy, 0, 0 }; m_mul(cr->g.m, n); }

void cairo_rotate(cairo_t *cr, double a)
{
    double c = cos(a), s = sin(a), n[6] = { c, s, -s, c, 0, 0 };
    m_mul(cr->g.m, n);
}

static void dev(const cairo_t *cr, double x, double y, double *dx, double *dy)
{
    const double *m = cr->g.m;
    *dx = m[0] * x + m[2] * y + m[4];
    *dy = m[1] * x + m[3] * y + m[5];
}

void cairo_gdi_user_to_device(cairo_t *cr, double *x, double *y)
{
    dev(cr, *x, *y, x, y);
}

/* ---- the path ---- */
void cairo_new_path(cairo_t *cr)
{
    cr->npt = cr->nsub = 0;
    cr->has_cp = 0;
}

static void add_pt(cairo_t *cr, double dx, double dy)
{
    if (cr->npt == cr->cap_pt) {
        cr->cap_pt = cr->cap_pt ? cr->cap_pt * 2 : 256;
        cr->pt = realloc(cr->pt, (size_t)cr->cap_pt * sizeof(*cr->pt));
    }
    cr->pt[cr->npt].x = (FLOAT)dx;
    cr->pt[cr->npt].y = (FLOAT)dy;
    cr->npt++;
}

static void move_dev(cairo_t *cr, double dx, double dy)
{
    if (cr->nsub < 512) {
        cr->sub[cr->nsub] = cr->npt;
        cr->closed[cr->nsub] = 0;
        cr->nsub++;
    }
    add_pt(cr, dx, dy);
    cr->cx = dx, cr->cy = dy;
    cr->has_cp = 1;
}

static void line_dev(cairo_t *cr, double dx, double dy)
{
    if (!cr->has_cp) {
        move_dev(cr, dx, dy);
    } else {
        if (cr->has_cp == 2)                /* after close_path: a new subpath from the closed one's start */
            move_dev(cr, cr->cx, cr->cy);
        add_pt(cr, dx, dy);
    }
    cr->cx = dx, cr->cy = dy;
}

void cairo_move_to(cairo_t *cr, double x, double y) { double dx, dy; dev(cr, x, y, &dx, &dy); move_dev(cr, dx, dy); }
void cairo_line_to(cairo_t *cr, double x, double y) { double dx, dy; dev(cr, x, y, &dx, &dy); line_dev(cr, dx, dy); }

void cairo_curve_to(cairo_t *cr, double x1, double y1, double x2, double y2, double x3, double y3)
{
    double p0x = cr->cx, p0y = cr->cy, p1x, p1y, p2x, p2y, p3x, p3y;
    dev(cr, x1, y1, &p1x, &p1y);
    dev(cr, x2, y2, &p2x, &p2y);
    dev(cr, x3, y3, &p3x, &p3y);
    if (!cr->has_cp)
        move_dev(cr, p1x, p1y), p0x = p1x, p0y = p1y;
    else if (cr->has_cp == 2)
        move_dev(cr, p0x, p0y);
    for (int i = 1; i <= 24; i++) {
        double t = i / 24.0, u = 1 - t;
        line_dev(cr, u * u * u * p0x + 3 * u * u * t * p1x + 3 * u * t * t * p2x + t * t * t * p3x,
                 u * u * u * p0y + 3 * u * u * t * p1y + 3 * u * t * t * p2y + t * t * t * p3y);
    }
}

static void arc(cairo_t *cr, double xc, double yc, double r, double a1, double a2)
{
    /* steps by the radius in device pixels */
    double ax, ay, bx, by;
    dev(cr, xc, yc, &ax, &ay);
    dev(cr, xc + r, yc + r, &bx, &by);
    double rd = fmax(fabs(bx - ax), fabs(by - ay));
    int n = (int)(fabs(a2 - a1) * fmax(rd, 1) / 2.0) + 4;
    if (n > 720)
        n = 720;
    for (int i = 0; i <= n; i++) {
        double a = a1 + (a2 - a1) * i / n, x, y;
        dev(cr, xc + r * cos(a), yc + r * sin(a), &x, &y);
        if (i == 0 && cr->has_cp != 1)
            move_dev(cr, x, y);
        else
            line_dev(cr, x, y);
    }
}

void cairo_arc(cairo_t *cr, double xc, double yc, double r, double a1, double a2)
{
    while (a2 < a1)
        a2 += 2 * M_PI;
    arc(cr, xc, yc, r, a1, a2);
}

void cairo_arc_negative(cairo_t *cr, double xc, double yc, double r, double a1, double a2)
{
    while (a2 > a1)
        a2 -= 2 * M_PI;
    arc(cr, xc, yc, r, a1, a2);
}

void cairo_rectangle(cairo_t *cr, double x, double y, double w, double h)
{
    cairo_move_to(cr, x, y);
    cairo_line_to(cr, x + w, y);
    cairo_line_to(cr, x + w, y + h);
    cairo_line_to(cr, x, y + h);
    cairo_close_path(cr);
}

void cairo_close_path(cairo_t *cr)
{
    if (cr->nsub) {
        cr->closed[cr->nsub - 1] = 1;
        POINTFLOAT p = cr->pt[cr->sub[cr->nsub - 1]];
        cr->cx = p.x, cr->cy = p.y;
        cr->has_cp = 2;                     /* the next line starts a new subpath there */
    }
}

/* ---- regions, clips, sources ---- */
static int fill_coord(double v) { return (int)ceil(v - 0.5); }   /* centres inside: cairo's pixels */

static HRGN path_region(cairo_t *cr)
{
    if (!cr->npt || !cr->nsub)
        return NULL;
    POINT *p = malloc((size_t)cr->npt * sizeof(*p));
    INT *cnt = malloc((size_t)cr->nsub * sizeof(*cnt));
    int nn = 0, k = 0;
    for (int s = 0; s < cr->nsub; s++) {
        int a = cr->sub[s], b = s + 1 < cr->nsub ? cr->sub[s + 1] : cr->npt;
        if (b - a < 3)
            continue;
        for (int i = a; i < b; i++)
            p[k + i - a] = (POINT){ fill_coord(cr->pt[i].x), fill_coord(cr->pt[i].y) };
        cnt[nn++] = b - a;
        k += b - a;
    }
    HRGN r = nn ? CreatePolyPolygonRgn(p, cnt, nn, cr->g.rule == CAIRO_FILL_RULE_WINDING ? WINDING : ALTERNATE) : NULL;
    free(p);
    free(cnt);
    return r;
}

static HRGN clip_region(cairo_t *cr)
{
    RECT r = { 0, 0, cr->s->w, cr->s->h };
    if (cr->g.clip)
        IntersectRect(&r, &r, &cr->g.cr);
    return CreateRectRgnIndirect(&r);
}

static COLORREF colour(const cairo_pattern_t *p)
{
    int r = (int)lround(p->r * 255), g = (int)lround(p->g * 255), b = (int)lround(p->b * 255);
    return RGB(r < 0 ? 0 : r > 255 ? 255 : r, g < 0 ? 0 : g > 255 ? 255 : g, b < 0 ? 0 : b > 255 ? 255 : b);
}

unsigned cairo_gdi_source_rgb(cairo_t *cr, int *mode)
{
    const cairo_pattern_t *p = cr->g.src;
    *mode = p->kind || p->a <= 0 ? -1 : cr->g.op == CAIRO_OPERATOR_DIFFERENCE ? 1 : 0;
    COLORREF c = p->kind ? 0 : colour(p);
    return (unsigned)GetRValue(c) << 16 | (unsigned)GetGValue(c) << 8 | GetBValue(c);
}

/* a 16x16 (or any) surface as a pattern brush: its colours, or (mask) black where opaque and white where not,
 * or (colour) its colour where opaque and black where not */
static HBRUSH surface_brush(cairo_surface_t *s, int which)
{
    struct { BITMAPINFOHEADER h; uint32_t px[64 * 64]; } b;
    int w = s->w > 64 ? 64 : s->w, h = s->h > 64 ? 64 : s->h;
    memset(&b.h, 0, sizeof(b.h));
    b.h.biSize = sizeof(b.h);
    b.h.biWidth = w;
    b.h.biHeight = -h;
    b.h.biPlanes = 1;
    b.h.biBitCount = 32;
    b.h.biCompression = BI_RGB;
    const unsigned char *data = cairo_image_surface_get_data(s);
    int stride = cairo_image_surface_get_stride(s);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint32_t v = *(const uint32_t *)(data + (size_t)y * stride + (size_t)x * 4);
            int opaque = (v >> 24) != 0;
            b.px[y * w + x] = which == 0 ? (v & 0xFFFFFF) : which == 1 ? (opaque ? 0 : 0xFFFFFF) : (opaque ? v & 0xFFFFFF : 0);
        }
    return CreateDIBPatternBrushPt(&b, DIB_RGB_COLORS);
}

static int surface_opaque(cairo_surface_t *s)
{
    const unsigned char *data = cairo_image_surface_get_data(s);
    int stride = cairo_image_surface_get_stride(s);
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++)
            if (!(*(const uint32_t *)(data + (size_t)y * stride + (size_t)x * 4) >> 24))
                return 0;
    return 1;
}

/* the region painted with the source and the operator */
static void paint_region(cairo_t *cr, HRGN rgn)
{
    HDC dc = cr->s->dc;
    cairo_pattern_t *p = cr->g.src;
    HRGN c = clip_region(cr);
    CombineRgn(rgn, rgn, c, RGN_AND);
    DeleteObject(c);
    SetBrushOrgEx(dc, 0, 0, NULL);
    if (!p->kind) {
        if (p->a <= 0)
            return;
        if (cr->g.op == CAIRO_OPERATOR_DIFFERENCE) {
            InvertRgn(dc, rgn);             /* (the VDI's difference is with white: an inversion) */
            return;
        }
        HBRUSH b = CreateSolidBrush(colour(p));
        FillRgn(dc, rgn, b);
        DeleteObject(b);
        return;
    }
    RECT box;
    if (GetRgnBox(rgn, &box) == NULLREGION)
        return;
    SelectClipRgn(dc, rgn);
    if (cr->g.op == CAIRO_OPERATOR_DIFFERENCE) {
        HBRUSH b = surface_brush(p->s, 2), o = SelectObject(dc, b);
        PatBlt(dc, box.left, box.top, box.right - box.left, box.bottom - box.top, PATINVERT);
        SelectObject(dc, o);
        DeleteObject(b);
    } else if (surface_opaque(p->s)) {
        HBRUSH b = surface_brush(p->s, 0), o = SelectObject(dc, b);
        PatBlt(dc, box.left, box.top, box.right - box.left, box.bottom - box.top, PATCOPY);
        SelectObject(dc, o);
        DeleteObject(b);
    } else {                                /* D & mask, then D | colour: the transparent pixels kept */
        HBRUSH m = surface_brush(p->s, 1), k = surface_brush(p->s, 2), o = SelectObject(dc, m);
        PatBlt(dc, box.left, box.top, box.right - box.left, box.bottom - box.top, 0x00A000C9);
        SelectObject(dc, k);
        PatBlt(dc, box.left, box.top, box.right - box.left, box.bottom - box.top, 0x00FA0089);
        SelectObject(dc, o);
        DeleteObject(m);
        DeleteObject(k);
    }
    SelectClipRgn(dc, NULL);
}

/* ---- drawing ---- */
void cairo_fill_preserve(cairo_t *cr)
{
    HRGN r = path_region(cr);
    if (r) {
        paint_region(cr, r);
        DeleteObject(r);
    }
}

void cairo_fill(cairo_t *cr)
{
    cairo_fill_preserve(cr);
    cairo_new_path(cr);
}

void cairo_paint(cairo_t *cr)
{
    HRGN r = CreateRectRgn(0, 0, cr->s->w, cr->s->h);
    paint_region(cr, r);
    DeleteObject(r);
}

/* the dashes as GDI's user style: on and off runs from the offset, starting with an on run */
static int dash_style(const cairo_t *cr, DWORD *out)
{
    int n = cr->g.ndash;
    if (n < 2)
        return 0;
    double total = 0;
    for (int i = 0; i < n; i++)
        total += cr->g.dash[i];
    if (total <= 0)
        return 0;
    /* walk the pattern from the offset, one pixel at a time (the VDI's are whole pixels, 16 in all) */
    int bits[64], nb = (int)lround(total);
    if (nb > 64)
        nb = 64;
    for (int px = 0; px < nb; px++) {
        double at = fmod(px + cr->g.dash_off, total), acc = 0;
        int on = 1;
        for (int i = 0; i < n; i++) {
            acc += cr->g.dash[i];
            if (at < acc) {
                on = !(i & 1);
                break;
            }
        }
        bits[px] = on;
    }
    int k = 0, i = 0;
    if (!bits[0])
        out[k++] = 0;                       /* an empty first dash: the pattern starts with a gap */
    while (i < nb && k < 16) {
        int v = bits[i], len = 0;
        while (i < nb && bits[i] == v)
            i++, len++;
        out[k++] = (DWORD)len;
    }
    if (k & 1)
        out[k++] = 0;
    return k;
}

void cairo_stroke(cairo_t *cr)
{
    cairo_pattern_t *p = cr->g.src;
    if (p->kind || p->a <= 0 || !cr->npt) {
        cairo_new_path(cr);
        return;
    }
    HDC dc = cr->s->dc;
    HRGN c = clip_region(cr);
    SelectClipRgn(dc, c);
    DeleteObject(c);
    LOGBRUSH lb = { BS_SOLID, colour(p), 0 };
    DWORD style[20];
    int ns = dash_style(cr, style), width = (int)lround(cr->g.lw);
    HPEN pen;
    if (width <= 1)
        pen = ExtCreatePen(PS_COSMETIC | (ns ? PS_USERSTYLE : PS_SOLID), 1, &lb, (DWORD)ns, ns ? style : NULL);
    else
        pen = ExtCreatePen(PS_GEOMETRIC | (ns ? PS_USERSTYLE : PS_SOLID) |
                               (cr->g.cap == CAIRO_LINE_CAP_ROUND ? PS_ENDCAP_ROUND : PS_ENDCAP_FLAT) |
                               (cr->g.join == CAIRO_LINE_JOIN_ROUND ? PS_JOIN_ROUND : PS_JOIN_MITER),
                           (DWORD)width, &lb, (DWORD)ns, ns ? style : NULL);
    HPEN old = SelectObject(dc, pen);
    int rop = SetROP2(dc, cr->g.op == CAIRO_OPERATOR_DIFFERENCE ? R2_NOT : R2_COPYPEN);
    for (int s = 0; s < cr->nsub; s++) {
        int a = cr->sub[s], b = s + 1 < cr->nsub ? cr->sub[s + 1] : cr->npt, n = b - a;
        if (n < 2 && !cr->closed[s])
            continue;
        POINT *q = malloc((size_t)(n + 1) * sizeof(*q));
        for (int i = 0; i < n; i++)
            q[i] = (POINT){ (int)floor(cr->pt[a + i].x), (int)floor(cr->pt[a + i].y) };
        if (cr->closed[s])
            q[n++] = q[0];
        Polyline(dc, q, n);
        free(q);
    }
    SetROP2(dc, rop);
    SelectObject(dc, old);
    DeleteObject(pen);
    SelectClipRgn(dc, NULL);
    cairo_new_path(cr);
}

/* the clip: libvdi's are rectangles (the path's bounding box, intersected with the clip there is) */
void cairo_clip(cairo_t *cr)
{
    if (!cr->npt)
        return;
    double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
    for (int i = 0; i < cr->npt; i++) {
        x0 = fmin(x0, cr->pt[i].x), y0 = fmin(y0, cr->pt[i].y);
        x1 = fmax(x1, cr->pt[i].x), y1 = fmax(y1, cr->pt[i].y);
    }
    RECT r = { fill_coord(x0), fill_coord(y0), fill_coord(x1), fill_coord(y1) };
    if (cr->g.clip)
        IntersectRect(&r, &r, &cr->g.cr);
    cr->g.cr = r;
    cr->g.clip = 1;
    cairo_new_path(cr);
}

void cairo_reset_clip(cairo_t *cr)
{
    cr->g.clip = 0;
}

void *cairo_gdi_dc(cairo_t *cr)
{
    HDC dc = cr->s->dc;
    HRGN c = clip_region(cr);
    SelectClipRgn(dc, c);
    DeleteObject(c);
    return dc;
}

void cairo_gdi_done(cairo_t *cr)
{
    SelectClipRgn(cr->s->dc, NULL);
}
