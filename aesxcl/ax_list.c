/* AESXCL: TListBox, TCheckListBox and TComboBox -- self-drawn (G_USERDEF), their rows outside the object tree
 * -- and the Items calls (a memo's Lines go to ax_memo.c).
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * A combo box's editable part (csDropDown) is the AES's editor object in a tree of its own, drawn inside the
 * combo box's drawing (objc_draw within the USERDEF's) and given the keys while the combo box has the focus.
 * Its drop-down list is shown where the AES shows what is drawn on the screen in no window (a pop-up menu's
 * place: aes_screen_keep, the shell's overlay), and followed until a click chooses or leaves it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"

static struct listdata *ld(const AxControl *c)
{
    return c && (c->kind == AX_LISTBOX || c->kind == AX_CHECKLISTBOX || (c->kind == AX_COMBOBOX || c->kind == AX_COLORBOX) || c->kind == AX_LISTVIEW)
               ? c->ud : NULL;
}

struct ax_strings *ax_items_of(const AxControl *c)
{
    struct listdata *d = ld(c);
    return d ? &d->it : NULL;
}

static int item_h(const struct listdata *d)
{
    return d->item_h > 0 ? d->item_h : ax_line_height() + 2;
}

static int focused(const AxControl *c)
{
    return ax_has_keys(c);
}

/* ---- the list box ---------------------------------------------------------------------------------------- */

static void list_init(AxControl *c)
{
    struct listdata *d = calloc(1, sizeof(*d));
    d->index = -1;
    d->sb.vert = 1, d->sb.small = 1;
    d->dropcount = 8;
    c->ud = d;
    c->tab_stop = 1;
    if ((c->kind == AX_COMBOBOX || c->kind == AX_COLORBOX)) {
        c->width = 145, c->height = 23;
        d->buf = calloc(1, AX_EDIT_ROOM);
        if (c->kind == AX_COLORBOX) {      /* the VCL's standard colours (cbStandardColors) */
            static const struct { const char *name; uint32_t rgb; } std[16] = {
                { "Black", 0x000000 }, { "Maroon", 0x800000 }, { "Green", 0x008000 }, { "Olive", 0x808000 },
                { "Navy", 0x000080 }, { "Purple", 0x800080 }, { "Teal", 0x008080 }, { "Gray", 0x808080 },
                { "Silver", 0xC0C0C0 }, { "Red", 0xFF0000 }, { "Lime", 0x00FF00 }, { "Yellow", 0xFFFF00 },
                { "Blue", 0x0000FF }, { "Fuchsia", 0xFF00FF }, { "Aqua", 0x00FFFF }, { "White", 0xFFFFFF } };
            d->style = AX_CSDROPDOWNLIST, d->colors = 1, d->dropcount = 10;
            for (int i = 0; i < 16; i++) {
                int k = ax_strings_insert(&d->it, d->it.n, std[i].name);
                d->it.obj[k] = (void *)(uintptr_t)(std[i].rgb | 0x1000000u);
            }
            d->index = 0;
        }
    } else {
        c->width = 121, c->height = 97;
    }
}

static void list_fini(AxControl *c)
{
    struct listdata *d = c->ud;
    if (!d)
        return;
    ax_strings_clear(&d->it);
    free(d->it.s);
    free(d->it.fl);
    free(d->it.obj);
    if (d->xe)
        edit_delete(d->xe);
    free(d->buf);
    free(d);
}

/* OnMeasureItem (OwnerDrawVariable): each item asked once as there are others; all as high as the highest */
static void measure(AxControl *c, struct listdata *d)
{
    if (ax_more(c, AM_OWNERDRAW) != 2 || !c->ev[EV_MEASUREITEM].fn || d->measured == d->it.n)
        return;
    int most = 0, own = item_h(d), n = d->measured = d->it.n;
    for (int i = 0; i < n; i++) {
        int h = ((AxMeasureItemEvent)c->ev[EV_MEASUREITEM].fn)(c, i, own, c->ev[EV_MEASUREITEM].data);
        if (h > most)
            most = h;
    }
    if (most > 0)
        d->item_h = most;
}

void ax_on_measure_item(AxControl *c, AxMeasureItemEvent fn, void *data)
{
    struct listdata *d = ld(c);
    if (d) {
        ax_set_ev(c, EV_MEASUREITEM, (void (*)(void))fn, data);
        d->measured = 0;
        ax_invalidate(c);
    }
}

/* the rows shown and the scroll bar's place (control-relative) */
static int layout(AxControl *c, struct listdata *d, int *iw)
{
    measure(c, d);
    int ih = item_h(d), inner_h = c->height - 4, rows = inner_h / ih, cols = ax_more(c, AM_COLUMNS);
    if (rows < 1)
        rows = 1;
    if (c->kind == AX_LISTBOX && cols > 0) {        /* (A13: Columns) column after column, the bar under them */
        short sh = ax_sb_size();
        d->sb_on = d->it.n > rows * cols;
        if (d->sb_on && (rows = (inner_h - sh) / ih) < 1)
            rows = 1;
        *iw = c->width - 4;
        int all = (d->it.n + rows - 1) / rows, first = d->top / rows, most = all > cols ? all - cols : 0;
        first = first > most ? most : first < 0 ? 0 : first;
        d->top = first * rows;
        d->sb.vert = 0;
        d->sb.x = 2, d->sb.y = (short)(c->height - 2 - sh), d->sb.w = (short)(c->width - 4), d->sb.h = sh;
        d->sb.disabled = !ax_effectively_enabled(c);
        d->sb.hover = ax_is_hot(c);
        ax_sb_set(&d->sb, 0, all - 1, cols, first);
        d->sb.large = cols;
        return rows;
    }
    d->sb.vert = 1;
    d->sb_on = d->it.n > rows;
    short sw = ax_sb_size();
    *iw = c->width - 4 - (d->sb_on ? sw : 0);
    d->sb.x = (short)(c->width - 2 - sw), d->sb.y = 2, d->sb.w = sw, d->sb.h = (short)(c->height - 4);
    d->sb.disabled = !ax_effectively_enabled(c);
    d->sb.hover = ax_is_hot(c);
    int maxtop = d->it.n - rows;
    if (maxtop < 0)
        maxtop = 0;
    if (d->top > maxtop)
        d->top = maxtop;
    if (d->top < 0)
        d->top = 0;
    ax_sb_set(&d->sb, 0, d->it.n - 1, rows, d->top);
    d->sb.large = rows;
    return rows;
}

static int columns(const AxControl *c)      /* 0: one, down */
{
    return c->kind == AX_LISTBOX && ax_more(c, AM_COLUMNS) > 0 ? ax_more(c, AM_COLUMNS) : 0;
}

/* the item at a place in it (one not there: past the ends) */
static int row_at(const AxControl *c, const struct listdata *d, int rows, int x, int y)
{
    int cols = columns(c), r = y < 2 ? -1 : (y - 2) / item_h(d);
    if (!cols)
        return d->top + r;
    int k = (x - 2) * cols / (c->width - 4 > 0 ? c->width - 4 : 1);
    return r < 0 || r >= rows || x < 2 ? -1 : d->top + k * rows + r;
}

/* the first item shown, from where the scroll bar is */
static void from_bar(const AxControl *c, struct listdata *d, int rows)
{
    d->top = columns(c) ? d->sb.pos * rows : d->sb.pos;
}

uint32_t *ax_list_row_image(AxControl *c, int i, int x, int y, int w, int h, int state, int *pw, int *ph)
{
    struct listdata *d = c->ud;
    if (!c->ev[EV_DRAWITEM].fn || i < 0 || i >= d->it.n)
        return NULL;
    AxCanvas *cv = ax_canvas(c);
    ax_cv_paint_part(cv, x, y, w, h, AX_CLNONE);
    d->drawn = i + 1, d->dstate = state, d->dx = x, d->dy = y, d->dw = w, d->dh = h;
    ((AxDrawItemEvent)c->ev[EV_DRAWITEM].fn)(c, i, x, y, x + w, y + h, state, c->ev[EV_DRAWITEM].data);
    d->drawn = 0;
    return ax_cv_paint_end(cv, pw, ph);
}

/* (A13) OnDrawItem: the row the program's own, drawn on the control's Canvas in its coordinates, as a grid's cells */
static int row_own(AxControl *c, struct listdata *d, int i, short sx, short sy, int cx, int cy, int w, int h, int state)
{
    int pw, ph;
    (void)d;
    if (!ax_more(c, AM_OWNERDRAW) || !c->ev[EV_DRAWITEM].fn)
        return 0;
    uint32_t *px = ax_list_row_image(c, i, cx, cy, w, h, state, &pw, &ph);
    if (px) {
        ax_look_image(px, pw, ph, sx, sy, 0);
        free(px);
    }
    return 1;
}

void ax_on_draw_item(AxControl *c, AxDrawItemEvent fn, void *data)
{
    if (ld(c)) {
        ax_set_ev(c, EV_DRAWITEM, (void (*)(void))fn, data);
        ax_invalidate(c);
    }
}

int ax_drawing_item(const AxControl *c, int *i, int *x1, int *y1, int *x2, int *y2, int *state)
{
    const struct listdata *d = ld(c);
    if (!d || !d->drawn)
        return 0;
    *i = d->drawn - 1, *x1 = d->dx, *y1 = d->dy, *x2 = d->dx + d->dw, *y2 = d->dy + d->dh, *state = d->dstate;
    return 1;
}

static int checks(const AxControl *c)
{
    return c->kind == AX_CHECKLISTBOX;
}

/* a colour's swatch: the colour in a frame (a pen tuned to it: the last of the theme's scratch ones) */
static void swatch(short x, short y, short w, short h, uint32_t rgb)
{
    short vh = ax_vh(), pen = 255, lvl[3] = { (short)(((rgb >> 16) & 255) * 1000 / 255),
                                             (short)(((rgb >> 8) & 255) * 1000 / 255), (short)((rgb & 255) * 1000 / 255) };
    vs_color(vh, pen, lvl);
    ax_fill(x, y, w, h, pen);
    ax_frame(x, y, w, h, ax_pen(TC_INK));
}

short ax_list_ink(struct listdata *d, int i, short pen)
{
    int k = d->it.fl[i] >> AXI_INK_SHIFT;
    if (!k || k > d->nink)
        return pen;
    uint32_t rgb = d->ink[k - 1];
    short lvl[3] = { (short)(((rgb >> 16) & 255) * 1000 / 255), (short)(((rgb >> 8) & 255) * 1000 / 255),
                     (short)((rgb & 255) * 1000 / 255) };
    vs_color(ax_vh(), 254, lvl);            /* (a scratch pen of the theme's, as the swatches' 255) */
    return 254;
}

void ax_set_item_color(AxControl *c, int i, uint32_t color)
{
    struct listdata *d = ld(c);
    if (!d || i < 0 || i >= d->it.n)
        return;
    int k = 0;
    if (color != AX_CLNONE) {
        color &= 0xFFFFFF;
        while (k < d->nink && d->ink[k] != color)
            k++;
        if (k == d->nink) {
            if (d->nink == 63)
                return;
            d->ink[d->nink++] = color;
        }
        k++;
    }
    unsigned short fl = (unsigned short)((d->it.fl[i] & ((1 << AXI_INK_SHIFT) - 1)) | (k << AXI_INK_SHIFT));
    if (fl != d->it.fl[i]) {
        d->it.fl[i] = fl;
        if (!d->asking)
            ax_invalidate(c);
    }
}

/* more: the row after the last, in part; at cx, cy in the control */
static void rows_draw(AxControl *c, struct listdata *d, short x, short y, short w, int top, int rows, int hot,
                      int with_focus, int more, int cx, int cy)
{
    int ih = item_h(d), foc = focused(c) && with_focus;
    int sel_any = 0;
    for (int i = top; i < d->it.n && i < top + rows + more; i++) {
        short ry = (short)(y + (i - top) * ih);
        int sel = hot >= 0 ? i == hot : d->multi ? (d->it.fl[i] & AXI_SELECTED) != 0 : i == d->index;
        sel_any |= sel;
        int fi = d->multi ? d->anchor : d->index, focus = foc && i == (fi >= 0 ? fi : 0);
        if (row_own(c, d, i, x, ry, cx, cy + (i - top) * ih, w, ih, (sel ? AX_ODSELECTED : 0) | (focus ? AX_ODFOCUSED : 0) |
                    (ax_effectively_enabled(c) ? 0 : AX_ODDISABLED) | (checks(c) && (d->it.fl[i] & AXI_CHECKED) ? AX_ODCHECKED : 0))) {
            if (focus)
                ax_focus_rect(x, ry, w, (short)ih);
            continue;
        }
        if (sel)
            ax_fill(x, ry, w, (short)ih, ax_pen(TC_SELECTED));
        short tx = (short)(x + 2);
        int off = (d->it.fl[i] & AXI_OFF) != 0;
        if (checks(c) && (d->it.fl[i] & AXI_HEADER)) {      /* (a header: no box) */
            if (!sel)
                ax_fill(x, ry, w, (short)ih, ax_pen(TC_PAPER));
        } else if (checks(c)) {
            short bw = 13, bh = 13;
            ax_look_size(AXP_CHECKBOX, 0, &bw, &bh);
            int st = (d->it.fl[i] & AXI_CHECKED) ? AXS_SELECTED : 0;
            if (off || !ax_effectively_enabled(c))
                st |= AXS_DISABLED;
            ax_part(AXP_CHECKBOX, st, tx, (short)(ry + (ih - bh) / 2), bw, bh);
            if (d->it.fl[i] & AXI_GRAYED)
                ax_fill((short)(tx + 3), (short)(ry + (ih - bh) / 2 + 3), (short)(bw - 6), (short)(bh - 6), ax_pen(TC_DARK));
            tx = (short)(tx + bw + 4);
        }
        if (d->colors && d->it.obj[i]) {         /* a colour box's swatch */
            swatch(tx, (short)(ry + 3), 22, (short)(ih - 6), (uint32_t)(uintptr_t)d->it.obj[i]);
            tx = (short)(tx + 28);
        }
        short ink = ax_pen(off || !ax_effectively_enabled(c) ? TC_MENU_DISABLED : sel ? TC_SELECTED_TEXT : TC_INK);
        if (!sel && !off && ax_effectively_enabled(c))
            ink = ax_list_ink(d, i, ink);
        ax_draw_text(tx, (short)(ry + (ih - ax_line_height()) / 2), d->it.s[i], ink);
        if (focus)
            ax_focus_rect(x, ry, w, (short)ih);
    }
    (void)sel_any;
}

static void list_draw(AxControl *c, short x, short y, short w, short h)
{
    struct listdata *d = c->ud;
    int iw, rows = layout(c, d, &iw);
    int st = (focused(c) ? AXS_FOCUSED : 0) | (ax_effectively_enabled(c) ? 0 : AXS_DISABLED);
    if (ax_more(c, AM_BORDER))
        ax_part(AXP_FIELD, st, x, y, w, h);
    else                                    /* (A13: bsNone) */
        ax_fill(x, y, w, h, ax_pen(TC_WINDOW));
    int cols = columns(c);
    for (int k = 0; k < (cols ? cols : 1); k++) {
        int at = cols ? iw * k / cols : 0, cw = cols ? iw * (k + 1) / cols - at : iw;
        ax_clip_push((short)(x + 2 + at), (short)(y + 2), (short)cw, (short)(cols && d->sb_on ? h - 4 - ax_sb_size() : h - 4));
        rows_draw(c, d, (short)(x + 2 + at), (short)(y + 2), (short)cw, d->top + k * rows, rows, -1, 1, !cols, 2 + at, 2);
        ax_clip_pop();
    }
    if (d->sb_on)
        ax_sb_draw(&d->sb, x, y);
}

static void selected_only(struct listdata *d, int i)
{
    for (int k = 0; k < d->it.n; k++)
        d->it.fl[k] &= (unsigned short)~AXI_SELECTED;
    if (i >= 0 && i < d->it.n)
        d->it.fl[i] |= AXI_SELECTED;
}

static void show_row(AxControl *c, struct listdata *d, int i)
{
    int iw, rows = layout(c, d, &iw), cols = columns(c);
    if (cols) {                             /* its column shown */
        if (i < d->top)
            d->top = i / rows * rows;
        if (i >= d->top + rows * cols)
            d->top = (i / rows - cols + 1) * rows;
        return;
    }
    if (i < d->top)
        d->top = i;
    if (i >= d->top + rows)
        d->top = i - rows + 1;
    if (d->top < 0)
        d->top = 0;
}

/* the user chose row i (ks: Shift a range, Ctrl one more): 1 the selection changed */
static int choose(AxControl *c, struct listdata *d, int i, int ks, int toggle)
{
    int r = ax_list_choose(c, d, i, ks, toggle);
    if (i >= 0 && i < d->it.n)
        show_row(c, d, i);
    return r;
}

int ax_list_choose(AxControl *c, struct listdata *d, int i, int ks, int toggle)
{
    (void)c;
    if (i < 0 || i >= d->it.n)
        return 0;
    int was = d->index;
    size_t room = (size_t)d->it.n * sizeof(*d->it.fl);
    unsigned short *before = malloc(room + 1);
    memcpy(before, d->it.fl, room);
    if (d->multi) {
        if (ks & AX_SSSHIFT) {
            int a = d->anchor < 0 ? 0 : d->anchor, lo = a < i ? a : i, hi = a < i ? i : a;
            for (int k = 0; k < d->it.n; k++)
                d->it.fl[k] = (unsigned short)((d->it.fl[k] & ~AXI_SELECTED) | (k >= lo && k <= hi ? AXI_SELECTED : 0));
        } else if ((ks & AX_SSCTRL) || toggle) {
            d->it.fl[i] ^= AXI_SELECTED;
            d->anchor = i;
        } else {
            selected_only(d, i);
            d->anchor = i;
        }
    } else {
        selected_only(d, i);
        d->anchor = i;
    }
    d->index = i;
    int changed = was != i || memcmp(before, d->it.fl, room);
    free(before);
    return changed;
}

/* the user's change of an item's box: 1 it has one that is his to change */
static int box_turn(AxControl *c, struct listdata *d, int i)
{
    if (d->it.fl[i] & (AXI_OFF | AXI_HEADER))
        return 0;
    int s = ax_item_state(c, i);
    ax_set_item_state(c, i, s == AX_CBUNCHECKED ? (c->allow_grayed ? AX_CBGRAYED : AX_CBCHECKED) : s == AX_CBGRAYED ? AX_CBCHECKED : AX_CBUNCHECKED);
    return 1;
}

static void list_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    struct listdata *d = c->ud;
    if (ax_nat_pointed(c, ev == AXM_UP)) {  /* Windows's own list has chosen: its rows are taken */
        int boxes = checks(c) && x < 2 + 18;
        if (ev != AXM_DOWN || !boxes) {
            if (ax_nat_take(c)) {
                ax_nat_push(c);
                ax_fire(c, EV_CLICK);
            }
            return;
        }
        ax_nat_top(c);                      /* (a box: its rows are as high as ours) */
    }
    int iw, rows = layout(c, d, &iw);
    (void)clicks;
    if (ev == AXM_DOWN && d->sb_on && ax_sb_hit(&d->sb, x, y)) {
        d->sb_drag = 1;
    }
    if (d->sb_drag) {
        if (ax_sb_mouse(&d->sb, ev, x, y))
            from_bar(c, d, rows);
        if (ev == AXM_UP)
            d->sb_drag = 0;
        ax_invalidate(c);
        return;
    }
    if (ev == AXM_UP)
        return;
    int row = row_at(c, d, rows, x, y);
    if (ev == AXM_HOLD) {                   /* dragged: the selection follows (one-item lists), scrolling at the ends */
        if (d->multi)
            return;
        if (row < 0)
            row = 0;
        if (row >= d->it.n)
            row = d->it.n - 1;
        if (!columns(c) && row >= d->top + rows)
            row = d->top + rows;
        if (row != d->index && choose(c, d, row, 0, 0)) {
            ax_invalidate(c);
            ax_fire(c, EV_CLICK);
        }
        return;
    }
    if (row < d->top || row >= d->it.n)
        return;
    if (checks(c) && x < 2 + 18) {          /* the check box */
        int turned = box_turn(c, d, row);
        choose(c, d, row, 0, 0);
        ax_invalidate(c);
        if (turned)
            ax_fire(c, EV_CLICKCHECK);
        return;
    }
    int plain = d->multi && !ax_more(c, AM_EXTSELECT);      /* (ExtendedSelect False: each click its row's) */
    if (choose(c, d, row, plain ? 0 : ks, plain)) {
        ax_invalidate(c);
        ax_fire(c, EV_CLICK);
    } else {
        ax_invalidate(c);
    }
}

/* the next item from `from` whose text starts with the letter */
static int by_letter(struct listdata *d, int from, uint32_t ch)
{
    if (ch >= 0x80 || !d->it.n)
        return -1;
    int lower = tolower((int)ch);
    for (int k = 1; k <= d->it.n; k++) {
        int i = (from + k + d->it.n) % d->it.n;
        if (tolower((unsigned char)d->it.s[i][0]) == lower)
            return i;
    }
    return -1;
}

static int list_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct listdata *d = c->ud;
    ax_nat_top(c);
    int iw, rows = layout(c, d, &iw), scan = key >> 8, at = d->multi ? d->anchor : d->index, to = -2;
    if (!d->it.n)
        return 0;
    switch (scan) {
    case 0x48: to = at - 1; break;
    case 0x50: to = at + 1; break;
    case 0x49: to = at - (rows - 1); break;
    case 0x51: to = at + (rows - 1); break;
    case 0x47: to = 0; break;
    case 0x4F: to = d->it.n - 1; break;
    case 0x4B: if (columns(c)) to = at - rows; break;
    case 0x4D: if (columns(c)) to = at + rows; break;
    }
    if (to == -2 && ch == ' ' && at >= 0) {
        if (checks(c)) {
            if (box_turn(c, d, at))
                ax_fire(c, EV_CLICKCHECK);
            return 1;
        }
        if (d->multi) {
            if (ax_more(c, AM_EXTSELECT) && !(ks & AX_SSCTRL))     /* (it alone, Windows's; Ctrl: one more, or less) */
                choose(c, d, at, 0, 0);
            else
                choose(c, d, at, AX_SSCTRL, 1);
            ax_invalidate(c);
            ax_fire(c, EV_CLICK);
            return 1;
        }
    }
    if (to == -2 && ch > ' ' && !(ks & (AX_SSCTRL | AX_SSALT)))
        to = by_letter(d, at, ch);
    if (to == -2 || to == -1)
        return to == -1;
    if (to < 0)
        to = 0;
    if (to >= d->it.n)
        to = d->it.n - 1;
    if (d->multi && !ax_more(c, AM_EXTSELECT)) {            /* the arrows move, the space bar chooses */
        d->index = d->anchor = to;
        show_row(c, d, to);
        ax_invalidate(c);
        return 1;
    }
    int ext = d->multi && (ks & AX_SSSHIFT) ? AX_SSSHIFT : 0;
    if (choose(c, d, to, ext, 0)) {
        ax_invalidate(c);
        ax_fire(c, EV_CLICK);
    } else {
        ax_invalidate(c);
    }
    return 1;
}

static void list_wheel(AxControl *c, int lines, int ks)
{
    (void)ks;
    struct listdata *d = c->ud;
    ax_nat_top(c);
    int iw, rows = layout(c, d, &iw);
    d->top += columns(c) ? (lines > 0 ? rows : -rows) : lines;
    layout(c, d, &iw);
    ax_invalidate(c);
}

static void list_focus(AxControl *c, int on)
{
    (void)on;
    ax_invalidate(c);
}

const struct ax_class ax_listbox_class = { list_init, list_fini, list_draw, list_mouse, list_key, list_wheel,
                                           list_focus, 1 };

/* ---- the combo box --------------------------------------------------------------------------------------- */

static int editable(const struct listdata *d)
{
    return d->style < AX_CSDROPDOWNLIST;
}

OBJECT *ax_combo_tree(AxControl *c)
{
    struct listdata *d = c->ud;
    return editable(d) && d->pt_ready ? d->pt : NULL;
}

char *ax_combo_buf(AxControl *c)
{
    struct listdata *d = c->ud;
    return editable(d) ? d->buf : NULL;
}

long *ax_combo_changes(AxControl *c)
{
    return &((struct listdata *)c->ud)->changes;
}

/* the editable part's tree, at the combo box's place on the screen */
static void combo_edit_place(AxControl *c, struct listdata *d)
{
    if (!editable(d))
        return;
    if (!d->pt_ready) {
        d->xe = edit_create();
        memset(d->pt, 0, sizeof(d->pt));
        d->pt[0].ob_next = d->pt[0].ob_head = d->pt[0].ob_tail = NIL;
        d->pt[0].ob_type = G_EDIT;
        d->pt[0].ob_flags = OF_LASTOB;
        d->pt[0].ob_spec.indirect = d->xe;
        edit_set_buf(d->pt, 0, d->buf, AX_EDIT_ROOM);
        ax_edit_font(d->pt, 0, c);
        edit_x_set_text(d->pt, 0, NULL);
        d->changes = edit_x_changes(d->pt, 0);
        d->pt_ready = 1;
        if (c->want_sel || c->want_len)
            ax_sel_apply(c, d->pt, 0);
    } else
        ax_edit_font(d->pt, 0, c);          /* (A6b: its Font, Color, TextHint, Alignment as they are now) */
    edit_x_hint(d->pt, 0, c->hint_text);
    edit_x_align(d->pt, 0, (short)(c->alignment == AX_TACENTER ? 1 : c->alignment == AX_TARIGHTJUSTIFY ? 2 : 0));
    short ax, ay;
    ax_abs_xy(c, &ax, &ay);
    short bw = ax_sb_size();
    d->pt[0].ob_x = (short)(ax + 3), d->pt[0].ob_y = (short)(ay + 2);
    d->pt[0].ob_width = (short)(c->width - 5 - bw), d->pt[0].ob_height = (short)(c->height - 4);
    edit_x_mode(d->pt, 0, (short)(EDIT_X_SINGLE | (ax_effectively_enabled(c) ? 0 : EDIT_X_DISABLED)), 0,
                c->max_length);
}

static void combo_draw(AxControl *c, short x, short y, short w, short h)
{
    struct listdata *d = c->ud;
    int dis = !ax_effectively_enabled(c), foc = focused(c);
    int hot = ax_is_hot(c);
    short bw = ax_sb_size();
    if (editable(d)) {
        ax_part(AXP_COMBO_FRAME, (dis ? AXS_DISABLED : 0) | (foc ? AXS_FOCUSED : 0) | (hot ? AXS_HOT : 0), x, y, w, h);
        combo_edit_place(c, d);
        short cx, cy, cw, ch;
        aes_objc_clip(&cx, &cy, &cw, &ch);
        objc_draw(d->pt, 0, 0, cx, cy, cw, ch);
        ax_part(AXP_COMBO_BUTTON, (dis ? AXS_DISABLED : 0) | (hot ? AXS_HOT : 0), (short)(x + w - bw - 1),
                (short)(y + 1), bw, (short)(h - 2));
        return;
    }
    ax_part(AXP_COMBO, (dis ? AXS_DISABLED : 0) | (foc ? AXS_FOCUSED : 0) | (hot ? AXS_HOT : 0), x, y, w, h);
    ax_part(AXP_COMBO_BUTTON, (dis ? AXS_DISABLED : 0) | (hot ? AXS_HOT : 0), (short)(x + w - bw - 1), (short)(y + 1),
            bw, (short)(h - 2));
    const char *s = d->index >= 0 && d->index < d->it.n ? d->it.s[d->index] : "";
    short tx = (short)(x + 3), ty = (short)(y + 3), tw = (short)(w - bw - 6), th = (short)(h - 6);
    if (foc && !dis)
        ax_fill(tx, ty, tw, th, ax_pen(TC_SELECTED));
    if (d->colors && d->index >= 0 && d->index < d->it.n && d->it.obj[d->index]) {
        swatch((short)(tx + 2), (short)(ty + 2), 22, (short)(th - 4), (uint32_t)(uintptr_t)d->it.obj[d->index]);
        tx = (short)(tx + 28), tw = (short)(tw - 28);
    }
    ax_clip_push(tx, ty, tw, th);
    if (d->index >= 0 && d->index < d->it.n &&
        row_own(c, d, d->index, tx, ty, 3, 3, tw, th, (foc ? AX_ODSELECTED | AX_ODFOCUSED : 0) | (dis ? AX_ODDISABLED : 0) | AX_ODCOMBOEDIT)) {
        ax_clip_pop();
        return;
    }
    ax_draw_text_in((short)(tx + 2), ty, (short)(tw - 2), th, s,
               ax_pen(dis ? TC_MENU_DISABLED : foc ? TC_SELECTED_TEXT : TC_INK), AX_TALEFTJUSTIFY);
    ax_clip_pop();
}

/* the text an item puts in an editable combo box, and OnChange */
static void combo_take(AxControl *c, struct listdata *d, int i, int fire)
{
    d->index = i;
    if (editable(d) && d->pt_ready) {
        ax_undo_drop(c);
        edit_x_set_text(d->pt, 0, i >= 0 && i < d->it.n ? d->it.s[i] : "");
        edit_x_select(d->pt, 0, 0, (long)strlen(d->buf));
        d->changes = edit_x_changes(d->pt, 0);
    } else if (editable(d)) {
        snprintf(d->buf, AX_EDIT_ROOM, "%s", i >= 0 && i < d->it.n ? d->it.s[i] : "");
    }
    ax_invalidate(c);
    if (fire) {
        ax_fire(c, EV_CHANGE);
        ax_fire(c, EV_SELECT);
    }
}

/* ---- its drop-down list ---------------------------------------------------------------------------------- */

struct drop {
    AxControl *c;
    struct listdata *d;
    int hot, top, rows;
    struct ax_sb sb;
    int sb_on, leave;                       /* leave: DroppedDown set to False */
    short x, y, w, h;
};

static struct drop *g_drop;

static short drop_draw(PARMBLK *pb)
{
    struct drop *p = g_drop;
    if (!p)
        return 0;
    short x = pb->pb_x, y = pb->pb_y, w = pb->pb_w, h = pb->pb_h;
    ax_fill(x, y, w, h, ax_pen(TC_WINDOW));
    ax_frame(x, y, w, h, ax_pen(TC_DARK));
    short iw = (short)(w - 2 - (p->sb_on ? ax_sb_size() : 0));
    ax_clip_push((short)(x + 1), (short)(y + 1), iw, (short)(h - 2));
    rows_draw(p->c, p->d, (short)(x + 1), (short)(y + 1), iw, p->top, p->rows, p->hot, 0, 1, 1, 1);
    ax_clip_pop();
    if (p->sb_on)
        ax_sb_draw(&p->sb, x, y);
    return 0;
}

static void drop_redraw(struct drop *p, OBJECT *t)
{
    objc_draw(t, 0, 0, p->x, p->y, p->w, p->h);
}

static int drop_row(struct drop *p, short mx, short my)
{
    if (mx < p->x || mx >= p->x + p->w - (p->sb_on ? ax_sb_size() : 0) || my < p->y + 1 || my >= p->y + p->h - 1)
        return -1;
    int r = p->top + (my - p->y - 1) / item_h(p->d);
    return r < p->d->it.n ? r : -1;
}

static void drop_scroll_to(struct drop *p, int i)
{
    if (i < p->top)
        p->top = i;
    if (i >= p->top + p->rows)
        p->top = i - p->rows + 1;
    ax_sb_set(&p->sb, 0, p->d->it.n - 1, p->rows, p->top);
    p->top = p->sb.pos;
}

int ax_dropped_down(const AxControl *c) { return c && (ax_nat_dropped(c) || (g_drop && g_drop->c == c)); }

void ax_combo_pick(AxControl *c, int i)
{
    struct listdata *d = c->ud;
    if (i != d->index)
        combo_take(c, d, i, 1);
}

void ax_set_dropped_down(AxControl *c, int on)
{
    struct listdata *d = ld(c);
    if (!on && c && ax_nat_dropped(c)) {
        ax_nat_drop_list(c, 0);
        return;
    }
    if (!on && ax_dropped_down(c))
        g_drop->leave = 1;
    if (on && c && c->nat && d && !ax_nat_dropped(c) && c->form->f->whandle) {     /* (Windows's: OnCloseUp when it closes) */
        ax_fire(c, EV_DROPDOWN);
        ax_nat_drop_list(c, 1);
        return;
    }
    if (!d || (c->kind != AX_COMBOBOX && c->kind != AX_COLORBOX) || !on || !d->it.n || g_drop || !c->form->f->whandle)
        return;
    ax_fire(c, EV_DROPDOWN);
    int chosen = ax_drop_list(c, d, 0, 0, c->width, c->height);
    if (chosen >= 0 && chosen != d->index)
        combo_take(c, d, chosen, 1);
    ax_fire(c, EV_CLOSEUP);
    ax_invalidate(c);
}

int ax_drop_list(AxControl *c, struct listdata *d, int fx, int fy, int fw, int fh)
{
    struct drop p;
    if (g_drop || !d->it.n || !c->form->f->whandle)
        return -1;
    memset(&p, 0, sizeof(p));
    p.c = c, p.d = d, p.hot = d->index;
    measure(c, d);
    int ih = item_h(d);
    p.rows = d->it.n < d->dropcount ? d->it.n : d->dropcount;
    if (p.rows < 1)
        p.rows = 1;
    p.sb_on = d->it.n > p.rows;
    short ax, ay;
    ax_abs_xy(c, &ax, &ay);
    ax = (short)(ax + fx), ay = (short)(ay + fy);
    p.w = (short)fw, p.h = (short)(p.rows * ih + 2);
    p.x = ax, p.y = (short)(ay + fh);
    if (p.x + p.w > aes_screen_width())
        p.x = (short)(aes_screen_width() - p.w > 0 ? aes_screen_width() - p.w : 0);
    if (p.y + p.h > aes_screen_height())
        p.y = (short)(ay - p.h);
    p.sb.vert = 1, p.sb.small = 1;
    p.sb.x = (short)(p.w - 1 - ax_sb_size()), p.sb.y = 1, p.sb.w = ax_sb_size(), p.sb.h = (short)(p.h - 2);
    p.top = 0;
    drop_scroll_to(&p, p.hot >= 0 ? p.hot : 0);
    OBJECT t[1];
    USERBLK ub = { drop_draw, 0 };
    memset(t, 0, sizeof(t));
    t[0].ob_next = t[0].ob_head = t[0].ob_tail = NIL;
    t[0].ob_type = G_USERDEF, t[0].ob_flags = OF_LASTOB;
    t[0].ob_spec.userblk = &ub;
    t[0].ob_x = p.x, t[0].ob_y = p.y, t[0].ob_width = p.w, t[0].ob_height = p.h;
    g_drop = &p;
    AX_SCREEN_KEEP(p.x, p.y, p.w, p.h, 1);
    drop_redraw(&p, t);
    int chosen = -1;
    short mx, my, mb, ks, key, clk, msg[16];
    graf_mkstate(&mx, &my, &mb, &ks);
    /* the press that opened it still held: its release first (an AES answers "pressed" at once while it is, as
     * GemX's does); let go on a row, that row (a drag into the list, the VCL's) */
    int held = mb & 1;
    for (;;) {
        short ev = evnt_multi(MU_BUTTON | MU_M1 | MU_KEYBD, 1, 1, (short)(held ? 0 : 1), 1, mx, my, 1, 1, 0, 0, 0, 0,
                              0, msg, 0, &mx, &my, &mb, &ks, &key, &clk);
        if (p.leave)
            break;
        if ((ev & MU_BUTTON) && held) {
            held = 0;
            int r = mx >= p.x && my >= p.y && mx < p.x + p.w && my < p.y + p.h &&
                    !(p.sb_on && ax_sb_hit(&p.sb, mx - p.x, my - p.y)) ? drop_row(&p, mx, my) : -1;
            if (r >= 0) {
                chosen = r;
                break;
            }
            ev &= ~MU_BUTTON;
        }
        if (ev & MU_KEYBD) {
            key = (short)ax_key_norm((uint16_t)key, ks);
            int scan = (key >> 8) & 0xFF, h = p.hot < 0 ? 0 : p.hot;
            if (scan == 0x01)               /* Escape */
                break;
            if (scan == 0x1C || scan == 0x72 || (key & 0xFF) == '\t') {
                chosen = p.hot;
                break;
            }
            if (scan == 0x48 || scan == 0x50 || scan == 0x47 || scan == 0x4F || scan == 0x49 || scan == 0x51) {
                h = scan == 0x48 ? h - 1 : scan == 0x50 ? h + 1 : scan == 0x47 ? 0 : scan == 0x4F ? d->it.n - 1
                  : scan == 0x49 ? h - p.rows : h + p.rows;
                if (h < 0)
                    h = 0;
                if (h >= d->it.n)
                    h = d->it.n - 1;
                p.hot = h;
                drop_scroll_to(&p, h);
                drop_redraw(&p, t);
            }
        }
        if (ev & MU_M1) {
            int r = drop_row(&p, mx, my);
            if (r >= 0 && r != p.hot) {
                p.hot = r;
                drop_redraw(&p, t);
            }
        }
        if (ev & MU_BUTTON) {
            int inside = mx >= p.x && my >= p.y && mx < p.x + p.w && my < p.y + p.h;
            if (!inside)
                break;
            if (p.sb_on && ax_sb_hit(&p.sb, mx - p.x, my - p.y)) {    /* the scroll bar, held */
                ax_sb_mouse(&p.sb, AXM_DOWN, mx - p.x, my - p.y);
                p.top = p.sb.pos;
                drop_redraw(&p, t);
                for (;;) {
                    short e2 = evnt_multi(MU_BUTTON | MU_M1 | MU_TIMER, 1, 1, 0, 1, mx, my, 1, 1, 0, 0, 0, 0, 0, msg,
                                          50, &mx, &my, &mb, &ks, &key, &clk);
                    ax_sb_mouse(&p.sb, AXM_HOLD, mx - p.x, my - p.y);
                    p.top = p.sb.pos;
                    drop_redraw(&p, t);
                    if (e2 & MU_BUTTON)
                        break;
                }
                ax_sb_mouse(&p.sb, AXM_UP, 0, 0);
                drop_redraw(&p, t);
                continue;
            }
            chosen = drop_row(&p, mx, my);
            break;
        }
    }
    aes_screen_back();
    g_drop = NULL;
    if (!held)                              /* closed by a press (a row, outside): its release taken here */
        ax_wait_release();
    return chosen;
}

static void combo_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    struct listdata *d = c->ud;
    if (ax_nat_pointed(c, ev == AXM_UP))
        return;                             /* (in Windows's own edit field) */
    if (ev != AXM_DOWN && !(editable(d) && x < c->width - ax_sb_size() - 1)) {
        return;
    }
    if (editable(d) && x < c->width - ax_sb_size() - 1) {   /* the editable part: the cursor, the selection */
        combo_edit_place(c, d);
        short ax, ay;
        ax_abs_xy(c, &ax, &ay);
        if (ev != AXM_UP)
            edit_x_point(d->pt, 0, c->form->f->whandle, (short)(ax + x), (short)(ay + y),
                         (short)(ev == AXM_HOLD || (ks & AX_SSSHIFT)), (short)(ev == AXM_DOWN && clicks >= 2));
        return;
    }
    ax_set_dropped_down(c, 1);
}

/* AutoComplete: the first item that starts with what is typed, the rest of it selected: its index, -1 none */
static int combo_complete(AxControl *c, struct listdata *d)
{
    long b, e, at, n = (long)strlen(d->buf);
    edit_x_get_select(d->pt, 0, &b, &e, &at);
    if (!n || at != n)
        return -1;
    for (int i = 0; i < d->it.n; i++) {
        long k = 0;
        while (k < n && tolower((unsigned char)d->it.s[i][k]) == tolower((unsigned char)d->buf[k]))
            k++;
        if (k < n)
            continue;
        char *all = malloc(strlen(d->it.s[i]) + 1);
        strcpy(all, d->it.s[i]);
        memcpy(all, d->buf, (size_t)n);     /* (what was typed as it was typed) */
        edit_x_set_text(d->pt, 0, all);
        edit_x_select(d->pt, 0, (long)strlen(all), n);
        free(all);
        ax_edit_seen(c);
        d->index = i;
        ax_invalidate(c);
        return i;
    }
    return -1;
}

void ax_combo_typed(AxControl *c)
{
    struct listdata *d = c->ud;
    d->index = -1;
    for (int i = 0; i < d->it.n; i++)
        if (!strcmp(d->it.s[i], d->buf))
            d->index = i;
}

static int combo_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct listdata *d = c->ud;
    int scan = key >> 8;
    if (!(ks & AX_SSALT) && ax_nat_drop_key(c, key))
        return 1;
    if ((scan == 0x50 && (ks & AX_SSALT)) || scan == 0x3E) {    /* Alt+Down, F4: the list */
        if (!ax_nat_drop_key(c, 0x3E00))    /* (closed again: the row it is at taken) */
            ax_set_dropped_down(c, 1);
        return 1;
    }
    if (ks & AX_SSALT)
        return 0;
    if (scan == 0x1C || scan == 0x72 || scan == 0x01)
        return 0;                           /* Return, Enter, Escape (the list closed): the form's default and
                                               cancel buttons, as in a TEdit (the dropped list keeps its own) */
    int to = -2;
    switch (scan) {
    case 0x48: to = d->index - 1; break;
    case 0x50: to = d->index + 1; break;
    case 0x49: to = d->index - d->dropcount; break;
    case 0x51: to = d->index + d->dropcount; break;
    }
    if (!editable(d)) {
        if (scan == 0x47)
            to = 0;
        else if (scan == 0x4F)
            to = d->it.n - 1;
        else if (to == -2 && ch > ' ')
            to = by_letter(d, d->index, ch);
    }
    if (to != -2) {
        if (!d->it.n || to == -1)
            return 1;
        if (to < 0)
            to = 0;
        if (to >= d->it.n)
            to = d->it.n - 1;
        if (to != d->index)
            combo_take(c, d, to, 1);
        return 1;
    }
    if (!editable(d) || !d->pt_ready)
        return 0;
    combo_edit_place(c, d);
    if (ax_nat_nav(c, key, ks) || ax_undo_key(c, key, ks))
        return 1;
    EVNT ev;
    memset(&ev, 0, sizeof(ev));
    ev.mwhich = MU_KEYBD, ev.key = (short)key, ev.kstate = (short)ks;
    long err = 0;
    if (!edit_evnt(d->pt, 0, c->form->f->whandle, &ev, &err))
        return 0;
    long n = edit_x_changes(d->pt, 0);
    if (n != d->changes) {                  /* typed: the item of that text, if there is one */
        int was = d->index;
        d->changes = n;
        ax_case_fix(c);
        if (ax_more(c, AM_AUTOCOMPLETE) > 0 && ch >= ' ' && ch != 0x7F && !(ks & AX_SSCTRL) && combo_complete(c, d) >= 0) {
            ax_undo_after(c);
            ax_fire(c, EV_CHANGE);
            if (d->index != was)
                ax_fire(c, EV_SELECT);
            return 1;
        }
        ax_combo_typed(c);
        ax_undo_after(c);
        ax_fire(c, EV_CHANGE);
    }
    return 1;
}

static void combo_focus(AxControl *c, int on)
{
    struct listdata *d = c->ud;
    if (editable(d)) {
        combo_edit_place(c, d);
        if (on) {
            edit_open(d->pt, 0);
            edit_x_select(d->pt, 0, 0, (long)strlen(d->buf));
        } else {
            edit_close(d->pt, 0);
        }
    }
    ax_invalidate(c);
}

static void combo_wheel(AxControl *c, int lines, int ks)
{
    (void)ks;
    struct listdata *d = c->ud;
    int to = d->index + (lines > 0 ? 1 : -1);
    if (d->it.n && to >= 0 && to < d->it.n)
        combo_take(c, d, to, 1);
}

const struct ax_class ax_combobox_class = { list_init, list_fini, combo_draw, combo_mouse, combo_key, combo_wheel,
                                            combo_focus, 1 };

const char *ax_combo_text(AxControl *c)
{
    struct listdata *d = c->ud;
    if (editable(d))
        return d->buf;
    return d->index >= 0 && d->index < d->it.n ? d->it.s[d->index] : "";
}

void ax_combo_set_text(AxControl *c, const char *s)
{
    struct listdata *d = c->ud;
    int i = ax_items_index_of(c, s);
    if (editable(d)) {
        if (d->pt_ready) {
            edit_x_set_text(d->pt, 0, s);
            d->changes = edit_x_changes(d->pt, 0);
        } else {
            snprintf(d->buf, AX_EDIT_ROOM, "%s", s);
            c->want_sel = c->want_len = 0;
        }
        d->index = i;
    } else {
        d->index = i;                       /* (a drop-down list's text is an item's, or none) */
    }
    ax_case_fix(c);
    ax_invalidate(c);
    ax_fire(c, EV_CHANGE);
}

void ax_set_style(AxControl *c, int style)
{
    struct listdata *d = ld(c);
    if (d && (c->kind == AX_COMBOBOX || c->kind == AX_COLORBOX)) {
        const char *had = ax_combo_text(c);
        if (d->style < AX_CSDROPDOWNLIST && style >= AX_CSDROPDOWNLIST)
            d->index = ax_items_index_of(c, had);
        else if (d->style >= AX_CSDROPDOWNLIST && style < AX_CSDROPDOWNLIST && d->buf && !d->pt_ready)
            snprintf(d->buf, AX_EDIT_ROOM, "%s", had);
        d->style = style == AX_CSSIMPLE ? AX_CSDROPDOWN : style;
        if (c->kind == AX_COMBOBOX)         /* (csOwnerDrawFixed, csOwnerDrawVariable) */
            ax_more_put(c, AM_OWNERDRAW, style > AX_CSDROPDOWNLIST ? style - AX_CSDROPDOWNLIST : 0);
        ax_invalidate(c);
    }
}

void ax_set_items_own(AxControl *c, int on)
{
    if (ld(c) && c->kind == AX_COMBOBOX) {
        ax_more_put(c, AM_OWNERDRAW, on ? 1 : 0);
        ax_nat_stale(c);
        ax_invalidate(c);
    }
}

int ax_drop_down_count(const AxControl *c)
{
    struct listdata *d = ld(c);
    return d ? d->dropcount : 0;
}

int ax_style(const AxControl *c)
{
    struct listdata *d = ld(c);
    return d ? d->style : 0;
}

void ax_set_drop_down_count(AxControl *c, int n)
{
    struct listdata *d = ld(c);
    if (d && n > 0)
        d->dropcount = n;
}

/* ---- Items ------------------------------------------------------------------------------------------------ */

void ax_list_changed(AxControl *c)
{
    struct listdata *d = ld(c);
    if (!d)
        return;
    if (d->index >= d->it.n)
        d->index = -1;
    if (d->anchor >= d->it.n)
        d->anchor = d->index;
    ax_invalidate(c);
}

/* a memo's Lines: the text's lines, changed and put back (ax_memo.c) */
static void memo_lines(AxControl *c, struct ax_strings *l)
{
    int n = ax_memo_line_count(c);
    for (int i = 0; i < n; i++)
        ax_strings_insert(l, i, ax_memo_line(c, i));
}

int ax_items_count(const AxControl *c)
{
    struct ax_strings *tl = ax_tabs_items(c);
    if (tl)
        return tl->n;
    if (c && c->kind == AX_MEMO)
        return ax_memo_line_count((AxControl *)c);
    struct listdata *d = ld(c);
    return d ? d->it.n : 0;
}

const char *ax_item(const AxControl *c, int i)
{
    struct ax_strings *tl = ax_tabs_items(c);
    if (tl)
        return i >= 0 && i < tl->n ? tl->s[i] : "";
    if (c && c->kind == AX_MEMO)
        return ax_memo_line((AxControl *)c, i);
    struct listdata *d = ld(c);
    if (d && d->virt)
        return ax_lv_text(c, i);
    return d && i >= 0 && i < d->it.n ? d->it.s[i] : "";
}

static int cmp_text(const char *a, const char *b)
{
    for (;; a++, b++) {
        int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
        if (x != y || !x)
            return x - y;
    }
}

void ax_items_insert(AxControl *c, int i, const char *s)
{
    struct ax_strings *tl = ax_tabs_items(c);
    if (tl) {                               /* a tab control's tabs */
        ax_strings_insert(tl, i, s ? s : "");
        ax_invalidate(c);
        return;
    }
    if (c && c->kind == AX_MEMO) {
        struct ax_strings l = { 0 };
        memo_lines(c, &l);
        ax_strings_insert(&l, i, s ? s : "");
        ax_memo_set_lines(c, &l);
        ax_strings_clear(&l);
        free(l.s), free(l.fl), free(l.obj);
        return;
    }
    struct listdata *d = ld(c);
    if (!d || d->virt)
        return;
    if (i <= d->index && d->index >= 0 && i >= 0 && i < d->it.n)
        d->index++;
    ax_strings_insert(&d->it, i, s ? s : "");
    ax_list_changed(c);
}

int ax_items_add(AxControl *c, const char *s)
{
    struct listdata *d = ld(c);
    int i = ax_items_count(c);
    if (d && d->virt)
        return -1;
    if (d && d->sorted)
        for (i = 0; i < d->it.n && cmp_text(d->it.s[i], s ? s : "") <= 0; i++)
            ;
    ax_items_insert(c, i, s);
    return i;
}

void ax_items_delete(AxControl *c, int i)
{
    struct ax_strings *tl = ax_tabs_items(c);
    if (tl) {
        ax_strings_delete(tl, i);
        if (ax_tab_index(c) >= tl->n)
            ax_set_tab_index(c, tl->n - 1);
        ax_invalidate(c);
        return;
    }
    if (c && c->kind == AX_MEMO) {
        struct ax_strings l = { 0 };
        memo_lines(c, &l);
        ax_strings_delete(&l, i);
        ax_memo_set_lines(c, &l);
        ax_strings_clear(&l);
        free(l.s), free(l.fl), free(l.obj);
        return;
    }
    struct listdata *d = ld(c);
    if (!d || d->virt || i < 0 || i >= d->it.n)
        return;
    ax_strings_delete(&d->it, i);
    if (d->index == i)
        d->index = -1;
    else if (d->index > i)
        d->index--;
    ax_list_changed(c);
}

void ax_items_clear(AxControl *c)
{
    struct ax_strings *tl = ax_tabs_items(c);
    if (tl) {
        ax_strings_clear(tl);
        ax_invalidate(c);
        return;
    }
    if (c && c->kind == AX_MEMO) {
        ax_set_text(c, "");
        return;
    }
    struct listdata *d = ld(c);
    if (!d)
        return;
    if (d->virt) {
        ax_set_items_count(c, 0);
        return;
    }
    ax_strings_clear(&d->it);
    d->index = -1, d->top = 0, d->anchor = -1;
    ax_list_changed(c);
}

void ax_set_item(AxControl *c, int i, const char *s)
{
    struct ax_strings *tl = ax_tabs_items(c);
    if (tl) {
        if (i >= 0 && i < tl->n) {
            free(tl->s[i]);
            tl->s[i] = ax_strdup(s);
            ax_invalidate(c);
        }
        return;
    }
    if (c && c->kind == AX_MEMO) {
        struct ax_strings l = { 0 };
        memo_lines(c, &l);
        if (i >= 0 && i < l.n) {
            free(l.s[i]);
            l.s[i] = ax_strdup(s);
        }
        ax_memo_set_lines(c, &l);
        ax_strings_clear(&l);
        free(l.s), free(l.fl), free(l.obj);
        return;
    }
    struct listdata *d = ld(c);
    if (!d || i < 0 || i >= d->it.n)
        return;
    if (d->virt) {                          /* (told as it asks) */
        if (d->asking && d->vat == i + 1) {
            free(d->vtext);
            d->vtext = ax_strdup(s);
        }
        return;
    }
    free(d->it.s[i]);
    d->it.s[i] = ax_strdup(s);
    ax_list_changed(c);
}

int ax_items_index_of(const AxControl *c, const char *s)
{
    int n = ax_items_count(c);
    for (int i = 0; i < n; i++)
        if (!cmp_text(ax_item(c, i), s ? s : ""))
            return i;
    return -1;
}

void ax_set_items_text(AxControl *c, const char *lines)
{
    struct ax_strings *tl = ax_tabs_items(c);
    if (tl) {
        ax_strings_set_text(tl, lines);
        ax_invalidate(c);
        return;
    }
    if (c && c->kind == AX_MEMO) {
        ax_set_text(c, lines);
        return;
    }
    struct listdata *d = ld(c);
    if (!d || d->virt)
        return;
    ax_strings_set_text(&d->it, lines);
    d->index = -1, d->top = 0, d->anchor = -1;
    if (d->sorted)
        ax_set_sorted(c, 1);
    ax_list_changed(c);
}

void ax_set_item_index(AxControl *c, int i)
{
    if (c && (c->kind == AX_TABCONTROL || c->kind == AX_PAGECONTROL)) {
        ax_set_tab_index(c, i);
        return;
    }
    struct listdata *d = ld(c);
    if (!d)
        return;
    if (i < -1 || i >= d->it.n)
        i = -1;
    if ((c->kind == AX_COMBOBOX || c->kind == AX_COLORBOX)) {
        combo_take(c, d, i, 0);             /* (the VCL's: no OnChange when the program sets ItemIndex) */
        return;
    }
    d->index = i;
    if (!d->multi)
        selected_only(d, i);
    d->anchor = i;
    if (i >= 0)
        ax_show_item(c, i);
    ax_invalidate(c);
}

int ax_item_index(const AxControl *c)
{
    if (c && (c->kind == AX_TABCONTROL || c->kind == AX_PAGECONTROL))
        return ax_tab_index(c);
    struct listdata *d = ld(c);
    return d ? d->index : -1;
}

void ax_set_selected(AxControl *c, int i, int on)
{
    struct listdata *d = ld(c);
    if (!d || i < 0 || i >= d->it.n)
        return;
    if (!d->multi) {
        ax_set_item_index(c, on ? i : (d->index == i ? -1 : d->index));
        return;
    }
    if (on)
        d->it.fl[i] |= AXI_SELECTED;
    else
        d->it.fl[i] &= (unsigned short)~AXI_SELECTED;
    ax_invalidate(c);
}

int ax_selected(const AxControl *c, int i)
{
    struct listdata *d = ld(c);
    if (!d || i < 0 || i >= d->it.n)
        return 0;
    return d->multi ? (d->it.fl[i] & AXI_SELECTED) != 0 : i == d->index;
}

int ax_sel_count(const AxControl *c)
{
    struct listdata *d = ld(c);
    if (!d)
        return 0;
    if (!d->multi)
        return d->index >= 0;               /* (the VCL's -1 for a single selection: here 0 or 1) */
    int n = 0;
    for (int i = 0; i < d->it.n; i++)
        n += (d->it.fl[i] & AXI_SELECTED) != 0;
    return n;
}

void ax_set_multi_select(AxControl *c, int on)
{
    struct listdata *d = ld(c);
    if (d && (c->kind != AX_COMBOBOX && c->kind != AX_COLORBOX)) {
        d->multi = on != 0;
        selected_only(d, d->index);
        ax_invalidate(c);
    }
}

int ax_multi_select(const AxControl *c)
{
    struct listdata *d = ld(c);
    return d && d->multi;
}

/* the rows in another order: row k is the one that was order[k]; all a row has goes with it, the selection too */
void ax_items_order(AxControl *c, const int *order)
{
    struct listdata *d = ld(c);
    int n = d ? d->it.n : 0, index = -1, anchor = -1;
    if (n < 2 || d->virt)
        return;
    struct ax_strings to = d->it;
    to.s = malloc((size_t)to.cap * sizeof(*to.s)), to.fl = malloc((size_t)to.cap * sizeof(*to.fl));
    to.obj = malloc((size_t)to.cap * sizeof(*to.obj));
    to.data = d->it.data ? malloc((size_t)to.cap * sizeof(*to.data)) : NULL;
    for (int k = 0; k < n; k++) {
        int i = order[k];
        to.s[k] = d->it.s[i], to.fl[k] = d->it.fl[i], to.obj[k] = d->it.obj[i];
        if (to.data)
            to.data[k] = d->it.data[i];
        if (i == d->index)
            index = k;
        if (i == d->anchor)
            anchor = k;
    }
    free(d->it.s), free(d->it.fl), free(d->it.obj), free(d->it.data);
    d->it = to;
    d->index = index, d->anchor = anchor;
    ax_list_changed(c);
}

static const struct listdata *g_sorting;

static int by_text(const void *a, const void *b)        /* (equal ones as they were) */
{
    int i = *(const int *)a, j = *(const int *)b, r = cmp_text(g_sorting->it.s[i], g_sorting->it.s[j]);
    return r ? r : i - j;
}

void ax_set_sorted(AxControl *c, int on)
{
    struct listdata *d = ld(c);
    if (!d || d->virt)
        return;
    d->sorted = on != 0;
    if (on && d->it.n > 1) {
        int *order = malloc((size_t)d->it.n * sizeof(*order));
        for (int i = 0; i < d->it.n; i++)
            order[i] = i;
        g_sorting = d;
        qsort(order, (size_t)d->it.n, sizeof(*order), by_text);
        ax_items_order(c, order);
        free(order);
        for (int i = 0; i < d->it.n; i++)
            d->it.fl[i] &= (unsigned short)~AXI_SELECTED;
        d->index = -1, d->anchor = -1;
    }
    ax_list_changed(c);
}

int ax_sorted(const AxControl *c)
{
    struct listdata *d = ld(c);
    return d && d->sorted;
}

void ax_set_item_data(AxControl *c, int i, intptr_t data)
{
    struct listdata *d = ld(c);
    if (!d || d->virt || i < 0 || i >= d->it.n)
        return;
    if (!d->it.data)
        d->it.data = calloc((size_t)d->it.cap, sizeof(*d->it.data));
    d->it.data[i] = data;
}

intptr_t ax_item_data(const AxControl *c, int i)
{
    struct listdata *d = ld(c);
    return d && d->it.data && i >= 0 && i < d->it.n ? d->it.data[i] : 0;
}

uint32_t ax_item_color(const AxControl *c, int i)
{
    struct listdata *d = ld(c);
    int k = d && i >= 0 && i < d->it.n ? d->it.fl[i] >> AXI_INK_SHIFT : 0;
    return k && k <= d->nink ? d->ink[k - 1] : AX_CLNONE;
}

void ax_show_item(AxControl *c, int i)
{
    struct listdata *d = ld(c);
    if (!d || i < 0 || i >= d->it.n)
        return;
    if (c->kind == AX_LISTVIEW)
        ax_lv_show_row(c, i);
    else
        show_row(c, d, i);
    ax_invalidate(c);
}

void ax_set_top_index(AxControl *c, int i)
{
    struct listdata *d = ld(c);
    if (d) {
        d->top = i;
        ax_invalidate(c);
    }
}

int ax_top_index(const AxControl *c)
{
    struct listdata *d = ld(c);
    if (d && c->nat)
        ax_nat_top((AxControl *)c);
    return d ? d->top : 0;
}

void ax_set_item_height(AxControl *c, int h)
{
    struct listdata *d = ld(c);
    if (d) {
        d->item_h = h;
        ax_invalidate(c);
    }
}

int ax_item_height(const AxControl *c)
{
    struct listdata *d = ld(c);
    return d ? item_h(d) : 0;
}

void ax_set_item_checked(AxControl *c, int i, int on)
{
    struct listdata *d = ld(c);
    if (!d || i < 0 || i >= d->it.n)
        return;
    ax_set_item_state(c, i, on ? AX_CBCHECKED : AX_CBUNCHECKED);
}

static void item_flag(AxControl *c, int i, int which, int on)
{
    struct listdata *d = ld(c);
    if (!d || i < 0 || i >= d->it.n)
        return;
    unsigned short fl = (unsigned short)((d->it.fl[i] & ~which) | (on ? which : 0));
    if (fl == d->it.fl[i])
        return;
    d->it.fl[i] = fl;
    if (!d->asking)
        ax_invalidate(c);
}

static int item_has(const AxControl *c, int i, int which)
{
    struct listdata *d = ld(c);
    return d && i >= 0 && i < d->it.n && (d->it.fl[i] & which) != 0;
}

void ax_set_item_state(AxControl *c, int i, int s)
{
    item_flag(c, i, AXI_CHECKED, s == AX_CBCHECKED);
    item_flag(c, i, AXI_GRAYED, s == AX_CBGRAYED);
}

int ax_item_state(const AxControl *c, int i)
{
    return item_has(c, i, AXI_CHECKED) ? AX_CBCHECKED : item_has(c, i, AXI_GRAYED) ? AX_CBGRAYED : AX_CBUNCHECKED;
}

void ax_set_item_enabled(AxControl *c, int i, int on) { item_flag(c, i, AXI_OFF, !on); }
int ax_item_enabled(const AxControl *c, int i) { return !item_has(c, i, AXI_OFF); }
void ax_set_item_header(AxControl *c, int i, int on) { item_flag(c, i, AXI_HEADER, on); }
int ax_item_header(const AxControl *c, int i) { return item_has(c, i, AXI_HEADER); }

int ax_item_checked(const AxControl *c, int i)
{
    struct listdata *d = ld(c);
    return d && i >= 0 && i < d->it.n && (d->it.fl[i] & AXI_CHECKED) != 0;
}

int ax_item_at_pos(const AxControl *c, int x, int y)
{
    struct listdata *d = ld(c);
    int iw;
    if (!d || x < 0 || x >= c->width)
        return -1;
    if (c->kind == AX_LISTVIEW)
        return ax_lv_item_at(c, x, y);
    int cols = columns(c), i = row_at(c, d, cols ? layout((AxControl *)c, (struct listdata *)d, &iw) : 0, x, y);
    return y >= 2 && i >= 0 && i < d->it.n ? i : -1;
}

/* its place in the control, shown or not (ItemRect) */
void ax_item_rect(const AxControl *c, int i, int *x1, int *y1, int *x2, int *y2)
{
    struct listdata *d = ld(c);
    int iw = 0, cols, rows, ih;
    *x1 = *y1 = *x2 = *y2 = 0;
    if (!d || c->kind == AX_LISTVIEW || i < 0 || i >= d->it.n)
        return;
    rows = layout((AxControl *)c, d, &iw), cols = columns(c), ih = item_h(d), i -= d->top;
    int k = cols ? (i >= 0 ? i / rows : -((-i + rows - 1) / rows)) : 0, r = i - k * rows;
    if (!cols)
        r = i;
    *x1 = 2 + (cols ? iw * k / cols : 0), *y1 = 2 + r * ih;
    *x2 = 2 + (cols ? iw * (k + 1) / cols : iw), *y2 = *y1 + ih;
}

/* ---- the colour box's calls ---------------------------------------------------------------------------------- */

uint32_t ax_color_at(const AxControl *c, int i)
{
    struct listdata *d = ld(c);
    return d && d->colors && i >= 0 && i < d->it.n ? (uint32_t)(uintptr_t)d->it.obj[i] & 0xFFFFFF : 0;
}

#define COLOR_ADDED 0x2000000u              /* (an item's object: the colour, 0x1000000, and this when it was added) */

int ax_colors_add(AxControl *c, const char *name, uint32_t rgb)
{
    struct listdata *d = ld(c);
    if (!d || !d->colors)
        return -1;
    int k = ax_strings_insert(&d->it, d->it.n, name ? name : "");
    d->it.obj[k] = (void *)(uintptr_t)((rgb & 0xFFFFFF) | 0x1000000u | COLOR_ADDED);
    ax_invalidate(c);
    return k;
}

/* Style: the VCL's standard colours (0), with its extended ones after them (1); the added ones stay after those, and
 * the chosen colour stays chosen */
void ax_set_color_style(AxControl *c, int extended)
{
    static const struct { const char *name; uint32_t rgb; } ext[4] = {
        { "Money Green", 0xC0DCC0 }, { "Sky Blue", 0xA6CAF0 }, { "Cream", 0xFFFBF0 }, { "Medium Gray", 0xA0A0A4 } };
    struct listdata *d = ld(c);
    if (!d || !d->colors || (extended != 0) == (d->color_ext != 0))
        return;
    int had = ax_item_index(c);
    uint32_t sel = had >= 0 ? ax_color_at(c, had) : 0;
    if (extended)                           /* after the 16 standard ones */
        for (int i = 0; i < 4; i++) {
            int k = ax_strings_insert(&d->it, 16 + i, ext[i].name);
            d->it.obj[k] = (void *)(uintptr_t)(ext[i].rgb | 0x1000000u);
        }
    else
        for (int i = 0; i < 4 && d->it.n > 16; i++)
            ax_strings_delete(&d->it, 16);
    d->color_ext = extended != 0;
    if (had >= 0)
        ax_set_selected_color(c, sel);
    ax_invalidate(c);
}

int ax_color_style(const AxControl *c)
{
    struct listdata *d = ld(c);
    return d && d->color_ext;
}

uint32_t ax_selected_color(const AxControl *c)
{
    return ax_color_at(c, ax_item_index(c));
}

void ax_set_selected_color(AxControl *c, uint32_t rgb)
{
    struct listdata *d = ld(c);
    if (!d || !d->colors)
        return;
    for (int i = 0; i < d->it.n; i++)
        if (ax_color_at(c, i) == (rgb & 0xFFFFFF)) {
            ax_set_item_index(c, i);
            return;
        }
    char name[16];                          /* not in the list: added, by its number (the VCL's custom colour) */
    snprintf(name, sizeof(name), "#%06X", (unsigned)(rgb & 0xFFFFFF));
    ax_set_item_index(c, ax_colors_add(c, name, rgb));
}