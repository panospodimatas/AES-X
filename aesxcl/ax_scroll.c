/* AESXCL (A13): what scrolls -- a TScrollBox, and a form whose AutoScroll was asked for.  Its children are its own
 * objects, moved as it scrolls (their Left and Top as the VCL's: where they are now), and seen only within its view:
 * no AES clips an object to its parent, so a form with scroll boxes is drawn and searched box by box (ax_scroll_draw,
 * ax_scroll_find).  A box's bars are its own, at its right and bottom while they are needed; a form's are its
 * window's sliders (ax_form_scrollbar: none where the AES's windows have none).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "look.h"

struct ax_scroll {
    int fixed;                              /* AutoScroll False: Range alone says how far */
    struct scrolls {
        struct ax_sb sb;
        int off, range, need, on, inc;      /* Visible False; Range as set; what is there to see; its bar shown; Increment */
        AxControl *win;                     /* a form's: the window's slider */
    } d[2];                                 /* AX_HORIZONTAL, AX_VERTICAL */
    struct ax_sb *held;                     /* the bar the mouse holds */
};

static const struct ax_class ax_scrollbox_class;

static struct ax_scroll *of(const AxControl *c)
{
    return !c ? NULL : c->kind == AX_FORM ? (c->f ? c->f->scroll : NULL) : c->cls == &ax_scrollbox_class ? c->ud : NULL;
}

static struct scrolls *side(const AxControl *c, int vert)
{
    struct ax_scroll *s = of(c);
    return s ? &s->d[vert != 0] : NULL;
}

static void init(AxControl *c)
{
    struct ax_scroll *s = calloc(1, sizeof(*s));
    s->d[1].sb.vert = 1;
    c->ud = s;
}

static void fini(AxControl *c)
{
    free(c->ud);
    c->ud = NULL;
}

void ax_scroll_box(AxControl *panel)
{
    if (panel->cls && panel->cls->fini)
        panel->cls->fini(panel);
    panel->cls = &ax_scrollbox_class;
    init(panel);
    panel->tab_stop = 0;
    ax_set_bevel_outer(panel, AX_BVLOWERED);
}

/* the bars' room at its right and bottom */
void ax_scroll_bars_room(const AxControl *c, int *r, int *b)
{
    const struct ax_scroll *s = of(c);
    if (!s || c->kind == AX_FORM)
        return;
    if (s->d[1].on)
        *r += ax_sb_size();
    if (s->d[0].on)
        *b += ax_sb_size();
}

/* the children aligned are aligned in all there is to see, from where it is scrolled to */
void ax_scroll_origin(const AxControl *c, int *x, int *y, int *w, int *h)
{
    const struct ax_scroll *s = of(c);
    if (!s)
        return;
    *x -= s->d[0].sb.pos, *y -= s->d[1].sb.pos;
    if (s->d[0].range > *w && s->d[0].on)
        *w = s->d[0].range;
    if (s->d[1].range > *h && s->d[1].on)
        *h = s->d[1].range;
}

/* how far its children go, from the view's corner as if it were not scrolled */
static int extent(const AxControl *c, int vert, int x, int y)
{
    const struct ax_scroll *s = of(c);
    int most = 0;
    if (s->fixed)
        return s->d[vert].range;
    for (int i = 0; i < c->nkids; i++) {
        const AxControl *k = c->kids[i];
        if (AX_NONVISUAL(k->kind) || !k->visible || (k->align != AX_ALNONE && k->align != (vert ? AX_ALTOP : AX_ALLEFT)))
            continue;
        if (k->align == AX_ALNONE && (k->anchors & (vert ? AX_AKBOTTOM : AX_AKRIGHT)))      /* (it follows the edge) */
            continue;
        int e = vert ? k->top + k->height - y + s->d[1].sb.pos : k->left + k->width - x + s->d[0].sb.pos;
        if (e > most)
            most = e;
    }
    return most > s->d[vert].range ? most : s->d[vert].range;
}

static void shift(AxControl *c, int dx, int dy)
{
    for (int i = 0; i < c->nkids; i++)
        if (!AX_NONVISUAL(c->kids[i]->kind))
            c->kids[i]->left -= dx, c->kids[i]->top -= dy;
}

/* the bars wanted for its children where they are; what is past the end scrolled back */
void ax_scroll_layout(AxControl *c)
{
    struct ax_scroll *s = of(c);
    int x, y, w, h, was[2];
    if (!s)
        return;
    s->d[0].on = s->d[1].on = 0;
    ax_client_area(c, &x, &y, &w, &h);
    int room[2] = { w, h }, bar = c->kind == AX_FORM ? 0 : ax_sb_size();
    for (int v = 0; v < 2; v++)
        s->d[v].need = extent(c, v, x, y), was[v] = s->d[v].sb.pos;
    for (int pass = 0; pass < 2; pass++)    /* (a bar takes room: the other may be wanted then) */
        for (int v = 1; v >= 0; v--)
            if (!s->d[v].on && !s->d[v].off && s->d[v].need > room[v])
                s->d[v].on = 1, room[!v] -= bar;
    for (int v = 0; v < 2; v++) {
        struct scrolls *d = &s->d[v];
        d->sb.small = d->inc > 0 ? d->inc : 8;
        ax_sb_set(&d->sb, 0, d->on || d->off ? (d->need > room[v] ? d->need : room[v]) - 1 : room[v] - 1, room[v] > 0 ? room[v] : 1, d->sb.pos);
        if (d->win) {
            ax_set_min(d->win, 0), ax_set_max(d->win, d->sb.max), ax_set_page_size(d->win, d->sb.page);
            ax_set_small_change(d->win, d->sb.small), ax_set_position(d->win, d->sb.pos);
        }
    }
    if (s->d[0].sb.pos != was[0] || s->d[1].sb.pos != was[1])
        shift(c, s->d[0].sb.pos - was[0], s->d[1].sb.pos - was[1]);
}

/* scrolled there */
static void go(AxControl *c, int h, int v)
{
    struct ax_scroll *s = of(c);
    int to[2] = { h, v }, was[2] = { s->d[0].sb.pos, s->d[1].sb.pos };
    for (int i = 0; i < 2; i++) {
        int pm = ax_sb_posmax(&s->d[i].sb);
        s->d[i].sb.pos = to[i] < 0 ? 0 : to[i] > pm ? pm : to[i];
    }
    if (was[0] == s->d[0].sb.pos && was[1] == s->d[1].sb.pos)
        return;
    shift(c, s->d[0].sb.pos - was[0], s->d[1].sb.pos - was[1]);
    for (int i = 0; i < 2; i++)
        if (s->d[i].win && ax_position(s->d[i].win) != s->d[i].sb.pos)
            ax_set_position(s->d[i].win, s->d[i].sb.pos);
    if (c->form->f->tree && !c->form->f->dirty)
        ax_tree_sync(c->form);
    ax_invalidate(c);
}

/* ---- a form: the window's sliders ---------------------------------------------------------------------------- */

static void slid(AxControl *bar, void *data)
{
    AxControl *form = data;
    struct ax_scroll *s = of(form);
    if (s)
        go(form, s->d[0].win == bar ? ax_position(bar) : s->d[0].sb.pos, s->d[1].win == bar ? ax_position(bar) : s->d[1].sb.pos);
}

/* before its window opens: the sliders it needs */
void ax_scroll_open(AxControl *form)
{
    struct ax_scroll *s = of(form);
    if (!s)
        return;
    ax_scroll_layout(form);
    for (int v = 0; v < 2; v++)
        if (s->d[v].on && !s->d[v].win && (s->d[v].win = ax_form_scrollbar(form, v ? AX_SBVERTICAL : AX_SBHORIZONTAL)))
            ax_on_change(s->d[v].win, slid, form);
    ax_scroll_layout(form);
}

/* ---- the box ------------------------------------------------------------------------------------------------- */

static void place_bars(AxControl *c)
{
    struct ax_scroll *s = c->ud;
    int x, y, w, h, bar = ax_sb_size();
    ax_client_area(c, &x, &y, &w, &h);
    s->d[1].sb.x = (short)(x + w), s->d[1].sb.y = (short)y, s->d[1].sb.w = (short)bar, s->d[1].sb.h = (short)h;
    s->d[0].sb.x = (short)x, s->d[0].sb.y = (short)(y + h), s->d[0].sb.w = (short)w, s->d[0].sb.h = (short)bar;
    s->d[0].sb.disabled = s->d[1].sb.disabled = !ax_effectively_enabled(c);
    s->d[0].sb.hover = s->d[1].sb.hover = ax_is_hot(c);
}

static void draw(AxControl *c, short x, short y, short w, short h)
{
    struct ax_scroll *s = c->ud;
    ax_panel_draw(c, x, y, w, h);
    place_bars(c);
    for (int v = 0; v < 2; v++)
        if (s->d[v].on)
            ax_sb_draw(&s->d[v].sb, x, y);
}

static void mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct ax_scroll *s = c->ud;
    place_bars(c);
    if (ev == AXM_DOWN) {
        s->held = NULL;
        for (int v = 0; v < 2; v++)
            if (s->d[v].on && ax_sb_hit(&s->d[v].sb, x, y) != SBH_NONE)
                s->held = &s->d[v].sb;
    }
    if (!s->held)
        return;
    struct ax_sb *b = s->held;
    int was = b->pos, pressed = b->pressed;
    b->large = b->page;
    if (ax_sb_mouse(b, ev, x, y)) {
        int to = b->pos;
        b->pos = was;
        go(c, b->vert ? s->d[0].sb.pos : to, b->vert ? to : s->d[1].sb.pos);
    } else if (pressed != b->pressed)
        ax_invalidate(c);
    if (ev == AXM_UP)
        s->held = NULL;
}

static void wheel(AxControl *c, int lines, int ks)
{
    struct ax_scroll *s = c->ud;
    int by = lines * ax_line_height(), across = (ks & AX_SSSHIFT) || !s->d[1].on;
    go(c, s->d[0].sb.pos + (across ? by : 0), s->d[1].sb.pos + (across ? 0 : by));
}

static const struct ax_class ax_scrollbox_class = { init, fini, draw, mouse, NULL, wheel, NULL, 0 };

/* ---- drawing and finding: box by box ---------------------------------------------------------------------------- */

/* what of the screen its children are seen in; 0: it is not seen */
static int view(const AxControl *c, GRECT *r)
{
    int x, y, w, h;
    short ax, ay;
    for (const AxControl *p = c; p && p->kind != AX_FORM; p = p->parent)
        if (!p->visible)
            return 0;
    ax_client_area(c, &x, &y, &w, &h);
    ax_abs_xy((AxControl *)c, &ax, &ay);
    *r = (GRECT){ (short)(ax + x), (short)(ay + y), (short)w, (short)h };
    for (const AxControl *p = c->parent; p && p->kind != AX_FORM; p = p->parent)    /* (a box in a box) */
        if (of(p)) {
            GRECT o;
            if (!view(p, &o))
                return 0;
            short x1 = (short)(r->g_x + r->g_w), y1 = (short)(r->g_y + r->g_h), ox = (short)(o.g_x + o.g_w), oy = (short)(o.g_y + o.g_h);
            if (r->g_x < o.g_x) r->g_x = o.g_x;
            if (r->g_y < o.g_y) r->g_y = o.g_y;
            r->g_w = (short)((x1 < ox ? x1 : ox) - r->g_x), r->g_h = (short)((y1 < oy ? y1 : oy) - r->g_y);
            break;
        }
    return r->g_w > 0 && r->g_h > 0;
}

#define BOXES   32
struct cut {
    AxControl *c;
    short head, tail;
    int seen;
    GRECT r;
};

static int boxes(struct ax_form *f, struct cut *k)
{
    int n = 0;
    for (int i = 0; i < f->nobj && n < BOXES; i++)
        if (f->objctl[i]->cls == &ax_scrollbox_class && f->objctl[i]->nkids)
            k[n].c = f->objctl[i], k[n].seen = view(k[n].c, &k[n].r), n++;
    return n;
}

static void cut(struct ax_form *f, struct cut *k)
{
    OBJECT *o = &f->tree[k->c->obj];
    k->head = o->ob_head, k->tail = o->ob_tail;
    o->ob_head = o->ob_tail = NIL;
}

static void mend(struct ax_form *f, const struct cut *k)
{
    f->tree[k->c->obj].ob_head = k->head, f->tree[k->c->obj].ob_tail = k->tail;
}

/* a form's objects within a rectangle of the screen */
void ax_scroll_draw(AxControl *form, const GRECT *r)
{
    struct ax_form *f = form->f;
    struct cut k[BOXES];
    int n = boxes(f, k);
    for (int i = 0; i < n; i++)
        cut(f, &k[i]);
    objc_draw(f->tree, ROOT, AX_DEPTH, r->g_x, r->g_y, r->g_w, r->g_h);
    for (int i = 0; i < n; i++) {           /* (a box in a box comes after it) */
        mend(f, &k[i]);
        if (!k[i].seen)
            continue;
        GRECT v = k[i].r;
        short x1 = (short)(v.g_x + v.g_w), y1 = (short)(v.g_y + v.g_h), rx = (short)(r->g_x + r->g_w), ry = (short)(r->g_y + r->g_h);
        if (v.g_x < r->g_x) v.g_x = r->g_x;
        if (v.g_y < r->g_y) v.g_y = r->g_y;
        v.g_w = (short)((x1 < rx ? x1 : rx) - v.g_x), v.g_h = (short)((y1 < ry ? y1 : ry) - v.g_y);
        if (v.g_w > 0 && v.g_h > 0)
            objc_draw(f->tree, k[i].c->obj, AX_DEPTH, v.g_x, v.g_y, v.g_w, v.g_h);
    }
}

/* the object there: a box's children only in its view */
short ax_scroll_find(AxControl *form, short x, short y)
{
    struct ax_form *f = form->f;
    struct cut k[BOXES];
    int n = boxes(f, k);
    for (int i = 0; i < n; i++)
        if (k[i].seen && x >= k[i].r.g_x && y >= k[i].r.g_y && x < k[i].r.g_x + k[i].r.g_w && y < k[i].r.g_y + k[i].r.g_h)
            k[i].c = NULL;                  /* (as it is) */
        else
            cut(f, &k[i]);
    short obj = objc_find(f->tree, ROOT, AX_DEPTH, x, y);
    for (int i = 0; i < n; i++)
        if (k[i].c)
            mend(f, &k[i]);
    return obj;
}

/* all of it within the views it is in: a component with a window of the system's own is shown only then */
int ax_scroll_shows(AxControl *c)
{
    for (AxControl *p = c->parent; p && p->kind != AX_FORM; p = p->parent)
        if (of(p)) {
            GRECT r;
            short x, y;
            if (!view(p, &r))
                return 0;
            ax_abs_xy(c, &x, &y);
            return x >= r.g_x && y >= r.g_y && x + c->width <= r.g_x + r.g_w && y + c->height <= r.g_y + r.g_h;
        }
    return 1;
}

/* ---- the calls ------------------------------------------------------------------------------------------------- */

void ax_set_auto_scroll(AxControl *c, int on)
{
    if (c && c->kind == AX_FORM && !c->f->scroll) {
        if (!on)
            return;
        c->f->scroll = calloc(1, sizeof(struct ax_scroll));
        c->f->scroll->d[1].sb.vert = 1;
    }
    struct ax_scroll *s = of(c);
    if (s) {
        s->fixed = !on;
        ax_changed(c);
    }
}

int ax_auto_scroll(const AxControl *c) { struct ax_scroll *s = of(c); return s && !s->fixed; }

/* (its controls may have changed since it was laid out) */
static struct scrolls *now(const AxControl *c, int vert)
{
    if (of(c))
        ax_realign((AxControl *)c);
    return side(c, vert);
}

int ax_scroll_pos(const AxControl *c, int vert) { struct scrolls *d = now(c, vert); return d ? d->sb.pos : 0; }

void ax_set_scroll_pos(AxControl *c, int vert, int pos)
{
    struct ax_scroll *s = of(c);
    if (!s)
        return;
    ax_scroll_layout(c);
    go(c, vert ? s->d[0].sb.pos : pos, vert ? pos : s->d[1].sb.pos);
}

int ax_scroll_range(const AxControl *c, int vert)
{
    struct ax_scroll *s = of(c);
    int x, y, w, h;
    if (!s)
        return 0;
    now(c, vert);
    ax_client_area(c, &x, &y, &w, &h);
    return extent(c, vert != 0, x, y);
}

void ax_set_scroll_range(AxControl *c, int vert, int range)
{
    if (c && c->kind == AX_FORM && !of(c) && range > 0)
        ax_set_auto_scroll(c, 1);
    struct scrolls *d = side(c, vert);
    if (d) {
        d->range = range < 0 ? 0 : range;
        ax_changed(c);
    }
}

int ax_scroll_visible(const AxControl *c, int vert) { struct scrolls *d = side(c, vert); return !d || !d->off; }
int ax_scroll_shown(const AxControl *c, int vert) { struct scrolls *d = now(c, vert); return d && d->on; }

void ax_set_scroll_visible(AxControl *c, int vert, int on)
{
    struct scrolls *d = side(c, vert);
    if (d) {
        d->off = !on;
        ax_changed(c);
    }
}

int ax_scroll_increment(const AxControl *c, int vert) { struct scrolls *d = side(c, vert); return d && d->inc ? d->inc : 8; }

void ax_set_scroll_increment(AxControl *c, int vert, int n)
{
    struct scrolls *d = side(c, vert);
    if (d)
        d->inc = n, d->sb.small = n > 0 ? n : 8;
}

void ax_scroll_in_view(AxControl *c)
{
    if (!c)
        return;
    int left = 0, top = 0, w = c->width, h = c->height;
    for (AxControl *k = c, *p = c->parent; p; k = p, p = p->parent) {
        left += k->left, top += k->top;
        struct ax_scroll *s = of(p);
        if (!s)
            continue;
        int x, y, vw, vh, dx = 0, dy = 0;
        ax_client_area(p, &x, &y, &vw, &vh);
        if (left + w > x + vw)
            dx = left + w - x - vw;
        if (left - dx < x)
            dx = left - x;
        if (top + h > y + vh)
            dy = top + h - y - vh;
        if (top - dy < y)
            dy = top - y;
        int px = s->d[0].sb.pos, py = s->d[1].sb.pos;
        if (dx || dy)
            go(p, px + dx, py + dy);
        left -= s->d[0].sb.pos - px, top -= s->d[1].sb.pos - py;
    }
}

void ax_scroll_free(AxControl *form)
{
    free(form->f->scroll);
    form->f->scroll = NULL;
}
