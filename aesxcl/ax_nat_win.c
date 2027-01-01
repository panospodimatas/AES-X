/* AESXCL on Windows: the components' side of Windows's own controls (ax_nat.h).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef _WIN32
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "ax_nat.h"

static int g_off = -1;                      /* AESXCL draws them all (ax_native_controls, AESXCL_DRAWN) */

int ax_native_controls(int on)
{
    if (g_off < 0) {
        const char *e = getenv("AESXCL_DRAWN");
        g_off = e && *e && *e != '0';
    }
    int was = !g_off;
    if (on >= 0)
        g_off = !on;
    return was;
}

static int kind_alone(const AxControl *c)
{
    switch (c->kind) {
    case AX_EDIT: if (c->hot) return AXN_HOTKEY;
        /* fall through */
    case AX_MEMO: return AXN_EDIT;
    case AX_LISTBOX: case AX_CHECKLISTBOX: return AXN_LIST;
    case AX_COMBOBOX: case AX_COLORBOX: return AXN_COMBO;
    case AX_TREEVIEW: return AXN_TREE;
    case AX_LISTVIEW: return AXN_VIEWLIST;
    case AX_HEADERCONTROL: return AXN_HEADER;
    case AX_MONTHCALENDAR: return AXN_CALENDAR;
    case AX_DATETIMEPICKER: return AXN_PICKER;
    case AX_TABCONTROL: case AX_PAGECONTROL:    /* (Windows's have no look of today at the other sides) */
        return ax_more(c, AM_TABPOS) ? 0 : AXN_TABS;
    case AX_STATUSBAR: return AXN_STATUS;
    case AX_TOOLBAR: return AXN_TOOLBAR;
    case AX_PROGRESSBAR: return AXN_PROGRESS;
    case AX_TRACKBAR: return AXN_TRACK;
    case AX_UPDOWN: return AXN_UPDOWN;
    case AX_SCROLLBAR: return AXN_SCROLL;
    case AX_BUTTON: case AX_CHECKBOX: case AX_RADIOBUTTON: case AX_GROUPBOX:
        if (ax_ctl_ink(c) != AX_CLNONE)     /* (Windows's own take no colour for their words: drawn, in the same look) */
            return 0;
        return c->kind == AX_BUTTON ? AXN_BUTTON : c->kind == AX_CHECKBOX ? AXN_CHECK : c->kind == AX_GROUPBOX ? AXN_GROUP : AXN_RADIO;
    case AX_BITBTN: {
        int down;
        return ax_ctl_ink(c) == AX_CLNONE && ax_bitbtn_plain(c, &down) ? AXN_BUTTON : 0;
    }
    case AX_PANEL: return ax_is_link(c) ? AXN_LINK : 0;
    default: return 0;
    }
}

/* those AESXCL draws nothing of under Windows's own (its corners, its ground are seen through it) */
static int bare(int kind)
{
    return kind == AXN_BUTTON || kind == AXN_CHECK || kind == AXN_RADIO || kind == AXN_GROUP || kind == AXN_LINK || kind == AXN_TABS ||
           kind == AXN_TOOLBAR || kind == AXN_TRACK;
}

/* Windows's own would be cut away where another component lies over it, with nothing there: AESXCL draws it all */
static int kind_of(const AxControl *c)
{
    int kind = kind_alone(c);
    return c->nat_under && bare(kind) ? 0 : kind;
}

int ax_nat_picture;
int ax_nat_kind(const AxControl *c) { return c->nat || (kind_of(c) && ax_native_controls(-1)); }
int ax_nat_blank(const AxControl *c)
{
    return (c->kind == AX_BUTTON || c->kind == AX_CHECKBOX || c->kind == AX_RADIOBUTTON || c->kind == AX_GROUPBOX) && ax_nat_shows(c);
}

int ax_nat_shows(const AxControl *c) { return !ax_nat_picture && kind_of(c) && ax_native_controls(-1); }

void ax_nat_drop(AxControl *c)
{
    if (c->nat)
        axn_free(c->nat);
    c->nat = NULL;
}

/* ---- where it is ---- */

struct cuts {
    short r[48][4];
    int n;
};

static int overlap(const short *a, int x, int y, int w, int h)
{
    return a[0] < x + w && x < a[0] + a[2] && a[1] < y + h && y < a[1] + a[3];
}

/* its own place on the screen */
static void place_of(const AxControl *c, short *r)
{
    ax_abs_xy(c, &r[0], &r[1]);
    OBJECT *t = c->form->f->tree;
    if (c->kind == AX_EDIT && t && c->obj >= 0)     /* (made narrower for the buttons at its ends) */
        r[2] = t[c->obj].ob_width, r[3] = t[c->obj].ob_height;
    else
        r[2] = (short)c->width, r[3] = (short)c->height;
}

/* the parts of it other components are drawn over, and the parents' insides it is in */
static void shows(AxControl *c, const short *at)
{
    static struct cuts in, over;
    GRECT r[32];
    in.n = over.n = 0;
    int k = ax_mdi_shows(c, at[0], at[1], at[2], at[3], r, 32), all = k < 0;
    if (all) {
        memcpy(in.r[0], at, sizeof(in.r[0]));
        in.n = 1;
    }
    for (int i = 0; i < k; i++) {
        in.r[i][0] = (short)(at[0] + r[i].g_x), in.r[i][1] = (short)(at[1] + r[i].g_y);
        in.r[i][2] = r[i].g_w, in.r[i][3] = r[i].g_h, in.n = i + 1;
    }
    for (AxControl *p = c; p->parent; p = p->parent) {
        AxControl *q = p->parent;
        int after = 0;
        for (int i = 0; i < q->nkids && over.n < 48; i++) {
            AxControl *s = q->kids[i];
            if (s == p)
                after = 1;
            else if (after && !AX_NONVISUAL(s->kind) && ax_effectively_visible(s)) {
                short o[4];
                place_of(s, o);
                if (overlap(o, at[0], at[1], at[2], at[3]))
                    memcpy(over.r[over.n++], o, sizeof(o));
            }
        }
        if (q->kind == AX_FORM)
            break;
        short o[4];
        place_of(q, o);
        int cut = 0;
        for (int i = 0; i < in.n; i++) {
            short *a = in.r[i];
            int x0 = a[0] > o[0] ? a[0] : o[0], y0 = a[1] > o[1] ? a[1] : o[1];
            int x1 = a[0] + a[2] < o[0] + o[2] ? a[0] + a[2] : o[0] + o[2], y1 = a[1] + a[3] < o[1] + o[3] ? a[1] + a[3] : o[1] + o[3];
            if (x0 != a[0] || y0 != a[1] || x1 != a[0] + a[2] || y1 != a[1] + a[3])
                cut = 1;
            a[0] = (short)x0, a[1] = (short)y0, a[2] = (short)(x1 > x0 ? x1 - x0 : 0), a[3] = (short)(y1 > y0 ? y1 - y0 : 0);
        }
        if (cut)
            all = 0;
    }
    if (c->kind == AX_GROUPBOX && over.n < 48) {   /* (its frame alone: what lies in it is beside it) */
        int top = ax_line_height_of(c) + 2;
        short *o = over.r[over.n++];
        o[0] = (short)(at[0] + 4), o[1] = (short)(at[1] + top), o[2] = (short)(at[2] - 8), o[3] = (short)(at[3] - top - 4);
        if (o[2] <= 0 || o[3] <= 0)
            over.n--;
    }
    for (int i = 0; (c->kind == AX_TOOLBAR || c->kind == AX_GROUPBOX || c->itemx) && i < c->nkids && over.n < 48; i++)      /* (an edit field among its buttons) */
        if (c->kids[i]->kind != AX_TOOLBUTTON && !AX_NONVISUAL(c->kids[i]->kind) && ax_effectively_visible(c->kids[i]))
            place_of(c->kids[i], over.r[over.n++]);
    axn_clip(c->nat, at, (const short (*)[4])in.r, all ? -1 : in.n, (const short (*)[4])over.r, over.n);
}

/* a component after it in one of its parents, over a part of it that is drawn */
static int under(const AxControl *c, int kind)
{
    short at[4], in[4] = { 0, 0, 0, 0 };
    place_of(c, at);
    if (kind == AXN_TABS) {                 /* (the tabs alone) */
        struct nat_bar b;
        axg_bar((AxControl *)c, &b);
        if (b.band < at[3])
            at[3] = (short)b.band;
    } else if (kind == AXN_GROUP) {         /* (its frame alone: what lies in it is beside it) */
        int top = ax_line_height_of(c) + 2;
        in[0] = (short)(at[0] + 4), in[1] = (short)(at[1] + top), in[2] = (short)(at[2] - 8), in[3] = (short)(at[3] - top - 4);
    }
    for (const AxControl *p = c; p->parent && p->kind != AX_FORM; p = p->parent) {
        const AxControl *q = p->parent;
        int i = q->nkids - 1;
        for (; i >= 0 && q->kids[i] != p; i--) {
            const AxControl *s = q->kids[i];
            short o[4];
            if (AX_NONVISUAL(s->kind) || !ax_effectively_visible(s))
                continue;
            place_of(s, o);
            if (overlap(o, at[0], at[1], at[2], at[3]) &&
                !(o[0] >= in[0] && o[1] >= in[1] && o[0] + o[2] <= in[0] + in[2] && o[1] + o[3] <= in[1] + in[3]))
                return 1;
        }
    }
    return 0;
}

int ax_nat_under(AxControl *p)
{
    int other = 0;
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (AX_NONVISUAL(c->kind))
            continue;
        int kind = kind_alone(c), now = bare(kind) && ax_native_controls(-1) && ax_effectively_visible(c) && under(c, kind);
        if (now != c->nat_under)
            c->nat_under = now, other = 1;
        if (c->nkids && ax_nat_under(c))
            other = 1;
    }
    return other;
}

/* with each painting of its form: SHOWN 1 it shows, 0 it is hidden, -1 its window goes */
void ax_nat_sync(AxControl *c, int shown)
{
    int kind = kind_of(c);
    if (!c->nat && (!kind || shown <= 0))
        return;
    if (!kind || shown < 0 || !ax_native_controls(-1)) {
        ax_nat_drop(c);
        return;
    }
    if (!shown) {
        axn_place(c->nat, 0, 0, 0, 0, 0, 0);
        return;
    }
    short at[4], h = axg_window(c);
    int made = !c->nat;
    if (made && (c->nat = axn_new(c, kind, h)) == NULL)
        return;
    place_of(c, at);
    axn_update(c->nat);
    if (!c->nat)
        return;
    if (kind == AXN_TABS) {                 /* (the tabs alone: the pane is the component's, with what lies on it) */
        struct nat_bar b;
        axg_bar(c, &b);
        if (b.band < at[3])
            at[3] = (short)b.band;
    }
    shows(c, at);
    axn_place(c->nat, h, 1, at[0], at[1], at[2], at[3]);
    if (made && ax_has_keys(c))
        axn_focus(h);
}

/* the form is painted: what is seen through a control is there now */
void ax_nat_painted(AxControl *p, const GRECT *r)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (AX_NONVISUAL(c->kind))
            continue;
        if (c->nat) {
            short at[4];
            place_of(c, at);
            if (overlap(at, r->g_x, r->g_y, r->g_w, r->g_h))
                axn_ground(c->nat, at[0], at[1]);
        }
        if (c->nkids)
            ax_nat_painted(c, r);
    }
}

void ax_nat_push(AxControl *c)
{
    if (c && c->nat)
        axn_update(c->nat);
}

void ax_nat_stale(AxControl *c)
{
    if (c->nat)
        axn_stale(c->nat);
}

void ax_nat_defer(AxControl *c) { axg_later(c, AXG_STALE); }

int ax_nat_hit(AxControl *c, int x, int y, int *part)
{
    *part = AX_NPNONE;
    if (!c->nat)
        return -2;
    axn_update(c->nat);
    return axn_hit(c->nat, x, y, part);
}

int ax_nat_place(AxControl *c, int item, int sub, int part, int *box)
{
    if (!c->nat)
        return -1;
    axn_update(c->nat);
    return axn_place_of(c->nat, item, sub, part, box);
}

int ax_nat_rows(AxControl *c, int rows) { return c->nat ? axn_rows(c->nat) : rows; }
int ax_nat_row_top(AxControl *c) { return c->nat ? axn_row_top(c->nat) : -1; }
int ax_nat_seen_top(AxControl *c, int set) { return c->nat ? axn_seen_top(c->nat, set) : -1; }
int ax_nat_near(AxControl *c, int row, int scan) { return c->nat ? axn_near(c->nat, row, scan) : -2; }

int ax_nat_sideways(AxControl *c, int dx)
{
    if (c->nat)
        axn_sideways(c->nat, dx);
    return c->nat != NULL;
}

void ax_nat_focus(AxControl *form)
{
    if (form && form->f->whandle)
        axn_focus(axw_real(form->f->whandle));
}

int ax_nat_covers(const AxControl *c) { return c->nat && !c->form->f->locked && axn_covers(c->nat); }

int ax_nat_pointed(AxControl *c, int end) { return c->nat && axn_pointed(c->nat, end); }

int ax_nat_scroll(AxControl *c, int lines)
{
    if (!c->nat)
        return 0;
    axn_scroll(c->nat, lines);
    return 1;
}

/* the keys that move the cursor: by the lines as the control shows them */
int ax_nat_nav(AxControl *c, uint16_t key, int ks)
{
    static const struct { unsigned char scan, vk, many; } k[] = {
        { 0x4B, 0x25, 0 }, { 0x73, 0x25, 0 }, { 0x4D, 0x27, 0 }, { 0x74, 0x27, 0 }, { 0x48, 0x26, 1 }, { 0x50, 0x28, 1 },
        { 0x47, 0x24, 0 }, { 0x4F, 0x23, 0 }, { 0x49, 0x21, 1 }, { 0x51, 0x22, 1 } };
    if (!c->nat || (key & 0xFF) >= ' ' || (ks & AX_SSALT))
        return 0;
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); i++)
        if ((key >> 8) == k[i].scan && (!k[i].many || c->kind == AX_MEMO)) {
            axn_update(c->nat);
            return axn_nav(c->nat, k[i].vk, ks);
        }
    return 0;
}

int ax_nat_own_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    static const struct { unsigned char scan, vk; } k[] = { { 0x48, 0x26 }, { 0x50, 0x28 }, { 0x4B, 0x25 }, { 0x4D, 0x27 },
        { 0x73, 0x25 }, { 0x74, 0x27 }, { 0x47, 0x24 }, { 0x77, 0x24 }, { 0x4F, 0x23 }, { 0x75, 0x23 }, { 0x49, 0x21 },
        { 0x84, 0x21 }, { 0x51, 0x22 }, { 0x76, 0x22 }, { 0x3E, 0x73 }, { 0x53, 0x2E } };
    if (!c->nat)
        return 0;
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]) && (ch < ' ' || ch == 0x7F); i++)
        if ((key >> 8) == k[i].scan)
            return axn_key(c->nat, k[i].vk, 0, ks);
    return ch >= ' ' && !(ks & (AX_SSCTRL | AX_SSALT)) ? axn_key(c->nat, 0, ch, ks) : 0;
}

/* ---- what the control asks (a list view's and a tree's: ax_views.c) ---- */

short axg_window(AxControl *c) { return c->form && c->form->f ? axw_real(c->form->f->whandle) : 0; }
int axg_has_keys(AxControl *c) { return ax_has_keys(c); }

static long bgr(uint32_t color)
{
    uint32_t v = ax_rgb(color);
    return (long)((v & 255) << 16 | (v & 0xFF00) | (v >> 16 & 255));
}

void axg_facts(AxControl *c, struct nat_facts *f)
{
    short pts, sty, o;
    memset(f, 0, sizeof(*f));
    f->own = ax_font_spec(c, &f->family, &pts, &sty);
    f->points = pts, f->style = sty;
    uint32_t ink = ax_ctl_ink(c);
    f->ink = ink != AX_CLNONE ? bgr(ink) : -1;
    f->ground = c->own_back && c->back_color != AX_CLNONE ? bgr(c->back_color) : -1;
    f->enabled = ax_effectively_enabled(c);
    f->border = ax_more(c, AM_BORDER) != 0;
    if (kind_of(c) == AXN_LIST || kind_of(c) == AXN_COMBO) {
        struct listdata *d = c->ud;
        f->items = d->it.s, f->nitems = d->it.n;
        f->index = d->index, f->anchor = d->anchor, f->top = d->top;
        f->item_h = ax_item_height(c), f->count = d->dropcount;
        f->multi = !d->multi ? 0 : ax_more(c, AM_EXTSELECT) ? 2 : 1;
        f->columns = c->kind == AX_LISTBOX && ax_more(c, AM_COLUMNS) > 0 ? ax_more(c, AM_COLUMNS) : 0;
        f->fixed = d->style >= AX_CSDROPDOWNLIST;
        f->owner = c->kind == AX_CHECKLISTBOX || d->colors || d->nink || (ax_more(c, AM_OWNERDRAW) && c->ev[EV_DRAWITEM].fn);
    }
    if (kind_of(c) == AXN_TREE || kind_of(c) == AXN_VIEWLIST)
        ax_view_facts(c, f);
    if (c->kind == AX_EDIT || c->kind == AX_MEMO || (kind_of(c) == AXN_COMBO && !f->fixed)) {
        OBJECT *t = ax_edit_object(c, &o);
        f->many = c->kind == AX_MEMO;
        f->text = ax_edit_chars(c);
        if (t)
            edit_x_get_select(t, o, &f->b, &f->e, &f->at);
        f->hint = c->hint_text;
        f->read_only = c->read_only;
        f->align = c->alignment == AX_TACENTER ? 1 : c->alignment == AX_TARIGHTJUSTIFY ? 2 : 0;
        f->bars = f->many ? ax_scroll_bars(c) : 0;
        f->wrap = f->many && c->word_wrap && f->bars != AX_SSHORIZONTAL && f->bars != AX_SSBOTH;
        f->password = f->many ? 0 : c->password_char;
        f->can_undo = ax_can_undo(c);
    }
}

int axg_flags(AxControl *c, int i)
{
    struct listdata *d = c->ud;
    return d->it.fl[i] & 31;                /* (AXI_*: the same numbers) */
}

void axg_row(AxControl *c, int i, struct nat_row *r)
{
    struct listdata *d = c->ud;
    memset(r, 0, sizeof(*r));
    r->text = "", r->ink = r->patch = -1;
    if (i < 0 || i >= d->it.n)
        return;
    r->text = d->it.s[i], r->flags = axg_flags(c, i);
    r->box = c->kind == AX_CHECKLISTBOX;
    r->own = ax_more(c, AM_OWNERDRAW) && c->ev[EV_DRAWITEM].fn;
    int k = d->it.fl[i] >> AXI_INK_SHIFT;
    if (k && k <= d->nink)
        r->ink = bgr(d->ink[k - 1]);
    if (d->colors && d->it.obj[i])
        r->patch = bgr((uint32_t)(uintptr_t)d->it.obj[i] & 0xFFFFFF);
}

uint32_t *axg_row_image(AxControl *c, int i, int x, int y, int w, int h, int state, int *pw, int *ph)
{
    return ax_list_row_image(c, i, x, y, w, h, state, pw, ph);
}

/* ---- a button ---- */

AxControl *ax_nat_held;                     /* the one the mouse holds down (ax_form.c) */

void axg_button(AxControl *c, struct nat_button *b)
{
    AxControl *a = c->form->f ? c->form->f->active : NULL;
    memset(b, 0, sizeof(*b));
    b->text = c->caption ? c->caption : "";
    b->image = b->at = -1;
    if (c->kind == AX_PANEL) {
        ax_link_facts(c, &b->fit, &b->at);
        return;
    }
    b->pressed = c == ax_nat_held;
    if (c->kind == AX_BITBTN)
        ax_bitbtn_plain(c, &b->pressed);
    b->checked = c->checked == AX_CBGRAYED ? 2 : c->checked == AX_CBCHECKED;
    b->wrap = c->word_wrap, b->left_text = (c->kind == AX_CHECKBOX || c->kind == AX_RADIOBUTTON) && c->alignment == AX_TALEFTJUSTIFY;
    if (c->kind != AX_BUTTON && c->kind != AX_BITBTN)
        return;
    if (c->form->f && c->form->f->keys_off)
        a = NULL;
    b->dflt = a == c || (c->is_default && !(a && (a->kind == AX_BUTTON || a->kind == AX_BITBTN)));
    b->image = c->kind == AX_BUTTON && c->images ? c->image_index : -1;
}

/* ---- a bar's numbers, its items ---- */

void axg_bar(AxControl *c, struct nat_bar *b)
{
    const char *family;
    short pts, sty;
    memset(b, 0, sizeof(*b));
    b->w = c->width, b->h = c->height;
    if (ax_font_spec(c, &family, &pts, &sty)) {
        b->font = pts * 64 + sty + 1;
        for (; family && *family; family++)
            b->font = b->font * 31 + *family;
    }
    switch (c->kind) {
    case AX_TABCONTROL: case AX_PAGECONTROL: ax_tabs_facts(c, b); break;
    case AX_TOOLBAR: ax_tools_facts(c, b); break;
    case AX_SCROLLBAR: ax_slider_facts(c, b); break;
    default: ax_bars_facts(c, b); break;
    }
}

void axg_item(AxControl *c, int i, struct nat_item *t)
{
    memset(t, 0, sizeof(*t));
    t->text = "", t->image = -1, t->enabled = 1;
    if (c->kind == AX_TOOLBAR)
        ax_tool_item(c, i, t);
    else if (c->kind == AX_STATUSBAR)
        ax_panel_item(c, i, t);
    else
        ax_tab_item(c, i, t);
}

/* ---- a list's rows: chosen by the user in the control ---- */

void axg_top(AxControl *c, int top)
{
    if (c->kind == AX_TREEVIEW)
        ax_tree_top(c, top);
    else
        ((struct listdata *)c->ud)->top = top;
}

int ax_nat_top(AxControl *c)
{
    struct listdata *d = c->ud;
    if (c->nat && kind_of(c) == AXN_LIST)
        axn_list(c->nat, &d->top, NULL, NULL, 0);
    return d->top;
}

/* the rows chosen, as the control has them: 1 others than before */
int ax_nat_take(AxControl *c)
{
    struct listdata *d = c->ud;
    int at = -1, changed = 0;
    if (!c->nat || !d->it.n)
        return 0;
    if (!d->multi) {
        axn_list(c->nat, &d->top, &at, NULL, 0);
        return at >= 0 && at < d->it.n && at != d->index && ax_list_choose(c, d, at, 0, 0);
    }
    unsigned char *fl = calloc(1, (size_t)d->it.n);
    axn_list(c->nat, &d->top, &at, fl, d->it.n);
    for (int i = 0; i < d->it.n; i++)
        if (!fl[i] != !(d->it.fl[i] & AXI_SELECTED))
            d->it.fl[i] ^= AXI_SELECTED, changed = 1;
    free(fl);
    if (at >= 0 && at < d->it.n)
        changed |= at != d->index, d->index = d->anchor = at;
    return changed;
}

int ax_nat_drop_list(AxControl *c, int on)
{
    if (!c->nat)
        return 0;
    axn_update(c->nat);
    axn_drop(c->nat, on);
    return 1;
}

int ax_nat_dropped(const AxControl *c) { return c->nat && kind_of(c) == AXN_COMBO && axn_dropped(c->nat); }

/* a key while a combo box's list is dropped: the list's */
int ax_nat_drop_key(AxControl *c, uint16_t key)
{
    static const struct { unsigned char scan, vk; } k[] = { { 0x48, 0x26 }, { 0x50, 0x28 }, { 0x47, 0x24 }, { 0x4F, 0x23 },
        { 0x49, 0x21 }, { 0x51, 0x22 }, { 0x1C, 0x0D }, { 0x72, 0x0D }, { 0x01, 0x1B }, { 0x3E, 0x73 } };
    if (!ax_nat_dropped(c))
        return 0;
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); i++)
        if ((key >> 8) == k[i].scan)
            return axn_nav(c->nat, k[i].vk, 0);
    return 0;
}

/* ---- what it tells ---- */

void axg_select(AxControl *c, long anchor, long cursor)
{
    short o;
    OBJECT *t = ax_edit_object(c, &o);
    if (t)
        edit_x_select(t, o, anchor, cursor);
}

void axg_later(AxControl *c, int what)
{
    int was = c->nat_news;
    c->nat_news |= what;
    if (!was)
        axn_post(axg_window(c));
}

void axg_changed(AxControl *c, const char *text, long anchor, long cursor)
{
    short o;
    OBJECT *t = ax_edit_object(c, &o);
    if (!t)
        return;
    if (!(c->nat_news & AXG_CHANGED))
        ax_undo_before(c);
    edit_x_set_text(t, o, text);
    edit_x_select(t, o, anchor, cursor);
    axg_later(c, AXG_CHANGED);
}

int axg_has_menu(AxControl *c)
{
    for (; c; c = c->parent)
        if (c->popup || c->ev[EV_CONTEXT].fn)
            return 1;
    return 0;
}

static AxControl *news_of(AxControl *p, int *what)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i], *k;
        if (c->nat_news) {
            *what = c->nat_news, c->nat_news = 0;
            return c;
        }
        if (c->nkids && (k = news_of(c, what)) != NULL)
            return k;
    }
    return NULL;
}

/* the program's loop has them: one component after the other (a handler may free any) */
void ax_nat_msg(void)
{
    for (int i = 0; i < ax_nforms; i++) {
        int what = 0;
        AxControl *c = news_of(ax_forms[i], &what);
        if (!c)
            continue;
        i = -1;
        if (what & AXG_STALE)
            ax_nat_sync(c, ax_effectively_visible(c) && ax_scroll_shows(c));
        if (what & AXG_STEP) {
            for (int k = c->nat ? axn_steps(c->nat) : 0; k && ax_alive(c); k -= k > 0 ? 1 : -1)
                ax_updown_step(c, k > 0 ? 1 : -1);
        } else if (what & AXG_MOVED) {
            ax_range_moved(c);
            if ((what & AXG_TRACKED) && ax_alive(c))
                ax_fire(c, EV_SCROLL);      /* (A13: as its thumb is dragged) */
        } else if (what & AXG_CLICKED) {
            if (ax_effectively_enabled(c))
                ax_do_click(c);
        } else if (what & AXG_EDITEND) {
            ax_item_edit_end(c, 1);
        } else if (what & AXG_CHANGED)
            ax_edit_done(c);
        else if (what & AXG_FOCUS) {
            if (ax_can_focus(c) && axg_window(c))
                ax_focus_to(c->form, c, 0);
        } else if (what & AXG_DATE) {
            if (what & AXG_LIST)            /* (a day chosen with the mouse: OnClick after OnChange) */
                axg_later(c, AXG_LIST);
            ax_fire(c, EV_CHANGE);
        } else if (what & AXG_DATEDROP) {
            ax_fire(c, EV_DROPDOWN);
        } else if (what & AXG_LIST) {
            if (c->kind == AX_MONTHCALENDAR || ax_nat_take(c))
                ax_fire(c, EV_CLICK);
        } else if (what & (AXG_PICK | AXG_CLOSEUP)) {
            int row = what & AXG_PICK ? axn_picked(c->nat) : -1;
            if (c->kind == AX_DATETIMEPICKER)
                ax_fire(c, EV_CLOSEUP);
            else if (what & AXG_CLOSEUP)         /* (told after the choice: the next round) */
                axg_later(c, AXG_CLOSED);
            if (row >= 0 && row < ((struct listdata *)c->ud)->it.n)
                ax_combo_pick(c, row);
        } else if (what & AXG_CLOSED) {
            ax_nat_push(c);
            ax_fire(c, EV_CLOSEUP);
        } else if (what & (AXG_COLCLICK | AXG_COLSIZED)) {
            ax_fire(c, what & AXG_COLCLICK ? EV_COLUMNCLICK : EV_SECTIONRESIZE);
        } else if (what & AXG_UNDO)
            ax_undo(c);
        else if (what & AXG_CUT)
            ax_cut_to_clipboard(c);
        else if (what & AXG_PASTE)
            ax_paste_from_clipboard(c);
        else if ((what & AXG_CLEAR) && !c->read_only)
            ax_type_text(c, "");
    }
}
#endif
