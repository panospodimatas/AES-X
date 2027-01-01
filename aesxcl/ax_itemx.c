/* AESXCL (A13): a list view's row, a tree view's node edited in its place (an edit field over its text: a click on the one
 * already selected, or the program's call), and drawn by the program (OnCustomDrawItem): what it says of the colours,
 * or its own picture of it.  ax_views.c draws and says where an item is, ax_natviews_win.c on Windows.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"

struct ax_itemx {
    AxControl *ed;                          /* the edit field, hidden while nothing is edited; NULL none yet */
    int item, editable, ending;             /* item: the one edited, -1 none */
    char *was;                              /* its text as the editing began */
    AxItemEditEvent edit_fn;
    void *edit_data;
    int draws;                              /* AX_ID*: what the program is asked about */
    AxItemDrawEvent draw_fn;
    void *draw_data;
    int drawing, d_item, d_sub, d_state, d_box[4];
};

int ax_itemx_inside;                        /* an edit field is made in a list (ax_create lets it) */

static struct { AxControl *c; int item; long long due; } g_wait;    /* a click that may begin it: no double click yet */

static int takes(const AxControl *c)
{
    return c && (c->kind == AX_LISTVIEW || c->kind == AX_TREEVIEW);
}

static struct ax_itemx *ix(AxControl *c)
{
    if (!c->itemx) {
        c->itemx = calloc(1, sizeof(*c->itemx));
        c->itemx->item = -1;
    }
    return c->itemx;
}

void ax_itemx_free(AxControl *c)
{
    if (g_wait.c == c)
        g_wait.c = NULL;
    if (c->itemx)
        free(c->itemx->was);
    free(c->itemx);
    c->itemx = NULL;
}

/* ---- edited in its place ---------------------------------------------------------------------------------------- */

static const char *text_of(const AxControl *c, int i)
{
    return c->kind == AX_TREEVIEW ? ax_node_text(c, i) : ax_item(c, i);
}

static int there(AxControl *c, int i)
{
    return i >= 0 && (c->kind == AX_TREEVIEW ? ax_node_place(c, i) >= 0 : i < ax_items_count(c));
}

void ax_on_item_edit(AxControl *c, AxItemEditEvent fn, void *data)
{
    if (takes(c))
        ix(c)->edit_fn = fn, ix(c)->edit_data = data;
}

void ax_set_items_editable(AxControl *c, int on)
{
    if (takes(c))
        ix(c)->editable = on != 0;
}

int ax_items_editable(const AxControl *c) { return takes(c) && c->itemx && c->itemx->editable; }
int ax_item_editing(const AxControl *c) { return takes(c) && c->itemx ? c->itemx->item : -1; }

/* the field over the item's text, as wide as what is typed needs; 0 the item does not show */
static int put(AxControl *c)
{
    struct ax_itemx *x = c->itemx;
    int x1, y1, x2, y2, h = ax_line_height_of(x->ed) + 6;
    if (!ax_item_place(c, x->item, 0, AX_IPLABEL, &x1, &y1, &x2, &y2))
        return 0;
    int w = ax_text_width_of(x->ed, ax_text(x->ed)) + 24, room = c->width - 2 - x1;
    if (w < 60)
        w = 60;
    if (w > room)
        w = room;
    if (w < 20)
        return 0;
    if (x->ed->left != x1 || x->ed->width != w || x->ed->top != y1 + (y2 - y1 - h) / 2 || x->ed->height != h)
        ax_set_bounds(x->ed, x1, y1 + (y2 - y1 - h) / 2, w, h);
    return 1;
}

static void typed(AxControl *ed, void *data)
{
    (void)data;
    if (ed->parent->itemx->item >= 0 && !ed->parent->itemx->ending)
        put(ed->parent);
}

static void left(AxControl *ed, void *data)
{
    (void)data;
    ax_item_edit_end(ed->parent, 1);
}

static void pressed(AxControl *ed, uint16_t *key, unsigned ks, void *data)
{
    (void)data, (void)ks;
    int scan = *key >> 8;
    if (scan == 0x1C || scan == 0x72 || scan == 0x01) {
        *key = 0;
        ax_item_edit_end(ed->parent, scan != 0x01);
    }
}

int ax_item_edit(AxControl *c, int item)
{
    if (!takes(c) || !ax_effectively_enabled(c) || !there(c, item))
        return 0;
    struct ax_itemx *x = ix(c);
    g_wait.c = NULL;
    if (x->item == item)
        return 1;
    ax_item_edit_end(c, 1);
    if (!ax_alive(c) || (x->edit_fn && !x->edit_fn(c, item, AX_IEBEGIN, text_of(c, item), x->edit_data)) || !ax_alive(c) ||
        !there(c, item))
        return 0;
    if (c->kind == AX_TREEVIEW)
        ax_node_show(c, item);
    else
        ax_lv_show_row(c, item);
    ax_nat_push(c);
    if (!x->ed) {
        ax_itemx_inside = 1;
        x->ed = ax_create(AX_EDIT, c, "");
        ax_itemx_inside = 0;
        if (!x->ed)
            return 0;
        x->ed->inner = 1, x->ed->tab_stop = 0;
        ax_on_change(x->ed, typed, NULL);
        ax_on_exit(x->ed, left, NULL);
        ax_on_key_down(x->ed, pressed, NULL);
    }
    free(x->was);
    x->was = ax_strdup(text_of(c, item));
    x->item = item, x->ending = 1;
    ax_set_text(x->ed, x->was);
    x->ending = 0;
    if (!put(c)) {
        x->item = -1;
        return 0;
    }
    ax_set_visible(x->ed, 1);
    ax_focus_to(c->form, x->ed, 1);
    ax_select_all(x->ed);
    return 1;
}

void ax_item_edit_end(AxControl *c, int keep)
{
    struct ax_itemx *x = takes(c) ? c->itemx : NULL;
    if (!x || x->item < 0 || x->ending)
        return;
    int item = x->item, same = there(c, item) && !strcmp(text_of(c, item), x->was);
    char *now = ax_strdup(ax_text(x->ed));
    x->ending = 1;
    if (c->form->f->active == x->ed)
        ax_focus_to(c->form, c, 0);
    if (ax_alive(c)) {
        ax_set_visible(x->ed, 0);
        x->item = -1, x->ending = 0;
        ax_invalidate(c);
        if (!same)
            keep = 0;                       /* (its row is another by now) */
        int yes = !x->edit_fn || x->edit_fn(c, item, keep ? AX_IEEND : AX_IECANCEL, now, x->edit_data);
        if (keep && yes && ax_alive(c) && there(c, item)) {
            if (c->kind == AX_TREEVIEW)
                ax_node_set_text(c, item, now);
            else if (!ax_owner_data(c))
                ax_set_item(c, item, now);
        }
    }
    free(now);
}

/* ITEM was pressed once more where its text is: edited when no double click comes of it; c NULL: something else came */
void ax_item_edit_wait(AxControl *c, int item)
{
    g_wait.c = c && ax_items_editable(c) ? c : NULL;
    g_wait.item = item, g_wait.due = ax_now_ms() + 550;
}

/* with the timers: ms until it is asked again, -1 no matter */
long ax_item_edit_tick(int fire)
{
    AxControl *a = ax_active_form();
    a = a && a->f ? a->f->active : NULL;
    if (fire && a && a->inner && a->parent->itemx->item >= 0 && !a->parent->itemx->ending) {
        AxControl *c = a->parent;           /* (its row went, or is another) */
        if (!there(c, c->itemx->item) || strcmp(text_of(c, c->itemx->item), c->itemx->was))
            ax_item_edit_end(c, 0);
    }
    if (!g_wait.c)
        return -1;
    long long left_ms = g_wait.due - ax_now_ms();
    if (left_ms > 0 || !fire)
        return left_ms > 0 ? (long)left_ms : 0;
    AxControl *c = g_wait.c;
    short x, y, b, ks;
    graf_mkstate(&x, &y, &b, &ks);
    g_wait.c = NULL;
    if (!b && ax_alive(c) && ax_has_keys(c))
        ax_item_edit(c, g_wait.item);
    return -1;
}

/* ---- drawn by the program --------------------------------------------------------------------------------------- */

void ax_on_item_draw(AxControl *c, int what, AxItemDrawEvent fn, void *data)
{
    if (!takes(c))
        return;
    struct ax_itemx *x = ix(c);
    x->draws = fn ? what : 0, x->draw_fn = fn, x->draw_data = data;
    ax_invalidate(c);
}

int ax_item_draws(const AxControl *c) { return c->itemx ? c->itemx->draws : 0; }

int ax_drawing_view_item(const AxControl *c, int *item, int *sub, int *x1, int *y1, int *x2, int *y2, int *state)
{
    const struct ax_itemx *x = takes(c) ? c->itemx : NULL;
    if (!x || !x->drawing)
        return 0;
    *item = x->d_item, *sub = x->d_sub, *state = x->d_state;
    *x1 = x->d_box[0], *y1 = x->d_box[1], *x2 = x->d_box[2], *y2 = x->d_box[3];
    return 1;
}

uint32_t *ax_item_ask(AxControl *c, int item, int sub, int x, int y, int w, int h, int state, AxItemLook *look, int *rest, int *pw,
                      int *ph)
{
    struct ax_itemx *i = c->itemx;
    look->ink = look->ground = AX_CLNONE, look->style = -1;
    *rest = 1;
    if (!i || !i->draw_fn || i->drawing || w <= 0 || h <= 0)
        return NULL;
    AxCanvas *cv = ax_canvas(c);
    ax_cv_paint_part(cv, x, y, w, h, AX_CLNONE);
    i->drawing = 1, i->d_item = item, i->d_sub = sub, i->d_state = state;
    i->d_box[0] = x, i->d_box[1] = y, i->d_box[2] = x + w, i->d_box[3] = y + h;
    *rest = i->draw_fn(c, item, sub, x, y, x + w, y + h, state, look, i->draw_data) != 0;
    i->drawing = 0;
    uint32_t *px = ax_cv_paint_end(cv, pw, ph);
    for (long k = 0; px && k < (long)*pw * *ph; k++)
        if (px[k] >> 24)
            return px;
    free(px);                               /* (it drew nothing) */
    return NULL;
}
