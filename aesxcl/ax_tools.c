/* AESXCL (A3e): TToolBar, TToolButton, TSpeedButton, TBitBtn and TImage -- self-drawn (G_USERDEF), their faces in
 * the system's look (Windows: the tool bar's flat buttons, the push button), their pictures with their
 * transparency (ax_look_image).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "look.h"

/* a picture: its pixels, and the last size it was drawn at (scaled once) */
struct pict {
    uint32_t *px, *fit;
    int w, h, fw, fh;
};

static void pict_free(struct pict *p)
{
    free(p->px), free(p->fit);
    memset(p, 0, sizeof(*p));
}

static void pict_set(struct pict *p, const uint32_t *px, int w, int h)
{
    pict_free(p);
    if (!px || w <= 0 || h <= 0)
        return;
    p->px = malloc((size_t)w * h * sizeof(uint32_t));
    memcpy(p->px, px, (size_t)w * h * sizeof(uint32_t));
    p->w = w, p->h = h;
}

static int pict_load(struct pict *p, const char *path)
{
    int w, h;
    uint32_t *px = ax_load_argb(path, &w, &h);
    if (!px)
        return 0;
    pict_free(p);
    p->px = px, p->w = w, p->h = h;
    return 1;
}

/* drawn at (x, y), w by h (scaled when that is not its size) */
static void pict_draw(struct pict *p, short x, short y, int w, int h, int dis)
{
    if (!p->px || w <= 0 || h <= 0)
        return;
    if (w == p->w && h == p->h) {
        ax_look_image(p->px, w, h, x, y, dis);
        return;
    }
    if (!p->fit || p->fw != w || p->fh != h) {
        free(p->fit);
        p->fit = ax_scale_argb(p->px, p->w, p->h, w, h);
        p->fw = w, p->fh = h;
    }
    ax_look_image(p->fit, w, h, x, y, dis);
}

/* ---- data ---------------------------------------------------------------------------------------------------- */

struct tooldata {
    int bw, bh, captions;                   /* a tool bar's */
    int style, down, grouped, group, allow_all_up, flat, kind, pressed;  /* a button's */
    struct pict glyph;                      /* a speed button's, a bitmap button's; an image's picture */
    int stretch, proportional, center;      /* an image's */
};

static struct tooldata *td(const AxControl *c)
{
    return c && c->kind >= AX_TOOLBAR && c->kind <= AX_IMAGE ? c->ud : NULL;
}

static void tool_init(AxControl *c)
{
    struct tooldata *d = calloc(1, sizeof(*d));
    d->bw = 23, d->bh = 22, d->flat = 1;
    c->ud = d;
    c->image_index = -1;
    switch (c->kind) {
    case AX_TOOLBAR:
        c->align = AX_ALTOP;
        c->width = 150, c->height = 29;
        break;
    case AX_TOOLBUTTON:
        c->width = 23, c->height = 22;
        break;
    case AX_SPEEDBUTTON:
        c->width = 23, c->height = 22;
        d->flat = 0;
        break;
    case AX_BITBTN:
        c->width = 75, c->height = 25, c->tab_stop = 1;
        break;
    case AX_IMAGE:
        c->width = 105, c->height = 105;
        break;
    }
}

static void tool_fini(AxControl *c)
{
    struct tooldata *d = c->ud;
    pict_free(&d->glyph);
    free(d);
}

/* ---- the tool bar ---------------------------------------------------------------------------------------------- */

static int sep_width(const AxControl *c)
{
    return c->kind == AX_TOOLBUTTON && ((struct tooldata *)c->ud)->style >= AX_TBSSEPARATOR;
}

void ax_toolbar_layout(AxControl *bar)
{
    struct tooldata *d = bar->ud;
    int x = 2, iw = 16, ih = 16;
    if (bar->images)
        ax_images_size(bar->images, &iw, &ih);
    int bw = d->bw, bh = d->bh;
    if (d->captions) {                      /* the picture over the caption: as wide as the widest caption */
        for (int i = 0; i < bar->nkids; i++)
            if (bar->kids[i]->kind == AX_TOOLBUTTON && !sep_width(bar->kids[i])) {
                int tw = ax_text_width(bar->kids[i]->shown) + 12;
                if (tw > bw)
                    bw = tw;
            }
        bh = ih + ax_line_height() + 10;
    }
    if (bar->height < bh + 6)
        bar->height = bh + 6;
    for (int i = 0; i < bar->nkids; i++) {
        AxControl *k = bar->kids[i];
        if (!k->visible || AX_NONVISUAL(k->kind))
            continue;
        if (k->kind == AX_TOOLBUTTON) {
            k->width = sep_width(k) ? 8 : bw;
            k->height = bh;
        }
        k->left = x, k->top = (bar->height - k->height) / 2;
        x += k->width;
        k->base_w = -1;                     /* (placed by the bar, not by anchors) */
    }
}

static void bar_draw(AxControl *c, short x, short y, short w, short h)
{
    (void)c;
    ax_fill(x, y, w, h, ax_pen(TC_PAPER));
    ax_fill(x, (short)(y + h - 1), w, 1, ax_pen(TC_LIGHT));
}

const struct ax_class ax_toolbar_class = { tool_init, tool_fini, bar_draw, NULL, NULL, NULL, NULL, 0 };

/* ---- the buttons: a tool button, a speed button, a bitmap button ----------------------------------------------- */

static void button_face(AxControl *c, short x, short y, short w, short h)
{
    struct tooldata *d = c->ud;
    int dis = !ax_effectively_enabled(c), hot = ax_is_hot(c), foc = ax_has_keys(c);
    short ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    AxControl *imgs = c->kind == AX_TOOLBUTTON && c->parent ? c->parent->images : NULL;
    int pressed = d->pressed || d->down;
    if (c->kind == AX_BITBTN) {
        AxControl *a = c->form->f->active;
        int dflt = (c->is_default && !(a && (a->kind == AX_BUTTON || a->kind == AX_BITBTN) && a != c)) || foc;
        ax_part(AXP_PUSHBUTTON, (dis ? AXS_DISABLED : 0) | (d->pressed ? AXS_PRESSED : 0) | (hot ? AXS_HOT : 0) |
                                (dflt ? AXS_SELECTED : 0), x, y, w, h);
    } else if (!d->flat) {                  /* a speed button: a button's face, down when Down */
        ax_part(AXP_PUSHBUTTON, (dis ? AXS_DISABLED : 0) | (pressed ? AXS_PRESSED : 0) | (hot ? AXS_HOT : 0), x, y, w, h);
    } else {
        ax_fill(x, y, w, h, ax_pen(TC_PAPER));
        if (c->kind == AX_TOOLBUTTON && d->style >= AX_TBSSEPARATOR) {   /* a separator: a thin line */
            ax_fill((short)(x + w / 2), (short)(y + 3), 1, (short)(h - 6), ax_pen(TC_DARK));
            return;
        }
        if (hot || pressed)
            ax_part(AXP_TOOL_BUTTON, (dis ? AXS_DISABLED : 0) | (d->pressed ? AXS_PRESSED : 0) | (hot ? AXS_HOT : 0) |
                                     (d->down ? AXS_SELECTED : 0), x, y, w, h);
    }
    /* the picture and the caption: side by side (a bitmap button, a speed button), or the picture over the
     * caption (a tool bar's with ShowCaptions) */
    int iw = 0, ih = 0, off = pressed && c->kind != AX_TOOLBUTTON ? 1 : 0;
    struct pict *g = &d->glyph;
    int index = c->image_index;
    if (imgs && index >= 0)
        ax_images_size(imgs, &iw, &ih);
    else if (g->px)
        iw = g->w, ih = g->h;
    const char *cap = c->shown;
    int show_cap = cap[0] && (c->kind != AX_TOOLBUTTON || (c->parent && ((struct tooldata *)c->parent->ud)->captions));
    if (c->kind == AX_TOOLBUTTON && show_cap) {
        short ix = (short)(x + (w - iw) / 2 + off), iy = (short)(y + 4 + off);
        if (imgs && index >= 0)
            ax_images_draw(imgs, index, ix, iy, dis);
        ax_draw_text_in(x, (short)(iy + ih + 2), w, (short)ax_line_height(), cap, ink, AX_TACENTER);
        return;
    }
    int tw = show_cap ? ax_text_width(cap) : 0, gap = iw && tw ? 4 : 0;
    short ix = (short)(x + (w - iw - gap - tw) / 2 + off), iy = (short)(y + (h - ih) / 2 + off);
    if (imgs && index >= 0)
        ax_images_draw(imgs, index, ix, iy, dis);
    else if (g->px)
        pict_draw(g, ix, iy, iw, ih, dis);
    if (show_cap)
        ax_draw_text_in((short)(ix + iw + gap), (short)(y + off), (short)tw, h, cap, ink, AX_TALEFTJUSTIFY);
    if (foc)
        ax_focus_rect((short)(x + 3), (short)(y + 3), (short)(w - 6), (short)(h - 6));
}

static void button_draw(AxControl *c, short x, short y, short w, short h)
{
    button_face(c, x, y, w, h);
}

/* held: drawn pressed while the mouse is over it; let go over it: clicked */
static void button_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct tooldata *d = c->ud;
    if (c->kind == AX_TOOLBUTTON && d->style >= AX_TBSSEPARATOR)
        return;
    int inside = x >= 0 && y >= 0 && x < c->width && y < c->height;
    if (ev == AXM_DOWN || ev == AXM_HOLD) {
        if (d->pressed != inside) {
            d->pressed = inside;
            ax_invalidate(c);
        }
        return;
    }
    d->pressed = 0;
    ax_invalidate(c);
    if (inside)
        ax_do_click(c);
}

static int button_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)key, (void)ks;
    if (c->kind == AX_BITBTN && ch == ' ') {
        ax_do_click(c);
        return 1;
    }
    return 0;
}

static void button_focus(AxControl *c, int on)
{
    (void)on;
    ax_invalidate(c);
}

const struct ax_class ax_toolbutton_class = { tool_init, tool_fini, button_draw, button_mouse, NULL, NULL, NULL, 0 };
const struct ax_class ax_speed_class = { tool_init, tool_fini, button_draw, button_mouse, NULL, NULL, NULL, 0 };
const struct ax_class ax_bitbtn_class = { tool_init, tool_fini, button_draw, button_mouse, button_key, NULL, button_focus, 1 };

/* the others of a group let go (a grouped tool button's: the adjacent grouped ones; a speed button's: the same
 * GroupIndex in its parent) */
static void group_release(AxControl *c)
{
    struct tooldata *d = c->ud;
    AxControl *p = c->parent;
    int at = -1;
    for (int i = 0; i < p->nkids; i++)
        if (p->kids[i] == c)
            at = i;
    for (int i = 0; i < p->nkids; i++) {
        AxControl *k = p->kids[i];
        struct tooldata *o = td(k);
        if (k == c || !o || k->kind != c->kind)
            continue;
        int same = c->kind == AX_SPEEDBUTTON ? o->group == d->group : o->grouped && o->style == AX_TBSCHECK;
        if (c->kind == AX_TOOLBUTTON) {     /* adjacent: nothing but grouped check buttons between */
            int lo = i < at ? i : at, hi = i < at ? at : i;
            for (int j = lo; j <= hi && same; j++) {
                struct tooldata *m = td(p->kids[j]);
                if (!m || p->kids[j]->kind != AX_TOOLBUTTON || !m->grouped || m->style != AX_TBSCHECK)
                    same = 0;
            }
        }
        if (same && o->down) {
            o->down = 0;
            ax_invalidate(k);
        }
    }
}

int ax_tool_click(AxControl *c)
{
    struct tooldata *d = td(c);
    if (!d)
        return 0;
    if (c->kind == AX_TOOLBUTTON && d->style == AX_TBSCHECK) {
        if (d->grouped && d->down && !d->allow_all_up)
            ;                               /* (a group keeps one down) */
        else
            d->down = !d->down;
        if (d->down && d->grouped)
            group_release(c);
        ax_invalidate(c);
    } else if (c->kind == AX_SPEEDBUTTON && d->group) {
        if (d->down && d->allow_all_up)
            d->down = 0;
        else if (!d->down) {
            d->down = 1;
            group_release(c);
        }
        ax_invalidate(c);
    } else if (c->kind == AX_BITBTN) {
        if (c->modal_result)
            c->form->modal_result = c->modal_result;
        if (d->kind == AX_BKCLOSE) {        /* bkClose: the form closed (after OnClick) */
            ax_fire(c, EV_CLICK);
            ax_close(c->form);
            return 1;
        }
    }
    ax_fire(c, EV_CLICK);
    return 1;
}

/* ---- the image ------------------------------------------------------------------------------------------------ */

static void image_draw(AxControl *c, short x, short y, short w, short h)
{
    struct tooldata *d = c->ud;
    struct pict *p = &d->glyph;
    if (!p->px)
        return;
    int pw = p->w, ph = p->h;
    if (d->stretch) {
        if (d->proportional) {              /* as large as fits, its shape kept */
            if ((long)pw * h > (long)ph * w)
                ph = (int)((long)ph * w / pw), pw = w;
            else
                pw = (int)((long)pw * h / ph), ph = h;
        } else {
            pw = w, ph = h;
        }
    } else if (d->proportional && (pw > w || ph > h)) {     /* only made smaller */
        if ((long)pw * h > (long)ph * w)
            ph = (int)((long)ph * w / pw), pw = w;
        else
            pw = (int)((long)pw * h / ph), ph = h;
    }
    short px = x, py = y;
    if (d->center)
        px = (short)(x + (w - pw) / 2), py = (short)(y + (h - ph) / 2);
    ax_clip_push(x, y, w, h);
    pict_draw(p, px, py, pw, ph, 0);
    ax_clip_pop();
}

const struct ax_class ax_image_class = { tool_init, tool_fini, image_draw, NULL, NULL, NULL, NULL, 0 };

/* ---- the calls ------------------------------------------------------------------------------------------------ */

void ax_set_button_style(AxControl *c, int style)
{
    struct tooldata *d = td(c);
    if (d && c->kind == AX_TOOLBUTTON) {
        d->style = style;
        ax_changed(c->parent);
    }
}

void ax_set_down(AxControl *c, int on)
{
    struct tooldata *d = td(c);
    if (!d || d->down == (on != 0))
        return;
    d->down = on != 0;
    if (d->down && (d->grouped || d->group))
        group_release(c);
    ax_invalidate(c);
}

int ax_down(const AxControl *c) { struct tooldata *d = td(c); return d ? d->down : 0; }
void ax_set_grouped(AxControl *c, int on) { struct tooldata *d = td(c); if (d) d->grouped = on != 0; }
void ax_set_group_index(AxControl *c, int n) { struct tooldata *d = td(c); if (d) d->group = n; }
void ax_set_allow_all_up(AxControl *c, int on) { struct tooldata *d = td(c); if (d) d->allow_all_up = on != 0; }
void ax_set_flat(AxControl *c, int on) { struct tooldata *d = td(c); if (d) { d->flat = on != 0; ax_invalidate(c); } }

void ax_set_button_size(AxControl *c, int w, int h)
{
    struct tooldata *d = td(c);
    if (d && c->kind == AX_TOOLBAR && w > 0 && h > 0) {
        d->bw = w, d->bh = h;
        ax_changed(c);
    }
}

void ax_set_show_captions(AxControl *c, int on)
{
    struct tooldata *d = td(c);
    if (d && c->kind == AX_TOOLBAR) {
        d->captions = on != 0;
        ax_changed(c);
    }
}

int ax_set_glyph(AxControl *c, const char *path)
{
    struct tooldata *d = td(c);
    if (!d || !pict_load(&d->glyph, path))
        return 0;
    ax_invalidate(c);
    return 1;
}

void ax_set_glyph_rgba(AxControl *c, const uint32_t *px, int w, int h)
{
    struct tooldata *d = td(c);
    if (d) {
        pict_set(&d->glyph, px, w, h);
        ax_invalidate(c);
    }
}

void ax_set_bitbtn_kind(AxControl *c, int kind)
{
    struct tooldata *d = td(c);
    if (!d || c->kind != AX_BITBTN)
        return;
    static const struct { const char *caption; int mr; } k[] = {
        { NULL, 0 }, { "AX_OK", AX_MROK }, { "AX_CANCEL", AX_MRCANCEL }, { "AX_HELP", 0 }, { "AX_YES", AX_MRYES },
        { "AX_NO", AX_MRNO }, { "AX_CLOSE", 0 }, { "AX_ABORT", AX_MRABORT }, { "AX_RETRY", AX_MRRETRY }, { "AX_IGNORE", AX_MRIGNORE },
        { "AX_ALL", 12 } };                 /* (their words: ax_tr, A6d) */
    if (kind < 0 || kind > AX_BKALL)
        return;
    d->kind = kind;
    if (k[kind].caption)
        ax_set_caption(c, ax_tr(k[kind].caption));
    c->modal_result = k[kind].mr;
    if (kind == AX_BKOK)
        ax_set_default(c, 1);
    if (kind == AX_BKCANCEL)
        ax_set_cancel(c, 1);
}

int ax_load_picture(AxControl *c, const char *path)
{
    if (!c || c->kind != AX_IMAGE)
        return 0;
    return ax_set_glyph(c, path);
}

void ax_set_picture_rgba(AxControl *c, const uint32_t *px, int w, int h)
{
    if (c && c->kind == AX_IMAGE)
        ax_set_glyph_rgba(c, px, w, h);
    else if (c && (c->kind == AX_PAINTBOX || c->kind == AX_FORM || c->variant == VAR_USERCONTROL))  /* a picture box's, a form's (ax_desc.c), under what is drawn */
        ax_pbx_picture(c, px, w, h);
}

void ax_set_stretch(AxControl *c, int on) { struct tooldata *d = td(c); if (d) { d->stretch = on != 0; ax_invalidate(c); } }
void ax_set_proportional(AxControl *c, int on) { struct tooldata *d = td(c); if (d) { d->proportional = on != 0; ax_invalidate(c); } }
void ax_set_center(AxControl *c, int on) { struct tooldata *d = td(c); if (d) { d->center = on != 0; ax_invalidate(c); } }

/* its picture's pixels (an image's Picture, a button's Glyph; a picture box's: ax_desc.c), NULL none */
const uint32_t *ax_picture_pixels(const AxControl *c, int *w, int *h)
{
    struct tooldata *d = td(c);
    *w = *h = 0;
    if (c && (c->kind == AX_PAINTBOX || c->kind == AX_FORM || c->variant == VAR_USERCONTROL))
        return ax_pbx_pixels(c, w, h);
    if (!d || !d->glyph.px)
        return NULL;
    *w = d->glyph.w, *h = d->glyph.h;
    return d->glyph.px;
}

void ax_picture_size(const AxControl *c, int *w, int *h)
{
    struct tooldata *d = td(c);
    *w = d ? d->glyph.w : 0, *h = d ? d->glyph.h : 0;
}
