/* AESXCL (A13): panels that place what is in them, as the VCL's -- a flow panel (TFlowPanel): one control after the
 * other, a new line where there is no more room; a grid panel (TGridPanel): columns and rows of a fixed size, of a part of
 * what is left or as large as what is in them, a control in a cell or over several, in it as its Align and Anchors say.
 * Any panel becomes one (ax_set_flow, ax_set_grid_panel); ax_realign asks here for its children's places.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

struct fl_line {
    int style, pos, size;                   /* AX_GS* */
    double value;
};

struct fl_item {
    AxControl *c;
    int at[2], span[2];                     /* column, row */
    int nw, nh;                             /* its size as it was put */
};

struct ax_flow {
    AxControl *of;
    struct ax_flow *next;                   /* (all of them: a control freed is in none any more) */
    int expand;                             /* a grid panel with no free cell, one more control: AX_EM* */
    int grid, style, wrap;                  /* a flow panel: AX_FS* */
    int n[2];
    struct fl_line *line[2];                /* columns, rows */
    struct fl_item *item;
    int nitems;
};

static struct ax_flow *g_flows;

/* something of the panel is another: its children's places now, whether its form is there yet or not */
static void changed(AxControl *c)
{
    ax_flow_again(c);
    ax_changed(c);
}

void ax_flow_again(AxControl *c)
{
    int x, y, w, h;
    if (!c || !c->flow)
        return;
    ax_client_area(c, &x, &y, &w, &h);
    ax_scroll_origin(c, &x, &y, &w, &h);
    ax_flow_arrange(c, x, y, w, h);
}

static struct ax_flow *fl(AxControl *c)
{
    if (!c->flow) {
        c->flow = calloc(1, sizeof(*c->flow));
        c->flow->wrap = 1;
        c->flow->of = c;
        c->flow->next = g_flows, g_flows = c->flow;
    }
    return c->flow;
}

void ax_flow_free(AxControl *c)
{
    for (struct ax_flow **p = &g_flows; *p && c->flow; p = &(*p)->next)
        if (*p == c->flow) {
            *p = c->flow->next;
            break;
        }
    if (c->flow)
        free(c->flow->line[0]), free(c->flow->line[1]), free(c->flow->item);
    free(c->flow);
    c->flow = NULL;
}

void ax_set_flow(AxControl *c, int style, int wrap)
{
    if (!c || c->kind != AX_PANEL)
        return;
    if (style < 0)
        ax_flow_free(c);
    else
        fl(c)->grid = 0, c->flow->style = style, c->flow->wrap = wrap != 0;
    changed(c);
}

void ax_set_grid_panel(AxControl *c, int cols, int rows)
{
    if (!c || c->kind != AX_PANEL)
        return;
    struct ax_flow *f = fl(c);
    int was = f->grid;
    f->grid = 1;
    for (int d = 0; d < 2; d++) {
        int n = d ? rows : cols;
        n = n < 0 ? 0 : n;
        f->line[d] = realloc(f->line[d], sizeof(struct fl_line) * (size_t)(n + 1));
        for (int i = f->n[d]; i < n; i++)
            f->line[d][i] = (struct fl_line){ AX_GSPERCENT, 0, 0, 100.0 };
        f->n[d] = n;
    }
    if (!was)
        for (int i = 0; i < c->nkids; i++)  /* (those in it already) */
            ax_flow_added(c, c->kids[i]);
    changed(c);
}

void ax_set_grid_panel_expand(AxControl *c, int style)
{
    if (c && c->flow)
        c->flow->expand = style;
}

int ax_grid_panel_count(const AxControl *c, int row)
{
    return c && c->flow && c->flow->grid ? c->flow->n[row != 0] : 0;
}

void ax_grid_panel_line(AxControl *c, int row, int i, int style, double value)
{
    struct ax_flow *f = c ? c->flow : NULL;
    row = row != 0;
    if (!f || !f->grid || i < 0 || i >= f->n[row])
        return;
    f->line[row][i].style = style, f->line[row][i].value = value;
    changed(c);
}

static struct fl_item *item_of(const struct ax_flow *f, const AxControl *k)
{
    for (int i = 0; i < f->nitems; i++)
        if (f->item[i].c == k)
            return &f->item[i];
    return NULL;
}

void ax_grid_panel_put(AxControl *c, AxControl *k, int col, int row, int colspan, int rowspan)
{
    struct ax_flow *f = c ? c->flow : NULL;
    if (!f || !f->grid || !k)
        return;
    struct fl_item *t = item_of(f, k);
    if (col < 0 || row < 0) {               /* (in no cell any more) */
        if (t)
            *t = f->item[--f->nitems];
        changed(c);
        return;
    }
    if (!t) {
        f->item = realloc(f->item, sizeof(*t) * (size_t)(f->nitems + 1));
        t = &f->item[f->nitems++];
        t->c = k, t->nw = k->width, t->nh = k->height;
    }
    t->at[0] = col, t->at[1] = row;
    t->span[0] = colspan < 1 ? 1 : colspan, t->span[1] = rowspan < 1 ? 1 : rowspan;
    changed(c);
}

/* the cell a control is in; 0 none */
int ax_grid_panel_where(const AxControl *c, const AxControl *k, int *col, int *row, int *colspan, int *rowspan)
{
    const struct fl_item *t = c && c->flow && c->flow->grid ? item_of(c->flow, k) : NULL;
    *col = *row = -1, *colspan = *rowspan = 1;
    if (!t)
        return 0;
    *col = t->at[0], *row = t->at[1], *colspan = t->span[0], *rowspan = t->span[1];
    return 1;
}

AxControl *ax_grid_panel_at(const AxControl *c, int col, int row)
{
    const struct ax_flow *f = c ? c->flow : NULL;
    for (int i = 0; f && f->grid && i < f->nitems; i++) {
        const struct fl_item *t = &f->item[i];
        if (col >= t->at[0] && col < t->at[0] + t->span[0] && row >= t->at[1] && row < t->at[1] + t->span[1])
            return t->c;
    }
    return NULL;
}

/* k came to the panel: the next free cell is its, row by row; with none, a row or a column more */
void ax_flow_added(AxControl *c, AxControl *k)
{
    struct ax_flow *f = c->flow;
    if (!f || !f->grid || AX_NONVISUAL(k->kind) || item_of(f, k))
        return;
    for (int r = 0; r < f->n[1]; r++)
        for (int i = 0; i < f->n[0]; i++)
            if (!ax_grid_panel_at(c, i, r)) {
                ax_grid_panel_put(c, k, i, r, 1, 1);
                return;
            }
    if (f->expand == AX_EMFIXEDSIZE || !f->n[0] || !f->n[1])
        return;
    int more = f->expand == AX_EMADDCOLUMNS ? 0 : 1;
    ax_set_grid_panel(c, f->n[0] + !more, f->n[1] + more);
    f->line[more][f->n[more] - 1] = (struct fl_line){ AX_GSAUTO, 0, 0, 0 };
    ax_grid_panel_put(c, k, more ? 0 : f->n[0] - 1, more ? f->n[1] - 1 : 0, 1, 1);
}

/* k is freed (c NULL), or leaves c */
void ax_flow_gone(const AxControl *c, const AxControl *k)
{
    for (struct ax_flow *f = g_flows; f; f = f->next) {
        struct fl_item *t = c && f->of != c ? NULL : item_of(f, k);
        if (t)
            *t = f->item[--f->nitems];
    }
}

/* k was given a size: what it wants, whatever its cell makes of it */
void ax_flow_sized(AxControl *k)
{
    struct fl_item *t = k->parent && k->parent->flow ? item_of(k->parent->flow, k) : NULL;
    if (t)
        t->nw = k->width, t->nh = k->height;
}

/* a control's place among its parent's (a flow panel's order) */
int ax_child_index(const AxControl *c)
{
    for (int i = 0, n = 0; c && c->parent && i < c->parent->nkids; i++) {
        if (c->parent->kids[i] == c)
            return n;
        n += !AX_NONVISUAL(c->parent->kids[i]->kind);
    }
    return -1;
}

void ax_set_child_index(AxControl *c, int index)
{
    AxControl *p = c ? c->parent : NULL;
    int i = 0, to = 0;
    if (!p || AX_NONVISUAL(c->kind) || c->kind == AX_TABSHEET || p->kind == AX_TOOLBAR || index < 0 || index == ax_child_index(c))
        return;
    while (p->kids[i] != c)
        i++;
    memmove(&p->kids[i], &p->kids[i + 1], (size_t)(p->nkids - i - 1) * sizeof(*p->kids));
    for (; to < p->nkids - 1 && (index > 0 || AX_NONVISUAL(p->kids[to]->kind)); to++)
        index -= !AX_NONVISUAL(p->kids[to]->kind);
    memmove(&p->kids[to + 1], &p->kids[to], (size_t)(p->nkids - 1 - to) * sizeof(*p->kids));
    p->kids[to] = c;
    c->form->f->dirty = 1;
    changed(c);
}

static void margins(const AxControl *k, int *m)
{
    m[0] = m[1] = m[2] = m[3] = 0;
    if (k->more && k->more->v[AM_WITHMARGINS])
        m[0] = k->more->v[AM_MARLEFT], m[1] = k->more->v[AM_MARTOP], m[2] = k->more->v[AM_MARRIGHT], m[3] = k->more->v[AM_MARBOTTOM];
}

/* one after the other: along the line (d: 0 left to right or back, 1 down or up), the lines side by side */
static void flowed(AxControl *c, int x, int y, int w, int h)
{
    static const struct { unsigned char down, back, lines_back; } way[8] = {
        { 0, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 1, 1 }, { 1, 0, 0 }, { 1, 1, 0 }, { 1, 0, 1 }, { 1, 1, 1 } };
    struct ax_flow *f = c->flow;
    int s = f->style & 7, d = way[s].down, room = d ? h : w, across = d ? w : h;
    int at = 0, line = 0, thick = 0;
    for (int i = 0; i < c->nkids; i++) {
        AxControl *k = c->kids[i];
        int m[4];
        if (AX_NONVISUAL(k->kind) || !k->visible)
            continue;
        margins(k, m);
        int kw = k->width + m[0] + m[2], kh = k->height + m[1] + m[3], len = d ? kh : kw, th = d ? kw : kh;
        if (f->wrap && at && at + len > room)
            line += thick, at = thick = 0;
        int a = way[s].back ? room - at - len : at, l = way[s].lines_back ? across - line - th : line;
        k->left = x + (d ? l : a) + m[0], k->top = y + (d ? a : l) + m[1];
        at += len;
        if (th > thick)
            thick = th;
    }
}

/* the columns' widths, the rows' heights */
static void lines(AxControl *c, int d, int from, int room)
{
    struct ax_flow *f = c->flow;
    double parts = 0;
    int left = room, last = -1;
    for (int i = 0; i < f->n[d]; i++) {
        struct fl_line *l = &f->line[d][i];
        l->size = 0;
        if (l->style == AX_GSABSOLUTE)
            l->size = (int)l->value;
        else if (l->style == AX_GSAUTO) {
            for (int j = 0; j < f->nitems; j++) {
                const struct fl_item *t = &f->item[j];
                int m[4], al = t->c->align, own = d ? t->c->height : t->c->width;
                if (t->at[d] != i || t->span[d] != 1 || !t->c->visible || t->c->parent != c)
                    continue;
                margins(t->c, m);
                if (al == AX_ALCLIENT || al == (d ? AX_ALLEFT : AX_ALTOP) || al == (d ? AX_ALRIGHT : AX_ALBOTTOM) ||
                    (al == AX_ALNONE && (t->c->anchors & (d ? AX_AKBOTTOM : AX_AKRIGHT)) && (t->c->anchors & (d ? AX_AKTOP : AX_AKLEFT))))
                    own = d ? t->nh : t->nw;    /* (it is as large as its cell) */
                own += m[d] + m[d + 2];
                if (own > l->size)
                    l->size = own;
            }
        } else if (l->value > 0)
            parts += l->value, last = i;
        left -= l->size;
    }
    if (left < 0)
        left = 0;
    for (int i = 0, rest = left; i < f->n[d]; i++) {
        struct fl_line *l = &f->line[d][i];
        if (l->style == AX_GSPERCENT && l->value > 0) {
            l->size = i == last ? rest : (int)(left * l->value / parts);
            rest -= l->size;
        }
        l->pos = from, from += l->size;
    }
}

static int cell_box(const struct ax_flow *f, const int *at, const int *span, int *b)
{
    for (int d = 0; d < 2; d++) {
        if (at[d] < 0 || at[d] >= f->n[d])
            return 0;
        int e = at[d] + span[d];
        e = e > f->n[d] ? f->n[d] : e;
        b[d] = f->line[d][at[d]].pos, b[d + 2] = f->line[d][e - 1].pos + f->line[d][e - 1].size;
    }
    return 1;
}

static void gridded(AxControl *c, int x, int y, int w, int h)
{
    struct ax_flow *f = c->flow;
    lines(c, 0, x, w), lines(c, 1, y, h);
    for (int i = 0; i < c->nkids; i++) {
        AxControl *k = c->kids[i];
        struct fl_item *t = item_of(f, k);
        int b[4], m[4];
        if (!t || !cell_box(f, t->at, t->span, b))
            continue;
        margins(k, m);
        int cx = b[0] + m[0], cy = b[1] + m[1], cw = b[2] - m[2] - cx, ch = b[3] - m[3] - cy, al = k->align, a = k->anchors;
        cw = cw < 0 ? 0 : cw, ch = ch < 0 ? 0 : ch;
        int whole = al == AX_ALCLIENT, lr = al == AX_ALNONE && (a & AX_AKLEFT) && (a & AX_AKRIGHT),
            tb = al == AX_ALNONE && (a & AX_AKTOP) && (a & AX_AKBOTTOM);
        if (whole || lr || al == AX_ALTOP || al == AX_ALBOTTOM)
            k->width = cw;
        if (whole || tb || al == AX_ALLEFT || al == AX_ALRIGHT)
            k->height = ch;
        if (al == AX_ALRIGHT || (al == AX_ALNONE && !lr && (a & AX_AKRIGHT)))
            k->left = cx + cw - k->width;
        else if (al == AX_ALNONE && !(a & AX_AKLEFT))
            k->left = cx + (cw - k->width) / 2;
        else
            k->left = cx;
        if (al == AX_ALBOTTOM || (al == AX_ALNONE && !tb && (a & AX_AKBOTTOM)))
            k->top = cy + ch - k->height;
        else if (al == AX_ALNONE && !(a & AX_AKTOP))
            k->top = cy + (ch - k->height) / 2;
        else
            k->top = cy;
    }
}

/* ax_realign's: its children placed in its client area; 0 it is no such panel */
int ax_flow_arrange(AxControl *c, int x, int y, int w, int h)
{
    if (!c->flow)
        return 0;
    if (c->flow->grid)
        gridded(c, x, y, w, h);
    else
        flowed(c, x, y, w, h);
    int cw, ch;
    ax_client_area(c, &x, &y, &cw, &ch);
    for (int i = 0; i < c->nkids; i++)      /* (no anchor moves them, should it be a panel as any again) */
        c->kids[i]->base_w = cw, c->kids[i]->base_h = ch;
    return 1;
}

int ax_grid_panel_cell(AxControl *c, int col, int row, int *x1, int *y1, int *x2, int *y2)
{
    int at[2] = { col, row }, span[2] = { 1, 1 }, b[4], x, y, w, h;
    *x1 = *y1 = *x2 = *y2 = 0;
    if (!c || !c->flow || !c->flow->grid)
        return 0;
    ax_client_area(c, &x, &y, &w, &h);
    lines(c, 0, x, w), lines(c, 1, y, h);
    if (!cell_box(c->flow, at, span, b))
        return 0;
    *x1 = b[0], *y1 = b[1], *x2 = b[2], *y2 = b[3];
    return 1;
}
