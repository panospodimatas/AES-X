/* AESXCL (A3c): THeaderControl, TListView and TTreeView -- self-drawn (G_USERDEF), their rows outside the object
 * tree, drawn only where they show; selection, header sections and tree buttons in the system's look (Windows:
 * Explorer's list and tree).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ax_int.h"
#include "look.h"
#ifdef _WIN32
#include "ax_nat.h"
#endif

/* ---- header sections (a header control's, a list view's columns) -------------------------------------------- */

struct sections {
    struct ax_strings text;
    int *width;
    signed char *align, *sort;      /* each one's Alignment (AX_TA*); its arrow: 1 up, -1 down, 0 none */
    struct section_more { int min, max, image; char quiet; } *more;     /* max 0: none; image +1; quiet: no click */
    AxControl *images;                      /* whose pictures they have (as it is drawn) */
    int clicked, pressed, sizing, size_x0, size_w0;
};

static int section_fit(const struct sections *s, int i, int w)
{
    const struct section_more *m = &s->more[i];
    w = m->max > 0 && w > m->max ? m->max : w;
    return w < m->min ? m->min : w;
}

static void sections_free(struct sections *s)
{
    ax_strings_clear(&s->text);
    free(s->text.s), free(s->text.fl), free(s->text.obj), free(s->width), free(s->align), free(s->sort), free(s->more);
}

static int sections_add(struct sections *s, int i, const char *t, int w)
{
    i = ax_strings_insert(&s->text, i, t ? t : "");
    s->width = realloc(s->width, (size_t)s->text.n * sizeof(int));
    s->align = realloc(s->align, (size_t)s->text.n);
    s->sort = realloc(s->sort, (size_t)s->text.n);
    s->more = realloc(s->more, (size_t)s->text.n * sizeof(*s->more));
    memmove(&s->more[i + 1], &s->more[i], (size_t)(s->text.n - 1 - i) * sizeof(*s->more));
    memset(&s->more[i], 0, sizeof(*s->more));
    memmove(&s->width[i + 1], &s->width[i], (size_t)(s->text.n - 1 - i) * sizeof(int));
    memmove(&s->align[i + 1], &s->align[i], (size_t)(s->text.n - 1 - i));
    memmove(&s->sort[i + 1], &s->sort[i], (size_t)(s->text.n - 1 - i));
    s->width[i] = w > 0 ? w : 50;
    s->align[i] = AX_TALEFTJUSTIFY, s->sort[i] = 0;
    return i;
}

static int sections_total(const struct sections *s)
{
    int t = 0;
    for (int i = 0; i < s->text.n; i++)
        t += s->width[i];
    return t;
}

static int header_h(void)
{
    return ax_line_height() + 8;
}

/* the sections from x (less the scrolled-by), the rest of w a blank section */
static void sections_draw(const struct sections *s, short x, short y, short w, short h, int scroll, int dis)
{
    short ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    ax_clip_push(x, y, w, h);
    short sx = (short)(x - scroll);
    for (int i = 0; i < s->text.n; i++) {
        short sw = (short)s->width[i];
        ax_part(AXP_HEADER, s->pressed == i ? AXS_PRESSED : 0, sx, y, sw, h);
        short room = (short)(sw - 10);
        if (s->sort[i]) {                   /* the sort's arrow at its right */
            const char *ar = s->sort[i] > 0 ? "\xe2\x96\xb2" : "\xe2\x96\xbc";
            short aw = (short)ax_text_width(ar);
            ax_clip_push((short)(sx + 6), y, room, h);
            ax_draw_text_in((short)(sx + 6), y, room, h, ar, ink, AX_TARIGHTJUSTIFY);
            ax_clip_pop();
            room = (short)(room - aw - 4);
        }
        short tx = (short)(sx + 6);
        if (s->images && s->more[i].image > 0) {        /* its picture, before its text */
            int iw, ih;
            ax_images_size(s->images, &iw, &ih);
            ax_clip_push(tx, y, room, h);
            ax_images_draw(s->images, s->more[i].image - 1, tx, (short)(y + (h - ih) / 2), dis);
            ax_clip_pop();
            tx = (short)(tx + iw + 4), room = (short)(room - iw - 4);
        }
        ax_clip_push(tx, y, room, h);
        ax_draw_text_in(tx, y, room, h, s->text.s[i], ink, s->align[i]);
        ax_clip_pop();
        sx = (short)(sx + sw);
    }
    if (sx < x + w)
        ax_part(AXP_HEADER, 0, sx, y, (short)(x + w - sx), h);
    ax_clip_pop();
}

/* the section under x (control-relative, its start at x0); *edge: x is on a section's right edge (to size it) */
static int sections_hit(const struct sections *s, int x, int x0, int scroll, int *edge)
{
    int at = x0 - scroll;
    *edge = -1;
    for (int i = 0; i < s->text.n; i++) {
        int r = at + s->width[i];
        if (x >= r - 3 && x <= r + 3)
            *edge = i;
        if (x >= at && x < r)
            return i;
        at = r;
    }
    return -1;
}

/* the mouse on the sections: 1 something changed (drawn again) */
static int sections_mouse(AxControl *c, struct sections *s, int ev, int x, int x0, int scroll, int sizing_ok)
{
    int edge, i = sections_hit(s, x, x0, scroll, &edge);
    if (ev == AXM_DOWN) {
        if (edge >= 0 && sizing_ok) {
            s->sizing = edge + 1, s->size_x0 = x, s->size_w0 = s->width[edge];
            return 0;
        }
        s->pressed = i >= 0 && s->more[i].quiet ? -1 : i;
        return s->pressed >= 0;
    }
    if (ev == AXM_HOLD) {
        if (s->sizing) {
            int w = s->size_w0 + (x - s->size_x0);
            s->width[s->sizing - 1] = section_fit(s, s->sizing - 1, w < 8 ? 8 : w);
            return 1;
        }
        return 0;
    }
    /* let go */
    if (s->sizing) {
        s->clicked = s->sizing - 1;
        s->sizing = 0;
        ax_fire(c, EV_SECTIONRESIZE);
        return 1;
    }
    int was = s->pressed;
    s->pressed = -1;
    if (was >= 0 && was == i) {
        s->clicked = i;
        ax_fire(c, EV_COLUMNCLICK);
    }
    return was >= 0;
}

/* ---- THeaderControl ------------------------------------------------------------------------------------------ */

static void hc_init(AxControl *c)
{
    struct sections *s = calloc(1, sizeof(*s));
    s->clicked = s->pressed = -1;
    c->ud = s;
    c->align = AX_ALTOP;
    c->width = 200, c->height = header_h();
}

static void hc_fini(AxControl *c)
{
    sections_free(c->ud);
    free(c->ud);
}

static void hc_draw(AxControl *c, short x, short y, short w, short h)
{
    ((struct sections *)c->ud)->images = c->images;
    sections_draw(c->ud, x, y, w, h, 0, !ax_effectively_enabled(c));
}

static void hc_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)y, (void)clicks, (void)ks;
    if (ax_nat_pointed(c, ev == AXM_UP))
        return;                             /* (Windows's own tells it: axg_column_told) */
    if (sections_mouse(c, c->ud, ev, x, 0, 0, 1))
        ax_invalidate(c);
}

const struct ax_class ax_header_class = { hc_init, hc_fini, hc_draw, hc_mouse, NULL, NULL, NULL, 0 };

/* ---- the selection of a row: the system's (Explorer's light one) or the theme's; the text's pen back ---------- */

static short row_select(int sel, int foc, int dis, short x, short y, short w, short h)
{
    if (!sel)
        return ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    int st = AXS_SELECTED | (foc ? AXS_FOCUSED : 0) | (dis ? AXS_DISABLED : 0);
    if (ax_look_part(AXP_LIST_ITEM, st, x, y, w, h))
        return ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    ax_fill(x, y, w, h, ax_pen(foc ? TC_SELECTED : TC_BUTTON_SELECTED));
    return ax_pen(foc ? TC_SELECTED_TEXT : TC_INK);
}

/* ---- TListView ----------------------------------------------------------------------------------------------- */

struct lvdata {
    struct listdata l;                      /* first: the rows, as a list box's (ax_list.c's Items calls) */
    struct sections cols;
    int style, checks, row_sel, grid;
    struct ax_sb hsb;
    int hsb_on, drag;                       /* drag: 0 rows, 1 the header, 2 the vertical bar, 3 the horizontal */
    int ticked;                             /* the row whose check box the user changed */
};

/* a list view row's own: its sub-items (first: sub_of reads them as the list), its picture (+1; 0 none) */
struct lvrow {
    struct ax_strings subs;
    int image;
};

static void subs_free(void *p)
{
    struct ax_strings *s = p;
    ax_strings_clear(s);
    free(s->s), free(s->fl), free(s->obj), free(s);
}

static struct lvrow *row_of_item(struct lvdata *d, int i)
{
    if (d->l.virt)                          /* (OwnerData's: the row asked for, as it is told) */
        return d->l.asking && d->l.vat == i + 1 ? d->l.vrow : NULL;
    if (!d->l.it.obj[i])
        d->l.it.obj[i] = calloc(1, sizeof(struct lvrow));
    return d->l.it.obj[i];
}

/* OwnerData: the program tells row i (ax_set_item, ax_set_sub_item, ax_set_item_image ... in its handler) */
static int lv_ask(AxControl *c, int what, int first, int last, const char *text)
{
    AxItemsQueryEvent fn = (AxItemsQueryEvent)c->ev[EV_ITEMSQUERY].fn;
    return fn ? fn(c, what, first, last, text, c->ev[EV_ITEMSQUERY].data) : -1;
}

static void lv_fetch(AxControl *c, struct lvdata *d, int i)
{
    struct lvrow *r = d->l.vrow;
    if (d->l.asking || i < 0 || i >= d->l.it.n)     /* (asked for in its own handler: what it has) */
        return;
    ax_strings_clear(&r->subs);
    r->image = 0;
    free(d->l.vtext);
    d->l.vtext = ax_strdup("");
    d->l.vat = i + 1, d->l.asking = 1;
    lv_ask(c, AX_IQDATA, i, i, NULL);
    d->l.asking = 0;
}

const char *ax_lv_text(const AxControl *c, int i)
{
    struct lvdata *d = c->ud;
    lv_fetch((AxControl *)c, d, i);
    return d->l.vat == i + 1 && i < d->l.it.n ? d->l.vtext : "";
}

/* what row i has besides its text: asked for unless it was just now */
static struct lvrow *row_has(const AxControl *c, struct lvdata *d, int i)
{
    if (i < 0 || i >= d->l.it.n)
        return NULL;
    if (!d->l.virt)
        return d->l.it.obj[i];
    if (d->l.vat != i + 1)
        lv_fetch((AxControl *)c, d, i);
    return d->l.vat == i + 1 ? d->l.vrow : NULL;
}

static void lv_init(AxControl *c)
{
    struct lvdata *d = calloc(1, sizeof(*d));
    d->l.index = -1, d->l.anchor = -1;
    d->l.sb.vert = 1, d->l.sb.small = 1;
    d->l.it.free_obj = subs_free;           /* (a struct lvrow: its sub-items first) */
    d->cols.clicked = d->cols.pressed = -1;
    d->hsb.small = 16;
    d->style = AX_VSREPORT, d->row_sel = 1;
    c->ud = d;
    c->tab_stop = 1;
    c->width = 250, c->height = 150;
}

static void lv_fini(AxControl *c)
{
    struct lvdata *d = c->ud;
    if (d->l.virt)
        d->l.it.n = 0;
    if (d->l.vrow)
        subs_free(d->l.vrow);
    free(d->l.vtext);
    ax_strings_clear(&d->l.it);
    free(d->l.it.s), free(d->l.it.fl), free(d->l.it.obj);
    sections_free(&d->cols);
    free(d);
}

static int report(const struct lvdata *d)
{
    return d->style == AX_VSREPORT && d->cols.text.n > 0;
}

static int lv_item_h(const struct lvdata *d)
{
    return d->l.item_h > 0 ? d->l.item_h : ax_line_height() + 6;
}

/* the rows' area (control-relative) and the bars' places; the rows that fit */
static int lv_layout(AxControl *c, struct lvdata *d, int *rx, int *ry, int *rw, int *rh)
{
    short sw = ax_sb_size();
    int hh = report(d) ? header_h() : 0, ih = lv_item_h(d);
    *rx = 2, *ry = 2 + hh, *rw = c->width - 4, *rh = c->height - 4 - hh;
    int total = report(d) ? sections_total(&d->cols) : *rw;
    d->hsb_on = report(d) && total > *rw;
    if (d->hsb_on)
        *rh -= sw;
    d->l.sb_on = d->l.it.n * ih > *rh;
    if (d->l.sb_on) {
        *rw -= sw;
        if (!d->hsb_on && report(d) && total > *rw) {
            d->hsb_on = 1;
            *rh -= sw;
        }
    }
    int rows = ax_nat_rows(c, *rh / ih), top = ax_nat_row_top(c);
    if (rows < 1)
        rows = 1;
    if (top >= 0 && d->l.top == ax_nat_seen_top(c, -1))
        d->l.top = ax_nat_seen_top(c, top); /* (scrolled by the user) */
    int maxtop = d->l.it.n - rows;
    if (d->l.top > maxtop)
        d->l.top = maxtop;
    if (d->l.top < 0)
        d->l.top = 0;
    d->l.sb.x = (short)(c->width - 2 - sw), d->l.sb.y = (short)(2 + hh), d->l.sb.w = sw, d->l.sb.h = (short)*rh;
    ax_sb_set(&d->l.sb, 0, d->l.it.n - 1, rows, d->l.top);
    d->l.sb.large = rows;
    d->l.sb.hover = d->hsb.hover = ax_is_hot(c);
    d->hsb.x = 2, d->hsb.y = (short)(c->height - 2 - sw), d->hsb.w = (short)*rw, d->hsb.h = sw;
    ax_sb_set(&d->hsb, 0, total - 1, *rw, d->hsb.pos);
    d->l.sb.disabled = d->hsb.disabled = !ax_effectively_enabled(c);
    return rows;
}

static const char *sub_of(const struct lvrow *r, int sub)
{
    const struct ax_strings *s = r ? &r->subs : NULL;
    return s && sub >= 0 && sub < s->n ? s->s[sub] : "";
}

/* an item's words, as LOOK has them */
static void words(short x, short y, short w, short h, const char *s, short pen, int just, const AxItemLook *k)
{
    if (!k || k->style < 0) {
        ax_draw_text_in(x, y, w, h, s, pen, just);
        return;
    }
    if (!*s)
        return;
    short vh = ax_vh(), tw, th = (short)ax_line_height(), e[8];
    ax_font_on(NULL);
    vst_effects(vh, (short)((k->style & AX_FSBOLD ? 1 : 0) | (k->style & AX_FSITALIC ? 4 : 0) | (k->style & AX_FSUNDERLINE ? 8 : 0)));
    vqt_extent(vh, (char *)s, e);
    tw = (short)(e[2] - e[0]);
    short tx = just == AX_TACENTER ? (short)(x + (w - tw) / 2) : just == AX_TARIGHTJUSTIFY ? (short)(x + w - tw) : x;
    short ty = (short)(y + (h - th) / 2);
    vst_color(vh, pen);
    vswr_mode(vh, MD_TRANS);
    v_gtext(vh, tx, ty, (char *)s);
    vswr_mode(vh, MD_REPLACE);
    vst_effects(vh, 0);
    vst_font(vh, 1);
    if (k->style & AX_FSSTRIKEOUT)
        ax_fill(tx, (short)(ty + th / 2), tw, 1, pen);
}

/* the program asked about it (px, py: the control on the screen), what it drew put there; *k its look; 0: it is drawn */
static int asked(AxControl *c, int item, int sub, int x, int y, int w, int h, int state, short px, short py, int sel, AxItemLook *k)
{
    int rest, pw, ph;
    uint32_t *p = ax_item_ask(c, item, sub, x, y, w, h, state, k, &rest, &pw, &ph);
    if (k->ground != AX_CLNONE && !sel && item >= 0)
        ax_fill((short)(px + x), (short)(py + y), (short)w, (short)h, ax_rgb_pen(k->ground));
    if (p)
        ax_look_image(p, pw, ph, (short)(px + x), (short)(py + y), 0);
    free(p);
    return rest;
}

static int lv_state(const AxControl *c, const struct lvdata *d, int i)
{
    int sel = d->l.multi ? (d->l.it.fl[i] & AXI_SELECTED) != 0 : i == d->l.index, at = d->l.multi ? d->l.anchor : d->l.index;
    return (sel ? AX_ODSELECTED : 0) | (ax_effectively_enabled(c) ? 0 : AX_ODDISABLED) | (d->l.it.fl[i] & AXI_CHECKED ? AX_ODCHECKED : 0) |
           (i == at && ax_has_keys(c) ? AX_ODFOCUSED : 0);
}

static void lv_draw(AxControl *c, short x, short y, short w, short h)
{
    struct lvdata *d = c->ud;
    AxItemLook look, cell;
    int asks = ax_item_draws(c);
    int rx, ry, rw, rh, rows = lv_layout(c, d, &rx, &ry, &rw, &rh), ih = lv_item_h(d);
    int dis = !ax_effectively_enabled(c), foc = ax_has_keys(c);
    ax_part(AXP_FIELD, (foc ? AXS_FOCUSED : 0) | (dis ? AXS_DISABLED : 0), x, y, w, h);
    int scroll = d->hsb_on ? d->hsb.pos : 0;
    if (report(d))
        sections_draw(&d->cols, (short)(x + 2), (short)(y + 2), (short)rw, (short)header_h(), scroll, dis);
    ax_clip_push((short)(x + rx), (short)(y + ry), (short)rw, (short)rh);
    short bw = 13, bh = 13;
    ax_look_size(AXP_CHECKBOX, 0, &bw, &bh);
    if (d->l.virt && d->l.it.n) {           /* (what it is about to ask for) */
        int last = d->l.top + rows;
        lv_ask(c, AX_IQHINT, d->l.top, last < d->l.it.n ? last : d->l.it.n - 1, NULL);
    }
    int shows = !(asks & AX_IDVIEW) || asked(c, -1, 0, rx, ry, rw, rh, 0, x, y, 0, &look);
    for (int i = d->l.top; shows && i < d->l.it.n && i <= d->l.top + rows; i++) {
        if (d->l.virt)
            lv_fetch(c, d, i);
        short yy = (short)(y + ry + (i - d->l.top) * ih), x0 = (short)(x + rx - scroll);
        int sel = d->l.multi ? (d->l.it.fl[i] & AXI_SELECTED) != 0 : i == d->l.index;
        int ncols = report(d) ? d->cols.text.n : 1;
        int full = report(d) ? sections_total(&d->cols) : rw, state = asks ? lv_state(c, d, i) : 0;
        look.ink = look.ground = AX_CLNONE, look.style = -1;
        if ((asks & AX_IDITEMS) && !asked(c, i, 0, x0 - x, yy - y, full, ih, state, x, y, sel, &look))
            continue;
        short cw0 = (short)(report(d) ? d->cols.width[0] : rw);
        short ink = row_select(sel, foc, dis, d->row_sel ? x0 : x0, yy, (short)(d->row_sel ? (full > rw ? full : rw) : cw0), (short)ih);
        short tx = (short)(x0 + 4);
        if (d->checks) {
            int st = (d->l.it.fl[i] & AXI_CHECKED) ? AXS_SELECTED : 0;
            ax_part(AXP_CHECKBOX, st | (dis ? AXS_DISABLED : 0), tx, (short)(yy + (ih - bh) / 2), bw, bh);
            tx = (short)(tx + bw + 4);
        }
        struct lvrow *rw_ = d->l.virt ? d->l.vrow : d->l.it.obj[i];
        if (c->images && rw_ && rw_->image > 0) {      /* its picture (an image list's) */
            int iw, ihh;
            ax_images_size(c->images, &iw, &ihh);
            ax_images_draw(c->images, rw_->image - 1, tx, (short)(yy + (ih - ihh) / 2), dis);
            tx = (short)(tx + iw + 4);
        }
        short cx = x0;
        for (int k = 0; k < ncols; k++) {
            short cw = (short)(report(d) ? d->cols.width[k] : rw);
            short ox = k == 0 ? tx : (short)(cx + 6);
            short room = (short)(cx + cw - ox - 4);
            ax_clip_push(ox, yy, room, (short)ih);
            short pen = d->row_sel || k == 0 ? ink : ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
            if (!sel && !dis)
                pen = ax_list_ink(&d->l, i, pen);
            int own = 0;
            cell = look;
            if (k && (asks & AX_IDCELLS)) {
                AxItemLook of;
                ax_clip_pop();
                own = !asked(c, i, k, cx - x, yy - y, cw, ih, state, x, y, sel, &of);
                ax_clip_push(ox, yy, room, (short)ih);
                if (of.ink != AX_CLNONE)
                    cell.ink = of.ink;
                if (of.style >= 0)
                    cell.style = of.style;
            }
            if (cell.ink != AX_CLNONE && !dis)
                pen = ax_rgb_pen(cell.ink);
            if (!own)
                words(ox, yy, room, (short)ih, k ? sub_of(rw_, k - 1) : d->l.virt ? d->l.vtext : d->l.it.s[i], pen,
                      report(d) ? d->cols.align[k] : AX_TALEFTJUSTIFY, &cell);
            ax_clip_pop();
            cx = (short)(cx + cw);
            if (d->grid)
                ax_fill((short)(cx - 1), yy, 1, (short)ih, ax_pen(TC_SCROLL_LINE));
        }
        if (d->grid)
            ax_fill(x0, (short)(yy + ih - 1), (short)(full > rw ? full : rw), 1, ax_pen(TC_SCROLL_LINE));
        int fi = d->l.multi ? d->l.anchor : d->l.index;
        if (foc && i == (fi >= 0 ? fi : 0))
            ax_focus_rect((short)(x + rx), yy, (short)rw, (short)ih);
        if (asks & AX_IDAFTER)
            asked(c, i, 0, x0 - x, yy - y, full, ih, state | AX_ODAFTER, x, y, 1, &cell);
    }
    if ((asks & AX_IDVIEW) && (asks & AX_IDAFTER))
        asked(c, -1, 0, rx, ry, rw, rh, AX_ODAFTER, x, y, 0, &look);
    ax_clip_pop();
    if (d->l.sb_on)
        ax_sb_draw(&d->l.sb, x, y);
    if (d->hsb_on)
        ax_sb_draw(&d->hsb, x, y);
    if (d->l.sb_on && d->hsb_on)
        ax_part(AXP_SCROLL_CORNER, 0, (short)(x + d->l.sb.x), (short)(y + d->hsb.y), d->l.sb.w, d->hsb.h);
}

static void lv_show_row(AxControl *c, struct lvdata *d, int i)
{
    int rx, ry, rw, rh, rows = lv_layout(c, d, &rx, &ry, &rw, &rh);
    if (i < d->l.top)
        d->l.top = i;
    if (i >= d->l.top + rows)
        d->l.top = i - rows + 1;
}

/* a press at x on the text of ITEM, which was the one selected and has had the keys: edited if no double click comes */
static void maybe_edit(AxControl *c, int item, int was, int x, int y, int clicks, int ks)
{
    int x1, y1, x2, y2;
    if (was && clicks < 2 && !ax_focus_came && !(ks & (AX_SSSHIFT | AX_SSCTRL | AX_SSALT)) && ax_items_editable(c) &&
        ax_item_place(c, item, 0, AX_IPLABEL, &x1, &y1, &x2, &y2) && x >= x1 && x < x2 && y >= y1 && y < y2)
        ax_item_edit_wait(c, item);
}

static int lv_was(const struct lvdata *d, int i)
{
    return d->l.multi ? i == d->l.anchor && (d->l.it.fl[i] & AXI_SELECTED) : i == d->l.index;
}

/* row I pressed; BOX: its check box */
static void lv_press(AxControl *c, struct lvdata *d, int i, int box, int ks)
{
    if (box) {
        d->l.it.fl[i] ^= AXI_CHECKED;
        d->ticked = i;
        ax_invalidate(c);
        ax_fire(c, EV_CLICKCHECK);
    }
    int changed = ax_list_choose(c, &d->l, i, ks, 0);
    lv_show_row(c, d, i);
    ax_invalidate(c);
    if (changed)
        ax_fire(c, EV_SELECT);
    ax_fire(c, EV_CLICK);
}

static void lv_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    int was;
    struct lvdata *d = c->ud;
    int rx, ry, rw, rh, part, i = ax_nat_hit(c, x, y, &part);
    lv_layout(c, d, &rx, &ry, &rw, &rh);
    if (i > -2) {                           /* Windows's own list: it says what is there */
        if (ev == AXM_UP && d->cols.pressed >= 0) {
            if (part == AX_NPHEAD && i == d->cols.pressed) {
                d->cols.clicked = i;
                ax_fire(c, EV_COLUMNCLICK);
            }
            d->cols.pressed = -1;
        }
        if (ev == AXM_DOWN)
            d->cols.pressed = part == AX_NPHEAD ? i : -1;
        if (ev == AXM_DOWN && i < 0 && ax_item_editing(c) >= 0)
            ax_item_edit_end(c, 1);
        if (ev == AXM_DOWN && i >= 0 && (part == AX_NPITEM || part == AX_NPBOX)) {
            was = lv_was(d, i);
            lv_press(c, d, i, part == AX_NPBOX, ks);
            if (part == AX_NPITEM && ax_alive(c))
                maybe_edit(c, i, was, x, y, clicks, ks);
        }
        return;
    }
    if (ev == AXM_DOWN) {
        d->drag = 0;
        if (report(d) && y >= 2 && y < 2 + header_h() && x < 2 + rw)
            d->drag = 1;
        else if (d->l.sb_on && ax_sb_hit(&d->l.sb, x, y))
            d->drag = 2;
        else if (d->hsb_on && ax_sb_hit(&d->hsb, x, y))
            d->drag = 3;
    }
    if (d->drag == 1) {
        if (sections_mouse(c, &d->cols, ev, x, 2, d->hsb_on ? d->hsb.pos : 0, 1))
            ax_invalidate(c);
        return;
    }
    if (d->drag == 2 || d->drag == 3) {
        struct ax_sb *s = d->drag == 2 ? &d->l.sb : &d->hsb;
        if (ax_sb_mouse(s, ev, x, y) || ev != AXM_HOLD) {
            if (d->drag == 2)
                d->l.top = s->pos;
            ax_invalidate(c);
        }
        return;
    }
    if (ev != AXM_DOWN)
        return;
    i = d->l.top + (y - ry) / lv_item_h(d);
    if (y < ry || i >= d->l.it.n)
        return;
    was = lv_was(d, i);
    lv_press(c, d, i, d->checks && x - rx + (d->hsb_on ? d->hsb.pos : 0) < 4 + 17, ks);
    if (ax_alive(c))
        maybe_edit(c, i, was, x, y, clicks, ks);
}

static int lv_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct lvdata *d = c->ud;
    int rx, ry, rw, rh, rows = lv_layout(c, d, &rx, &ry, &rw, &rh), at = d->l.multi ? d->l.anchor : d->l.index, to = -2;
    if (!d->l.it.n)
        return 0;
    int way = (key >> 8) == 0x48 || (key >> 8) == 0x50 || (key >> 8) == 0x4B || (key >> 8) == 0x4D ? key >> 8 : 0;
    if (way && at >= 0 && (way = ax_nat_near(c, at, way)) >= -1) {      /* (icons: the one beside it) */
        if (way < 0)
            return 1;
        to = way;
    }
    if (to == -2)
    switch (key >> 8) {
    case 0x48: to = at - 1; break;
    case 0x50: to = at + 1; break;
    case 0x49: to = at - (rows - 1); break;
    case 0x51: to = at + (rows - 1); break;
    case 0x47: to = 0; break;
    case 0x4F: to = d->l.it.n - 1; break;
    case 0x4B: case 0x4D:                   /* sideways: the columns */
        if (ax_nat_sideways(c, (key >> 8) == 0x4B ? -16 : 16))
            return 1;
        if (d->hsb_on) {
            ax_sb_set(&d->hsb, d->hsb.min, d->hsb.max, d->hsb.page, d->hsb.pos + ((key >> 8) == 0x4B ? -16 : 16));
            ax_invalidate(c);
        }
        return 1;
    }
    if (to == -2 && ch == ' ' && d->checks && at >= 0) {
        d->l.it.fl[at] ^= AXI_CHECKED;
        d->ticked = at;
        ax_invalidate(c);
        ax_fire(c, EV_CLICKCHECK);
        return 1;
    }
    if (to == -2 && ch > ' ' && !(ks & (AX_SSCTRL | AX_SSALT))) {      /* a letter: the next item starting so */
        if (d->l.virt) {                    /* (the program finds it; none: it stays) */
            char one[2] = { (char)ch, 0 };
            int i = ch < 0x80 ? lv_ask(c, AX_IQFIND, at < 0 ? 0 : (at + 1) % d->l.it.n, d->l.it.n - 1, one) : -1;
            to = i >= 0 && i < d->l.it.n ? i : at;
            if (to < 0)
                return 1;
        }
        for (int k = 1; k <= d->l.it.n && to == -2; k++) {
            int i = (at + k + d->l.it.n) % d->l.it.n;
            if (ch < 0x80 && tolower((unsigned char)d->l.it.s[i][0]) == tolower((int)ch))
                to = i;
        }
    }
    if (to == -2)
        return 0;
    if (to < 0)
        to = 0;
    if (to >= d->l.it.n)
        to = d->l.it.n - 1;
    int changed = ax_list_choose(c, &d->l, to, d->l.multi && (ks & AX_SSSHIFT) ? AX_SSSHIFT : 0, 0);
    lv_show_row(c, d, to);
    ax_invalidate(c);
    if (changed)
        ax_fire(c, EV_SELECT);
    return 1;
}

static void lv_wheel(AxControl *c, int lines, int ks)
{
    struct lvdata *d = c->ud;
    int rx, ry, rw, rh;
    ax_item_edit_end(c, 1);
    if (!ax_alive(c))
        return;
    if (c->nat && d->style != AX_VSREPORT) {
        ax_nat_scroll(c, lines);
        return;
    }
    lv_layout(c, d, &rx, &ry, &rw, &rh);
    if ((ks & 0x100) && ax_nat_sideways(c, lines * 16))
        return;
    if (ks & 0x100) {                       /* the horizontal wheel */
        ax_sb_set(&d->hsb, d->hsb.min, d->hsb.max, d->hsb.page, d->hsb.pos + lines * 16);
    } else {
        d->l.top += lines;
    }
    ax_invalidate(c);
}

static void any_focus(AxControl *c, int on)
{
    (void)on;
    ax_invalidate(c);
}

const struct ax_class ax_listview_class = { lv_init, lv_fini, lv_draw, lv_mouse, lv_key, lv_wheel, any_focus, 1 };

static struct sections *sections_of(const AxControl *c)
{
    if (c && c->kind == AX_HEADERCONTROL)
        return c->ud;
    if (c && c->kind == AX_LISTVIEW)
        return &((struct lvdata *)c->ud)->cols;
    return NULL;
}

int ax_sections_add(AxControl *c, const char *text, int width)
{
    struct sections *s = sections_of(c);
    if (!s)
        return -1;
    int i = sections_add(s, s->text.n, text, width);
    ax_invalidate(c);
    return i;
}

int ax_sections_insert(AxControl *c, int i, const char *text, int width)
{
    struct sections *s = sections_of(c);
    if (!s)
        return -1;
    i = sections_add(s, i, text, width);
    s->clicked = -1;
    ax_invalidate(c);
    return i;
}

void ax_sections_delete(AxControl *c, int i)
{
    struct sections *s = sections_of(c);
    if (!s || i < 0 || i >= s->text.n)
        return;
    ax_strings_delete(&s->text, i);
    memmove(&s->width[i], &s->width[i + 1], (size_t)(s->text.n - i) * sizeof(int));
    memmove(&s->align[i], &s->align[i + 1], (size_t)(s->text.n - i));
    memmove(&s->sort[i], &s->sort[i + 1], (size_t)(s->text.n - i));
    memmove(&s->more[i], &s->more[i + 1], (size_t)(s->text.n - i) * sizeof(*s->more));
    s->clicked = -1;
    ax_invalidate(c);
}


int ax_columns_add(AxControl *c, const char *caption, int width) { return ax_sections_add(c, caption, width); }

void ax_sections_clear(AxControl *c)
{
    struct sections *s = sections_of(c);
    if (!s)
        return;
    sections_free(s);
    memset(&s->text, 0, sizeof(s->text));
    s->width = NULL, s->align = s->sort = NULL, s->more = NULL;
    s->clicked = -1;
    ax_invalidate(c);
}
int ax_sections_count(const AxControl *c) { struct sections *s = sections_of(c); return s ? s->text.n : 0; }

const char *ax_section_text(const AxControl *c, int i)
{
    struct sections *s = sections_of(c);
    return s && i >= 0 && i < s->text.n ? s->text.s[i] : "";
}

void ax_set_section_width(AxControl *c, int i, int w)
{
    struct sections *s = sections_of(c);
    if (s && i >= 0 && i < s->text.n) {
        s->width[i] = section_fit(s, i, w);
        ax_invalidate(c);
    }
}

void ax_set_section_text(AxControl *c, int i, const char *text)
{
    struct sections *s = sections_of(c);
    if (s && i >= 0 && i < s->text.n) {
        free(s->text.s[i]);
        s->text.s[i] = ax_strdup(text ? text : "");
        ax_invalidate(c);
    }
}

void ax_set_section_alignment(AxControl *c, int i, int align)
{
    struct sections *s = sections_of(c);
    if (s && i >= 0 && i < s->text.n) {
        s->align[i] = (signed char)align;
        ax_invalidate(c);
    }
}

void ax_set_section_sort(AxControl *c, int i, int dir)
{
    struct sections *s = sections_of(c);
    if (s && i >= 0 && i < s->text.n) {
        s->sort[i] = (signed char)(dir > 0 ? 1 : dir < 0 ? -1 : 0);
        ax_invalidate(c);
    }
}

void ax_set_section_limits(AxControl *c, int i, int min, int max)
{
    struct sections *s = sections_of(c);
    if (s && i >= 0 && i < s->text.n) {
        s->more[i].min = min, s->more[i].max = max;
        s->width[i] = section_fit(s, i, s->width[i]);
        ax_invalidate(c);
    }
}

void ax_set_section_click(AxControl *c, int i, int on)
{
    struct sections *s = sections_of(c);
    if (s && i >= 0 && i < s->text.n)
        s->more[i].quiet = !on;
}

void ax_set_section_image(AxControl *c, int i, int image)
{
    struct sections *s = sections_of(c);
    if (s && i >= 0 && i < s->text.n) {
        s->more[i].image = image < 0 ? 0 : image + 1;
        ax_invalidate(c);
    }
}

int ax_section_has(const AxControl *c, int i, int what)
{
    struct sections *s = sections_of(c);
    if (!s || i < 0 || i >= s->text.n)
        return what == AX_SHIMAGE ? -1 : 0;
    return what == AX_SHMIN ? s->more[i].min : what == AX_SHMAX ? s->more[i].max : what == AX_SHIMAGE ? s->more[i].image - 1 : !s->more[i].quiet;
}

int ax_section_alignment(const AxControl *c, int i)
{
    struct sections *s = sections_of(c);
    return s && i >= 0 && i < s->text.n ? s->align[i] : AX_TALEFTJUSTIFY;
}

int ax_section_width(const AxControl *c, int i)
{
    struct sections *s = sections_of(c);
    return s && i >= 0 && i < s->text.n ? s->width[i] : 0;
}

int ax_clicked_section(const AxControl *c)
{
    struct sections *s = sections_of(c);
    return s ? s->clicked : -1;
}

static struct lvdata *lv(const AxControl *c)
{
    return c && c->kind == AX_LISTVIEW ? c->ud : NULL;
}

void ax_set_view_style(AxControl *c, int style)
{
    struct lvdata *d = lv(c);
    if (d) {
        d->style = style;
        ax_invalidate(c);
    }
}

void ax_set_sub_item(AxControl *c, int item, int sub, const char *s)
{
    struct lvdata *d = lv(c);
    if (!d || item < 0 || item >= d->l.it.n || sub < 0)
        return;
    struct lvrow *r = row_of_item(d, item);
    if (!r)
        return;
    struct ax_strings *l = &r->subs;
    while (l->n <= sub)
        ax_strings_insert(l, l->n, "");
    free(l->s[sub]);
    l->s[sub] = ax_strdup(s);
    if (!d->l.asking)
        ax_invalidate(c);
}

const char *ax_sub_item(const AxControl *c, int item, int sub)
{
    struct lvdata *d = lv(c);
    return d ? sub_of(row_has(c, d, item), sub) : "";
}

int ax_sub_items_count(const AxControl *c, int item)
{
    struct lvdata *d = lv(c);
    struct lvrow *r = d ? row_has(c, d, item) : NULL;
    return r ? r->subs.n : 0;
}

int ax_lv_item_at(const AxControl *c, int x, int y)
{
    struct lvdata *d = c->ud;
    int rx, ry, rw, rh, part, rows, n = ax_nat_hit((AxControl *)c, x, y, &part);
    if (n > -2)
        return part == AX_NPITEM || part == AX_NPBOX ? n : -1;
    rows = lv_layout((AxControl *)c, d, &rx, &ry, &rw, &rh);
    int i = y >= ry && x >= rx && x < rx + rw && y < ry + rh ? d->l.top + (y - ry) / lv_item_h(d) : -1;
    (void)rows;
    return i >= 0 && i < d->l.it.n ? i : -1;
}

/* OwnerData: rows by number only; what was in it goes, either way */
void ax_set_owner_data(AxControl *c, int on)
{
    struct lvdata *d = lv(c);
    if (!d || d->l.virt == (on != 0))
        return;
    if (d->l.virt)
        d->l.it.n = 0;
    ax_strings_clear(&d->l.it);
    free(d->l.it.s), free(d->l.it.obj), free(d->l.it.fl);
    d->l.it.s = NULL, d->l.it.obj = NULL, d->l.it.fl = NULL, d->l.it.cap = 0;
    d->l.virt = on != 0, d->l.vat = 0, d->l.sorted = 0;
    if (on && !d->l.vrow)
        d->l.vrow = calloc(1, sizeof(struct lvrow));
    d->l.index = d->l.anchor = -1, d->l.top = 0;
    ax_invalidate(c);
}

int ax_owner_data(const AxControl *c) { struct lvdata *d = lv(c); return d && d->l.virt; }

void ax_set_items_count(AxControl *c, int n)
{
    struct lvdata *d = lv(c);
    if (!d || !d->l.virt)
        return;
    if (n < 0)
        n = 0;
    if (n > d->l.it.cap) {
        unsigned short *fl = realloc(d->l.it.fl, (size_t)n * sizeof(*fl));
        if (!fl)
            return;
        d->l.it.fl = fl, d->l.it.cap = n;
    }
    if (n > d->l.it.n)
        memset(d->l.it.fl + d->l.it.n, 0, (size_t)(n - d->l.it.n) * sizeof(*d->l.it.fl));
    d->l.it.n = n, d->l.vat = 0;
    ax_list_changed(c);
}

void ax_on_items_query(AxControl *c, AxItemsQueryEvent fn, void *data)
{
    if (lv(c))
        ax_set_ev(c, EV_ITEMSQUERY, (void (*)(void))fn, data);
}

void ax_set_check_boxes(AxControl *c, int on) { struct lvdata *d = lv(c); if (d) { d->checks = on != 0; ax_invalidate(c); } }
void ax_set_row_select(AxControl *c, int on) { struct lvdata *d = lv(c); if (d) { d->row_sel = on != 0; ax_invalidate(c); } }
int ax_view_style(const AxControl *c) { struct lvdata *d = lv(c); return d ? d->style : 0; }
int ax_check_boxes(const AxControl *c) { struct lvdata *d = lv(c); return d && d->checks; }
int ax_row_select(const AxControl *c) { struct lvdata *d = lv(c); return d && d->row_sel; }
int ax_grid_lines(const AxControl *c) { struct lvdata *d = lv(c); return d && d->grid; }
void ax_lv_show_row(AxControl *c, int i) { lv_show_row(c, c->ud, i); }
void ax_set_grid_lines(AxControl *c, int on) { struct lvdata *d = lv(c); if (d) { d->grid = on != 0; ax_invalidate(c); } }

/* ---- TTreeView ----------------------------------------------------------------------------------------------- */

struct tnode {
    char *text;
    int parent, first, last, next, prev;
    int expanded, used, image;              /* image: an image list's picture, -1 none */
    unsigned serial;
    int sel_image, kids;                    /* the picture while it is selected, -1 the same; kids: it says it has some */
    intptr_t data;
};

struct tvdata {
    struct tnode *n;
    int cap, first, last;                   /* the top nodes */
    int sel, top, evnode;
    struct ax_sb sb;
    int sb_on, drag;
    int *vis, nvis;                         /* the rows shown: the nodes whose parents are all expanded */
    unsigned serial;                        /* the last node's number: another for each */
    int count, at_i, at_n;                  /* its nodes; ax_node_at's last one: its place and it (-1 none) */
    AxNodeQueryEvent query;
    void *query_data;
};

static int tv_ih(void)
{
    return ax_line_height() + 6;
}

#define TV_INDENT 19

static void tv_init(AxControl *c)
{
    struct tvdata *d = calloc(1, sizeof(*d));
    d->first = d->last = d->sel = d->evnode = d->at_n = -1;
    d->sb.vert = 1, d->sb.small = 1;
    c->ud = d;
    c->tab_stop = 1;
    c->width = 121, c->height = 97;
}

static void tv_fini(AxControl *c)
{
    struct tvdata *d = c->ud;
    for (int i = 0; i < d->cap; i++)
        if (d->n[i].used)
            free(d->n[i].text);
    free(d->n), free(d->vis), free(d);
}

static struct tvdata *tv(const AxControl *c)
{
    return c && c->kind == AX_TREEVIEW ? c->ud : NULL;
}

static int ok(const struct tvdata *d, int i)
{
    return i >= 0 && i < d->cap && d->n[i].used;
}

/* a node to open: it has children, or says so (they come as it is opened) */
static int has_kids(const struct tvdata *d, int i)
{
    return d->n[i].first >= 0 || d->n[i].kids;
}

/* may it (AX_NQ*)? The program's answer; it may change the tree meanwhile */
static int may(AxControl *c, struct tvdata *d, int i, int what)
{
    return !d->query || d->query(c, i, what, d->query_data);
}

static int depth_of(const struct tvdata *d, int i)
{
    int k = 0;
    for (int p = d->n[i].parent; p >= 0; p = d->n[p].parent)
        k++;
    return k;
}

static void visible_walk(struct tvdata *d, int i, int *cap)
{
    for (; i >= 0; i = d->n[i].next) {
        if (d->nvis == *cap) {
            *cap = *cap ? *cap * 2 : 64;
            d->vis = realloc(d->vis, (size_t)*cap * sizeof(int));
        }
        d->vis[d->nvis++] = i;
        if (d->n[i].expanded)
            visible_walk(d, d->n[i].first, cap);
    }
}

static void tv_visible(struct tvdata *d)
{
    int cap = 0;
    free(d->vis);
    d->vis = NULL, d->nvis = 0;
    visible_walk(d, d->first, &cap);
}

static int row_of(const struct tvdata *d, int node)
{
    for (int r = 0; r < d->nvis; r++)
        if (d->vis[r] == node)
            return r;
    return -1;
}

static int tv_layout(AxControl *c, struct tvdata *d)
{
    tv_visible(d);
    short sw = ax_sb_size();
    int ih = tv_ih(), rh = c->height - 4, rows = ax_nat_rows(c, rh / ih), top = ax_nat_row_top(c);
    if (rows < 1)
        rows = 1;
    if (top >= 0 && d->top == ax_nat_seen_top(c, -1) && (top = row_of(d, top)) >= 0)
        d->top = ax_nat_seen_top(c, top);   /* (scrolled by the user) */
    d->sb_on = d->nvis > rows;
    int maxtop = d->nvis - rows;
    if (d->top > maxtop)
        d->top = maxtop;
    if (d->top < 0)
        d->top = 0;
    d->sb.x = (short)(c->width - 2 - sw), d->sb.y = 2, d->sb.w = sw, d->sb.h = (short)rh;
    ax_sb_set(&d->sb, 0, d->nvis - 1, rows, d->top);
    d->sb.large = rows;
    d->sb.hover = ax_is_hot(c);
    d->sb.disabled = !ax_effectively_enabled(c);
    return rows;
}

static int tv_state(const AxControl *c, const struct tvdata *d, int i)
{
    return (i == d->sel ? AX_ODSELECTED | (ax_has_keys(c) ? AX_ODFOCUSED : 0) : 0) | (ax_effectively_enabled(c) ? 0 : AX_ODDISABLED);
}

static void tv_draw(AxControl *c, short x, short y, short w, short h)
{
    struct tvdata *d = c->ud;
    AxItemLook look;
    int asks = ax_item_draws(c);
    int rows = tv_layout(c, d), ih = tv_ih();
    int dis = !ax_effectively_enabled(c), foc = ax_has_keys(c);
    ax_part(AXP_FIELD, (foc ? AXS_FOCUSED : 0) | (dis ? AXS_DISABLED : 0), x, y, w, h);
    short rw = (short)(w - 4 - (d->sb_on ? ax_sb_size() : 0));
    ax_clip_push((short)(x + 2), (short)(y + 2), rw, (short)(h - 4));
    int shows = !(asks & AX_IDVIEW) || asked(c, -1, 0, 2, 2, rw, h - 4, 0, x, y, 0, &look);
    for (int r = d->top; shows && r < d->nvis && r <= d->top + rows; r++) {
        int i = d->vis[r];
        short yy = (short)(y + 2 + (r - d->top) * ih), gx = (short)(x + 2 + depth_of(d, i) * TV_INDENT);
        look.ink = look.ground = AX_CLNONE, look.style = -1;
        if ((asks & AX_IDITEMS) && !asked(c, i, 0, 2, yy - y, rw, ih, tv_state(c, d, i), x, y, i == d->sel, &look))
            continue;
        short ink = row_select(i == d->sel, foc, dis, (short)(x + 2), yy, rw, (short)ih);
        if (has_kids(d, i))
            ax_part(AXP_TREE_GLYPH, d->n[i].expanded ? AXS_OPEN : 0, gx, yy, TV_INDENT, (short)ih);
        short tx = (short)(gx + TV_INDENT + 2);
        if (c->images && d->n[i].image >= 0) {   /* its picture */
            int iw, ihh;
            ax_images_size(c->images, &iw, &ihh);
            ax_images_draw(c->images, i == d->sel && d->n[i].sel_image >= 0 ? d->n[i].sel_image : d->n[i].image, tx, (short)(yy + (ih - ihh) / 2), dis);
            tx = (short)(tx + iw + 4);
        }
        if (look.ink != AX_CLNONE && !dis)
            ink = ax_rgb_pen(look.ink);
        words(tx, yy, (short)(x + 2 + rw - tx), (short)ih, d->n[i].text, ink, AX_TALEFTJUSTIFY, &look);
        if (foc && i == d->sel)
            ax_focus_rect((short)(x + 2), yy, rw, (short)ih);
        if (asks & AX_IDAFTER)
            asked(c, i, 0, 2, yy - y, rw, ih, tv_state(c, d, i) | AX_ODAFTER, x, y, 1, &look);
    }
    if ((asks & AX_IDVIEW) && (asks & AX_IDAFTER))
        asked(c, -1, 0, 2, 2, rw, h - 4, AX_ODAFTER, x, y, 0, &look);
    ax_clip_pop();
    if (d->sb_on)
        ax_sb_draw(&d->sb, x, y);
}

static void tv_show(AxControl *c, struct tvdata *d, int i)
{
    for (int p = i >= 0 ? d->n[i].parent : -1; p >= 0; p = d->n[p].parent)
        d->n[p].expanded = 1;               /* shown: its parents open */
    tv_layout(c, d);
    int rows = ax_nat_rows(c, (c->height - 4) / tv_ih()), r = row_of(d, i);
    if (r >= 0 && r < d->top)
        d->top = r;
    if (r >= d->top + rows)
        d->top = r - rows + 1;
    ax_invalidate(c);
}

/* gone: the one selected was deleted, nobody is asked */
static void tv_select(AxControl *c, struct tvdata *d, int i, int gone)
{
    if (i == d->sel || (i >= 0 && !ok(d, i)))
        return;
    if (!gone && (!may(c, d, i, AX_NQCHANGE) || i == d->sel || (i >= 0 && !ok(d, i))))
        return;
    d->sel = i;
    tv_show(c, d, i);
    ax_fire(c, EV_CHANGE);
}

static void tv_expand(AxControl *c, struct tvdata *d, int i, int on)
{
    if (!ok(d, i) || !has_kids(d, i) || d->n[i].expanded == (on != 0))
        return;
    if (!may(c, d, i, on ? AX_NQEXPAND : AX_NQCOLLAPSE) || !ok(d, i) || d->n[i].expanded == (on != 0))
        return;
    if (d->n[i].first < 0) {                /* (it said it had some; none came) */
        d->n[i].kids = 0;
        ax_invalidate(c);
        return;
    }
    d->n[i].expanded = on != 0;
    if (!on && d->sel >= 0) {               /* the selection inside goes to the node closed */
        for (int p = d->n[d->sel].parent; p >= 0; p = d->n[p].parent)
            if (p == i) {
                tv_select(c, d, i, 1);
                break;
            }
    }
    d->evnode = i;
    ax_invalidate(c);
    ax_fire(c, on ? EV_EXPANDED : EV_COLLAPSED);
}

/* node I pressed; BUTTON: where its button is */
static void tv_press(AxControl *c, struct tvdata *d, int i, int button, int clicks)
{
    if (button && has_kids(d, i)) {
        tv_expand(c, d, i, !d->n[i].expanded);
        return;
    }
    tv_select(c, d, i, 0);
    if (clicks >= 2 && ok(d, i) && has_kids(d, i))
        tv_expand(c, d, i, !d->n[i].expanded);
}

static void tv_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    struct tvdata *d = c->ud;
    int part, i = ax_nat_hit(c, x, y, &part), was = d->sel;
    if (i > -2) {                           /* Windows's own tree: it says what is there */
        if (ev == AXM_DOWN && ok(d, i)) {
            tv_press(c, d, i, part == AX_NPBUTTON, clicks);
            if (part != AX_NPBUTTON && ax_alive(c))
                maybe_edit(c, i, was == i, x, y, clicks, ks);
        }
        return;
    }
    tv_layout(c, d);
    if (ev == AXM_DOWN)
        d->drag = d->sb_on && ax_sb_hit(&d->sb, x, y);
    if (d->drag) {
        if (ax_sb_mouse(&d->sb, ev, x, y) || ev != AXM_HOLD) {
            d->top = d->sb.pos;
            ax_invalidate(c);
        }
        return;
    }
    if (ev != AXM_DOWN || y < 2)
        return;
    int r = d->top + (y - 2) / tv_ih();
    if (r >= d->nvis)
        return;
    i = d->vis[r];
    int gx = 2 + depth_of(d, i) * TV_INDENT;
    tv_press(c, d, i, x >= gx && x < gx + TV_INDENT, clicks);
    if (ax_alive(c))
        maybe_edit(c, i, was == i, x, y, clicks, ks);
}

static int tv_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)ks;
    struct tvdata *d = c->ud;
    int rows = tv_layout(c, d), r = row_of(d, d->sel), i = d->sel;
    if (!d->nvis)
        return 0;
    switch (key >> 8) {
    case 0x48: tv_select(c, d, d->vis[r > 0 ? r - 1 : 0], 0); return 1;
    case 0x50: tv_select(c, d, d->vis[r < d->nvis - 1 ? r + 1 : d->nvis - 1], 0); return 1;
    case 0x49: tv_select(c, d, d->vis[r - rows > 0 ? r - rows : 0], 0); return 1;
    case 0x51: tv_select(c, d, d->vis[r + rows < d->nvis ? r + rows : d->nvis - 1], 0); return 1;
    case 0x47: tv_select(c, d, d->vis[0], 0); return 1;
    case 0x4F: tv_select(c, d, d->vis[d->nvis - 1], 0); return 1;
    case 0x4B:                              /* left: closed, or to the parent */
        if (i < 0)
            return 1;
        if (d->n[i].expanded && d->n[i].first >= 0)
            tv_expand(c, d, i, 0);
        else if (d->n[i].parent >= 0)
            tv_select(c, d, d->n[i].parent, 0);
        return 1;
    case 0x4D:                              /* right: opened, or to the first child */
        if (i < 0)
            return 1;
        if (has_kids(d, i) && !d->n[i].expanded)
            tv_expand(c, d, i, 1);
        else if (d->n[i].first >= 0)
            tv_select(c, d, d->n[i].first, 0);
        return 1;
    }
    if (i >= 0 && (ch == '+' || ch == '-')) {
        tv_expand(c, d, i, ch == '+');
        return 1;
    }
    if (ch > ' ' && ch < 0x80) {            /* a letter: the next row starting so */
        for (int k = 1; k <= d->nvis; k++) {
            int n = d->vis[(r + k + d->nvis) % d->nvis];
            if (tolower((unsigned char)d->n[n].text[0]) == tolower((int)ch)) {
                tv_select(c, d, n, 0);
                return 1;
            }
        }
    }
    return 0;
}

static void tv_wheel(AxControl *c, int lines, int ks)
{
    (void)ks;
    struct tvdata *d = c->ud;
    ax_item_edit_end(c, 1);
    if (!ax_alive(c))
        return;
    tv_layout(c, d);
    d->top += lines;
    ax_invalidate(c);
}

const struct ax_class ax_treeview_class = { tv_init, tv_fini, tv_draw, tv_mouse, tv_key, tv_wheel, any_focus, 1 };

/* node i among parent's children, in front of before (-1: the last) */
static void node_link(struct tvdata *d, int i, int parent, int before)
{
    struct tnode *n = &d->n[i];
    int *first = parent >= 0 ? &d->n[parent].first : &d->first, *last = parent >= 0 ? &d->n[parent].last : &d->last;
    n->parent = parent, n->next = before, n->prev = before >= 0 ? d->n[before].prev : *last;
    if (n->prev >= 0)
        d->n[n->prev].next = i;
    else
        *first = i;
    if (before >= 0)
        d->n[before].prev = i;
    else
        *last = i;
    d->at_n = -1;
}

static void node_unlink(struct tvdata *d, int i)
{
    struct tnode *n = &d->n[i];
    int *first = n->parent >= 0 ? &d->n[n->parent].first : &d->first;
    int *last = n->parent >= 0 ? &d->n[n->parent].last : &d->last;
    if (n->prev >= 0)
        d->n[n->prev].next = n->next;
    else
        *first = n->next;
    if (n->next >= 0)
        d->n[n->next].prev = n->prev;
    else
        *last = n->prev;
    if (n->parent >= 0 && d->n[n->parent].first < 0)
        d->n[n->parent].expanded = d->n[n->parent].kids = 0;    /* (its last child: nothing to open) */
    d->at_n = -1;
}

AxNode ax_node_add(AxControl *c, AxNode parent, const char *text)
{
    return ax_node_insert(c, parent, -1, text);
}

AxNode ax_node_insert(AxControl *c, AxNode parent, AxNode before, const char *text)
{
    struct tvdata *d = tv(c);
    if (parent < 0)
        parent = -1;
    if (!d || (parent >= 0 && !ok(d, parent)) || (before >= 0 && (!ok(d, before) || d->n[before].parent != parent)))
        return -1;
    int i = 0;
    while (i < d->cap && d->n[i].used)
        i++;
    if (i == d->cap) {
        d->cap = d->cap ? d->cap * 2 : 32;
        d->n = realloc(d->n, (size_t)d->cap * sizeof(*d->n));
        memset(d->n + i, 0, (size_t)(d->cap - i) * sizeof(*d->n));
    }
    struct tnode *n = &d->n[i];
    memset(n, 0, sizeof(*n));
    n->serial = ++d->serial;
    n->used = 1, n->text = ax_strdup(text), n->first = n->last = n->image = n->sel_image = -1;
    node_link(d, i, parent, before >= 0 ? before : -1);
    d->count++;
    ax_invalidate(c);
    return i;
}

int ax_node_move(AxControl *c, AxNode i, AxNode parent, AxNode before)
{
    struct tvdata *d = tv(c);
    if (parent < 0)
        parent = -1;
    if (before < 0)
        before = -1;
    if (!d || !ok(d, i) || (parent >= 0 && !ok(d, parent)) || (before >= 0 && (!ok(d, before) || d->n[before].parent != parent)))
        return 0;
    if (before == i)                        /* (where it is) */
        return 1;
    for (int p = parent; p >= 0; p = d->n[p].parent)
        if (p == i)                         /* (into itself) */
            return 0;
    int from = d->n[i].parent, open = from >= 0 && d->n[from].expanded, kids = from >= 0 && d->n[from].kids;
    node_unlink(d, i);
    node_link(d, i, parent, before);
    if (from >= 0 && from == parent)        /* (its only child, back again) */
        d->n[from].expanded = open, d->n[from].kids = kids;
    ax_invalidate(c);
    return 1;
}

static void node_free(struct tvdata *d, int i)
{
    for (int k = d->n[i].first, nx; k >= 0; k = nx) {
        nx = d->n[k].next;
        node_free(d, k);
    }
    free(d->n[i].text);
    d->n[i].used = 0;
    d->count--;
}

void ax_node_delete(AxControl *c, AxNode i)
{
    struct tvdata *d = tv(c);
    if (!d || !ok(d, i))
        return;
    int to = d->n[i].parent;
    node_unlink(d, i);
    int sel_gone = 0;
    for (int p = d->sel; p >= 0; p = d->n[p].parent)
        if (p == i)
            sel_gone = 1;
    node_free(d, i);
    if (sel_gone) {
        d->sel = -1;
        if (to >= 0)
            tv_select(c, d, to, 1);
        else
            ax_fire(c, EV_CHANGE);          /* (none is) */
    }
    ax_invalidate(c);
}

void ax_nodes_clear(AxControl *c)
{
    struct tvdata *d = tv(c);
    if (!d)
        return;
    for (int i = 0; i < d->cap; i++)
        if (d->n[i].used)
            free(d->n[i].text), d->n[i].used = 0;
    d->first = d->last = d->sel = d->at_n = -1;
    d->top = d->count = 0;
    ax_invalidate(c);
}

const char *ax_node_text(const AxControl *c, AxNode i) { struct tvdata *d = tv(c); return d && ok(d, i) ? d->n[i].text : ""; }

void ax_node_set_text(AxControl *c, AxNode i, const char *s)
{
    struct tvdata *d = tv(c);
    if (d && ok(d, i)) {
        free(d->n[i].text);
        d->n[i].text = ax_strdup(s);
        ax_invalidate(c);
    }
}

AxNode ax_node_parent(const AxControl *c, AxNode i) { struct tvdata *d = tv(c); return d && ok(d, i) ? d->n[i].parent : -1; }

int ax_node_count(const AxControl *c, AxNode i)
{
    struct tvdata *d = tv(c);
    if (!d || (i >= 0 && !ok(d, i)))
        return 0;
    int n = 0;
    for (int k = i >= 0 ? d->n[i].first : d->first; k >= 0; k = d->n[k].next)
        n++;
    return n;
}

AxNode ax_node_child(const AxControl *c, AxNode i, int at)
{
    struct tvdata *d = tv(c);
    if (!d || (i >= 0 && !ok(d, i)))
        return -1;
    for (int k = i >= 0 ? d->n[i].first : d->first; k >= 0; k = d->n[k].next)
        if (at-- == 0)
            return k;
    return -1;
}

static int node_after(const struct tvdata *d, int i)
{
    if (d->n[i].first >= 0)
        return d->n[i].first;
    while (i >= 0 && d->n[i].next < 0)
        i = d->n[i].parent;
    return i >= 0 ? d->n[i].next : -1;
}

AxNode ax_node_near(const AxControl *c, AxNode i, int which)
{
    struct tvdata *d = tv(c);
    if (!d || (i >= 0 && !ok(d, i)))
        return -1;
    switch (which) {
    case AX_NNFIRST: return i >= 0 ? d->n[i].first : d->first;
    case AX_NNLAST: return i >= 0 ? d->n[i].last : d->last;
    case AX_NNNEXT: return i >= 0 ? d->n[i].next : -1;
    case AX_NNPREV: return i >= 0 ? d->n[i].prev : -1;
    case AX_NNAFTER: return i >= 0 ? node_after(d, i) : d->first;
    case AX_NNBEFORE:
        if (i < 0 || d->n[i].prev < 0)
            return i >= 0 ? d->n[i].parent : -1;
        for (i = d->n[i].prev; d->n[i].last >= 0;)
            i = d->n[i].last;
        return i;
    }
    return -1;
}

int ax_nodes_count(const AxControl *c) { struct tvdata *d = tv(c); return d ? d->count : 0; }

AxNode ax_node_at(const AxControl *c, int at)
{
    struct tvdata *d = tv(c);
    if (!d || at < 0 || at >= d->count)
        return -1;
    int k = 0, n = d->first;
    if (d->at_n >= 0 && d->at_i <= at)
        k = d->at_i, n = d->at_n;
    for (; k < at && n >= 0; k++)
        n = node_after(d, n);
    d->at_i = at, d->at_n = n;
    return n;
}

int ax_node_place(const AxControl *c, AxNode i)
{
    struct tvdata *d = tv(c);
    int k = 0;
    if (!d || !ok(d, i))
        return -1;
    if (d->at_n == i)
        return d->at_i;
    for (int n = d->first; n >= 0 && n != i; n = node_after(d, n))
        k++;
    return k;
}

void ax_node_set_has_children(AxControl *c, AxNode i, int on)
{
    struct tvdata *d = tv(c);
    if (d && ok(d, i)) {
        d->n[i].kids = on != 0;
        ax_invalidate(c);
    }
}

int ax_node_has_children(const AxControl *c, AxNode i) { struct tvdata *d = tv(c); return d && ok(d, i) && has_kids(d, i); }

void ax_node_set_selected_image(AxControl *c, AxNode i, int image)
{
    struct tvdata *d = tv(c);
    if (d && ok(d, i)) {
        d->n[i].sel_image = image;
        ax_invalidate(c);
    }
}

void ax_node_show(AxControl *c, AxNode i) { struct tvdata *d = tv(c); if (d && ok(d, i)) tv_show(c, d, i); }

AxNode ax_node_at_pos(AxControl *c, int x, int y)
{
    struct tvdata *d = tv(c);
    if (!d || x < 2 || y < 2 || x >= c->width - 2 || y >= c->height - 2)
        return -1;
    int part, at = ax_nat_hit(c, x, y, &part);
    if (at > -2)
        return ok(d, at) ? at : -1;
    tv_layout(c, d);
    int r = d->top + (y - 2) / tv_ih();
    return r < d->nvis && !(d->sb_on && x >= d->sb.x) ? d->vis[r] : -1;
}

AxNode ax_top_node(AxControl *c)
{
    struct tvdata *d = tv(c);
    if (!d)
        return -1;
    tv_layout(c, d);
    return d->top < d->nvis ? d->vis[d->top] : -1;
}

void ax_set_top_node(AxControl *c, AxNode i)
{
    struct tvdata *d = tv(c);
    if (!d || !ok(d, i))
        return;
    tv_show(c, d, i);
    d->top = row_of(d, i);
    ax_invalidate(c);
}

void ax_on_node_query(AxControl *c, AxNodeQueryEvent fn, void *data)
{
    struct tvdata *d = tv(c);
    if (d)
        d->query = fn, d->query_data = data;
}

void ax_node_expand(AxControl *c, AxNode i, int on) { struct tvdata *d = tv(c); if (d) tv_expand(c, d, i, on); }
int ax_node_expanded(const AxControl *c, AxNode i) { struct tvdata *d = tv(c); return d && ok(d, i) && d->n[i].expanded; }
void ax_node_select(AxControl *c, AxNode i) { struct tvdata *d = tv(c); if (d) tv_select(c, d, i, 0); }
AxNode ax_selected_node(const AxControl *c) { struct tvdata *d = tv(c); return d ? d->sel : -1; }
void ax_node_set_data(AxControl *c, AxNode i, intptr_t v) { struct tvdata *d = tv(c); if (d && ok(d, i)) d->n[i].data = v; }
intptr_t ax_node_data(const AxControl *c, AxNode i) { struct tvdata *d = tv(c); return d && ok(d, i) ? d->n[i].data : 0; }
AxNode ax_event_node(const AxControl *c) { struct tvdata *d = tv(c); return d ? d->evnode : -1; }

int ax_item_place(AxControl *c, int item, int sub, int part, int *x1, int *y1, int *x2, int *y2)
{
    struct lvdata *d = lv(c);
    struct tvdata *t = tv(c);
    int iw = 0, ih = 0, b[4], tx, shown = -1;
    *x1 = *y1 = *x2 = *y2 = 0;
    if (!(t ? ok(t, item) : d && item >= 0 && item < d->l.it.n && sub >= 0) || (sub > 0 && (!report(d) || sub >= d->cols.text.n)))
        return 0;
    if ((shown = ax_nat_place(c, item, t ? 0 : sub, part, b)) >= 0) {
        *x1 = b[0], *y1 = b[1], *x2 = b[2], *y2 = b[3];
        return shown;
    }
    int image = ax_item_image(c, item);
    if (c->images && image >= 0)
        ax_images_size(c->images, &iw, &ih);
    if (t) {
        int rows = tv_layout(c, t), r = row_of(t, item), rw = c->width - 4 - (t->sb_on ? ax_sb_size() : 0);
        if (r < 0)
            return 0;
        *x1 = 2, *x2 = 2 + rw, *y1 = 2 + (r - t->top) * tv_ih(), *y2 = *y1 + tv_ih();
        tx = 2 + depth_of(t, item) * TV_INDENT + TV_INDENT + 2;
        if (part == AX_IPICON || part == AX_IPSELECT)
            *x1 = tx;
        if (part == AX_IPLABEL)
            *x1 = tx + (iw ? iw + 4 : 0) - 2;
        if (part == AX_IPICON)
            *x2 = tx + iw;
        else if (part != AX_IPBOUNDS)
            *x2 = tx + (iw ? iw + 4 : 0) + ax_text_width(t->n[item].text) + 3;
        return r >= t->top && r < t->top + rows;
    }
    int rx, ry, rw, rh, rows = lv_layout(c, d, &rx, &ry, &rw, &rh), x = rx - (d->hsb_on ? d->hsb.pos : 0);
    *y1 = ry + (item - d->l.top) * lv_item_h(d), *y2 = *y1 + lv_item_h(d);
    *x1 = x, *x2 = x + (report(d) ? sections_total(&d->cols) : rw);
    if (sub > 0) {
        for (int k = 0; k < sub; k++)
            *x1 += d->cols.width[k];
        *x2 = *x1 + d->cols.width[sub];
    } else if (part != AX_IPBOUNDS) {
        short bw = 13, bh = 13;
        ax_look_size(AXP_CHECKBOX, 0, &bw, &bh);
        tx = x + 4 + (d->checks ? bw + 4 : 0);
        *x1 = part == AX_IPLABEL ? tx + (iw ? iw + 4 : 0) - 2 : tx;
        *x2 = part == AX_IPICON ? tx + iw : x + (report(d) ? d->cols.width[0] : rw);
    }
    return item >= d->l.top && item < d->l.top + rows;
}

int ax_ticked_item(const AxControl *c)
{
    struct lvdata *d = lv(c);
    return d && d->ticked < d->l.it.n ? d->ticked : -1;
}

int ax_item_image(const AxControl *c, int item)
{
    struct lvdata *d = lv(c);
    struct tvdata *t = tv(c);
    struct lvrow *r = d ? row_has(c, d, item) : NULL;
    if (r)
        return r->image - 1;
    return t && ok(t, item) ? t->n[item].image : -1;
}

void ax_set_item_image(AxControl *c, int item, int image)
{
    struct lvdata *d = lv(c);
    if (d && item >= 0 && item < d->l.it.n) {
        struct lvrow *r = row_of_item(d, item);
        if (r)
            r->image = image + 1;
        if (!d->l.asking)
            ax_invalidate(c);
        return;
    }
    struct tvdata *t = tv(c);
    if (t && ok(t, item)) {
        t->n[item].image = image;
        ax_invalidate(c);
    }
}

#ifdef _WIN32
/* ---- what Windows's own controls ask for (ax_nat.h) ---- */

void ax_view_facts(AxControl *c, struct nat_facts *f)
{
    if (c->kind == AX_TREEVIEW) {
        f->top = ((struct tvdata *)c->ud)->top, f->item_h = tv_ih();
        return;
    }
    struct lvdata *d = c->ud;
    f->nitems = d->l.it.n, f->index = d->l.index, f->anchor = d->l.anchor, f->top = d->l.top;
    f->multi = d->l.multi, f->view = d->style, f->checks = d->checks, f->row_sel = d->row_sel, f->grid = d->grid;
    f->columns_shown = report(d);
}

void ax_tree_top(AxControl *c, int top) { ((struct tvdata *)c->ud)->top = top; }

int axg_columns(AxControl *c)
{
    struct sections *s = sections_of(c);
    return !s ? 0 : s->text.n ? s->text.n : c->kind == AX_LISTVIEW;     /* (a report with none: one, as wide as it) */
}

void axg_column(AxControl *c, int i, struct nat_col *col)
{
    struct sections *s = sections_of(c);
    memset(col, 0, sizeof(*col));
    col->text = "", col->width = c->width - 4 - ax_sb_size(), col->image = -1;
    if (i < 0 || i >= s->text.n)
        return;
    col->text = s->text.s[i], col->width = s->width[i], col->sort = s->sort[i];
    col->align = s->align[i] == AX_TARIGHTJUSTIFY ? 1 : s->align[i] == AX_TACENTER ? 2 : 0;
    col->image = c->kind == AX_HEADERCONTROL && c->images ? s->more[i].image - 1 : -1;
}

int axg_column_fit(AxControl *c, int i, int width)
{
    struct sections *s = sections_of(c);
    return i >= 0 && i < s->text.n ? section_fit(s, i, width) : width;
}

int axg_column_quiet(AxControl *c, int i)
{
    struct sections *s = sections_of(c);
    return i >= 0 && i < s->text.n && s->more[i].quiet;
}

void axg_column_told(AxControl *c, int i, int width)
{
    struct sections *s = sections_of(c);
    if (i < 0 || i >= s->text.n)
        return;
    s->clicked = i;
    if (width >= 0)
        s->width[i] = width;
}

void axg_cell(AxControl *c, int row, int sub, struct nat_cell *out)
{
    struct lvdata *d = c->ud;
    memset(out, 0, sizeof(*out));
    out->text = "", out->image = out->ink = -1;
    if (row < 0 || row >= d->l.it.n)
        return;
    struct lvrow *r = row_has(c, d, row);
    out->text = sub > 0 ? sub_of(r, sub - 1) : d->l.virt ? d->l.vtext ? d->l.vtext : "" : d->l.it.s[row];
    out->image = r ? r->image - 1 : -1;
    out->checked = (d->l.it.fl[row] & AXI_CHECKED) != 0;
    int k = d->l.it.fl[row] >> AXI_INK_SHIFT;
    if (k && k <= d->l.nink) {
        uint32_t v = d->l.ink[k - 1];
        out->ink = (long)((v & 255) << 16 | (v & 0xFF00) | (v >> 16 & 255));
    }
}

void axg_cells_hint(AxControl *c, int first, int last)
{
    struct lvdata *d = c->ud;
    if (d->l.virt && first >= 0 && last < d->l.it.n && first <= last)
        lv_ask(c, AX_IQHINT, first, last, NULL);
}

int axg_nodes(AxControl *c, int *first, int *selected)
{
    struct tvdata *d = c->ud;
    *first = d->first, *selected = d->sel;
    return d->cap;
}

int axg_node(AxControl *c, int i, struct nat_node *out)
{
    struct tvdata *d = c->ud;
    if (!ok(d, i))
        return 0;
    struct tnode *n = &d->n[i];
    out->text = n->text, out->image = n->image, out->sel_image = n->sel_image, out->kids = has_kids(d, i);
    out->expanded = n->expanded, out->first = n->first, out->next = n->next, out->serial = n->serial;
    return 1;
}

int axg_node_row(AxControl *c, int node)
{
    tv_visible(c->ud);
    return node >= 0 ? row_of(c->ud, node) : -1;
}

int axg_row_node(AxControl *c, int row)
{
    struct tvdata *d = c->ud;
    tv_visible(d);
    return row >= 0 && row < d->nvis ? d->vis[row] : -1;
}

int axg_item_state(AxControl *c, int i) { return c->kind == AX_TREEVIEW ? tv_state(c, c->ud, i) : lv_state(c, c->ud, i); }

unsigned axg_images(AxControl *c, int *n, int *w, int *h)
{
    *n = *w = *h = 0;
    if (!c->images)
        return 0;
    ax_images_size(c->images, w, h);
    *n = ax_images_count(c->images);
    return (unsigned)(uintptr_t)c->images * 31u + ax_images_serial(c->images) + 1;
}

const uint32_t *axg_image(AxControl *c, int i)
{
    int w, h;
    return ax_images_pixels(c->images, i, &w, &h);
}
#endif
