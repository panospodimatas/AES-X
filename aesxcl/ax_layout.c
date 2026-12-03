/* AESXCL (A5): grid layouts -- TLayout, the .nform's grid of cells (NAppGUI's model, so gxBasic's and gxPascal's
 * forms keep their look): columns and rows, each as wide or high as its largest cell's natural size (or a size of its
 * own), a margin after each, the extra space shared by expand weights (none given: equally, NAppGUI's), each cell's
 * control filling its line or at its natural size left, centred or right (top, centred, bottom); a cell holds a
 * control or another layout.  A layout is a panel without a frame, or a group box (a framed group with its title).
 * It lays its cells out each time its container does (ax_realign); ax_layout_natural gives the size it wants.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

struct gl_line {
    int size, margin;                       /* size 0: its cells' natural */
    double expand;                          /* its share of the extra space (all 0: equal shares) */
    int natural, final, pos;
};

struct gl_cell {
    AxControl *c;
    int halign, valign;                     /* AX_LA_*; -1: the control's default */
    int fw, fh;                             /* a size of its own (0: the control's natural) */
    int nw, nh;                             /* the control's size when it was put: its natural one */
};

struct gridlayout {
    int ncols, nrows;
    struct gl_line *line[2];                /* columns, rows */
    int margin[4];                          /* top, right, bottom, left */
    struct gl_cell *cell;                   /* row by row */
};

static struct gridlayout *gl(const AxControl *c)
{
    return c && c->variant == VAR_LAYOUT ? c->ud : NULL;
}

void ax_layout_init(AxControl *c, int ncols, int nrows)
{
    struct gridlayout *g = calloc(1, sizeof(*g));
    g->ncols = ncols > 0 ? ncols : 1, g->nrows = nrows > 0 ? nrows : 1;
    g->line[0] = calloc((size_t)g->ncols, sizeof(struct gl_line));
    g->line[1] = calloc((size_t)g->nrows, sizeof(struct gl_line));
    g->cell = calloc((size_t)g->ncols * (size_t)g->nrows, sizeof(struct gl_cell));
    for (int i = 0; i < g->ncols * g->nrows; i++)
        g->cell[i].halign = g->cell[i].valign = -1;
    c->ud = g;
    c->variant = VAR_LAYOUT;
    c->vcl = "TLayout";
}

void ax_layout_free(AxControl *c)
{
    struct gridlayout *g = gl(c);
    if (!g)
        return;
    free(g->line[0]), free(g->line[1]), free(g->cell), free(g);
    c->ud = NULL;
}

AxControl *ax_create_layout(AxControl *parent, const char *name, int ncols, int nrows, const char *group)
{
    AxControl *c = ax_create(group ? AX_GROUPBOX : AX_PANEL, parent, name);
    if (!c)
        return NULL;
    if (group)
        ax_set_caption(c, group);
    else {
        ax_set_caption(c, "");
        ax_set_bevel_outer(c, AX_BVNONE);
    }
    ax_layout_init(c, ncols, nrows);
    return c;
}

static struct gl_cell *cell_at(struct gridlayout *g, int col, int row)
{
    return g && col >= 0 && row >= 0 && col < g->ncols && row < g->nrows ? &g->cell[row * g->ncols + col] : NULL;
}

void ax_layout_put(AxControl *layout, AxControl *c, int col, int row)
{
    struct gl_cell *k = cell_at(gl(layout), col, row);
    if (!k || !c)
        return;
    if (c->parent != layout)
        ax_set_parent(c, layout);
    k->c = c;
    k->nw = c->width, k->nh = c->height;
    c->align = AX_ALNONE;
    ax_changed(layout);
}

AxControl *ax_layout_get(const AxControl *layout, int col, int row)
{
    struct gl_cell *k = cell_at(gl(layout), col, row);
    return k ? k->c : NULL;
}

void ax_layout_cell(AxControl *layout, int col, int row, int halign, int valign, int width, int height)
{
    struct gl_cell *k = cell_at(gl(layout), col, row);
    if (!k)
        return;
    k->halign = halign, k->valign = valign, k->fw = width, k->fh = height;
    ax_changed(layout);
}

static void line_set(AxControl *layout, int di, int i, int size, int margin, double expand)
{
    struct gridlayout *g = gl(layout);
    if (!g || i < 0 || i >= (di ? g->nrows : g->ncols))
        return;
    struct gl_line *l = &g->line[di][i];
    l->size = size, l->margin = margin, l->expand = expand;
    ax_changed(layout);
}

void ax_layout_col(AxControl *layout, int col, int width, int margin, double expand) { line_set(layout, 0, col, width, margin, expand); }
void ax_layout_row(AxControl *layout, int row, int height, int margin, double expand) { line_set(layout, 1, row, height, margin, expand); }

void ax_layout_margins(AxControl *layout, int top, int right, int bottom, int left)
{
    struct gridlayout *g = gl(layout);
    if (!g)
        return;
    g->margin[0] = top, g->margin[1] = right, g->margin[2] = bottom, g->margin[3] = left;
    ax_changed(layout);
}

/* ---- sizes ------------------------------------------------------------------------------------------------------ */

static void insets(const AxControl *c, int *l, int *t, int *r, int *b)
{
    int x, y, w, h;
    ax_client_area(c, &x, &y, &w, &h);
    *l = x, *t = y, *r = c->width - x - w, *b = c->height - y - h;
}

/* a control's natural size: its text's for those sized by it, a layout's its cells', else as it was made */
static void natural(const struct gl_cell *k, int *w, int *h)
{
    AxControl *c = k->c;
    int lh = ax_line_height();
    *w = k->nw, *h = k->nh;
    if (gl(c)) {
        int l, t, r, b;
        ax_layout_natural(c, w, h);
        insets(c, &l, &t, &r, &b);
        *w += l + r, *h += t + b;
    } else
        switch (c->kind) {
        case AX_LABEL:
            *w = ax_text_width(c->shown ? c->shown : ""), *h = lh;
            break;
        case AX_BUTTON:
            *w = ax_text_width(c->shown ? c->shown : "") + 24, *h = 25;
            if (*w < 64)
                *w = 64;
            break;
        case AX_CHECKBOX:
        case AX_RADIOBUTTON:
            *w = ax_text_width(c->shown ? c->shown : "") + 24, *h = lh + 4;
            break;
        default:
            break;
        }
    if (k->fw > 0)
        *w = k->fw;
    if (k->fh > 0)
        *h = k->fh;
}

/* a control's alignment in its cell when the form says none (NAppGUI's: layout.c's layout_<control>) */
static int default_align(const AxControl *c, int di)
{
    enum { L = AX_LA_START, C = AX_LA_CENTER, F = AX_LA_FILL };
    switch (c->kind) {
    case AX_LABEL: return di ? C : L;
    case AX_CHECKBOX: case AX_RADIOBUTTON: return di ? C : L;
    case AX_BUTTON: case AX_BITBTN: case AX_EDIT: case AX_COMBOBOX: case AX_COLORBOX: case AX_PROGRESSBAR:
    case AX_DATETIMEPICKER:
        return di ? C : F;
    case AX_TRACKBAR: return ax_orientation(c) == AX_VERTICAL ? (di ? F : C) : (di ? C : F);
    case AX_SPEEDBUTTON: case AX_TOOLBUTTON: return C;
    case AX_BEVEL:
        if (c->variant == VAR_HLINE) return di ? C : F;
        if (c->variant == VAR_VLINE) return di ? F : C;
        return F;
    default: return F;
    }
}

/* one direction's lines: their natural sizes, then the extra (or missing) space shared, then their places */
static void lines(struct gridlayout *g, int di, int avail, int start, int *natural_total)
{
    int n = di ? g->nrows : g->ncols, other = di ? g->ncols : g->nrows;
    struct gl_line *ln = g->line[di];
    int total = 0;
    double weights = 0;
    int any = 0;
    for (int i = 0; i < n; i++) {
        int m = 0;
        for (int j = 0; j < other; j++) {
            struct gl_cell *k = di ? &g->cell[i * g->ncols + j] : &g->cell[j * g->ncols + i];
            if (!k->c)
                continue;
            int w, h;
            natural(k, &w, &h);
            if ((di ? h : w) > m)
                m = di ? h : w;
        }
        ln[i].natural = ln[i].size > 0 ? ln[i].size : m;
        total += ln[i].natural + (i + 1 < n ? ln[i].margin : 0);
        if (ln[i].expand > 0)
            any = 1;
    }
    if (natural_total)
        *natural_total = total;
    for (int i = 0; i < n; i++)
        weights += any ? ln[i].expand : 1.0;
    int extra = avail - total, given = 0, last = -1;
    for (int i = 0; i < n; i++)
        if (any ? ln[i].expand > 0 : 1)
            last = i;
    int pos = start;
    for (int i = 0; i < n; i++) {
        double wgt = any ? ln[i].expand : 1.0;
        int inc = 0;
        if (weights > 0 && wgt > 0)
            inc = i == last ? extra - given : (int)(extra * wgt / weights + (extra >= 0 ? 0.5 : -0.5));
        given += inc;
        ln[i].final = ln[i].natural + inc;
        if (ln[i].final < 0)
            ln[i].final = 0;
        ln[i].pos = pos;
        pos += ln[i].final + (i + 1 < n ? ln[i].margin : 0);
    }
}

void ax_layout_natural(AxControl *layout, int *w, int *h)
{
    struct gridlayout *g = gl(layout);
    *w = *h = 0;
    if (!g)
        return;
    int tw, th;
    lines(g, 0, 0, 0, &tw);
    lines(g, 1, 0, 0, &th);
    *w = tw + g->margin[1] + g->margin[3];
    *h = th + g->margin[0] + g->margin[2];
}

/* its cells laid out in its client (ax_realign's, before its children's own) */
void ax_layout_arrange(AxControl *layout)
{
    struct gridlayout *g = gl(layout);
    if (!g)
        return;
    int x, y, w, h;
    ax_client_area(layout, &x, &y, &w, &h);
    lines(g, 0, w - g->margin[1] - g->margin[3], x + g->margin[3], NULL);
    lines(g, 1, h - g->margin[0] - g->margin[2], y + g->margin[0], NULL);
    for (int r = 0; r < g->nrows; r++)
        for (int c = 0; c < g->ncols; c++) {
            struct gl_cell *k = &g->cell[r * g->ncols + c];
            if (!k->c || k->c->parent != layout)
                continue;
            int nw, nh;
            natural(k, &nw, &nh);
            int ha = k->halign >= 0 ? k->halign : default_align(k->c, 0);
            int va = k->valign >= 0 ? k->valign : default_align(k->c, 1);
            struct gl_line *cl = &g->line[0][c], *rl = &g->line[1][r];
            int cw = ha == AX_LA_FILL ? cl->final : nw < cl->final ? nw : cl->final;
            int ch = va == AX_LA_FILL ? rl->final : nh < rl->final ? nh : rl->final;
            int cx = cl->pos + (ha == AX_LA_CENTER ? (cl->final - cw) / 2 : ha == AX_LA_END ? cl->final - cw : 0);
            int cy = rl->pos + (va == AX_LA_CENTER ? (rl->final - ch) / 2 : va == AX_LA_END ? rl->final - ch : 0);
            k->c->left = cx, k->c->top = cy, k->c->width = cw, k->c->height = ch;
            k->c->base_w = -1;              /* (its anchors: the layout's, not the align's) */
        }
}
