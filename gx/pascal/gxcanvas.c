/*
 * gx (AES Everywhere A5d): gxPascal's TCanvas (Graphics: TCanvas, TBitmap) -- NappBuilder's npcanvas.c's calls
 * (npc_*) and rules, drawn by plain C on a picture of 0xAARRGGBB pixels.
 *
 * A canvas draws on its picture (a bitmap's, an image's, a control's outside its paint), which keeps what it has,
 * or, while a paint lends it one (a paint box's or a picture box's OnPaint, a form's surface), on that paint's
 * picture: the control's background, its kept picture, then what OnPaint draws, put on the window as the paint
 * ends; not kept, as Delphi's.
 *
 * Delphi's (GDI's) way: coordinates are pixels, whole ones, no smoothing; a rectangle's right and bottom are outside
 * it; LineTo leaves its last pixel out; Pen draws outlines and lines (psClear none), Brush fills (bsClear none) and
 * is TextOut's background; colours are TColor's $00BBGGRR (the system's $FF0000nn as a light theme's). A new bitmap
 * is white; a control's picture is clear where nothing is drawn, its background under it.  Pen.Mode (GDI's binary
 * raster operations) acts on what lines and shapes draw, each pixel with the one under it; CopyMode (the ternary
 * ones) on Draw, StretchDraw and CopyRect.  Text is the system's (gxtext_*.c).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <gxrt/gxrt.h>
#include "gxpgui.h"

/* the system's text (gxtext_win.c ...): its size, and its coverage (0..255 a pixel, w x h) of the text drawn */
int gx_text_extent(const char *font, double points, int style, const char *text, int *w, int *h);
unsigned char *gx_text_render(const char *font, double points, int style, const char *text, int *w, int *h);

typedef struct
{
    int32_t pencolor, penwidth, penstyle;   /* TPenStyle: 0 solid, 1 dash, 2 dot, 3 dash dot, 4 dash dot dot, 5 clear */
    int32_t brushcolor, brushstyle;         /* 0 solid, 1 clear */
    char fontname[64];
    double fontsize;
    int32_t fontstyle, fontcolor;           /* bits: 1 bold, 2 italic, 4 underline, 8 strike out */
    int32_t penmode;                        /* TPenMode: 4 pmCopy, 14 pmXor ... */
    uint32_t copymode;                      /* TCopyMode: GDI's ROP3, $00CC0020 cmSrcCopy ... */
} i_State;

typedef struct
{
    i_State st;
    uint32_t *px;                           /* its picture, w x h; NULL none */
    int w, h;
    int control;                            /* a control's: clear where nothing is drawn, back under it */
    int32_t back;
    uint32_t *live;                         /* a paint's picture while it lasts (w x h) */
    void (*changed)(void *data);
    void *data;
} i_Canvas;

/* ---- colours ------------------------------------------------------------------------------------------------- */

/* a TColor as 0xRRGGBB (Delphi's system colours as a light theme's) */
static uint32_t i_rgb(int32_t c)
{
    if ((c & 0xFF000000) == (int32_t)0xFF000000 || (c & 0xFF000000) == (int32_t)0x80000000)
    {
        switch (c & 0xFF)
        {
        case 5: return 0xFFFFFF;            /* clWindow */
        case 8: case 18: return 0x000000;   /* clWindowText, clBtnText */
        case 13: return 0x0078D7;           /* clHighlight */
        case 14: return 0xFFFFFF;           /* clHighlightText */
        case 16: return 0xA0A0A0;           /* clBtnShadow */
        case 17: return 0x6D6D6D;           /* clGrayText */
        default: return 0xF0F0F0;           /* clBtnFace ... */
        }
    }
    return (uint32_t)((c & 0xFF) << 16 | (c & 0xFF00) | ((c >> 16) & 0xFF));
}

static int32_t i_tcolor(uint32_t rgb)
{
    return (int32_t)(((rgb >> 16) & 0xFF) | (rgb & 0xFF00) | ((rgb & 0xFF) << 16));
}

/* a truth table's result, bit by bit: the table's bit (p << 2 | s << 1 | d) of each bit's p, s, d */
static uint32_t i_rop(uint32_t table, uint32_t p, uint32_t s, uint32_t d)
{
    uint32_t r = 0;
    for (uint32_t k = 0; k < 8; ++k)
        if (table & (1u << k))
            r |= ((k & 4) ? p : ~p) & ((k & 2) ? s : ~s) & ((k & 1) ? d : ~d);
    return r & 0x00FFFFFFu;
}

/* TPenMode as GDI's R2_ code's table over (pen, picture), widened to (p, s, d) with s the pen */
static uint32_t i_pen_table(int32_t mode)
{
    static const uint8_t r2[] = {1, 16, 11, 6, 13, 4, 14, 5, 12, 3, 15, 2, 9, 8, 7, 10};
    uint32_t t = mode >= 0 && mode < 16 ? (uint32_t)(r2[mode] - 1) : 12, table = 0;
    for (uint32_t k = 0; k < 8; ++k)
    {
        uint32_t i = ((k & 2) ? 2u : 0) | (k & 1);
        if (t & (1u << i))
            table |= 1u << k;
    }
    return table;
}

/* ---- the picture drawn on ------------------------------------------------------------------------------------ */

typedef struct
{
    i_Canvas *c;
    uint32_t *t;                            /* the pixels drawn on */
    int w, h;
    uint32_t table, brush, under;           /* a raster operation's (Pen.Mode); its brush, what a clear pixel is */
    int plain;                              /* pmCopy */
} i_Target;

static int i_target(i_Canvas *c, i_Target *g)
{
    g->c = c;
    g->t = c->live != NULL ? c->live : c->px;
    g->w = c->w, g->h = c->h;
    g->plain = c->st.penmode == 4;
    g->table = i_pen_table(c->st.penmode);
    g->brush = i_rgb(c->st.brushcolor);
    g->under = i_rgb(c->back);
    return g->t != NULL && g->w > 0 && g->h > 0;
}

static void i_put(const i_Target *g, int x, int y, uint32_t rgb)
{
    if (x < 0 || y < 0 || x >= g->w || y >= g->h)
        return;
    uint32_t *p = &g->t[(size_t)y * (size_t)g->w + (size_t)x];
    if (g->plain)
        *p = 0xFF000000u | rgb;
    else
    {
        uint32_t d = (*p >> 24) < 128 ? g->under : (*p & 0xFFFFFF);
        *p = 0xFF000000u | i_rop(g->table, g->brush, rgb, d);
    }
}

static void i_span(const i_Target *g, int x1, int x2, int y, uint32_t rgb)   /* x1 .. x2, both in */
{
    if (y < 0 || y >= g->h)
        return;
    if (x1 < 0)
        x1 = 0;
    if (x2 >= g->w)
        x2 = g->w - 1;
    for (int x = x1; x <= x2; x++)
        i_put(g, x, y, rgb);
}

static void i_changed(i_Canvas *c)
{
    if (c->live == NULL && c->changed != NULL)
        c->changed(c->data);
}

/* ---- lines --------------------------------------------------------------------------------------------------- */

/* a pen's dot at x, y (its width a square) */
static void i_dot(const i_Target *g, int x, int y, int width, uint32_t rgb)
{
    if (width <= 1)
    {
        i_put(g, x, y, rgb);
        return;
    }
    int a = -(width / 2), b = a + width - 1;
    for (int yy = y + a; yy <= y + b; yy++)
        i_span(g, x + a, x + b, yy, rgb);
}

/* x1, y1 to x2, y2, the last pixel left out (last: in); the pen's style a pattern along it */
static void i_line(const i_Target *g, int x1, int y1, int x2, int y2, int last)
{
    const i_State *st = &g->c->st;
    static const char *dashes[] = {"1", "111111000", "100", "1111110001000", "1111110001000100"};
    if (st->penstyle == 5)
        return;
    const char *pat = dashes[st->penstyle >= 0 && st->penstyle <= 4 ? st->penstyle : 0];
    size_t np = strlen(pat), k = 0;
    uint32_t rgb = i_rgb(st->pencolor);
    int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1, dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1, e = dx + dy;
    for (;;)
    {
        if (x1 == x2 && y1 == y2 && !last)
            break;
        if (pat[k++ % np] == '1')
            i_dot(g, x1, y1, st->penwidth, rgb);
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
static void i_fill_poly(const i_Target *g, const double *x, const double *y, int n, uint32_t rgb)
{
    if (n < 3)
        return;
    double top = y[0], bottom = y[0];
    for (int i = 1; i < n; i++)
        top = y[i] < top ? y[i] : top, bottom = y[i] > bottom ? y[i] : bottom;
    double *xs = malloc(sizeof(double) * (size_t)n);
    for (int row = (int)floor(top); row <= (int)ceil(bottom); row++)
    {
        double cy = row + .5;
        int m = 0;
        for (int i = 0, j = n - 1; i < n; j = i++)
            if ((y[i] <= cy && y[j] > cy) || (y[j] <= cy && y[i] > cy))
                xs[m++] = x[i] + (cy - y[i]) * (x[j] - x[i]) / (y[j] - y[i]);
        for (int a = 1; a < m; a++)             /* (sorted) */
            for (int b = a; b > 0 && xs[b - 1] > xs[b]; b--)
            {
                double t = xs[b];
                xs[b] = xs[b - 1], xs[b - 1] = t;
            }
        for (int k = 0; k + 1 < m; k += 2)
        {
            int from = (int)ceil(xs[k] - .5), to = (int)ceil(xs[k + 1] - .5) - 1;
            if (to >= from)
                i_span(g, from, to, row, rgb);
        }
    }
    free(xs);
}

/* an ellipse's or a rounded rectangle's outline as points (n of them), in the box x1, y1 .. x2, y2 (outside) */
static int i_round_points(double x1, double y1, double x2, double y2, double rx, double ry, double *px, double *py, int max)
{
    int n = 0, per = (max - 4) / 4;
    double cx[4] = {x2 - rx, x1 + rx, x1 + rx, x2 - rx}, cy[4] = {y1 + ry, y1 + ry, y2 - ry, y2 - ry};
    for (int q = 0; q < 4; q++)
        for (int i = 0; i <= per && n < max; i++)
        {
            double t = (q + (double)i / per) * 3.14159265358979 / 2;
            px[n] = cx[q] + rx * cos(t), py[n] = cy[q] - ry * sin(t), n++;
        }
    return n;
}

static void i_outline(const i_Target *g, const double *x, const double *y, int n, int closed)
{
    for (int i = 0; i + 1 < n; i++)
        i_line(g, (int)floor(x[i]), (int)floor(y[i]), (int)floor(x[i + 1]), (int)floor(y[i + 1]), 0);
    if (closed && n > 1)
        i_line(g, (int)floor(x[n - 1]), (int)floor(y[n - 1]), (int)floor(x[0]), (int)floor(y[0]), 0);
}

/* ---- the canvas's calls (npc_*: Graphics' TCanvas and TBitmap) ---------------------------------------------- */

void *npc_new(void)
{
    i_Canvas *c = calloc(1, sizeof(i_Canvas));
    c->st.penwidth = 1;
    c->st.brushcolor = 0xFFFFFF;
    c->st.fontsize = 9;
    c->st.penmode = 4;
    c->st.copymode = 0x00CC0020u;
    c->back = 0xFFFFFF;
    return c;
}

void npc_free(void *canvas)
{
    i_Canvas *c = canvas;
    if (c == NULL)
        return;
    free(c->px);
    free(c->live);
    free(c);
}

void npc_changed(void *canvas, void (*fn)(void *data), void *data)
{
    i_Canvas *c = canvas;
    c->changed = fn, c->data = data;
}

void npc_state(void *canvas, int32_t pencolor, int32_t penwidth, int32_t penstyle, int32_t brushcolor, int32_t brushstyle, GxStr fontname, double fontsize, int32_t fontstyle, int32_t fontcolor)
{
    i_Canvas *c = canvas;
    const char *name = gx_cstr(fontname);
    c->st.pencolor = pencolor, c->st.penwidth = penwidth, c->st.penstyle = penstyle;
    c->st.brushcolor = brushcolor, c->st.brushstyle = brushstyle;
    snprintf(c->st.fontname, sizeof(c->st.fontname), "%s", name != NULL ? name : "");
    c->st.fontsize = fontsize, c->st.fontstyle = fontstyle, c->st.fontcolor = fontcolor;
}

void npc_modes(void *canvas, int32_t penmode, int32_t copymode)
{
    i_Canvas *c = canvas;
    c->st.penmode = penmode, c->st.copymode = (uint32_t)copymode;
}

/* a control's canvas (clear where nothing is drawn), its background colour under it */
void npc_back(void *canvas, int32_t color, int32_t control)
{
    i_Canvas *c = canvas;
    c->back = color, c->control = control != 0;
}

/* its picture's size: what it has stays at the top left, the rest white (a control's: clear) */
void npc_size(void *canvas, int32_t width, int32_t height)
{
    i_Canvas *c = canvas;
    width = width < 0 ? 0 : width, height = height < 0 ? 0 : height;
    if (width == c->w && height == c->h)
        return;
    uint32_t *n = width > 0 && height > 0 ? malloc(sizeof(uint32_t) * (size_t)width * (size_t)height) : NULL;
    for (int y = 0; n != NULL && y < height; y++)
        for (int x = 0; x < width; x++)
            n[(size_t)y * width + x] = c->px != NULL && x < c->w && y < c->h ? c->px[(size_t)y * c->w + x] : c->control ? 0x00FFFFFFu : 0xFFFFFFFFu;
    free(c->px);
    c->px = n, c->w = width, c->h = height;
    i_changed(c);
}

int32_t npc_width(void *canvas) { return ((i_Canvas *)canvas)->w; }
int32_t npc_height(void *canvas) { return ((i_Canvas *)canvas)->h; }

void npc_line(void *canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    i_Target g;
    if (!i_target(canvas, &g))
        return;
    i_line(&g, x1, y1, x2, y2, 0);
    i_changed(canvas);
}

/* shape: 0 rectangle, 1 ellipse, 2 rounded rectangle (rx, ry its corners); fill: Brush's, frame: Pen's */
void npc_shape(void *canvas, int32_t shape, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t rx, int32_t ry, int32_t fill, int32_t frame)
{
    i_Canvas *c = canvas;
    i_Target g;
    if (!i_target(c, &g))
        return;
    if (x2 < x1)
    {
        int32_t t = x1;
        x1 = x2, x2 = t;
    }
    if (y2 < y1)
    {
        int32_t t = y1;
        y1 = y2, y2 = t;
    }
    int f = fill && c->st.brushstyle != 1, s = frame && c->st.penstyle != 5;
    uint32_t brush = i_rgb(c->st.brushcolor);
    if (shape == 0)
    {
        if (f)
            for (int y = y1; y < y2; y++)
                i_span(&g, x1, x2 - 1, y, brush);
        if (s)
        {
            i_line(&g, x1, y1, x2 - 1, y1, 1), i_line(&g, x1, y2 - 1, x2 - 1, y2 - 1, 1);
            i_line(&g, x1, y1, x1, y2 - 1, 1), i_line(&g, x2 - 1, y1, x2 - 1, y2 - 1, 1);
        }
    }
    else
    {
        double px[132], py[132];
        double rxx = shape == 1 ? (x2 - x1) / 2.0 : (rx > x2 - x1 ? x2 - x1 : rx) / 2.0;
        double ryy = shape == 1 ? (y2 - y1) / 2.0 : (ry > y2 - y1 ? y2 - y1 : ry) / 2.0;
        int n = i_round_points(x1, y1, x2, y2, rxx, ryy, px, py, 132);
        if (f)
            i_fill_poly(&g, px, py, n, brush);
        if (s)
        {
            for (int i = 0; i < n; i++)     /* (the outline on the pixels inside the box) */
                px[i] = px[i] > x2 - .5 ? x2 - .5 : px[i], py[i] = py[i] > y2 - .5 ? y2 - .5 : py[i];
            i_outline(&g, px, py, n, 1);
        }
    }
    i_changed(c);
}

/* a polygon (closed: Brush's inside, Pen's outline) or a polyline: x, y, x, y ... */
void npc_poly(void *canvas, const int32_t *xy, int32_t n, int32_t closed)
{
    i_Canvas *c = canvas;
    i_Target g;
    if (n <= 0 || !i_target(c, &g))
        return;
    double *x = malloc(sizeof(double) * (size_t)n), *y = malloc(sizeof(double) * (size_t)n);
    for (int i = 0; i < n; i++)
        x[i] = xy[2 * i] + .5, y[i] = xy[2 * i + 1] + .5;
    if (closed && c->st.brushstyle != 1)
    {
        double *fx = malloc(sizeof(double) * (size_t)n), *fy = malloc(sizeof(double) * (size_t)n);
        for (int i = 0; i < n; i++)
            fx[i] = xy[2 * i], fy[i] = xy[2 * i + 1];
        i_fill_poly(&g, fx, fy, n, i_rgb(c->st.brushcolor));
        free(fx), free(fy);
    }
    if (c->st.penstyle != 5)
        i_outline(&g, x, y, n, closed);
    free(x), free(y);
    i_changed(c);
}

/* Delphi's Arc, Pie, Chord (kind 0, 1, 2): the ellipse in x1..y2, from the line to x3, y3 counterclockwise to the
 * line to x4, y4 */
void npc_arc(void *canvas, int32_t kind, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t x3, int32_t y3, int32_t x4, int32_t y4)
{
    double cx = (x1 + x2) / 2.0, cy = (y1 + y2) / 2.0, rx = (x2 - x1) / 2.0, ry = (y2 - y1) / 2.0;
    if (rx <= 0 || ry <= 0)
        return;
    double a = atan2(cy - y3, x3 - cx), b = atan2(cy - y4, x4 - cx), sweep = b - a;
    while (sweep <= 0)
        sweep += 2 * 3.14159265358979;
    int32_t xy[2 * 52], n = 0;
    if (kind == 1)
        xy[2 * n] = (int32_t)cx, xy[2 * n + 1] = (int32_t)cy, n++;
    for (int i = 0; i <= 48; i++)
    {
        double t = a + sweep * i / 48;
        xy[2 * n] = (int32_t)floor(cx + rx * cos(t)), xy[2 * n + 1] = (int32_t)floor(cy - ry * sin(t)), n++;
    }
    if (kind == 0)
    {
        i_Canvas *c = canvas;
        int32_t style = c->st.brushstyle;
        c->st.brushstyle = 1;
        npc_poly(canvas, xy, n, 0);
        c->st.brushstyle = style;
    }
    else
        npc_poly(canvas, xy, n, 1);
}

void npc_text(void *canvas, int32_t x, int32_t y, GxStr text)
{
    i_Canvas *c = canvas;
    i_Target g;
    const char *t = gx_cstr(text);
    int w = 0, h = 0;
    if (t == NULL || *t == '\0' || !i_target(c, &g))
        return;
    unsigned char *cov = gx_text_render(c->st.fontname, c->st.fontsize, c->st.fontstyle, t, &w, &h);
    if (c->st.brushstyle != 1)              /* (Brush: the text's background) */
        for (int yy = 0; yy < h; yy++)
            i_span(&g, x, x + w - 1, y + yy, i_rgb(c->st.brushcolor));
    uint32_t fc = i_rgb(c->st.fontcolor);
    for (int yy = 0; cov != NULL && yy < h; yy++)
        for (int xx = 0; xx < w; xx++)
        {
            unsigned a = cov[(size_t)yy * w + xx];
            int px = x + xx, py = y + yy;
            if (a == 0 || px < 0 || py < 0 || px >= g.w || py >= g.h)
                continue;
            uint32_t *p = &g.t[(size_t)py * g.w + px], d = (*p >> 24) < 128 ? i_rgb(c->back) : *p;
            uint32_t r = (((fc >> 16) & 255) * a + ((d >> 16) & 255) * (255 - a)) / 255;
            uint32_t gg = (((fc >> 8) & 255) * a + ((d >> 8) & 255) * (255 - a)) / 255;
            uint32_t b = ((fc & 255) * a + (d & 255) * (255 - a)) / 255;
            *p = 0xFF000000u | r << 16 | gg << 8 | b;
        }
    free(cov);
    i_changed(c);
}

void npc_extent(void *canvas, GxStr text, int32_t *width, int32_t *height)
{
    i_Canvas *c = canvas;
    const char *t = gx_cstr(text);
    int w = 0, h = 0;
    gx_text_extent(c->st.fontname, c->st.fontsize, c->st.fontstyle, t != NULL && *t ? t : " ", &w, &h);
    *width = t != NULL && *t ? w : 0;
    *height = h;
}

/* another canvas's picture (part sx, sy, sw x sh) into dx, dy, dw x dh, stretched (the nearest pixel), by CopyMode */
static void i_blit(i_Canvas *c, int dx, int dy, int dw, int dh, i_Canvas *s, int sx, int sy, int sw, int sh)
{
    i_Target g;
    if (s == NULL || s->px == NULL || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0 || !i_target(c, &g))
        return;
    /* (the source may be this canvas: a copy of it) */
    uint32_t *src = malloc(sizeof(uint32_t) * (size_t)s->w * (size_t)s->h);
    memcpy(src, s->px, sizeof(uint32_t) * (size_t)s->w * (size_t)s->h);
    uint32_t table = (c->st.copymode >> 16) & 0xFF, brush = i_rgb(c->st.brushcolor), under = i_rgb(c->back);
    for (int y = 0; y < dh; y++)
        for (int x = 0; x < dw; x++)
        {
            int tx = dx + x, ty = dy + y, fx = sx + (int)((long long)x * sw / dw), fy = sy + (int)((long long)y * sh / dh);
            if (tx < 0 || ty < 0 || tx >= g.w || ty >= g.h || fx < 0 || fy < 0 || fx >= s->w || fy >= s->h)
                continue;
            uint32_t v = src[(size_t)fy * s->w + fx], *p = &g.t[(size_t)ty * g.w + tx];
            if (table == 0xCC)
            {
                if ((v >> 24) >= 128)
                    *p = 0xFF000000u | (v & 0xFFFFFF);
                continue;
            }
            uint32_t d = (*p >> 24) < 128 ? under : (*p & 0xFFFFFF);
            *p = 0xFF000000u | i_rop(table, brush, v & 0xFFFFFF, d);
        }
    free(src);
    i_changed(c);
}

void npc_draw(void *canvas, int32_t x, int32_t y, int32_t w, int32_t h, void *source)
{
    i_Canvas *s = source;
    if (s == NULL)
        return;
    i_blit(canvas, x, y, w > 0 ? w : s->w, h > 0 ? h : s->h, s, 0, 0, s->w, s->h);
}

void npc_copy(void *canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2, void *source, int32_t sx1, int32_t sy1, int32_t sx2, int32_t sy2)
{
    i_blit(canvas, dx1, dy1, dx2 - dx1, dy2 - dy1, source, sx1, sy1, sx2 - sx1, sy2 - sy1);
}

/* a pixel's colour ($00BBGGRR); -1 outside the picture (or while it draws a paint) */
int32_t npc_pixel(void *canvas, int32_t x, int32_t y)
{
    i_Canvas *c = canvas;
    if (c->live != NULL || c->px == NULL || x < 0 || y < 0 || x >= c->w || y >= c->h)
        return -1;
    return i_tcolor(c->px[(size_t)y * c->w + x] & 0xFFFFFF);
}

void npc_set_pixel(void *canvas, int32_t x, int32_t y, int32_t color)
{
    i_Target g;
    if (!i_target(canvas, &g))
        return;
    g.plain = 1;                            /* (Pixels[]: as it is) */
    i_put(&g, x, y, i_rgb(color));
    i_changed(canvas);
}

/* a picture file (PNG, JPEG, GIF, BMP): the canvas's picture, of its size; 0 when it cannot */
int32_t npc_load(void *canvas, GxStr path)
{
    i_Canvas *c = canvas;
    const char *p = gx_cstr(path);
    FILE *f = p != NULL ? fopen(p, "rb") : NULL;
    if (f == NULL)
        return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *b = malloc((size_t)(n > 0 ? n : 1));
    size_t got = fread(b, 1, (size_t)(n > 0 ? n : 0), f);
    fclose(f);
    int w, h;
    uint32_t *px = ax_decode_picture(b, (int)got, &w, &h);
    free(b);
    if (px == NULL)
        return 0;
    free(c->px);
    c->px = px, c->w = w, c->h = h;
    i_changed(c);
    return 1;
}

/* ---- saving: PNG (stored, not compressed) or BMP, by the name's extension ----------------------------------- */

static uint32_t i_crc(const unsigned char *b, size_t n, uint32_t crc)
{
    static uint32_t table[256];
    if (table[1] == 0)
        for (uint32_t i = 0; i < 256; i++)
        {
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

static void i_be32(FILE *f, uint32_t v)
{
    unsigned char b[4] = {(unsigned char)(v >> 24), (unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v};
    fwrite(b, 1, 4, f);
}

static void i_chunk(FILE *f, const char *type, const unsigned char *data, size_t n)
{
    i_be32(f, (uint32_t)n);
    fwrite(type, 1, 4, f);
    if (n)
        fwrite(data, 1, n, f);
    i_be32(f, i_crc(data, n, i_crc((const unsigned char *)type, 4, 0)));
}

static int i_save_png(const i_Canvas *c, FILE *f)
{
    size_t row = (size_t)c->w * 4 + 1, raw = row * (size_t)c->h, blocks = (raw + 65534) / 65535;
    unsigned char *z = malloc(2 + raw + blocks * 5 + 4), *o = z;
    unsigned char *r = malloc(raw);
    for (int y = 0; y < c->h; y++)
    {
        unsigned char *p = r + row * y;
        *p++ = 0;
        for (int x = 0; x < c->w; x++)
        {
            uint32_t v = c->px[(size_t)y * c->w + x];
            *p++ = (unsigned char)(v >> 16), *p++ = (unsigned char)(v >> 8), *p++ = (unsigned char)v, *p++ = (unsigned char)(v >> 24);
        }
    }
    *o++ = 0x78, *o++ = 0x01;
    uint32_t s1 = 1, s2 = 0;
    for (size_t at = 0; at < raw || at == 0;)
    {
        size_t n = raw - at > 65535 ? 65535 : raw - at;
        *o++ = at + n >= raw ? 1 : 0;
        *o++ = (unsigned char)n, *o++ = (unsigned char)(n >> 8), *o++ = (unsigned char)~n, *o++ = (unsigned char)(~n >> 8);
        memcpy(o, r + at, n), o += n;
        for (size_t i = 0; i < n; i++)
            s1 = (s1 + r[at + i]) % 65521, s2 = (s2 + s1) % 65521;
        at += n;
        if (raw == 0)
            break;
    }
    uint32_t adler = s2 << 16 | s1;
    *o++ = (unsigned char)(adler >> 24), *o++ = (unsigned char)(adler >> 16), *o++ = (unsigned char)(adler >> 8), *o++ = (unsigned char)adler;
    static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    unsigned char ihdr[13] = {(unsigned char)(c->w >> 24), (unsigned char)(c->w >> 16), (unsigned char)(c->w >> 8), (unsigned char)c->w,
                              (unsigned char)(c->h >> 24), (unsigned char)(c->h >> 16), (unsigned char)(c->h >> 8), (unsigned char)c->h, 8, 6, 0, 0, 0};
    fwrite(sig, 1, 8, f);
    i_chunk(f, "IHDR", ihdr, 13);
    i_chunk(f, "IDAT", z, (size_t)(o - z));
    i_chunk(f, "IEND", NULL, 0);
    free(z), free(r);
    return 1;
}

static int i_save_bmp(const i_Canvas *c, FILE *f)
{
    uint32_t img = (uint32_t)c->w * (uint32_t)c->h * 4, size = 54 + img;
    unsigned char h[54] = {'B', 'M'};
    h[2] = (unsigned char)size, h[3] = (unsigned char)(size >> 8), h[4] = (unsigned char)(size >> 16), h[5] = (unsigned char)(size >> 24);
    h[10] = 54, h[14] = 40;
    h[18] = (unsigned char)c->w, h[19] = (unsigned char)(c->w >> 8), h[20] = (unsigned char)(c->w >> 16), h[21] = (unsigned char)(c->w >> 24);
    h[22] = (unsigned char)c->h, h[23] = (unsigned char)(c->h >> 8), h[24] = (unsigned char)(c->h >> 16), h[25] = (unsigned char)(c->h >> 24);
    h[26] = 1, h[28] = 32;
    fwrite(h, 1, 54, f);
    for (int y = c->h - 1; y >= 0; y--)
        for (int x = 0; x < c->w; x++)
        {
            uint32_t v = c->px[(size_t)y * c->w + x];
            unsigned char b[4] = {(unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16), (unsigned char)(v >> 24)};
            fwrite(b, 1, 4, f);
        }
    return 1;
}

int32_t npc_save(void *canvas, GxStr path)
{
    i_Canvas *c = canvas;
    const char *p = gx_cstr(path), *dot = p != NULL ? strrchr(p, '.') : NULL;
    if (c->px == NULL || p == NULL)
        return 0;
    FILE *f = fopen(p, "wb");
    if (f == NULL)
        return 0;
    int bmp = dot != NULL && (dot[1] == 'b' || dot[1] == 'B');
    int ok = bmp ? i_save_bmp(c, f) : i_save_png(c, f);
    fclose(f);
    return ok;
}

/* another canvas's picture, the same (TBitmap.Assign) */
void npc_assign(void *canvas, void *source)
{
    i_Canvas *c = canvas, *s = source;
    free(c->px);
    c->px = NULL, c->w = c->h = 0;
    if (s != NULL && s->px != NULL)
    {
        c->px = malloc(sizeof(uint32_t) * (size_t)s->w * (size_t)s->h);
        memcpy(c->px, s->px, sizeof(uint32_t) * (size_t)s->w * (size_t)s->h);
        c->w = s->w, c->h = s->h;
    }
    i_changed(c);
}

/* ---- the controls' side (gxpgui.c) -------------------------------------------------------------------------- */

/* its picture (0xAARRGGBB), w x h; NULL none */
const uint32_t *gx_canvas_pixels(void *canvas, int *w, int *h)
{
    i_Canvas *c = canvas;
    *w = c->w, *h = c->h;
    return c->px;
}

/* a paint begins (the control's size w x h): the paint's picture, its background, the kept picture over it */
void gx_canvas_live(void *canvas, int w, int h)
{
    i_Canvas *c = canvas;
    if (w != c->w || h != c->h)
    {
        void (*fn)(void *) = c->changed;
        c->changed = NULL;
        npc_size(c, w, h);
        c->changed = fn;
    }
    free(c->live);
    c->live = w > 0 && h > 0 ? malloc(sizeof(uint32_t) * (size_t)w * (size_t)h) : NULL;
    uint32_t back = 0xFF000000u | i_rgb(c->back);
    for (size_t i = 0; c->live != NULL && i < (size_t)w * (size_t)h; i++)
    {
        uint32_t v = c->px != NULL ? c->px[i] : 0;
        c->live[i] = (v >> 24) >= 128 ? (0xFF000000u | v) : back;
    }
}

/* the paint ends: its picture (to put on the window; the caller frees it), w x h */
uint32_t *gx_canvas_unlive(void *canvas, int *w, int *h)
{
    i_Canvas *c = canvas;
    uint32_t *p = c->live;
    *w = c->w, *h = c->h;
    c->live = NULL;
    return p;
}
