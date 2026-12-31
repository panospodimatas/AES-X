/* AESXCL (A3c): TStringGrid and TDrawGrid -- self-drawn (G_USERDEF): fixed rows and columns drawn as header
 * sections, the cells scrolled under them (only those that show drawn), the current cell, columns sized with
 * the mouse (goColSizing), and the cells typed into (goEditing) by the AES's editor object in a tree of its own,
 * over the cell.  A draw grid's cells are the program's to draw: OnDrawCell on the grid's Canvas (A6a), each cell
 * a paint of its own put on the window over what the grid drew there.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"

struct griddata {
    int cols, rows, fcols, frows, defw, defh, options;
    int *colw;
    struct gridcol { int align, title; uint32_t back, ink; } *colx;    /* (A13) as ax_set_col_look says */
    char **cells;                           /* cols * rows (a string grid's) */
    int col, row, top, left;                /* the current cell; the first scrolled row and column shown */
    struct ax_sb vsb, hsb;
    int vsb_on, hsb_on, drag, sizing, size_x0, size_w0;
    OBJECT pt[1];                           /* the editor's own tree */
    XEDITINFO *xe;
    char *buf;
    int pt_ready, editing;
    int dcol, drow, dx1, dy1, dx2, dy2;     /* the cell OnDrawCell draws; dcol -1 none */
    AxGridQueryEvent query;                 /* (A13) may it */
    void *query_data;
    int ext_pos, ext_max;                   /* the bar shows other rows than its own (a dataset's): ext_max -1 its own */
    int mark_row, mark;                     /* the record's sign in the first fixed column */
    int tcol, trow;                         /* the fixed cell the mouse went down on; tcol -1 none */
    int press_x, moving, moveto;            /* drag 4: the column moved, where to */
    unsigned char *rsel;                    /* each row's: drawn as chosen; NULL none is */
    int keys;                               /* ax_grid_keys */
    int btn, btn_in;                        /* the editor's button (AX_GB...), pressed */
    struct listdata *pick;                  /* its list */
};

static struct griddata *gd(const AxControl *c)
{
    return c && (c->kind == AX_STRINGGRID || c->kind == AX_DRAWGRID) ? c->ud : NULL;
}

static void resize_cells(struct griddata *d, int cols, int rows)
{
    if (cols < 1)
        cols = 1;
    if (rows < 1)
        rows = 1;
    char **cells = calloc((size_t)cols * rows, sizeof(char *));
    int *colw = calloc((size_t)cols, sizeof(int));
    struct gridcol *colx = calloc((size_t)cols, sizeof(*colx));
    for (int c = 0; c < cols; c++) {
        colw[c] = c < d->cols && d->colw ? d->colw[c] : d->defw;
        if (c < d->cols && d->colx)
            colx[c] = d->colx[c];
        else
            colx[c].align = colx[c].title = AX_TALEFTJUSTIFY, colx[c].back = colx[c].ink = AX_CLNONE;
    }
    for (int r = 0; r < d->rows; r++)
        for (int c = 0; c < d->cols; c++) {
            char *s = d->cells ? d->cells[r * d->cols + c] : NULL;
            if (c < cols && r < rows)
                cells[r * cols + c] = s;
            else
                free(s);
        }
    if (d->rsel) {
        unsigned char *rsel = calloc((size_t)rows, 1);
        memcpy(rsel, d->rsel, (size_t)(rows < d->rows ? rows : d->rows));
        free(d->rsel);
        d->rsel = rsel;
    }
    free(d->cells), free(d->colw), free(d->colx);
    d->colx = colx;
    d->cells = cells, d->colw = colw, d->cols = cols, d->rows = rows;
    if (d->fcols >= cols)
        d->fcols = cols - 1;
    if (d->frows >= rows)
        d->frows = rows - 1;
    if (d->col >= cols || d->col < d->fcols)
        d->col = d->fcols;
    if (d->row >= rows || d->row < d->frows)
        d->row = d->frows;
}

static void grid_init(AxControl *c)
{
    struct griddata *d = calloc(1, sizeof(*d));
    d->defw = 64, d->defh = 24, d->fcols = 1, d->frows = 1;
    d->options = AX_GOFIXEDVERTLINE | AX_GOFIXEDHORZLINE | AX_GOVERTLINE | AX_GOHORZLINE | AX_GORANGESELECT;
    resize_cells(d, 5, 5);
    d->col = d->row = 1, d->top = 1, d->left = 1;
    d->dcol = d->tcol = d->ext_max = d->keys = -1;
    d->vsb.vert = 1, d->vsb.small = 1, d->hsb.small = 1;
    d->buf = calloc(1, AX_EDIT_ROOM);
    c->ud = d;
    c->tab_stop = 1;
    c->width = 320, c->height = 120;
}

static void pick_free(struct griddata *d)
{
    if (!d->pick)
        return;
    ax_strings_clear(&d->pick->it);
    free(d->pick->it.s), free(d->pick->it.fl), free(d->pick->it.obj), free(d->pick);
    d->pick = NULL;
}

static void grid_fini(AxControl *c)
{
    struct griddata *d = c->ud;
    pick_free(d);
    free(d->rsel);
    for (int i = 0; i < d->cols * d->rows; i++)
        free(d->cells[i]);
    free(d->cells), free(d->colw), free(d->colx), free(d->buf);
    if (d->xe)
        edit_delete(d->xe);
    free(d);
}

/* ---- geometry (control-relative; the frame is 2 pixels) ---------------------------------------------------- */

static int fixed_w(const struct griddata *d)
{
    int w = 0;
    for (int c = 0; c < d->fcols; c++)
        w += d->colw[c];
    return w;
}

/* a column's x, -1 when it is scrolled out of sight */
static int col_x(const struct griddata *d, int col)
{
    int x = 2;
    if (col < d->fcols) {
        for (int c = 0; c < col; c++)
            x += d->colw[c];
        return x;
    }
    if (col < d->left)
        return -1;
    x += fixed_w(d);
    for (int c = d->left; c < col; c++)
        x += d->colw[c];
    return x;
}

static int row_y(const struct griddata *d, int row)
{
    if (row < d->frows)
        return 2 + row * d->defh;
    if (row < d->top)
        return -1;
    return 2 + d->frows * d->defh + (row - d->top) * d->defh;
}

/* the area for cells (inside the frame, less the bars) and the bars' places */
static void layout(AxControl *c, struct griddata *d, int *aw, int *ah)
{
    short sw = ax_sb_size();
    int bars = ax_more(c, AM_GRIDBARS);     /* TScrollStyle: 1 across, 2 upright */
    *aw = c->width - 4, *ah = c->height - 4;
    int need_w = fixed_w(d);
    for (int k = d->fcols; k < d->cols; k++)
        need_w += d->colw[k];
    int need_h = d->ext_max >= 0 ? (d->ext_max > 0 ? *ah + 1 : 0) : d->rows * d->defh;
    if (!(bars & 1))
        need_w = 0;
    if (!(bars & 2))
        need_h = 0;
    d->vsb_on = need_h > *ah, d->hsb_on = need_w > *aw;
    if (d->vsb_on)
        *aw -= sw;
    if (!d->hsb_on && need_w > *aw)
        d->hsb_on = 1;
    if (d->hsb_on)
        *ah -= sw;
    if (!d->vsb_on && need_h > *ah && d->ext_max < 0)
        d->vsb_on = 1, *aw -= sw;
    int vis_rows = (*ah - d->frows * d->defh) / d->defh;
    if (vis_rows < 1)
        vis_rows = 1;
    int maxtop = d->rows - vis_rows;
    if (maxtop < d->frows)
        maxtop = d->frows;
    if (d->top > maxtop)
        d->top = maxtop;
    if (d->top < d->frows)
        d->top = d->frows;
    int room = *aw - fixed_w(d), vis_cols = 0, acc = 0;
    for (int k = d->cols - 1; k >= d->fcols && acc + d->colw[k] <= room; k--)
        acc += d->colw[k], vis_cols++;
    int maxleft = d->cols - (vis_cols > 0 ? vis_cols : 1);
    if (maxleft < d->fcols)
        maxleft = d->fcols;
    if (d->left > maxleft)
        d->left = maxleft;
    if (d->left < d->fcols)
        d->left = d->fcols;
    d->vsb.x = (short)(c->width - 2 - sw), d->vsb.y = 2, d->vsb.w = sw, d->vsb.h = (short)*ah;
    ax_sb_set(&d->vsb, d->frows, d->rows - 1, vis_rows, d->top);
    if (d->ext_max >= 0)
        ax_sb_set(&d->vsb, 0, d->ext_max, 1, d->ext_pos);
    d->vsb.large = vis_rows;
    d->hsb.x = 2, d->hsb.y = (short)(c->height - 2 - sw), d->hsb.w = (short)*aw, d->hsb.h = sw;
    ax_sb_set(&d->hsb, d->fcols, maxleft, 1, d->left);
    d->hsb.large = 1;
    d->vsb.hover = d->hsb.hover = ax_is_hot(c);
    d->vsb.disabled = d->hsb.disabled = !ax_effectively_enabled(c);
}

static const char *cell(const struct griddata *d, int col, int row)
{
    const char *s = col >= 0 && col < d->cols && row >= 0 && row < d->rows ? d->cells[row * d->cols + col] : NULL;
    return s ? s : "";
}

/* the program's answer; 1 when it does not say */
static int ask(AxControl *c, struct griddata *d, int what, int col, int row)
{
    return d->query ? d->query(c, what, col, row, d->query_data) : 1;
}

/* ---- the editor ----------------------------------------------------------------------------------------------- */

static void editor_place(AxControl *c, struct griddata *d)
{
    if (!d->pt_ready) {
        d->xe = edit_create();
        memset(d->pt, 0, sizeof(d->pt));
        d->pt[0].ob_next = d->pt[0].ob_head = d->pt[0].ob_tail = NIL;
        d->pt[0].ob_type = G_EDIT, d->pt[0].ob_flags = OF_LASTOB;
        d->pt[0].ob_spec.indirect = d->xe;
        edit_set_buf(d->pt, 0, d->buf, AX_EDIT_ROOM);
        short pts, id = ax_ui_font(&pts);
        edit_set_font(d->pt, 0, id, pts, (short)ax_line_height(), 0);
        edit_x_mode(d->pt, 0, EDIT_X_SINGLE, 0, 0);
        d->pt_ready = 1;
    }
    short ax, ay;
    ax_abs_xy(c, &ax, &ay);
    int x = col_x(d, d->col), y = row_y(d, d->row);
    d->pt[0].ob_x = (short)(ax + x + 1), d->pt[0].ob_y = (short)(ay + y + 1);
    int w = d->colw[d->col] - 2 - (d->btn ? ax_sb_size() : 0);
    d->pt[0].ob_width = (short)(w > 0 ? w : 0), d->pt[0].ob_height = (short)(d->defh - 2);
}

/* the editor's text another: all of it selected */
static void editor_text(struct griddata *d, const char *s)
{
    edit_x_set_text(d->pt, 0, s);
    edit_x_select(d->pt, 0, 0, (long)strlen(d->buf));
}

static void editor_end(AxControl *c, struct griddata *d, int keep);

/* the editor's list dropped down, or its "..." clicked */
static void editor_button(AxControl *c, struct griddata *d)
{
    if (!d->editing || !d->btn)
        return;
    if (d->btn == AX_GBELLIPSIS) {
        char *was = ax_strdup(cell(d, d->col, d->row));
        ask(c, d, AX_GQELLIPSIS, d->col, d->row);
        if (ax_alive(c) && d->editing && strcmp(was, cell(d, d->col, d->row)))     /* (it has put another there) */
            editor_text(d, cell(d, d->col, d->row));
        free(was);
        if (ax_alive(c))
            ax_invalidate(c);
        return;
    }
    if (!ask(c, d, AX_GQDROP, d->col, d->row) || !d->pick || !d->editing)
        return;
    int w = d->colw[d->col], n = d->pick->it.n;
    for (int i = 0; i < n; i++) {
        int tw = ax_text_width(d->pick->it.s[i]) + 10 + (n > d->pick->dropcount ? ax_sb_size() : 0);
        if (tw > w)
            w = tw;
    }
    int k = ax_drop_list(c, d->pick, col_x(d, d->col), row_y(d, d->row), w, d->defh);
    if (!ax_alive(c) || !d->editing)
        return;
    if (k >= 0) {
        if (ask(c, d, AX_GQPICKED, k, d->row))
            editor_end(c, d, 0);
        else if (d->editing && k < d->pick->it.n)
            editor_text(d, d->pick->it.s[k]);
    }
    ax_invalidate(c);
}

static void editor_start(AxControl *c, struct griddata *d, const char *with)
{
    if (c->kind != AX_STRINGGRID || !(d->options & AX_GOEDITING) || col_x(d, d->col) < 0 || row_y(d, d->row) < 0)
        return;
    if (d->editing || !ask(c, d, AX_GQEDIT, d->col, d->row))
        return;
    int drop = 0;
    d->btn = d->query ? ask(c, d, AX_GQBUTTON, d->col, d->row) : 0, d->btn_in = 0;
    if (with && d->btn == AX_GBLISTONLY)
        with = NULL, drop = 1;
    editor_place(c, d);
    edit_x_set_text(d->pt, 0, with ? with : cell(d, d->col, d->row));
    if (!with)
        edit_x_select(d->pt, 0, 0, (long)strlen(d->buf));
    edit_open(d->pt, 0);
    d->editing = 1;
    ax_invalidate(c);
    if (drop)
        editor_button(c, d);
}

static void editor_end(AxControl *c, struct griddata *d, int keep)
{
    if (!d->editing)
        return;
    edit_close(d->pt, 0);
    d->editing = 0;
    if (keep && strcmp(d->buf, cell(d, d->col, d->row))) {
        free(d->cells[d->row * d->cols + d->col]);
        d->cells[d->row * d->cols + d->col] = ax_strdup(d->buf);
        ax_fire(c, EV_CHANGE);              /* OnSetEditText */
    }
    ax_invalidate(c);
}

/* ---- drawing -------------------------------------------------------------------------------------------------- */

/* OnDrawCell for a cell at cx, ry in the grid (sx, sy on the screen): its paint, then on the window */
static void draw_cell(AxControl *c, struct griddata *d, int k, int r, int cx, int ry, int cw, int ch, short sx,
                      short sy, int fixed, int foc)
{
    AxCanvas *cv = ax_canvas(c);
    int state = (fixed ? AX_GDFIXED : 0) | (r == d->row && k == d->col ? AX_GDSELECTED | (foc ? AX_GDFOCUSED : 0) : !fixed && d->rsel && d->rsel[r] ? AX_GDSELECTED : 0);
    ax_cv_paint_part(cv, cx, ry, cw, ch, AX_CLNONE);
    d->dcol = k, d->drow = r, d->dx1 = cx, d->dy1 = ry, d->dx2 = cx + cw, d->dy2 = ry + ch;
    ((AxDrawCellEvent)c->ev[EV_DRAWCELL].fn)(c, k, r, cx, ry, cx + cw, ry + ch, state, c->ev[EV_DRAWCELL].data);
    d->dcol = -1;
    int w, h;
    uint32_t *px = ax_cv_paint_end(cv, &w, &h);
    if (px) {
        ax_look_image(px, w, h, sx, sy, 0);
        free(px);
    }
}

void ax_on_draw_cell(AxControl *c, AxDrawCellEvent fn, void *data)
{
    if (gd(c)) {
        ax_set_ev(c, EV_DRAWCELL, (void (*)(void))fn, data);
        ax_invalidate(c);
    }
}

int ax_drawing_cell(const AxControl *c, int *col, int *row, int *x1, int *y1, int *x2, int *y2)
{
    const struct griddata *d = gd(c);
    if (!d || d->dcol < 0)
        return 0;
    *col = d->dcol, *row = d->drow, *x1 = d->dx1, *y1 = d->dy1, *x2 = d->dx2, *y2 = d->dy2;
    return 1;
}

/* the sign of the current record, middle at mx, my: an arrow, being changed, being added */
static void draw_mark(int kind, short mx, short my, short pen)
{
    if (kind == AX_GMARROW)
        for (int i = 0; i < 5; i++)
            ax_fill((short)(mx - 2 + i), (short)(my - 4 + i), 1, (short)(9 - 2 * i), pen);
    else if (kind == AX_GMEDIT) {
        ax_fill((short)(mx - 2), (short)(my - 5), 5, 1, pen), ax_fill((short)(mx - 2), (short)(my + 5), 5, 1, pen);
        ax_fill(mx, (short)(my - 4), 1, 9, pen);
    } else if (kind == AX_GMINSERT) {
        ax_fill(mx, (short)(my - 4), 1, 9, pen), ax_fill((short)(mx - 4), my, 9, 1, pen);
        for (int i = -3; i <= 3; i++)
            ax_fill((short)(mx + i), (short)(my + i), 1, 1, pen), ax_fill((short)(mx + i), (short)(my - i), 1, 1, pen);
    }
}

static void grid_draw(AxControl *c, short x, short y, short w, short h)
{
    struct griddata *d = c->ud;
    int aw, ah;
    layout(c, d, &aw, &ah);
    int dis = !ax_effectively_enabled(c), foc = ax_has_keys(c);
    ax_part(AXP_FIELD, (foc ? AXS_FOCUSED : 0) | (dis ? AXS_DISABLED : 0), x, y, w, h);
    short line = ax_pen(TC_SCROLL_LINE), ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    int fixedc = ax_more(c, AM_FIXEDCOLOR), lw = ax_more(c, AM_GRIDLINE);
    ax_clip_push((short)(x + 2), (short)(y + 2), (short)aw, (short)ah);
    for (int r = 0; r < d->rows; r++) {
        int ry = row_y(d, r);
        if (ry < 0)
            continue;
        if (ry >= 2 + ah)
            break;
        for (int k = 0; k < d->cols; k++) {
            int cx = col_x(d, k);
            if (cx < 0)
                continue;
            if (cx >= 2 + aw)
                break;
            short sx = (short)(x + cx), sy = (short)(y + ry), cw = (short)d->colw[k], ch = (short)d->defh;
            int fixed = k < d->fcols || r < d->frows;
            short pen = ink;
            if (fixed) {
                if (fixedc != -1) {         /* FixedColor: a face of the program's */
                    ax_fill(sx, sy, cw, ch, ax_rgb_pen((uint32_t)fixedc));
                    ax_frame(sx, sy, cw, ch, line);
                } else
                    ax_part(AXP_HEADER, d->tcol == k && d->trow == r ? AXS_PRESSED : 0, sx, sy, cw, ch);
                if (d->mark && k == 0 && d->fcols && r == d->mark_row)
                    draw_mark(d->mark, (short)(sx + cw / 2), (short)(sy + ch / 2), ink);
            } else {
                if (d->colx[k].back != AX_CLNONE)
                    ax_fill(sx, sy, cw, ch, ax_rgb_pen(d->colx[k].back));
                if (d->colx[k].ink != AX_CLNONE && !dis)
                    pen = ax_rgb_pen(d->colx[k].ink);
                int cur = r == d->row && (k == d->col || (d->options & AX_GOROWSELECT));
                int mark = d->rsel && d->rsel[r];
                if ((mark || (cur && (foc || (d->options & AX_GOROWSELECT)))) && !(d->editing && k == d->col && r == d->row)) {
                    ax_fill(sx, sy, cw, ch, ax_pen(foc ? TC_SELECTED : TC_BUTTON_SELECTED));
                    pen = ax_pen(foc ? TC_SELECTED_TEXT : TC_INK);
                }
                if ((d->options & AX_GOVERTLINE))
                    ax_fill((short)(sx + cw - lw), sy, (short)lw, ch, line);
                if ((d->options & AX_GOHORZLINE))
                    ax_fill(sx, (short)(sy + ch - lw), cw, (short)lw, line);
            }
            if (c->kind == AX_STRINGGRID && !(d->editing && k == d->col && r == d->row)) {
                ax_clip_push((short)(sx + 3), sy, (short)(cw - 6), ch);
                ax_draw_text_in((short)(sx + 3), sy, (short)(cw - 6), ch, cell(d, k, r), pen,
                                r < d->frows ? d->colx[k].title : d->colx[k].align);
                ax_clip_pop();
            }
            if (c->ev[EV_DRAWCELL].fn && !(d->editing && k == d->col && r == d->row))
                draw_cell(c, d, k, r, cx, ry, cw, ch, sx, sy, fixed, foc);
            if (!fixed && foc && r == d->row && k == d->col && !d->editing && !(d->options & AX_GOROWSELECT))
                ax_focus_rect(sx, sy, (short)(cw - 1), (short)(ch - 1));
        }
    }
    if (d->editing) {                       /* the editor over its cell */
        editor_place(c, d);
        short cx, cy, cw, ch;
        aes_objc_clip(&cx, &cy, &cw, &ch);
        objc_draw(d->pt, 0, 0, cx, cy, cw, ch);
        if (d->btn) {
            short bw = ax_sb_size(), bx = (short)(d->pt[0].ob_x + d->pt[0].ob_width), by = d->pt[0].ob_y, bh = d->pt[0].ob_height;
            ax_part(d->btn == AX_GBELLIPSIS ? AXP_PUSHBUTTON : AXP_COMBO_BUTTON, d->btn_in ? AXS_PRESSED : 0, bx, by, bw, bh);
            if (d->btn == AX_GBELLIPSIS)
                for (int i = -1; i <= 1; i++)
                    ax_fill((short)(bx + bw / 2 + i * 3), (short)(by + bh / 2 + 2), 2, 2, ink);
        }
    }
    if (d->drag == 4 && d->moveto != d->moving && col_x(d, d->moveto) >= 0) {      /* where the column will be */
        int mx = col_x(d, d->moveto) + (d->moveto > d->moving ? d->colw[d->moveto] : 0);
        ax_fill((short)(x + mx - 1), (short)(y + 2), 3, (short)ah, ax_pen(TC_SELECTED));
    }
    ax_clip_pop();
    if (d->vsb_on)
        ax_sb_draw(&d->vsb, x, y);
    if (d->hsb_on)
        ax_sb_draw(&d->hsb, x, y);
    if (d->vsb_on && d->hsb_on)
        ax_part(AXP_SCROLL_CORNER, 0, (short)(x + d->vsb.x), (short)(y + d->hsb.y), d->vsb.w, d->hsb.h);
}

/* ---- the current cell ------------------------------------------------------------------------------------------ */

static void show_cell(AxControl *c, struct griddata *d)
{
    int aw, ah;
    layout(c, d, &aw, &ah);
    int vis_rows = (ah - d->frows * d->defh) / d->defh;
    if (vis_rows < 1)
        vis_rows = 1;
    if (d->row < d->top)
        d->top = d->row;
    if (d->row >= d->top + vis_rows)
        d->top = d->row - vis_rows + 1;
    if (d->col < d->left)
        d->left = d->col;
    while (d->left < d->col) {              /* the column's right edge inside */
        int x = col_x(d, d->col);
        if (x >= 0 && x + d->colw[d->col] <= 2 + aw)
            break;
        d->left++;
    }
}

static void go(AxControl *c, struct griddata *d, int col, int row)
{
    int row0 = row;
    if (col < d->fcols)
        col = d->fcols;
    if (col >= d->cols)
        col = d->cols - 1;
    if (row < d->frows)
        row = d->frows;
    if (row >= d->rows)
        row = d->rows - 1;
    /* (a dataset's grid: the rows above and below are the program's to bring) */
    if (col == d->col && row == d->row && (d->ext_max < 0 || row0 == row))
        return;
    editor_end(c, d, 1);
    if (!ask(c, d, AX_GQSELECT, col, d->ext_max < 0 ? row : row0))
        return;
    if (col >= d->cols || row >= d->rows || (col == d->col && row == d->row))
        return;
    d->col = col, d->row = row;
    show_cell(c, d);
    ax_invalidate(c);
    ax_fire(c, EV_SELECT);                  /* OnSelectCell */
}

/* the free column at x; past the last the last, before the first the first */
static int free_col_at(const struct griddata *d, int x)
{
    int last = d->left;
    for (int k = d->left; k < d->cols; k++) {
        if (x < col_x(d, k))
            break;
        last = k;
    }
    return last;
}

/* the editor's button is at x, y */
static int on_button(const struct griddata *d, int x, int y)
{
    int cx = col_x(d, d->col), ry = row_y(d, d->row), r = cx + d->colw[d->col] - 1;
    return d->editing && d->btn && x >= r - ax_sb_size() && x < r && y >= ry && y < ry + d->defh;
}

static void mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    struct griddata *d = c->ud;
    int aw, ah;
    layout(c, d, &aw, &ah);
    if (d->btn_in && ev != AXM_DOWN) {      /* the editor's "...": clicked when it is let go on it */
        if (ev == AXM_UP) {
            d->btn_in = 0;
            ax_invalidate(c);
            if (on_button(d, x, y))
                editor_button(c, d);
        }
        return;
    }
    if (ev == AXM_DOWN) {
        d->drag = d->btn_in = 0;
        d->tcol = -1;
        d->press_x = x;
        if (d->vsb_on && ax_sb_hit(&d->vsb, x, y))
            d->drag = 1;
        else if (d->hsb_on && ax_sb_hit(&d->hsb, x, y))
            d->drag = 2;
        else if ((d->options & AX_GOCOLSIZING) && y < 2 + d->frows * d->defh) {
            for (int k = 0; k < d->cols && !d->drag; k++) {    /* a fixed row's column edge: sized */
                int cx = col_x(d, k);
                if (cx >= 0 && x >= cx + d->colw[k] - 3 && x <= cx + d->colw[k] + 3)
                    d->drag = 3, d->sizing = k, d->size_x0 = x, d->size_w0 = d->colw[k];
            }
        }
    }
    if (d->drag == 1 || d->drag == 2) {
        struct ax_sb *s = d->drag == 1 ? &d->vsb : &d->hsb;
        if (ax_sb_mouse(s, ev, x, y) || ev != AXM_HOLD) {
            editor_end(c, d, 1);
            if (d->drag == 1 && d->ext_max >= 0) {
                if (s->pos != d->ext_pos)
                    ask(c, d, AX_GQSCROLL, 0, s->pos);
            } else if (d->drag == 1)
                d->top = s->pos;
            else
                d->left = s->pos;
            ax_invalidate(c);
        }
        return;
    }
    if (d->drag == 3) {
        if (ev == AXM_HOLD) {
            int w = d->size_w0 + (x - d->size_x0);
            d->colw[d->sizing] = w < 8 ? 8 : w;
            ax_invalidate(c);
        } else if (ev == AXM_UP) {
            ax_fire(c, EV_SECTIONRESIZE);
        }
        return;
    }
    if (ev == AXM_HOLD && d->tcol >= d->fcols && d->trow < d->frows && (d->options & AX_GOCOLMOVING) &&
        (x > d->press_x + 5 || x < d->press_x - 5)) {
        d->drag = 4, d->moving = d->moveto = d->tcol, d->tcol = -1;
        editor_end(c, d, 1);
    }
    if (d->drag == 4) {
        int to = free_col_at(d, x);
        if (ev == AXM_HOLD && to != d->moveto) {
            d->moveto = to;
            ax_invalidate(c);
        } else if (ev == AXM_UP) {
            int from = d->moving;
            d->drag = 0;
            ax_invalidate(c);
            if (to != from && ask(c, d, AX_GQMOVE, from, to)) {
                ax_grid_move_col(c, from, to);
                ask(c, d, AX_GQMOVED, from, to);
            }
        }
        return;
    }
    if (ev == AXM_UP && d->tcol >= 0) {     /* a fixed cell clicked: let go on it */
        int k = d->tcol, r = d->trow, cx = col_x(d, k), ry = row_y(d, r);
        d->tcol = -1;
        ax_invalidate(c);
        if (cx >= 0 && ry >= 0 && x >= cx && x < cx + d->colw[k] && y >= ry && y < ry + d->defh)
            ask(c, d, AX_GQTITLE, k, r);
        return;
    }
    if (ev != AXM_DOWN)
        return;
    for (int r = 0; r < d->rows; r++) {
        int ry = row_y(d, r);
        if (ry < 0 || y < ry || y >= ry + d->defh)
            continue;
        for (int k = 0; k < d->cols; k++) {
            int cx = col_x(d, k);
            if (cx < 0 || x < cx || x >= cx + d->colw[k])
                continue;
            if (k < d->fcols || r < d->frows) {
                if (d->query || (d->options & AX_GOCOLMOVING)) {
                    d->tcol = k, d->trow = r;
                    ax_invalidate(c);
                }
                return;
            }
            if (k == d->col && r == d->row && d->editing) {    /* in the editor: its cursor */
                if (d->btn == AX_GBELLIPSIS && on_button(d, x, y)) {
                    d->btn_in = 1;
                    ax_invalidate(c);
                    return;
                }
                if (d->btn == AX_GBLISTONLY || on_button(d, x, y)) {
                    editor_button(c, d);
                    return;
                }
                short ax, ay;
                ax_abs_xy(c, &ax, &ay);
                edit_x_point(d->pt, 0, c->form->f->whandle, (short)(ax + x), (short)(ay + y), 0, (short)(clicks >= 2));
                return;
            }
            {
                int was = k == d->col && r == d->row && !(ks & (AX_SSSHIFT | AX_SSCTRL));
                if (!ask(c, d, AX_GQPRESS, k, r))
                    return;
                go(c, d, k, r);
                if (d->ext_max >= 0 ? was && clicks < 2 : clicks >= 2)     /* (a data grid's: a click on the cell it is on) */
                    editor_start(c, d, NULL);
            }
            return;
        }
    }
}

static void grid_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    struct griddata *d = c->ud;
    d->keys = ks & (AX_SSSHIFT | AX_SSCTRL | AX_SSALT);
    mouse(c, ev, x, y, clicks, ks);
    if (ax_alive(c))
        d->keys = -1;
}

static int do_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct griddata *d = c->ud;
    int scan = key >> 8, ctrl = (ks & AX_SSCTRL) != 0;
    if (d->options & AX_GOEDITING && d->query && ((scan == 0x50 && (ks & AX_SSALT)) || (d->editing && scan == 0x3E))) {
        int b = d->editing ? d->btn : ask(c, d, AX_GQBUTTON, d->col, d->row);      /* Alt+Down, F4: its list */
        if (b == AX_GBLIST || b == AX_GBLISTONLY) {
            editor_start(c, d, NULL);
            editor_button(c, d);
            return 1;
        }
    }
    if (d->editing && d->btn == AX_GBELLIPSIS && ctrl && scan == 0x1C) {
        editor_button(c, d);
        return 1;
    }
    if (d->editing) {
        if (scan == 0x1C || scan == 0x72) {         /* Return: kept */
            editor_end(c, d, 1);
            return 1;
        }
        if (scan == 0x01) {                         /* Escape: as it was */
            editor_end(c, d, 0);
            return 1;
        }
        if (scan == 0x48 || scan == 0x50 || (d->ext_max >= 0 && (scan == 0x49 || scan == 0x51)) || (scan == 0x0F && (d->options & AX_GOTABS))) {
            editor_end(c, d, 1);                    /* (and the move below) */
        } else if (d->btn == AX_GBLISTONLY && (scan == 0x4B || scan == 0x4D || scan == 0x47 || scan == 0x4F)) {
            editor_end(c, d, 1);                    /* (no text cursor to move) */
        } else if (d->btn == AX_GBLISTONLY) {
            if (ch >= ' ' && ch != 0x7F && !ctrl)
                editor_button(c, d);
            return 1;
        } else {
            editor_place(c, d);
            EVNT ev;
            memset(&ev, 0, sizeof(ev));
            ev.mwhich = MU_KEYBD, ev.key = (short)key, ev.kstate = (short)ks;
            long err = 0;
            edit_evnt(d->pt, 0, c->form->f->whandle, &ev, &err);
            return 1;
        }
    }
    int aw, ah;
    layout(c, d, &aw, &ah);
    int page = (ah - d->frows * d->defh) / d->defh;
    if (page < 1)
        page = 1;
    switch (scan) {
    case 0x48: go(c, d, d->col, d->row - 1); return 1;
    case 0x50: go(c, d, d->col, d->row + 1); return 1;
    case 0x4B: go(c, d, d->col - 1, d->row); return 1;
    case 0x4D: go(c, d, d->col + 1, d->row); return 1;
    case 0x49: go(c, d, d->col, d->row - page); return 1;
    case 0x51: go(c, d, d->col, d->row + page); return 1;
    case 0x47: go(c, d, d->fcols, ctrl ? (d->ext_max >= 0 ? -0x10000000 : d->frows) : d->row); return 1;
    case 0x4F: go(c, d, d->cols - 1, ctrl ? (d->ext_max >= 0 ? 0x10000000 : d->rows - 1) : d->row); return 1;
    case 0x3C: editor_start(c, d, NULL); return 1;          /* F2 */
    case 0x1C: case 0x72:
        if (d->options & AX_GOEDITING) {
            editor_start(c, d, NULL);
            return 1;
        }
        return 0;
    case 0x0F:
        if (!(d->options & AX_GOTABS))
            return 0;
        if (ks & AX_SSSHIFT)
            go(c, d, d->col > d->fcols ? d->col - 1 : d->cols - 1, d->col > d->fcols ? d->row : d->row - 1);
        else
            go(c, d, d->col < d->cols - 1 ? d->col + 1 : d->fcols, d->col < d->cols - 1 ? d->row : d->row + 1);
        return 1;
    }
    if (ch >= ' ' && ch != 0x7F && !ctrl && !(ks & AX_SSALT) && (d->options & AX_GOEDITING)) {
        char b[5] = { 0 };                  /* typed: the editor, the cell's text the character */
        if (ch < 0x80)
            b[0] = (char)ch;
        else if (ch < 0x800)
            b[0] = (char)(0xC0 | ch >> 6), b[1] = (char)(0x80 | (ch & 0x3F));
        else
            b[0] = (char)(0xE0 | ch >> 12), b[1] = (char)(0x80 | (ch >> 6 & 0x3F)), b[2] = (char)(0x80 | (ch & 0x3F));
        editor_start(c, d, b);
        return 1;
    }
    return 0;
}

static int grid_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct griddata *d = c->ud;
    d->keys = ks & (AX_SSSHIFT | AX_SSCTRL | AX_SSALT);
    int r = do_key(c, key, ks, ch);
    if (ax_alive(c))
        d->keys = -1;
    return r;
}

static void grid_wheel(AxControl *c, int lines, int ks)
{
    struct griddata *d = c->ud;
    editor_end(c, d, 1);
    if (ks & 0x100)
        d->left += lines > 0 ? 1 : -1;
    else if (d->ext_max >= 0)
        go(c, d, d->col, d->row + lines);
    else
        d->top += lines;
    ax_invalidate(c);
}

static void grid_focus(AxControl *c, int on)
{
    struct griddata *d = c->ud;
    if (!on)
        editor_end(c, d, 1);
    ax_invalidate(c);
}

const struct ax_class ax_grid_class = { grid_init, grid_fini, grid_draw, grid_mouse, grid_key, grid_wheel, grid_focus, 1 };

/* ---- the calls --------------------------------------------------------------------------------------------------- */

void ax_set_grid_options(AxControl *c, int o) { struct griddata *d = gd(c); if (d) { d->options = o; ax_invalidate(c); } }
int ax_grid_options(const AxControl *c) { struct griddata *d = gd(c); return d ? d->options : 0; }
void ax_set_col_count(AxControl *c, int n) { struct griddata *d = gd(c); if (d) { resize_cells(d, n, d->rows); ax_invalidate(c); } }
void ax_set_row_count(AxControl *c, int n) { struct griddata *d = gd(c); if (d) { resize_cells(d, d->cols, n); ax_invalidate(c); } }
int ax_col_count(const AxControl *c) { struct griddata *d = gd(c); return d ? d->cols : 0; }
int ax_row_count(const AxControl *c) { struct griddata *d = gd(c); return d ? d->rows : 0; }

void ax_set_fixed_cols(AxControl *c, int n)
{
    struct griddata *d = gd(c);
    if (!d || n < 0 || n >= d->cols)
        return;
    if (d->col < n || d->col <= d->fcols)   /* (the first free one stays the first free one) */
        d->col = n;
    if (d->left < n || d->left <= d->fcols)
        d->left = n;
    d->fcols = n;
    ax_invalidate(c);
}

void ax_set_fixed_rows(AxControl *c, int n)
{
    struct griddata *d = gd(c);
    if (!d || n < 0 || n >= d->rows)
        return;
    if (d->row < n || d->row <= d->frows)
        d->row = n;
    if (d->top < n || d->top <= d->frows)
        d->top = n;
    d->frows = n;
    ax_invalidate(c);
}

void ax_set_default_col_width(AxControl *c, int w)
{
    struct griddata *d = gd(c);
    if (!d || w <= 0)
        return;
    d->defw = w;
    for (int k = 0; k < d->cols; k++)
        d->colw[k] = w;
    ax_invalidate(c);
}

void ax_set_default_row_height(AxControl *c, int h) { struct griddata *d = gd(c); if (d && h > 0) { d->defh = h; ax_invalidate(c); } }
void ax_set_col_width(AxControl *c, int col, int w) { struct griddata *d = gd(c); if (d && col >= 0 && col < d->cols) { d->colw[col] = w; ax_invalidate(c); } }
int ax_col_width(const AxControl *c, int col) { struct griddata *d = gd(c); return d && col >= 0 && col < d->cols ? d->colw[col] : 0; }

void ax_set_cell(AxControl *c, int col, int row, const char *s)
{
    struct griddata *d = gd(c);
    if (!d || col < 0 || col >= d->cols || row < 0 || row >= d->rows)
        return;
    free(d->cells[row * d->cols + col]);
    d->cells[row * d->cols + col] = s && *s ? ax_strdup(s) : NULL;
    ax_invalidate(c);
}

const char *ax_cell(const AxControl *c, int col, int row)
{
    struct griddata *d = gd(c);
    return d ? cell(d, col, row) : "";
}

/* (A13) ---- what a data grid and Delphi's grids have more ---- */

void ax_on_grid_query(AxControl *c, AxGridQueryEvent fn, void *data)
{
    struct griddata *d = gd(c);
    if (d)
        d->query = fn, d->query_data = data;
}

int ax_grid_keys(const AxControl *c) { struct griddata *d = gd(c); return d ? d->keys : -1; }

void ax_set_grid_pick(AxControl *c, const char *lines, int index, int rows)
{
    struct griddata *d = gd(c);
    if (!d)
        return;
    pick_free(d);
    d->pick = calloc(1, sizeof(*d->pick));
    ax_strings_set_text(&d->pick->it, lines);
    d->pick->index = index >= 0 && index < d->pick->it.n ? index : -1;
    d->pick->dropcount = rows > 0 ? rows : 8;
}

void ax_set_grid_row_selected(AxControl *c, int row, int on)
{
    struct griddata *d = gd(c);
    if (!d || row < 0 || row >= d->rows || (d->rsel ? d->rsel[row] : 0) == (on != 0))
        return;
    if (!d->rsel)
        d->rsel = calloc((size_t)d->rows, 1);
    d->rsel[row] = on != 0;
    ax_invalidate(c);
}

int ax_grid_row_selected(const AxControl *c, int row)
{
    struct griddata *d = gd(c);
    return d && d->rsel && row >= 0 && row < d->rows && d->rsel[row];
}

void ax_grid_move_col(AxControl *c, int from, int to)
{
    struct griddata *d = gd(c);
    if (!d || from < 0 || from >= d->cols || to < 0 || to >= d->cols || from == to)
        return;
    editor_end(c, d, 1);
    int by = from < to ? 1 : -1, w = d->colw[from];
    struct gridcol x = d->colx[from];
    for (int k = from; k != to; k += by)
        d->colw[k] = d->colw[k + by], d->colx[k] = d->colx[k + by];
    d->colw[to] = w, d->colx[to] = x;
    for (int r = 0; r < d->rows; r++) {
        char **row = d->cells + r * d->cols, *s = row[from];
        for (int k = from; k != to; k += by)
            row[k] = row[k + by];
        row[to] = s;
    }
    if (d->col == from)
        d->col = to;
    else if (by > 0 ? d->col > from && d->col <= to : d->col < from && d->col >= to)
        d->col -= by;
    if (d->col < d->fcols)
        d->col = d->fcols;
    ax_invalidate(c);
}

void ax_set_grid_scroll(AxControl *c, int pos, int max)
{
    struct griddata *d = gd(c);
    if (!d || (d->ext_max == max && d->ext_pos == pos))
        return;
    d->ext_max = max < 0 ? -1 : max, d->ext_pos = pos < 0 ? 0 : pos > max ? max : pos;
    ax_invalidate(c);
}

void ax_set_grid_mark(AxControl *c, int row, int mark)
{
    struct griddata *d = gd(c);
    if (d && (d->mark_row != row || d->mark != mark)) {
        d->mark_row = row, d->mark = mark;
        ax_invalidate(c);
    }
}

void ax_set_grid_current(AxControl *c, int col, int row)
{
    struct griddata *d = gd(c);
    if (!d || col < d->fcols || col >= d->cols || row < d->frows || row >= d->rows || (col == d->col && row == d->row))
        return;
    editor_end(c, d, 0);
    d->col = col, d->row = row;
    show_cell(c, d);
    ax_invalidate(c);
}

void ax_set_col_look(AxControl *c, int col, int align, int title_align, uint32_t back, uint32_t ink)
{
    struct griddata *d = gd(c);
    if (!d || col < 0 || col >= d->cols)
        return;
    d->colx[col].align = align, d->colx[col].title = title_align, d->colx[col].back = back, d->colx[col].ink = ink;
    ax_invalidate(c);
}

void ax_grid_edit(AxControl *c, int how)
{
    struct griddata *d = gd(c);
    if (!d)
        return;
    if (how == AX_GEOPEN) {
        show_cell(c, d);
        editor_start(c, d, NULL);
    } else
        editor_end(c, d, how == AX_GEKEEP);
}

int ax_grid_editing(const AxControl *c) { struct griddata *d = gd(c); return d && d->editing; }
int ax_grid_left(const AxControl *c) { struct griddata *d = gd(c); return d ? d->left : 0; }
int ax_grid_top(const AxControl *c) { struct griddata *d = gd(c); return d ? d->top : 0; }

void ax_set_grid_corner(AxControl *c, int left, int top)
{
    struct griddata *d = gd(c);
    int aw, ah;
    if (!d)
        return;
    d->left = left, d->top = top;
    layout(c, d, &aw, &ah);                 /* (kept within what there is) */
    ax_invalidate(c);
}

void ax_grid_visible(AxControl *c, int *cols, int *rows)
{
    struct griddata *d = gd(c);
    int aw, ah;
    *cols = *rows = 0;
    if (!d)
        return;
    layout(c, d, &aw, &ah);
    *rows = (ah - d->frows * d->defh) / d->defh;
    if (*rows > d->rows - d->top && d->ext_max < 0)
        *rows = d->rows - d->top;
    if (*rows < 0)
        *rows = 0;
    for (int k = d->left, x = 2 + fixed_w(d); k < d->cols && x + d->colw[k] <= 2 + aw; k++)
        x += d->colw[k], ++*cols;
}

int ax_grid_cell_rect(const AxControl *c, int col, int row, int *x, int *y, int *w, int *h)
{
    struct griddata *d = gd(c);
    *x = *y = *w = *h = 0;
    if (!d || col < 0 || col >= d->cols || row < 0 || row >= d->rows || col_x(d, col) < 0 || row_y(d, row) < 0)
        return 0;
    *x = col_x(d, col), *y = row_y(d, row), *w = d->colw[col], *h = d->defh;
    return *x < c->width && *y < c->height;
}

int ax_grid_cell_at(const AxControl *c, int x, int y, int *col, int *row)
{
    struct griddata *d = gd(c);
    *col = *row = -1;
    for (int k = 0; d && k < d->cols && *col < 0; k++) {
        int cx = col_x(d, k);
        if (cx >= 0 && x >= cx && x < cx + d->colw[k])
            *col = k;
    }
    for (int r = 0; d && r < d->rows && *row < 0; r++) {
        int ry = row_y(d, r);
        if (ry >= 0 && y >= ry && y < ry + d->defh)
            *row = r;
    }
    return *col >= 0 && *row >= 0;
}

/* its fixed columns and rows, default sizes (ax_desc.c) */
void ax_grid_info(const AxControl *c, int *fcols, int *frows, int *defw, int *defh)
{
    struct griddata *d = gd(c);
    *fcols = d ? d->fcols : 0, *frows = d ? d->frows : 0, *defw = d ? d->defw : 0, *defh = d ? d->defh : 0;
}

void ax_set_col(AxControl *c, int col) { struct griddata *d = gd(c); if (d) go(c, d, col, d->row); }
void ax_set_row(AxControl *c, int row) { struct griddata *d = gd(c); if (d) go(c, d, d->col, row); }
int ax_col(const AxControl *c) { struct griddata *d = gd(c); return d ? d->col : -1; }
int ax_row(const AxControl *c) { struct griddata *d = gd(c); return d ? d->row : -1; }
