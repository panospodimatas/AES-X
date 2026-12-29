/* AESXCL: MDI (A13 V7) -- a form with other forms in it, Delphi's fsMDIForm and fsMDIChild, VB6's MDIForm and MDIChild.
 *
 * The AES has no windows in windows.  A child's is AESXCL's own: a handle of its own (AX_MDIH up) that the calls of
 * the window library (ax_int.h: wind_get is axw_get, ...) answer for, inside the client of the frame's real window --
 * its rectangle list the frame's less the children over it, its title, borders and buttons drawn here in the theme's
 * colours, the mouse on them handled here.  To the rest of AESXCL a child is a form with an open window.
 *
 * A child's Left and Top (WF_CURRXYWH too) are its frame's client's, as VB6's and Delphi's are; its work area and its
 * rectangles are the screen's, as every window's.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define AX_MDI_C                            /* (the AES's own calls here, not ax_int.h's) */
#include "ax_int.h"
#include "look.h"

#define AX_MDIH     0x6000
#define KIDS        64

struct ax_mdikid {
    AxControl *form;
    struct ax_mdi *m;
    short h;
    int x, y, w, ht;                /* its window, in the client */
    int rx, ry, rw, rht;            /* and as it is when neither minimized nor maximized */
    int state;                      /* AX_WS* */
    int slot;                       /* minimized: its place at the client's bottom */
    int held;                       /* its form's painting held (hold) */
    int pressed;                    /* the button of its title held down with the mouse on it (P_*) */
    OBJECT ob;                      /* its frame, as an object the AES draws */
    USERBLK ub;
};

struct ax_mdi {
    AxControl *form;                /* the frame */
    AxControl *pane, *client, *bar[2];      /* its client: the children's place, and its scroll bars */
    struct ax_mdikid *z[KIDS];      /* the open ones, the top one first */
    struct ax_mdikid *ord[KIDS];    /* and as they were opened */
    int n;
    int own;                        /* the keys go to a control of the frame's own */
    int hold;                       /* nothing drawn: all of it is after */
    int pos[2];                     /* where the bars were last */
    int cascade;                    /* the next child's place */
    int late;                       /* the bars, the window list: to be brought up to date (ax_mdi_idle) */
    int last[4];                    /* the client's place when the children were last fitted to it */
};

static struct ax_mdikid *g_kid[KIDS];
static int g_in_item;

enum { P_NONE, P_WORK = 16, P_TITLE, P_CLOSE, P_MAX, P_MIN };       /* 1-15: the edges, bits */
enum { E_LEFT = 1, E_RIGHT = 2, E_TOP = 4, E_BOTTOM = 8 };

static struct ax_mdikid *kid_of(short h)
{
    return h >= AX_MDIH && h < AX_MDIH + KIDS ? g_kid[h - AX_MDIH] : NULL;
}

static struct ax_mdikid *kid_form(const AxControl *form)
{
    return form && form->f ? kid_of(form->f->whandle) : NULL;
}

/* ---- the frame's parts ------------------------------------------------------------------------------------- */

static int title_height(void) { return ax_line_height() + 6; }

static int border_of(const AxControl *form)
{
    int b = form->f->border_style;
    return b == AX_BSNONE ? 0 : b == AX_BSSIZEABLE || b == AX_BSSIZETOOLWIN ? 4 : 2;
}

/* what its window's frame takes of a child's size */
int ax_mdi_frame_size(const AxControl *form, int *w, int *h)
{
    if (form->f->style != AX_FSMDICHILD)
        return 0;
    int b = border_of(form);
    *w = 2 * b, *h = 2 * b + (b ? title_height() : 0);
    return 1;
}

static int least_width(void) { return 3 * title_height() + 60; }

/* the client, on the screen */
static int client_at(const struct ax_mdi *m, GRECT *r)
{
    short x, y, w, h;
    if (!m->form->f->whandle || !m->client)
        return 0;
    wind_get(m->form->f->whandle, WF_WORKXYWH, &x, &y, &w, &h);
    for (const AxControl *c = m->client; c && c != m->form; c = c->parent)
        x = (short)(x + c->left), y = (short)(y + c->top);
    r->g_x = x, r->g_y = y, r->g_w = (short)m->client->width, r->g_h = (short)m->client->height;
    return r->g_w > 0 && r->g_h > 0;
}

static void outer_at(const struct ax_mdikid *k, GRECT *r)
{
    GRECT c = { 0, 0, 0, 0 };
    client_at(k->m, &c);
    r->g_x = (short)(c.g_x + k->x), r->g_y = (short)(c.g_y + k->y), r->g_w = (short)k->w, r->g_h = (short)k->ht;
}

static void work_at(const struct ax_mdikid *k, GRECT *r)
{
    int b = border_of(k->form), t = b ? title_height() : 0;
    outer_at(k, r);
    r->g_x = (short)(r->g_x + b), r->g_y = (short)(r->g_y + b + t);
    r->g_w = (short)(k->state == AX_WSMINIMIZED || r->g_w < 2 * b ? 0 : r->g_w - 2 * b);
    r->g_h = (short)(k->state == AX_WSMINIMIZED || r->g_h < 2 * b + t ? 0 : r->g_h - 2 * b - t);
}

static int in(const GRECT *r, int x, int y)
{
    return x >= r->g_x && y >= r->g_y && x < r->g_x + r->g_w && y < r->g_y + r->g_h;
}

static int inter(const GRECT *a, const GRECT *b, GRECT *r)
{
    int x0 = a->g_x > b->g_x ? a->g_x : b->g_x, y0 = a->g_y > b->g_y ? a->g_y : b->g_y;
    int x1 = a->g_x + a->g_w < b->g_x + b->g_w ? a->g_x + a->g_w : b->g_x + b->g_w;
    int y1 = a->g_y + a->g_h < b->g_y + b->g_h ? a->g_y + a->g_h : b->g_y + b->g_h;
    r->g_x = (short)x0, r->g_y = (short)y0, r->g_w = (short)(x1 > x0 ? x1 - x0 : 0), r->g_h = (short)(y1 > y0 ? y1 - y0 : 0);
    return x1 > x0 && y1 > y0;
}

static void join(GRECT *a, const GRECT *b)
{
    int x1 = a->g_x + a->g_w, y1 = a->g_y + a->g_h, bx = b->g_x + b->g_w, by = b->g_y + b->g_h;
    a->g_x = a->g_x < b->g_x ? a->g_x : b->g_x, a->g_y = a->g_y < b->g_y ? a->g_y : b->g_y;
    a->g_w = (short)((x1 > bx ? x1 : bx) - a->g_x), a->g_h = (short)((y1 > by ? y1 : by) - a->g_y);
}

/* ---- rectangle lists ------------------------------------------------------------------------------------------ */

struct rects { GRECT *r; int n, cap; };

static void put(struct rects *l, int x, int y, int w, int h)
{
    if (w <= 0 || h <= 0)
        return;
    if (l->n == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 32;
        l->r = realloc(l->r, (size_t)l->cap * sizeof(*l->r));
    }
    l->r[l->n].g_x = (short)x, l->r[l->n].g_y = (short)y, l->r[l->n].g_w = (short)w, l->r[l->n].g_h = (short)h;
    l->n++;
}

/* l without what of it is in r */
static void less(struct rects *l, const GRECT *r)
{
    int n = l->n;
    for (int i = 0; i < n; i++) {
        GRECT a = l->r[i], c;
        if (!inter(&a, r, &c))
            continue;
        l->r[i].g_w = 0;                    /* (taken out below) */
        put(l, a.g_x, a.g_y, a.g_w, c.g_y - a.g_y);
        put(l, a.g_x, c.g_y + c.g_h, a.g_w, a.g_y + a.g_h - c.g_y - c.g_h);
        put(l, a.g_x, c.g_y, c.g_x - a.g_x, c.g_h);
        put(l, c.g_x + c.g_w, c.g_y, a.g_x + a.g_w - c.g_x - c.g_w, c.g_h);
    }
    int k = 0;
    for (int i = 0; i < l->n; i++)
        if (l->r[i].g_w > 0)
            l->r[k++] = l->r[i];
    l->n = k;
}

/* the frame's window's, as the AES has them */
static void window_rects(struct rects *l, const struct ax_mdi *m, const GRECT *within)
{
    short h = m->form->f->whandle, x, y, w, ht;
    l->n = 0;
    if (!h)
        return;
    wind_get(h, WF_FIRSTXYWH, &x, &y, &w, &ht);
    while (w > 0 && ht > 0) {
        GRECT a = { x, y, w, ht }, c;
        if (!within)
            put(l, x, y, w, ht);
        else if (inter(&a, within, &c))
            put(l, c.g_x, c.g_y, c.g_w, c.g_h);
        wind_get(h, WF_NEXTXYWH, &x, &y, &w, &ht);
    }
}

/* the part of a child's window (work: of its work area) that shows */
static void kid_rects(struct rects *l, const struct ax_mdikid *k, int work)
{
    GRECT c, r, a;
    l->n = 0;
    if (work)
        work_at(k, &r);
    else
        outer_at(k, &r);
    if (!client_at(k->m, &c) || !inter(&r, &c, &a))
        return;
    window_rects(l, k->m, &a);
    for (int i = 0; i < k->m->n && k->m->z[i] != k; i++) {
        outer_at(k->m->z[i], &r);
        less(l, &r);
    }
}

static void frame_rects(struct rects *l, const struct ax_mdi *m)
{
    GRECT c, r, a;
    window_rects(l, m, NULL);
    if (!client_at(m, &c))
        return;
    for (int i = 0; i < m->n; i++) {
        outer_at(m->z[i], &r);
        if (inter(&r, &c, &a))
            less(l, &a);
    }
}

/* a control's part of a child's window that shows, for one with a window of the system's own (TCodeEdit on Windows):
 * r[0..n-1] in its own coordinates; -1 all of it, or the form is not a child */
int ax_mdi_shows(const AxControl *c, int x, int y, int w, int h, GRECT *r, int max)
{
    static struct rects l;
    const struct ax_mdikid *k = c ? kid_form(c->form) : NULL;
    if (!k)
        return -1;
    GRECT all = { (short)x, (short)y, (short)w, (short)h }, a;
    int n = 0;
    long area = 0;
    kid_rects(&l, k, 1);
    for (int i = 0; i < l.n && n < max; i++)
        if (inter(&l.r[i], &all, &a)) {
            area += (long)a.g_w * a.g_h;
            r[n].g_x = (short)(a.g_x - x), r[n].g_y = (short)(a.g_y - y), r[n].g_w = a.g_w, r[n++].g_h = a.g_h;
        }
    return area == (long)w * h ? -1 : n;
}

/* ---- drawing -------------------------------------------------------------------------------------------------- */

/* the title's buttons from the right: the place of one (P_CLOSE, P_MAX, P_MIN) in the window; 0 it has none */
static int button_at(const struct ax_mdikid *k, int part, int *x, int *y, int *s)
{
    int b = border_of(k->form), t = title_height();
    short kind = ax_wkind(k->form->f->border_style);
    int has[3] = { (kind & CLOSER) != 0, (kind & FULLER) != 0, (kind & SMALLER) != 0 };
    int i = part - P_CLOSE;
    if (!b || i < 0 || i > 2 || !has[i])
        return 0;
    *s = t - 4;
    *x = k->w - b - 2 - *s, *y = b + 2;
    for (int j = 0; j < i; j++)
        if (has[j])
            *x -= *s + 1;
    return 1;
}

static void sign(const struct ax_mdikid *k, int part, short x, short y, short s)
{
    int down = k->pressed == part;
    short pen = ax_pen(down ? TC_BUTTON_SELECTED_TEXT : TC_BUTTON_TEXT);
    ax_fill(x, y, s, s, ax_pen(down ? TC_BUTTON_SELECTED : TC_BUTTON));
    ax_frame(x, y, s, s, ax_pen(TC_BUTTON_FRAME));
    short in = (short)(s / 4 + 1), a = (short)(s - 2 * in);
    if (a < 5)
        in = (short)((s - 5) / 2), a = (short)(s - 2 * in);
    x = (short)(x + in), y = (short)(y + in);
    if (part == P_CLOSE) {
        for (short i = 0; i < a; i++) {
            ax_fill((short)(x + i - (i ? 1 : 0)), (short)(y + i), 2, 1, pen);
            ax_fill((short)(x + a - 1 - i), (short)(y + i), (short)(i < a - 1 ? 2 : 1), 1, pen);
        }
    } else if (part == P_MIN && k->state != AX_WSMINIMIZED) {
        ax_fill(x, (short)(y + a - 2), a, 2, pen);
    } else if (k->state == AX_WSNORMAL || (part == P_MAX && k->state == AX_WSMINIMIZED)) {
        ax_frame(x, y, a, a, pen);
        ax_fill(x, y, a, 2, pen);
    } else {                                /* back to its own size: two windows */
        short q = (short)(a - a / 3);
        ax_frame((short)(x + a - q), y, q, q, pen);
        ax_fill(x, (short)(y + a - q), q, q, ax_pen(TC_BUTTON));
        ax_frame(x, (short)(y + a - q), q, q, pen);
    }
}

static short frame_draw(PARMBLK *pb)
{
    const struct ax_mdikid *k = (const struct ax_mdikid *)(intptr_t)pb->pb_parm;
    short x = pb->pb_x, y = pb->pb_y, w = pb->pb_w, h = pb->pb_h, b = (short)border_of(k->form);
    int t = title_height(), top = k->m->z[0] == k;
    if (!b)
        return 0;
    ax_frame(x, y, w, h, ax_pen(TC_WINDOW_FRAME));
    if (b > 1) {                            /* the border: four strips, what is within is the form's own */
        short pen = ax_pen(TC_PAPER);
        ax_fill((short)(x + 1), (short)(y + 1), (short)(w - 2), (short)(b - 1), pen);
        ax_fill((short)(x + 1), (short)(y + h - b), (short)(w - 2), (short)(b - 1), pen);
        ax_fill((short)(x + 1), (short)(y + b), (short)(b - 1), (short)(h - 2 * b), pen);
        ax_fill((short)(x + w - b), (short)(y + b), (short)(b - 1), (short)(h - 2 * b), pen);
    }
    ax_fill((short)(x + b), (short)(y + b), (short)(w - 2 * b), (short)t, ax_pen(top ? TC_TITLE_ACTIVE : TC_TITLE_INACTIVE));
    int right = w - b;
    for (int p = P_CLOSE; p <= P_MIN; p++) {
        int bx, by, s;
        if (button_at(k, p, &bx, &by, &s)) {
            sign(k, p, (short)(x + bx), (short)(y + by), (short)s);
            right = bx;
        }
    }
    ax_clip_push((short)(x + b + 5), (short)(y + b), (short)(right - b - 9), (short)t);
    ax_draw_text_in((short)(x + b + 5), (short)(y + b), (short)(right - b - 9), (short)t,
                    k->form->shown ? k->form->shown : "", ax_pen(TC_TITLE_TEXT), AX_TALEFTJUSTIFY);
    ax_clip_pop();
    return 0;
}

/* a child's frame drawn, within clip */
static void paint_frame(struct ax_mdikid *k, const GRECT *clip)
{
    static struct rects l;
    GRECT o, w, a;
    if (!border_of(k->form))
        return;
    outer_at(k, &o), work_at(k, &w);
    memset(&k->ob, 0, sizeof(k->ob));
    k->ob.ob_next = k->ob.ob_head = k->ob.ob_tail = NIL;
    k->ob.ob_type = G_USERDEF, k->ob.ob_flags = OF_LASTOB;
    k->ub.ub_code = frame_draw, k->ub.ub_parm = (intptr_t)k;
    k->ob.ob_spec.userblk = &k->ub;
    k->ob.ob_x = o.g_x, k->ob.ob_y = o.g_y, k->ob.ob_width = o.g_w, k->ob.ob_height = o.g_h;
    wind_update(BEG_UPDATE);
    kid_rects(&l, k, 0);
    if (w.g_w > 0 && w.g_h > 0)
        less(&l, &w);
    for (int i = 0; i < l.n; i++)
        if (!clip)
            objc_draw(&k->ob, ROOT, 0, l.r[i].g_x, l.r[i].g_y, l.r[i].g_w, l.r[i].g_h);
        else if (inter(&l.r[i], clip, &a))
            objc_draw(&k->ob, ROOT, 0, a.g_x, a.g_y, a.g_w, a.g_h);
    wind_update(END_UPDATE);
}

static void fit(struct ax_mdi *m);

/* the children sized one after the other: nothing drawn until the last is (the caller draws it all then) */
static void hold(struct ax_mdi *m, int on)
{
    if (on)
        m->hold++;
    else
        m->hold--;
    for (int i = 0; i < m->n; i++) {
        struct ax_mdikid *k = m->z[i];
        if (on && !k->held)
            k->held = 1, k->form->f->locked++;
        else if (!on && !m->hold && k->held) {
            k->held = 0;
            if (--k->form->f->locked == 0)
                k->form->f->pending = 0;
        }
    }
}

/* the frame was painted (clip NULL: all that is its own; its children stay as they are on the screen, unless their
 * place is another now): its children there */
void ax_mdi_painted(AxControl *form, const GRECT *clip)
{
    struct ax_mdi *m = form->f->mdi;
    if (!m || !m->client || m->hold)
        return;
    if (!clip) {
        fit(m);
        return;
    }
    GRECT c, a, r;
    if (!client_at(m, &c) || !inter(&c, clip, &a))
        return;
    struct ax_mdikid *z[KIDS];
    int n = m->n;
    memcpy(z, m->z, sizeof(z));
    for (int i = 0; i < n; i++) {
        outer_at(z[i], &r);
        if (!inter(&r, &a, &r))
            continue;
        paint_frame(z[i], &a);
        work_at(z[i], &r);
        if (z[i]->state != AX_WSMINIMIZED && inter(&r, &a, &r))
            ax_form_paint(z[i]->form, &r);
    }
}

/* a part of the client drawn again (NULL: all), its children too */
static void redraw(struct ax_mdi *m, const GRECT *r)
{
    GRECT c, a;
    if (m->hold || !client_at(m, &c))
        return;
    if (!r)
        ax_form_paint(m->form, &c);
    else if (inter(&c, r, &a))
        ax_form_paint(m->form, &a);
}

/* the client's own: the workspace behind the children */
static void client_draw(AxControl *c, short x, short y, short w, short h)
{
    const AxControl *form = c->form;
    ax_fill(x, y, w, h, form->own_back && form->back_color != AX_CLNONE ? ax_rgb_pen(form->back_color)
                                                                         : ax_pen(TC_SCROLL_TROUGH));
}

static const struct ax_class client_class = { NULL, NULL, client_draw, NULL, NULL, NULL, NULL, 0 };

int ax_mdi_part(const AxControl *c)
{
    return c && c->parent && c->parent->variant == VAR_MDI;
}

/* ---- the children's places ------------------------------------------------------------------------------------ */

static void send_size(struct ax_mdikid *k, int x, int y, int w, int h)
{
    short m[8] = { WM_SIZED, 0, 0, k->h, (short)x, (short)y, (short)w, (short)h };
    ax_form_message(m);
}

/* its window somewhere else: what it leaves and where it comes drawn (inside: its form too) */
static void put_at(struct ax_mdikid *k, int x, int y, int w, int h, int inside)
{
    GRECT was, now;
    if (k->x == x && k->y == y && k->w == w && k->ht == h)
        return;
    outer_at(k, &was);
    k->x = x, k->y = y, k->w = w, k->ht = h;
    outer_at(k, &now);
    if (k->state == AX_WSNORMAL)
        k->rx = x, k->ry = y, k->rw = w, k->rht = h;
    k->m->late = 1;
    ax_trace("mdi %s at %d,%d %dx%d", ax_trace_name(k->form), x, y, w, h);
    k->form->f->locked += !inside;          /* (it is painted by who sized it) */
    GRECT a;
    if (inter(&was, &now, &a)) {
        join(&was, &now);
        redraw(k->m, &was);
    } else {
        redraw(k->m, &was);
        redraw(k->m, &now);
    }
    if (!inside) {
        k->form->f->locked--;
        if (!k->form->f->locked)
            k->form->f->pending = 0;
    }
}

/* a minimized one's place: along the client's bottom, from the left, then the row above */
static void slot_at(const struct ax_mdikid *k, int *x, int *y, int *w, int *h)
{
    int fw, fh, cw = k->m->client->width, ch = k->m->client->height;
    ax_mdi_frame_size(k->form, &fw, &fh);
    *w = least_width() + 40, *h = fh;
    int row = cw / (*w + 2) > 0 ? cw / (*w + 2) : 1;
    *x = (k->slot % row) * (*w + 2), *y = ch - (k->slot / row + 1) * (*h + 2);
}

static int free_slot(const struct ax_mdi *m)
{
    for (int s = 0;; s++) {
        int used = 0;
        for (int i = 0; i < m->n; i++)
            used |= m->z[i]->state == AX_WSMINIMIZED && m->z[i]->slot == s;
        if (!used)
            return s;
    }
}

static void set_state(struct ax_mdikid *k, int state)
{
    struct ax_mdi *m = k->m;
    int was = k->state;
    if (state == was)
        return;
    if (state == AX_WSMAXIMIZED)            /* one at a time: the others are as they were under it */
        for (int i = 0; i < m->n; i++)
            if (m->z[i] != k && m->z[i]->state == AX_WSMAXIMIZED)
                set_state(m->z[i], AX_WSNORMAL);
    if (state == AX_WSMINIMIZED)
        k->slot = free_slot(m);
    k->state = state;
    ax_trace("mdi %s %s", ax_trace_name(k->form), state == AX_WSNORMAL ? "normal" : state == AX_WSMINIMIZED ? "minimized" : "maximized");
    m->late = 1;
    if (state == AX_WSMINIMIZED) {
        int x, y, w, h;
        ax_native_sync(k->form, 0);
        slot_at(k, &x, &y, &w, &h);
        put_at(k, x, y, w, h, 1);
        ax_fire(k->form, EV_RESIZE);
    } else if (state == AX_WSMAXIMIZED) {
        send_size(k, 0, 0, m->client->width, m->client->height);
    } else {
        send_size(k, k->rx, k->ry, k->rw, k->rht);
    }
}

/* ---- the scroll bars: a child past the client's edge ----------------------------------------------------------- */

static void bars(struct ax_mdi *m)
{
    int lo[2] = { 0, 0 }, hi[2] = { 0, 0 }, full = 0, need[2] = { 0, 0 };
    if (!m->client || !m->form->f->whandle)
        return;
    for (int i = 0; i < m->n; i++) {
        const struct ax_mdikid *k = m->z[i];
        full |= k->state == AX_WSMAXIMIZED;
        if (k->state != AX_WSNORMAL)
            continue;
        lo[0] = k->x < lo[0] ? k->x : lo[0], lo[1] = k->y < lo[1] ? k->y : lo[1];
        hi[0] = k->x + k->w > hi[0] ? k->x + k->w : hi[0], hi[1] = k->y + k->ht > hi[1] ? k->y + k->ht : hi[1];
    }
    int room[2] = { m->pane->width, m->pane->height }, sb = ax_sb_size();
    for (int pass = 0; pass < 2 && !full; pass++)
        for (int i = 0; i < 2; i++)
            if (!need[i] && (lo[i] < 0 || hi[i] > room[i]))
                need[i] = 1, room[!i] -= sb;
    int changed = 0;
    for (int i = 0; i < 2; i++) {
        AxControl *b = m->bar[i];
        changed |= b->visible != need[i];
        b->visible = need[i];
        if (!need[i])
            continue;
        int most = hi[i] > room[i] ? hi[i] : room[i];
        struct ax_sb *s = b->ud;
        ax_sb_set(s, 0, most - lo[i] - 1, room[i], -lo[i]);
        s->small = 16, s->large = room[i] > 32 ? room[i] - 16 : 16;
        m->pos[i] = s->pos;
        if (!changed)
            ax_invalidate(b);
    }
    if (changed) {
        ax_realign(m->form);
        ax_tree_sync(m->form);
        fit(m);
        GRECT r;
        short x, y, w, h;
        wind_get(m->form->f->whandle, WF_WORKXYWH, &x, &y, &w, &h);
        r.g_x = (short)(x + m->pane->left), r.g_y = (short)(y + m->pane->top);
        r.g_w = (short)m->pane->width, r.g_h = (short)m->pane->height;
        if (!m->hold)
            ax_form_paint(m->form, &r);
    }
}

static void bar_moved(AxControl *b, void *data)
{
    struct ax_mdi *m = data;
    int i = b == m->bar[1], d = m->pos[i] - ((struct ax_sb *)b->ud)->pos;
    m->pos[i] -= d;
    m->late = 1;
    if (!d)
        return;
    for (int j = 0; j < m->n; j++) {
        struct ax_mdikid *k = m->z[j];
        if (i)
            k->ry += d;
        else
            k->rx += d;
        if (k->state == AX_WSNORMAL)
            k->x = k->form->left = k->rx, k->y = k->form->top = k->ry;
    }
    redraw(m, NULL);
}

/* the client has another size, or is elsewhere in the frame: a maximized child fills it, the minimized ones are at
 * its bottom */
static void fit(struct ax_mdi *m)
{
    int at[4] = { m->pane->left + m->client->left, m->pane->top + m->client->top, m->client->width, m->client->height };
    if (!memcmp(at, m->last, sizeof(at)))
        return;
    memcpy(m->last, at, sizeof(at));
    hold(m, 1);
    for (int i = 0; i < m->n; i++) {
        struct ax_mdikid *k = m->z[i];
        int x, y, w, h;
        if (k->state == AX_WSMAXIMIZED)
            send_size(k, 0, 0, at[2], at[3]);
        else if (k->state == AX_WSMINIMIZED) {
            slot_at(k, &x, &y, &w, &h);
            put_at(k, x, y, w, h, 1);
        }
    }
    hold(m, 0);
    m->late = 1;
    redraw(m, NULL);
}

/* ---- the menus: the active child's in the place of the frame's; the window list ------------------------------------ */

static void item_clicked(AxControl *c, void *data)
{
    const struct ax_mdikid *kid = kid_form(c->form);
    struct ax_mdi *m = kid ? kid->m : c->form->f->mdi;
    AxControl **item = c->form->f->winitem;
    (void)data;
    g_in_item++;
    for (int i = 0; m && item && i < m->n; i++)
        if (item[i + 1] == c) {
            ax_mdi_activate(m->ord[i]->form);
            break;
        }
    g_in_item--;
}

/* the list of the children in the menu that is the bar's: the frame's, or the active child's own */
static void window_list(struct ax_mdi *m)
{
    struct ax_form *f = m->n ? ax_mdi_menu_form(m->z[0]->form)->f : m->form->f;
    AxControl *top = f->winmenu, **item;
    if (!top)
        return;
    if (!f->winitem && !(f->winitem = calloc(KIDS + 1, sizeof(AxControl *))))
        return;
    item = f->winitem;
    int changed = 0;
    for (int i = 0; i <= KIDS; i++) {
        int want = i ? i <= m->n : m->n > 0 && ax_menu_index(item[0]) != 0 && (item[0] || top->nkids);
        if (!want && item[i] && !g_in_item) {
            ax_free(item[i]);
            item[i] = NULL;
        }
        if (!want)
            continue;
        if (!item[i]) {
            item[i] = ax_create(AX_MENUITEM, top, "");
            if (!item[i])
                return;
            if (i)
                ax_on_click(item[i], item_clicked, NULL);
            else
                ax_set_caption(item[i], "-");
        }
        if (!i)
            continue;
        const struct ax_mdikid *k = m->ord[i - 1];
        char s[256];
        int n = snprintf(s, sizeof(s), i < 10 ? "&%d " : "%d ", i);
        for (const char *p = k->form->caption; *p && n < (int)sizeof(s) - 3; p++) {
            if (*p == '&')
                s[n++] = '&';
            s[n++] = *p;
        }
        s[n] = 0;
        if (strcmp(s, item[i]->caption))
            ax_set_caption(item[i], s), changed = 1;
        if (item[i]->checked != (k == m->z[0]))
            item[i]->checked = k == m->z[0], changed = 1;
    }
    if (changed)
        ax_menu_changed(top);
}

/* the form whose menu is the bar's while a child is on top: the child, or its frame when it has none */
AxControl *ax_mdi_menu_form(AxControl *form)
{
    const struct ax_mdikid *k = kid_form(form);
    return k && !form->f->menu ? k->m->form : form;
}

static void menus(struct ax_mdi *m)
{
    AxControl *want = m->n ? ax_mdi_menu_form(m->z[0]->form) : m->form;
    if (ax_menu_bar_form() != want && (ax_menu_bar_form() || want->f->menu))
        ax_menu_bar_show(want);
}

/* ---- which child is the active one ------------------------------------------------------------------------------- */

static void keys_to(AxControl *form, int on)
{
    AxControl *a = form->f->active;
    struct ax_form *f = form->f;
    int was = f->keys_off;
    f->keys_off = !on;
    if (a && a->kind == AX_EDIT && f->tree && a->xe_ready && was == on) {
        /* the AES's field: its cursor goes, what was selected in it comes back with the keys */
        if (on) {
            edit_open(f->tree, a->obj);
            edit_x_select(f->tree, a->obj, f->keys_sel[0], f->keys_sel[1]);
        } else {
            edit_x_get_select(f->tree, a->obj, &f->keys_sel[0], &f->keys_sel[1], &f->keys_sel[2]);
            edit_close(f->tree, a->obj);
        }
    }
    if (on)
        ax_look_focus(a);
    if (f->tree)
        ax_tree_sync(form);
    if (a && a->cls && a->cls->focus)
        a->cls->focus(a, on);
    if (a)
        ax_invalidate(a);
}

static void activate(struct ax_mdikid *k)
{
    struct ax_mdi *m = k->m;
    struct ax_mdikid *was = m->n ? m->z[0] : NULL;
    if (was == k) {
        if (m->own) {
            m->own = 0;
            keys_to(m->form, 0);
            keys_to(k->form, 1);
        }
        return;
    }
    int at = 0;
    while (at < m->n && m->z[at] != k)
        at++;
    if (at == m->n)
        return;
    memmove(&m->z[1], &m->z[0], (size_t)at * sizeof(m->z[0]));
    m->z[0] = k;
    keys_to(m->own ? m->form : was->form, 0);
    m->own = 0;
    ax_trace("mdi %s active", ax_trace_name(k->form));
    if (was->state == AX_WSMAXIMIZED && k->state == AX_WSNORMAL)
        set_state(k, AX_WSMAXIMIZED);
    menus(m);
    m->late = 1;
    GRECT r;
    outer_at(was, &r);
    r.g_h = (short)(border_of(was->form) + title_height());
    redraw(m, &r);
    outer_at(k, &r);
    redraw(m, &r);
    keys_to(k->form, 1);
}

void ax_mdi_activate(AxControl *form)
{
    struct ax_mdikid *k = kid_form(form);
    if (k)
        activate(k);
}

/* the focus goes to a control of FORM: to the frame's own, or to a child's (which is the active one then) */
void ax_mdi_focus(AxControl *form)
{
    struct ax_mdikid *k = kid_form(form);
    struct ax_mdi *m = form->f->mdi;
    if (k)
        activate(k);
    else if (m && m->n && !m->own) {
        keys_to(m->z[0]->form, 0);
        m->own = 1;
        keys_to(form, 1);
    }
}

/* ---- the window library's calls, a child's answered here ---------------------------------------------------------- */

static struct ax_mdi *frame_of(short h)
{
    for (int i = 0; i < ax_nforms && h > 0; i++)
        if (ax_forms[i]->f->mdi && ax_forms[i]->f->whandle == h)
            return ax_forms[i]->f->mdi;
    return NULL;
}

short axw_real(short h)
{
    const struct ax_mdikid *k = kid_of(h);
    return k ? k->m->form->f->whandle : h;
}

static struct rects g_list;
static int g_at;
static short g_owner;

static short next_rect(short *x, short *y, short *w, short *h)
{
    GRECT r = { 0, 0, 0, 0 };
    if (g_at < g_list.n)
        r = g_list.r[g_at++];
    *x = r.g_x, *y = r.g_y, *w = r.g_w, *h = r.g_h;
    return 1;
}

short axw_get(short h, short what, short *a, short *b, short *c, short *d)
{
    const struct ax_mdikid *k = kid_of(h);
    struct ax_mdi *m;
    GRECT r;
    if (!h && what == WF_TOP) {
        short ok = wind_get(h, what, a, b, c, d);
        m = frame_of(*a);
        if (m && m->n && !m->own)
            *a = m->z[0]->h;
        return ok;
    }
    if (what == WF_NEXTXYWH && g_owner == h && h > 0)
        return next_rect(a, b, c, d);
    if (!k) {
        if (what == WF_FIRSTXYWH) {
            m = frame_of(h);
            g_owner = 0;
            if (m && m->n) {
                frame_rects(&g_list, m);
                g_owner = h, g_at = 0;
                return next_rect(a, b, c, d);
            }
        }
        return wind_get(h, what, a, b, c, d);
    }
    switch (what) {
    case WF_WORKXYWH:
        work_at(k, &r);
        *a = r.g_x, *b = r.g_y, *c = r.g_w, *d = r.g_h;
        return 1;
    case WF_CURRXYWH:
        *a = (short)k->x, *b = (short)k->y, *c = (short)k->w, *d = (short)k->ht;
        return 1;
    case WF_PREVXYWH:
        *a = (short)k->rx, *b = (short)k->ry, *c = (short)k->rw, *d = (short)k->rht;
        return 1;
    case WF_FULLXYWH:
        *a = *b = 0, *c = (short)k->m->client->width, *d = (short)k->m->client->height;
        return 1;
    case WF_FIRSTXYWH:
        kid_rects(&g_list, k, 1);
        g_owner = h, g_at = 0;
        return next_rect(a, b, c, d);
    }
    return 0;
}

short axw_set(short h, short what, short a, short b, short c, short d)
{
    struct ax_mdikid *k = kid_of(h);
    if (!k)
        return wind_set(h, what, a, b, c, d);
    if (what == WF_CURRXYWH) {
        if (k->state == AX_WSMINIMIZED) {   /* (its own place: for when it is back) */
            k->rx = a, k->ry = b, k->rw = c, k->rht = d;
            return 1;
        }
        put_at(k, a, b, c, d, 0);
    } else if (what == WF_TOP) {
        wind_set(k->m->form->f->whandle, WF_TOP, 0, 0, 0, 0);
        activate(k);
    }
#ifdef WF_BOTTOM
    else if (what == WF_BOTTOM && k->m->n > 1) {
        struct ax_mdi *m = k->m;
        if (m->z[0] == k)
            activate(m->z[1]);
        int at = 0;
        while (m->z[at] != k)
            at++;
        memmove(&m->z[at], &m->z[at + 1], (size_t)(m->n - at - 1) * sizeof(m->z[0]));
        m->z[m->n - 1] = k;
        redraw(m, NULL);
    }
#endif
    return 1;
}

short axw_set_str(short h, short what, const char *s)
{
    struct ax_mdikid *k = kid_of(h);
    if (!k)
        return wind_set_str(h, what, s);
    k->m->late = 1;
    paint_frame(k, NULL);
    return 1;
}

short axw_find(short x, short y)
{
    short h = wind_find(x, y);
    const struct ax_mdi *m = frame_of(h);
    GRECT c, r;
    if (m && client_at(m, &c) && in(&c, x, y))
        for (int i = 0; i < m->n; i++) {
            outer_at(m->z[i], &r);
            if (in(&r, x, y))
                return m->z[i]->h;
        }
    return h;
}

short axw_open(short h, short x, short y, short w, short ht)
{
    struct ax_mdikid *k = kid_of(h);
    if (!k)
        return wind_open(h, x, y, w, ht);
    struct ax_mdi *m = k->m;
    if (m->n == KIDS)
        return 0;
    struct ax_mdikid *was = m->n ? m->z[0] : NULL;
    k->x = k->rx = x, k->y = k->ry = y, k->w = k->rw = w, k->ht = k->rht = ht;
    memmove(&m->z[1], &m->z[0], (size_t)m->n * sizeof(m->z[0]));
    m->z[0] = m->ord[m->n] = k;
    m->n++;
    m->late = 1;
    keys_to(m->own || !was ? m->form : was->form, 0);
    m->own = 0;
    if (k->form->f->keys_off)               /* (it was closed while another one had the keys) */
        keys_to(k->form, 1);
    ax_trace("mdi %s open at %d,%d %dx%d", ax_trace_name(k->form), x, y, w, ht);
    if (was) {
        GRECT r;
        outer_at(was, &r);
        r.g_h = (short)(border_of(was->form) + title_height());
        redraw(m, &r);
    }
    paint_frame(k, NULL);
    menus(m);
    return 1;
}

short axw_close(short h)
{
    struct ax_mdikid *k = kid_of(h);
    if (!k)
        return wind_close(h);
    struct ax_mdi *m = k->m;
    GRECT r;
    int top = m->n && m->z[0] == k, at = 0, full = k->state == AX_WSMAXIMIZED;
    outer_at(k, &r);
    while (at < m->n && m->z[at] != k)
        at++;
    if (at == m->n)
        return 0;
    memmove(&m->z[at], &m->z[at + 1], (size_t)(m->n - at - 1) * sizeof(m->z[0]));
    for (at = 0; m->ord[at] != k; at++)
        ;
    memmove(&m->ord[at], &m->ord[at + 1], (size_t)(m->n - at - 1) * sizeof(m->ord[0]));
    m->n--;
    m->late = 1;
    if (!m->n)
        m->cascade = 0;
    redraw(m, &r);
    if (top && m->n) {                      /* the one under it is the active one */
        if (full && m->z[0]->state == AX_WSNORMAL)
            set_state(m->z[0], AX_WSMAXIMIZED);
        ax_trace("mdi %s active", ax_trace_name(m->z[0]->form));
        paint_frame(m->z[0], NULL);
        if (!m->own)
            keys_to(m->z[0]->form, 1);
    } else if (!m->n) {
        m->own = 0;
        keys_to(m->form, 1);
    }
    menus(m);
    return 1;
}

short axw_delete(short h)
{
    struct ax_mdikid *k = kid_of(h);
    if (!k)
        return wind_delete(h);
    g_kid[h - AX_MDIH] = NULL;
    free(k);
    return 1;
}

/* an edit draws itself in its window's rectangles: in the frame's, for a child's; where something is over it (another
 * child, the client's edge) all of that is drawn again */
static void edited(OBJECT *t, short obj, short h)
{
    static struct rects l;
    struct ax_mdikid *k = kid_of(h);
    GRECT r, a;
    long area = 0;
    if (!k || !t)
        return;
    objc_offset(t, obj, &r.g_x, &r.g_y);
    r.g_w = t[obj].ob_width, r.g_h = t[obj].ob_height;
    kid_rects(&l, k, 1);
    for (int i = 0; i < l.n; i++)
        if (inter(&l.r[i], &r, &a))
            area += (long)a.g_w * a.g_h;
    if (area != (long)r.g_w * r.g_h)
        ax_form_paint(k->m->form, &r);
}

short axw_edit_evnt(OBJECT *t, short obj, short h, EVNT *ev, long *err)
{
    short took = edit_evnt(t, obj, axw_real(h), ev, err);
    if (took)
        edited(t, obj, h);
    return took;
}

void axw_edit_point(OBJECT *t, short obj, short h, short mx, short my, short extend, short words)
{
    edit_x_point(t, obj, axw_real(h), mx, my, extend, words);
    edited(t, obj, h);
}

void axw_edit_insert(OBJECT *t, short obj, short h, const char *text)
{
    edit_x_insert(t, obj, axw_real(h), text);
    edited(t, obj, h);
}

short axw_edit_cut(OBJECT *t, short obj, short h)
{
    short r = edit_x_cut(t, obj, axw_real(h));
    edited(t, obj, h);
    return r;
}

short axw_edit_paste(OBJECT *t, short obj, short h)
{
    short r = edit_x_paste(t, obj, axw_real(h));
    edited(t, obj, h);
    return r;
}

/* ---- opening and closing --------------------------------------------------------------------------------------------- */

/* the frame's client made (ax_show, before its window opens) */
void ax_mdi_prepare(AxControl *form)
{
    struct ax_form *f = form->f;
    if (f->style != AX_FSMDIFORM || f->mdi)
        return;
    struct ax_mdi *m = f->mdi = calloc(1, sizeof(*m));
    m->form = form;
    m->pane = ax_create(AX_PANEL, form, "MDIPane");
    ax_set_bevel_outer(m->pane, AX_BVNONE);
    m->pane->variant = VAR_MDI;
    ax_set_align(m->pane, AX_ALCLIENT);
    for (int i = 0; i < 2; i++) {
        AxControl *b = m->bar[i] = ax_create(AX_SCROLLBAR, m->pane, i ? "MDIVert" : "MDIHorz");
        ax_set_sb_kind(b, i ? AX_SBVERTICAL : AX_SBHORIZONTAL);
        ax_set_tab_stop(b, 0);
        b->visible = 0;
        if (i)
            b->width = ax_sb_size();
        else
            b->height = ax_sb_size();
        ax_set_align(b, i ? AX_ALRIGHT : AX_ALBOTTOM);
        ax_on_change(b, bar_moved, m);
    }
    m->client = ax_create(AX_PANEL, m->pane, "MDIClient");
    ax_set_bevel_outer(m->client, AX_BVNONE);
    m->client->cls = &client_class;
    ax_set_align(m->client, AX_ALCLIENT);
    m->last[0] = -1;
}

/* the frame's window is open: the children shown before it */
void ax_mdi_opened(AxControl *form)
{
    if (!form->f->mdi)
        return;
    fit(form->f->mdi);
    menus(form->f->mdi);
    for (int i = 0; i < ax_nforms; i++)
        if (ax_forms[i]->f->style == AX_FSMDICHILD && ax_forms[i]->visible && !ax_forms[i]->f->whandle)
            ax_show(ax_forms[i]);
}

static AxControl *frame_form(void)
{
    AxControl *any = NULL;
    for (int i = 0; i < ax_nforms; i++)
        if (ax_forms[i]->f->style == AX_FSMDIFORM && (!any || (!any->f->whandle && ax_forms[i]->f->whandle)))
            any = ax_forms[i];
    return any;
}

/* a child's window made: its handle; 0 there is no frame (a window of its own then), -1 the frame is not open yet */
short ax_mdi_create(AxControl *c)
{
    AxControl *form = frame_form();
    if (!form)
        return 0;
    if (!form->f->whandle || !form->f->mdi)
        return -1;
    for (int i = 0; i < KIDS; i++)
        if (!g_kid[i]) {
            struct ax_mdikid *k = g_kid[i] = calloc(1, sizeof(*k));
            k->form = c, k->m = form->f->mdi, k->h = (short)(AX_MDIH + i);
            return k->h;
        }
    return -1;
}

/* where it opens (place): Windows's way for poDefault, each a title lower and further right than the one before, the
 * size what is left by them; Delphi's others in the client as they are on the screen */
void ax_mdi_place(AxControl *c, short h)
{
    const struct ax_mdikid *k = kid_of(h);
    struct ax_mdi *m = k->m;
    struct ax_form *f = c->f;
    int cw = m->client->width, ch = m->client->height, fw, fh;
    if (f->placed)
        return;
    f->placed = 1;
    ax_mdi_frame_size(c, &fw, &fh);
    int step = fh > 0 ? fh : title_height(), steps = ch / (3 * step);
    if (steps < 1)
        steps = 1;
    switch (f->position) {
    case AX_PODEFAULT:
    case AX_PODEFAULTSIZEONLY:
        if (border_of(c) == 4) {
            c->width = cw - steps * step, c->height = ch - steps * step;
            if (c->width < least_width())
                c->width = least_width();
            if (c->height < fh + 20)
                c->height = fh + 20;
        }
        if (f->position == AX_PODEFAULTSIZEONLY)
            break;
        /* fall through */
    case AX_PODEFAULTPOSONLY:
        c->left = c->top = m->cascade++ % (steps + 1) * step;
        break;
    case AX_POSCREENCENTER:
    case AX_PODESKTOPCENTER:
    case AX_POMAINFORMCENTER:
    case AX_POOWNERFORMCENTER:
        c->left = cw > c->width ? (cw - c->width) / 2 : 0;
        c->top = ch > c->height ? (ch - c->height) / 2 : 0;
        break;
    }
}

/* it is open: maximized as the one before it was */
void ax_mdi_shown(AxControl *c)
{
    struct ax_mdikid *k = kid_form(c);
    if (k && k->m->n > 1 && k->m->z[1]->state == AX_WSMAXIMIZED && k->state == AX_WSNORMAL && border_of(c) == 4)
        set_state(k, AX_WSMAXIMIZED);
}

/* the frame's window goes (its children with it, for when it is back), or the frame itself */
void ax_mdi_hidden(AxControl *form)
{
    struct ax_mdi *m = form->f->mdi;
    for (int i = 0; m && i < m->n; i++)
        ax_native_sync(m->z[i]->form, 0);
}

void ax_mdi_free(AxControl *form)
{
    struct ax_mdi *m = form->f->mdi;
    if (!m)
        return;
    m->hold++;
    while (m->n)
        ax_hide(m->z[0]->form);
    form->f->mdi = NULL;
    free(m);
}

/* what waited for the event to be done: the scroll bars, the window list */
void ax_mdi_idle(void)
{
    for (int i = 0; i < ax_nforms; i++) {
        struct ax_mdi *m = ax_forms[i]->f->mdi;
        if (m && m->late && !m->hold) {
            m->late = 0;
            bars(m);
            window_list(m);
        }
    }
}

int ax_mdi_state(const AxControl *form)
{
    const struct ax_mdikid *k = kid_form(form);
    return k ? k->state : -1;
}

int ax_mdi_set_state(AxControl *form, int state)
{
    struct ax_mdikid *k = kid_form(form);
    if (k)
        set_state(k, state);
    return k != NULL;
}

/* a child's Left and Top on the screen (ax_trace.c) */
void ax_mdi_on_screen(const AxControl *form, short *x, short *y)
{
    const struct ax_mdikid *k = kid_form(form);
    GRECT r;
    if (k) {
        outer_at(k, &r);
        *x = r.g_x, *y = r.g_y;
    }
}

/* ---- the mouse on a child's frame --------------------------------------------------------------------------------------- */

static int part_at(const struct ax_mdikid *k, int mx, int my)
{
    GRECT o, w;
    outer_at(k, &o), work_at(k, &w);
    if (!in(&o, mx, my))
        return P_NONE;
    if (in(&w, mx, my))
        return P_WORK;
    int x = mx - o.g_x, y = my - o.g_y, b = border_of(k->form), bx, by, s;
    for (int p = P_CLOSE; p <= P_MIN; p++)
        if (button_at(k, p, &bx, &by, &s) && x >= bx && y >= by && x < bx + s && y < by + s)
            return p;
    if (b == 4 && k->state == AX_WSNORMAL) {
        int e = (x < b ? E_LEFT : x >= k->w - b ? E_RIGHT : 0) | (y < b ? E_TOP : y >= k->ht - b ? E_BOTTOM : 0);
        if (e & (E_LEFT | E_RIGHT))         /* near a corner: both ways */
            e |= y < 16 ? E_TOP : y >= k->ht - 16 ? E_BOTTOM : 0;
        else if (e)
            e |= x < 16 ? E_LEFT : x >= k->w - 16 ? E_RIGHT : 0;
        if (e)
            return e;
    }
    return P_TITLE;
}

static struct ax_mdikid *kid_at(short mx, short my)
{
    return kid_of(axw_find(mx, my));
}

/* the mouse's form over a child's border; 0 none */
int ax_mdi_cursor(short mx, short my)
{
    const struct ax_mdikid *k = kid_at(mx, my);
    int p = k ? part_at(k, mx, my) : P_NONE;
    if (p >= P_WORK || p == P_NONE)
        return 0;
    int across = (p & (E_LEFT | E_RIGHT)) != 0, down = (p & (E_TOP | E_BOTTOM)) != 0;
    return across && down ? ((p & E_LEFT) != 0) == ((p & E_TOP) != 0) ? AX_CRSIZENWSE : AX_CRSIZENESW
         : across ? AX_CRSIZEWE : AX_CRSIZENS;
}

/* until the button is let go or the mouse moves: 1 let go */
static int held(short *mx, short *my)
{
    short mb, ks, key, clk, msg[16];
    short ev = evnt_multi(MU_BUTTON | MU_M1, 1, 1, 0, 1, *mx, *my, 1, 1, 0, 0, 0, 0, 0, msg, 0, mx, my, &mb, &ks, &key, &clk);
    return (ev & MU_BUTTON) != 0;
}

#ifdef AESXCL_TOS
/* an Atari: its outline follows the mouse, not all of it */
static void outline(const struct ax_mdi *m, int x, int y, int w, int h)
{
    GRECT c;
    if (!client_at(m, &c))
        return;
    short vh = ax_vh(), clip[4] = { c.g_x, c.g_y, (short)(c.g_x + c.g_w - 1), (short)(c.g_y + c.g_h - 1) };
    short x0 = (short)(c.g_x + x), y0 = (short)(c.g_y + y), x1 = (short)(x0 + w - 1), y1 = (short)(y0 + h - 1);
    short p[10] = { x0, y0, x1, y0, x1, y1, x0, y1, x0, (short)(y0 + 1) };
    graf_mouse(M_OFF, NULL);
    vs_clip(vh, 1, clip);
    vswr_mode(vh, MD_XOR);
    vsl_color(vh, 1);
    vsl_type(vh, 7);
    vsl_udsty(vh, (short)0x5555);
    v_pline(vh, 5, p);
    vsl_type(vh, 1);
    vswr_mode(vh, MD_REPLACE);
    vs_clip(vh, 0, clip);
    graf_mouse(M_ON, NULL);
}
#endif

static void drag(struct ax_mdikid *k, int part, short mx, short my)
{
    struct ax_mdi *m = k->m;
    int x0 = k->x, y0 = k->y, w0 = k->w, h0 = k->ht, x = x0, y = y0, w = w0, h = h0, up = 0, fw, fh;
    short sx = mx, sy = my, id = k->h;
    int minw = least_width(), minh;
    GRECT c;
    if (!client_at(m, &c))
        return;
    ax_mdi_frame_size(k->form, &fw, &fh);
    minh = fh;
#ifdef AESXCL_TOS
    wind_update(BEG_UPDATE);
    outline(m, x, y, w, h);
#endif
    while (!up) {
        up = held(&mx, &my);
        if (kid_of(id) != k)
            break;                          /* (an OnResize closed it) */
        int cx = mx < c.g_x ? c.g_x : mx >= c.g_x + c.g_w ? c.g_x + c.g_w - 1 : mx;
        int cy = my < c.g_y ? c.g_y : my >= c.g_y + c.g_h ? c.g_y + c.g_h - 1 : my;
        int dx = cx - sx, dy = cy - sy, nx = x0, ny = y0, nw = w0, nh = h0;
        if (part == P_TITLE)
            nx += dx, ny += dy;
        if (part < P_WORK && (part & E_RIGHT))
            nw += dx;
        if (part < P_WORK && (part & E_BOTTOM))
            nh += dy;
        if (part < P_WORK && (part & E_LEFT))
            dx = dx > w0 - minw ? w0 - minw : dx, nx += dx, nw -= dx;
        if (part < P_WORK && (part & E_TOP))
            dy = dy > h0 - minh ? h0 - minh : dy, ny += dy, nh -= dy;
        nw = nw < minw && nw < w0 ? (minw < w0 ? minw : w0) : nw, nh = nh < minh ? minh : nh;
        if (nx == x && ny == y && nw == w && nh == h)
            continue;
#ifdef AESXCL_TOS
        outline(m, x, y, w, h);
        outline(m, nx, ny, nw, nh);
#else
        if (part == P_TITLE)
            put_at(k, nx, ny, nw, nh, 1), k->form->left = nx, k->form->top = ny;
        else
            send_size(k, nx, ny, nw, nh);
#endif
        x = nx, y = ny, w = nw, h = nh;
    }
#ifdef AESXCL_TOS
    outline(m, x, y, w, h);
    wind_update(END_UPDATE);
    if (kid_of(id) == k && (x != x0 || y != y0 || w != w0 || h != h0)) {
        if (part == P_TITLE)
            put_at(k, x, y, w, h, 1), k->form->left = x, k->form->top = y;
        else
            send_size(k, x, y, w, h);
    }
#endif
}

/* a button pressed in a frame's client: 1 it was a child's title's, border's or button's (done here); a child it is on
 * is the active one, and the press then its control's, as Windows has it */
int ax_mdi_press(short mx, short my, short mb, short clicks)
{
    struct ax_mdikid *k = kid_at(mx, my);
    if (!k)
        return 0;
    short id = k->h;
    activate(k);
    if (kid_of(id) != k)
        return 1;
    int p = part_at(k, mx, my), was = k->state;
    if (p == P_WORK)
        return 0;
    if (!(mb & 1))
        return 1;
    if (p >= P_CLOSE) {
        int up = 0, over = 1;
        k->pressed = p;
        paint_frame(k, NULL);
        while (!up) {
            up = held(&mx, &my);
            if ((part_at(k, mx, my) == p) != over) {
                over = !over;
                k->pressed = over ? p : 0;
                if (!up)
                    paint_frame(k, NULL);
            }
        }
        k->pressed = 0;
        paint_frame(k, NULL);
        if (!over)
            return 1;
        if (p == P_CLOSE)
            ax_close(k->form);
        else
            set_state(k, p == P_MAX ? (was == AX_WSMAXIMIZED ? AX_WSNORMAL : AX_WSMAXIMIZED)
                                    : (was == AX_WSMINIMIZED ? AX_WSNORMAL : AX_WSMINIMIZED));
        return 1;
    }
    if (p == P_TITLE && clicks >= 2) {
        ax_wait_release();
        if (was != AX_WSNORMAL)
            set_state(k, AX_WSNORMAL);
        else if (ax_wkind(k->form->f->border_style) & FULLER)
            set_state(k, AX_WSMAXIMIZED);
        return 1;
    }
    if (was == AX_WSMAXIMIZED)
        ax_wait_release();
    else
        drag(k, p, mx, my);
    return 1;
}

/* Ctrl+F4 closes the active child, Ctrl+F6 and Ctrl+Tab bring the next one (with Shift the one before): 1 taken */
int ax_mdi_key(AxControl *form, uint16_t key, int ks)
{
    struct ax_mdi *m = form->f->mdi ? form->f->mdi : kid_form(form) ? kid_form(form)->m : NULL;
    int scan = key >> 8;
    if (!m || !m->n || !(ks & AX_SSCTRL) || (ks & AX_SSALT))
        return 0;
    if (scan == 0x3E || scan == 0x61) {
        ax_close(m->z[0]->form);
        return 1;
    }
    if (scan == 0x0F) {
        for (const AxControl *a = m->z[0]->form->f->active; a && !m->own; a = a->parent)
            if (a->kind == AX_PAGECONTROL)
                return 0;                   /* (its next page) */
    } else if (scan != 0x40 && scan != 0x63)
        return 0;
    ax_mdi_next(m->form, (ks & AX_SSSHIFT) != 0);
    return 1;
}

/* ---- the program's calls -------------------------------------------------------------------------------------------------- */

void ax_set_form_style(AxControl *form, int style)
{
    if (!form || form->kind != AX_FORM || style < AX_FSNORMAL || style > AX_FSSTAYONTOP || form->f->style == style ||
        form->f->whandle)
        return;
    int x, y, w, h;
    ax_client_area(form, &x, &y, &w, &h);   /* (its client keeps its size: a child's frame is not a window's) */
    form->f->style = style;
    ax_set_client_size(form, w, h);
}

int ax_form_style(const AxControl *form) { return form && form->f ? form->f->style : AX_FSNORMAL; }

void ax_set_window_menu(AxControl *form, AxControl *item)
{
    if (!form || form->kind != AX_FORM || (item && item->kind != AX_MENUITEM))
        return;
    if (form->f->winmenu == item)
        return;
    if (form->f->winitem) {                 /* (the list the other one had) */
        for (int i = 0; i <= KIDS; i++)
            if (form->f->winitem[i])
                ax_free(form->f->winitem[i]);
        free(form->f->winitem);
        form->f->winitem = NULL;
    }
    form->f->winmenu = item;
    if (form->f->mdi)
        form->f->mdi->late = 1;
}

AxControl *ax_window_menu(const AxControl *form) { return form && form->f ? form->f->winmenu : NULL; }

int ax_mdi_count(const AxControl *form) { return form && form->f && form->f->mdi ? form->f->mdi->n : 0; }

AxControl *ax_mdi_child(const AxControl *form, int i)
{
    return i >= 0 && i < ax_mdi_count(form) ? form->f->mdi->ord[i]->form : NULL;
}

AxControl *ax_mdi_active(const AxControl *form)
{
    return ax_mdi_count(form) ? form->f->mdi->z[0]->form : NULL;
}

AxControl *ax_mdi_frame(const AxControl *form)
{
    const struct ax_mdikid *k = kid_form(form);
    return k ? k->m->form : NULL;
}

void ax_mdi_next(AxControl *form, int back)
{
    struct ax_mdi *m = form && form->f ? form->f->mdi : NULL;
    if (!m || m->n < 2)
        return;
    if (back) {
        activate(m->z[m->n - 1]);
        return;
    }
    struct ax_mdikid *k = m->z[0];          /* the active one goes under all */
    activate(m->z[1]);
    if (m->z[1] == k) {
        memmove(&m->z[1], &m->z[2], (size_t)(m->n - 2) * sizeof(m->z[0]));
        m->z[m->n - 1] = k;
        GRECT r;
        outer_at(k, &r);
        redraw(m, &r);
    }
}

void ax_mdi_arrange(AxControl *form, int how)
{
    struct ax_mdi *m = form && form->f ? form->f->mdi : NULL;
    if (!m || !m->n || !m->form->f->whandle)
        return;
    if (how == AX_MDICONS) {                /* the minimized ones in a row again */
        int s = 0;
        hold(m, 1);
        for (int i = 0; i < m->n; i++)
            if (m->ord[i]->state == AX_WSMINIMIZED)
                m->ord[i]->slot = s++;
        m->last[0] = -1;
        hold(m, 0);
        fit(m);
        return;
    }
    short id[KIDS];
    int n = 0, icons = 0, w, h, a = 1;
    hold(m, 1);
    for (int i = 0; i < m->n; i++)          /* (the top one last: a cascade ends with it) */
        if (m->z[m->n - 1 - i]->state == AX_WSMINIMIZED)
            icons = 1;
        else
            id[n++] = m->z[m->n - 1 - i]->h;
    for (int i = 0; i < n; i++)
        if (kid_of(id[i]) && kid_of(id[i])->state == AX_WSMAXIMIZED)
            set_state(kid_of(id[i]), AX_WSNORMAL);
    m->bar[0]->visible = m->bar[1]->visible = 0;    /* (none are needed after) */
    ax_realign(m->form);
    ax_tree_sync(m->form);
    int cw = m->client->width, ch = m->client->height, step = title_height() + 8;
    if (icons)
        ch -= step + 2;
    if (how == AX_MDCASCADE) {
        int steps = ch / (3 * step) > 0 ? ch / (3 * step) : 1;
        for (int i = 0; i < n; i++) {
            struct ax_mdikid *k = kid_of(id[i]);
            int at = i % (steps + 1) * step;
            if (!k)
                continue;
            w = border_of(k->form) == 4 ? cw - steps * step : k->w, h = border_of(k->form) == 4 ? ch - steps * step : k->ht;
            send_size(k, at, at, w < least_width() ? least_width() : w, h < step + 20 ? step + 20 : h);
        }
        m->cascade = n;
    } else {
        /* as near a square of them as can be, more rows (tiled horizontally: each as wide as can be) or more columns */
        while ((a + 1) * (a + 1) <= n)
            a++;
        int cols = how == AX_MDTILEHORZ ? a : n / a, i = n - 1;     /* the active one first */
        for (int c = 0; c < cols && i >= 0; c++) {
            int rows = n / cols + (c >= cols - n % cols ? 1 : 0);
            for (int r = 0; r < rows && i >= 0; r++, i--) {
                struct ax_mdikid *k = kid_of(id[i]);
                int x = cw * c / cols, y = ch * r / rows;
                w = cw * (c + 1) / cols - x, h = ch * (r + 1) / rows - y;
                if (!k)
                    continue;
                if (border_of(k->form) != 4)
                    w = k->w, h = k->ht;
                send_size(k, x, y, w < least_width() ? least_width() : w, h < step + 20 ? step + 20 : h);
            }
        }
    }
    m->last[0] = -1;
    hold(m, 0);
    fit(m);                                 /* (the minimized ones; all of it drawn) */
}
