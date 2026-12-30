/* AESXCL (A6a): canvases -- the VCL's TCanvas drawn by plain C on a picture of 0xAARRGGBB pixels (aesxcl.h says
 * the rules: GDI's).  From gxPascal's A5d canvas (gx/pascal), with what the apps need beyond the VCL: text in a
 * rectangle aligned, wrapped and trimmed, pictures blended and scaled, alpha rectangles, gradients, clipping.
 *
 * A canvas draws on its picture (a bitmap's, an image's), or, while a paint lends it one (ax_cv_paint_begin: a paint
 * box's OnPaint, a draw grid's cell), on that paint's picture, which the control puts on the window as the paint
 * ends.  A paint's picture may stand anywhere in the control (a cell): its origin.  Text is the system's
 * (ax_text.h).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"
#include "ax_text.h"
#include "axlook.h"
#include "ax_print.h"

struct AxCanvas {
    uint32_t pencolor;
    int penwidth, penstyle, penmode;
    uint32_t brushcolor;
    int brushstyle;
    char fontname[64];
    double fontsize;                        /* 0: the system's */
    int fontstyle;
    uint32_t fontcolor;
    uint32_t copymode;
    uint32_t *px;                           /* its picture, w x h; NULL none */
    int w, h;
    int control;                            /* a control's: clear where nothing is drawn, back under it */
    uint32_t back;
    uint32_t *live;                         /* a paint's picture while it lasts, lw x lh at ox, oy */
    int lw, lh, ox, oy;
    int clip, cx1, cy1, cx2, cy2;           /* the clip, in its coordinates */
    int mx, my;                             /* the pen's place */
    void (*changed)(void *data);
    void *data;
    int orphan;                             /* its control freed while it painted: freed as the paint ends */
    AxControl *page;                        /* a printer's page (w x h): what is drawn becomes its steps, no pixels */
    double pscale;                          /* its pixels to a screen's (dpi / 96), for its texts */
};

/* ---- colours ------------------------------------------------------------------------------------------------- */

/* a colour as 0xRRGGBB: the system's its theme's */
static uint32_t rgb(uint32_t c)
{
    if ((c & AX_CLSYSTEM) && c != AX_CLNONE) {
        static const int tc[] = { TC_WINDOW, TC_INK, TC_PAPER, TC_SELECTED, TC_ACCENT, TC_DARK, TC_LIGHT,
                                  TC_MENU_DISABLED };
        static const uint32_t light[] = { 0xFFFFFF, 0x000000, 0xF0F0F0, 0x0078D7, 0x0078D7, 0xA0A0A0, 0xFFFFFF,
                                          0x6D6D6D };
        if (c & 0x80)                       /* (Windows's COLOR_ number: the system's own, A6b) */
            return ax_sys_color((int)(c & 0x7F));
        unsigned i = c & 0xFF;
        if (i >= sizeof(tc) / sizeof(tc[0]))
            i = 2;
        if (aes_screen_handle() <= 0)
            return light[i];
        struct theme_rgba v = look()->color[tc[i]];
        return (uint32_t)v.r << 16 | (uint32_t)v.g << 8 | v.b;
    }
    return c & 0xFFFFFF;
}

uint32_t ax_rgb(uint32_t c)
{
    return rgb(c);
}

/* a truth table's result, bit by bit: the table's bit (p << 2 | s << 1 | d) of each bit's p, s, d */
static uint32_t rop(uint32_t table, uint32_t p, uint32_t s, uint32_t d)
{
    uint32_t r = 0;
    for (uint32_t k = 0; k < 8; ++k)
        if (table & (1u << k))
            r |= ((k & 4) ? p : ~p) & ((k & 2) ? s : ~s) & ((k & 1) ? d : ~d);
    return r & 0x00FFFFFFu;
}

/* TPenMode as GDI's R2_ code (VB6's DrawMode) */
static int pen_r2(int mode)
{
    static const unsigned char r2[] = { 1, 16, 11, 6, 13, 4, 14, 5, 12, 3, 15, 2, 9, 8, 7, 10 };
    return mode >= 0 && mode < 16 ? r2[mode] : 13;
}

/* its table over (pen, picture), widened to (p, s, d) with s the pen */
static uint32_t pen_table(int mode)
{
    uint32_t t = (uint32_t)(pen_r2(mode) - 1), table = 0;
    for (uint32_t k = 0; k < 8; ++k) {
        uint32_t i = ((k & 2) ? 2u : 0) | (k & 1);
        if (t & (1u << i))
            table |= 1u << k;
    }
    return table;
}

/* the system's font when the canvas names none */
static void font_of(const AxCanvas *cv, const char **name, double *points)
{
    *name = cv->fontname, *points = cv->fontsize;
    if ((!**name || *points <= 0) && aes_screen_handle() > 0) {
        const struct theme_font_spec *f = &look()->font[TF_UI];
        if (!**name)
            *name = f->family;
        if (*points <= 0)
            *points = f->points;
    }
    if (*points <= 0)
        *points = 9;
    if (cv->page)
        *points *= cv->pscale;
}

/* ---- a printer's page ---------------------------------------------------------------------------------------- */

void ax_cv_set_page(AxCanvas *cv, AxControl *page, int w, int h, int dpi)
{
    if (cv)
        cv->page = page, cv->w = w, cv->h = h, cv->pscale = dpi / 96.0;
}

/* a new step of the page with the canvas's pen and brush */
static struct op *step(AxCanvas *cv, int type, int fill, int frame)
{
    struct op *o = ax_page_step(cv->page, type);
    o->color = rgb(cv->pencolor), o->width = cv->penwidth, o->style = frame ? cv->penstyle : AX_PSCLEAR;
    o->mode = pen_r2(cv->penmode);
    o->fill = fill && cv->brushstyle != AX_BSCLEAR, o->fill_color = rgb(cv->brushcolor);
    o->rop = AX_CMSRCCOPY;
    o->clip = cv->clip, o->cx1 = cv->cx1, o->cy1 = cv->cy1, o->cx2 = cv->cx2, o->cy2 = cv->cy2;
    return o;
}

static void step_poly(AxCanvas *cv, const int *xy, int n, int closed, int fill, int frame)
{
    int *to = malloc(sizeof(int) * 2 * (size_t)n);
    if (!to)
        return;
    memcpy(to, xy, sizeof(int) * 2 * (size_t)n);
    struct op *o = step(cv, OP_POLY, fill && closed, frame);
    o->xy = to, o->nxy = n, o->closed = closed;
}

static void step_fill(AxCanvas *cv, int x1, int y1, int x2, int y2, uint32_t color)
{
    const int xy[8] = { x1, y1, x2, y1, x2, y2, x1, y2 };
    uint32_t was = cv->brushcolor;
    int style = cv->brushstyle, mode = cv->penmode;
    cv->brushcolor = color, cv->brushstyle = AX_BSSOLID, cv->penmode = AX_PMCOPY;
    step_poly(cv, xy, 4, 1, 1, 0);
    cv->brushcolor = was, cv->brushstyle = style, cv->penmode = mode;
}

/* w x h pixels (malloc'd: the step's now) into a rectangle */
static void step_image(AxCanvas *cv, int x, int y, int width, int height, uint32_t *px, int w, int h, uint32_t rop3)
{
    struct op *o = step(cv, OP_IMAGE, 0, 0);
    o->x1 = x, o->y1 = y, o->x2 = width, o->y2 = height;
    o->px = px, o->r = w, o->fill = h, o->rop = rop3;
}

/* ---- the picture drawn on ------------------------------------------------------------------------------------ */

typedef struct {
    AxCanvas *cv;
    uint32_t *t;                            /* the pixels drawn on, w x h, at ox, oy */
    int w, h, ox, oy;
    int x1, y1, x2, y2;                     /* where it may draw, in t (x2, y2 outside) */
    uint32_t table, brush, under;
    int plain;                              /* pmCopy */
    size_t k;                               /* the pen's pattern's place, along an outline */
} Target;

static int target(AxCanvas *cv, Target *g)
{
    g->cv = cv;
    g->k = 0;
    if (cv->live)
        g->t = cv->live, g->w = cv->lw, g->h = cv->lh, g->ox = cv->ox, g->oy = cv->oy;
    else
        g->t = cv->px, g->w = cv->w, g->h = cv->h, g->ox = g->oy = 0;
    g->x1 = 0, g->y1 = 0, g->x2 = g->w, g->y2 = g->h;
    if (cv->clip) {
        int a = cv->cx1 - g->ox, b = cv->cy1 - g->oy, c = cv->cx2 - g->ox, d = cv->cy2 - g->oy;
        g->x1 = a > g->x1 ? a : g->x1, g->y1 = b > g->y1 ? b : g->y1;
        g->x2 = c < g->x2 ? c : g->x2, g->y2 = d < g->y2 ? d : g->y2;
    }
    g->plain = cv->penmode == AX_PMCOPY;
    g->table = pen_table(cv->penmode);
    g->brush = rgb(cv->brushcolor);
    g->under = cv->back == AX_CLNONE ? rgb(AX_CLBTNFACE) : rgb(cv->back);
    return g->t && g->w > 0 && g->h > 0 && g->x1 < g->x2 && g->y1 < g->y2;
}

static uint32_t *at(const Target *g, int x, int y)
{
    x -= g->ox, y -= g->oy;
    if (x < g->x1 || y < g->y1 || x >= g->x2 || y >= g->y2)
        return NULL;
    return &g->t[(size_t)y * (size_t)g->w + (size_t)x];
}

static void put(const Target *g, int x, int y, uint32_t c)
{
    uint32_t *p = at(g, x, y);
    if (!p)
        return;
    if (g->plain)
        *p = 0xFF000000u | c;
    else {
        uint32_t d = (*p >> 24) < 128 ? g->under : (*p & 0xFFFFFF);
        *p = 0xFF000000u | rop(g->table, g->brush, c, d);
    }
}

static void span(const Target *g, int x1, int x2, int y, uint32_t c)   /* x1 .. x2, both in */
{
    int lo = g->x1 + g->ox, hi = g->x2 - 1 + g->ox;
    if (y - g->oy < g->y1 || y - g->oy >= g->y2)
        return;
    if (x1 < lo)
        x1 = lo;
    if (x2 > hi)
        x2 = hi;
    for (int x = x1; x <= x2; x++)
        put(g, x, y, c);
}

/* src over the pixel, both 0xAARRGGBB */
static void blend(uint32_t *p, uint32_t s)
{
    unsigned sa = s >> 24;
    if (sa == 0)
        return;
    if (sa == 255) {
        *p = s;
        return;
    }
    uint32_t d = *p;
    unsigned da = d >> 24, oa = sa + da * (255 - sa) / 255;
    if (oa == 0) {
        *p = 0;
        return;
    }
    unsigned r = (((s >> 16) & 255) * sa + ((d >> 16) & 255) * da * (255 - sa) / 255) / oa;
    unsigned gg = (((s >> 8) & 255) * sa + ((d >> 8) & 255) * da * (255 - sa) / 255) / oa;
    unsigned b = ((s & 255) * sa + (d & 255) * da * (255 - sa) / 255) / oa;
    *p = (uint32_t)oa << 24 | r << 16 | gg << 8 | b;
}

static void changed(AxCanvas *cv)
{
    if (!cv->live && cv->changed)
        cv->changed(cv->data);
}

/* ---- lines --------------------------------------------------------------------------------------------------- */

static void dot(const Target *g, int x, int y, int width, uint32_t c)
{
    if (width <= 1) {
        put(g, x, y, c);
        return;
    }
    int a = -(width / 2), b = a + width - 1;
    for (int yy = y + a; yy <= y + b; yy++)
        span(g, x + a, x + b, yy, c);
}

/* x1, y1 to x2, y2, the last pixel left out (last: in); the pen's style a pattern along it */
static void line(Target *g, int x1, int y1, int x2, int y2, int last)
{
    const AxCanvas *cv = g->cv;
    static const char *dashes[] = { "1", "111111000", "100", "1111110001000", "1111110001000100" };
    if (cv->penstyle == AX_PSCLEAR)
        return;
    const char *pat = dashes[cv->penstyle >= 0 && cv->penstyle <= 4 ? cv->penstyle : 0];
    size_t np = strlen(pat);
    uint32_t c = rgb(cv->pencolor);
    int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1, dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1, e = dx + dy;
    for (;;) {
        if (x1 == x2 && y1 == y2 && !last)
            break;
        if (pat[g->k++ % np] == '1')
            dot(g, x1, y1, cv->penwidth, c);
        if (x1 == x2 && y1 == y2)
            break;
        int e2 = 2 * e;
        if (e2 >= dy)
            e += dy, x1 += sx;
        if (e2 <= dx)
            e += dx, y1 += sy;
    }
}

/* ---- shapes -------------------------------------------------------------------------------------------------- */

/* a polygon's inside (GDI's alternate: even-odd), at the pixels' centres */
static void fill_poly(const Target *g, const double *x, const double *y, int n, uint32_t c)
{
    if (n < 3)
        return;
    double top = y[0], bottom = y[0];
    for (int i = 1; i < n; i++)
        top = y[i] < top ? y[i] : top, bottom = y[i] > bottom ? y[i] : bottom;
    double *xs = malloc(sizeof(double) * (size_t)n);
    for (int row = (int)floor(top); row <= (int)ceil(bottom); row++) {
        double cy = row + .5;
        int m = 0;
        for (int i = 0, j = n - 1; i < n; j = i++)
            if ((y[i] <= cy && y[j] > cy) || (y[j] <= cy && y[i] > cy))
                xs[m++] = x[i] + (cy - y[i]) * (x[j] - x[i]) / (y[j] - y[i]);
        for (int a = 1; a < m; a++)
            for (int b = a; b > 0 && xs[b - 1] > xs[b]; b--) {
                double t = xs[b];
                xs[b] = xs[b - 1], xs[b - 1] = t;
            }
        for (int k = 0; k + 1 < m; k += 2) {
            int from = (int)ceil(xs[k] - .5), to = (int)ceil(xs[k + 1] - .5) - 1;
            if (to >= from)
                span(g, from, to, row, c);
        }
    }
    free(xs);
}

/* an ellipse's or a rounded rectangle's outline as points, in the box x1, y1 .. x2, y2 (outside) */
static int round_points(double x1, double y1, double x2, double y2, double rx, double ry, double *px, double *py,
                        int max)
{
    int n = 0, per = (max - 4) / 4;
    double cx[4] = { x2 - rx, x1 + rx, x1 + rx, x2 - rx }, cy[4] = { y1 + ry, y1 + ry, y2 - ry, y2 - ry };
    for (int q = 0; q < 4; q++)
        for (int i = 0; i <= per && n < max; i++) {
            double t = (q + (double)i / per) * 3.14159265358979 / 2;
            px[n] = cx[q] + rx * cos(t), py[n] = cy[q] - ry * sin(t), n++;
        }
    return n;
}

static void outline(Target *g, const double *x, const double *y, int n, int closed)
{
    for (int i = 0; i + 1 < n; i++)
        line(g, (int)floor(x[i]), (int)floor(y[i]), (int)floor(x[i + 1]), (int)floor(y[i + 1]), 0);
    if (closed && n > 1)
        line(g, (int)floor(x[n - 1]), (int)floor(y[n - 1]), (int)floor(x[0]), (int)floor(y[0]), 0);
}

/* shape: 0 rectangle, 1 ellipse, 2 rounded rectangle; fill: Brush's, frame: Pen's */
void ax_cv_shape(AxCanvas *cv, int kind, int x1, int y1, int x2, int y2, int rx, int ry, int fill, int frame)
{
    Target g;
    if (!cv || (!target(cv, &g) && !cv->page))
        return;
    if (x2 < x1) {
        int t = x1;
        x1 = x2, x2 = t;
    }
    if (y2 < y1) {
        int t = y1;
        y1 = y2, y2 = t;
    }
    if (cv->page) {
        if (x1 == x2 || y1 == y2)
            return;
        if (kind == 2) {
            double px[132], py[132];
            int n = round_points(x1, y1, x2 - (frame != 0), y2 - (frame != 0), (rx > x2 - x1 ? x2 - x1 : rx) / 2.0,
                                 (ry > y2 - y1 ? y2 - y1 : ry) / 2.0, px, py, 132), xy[2 * 132];
            for (int i = 0; i < n; i++)
                xy[2 * i] = (int)lround(px[i]), xy[2 * i + 1] = (int)lround(py[i]);
            step_poly(cv, xy, n, 1, fill, frame);
        } else if (kind == 0 && (!frame || cv->penstyle == AX_PSCLEAR)) {
            const int xy[8] = { x1, y1, x2, y1, x2, y2, x1, y2 };
            step_poly(cv, xy, 4, 1, fill, 0);
        } else {
            struct op *o = step(cv, kind ? OP_ELLIPSE : OP_BOX, fill, frame);
            o->x1 = x1, o->y1 = y1, o->x2 = x2 - 1, o->y2 = y2 - 1;
            if (kind)                       /* (its centre and its radii) */
                o->x2 = (x2 - 1 - x1) / 2, o->y2 = (y2 - 1 - y1) / 2, o->x1 += o->x2, o->y1 += o->y2;
        }
        return;
    }
    int f = fill && cv->brushstyle != AX_BSCLEAR, s = frame && cv->penstyle != AX_PSCLEAR;
    uint32_t brush = rgb(cv->brushcolor);
    if (kind == 0) {
        if (f)
            for (int y = y1; y < y2; y++)
                span(&g, x1, x2 - 1, y, brush);
        if (s) {
            line(&g, x1, y1, x2 - 1, y1, 1), line(&g, x1, y2 - 1, x2 - 1, y2 - 1, 1);
            line(&g, x1, y1, x1, y2 - 1, 1), line(&g, x2 - 1, y1, x2 - 1, y2 - 1, 1);
        }
    }
    else {
        double px[132], py[132];
        double rxx = kind == 1 ? (x2 - x1) / 2.0 : (rx > x2 - x1 ? x2 - x1 : rx) / 2.0;
        double ryy = kind == 1 ? (y2 - y1) / 2.0 : (ry > y2 - y1 ? y2 - y1 : ry) / 2.0;
        int n = round_points(x1, y1, x2, y2, rxx, ryy, px, py, 132);
        if (f)
            fill_poly(&g, px, py, n, brush);
        if (s) {
            for (int i = 0; i < n; i++)
                px[i] = px[i] > x2 - .5 ? x2 - .5 : px[i], py[i] = py[i] > y2 - .5 ? y2 - .5 : py[i];
            outline(&g, px, py, n, 1);
        }
    }
    changed(cv);
}

/* ---- the calls ----------------------------------------------------------------------------------------------- */

AxCanvas *ax_cv_new(int width, int height)
{
    AxCanvas *cv = calloc(1, sizeof(AxCanvas));
    cv->pencolor = 0x000000, cv->penwidth = 1, cv->penmode = AX_PMCOPY;
    cv->brushcolor = 0xFFFFFF;
    cv->fontcolor = 0x000000;
    cv->copymode = AX_CMSRCCOPY;
    cv->back = 0xFFFFFF;
    ax_cv_set_size(cv, width, height);
    return cv;
}

void ax_cv_free(AxCanvas *cv)
{
    if (!cv)
        return;
    free(cv->px);
    free(cv->live);
    free(cv);
}

int ax_cv_width(const AxCanvas *cv) { return cv ? cv->w : 0; }
int ax_cv_height(const AxCanvas *cv) { return cv ? cv->h : 0; }

void ax_cv_on_change(AxCanvas *cv, void (*fn)(void *data), void *data)
{
    if (cv)
        cv->changed = fn, cv->data = data;
}

void ax_cv_control(AxCanvas *cv, uint32_t back)
{
    if (cv)
        cv->control = 1, cv->back = back;
}

void ax_cv_set_size(AxCanvas *cv, int width, int height)
{
    if (!cv || cv->page)                    /* (a page's: ax_page_size) */
        return;
    width = width < 0 ? 0 : width, height = height < 0 ? 0 : height;
    if (width == cv->w && height == cv->h && (cv->px || !width || !height))
        return;
    uint32_t *n = width > 0 && height > 0 ? malloc(sizeof(uint32_t) * (size_t)width * (size_t)height) : NULL;
    for (int y = 0; n && y < height; y++)
        for (int x = 0; x < width; x++)
            n[(size_t)y * width + x] = cv->px && x < cv->w && y < cv->h ? cv->px[(size_t)y * cv->w + x]
                                     : cv->control ? 0x00FFFFFFu : 0xFFFFFFFFu;
    free(cv->px);
    cv->px = n, cv->w = width, cv->h = height;
    changed(cv);
}

void ax_cv_pen(AxCanvas *cv, uint32_t color, int width, int style)
{
    if (cv)
        cv->pencolor = color, cv->penwidth = width < 1 ? 1 : width, cv->penstyle = style;
}

void ax_cv_pen_mode(AxCanvas *cv, int mode) { if (cv) cv->penmode = mode; }
void ax_cv_brush(AxCanvas *cv, uint32_t color, int style) { if (cv) cv->brushcolor = color, cv->brushstyle = style; }
void ax_cv_copy_mode(AxCanvas *cv, uint32_t rop3) { if (cv) cv->copymode = rop3; }

void ax_cv_font(AxCanvas *cv, const char *name, double points, int style, uint32_t color)
{
    if (!cv)
        return;
    snprintf(cv->fontname, sizeof(cv->fontname), "%s", name ? name : "");
    cv->fontsize = points, cv->fontstyle = style, cv->fontcolor = color;
}

void ax_cv_clip(AxCanvas *cv, int x1, int y1, int x2, int y2)
{
    if (cv)
        cv->clip = 1, cv->cx1 = x1, cv->cy1 = y1, cv->cx2 = x2, cv->cy2 = y2;
}

void ax_cv_unclip(AxCanvas *cv) { if (cv) cv->clip = 0; }

void ax_cv_move_to(AxCanvas *cv, int x, int y) { if (cv) cv->mx = x, cv->my = y; }

void ax_cv_line_to(AxCanvas *cv, int x, int y)
{
    if (!cv)
        return;
    ax_cv_line(cv, cv->mx, cv->my, x, y);
    cv->mx = x, cv->my = y;
}

void ax_cv_line(AxCanvas *cv, int x1, int y1, int x2, int y2)
{
    Target g;
    if (cv && cv->page) {
        struct op *o = step(cv, OP_LINE, 0, 1);
        o->x1 = x1, o->y1 = y1, o->x2 = x2, o->y2 = y2;
        return;
    }
    if (!cv || !target(cv, &g))
        return;
    line(&g, x1, y1, x2, y2, 0);
    changed(cv);
}

void ax_cv_rectangle(AxCanvas *cv, int x1, int y1, int x2, int y2) { ax_cv_shape(cv, 0, x1, y1, x2, y2, 0, 0, 1, 1); }
void ax_cv_ellipse(AxCanvas *cv, int x1, int y1, int x2, int y2) { ax_cv_shape(cv, 1, x1, y1, x2, y2, 0, 0, 1, 1); }
void ax_cv_round_rect(AxCanvas *cv, int x1, int y1, int x2, int y2, int rx, int ry) { ax_cv_shape(cv, 2, x1, y1, x2, y2, rx, ry, 1, 1); }

void ax_cv_fill_rect(AxCanvas *cv, int x1, int y1, int x2, int y2)
{
    if (!cv)
        return;
    int style = cv->brushstyle, mode = cv->penmode;
    cv->brushstyle = AX_BSSOLID, cv->penmode = AX_PMCOPY;
    ax_cv_shape(cv, 0, x1, y1, x2, y2, 0, 0, 1, 0);
    cv->brushstyle = style, cv->penmode = mode;
}

void ax_cv_frame_rect(AxCanvas *cv, int x1, int y1, int x2, int y2)
{
    if (!cv)
        return;
    uint32_t pc = cv->pencolor;
    int pw = cv->penwidth, ps = cv->penstyle, mode = cv->penmode;
    cv->pencolor = cv->brushcolor, cv->penwidth = 1, cv->penstyle = AX_PSSOLID, cv->penmode = AX_PMCOPY;
    ax_cv_shape(cv, 0, x1, y1, x2, y2, 0, 0, 0, 1);
    cv->pencolor = pc, cv->penwidth = pw, cv->penstyle = ps, cv->penmode = mode;
}

/* dotted, each pixel inverted: drawn twice, gone */
void ax_cv_focus_rect(AxCanvas *cv, int x1, int y1, int x2, int y2)
{
    Target g;
    if (!cv || !target(cv, &g))
        return;
    for (int x = x1; x < x2; x++)
        if (((x - x1) & 1) == 0) {
            uint32_t *p = at(&g, x, y1), *q = at(&g, x, y2 - 1);
            if (p)
                *p = 0xFF000000u | (~*p & 0xFFFFFF);
            if (q && y2 - 1 != y1)
                *q = 0xFF000000u | (~*q & 0xFFFFFF);
        }
    for (int y = y1 + 1; y < y2 - 1; y++)
        if (((y - y1) & 1) == 0) {
            uint32_t *p = at(&g, x1, y), *q = at(&g, x2 - 1, y);
            if (p)
                *p = 0xFF000000u | (~*p & 0xFFFFFF);
            if (q && x2 - 1 != x1)
                *q = 0xFF000000u | (~*q & 0xFFFFFF);
        }
    changed(cv);
}

static void canvas_poly(AxCanvas *cv, const int *xy, int n, int closed)
{
    Target g;
    if (cv && cv->page && n > 0 && xy)
        step_poly(cv, xy, n, closed, 1, 1);
    if (!cv || n <= 0 || !xy || !target(cv, &g))
        return;
    double *x = malloc(sizeof(double) * (size_t)n), *y = malloc(sizeof(double) * (size_t)n);
    if (closed && cv->brushstyle != AX_BSCLEAR) {
        for (int i = 0; i < n; i++)
            x[i] = xy[2 * i], y[i] = xy[2 * i + 1];
        fill_poly(&g, x, y, n, rgb(cv->brushcolor));
    }
    for (int i = 0; i < n; i++)
        x[i] = xy[2 * i] + .5, y[i] = xy[2 * i + 1] + .5;
    if (cv->penstyle != AX_PSCLEAR)
        outline(&g, x, y, n, closed);
    free(x), free(y);
    changed(cv);
}

void ax_cv_polygon(AxCanvas *cv, const int *xy, int n) { canvas_poly(cv, xy, n, 1); }
void ax_cv_polyline(AxCanvas *cv, const int *xy, int n) { canvas_poly(cv, xy, n, 0); }

/* Arc, Pie, Chord (kind 0, 1, 2): the ellipse in x1..y2, from the line to x3, y3 counterclockwise to x4, y4 */
static void arc(AxCanvas *cv, int kind, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4)
{
    double cx = (x1 + x2) / 2.0, cy = (y1 + y2) / 2.0, rx = (x2 - x1) / 2.0, ry = (y2 - y1) / 2.0;
    if (!cv || rx <= 0 || ry <= 0)
        return;
    double a = atan2(cy - y3, x3 - cx), b = atan2(cy - y4, x4 - cx), sweep = b - a;
    while (sweep <= 0)
        sweep += 2 * 3.14159265358979;
    int xy[2 * 196], n = 0, parts = cv->page ? 192 : 48;       /* (paper's radii are thousands of pixels) */
    if (kind == 1)
        xy[2 * n] = (int)cx, xy[2 * n + 1] = (int)cy, n++;
    for (int i = 0; i <= parts; i++) {
        double t = a + sweep * i / parts;
        xy[2 * n] = (int)floor(cx + rx * cos(t)), xy[2 * n + 1] = (int)floor(cy - ry * sin(t)), n++;
    }
    if (kind == 0) {
        int style = cv->brushstyle;
        cv->brushstyle = AX_BSCLEAR;
        canvas_poly(cv, xy, n, 0);
        cv->brushstyle = style;
    }
    else
        canvas_poly(cv, xy, n, 1);
}

void ax_cv_arc(AxCanvas *cv, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4) { arc(cv, 0, x1, y1, x2, y2, x3, y3, x4, y4); }
void ax_cv_pie(AxCanvas *cv, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4) { arc(cv, 1, x1, y1, x2, y2, x3, y3, x4, y4); }
void ax_cv_chord(AxCanvas *cv, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4) { arc(cv, 2, x1, y1, x2, y2, x3, y3, x4, y4); }

/* ---- text ---------------------------------------------------------------------------------------------------- */

void ax_cv_text_size(AxCanvas *cv, const char *s, int *width, int *height)
{
    const char *name;
    double pts;
    int w = 0, h = 0;
    if (!cv) {
        *width = *height = 0;
        return;
    }
    font_of(cv, &name, &pts);
    ax_text_extent(name, pts, cv->fontstyle, s && *s ? s : "", &w, &h, NULL);
    *width = s && *s ? w : 0, *height = h;
}

int ax_cv_text_width(AxCanvas *cv, const char *s)
{
    int w, h;
    ax_cv_text_size(cv, s, &w, &h);
    return w;
}

int ax_cv_text_height(AxCanvas *cv, const char *s)
{
    int w, h;
    ax_cv_text_size(cv, s, &w, &h);
    return h;
}

/* one line of text at x, y: the Brush under it (unless clear), the font's colour blended by its coverage */
static void text_line(AxCanvas *cv, const Target *g, int x, int y, const char *s, int brush)
{
    const char *name;
    double pts;
    int w = 0, h = 0;
    font_of(cv, &name, &pts);
    if (cv->page) {
        ax_text_extent(name, pts, cv->fontstyle, s, &w, &h, NULL);
        if (brush && cv->brushstyle != AX_BSCLEAR)
            step_fill(cv, x, y, x + w, y + h, cv->brushcolor);
        struct op *o = step(cv, OP_TEXT, 0, 0);
        o->x1 = x, o->y1 = y, o->color = rgb(cv->fontcolor), o->text = malloc(strlen(s) + 1);
        strcpy(o->text, s);
        snprintf(o->font, sizeof(o->font), "%s", name);
        o->points = 1, o->scale = pts, o->fstyle = cv->fontstyle;
        return;
    }
    unsigned char *cov = ax_text_coverage(name, pts, cv->fontstyle, s, &w, &h);
    if (brush && cv->brushstyle != AX_BSCLEAR)
        for (int yy = 0; yy < h; yy++)
            span(g, x, x + w - 1, y + yy, rgb(cv->brushcolor));
    uint32_t fc = rgb(cv->fontcolor);
    for (int yy = 0; cov && yy < h; yy++)
        for (int xx = 0; xx < w; xx++) {
            unsigned a = cov[(size_t)yy * w + xx];
            uint32_t *p = a ? at(g, x + xx, y + yy) : NULL;
            if (!p)
                continue;
            if ((*p >> 24) < 128 && cv->back == AX_CLNONE) {    /* (clear: the text alone, its coverage its alpha) */
                blend(p, (uint32_t)a << 24 | fc);
                continue;
            }
            uint32_t d = (*p >> 24) < 128 ? g->under : *p;
            uint32_t r = (((fc >> 16) & 255) * a + ((d >> 16) & 255) * (255 - a)) / 255;
            uint32_t gg = (((fc >> 8) & 255) * a + ((d >> 8) & 255) * (255 - a)) / 255;
            uint32_t b = ((fc & 255) * a + (d & 255) * (255 - a)) / 255;
            *p = 0xFF000000u | r << 16 | gg << 8 | b;
        }
    free(cov);
}

void ax_cv_text_out(AxCanvas *cv, int x, int y, const char *s)
{
    Target g;
    if (!cv || !s || !*s || (!target(cv, &g) && !cv->page))
        return;
    text_line(cv, &g, x, y, s, 1);
    changed(cv);
}

/* the bytes of s's first n characters (UTF-8) */
static size_t utf8_bytes(const char *s, size_t len, size_t n)
{
    size_t i = 0;
    while (i < len && n > 0) {
        i++;
        while (i < len && ((unsigned char)s[i] & 0xC0) == 0x80)
            i++;
        n--;
    }
    return i;
}

static size_t utf8_count(const char *s, size_t len)
{
    size_t n = 0;
    for (size_t i = 0; i < len; i++)
        n += ((unsigned char)s[i] & 0xC0) != 0x80;
    return n;
}

/* a line cut to width with "..." at its end, as long as it fits (malloc'd) */
static char *ellipsis(AxCanvas *cv, const char *s, size_t len, int width)
{
    char *t = malloc(len + 4);
    memcpy(t, s, len), t[len] = '\0';
    if (ax_cv_text_width(cv, t) <= width)
        return t;
    size_t lo = 0, hi = utf8_count(s, len);
    while (lo < hi) {                       /* the most characters that fit with "..." */
        size_t mid = (lo + hi + 1) / 2, b = utf8_bytes(s, len, mid);
        memcpy(t, s, b), strcpy(t + b, "...");
        if (ax_cv_text_width(cv, t) <= width)
            lo = mid;
        else
            hi = mid - 1;
    }
    size_t b = utf8_bytes(s, len, lo);
    memcpy(t, s, b), strcpy(t + b, "...");
    return t;
}

/* the lines of s in a rectangle width wide (format's word break, single line) */
static int text_lines(AxCanvas *cv, const char *s, int width, int format, char ***out)
{
    char **lines = NULL;
    int n = 0, cap = 0;
    const char *p = s;
    for (;;) {
        size_t len = (format & AX_TFSINGLELINE) ? strlen(p) : strcspn(p, "\n");
        size_t take = len;
        if ((format & AX_TFWORDBREAK) && width > 0) {
            /* as many words as fit; a word longer than the line alone on it */
            char *t = malloc(len + 1);
            size_t best = 0, i = 0;
            for (;;) {
                while (i < len && p[i] != ' ')
                    i++;
                memcpy(t, p, i), t[i] = '\0';
                if (ax_cv_text_width(cv, t) > width && best > 0)
                    break;
                best = i;
                if (i >= len || ax_cv_text_width(cv, t) > width)
                    break;
                while (i < len && p[i] == ' ')
                    i++;
            }
            free(t);
            take = best ? best : len;
        }
        size_t keep = take;
        while (keep > 0 && (p[keep - 1] == '\r' || p[keep - 1] == ' ' && take < len))
            keep--;
        if (n == cap)
            cap = cap ? cap * 2 : 8, lines = realloc(lines, sizeof(char *) * (size_t)cap);
        lines[n] = malloc(keep + 1);
        memcpy(lines[n], p, keep), lines[n][keep] = '\0';
        n++;
        p += take;
        if (take < len) {
            while (*p == ' ')
                p++;
            continue;
        }
        if (*p == '\n') {
            p++;
            continue;
        }
        break;
    }
    *out = lines;
    return n;
}

void ax_cv_text_rect(AxCanvas *cv, int x1, int y1, int x2, int y2, const char *s, int format)
{
    Target g;
    if (!cv || !s)
        return;
    int had = cv->clip, cx1 = cv->cx1, cy1 = cv->cy1, cx2 = cv->cx2, cy2 = cv->cy2;
    if (!(format & AX_TFNOCLIP)) {
        int a = x1, b = y1, c = x2, d = y2;
        if (had)
            a = a > cx1 ? a : cx1, b = b > cy1 ? b : cy1, c = c < cx2 ? c : cx2, d = d < cy2 ? d : cy2;
        ax_cv_clip(cv, a, b, c, d);
    }
    if (target(cv, &g) || cv->page) {
        char **lines;
        int n = text_lines(cv, s, x2 - x1, format, &lines), lh = ax_cv_text_height(cv, "");
        int y = (format & AX_TFBOTTOM) ? y2 - n * lh : (format & AX_TFVCENTER) ? y1 + (y2 - y1 - n * lh) / 2 : y1;
        for (int i = 0; i < n; i++, y += lh) {
            char *t = (format & AX_TFENDELLIPSIS) ? ellipsis(cv, lines[i], strlen(lines[i]), x2 - x1) : lines[i];
            int w = ax_cv_text_width(cv, t);
            int x = (format & AX_TFRIGHT) ? x2 - w : (format & AX_TFCENTER) ? x1 + (x2 - x1 - w) / 2 : x1;
            if (*t)
                text_line(cv, &g, x, y, t, 0);
            if (t != lines[i])
                free(t);
            free(lines[i]);
        }
        free(lines);
    }
    cv->clip = had, cv->cx1 = cx1, cv->cy1 = cy1, cv->cx2 = cx2, cv->cy2 = cy2;
    changed(cv);
}

/* ---- pictures ------------------------------------------------------------------------------------------------ */

/* another canvas's picture (part sx, sy, sw x sh) into dx, dy, dw x dh, stretched (the nearest pixel), by CopyMode */
static void blit(AxCanvas *cv, int dx, int dy, int dw, int dh, const AxCanvas *s, int sx, int sy, int sw, int sh)
{
    Target g;
    if (cv && cv->page && s && s->px && sw > 0 && sh > 0 && dw > 0 && dh > 0) {
        uint32_t *px = calloc((size_t)sw * (size_t)sh, sizeof(*px));     /* (outside the picture: clear) */
        for (int y = 0; px && y < sh; y++)
            for (int x = 0; x < sw; x++)
                if (sx + x >= 0 && sy + y >= 0 && sx + x < s->w && sy + y < s->h) {
                    uint32_t v = s->px[(size_t)(sy + y) * (size_t)s->w + (size_t)(sx + x)];
                    px[(size_t)y * (size_t)sw + (size_t)x] = v >> 24 >= 128 ? 0xFF000000u | v : 0;
                }
        if (px)
            step_image(cv, dx, dy, dw, dh, px, sw, sh, cv->copymode);
        return;
    }
    if (!cv || !s || !s->px || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0 || !target(cv, &g))
        return;
    uint32_t *src = malloc(sizeof(uint32_t) * (size_t)s->w * (size_t)s->h);     /* (it may be this canvas) */
    memcpy(src, s->px, sizeof(uint32_t) * (size_t)s->w * (size_t)s->h);
    uint32_t table = (cv->copymode >> 16) & 0xFF, brush = rgb(cv->brushcolor);
    for (int y = 0; y < dh; y++)
        for (int x = 0; x < dw; x++) {
            int fx = sx + (int)((long long)x * sw / dw), fy = sy + (int)((long long)y * sh / dh);
            uint32_t *p = at(&g, dx + x, dy + y);
            if (!p || fx < 0 || fy < 0 || fx >= s->w || fy >= s->h)
                continue;
            uint32_t v = src[(size_t)fy * s->w + fx];
            if (table == 0xCC) {
                if ((v >> 24) >= 128)
                    *p = 0xFF000000u | (v & 0xFFFFFF);
                continue;
            }
            uint32_t d = (*p >> 24) < 128 ? g.under : (*p & 0xFFFFFF);
            *p = 0xFF000000u | rop(table, brush, v & 0xFFFFFF, d);
        }
    free(src);
    changed(cv);
}

void ax_cv_draw(AxCanvas *cv, int x, int y, const AxCanvas *src)
{
    if (src)
        blit(cv, x, y, src->w, src->h, src, 0, 0, src->w, src->h);
}

void ax_cv_stretch_draw(AxCanvas *cv, int x1, int y1, int x2, int y2, const AxCanvas *src)
{
    if (src)
        blit(cv, x1, y1, x2 - x1, y2 - y1, src, 0, 0, src->w, src->h);
}

void ax_cv_copy_rect(AxCanvas *cv, int dx1, int dy1, int dx2, int dy2, const AxCanvas *src, int sx1, int sy1, int sx2,
                     int sy2)
{
    blit(cv, dx1, dy1, dx2 - dx1, dy2 - dy1, src, sx1, sy1, sx2 - sx1, sy2 - sy1);
}

void ax_cv_image(AxCanvas *cv, int x1, int y1, int x2, int y2, const uint32_t *argb, int w, int h)
{
    Target g;
    int dw = x2 - x1, dh = y2 - y1;
    if (cv && cv->page && argb && w > 0 && h > 0 && dw > 0 && dh > 0) {
        uint32_t *px = malloc(sizeof(*px) * (size_t)w * (size_t)h);
        if (px) {
            memcpy(px, argb, sizeof(*px) * (size_t)w * (size_t)h);
            step_image(cv, x1, y1, dw, dh, px, w, h, AX_CMSRCCOPY);
        }
        return;
    }
    if (!cv || !argb || w <= 0 || h <= 0 || dw <= 0 || dh <= 0 || !target(cv, &g))
        return;
    for (int y = 0; y < dh; y++) {
        const uint32_t *row = argb + (size_t)((long long)y * h / dh) * w;
        for (int x = 0; x < dw; x++) {
            uint32_t *p = at(&g, x1 + x, y1 + y);
            if (p)
                blend(p, row[(long long)x * w / dw]);
        }
    }
    changed(cv);
}

void ax_cv_fill_alpha(AxCanvas *cv, int x1, int y1, int x2, int y2, uint32_t argb)
{
    Target g;
    if (cv && cv->page) {
        ax_cv_image(cv, x1, y1, x2, y2, &argb, 1, 1);
        return;
    }
    if (!cv || !target(cv, &g))
        return;
    for (int y = y1; y < y2; y++)
        for (int x = x1; x < x2; x++) {
            uint32_t *p = at(&g, x, y);
            if (p)
                blend(p, argb);
        }
    changed(cv);
}

void ax_cv_gradient(AxCanvas *cv, int x1, int y1, int x2, int y2, uint32_t from, uint32_t to, int vertical)
{
    Target g;
    if (!cv || x2 <= x1 || y2 <= y1 || (!target(cv, &g) && !cv->page))
        return;
    uint32_t a = rgb(from), b = rgb(to), band[256];
    int n = vertical ? y2 - y1 : x2 - x1;
    if (cv->page && n > 256)                /* (as many steps as a colour has) */
        n = 256;
    for (int i = 0; i < n; i++) {
        double t = n > 1 ? (double)i / (n - 1) : 0;
        uint32_t c = (uint32_t)(((a >> 16) & 255) + (((int)((b >> 16) & 255) - (int)((a >> 16) & 255)) * t)) << 16 |
                     (uint32_t)(((a >> 8) & 255) + (((int)((b >> 8) & 255) - (int)((a >> 8) & 255)) * t)) << 8 |
                     (uint32_t)((a & 255) + (((int)(b & 255) - (int)(a & 255)) * t));
        if (cv->page) {
            band[i] = 0xFF000000u | c;
            continue;
        }
        for (int j = vertical ? x1 : y1; j < (vertical ? x2 : y2); j++) {
            uint32_t *p = vertical ? at(&g, j, y1 + i) : at(&g, x1 + i, j);
            if (p)
                *p = 0xFF000000u | c;
        }
    }
    if (cv->page) {
        ax_cv_image(cv, x1, y1, x2, y2, band, vertical ? 1 : n, vertical ? n : 1);
        return;
    }
    changed(cv);
}

uint32_t ax_cv_pixel(const AxCanvas *cv, int x, int y)
{
    if (!cv || cv->live || !cv->px || x < 0 || y < 0 || x >= cv->w || y >= cv->h)
        return AX_CLNONE;
    return cv->px[(size_t)y * cv->w + x] & 0xFFFFFF;
}

void ax_cv_set_pixel(AxCanvas *cv, int x, int y, uint32_t color)
{
    Target g;
    if (cv && cv->page)
        step_fill(cv, x, y, x + 1, y + 1, color);
    if (!cv || !target(cv, &g))
        return;
    uint32_t *p = at(&g, x, y);         /* (Pixels[]: as it is) */
    if (p)
        *p = 0xFF000000u | rgb(color);
    changed(cv);
}

int ax_cv_load(AxCanvas *cv, const char *path)
{
    int w, h;
    uint32_t *px = cv && !cv->page && path ? ax_load_argb(path, &w, &h) : NULL;
    if (!px)
        return 0;
    free(cv->px);
    cv->px = px, cv->w = w, cv->h = h;
    changed(cv);
    return 1;
}

int ax_cv_load_memory(AxCanvas *cv, const void *data, int size)
{
    int w, h;
    uint32_t *px = cv && !cv->page ? ax_decode_picture(data, size, &w, &h) : NULL;
    if (!px)
        return 0;
    free(cv->px);
    cv->px = px, cv->w = w, cv->h = h;
    changed(cv);
    return 1;
}

void ax_cv_assign(AxCanvas *cv, const AxCanvas *src)
{
    if (!cv || cv == src || cv->page)
        return;
    free(cv->px);
    cv->px = NULL, cv->w = cv->h = 0;
    if (src && src->px) {
        cv->px = malloc(sizeof(uint32_t) * (size_t)src->w * (size_t)src->h);
        memcpy(cv->px, src->px, sizeof(uint32_t) * (size_t)src->w * (size_t)src->h);
        cv->w = src->w, cv->h = src->h;
    }
    changed(cv);
}

uint32_t *ax_cv_pixels(AxCanvas *cv, int *w, int *h)
{
    if (!cv) {
        *w = *h = 0;
        return NULL;
    }
    if (cv->live) {
        *w = cv->lw, *h = cv->lh;
        return cv->live;
    }
    *w = cv->w, *h = cv->h;
    return cv->px;
}

void ax_cv_changed(AxCanvas *cv)
{
    if (cv)
        changed(cv);
}

/* ---- saving: PNG (stored, not compressed) or BMP, by the name's extension ----------------------------------- */

static uint32_t crc32_of(const unsigned char *b, size_t n, uint32_t crc)
{
    static uint32_t table[256];
    if (table[1] == 0)
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t v = i;
            for (int k = 0; k < 8; k++)
                v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            table[i] = v;
        }
    crc = ~crc;
    for (size_t i = 0; i < n; i++)
        crc = table[(crc ^ b[i]) & 255] ^ (crc >> 8);
    return ~crc;
}

static void be32(FILE *f, uint32_t v)
{
    unsigned char b[4] = { (unsigned char)(v >> 24), (unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v };
    fwrite(b, 1, 4, f);
}

static void chunk(FILE *f, const char *type, const unsigned char *data, size_t n)
{
    be32(f, (uint32_t)n);
    fwrite(type, 1, 4, f);
    if (n)
        fwrite(data, 1, n, f);
    be32(f, crc32_of(data, n, crc32_of((const unsigned char *)type, 4, 0)));
}

static int save_png(const AxCanvas *c, FILE *f)
{
    size_t row = (size_t)c->w * 4 + 1, raw = row * (size_t)c->h, blocks = (raw + 65534) / 65535;
    unsigned char *z = malloc(2 + raw + blocks * 5 + 9), *o = z, *r = malloc(raw ? raw : 1);
    for (int y = 0; y < c->h; y++) {
        unsigned char *p = r + row * y;
        *p++ = 0;
        for (int x = 0; x < c->w; x++) {
            uint32_t v = c->px[(size_t)y * c->w + x];
            *p++ = (unsigned char)(v >> 16), *p++ = (unsigned char)(v >> 8), *p++ = (unsigned char)v,
            *p++ = (unsigned char)(v >> 24);
        }
    }
    *o++ = 0x78, *o++ = 0x01;
    uint32_t s1 = 1, s2 = 0;
    for (size_t at = 0;;) {
        size_t n = raw - at > 65535 ? 65535 : raw - at;
        *o++ = at + n >= raw ? 1 : 0;
        *o++ = (unsigned char)n, *o++ = (unsigned char)(n >> 8), *o++ = (unsigned char)~n, *o++ = (unsigned char)(~n >> 8);
        memcpy(o, r + at, n), o += n;
        for (size_t i = 0; i < n; i++)
            s1 = (s1 + r[at + i]) % 65521, s2 = (s2 + s1) % 65521;
        at += n;
        if (at >= raw)
            break;
    }
    uint32_t adler = s2 << 16 | s1;
    *o++ = (unsigned char)(adler >> 24), *o++ = (unsigned char)(adler >> 16), *o++ = (unsigned char)(adler >> 8),
    *o++ = (unsigned char)adler;
    static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    unsigned char ihdr[13] = { (unsigned char)(c->w >> 24), (unsigned char)(c->w >> 16), (unsigned char)(c->w >> 8),
                               (unsigned char)c->w, (unsigned char)(c->h >> 24), (unsigned char)(c->h >> 16),
                               (unsigned char)(c->h >> 8), (unsigned char)c->h, 8, 6, 0, 0, 0 };
    fwrite(sig, 1, 8, f);
    chunk(f, "IHDR", ihdr, 13);
    chunk(f, "IDAT", z, (size_t)(o - z));
    chunk(f, "IEND", NULL, 0);
    free(z), free(r);
    return 1;
}

static int save_bmp(const AxCanvas *c, FILE *f)
{
    uint32_t img = (uint32_t)c->w * (uint32_t)c->h * 4, size = 54 + img;
    unsigned char h[54] = { 'B', 'M' };
    h[2] = (unsigned char)size, h[3] = (unsigned char)(size >> 8), h[4] = (unsigned char)(size >> 16),
    h[5] = (unsigned char)(size >> 24);
    h[10] = 54, h[14] = 40;
    h[18] = (unsigned char)c->w, h[19] = (unsigned char)(c->w >> 8), h[20] = (unsigned char)(c->w >> 16),
    h[21] = (unsigned char)(c->w >> 24);
    h[22] = (unsigned char)c->h, h[23] = (unsigned char)(c->h >> 8), h[24] = (unsigned char)(c->h >> 16),
    h[25] = (unsigned char)(c->h >> 24);
    h[26] = 1, h[28] = 32;
    fwrite(h, 1, 54, f);
    for (int y = c->h - 1; y >= 0; y--)
        for (int x = 0; x < c->w; x++) {
            uint32_t v = c->px[(size_t)y * c->w + x];
            unsigned char b[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16),
                                   (unsigned char)(v >> 24) };
            fwrite(b, 1, 4, f);
        }
    return 1;
}

#ifdef _WIN32                               /* (windows.h's POINT, RGB ... are not wanted here) */
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned cp, unsigned long flags, const char *s, int n, wchar_t *w, int room);
#endif

int ax_cv_save(const AxCanvas *cv, const char *path)
{
    const char *dot = path ? strrchr(path, '.') : NULL;
    if (!cv || !cv->px || !path)
        return 0;
#ifdef _WIN32
    wchar_t wide[1024];                     /* (the path is UTF-8) */
    FILE *f = MultiByteToWideChar(65001, 0, path, -1, wide, 1024) ? _wfopen(wide, L"wb") : NULL;
#else
    FILE *f = fopen(path, "wb");
#endif
    if (!f)
        return 0;
    int ok = dot && (dot[1] == 'b' || dot[1] == 'B') ? save_bmp(cv, f) : save_png(cv, f);
    return fclose(f) == 0 && ok;
}

/* ---- paints ------------------------------------------------------------------------------------------------ */

/* a paint of w x h at ox, oy: its picture back (AX_CLNONE: clear), the canvas's own picture over it */
static void paint_begin(AxCanvas *cv, int ox, int oy, int w, int h, uint32_t back)
{
    free(cv->live);
    cv->live = w > 0 && h > 0 ? malloc(sizeof(uint32_t) * (size_t)w * (size_t)h) : NULL;
    cv->lw = w, cv->lh = h, cv->ox = ox, cv->oy = oy;
    uint32_t b = back == AX_CLNONE ? 0 : 0xFF000000u | rgb(back);
    for (int y = 0; cv->live && y < h; y++)
        for (int x = 0; x < w; x++) {
            int sx = ox + x, sy = oy + y;
            uint32_t v = cv->px && sx < cv->w && sy < cv->h ? cv->px[(size_t)sy * cv->w + sx] : 0;
            cv->live[(size_t)y * w + x] = (v >> 24) >= 128 ? (0xFF000000u | v) : b;
        }
}

void ax_cv_paint_begin(AxCanvas *cv, int w, int h, uint32_t back)
{
    if (!cv)
        return;
    if (w != cv->w || h != cv->h) {         /* (a control's picture: its size) */
        void (*fn)(void *) = cv->changed;
        cv->changed = NULL;
        ax_cv_set_size(cv, w, h);
        cv->changed = fn;
    }
    cv->back = back;
    paint_begin(cv, 0, 0, w, h, back);
}

uint32_t *ax_cv_paint_end(AxCanvas *cv, int *w, int *h)
{
    if (!cv) {
        *w = *h = 0;
        return NULL;
    }
    uint32_t *p = cv->live;
    *w = cv->lw, *h = cv->lh;
    cv->live = NULL;
    cv->ox = cv->oy = 0;
    if (cv->orphan)                         /* (its control went during the paint: the canvas goes now) */
        ax_cv_free(cv);
    return p;
}

/* a control freed: its canvas, or, while it paints (its OnPaint freed it), as the paint ends */
void ax_cv_release(AxCanvas *cv)
{
    if (cv && cv->live)
        cv->orphan = 1;
    else
        ax_cv_free(cv);
}

/* a control's paint of part of it (a cell: x, y, w x h in its coordinates); the canvas's own picture not under it */
void ax_cv_paint_part(AxCanvas *cv, int x, int y, int w, int h, uint32_t back)
{
    if (!cv)
        return;
    cv->back = back;
    uint32_t *keep = cv->px;
    cv->px = NULL;
    paint_begin(cv, x, y, w, h, back);
    cv->px = keep;
}

/* ---- a control's Canvas -------------------------------------------------------------------------------------- */

static void image_changed(void *data)
{
    AxControl *c = data;
    int w, h;
    uint32_t *px = ax_cv_pixels(c->canvas, &w, &h);
    if (px)
        ax_set_picture_rgba(c, px, w, h);
}

AxCanvas *ax_canvas(AxControl *c)
{
    if (!c)
        return NULL;
    if (!c->canvas) {
        c->canvas = ax_cv_new(0, 0);
        if (c->kind == AX_IMAGE) {          /* an image's: its picture, kept, shown as it changes */
            int w, h;
            const uint32_t *px = ax_picture_pixels(c, &w, &h);
            if (px) {
                ax_cv_set_size(c->canvas, w, h);
                memcpy(c->canvas->px, px, sizeof(uint32_t) * (size_t)w * (size_t)h);
            }
            ax_cv_on_change(c->canvas, image_changed, c);
        }
        else
            ax_cv_control(c->canvas, AX_CLNONE);
    }
    return c->canvas;
}

/* ---- the paint box's first calls (A3e: by the control, a colour each) ------------------------------------------ */

static AxCanvas *painting(AxControl *c)
{
    return c && c->canvas && c->canvas->live ? c->canvas : NULL;
}

void ax_canvas_fill_rect(AxControl *c, int x, int y, int w, int h, uint32_t color)
{
    AxCanvas *cv = painting(c);
    if (!cv || w <= 0 || h <= 0)
        return;
    uint32_t bc = cv->brushcolor;
    cv->brushcolor = color;
    ax_cv_fill_rect(cv, x, y, x + w, y + h);
    cv->brushcolor = bc;
}

void ax_canvas_frame_rect(AxControl *c, int x, int y, int w, int h, uint32_t color)
{
    AxCanvas *cv = painting(c);
    if (!cv || w <= 0 || h <= 0)
        return;
    uint32_t bc = cv->brushcolor;
    cv->brushcolor = color;
    ax_cv_frame_rect(cv, x, y, x + w, y + h);
    cv->brushcolor = bc;
}

void ax_canvas_line(AxControl *c, int x0, int y0, int x1, int y1, uint32_t color)
{
    AxCanvas *cv = painting(c);
    Target g;
    if (!cv)
        return;
    uint32_t pc = cv->pencolor;
    int pw = cv->penwidth, ps = cv->penstyle, pm = cv->penmode;
    cv->pencolor = color, cv->penwidth = 1, cv->penstyle = AX_PSSOLID, cv->penmode = AX_PMCOPY;
    if (target(cv, &g))
        line(&g, x0, y0, x1, y1, 1);        /* (the VDI's: both ends in) */
    cv->pencolor = pc, cv->penwidth = pw, cv->penstyle = ps, cv->penmode = pm;
}

void ax_canvas_dotted_rect(AxControl *c, int x, int y, int w, int h)
{
    AxCanvas *cv = painting(c);
    if (cv && w > 0 && h > 0)
        ax_cv_focus_rect(cv, x, y, x + w, y + h);
}

void ax_canvas_text_out(AxControl *c, int x, int y, const char *s, uint32_t color)
{
    AxCanvas *cv = painting(c);
    Target g;
    if (!cv || !s || !*s || !target(cv, &g))
        return;
    char name[64];
    double size = cv->fontsize;
    int style = cv->fontstyle;
    uint32_t fc = cv->fontcolor;
    snprintf(name, sizeof(name), "%s", cv->fontname);
    cv->fontname[0] = '\0', cv->fontsize = 0, cv->fontstyle = 0, cv->fontcolor = color;
    text_line(cv, &g, x, y, s, 0);
    snprintf(cv->fontname, sizeof(cv->fontname), "%s", name);
    cv->fontsize = size, cv->fontstyle = style, cv->fontcolor = fc;
}

static AxCanvas g_system;                   /* the system's font: measures */

int ax_canvas_text_width(const char *s)
{
    return ax_cv_text_width(&g_system, s ? s : "");
}

int ax_canvas_text_height(void)
{
    return ax_cv_text_height(&g_system, "");
}

void ax_canvas_image(AxControl *c, int x, int y, const uint32_t *argb, int w, int h)
{
    AxCanvas *cv = painting(c);
    if (cv)
        ax_cv_image(cv, x, y, x + w, y + h, argb, w, h);
}

/* ---- a WordWrap label (A6b): its text in lines at its width, in its font, on its ground ------------------------ */

static int label_format(const AxControl *c)
{
    return AX_TFWORDBREAK | (c->alignment == AX_TACENTER ? AX_TFCENTER : c->alignment == AX_TARIGHTJUSTIFY ? AX_TFRIGHT : 0);
}

static void label_font(AxCanvas *cv, const AxControl *c)
{
    const char *fam;
    short pts, sty;
    ax_font_spec(c, &fam, &pts, &sty);
    uint32_t ink = !ax_effectively_enabled(c) ? AX_CLGRAYTEXT
                 : ax_font_color(c) != AX_CLNONE ? ax_font_color(c) : AX_CLWINDOWTEXT;
    ax_cv_font(cv, fam, pts, sty, ink);
    ax_cv_brush(cv, 0, AX_BSCLEAR);
}

int ax_label_wrap_height(AxControl *c)
{
    AxCanvas *cv = ax_canvas(c);
    char **lines;
    label_font(cv, c);
    int n = text_lines(cv, c->shown ? c->shown : "", c->width, label_format(c), &lines);
    for (int i = 0; i < n; i++)
        free(lines[i]);
    free(lines);
    return (n > 0 ? n : 1) * ax_cv_text_height(cv, "");
}

void ax_label_wrap_draw(AxControl *c, short x, short y)
{
    AxCanvas *cv = ax_canvas(c);
    if (c->width <= 0 || c->height <= 0)
        return;
    ax_cv_paint_begin(cv, c->width, c->height, c->own_back ? c->back_color : AX_CLNONE);
    label_font(cv, c);
    ax_cv_text_rect(cv, 0, 0, c->width, c->height, c->shown ? c->shown : "", label_format(c));
    int w, h;
    uint32_t *px = ax_cv_paint_end(cv, &w, &h);
    if (px) {
        ax_look_image(px, w, h, x, y, 0);
        free(px);
    }
}
