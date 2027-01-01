/*
 * gx (AES-X A5d, A6a): gxPascal's TCanvas (Graphics: TCanvas, TBitmap) -- NappBuilder's npcanvas.c's calls
 * (npc_*) on AESXCL's canvases (ax_cv_*, aesxcl.h has the rules: GDI's).  Colours come as TColor ($00BBGGRR; the
 * system's $FF0000nn as a light theme's, as Delphi's tests expect); a canvas draws on its own picture, or on the one
 * a control lends it while it paints (a draw grid's cell: the grid's canvas, gxpgui.c's npg_canvas_begin).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <gxrt/gxrt.h>
#include "gxpgui.h"

typedef struct
{
    AxCanvas *own;                          /* its picture */
    AxCanvas *cur;                          /* where it draws: its own, or a control's while it paints */
    uint32_t back;                          /* a control's background (0xRRGGBB) */
} i_Canvas;

/* a TColor as 0xRRGGBB (Delphi's system colours as a light theme's) */
static uint32_t i_rgb(int32_t c)
{
    if ((c & 0xFF000000) == (int32_t)0xFF000000 || (c & 0xFF000000) == (int32_t)0x80000000)
    {
        switch (c & 0xFF)
        {
        case 5: return 0xFFFFFF;            /* clWindow */
        case 8: case 18: return 0x000000;   /* clWindowText, clBtnText */
        case 6: case 7: case 9: case 19: case 23: return 0x000000;  /* frame, menu, caption, clInfoText */
        case 1: return 0x000000;            /* clBackground */
        case 2: return 0x99B4D1;            /* clActiveCaption */
        case 3: return 0xBFCDDB;            /* clInactiveCaption */
        case 10: return 0xB4B4B4;           /* clActiveBorder */
        case 12: return 0xABABAB;           /* clAppWorkSpace */
        case 20: return 0xFFFFFF;           /* clBtnHighlight */
        case 21: return 0x696969;           /* cl3DDkShadow */
        case 22: return 0xE3E3E3;           /* cl3DLight */
        case 24: return 0xFFFFE1;           /* clInfoBk */
        case 26: return 0x0066CC;           /* clHotLight */
        case 27: return 0xB9D1EA;           /* clGradientActiveCaption */
        case 28: return 0xD7E4F2;           /* clGradientInactiveCaption */
        case 13: case 29: return 0x0078D7;  /* clHighlight, clMenuHighlight */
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

#define CV(p) (((i_Canvas *)(p))->cur)

void *npc_new(void)
{
    i_Canvas *c = calloc(1, sizeof(i_Canvas));
    c->own = c->cur = ax_cv_new(0, 0);
    c->back = 0xFFFFFF;
    return c;
}

void npc_free(void *canvas)
{
    i_Canvas *c = canvas;
    if (c == NULL)
        return;
    ax_cv_free(c->own);
    free(c);
}

void npc_changed(void *canvas, void (*fn)(void *data), void *data)
{
    ax_cv_on_change(((i_Canvas *)canvas)->own, fn, data);
}

void npc_state(void *canvas, int32_t pencolor, int32_t penwidth, int32_t penstyle, int32_t brushcolor, int32_t brushstyle, GxStr fontname, double fontsize, int32_t fontstyle, int32_t fontcolor)
{
    AxCanvas *cv = CV(canvas);
    const char *font = gx_cstr(fontname);
    if (strcmp(font, "default") == 0)       /* (TFont's own word for the system's) */
        font = "";
    ax_cv_pen(cv, i_rgb(pencolor), penwidth, penstyle);
    ax_cv_brush(cv, i_rgb(brushcolor), brushstyle);
    ax_cv_font(cv, font, fontsize, fontstyle, i_rgb(fontcolor));
}

void npc_modes(void *canvas, int32_t penmode, int32_t copymode)
{
    ax_cv_pen_mode(CV(canvas), penmode);
    ax_cv_copy_mode(CV(canvas), (uint32_t)copymode);
}

/* a control's canvas (clear where nothing is drawn), its background colour under it */
void npc_back(void *canvas, int32_t color, int32_t control)
{
    i_Canvas *c = canvas;
    c->back = i_rgb(color);
    if (control)
        ax_cv_control(c->own, c->back);
}

void npc_size(void *canvas, int32_t width, int32_t height) { ax_cv_set_size(((i_Canvas *)canvas)->own, width, height); }
int32_t npc_width(void *canvas) { return ax_cv_width(((i_Canvas *)canvas)->own); }
int32_t npc_height(void *canvas) { return ax_cv_height(((i_Canvas *)canvas)->own); }
void npc_line(void *canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2) { ax_cv_line(CV(canvas), x1, y1, x2, y2); }

/* shape: 0 rectangle, 1 ellipse, 2 rounded rectangle (rx, ry its corners); fill: Brush's, frame: Pen's */
void npc_shape(void *canvas, int32_t shape, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t rx, int32_t ry, int32_t fill, int32_t frame)
{
    ax_cv_shape(CV(canvas), shape, x1, y1, x2, y2, rx, ry, fill, frame);
}

/* a polygon (closed: Brush's inside, Pen's outline) or a polyline: x, y, x, y ... */
void npc_poly(void *canvas, const int32_t *xy, int32_t n, int32_t closed)
{
    if (closed)
        ax_cv_polygon(CV(canvas), (const int *)xy, n);
    else
        ax_cv_polyline(CV(canvas), (const int *)xy, n);
}

/* Delphi's Arc, Pie, Chord (kind 0, 1, 2) */
void npc_arc(void *canvas, int32_t kind, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t x3, int32_t y3, int32_t x4, int32_t y4)
{
    if (kind == 0)
        ax_cv_arc(CV(canvas), x1, y1, x2, y2, x3, y3, x4, y4);
    else if (kind == 1)
        ax_cv_pie(CV(canvas), x1, y1, x2, y2, x3, y3, x4, y4);
    else
        ax_cv_chord(CV(canvas), x1, y1, x2, y2, x3, y3, x4, y4);
}

void npc_text(void *canvas, int32_t x, int32_t y, GxStr text)
{
    ax_cv_text_out(CV(canvas), x, y, gx_cstr(text));
}

void npc_extent(void *canvas, GxStr text, int32_t *width, int32_t *height)
{
    int w, h;
    ax_cv_text_size(CV(canvas), gx_cstr(text), &w, &h);
    *width = w, *height = h;
}

void npc_draw(void *canvas, int32_t x, int32_t y, int32_t w, int32_t h, void *source)
{
    i_Canvas *s = source;
    if (s == NULL)
        return;
    if (w > 0 && h > 0)
        ax_cv_stretch_draw(CV(canvas), x, y, x + w, y + h, s->own);
    else
        ax_cv_draw(CV(canvas), x, y, s->own);
}

void npc_copy(void *canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2, void *source, int32_t sx1, int32_t sy1, int32_t sx2, int32_t sy2)
{
    i_Canvas *s = source;
    if (s != NULL)
        ax_cv_copy_rect(CV(canvas), dx1, dy1, dx2, dy2, s->own, sx1, sy1, sx2, sy2);
}

/* a pixel's colour ($00BBGGRR); -1 outside the picture (or while it draws a paint) */
int32_t npc_pixel(void *canvas, int32_t x, int32_t y)
{
    uint32_t v = ax_cv_pixel(CV(canvas), x, y);
    return v == AX_CLNONE ? -1 : i_tcolor(v);
}

void npc_set_pixel(void *canvas, int32_t x, int32_t y, int32_t color) { ax_cv_set_pixel(CV(canvas), x, y, i_rgb(color)); }
int32_t npc_load(void *canvas, GxStr path) { return ax_cv_load(((i_Canvas *)canvas)->own, gx_cstr(path)); }
void ax_images_size(const AxControl *list, int *w, int *h);

int32_t npc_images_put(void *images, void *canvas, void *mask, int32_t color, int32_t at)
{
    int w = 0, h = 0, mw = 0, mh = 0, lw = 0, lh = 0, first = -1, some = 0;
    const uint32_t *px = ax_cv_pixels(((i_Canvas *)canvas)->own, &w, &h), *mk = NULL;
    uint32_t *one, key = 0;
    if (px == NULL || w <= 0 || h <= 0)
        return -1;
    if (mask != NULL)
        mk = ax_cv_pixels(((i_Canvas *)mask)->own, &mw, &mh);
    if (color != -1)
        key = color == 0x20000000 ? px[(size_t)(h - 1) * (size_t)w] & 0xFFFFFF : i_rgb(color) & 0xFFFFFF;
    for (size_t i = 0; i < (size_t)w * (size_t)h && !some; i++)
        some = (px[i] >> 24) != 0;
    ax_images_size(images, &lw, &lh);
    if (lw <= 0 || lh <= 0 || (one = malloc((size_t)w * (size_t)h * sizeof(*one))) == NULL)
        return -1;
    int parts = h == lh && w > lw && w % lw == 0 ? w / lw : 1, pw = w / parts;
    for (int k = 0; k < parts; k++)
    {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < pw; x++)
            {
                int sx = k * pw + x;
                uint32_t v = px[(size_t)y * (size_t)w + (size_t)sx];
                if (!some)
                    v |= 0xFF000000u;
                if ((color != -1 && (v & 0xFFFFFF) == key) ||
                    (mk != NULL && sx < mw && y < mh && (mk[(size_t)y * (size_t)mw + (size_t)sx] & 0xFFFFFF) != 0))
                    v = 0;
                one[(size_t)y * (size_t)pw + (size_t)x] = v;
            }
        int i = ax_images_add_rgba(images, one, pw, h);
        if (i >= 0 && at >= 0 && at + k < i)
        {
            ax_images_move(images, i, at + k);
            i = at + k;
        }
        if (k == 0)
            first = i;
    }
    free(one);
    return first;
}

int32_t npc_images_get(void *images, int32_t i, void *canvas)
{
    int w = 0, h = 0, cw = 0, ch = 0;
    const uint32_t *px = ax_images_pixels(images, i, &w, &h);
    uint32_t *to = ax_cv_pixels(((i_Canvas *)canvas)->own, &cw, &ch);
    if (px == NULL || to == NULL || cw != w || ch != h)
        return 0;
    memcpy(to, px, (size_t)w * (size_t)h * sizeof(*px));
    return 1;
}

int32_t npc_load_memory(void *canvas, const void *data, int32_t size) { return ax_cv_load_memory(((i_Canvas *)canvas)->own, data, size); }
int32_t npc_save(void *canvas, GxStr path) { return ax_cv_save(((i_Canvas *)canvas)->own, gx_cstr(path)); }

void npc_assign(void *canvas, void *source)
{
    i_Canvas *s = source;
    ax_cv_assign(((i_Canvas *)canvas)->own, s != NULL ? s->own : NULL);
}

/* its pixels, 0xAARRGGBB; NULL: it has none */
void *npc_pixels(void *canvas, int32_t *w, int32_t *h)
{
    int a = 0, b = 0;
    const uint32_t *px = ax_cv_pixels(((i_Canvas *)canvas)->own, &a, &b);
    *w = a, *h = b;
    return (void *)px;
}

/* others instead of them, of a picture W x H; 0: no memory */
int32_t npc_put_pixels(void *canvas, const void *px, int32_t w, int32_t h)
{
    AxCanvas *cv = ((i_Canvas *)canvas)->own;
    int a = 0, b = 0;
    uint32_t *to;
    ax_cv_set_size(cv, w, h);
    to = ax_cv_pixels(cv, &a, &b);
    if (to == NULL || a != w || b != h)
        return 0;
    memcpy(to, px, sizeof(uint32_t) * (size_t)w * (size_t)h);
    ax_cv_changed(cv);
    return 1;
}

/* ---- the controls' side (gxpgui.c) -------------------------------------------------------------------------- */

const uint32_t *gx_canvas_pixels(void *canvas, int *w, int *h)
{
    return ax_cv_pixels(((i_Canvas *)canvas)->own, w, h);
}

void gx_canvas_live(void *canvas, int w, int h)
{
    i_Canvas *c = canvas;
    ax_cv_paint_begin(c->own, w, h, c->back);
}

uint32_t *gx_canvas_unlive(void *canvas, int *w, int *h)
{
    return ax_cv_paint_end(((i_Canvas *)canvas)->own, w, h);
}

/* it draws on cv (a control's canvas while it paints), or on its own again (NULL) */
void gx_canvas_lend(void *canvas, AxCanvas *cv)
{
    i_Canvas *c = canvas;
    c->cur = cv != NULL ? cv : c->own;
}

/* ---- Clipbrd's (A6c): pictures on the clipboard, whether it holds a format, cleared ----------------------------- */

int32_t npc_clip_has(int32_t formats) { return ax_clipboard_has(formats); }
void npc_clip_clear(void) { ax_clipboard_clear(); }

/* the clipboard's picture into the canvas's own; 0 none */
int32_t npc_clip_get(void *canvas)
{
    i_Canvas *c = canvas;
    int w, h, cw, ch;
    uint32_t *px = ax_clipboard_picture(&w, &h);
    if (px == NULL)
        return 0;
    ax_cv_set_size(c->own, w, h);
    memcpy(ax_cv_pixels(c->own, &cw, &ch), px, sizeof(uint32_t) * (size_t)w * (size_t)h);
    free(px);
    ax_cv_changed(c->own);
    return 1;
}

void npc_clip_set(void *canvas)
{
    i_Canvas *c = canvas;
    int w, h;
    uint32_t *px = ax_cv_pixels(c->own, &w, &h);
    if (px != NULL)
        ax_clipboard_set_picture(px, w, h);
}
