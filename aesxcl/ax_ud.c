/* AESXCL: the self-drawn components' plumbing -- a G_USERDEF object whose drawing is its class's -- the scroll
 * bar every scrolling component has (and TScrollBar, one alone), and lists of strings (Items, Lines).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#ifdef _WIN32
#include "ax_nat.h"
#endif

const struct ax_class *ax_class_of(AxKind kind)
{
    switch (kind) {
    case AX_LISTBOX:
    case AX_CHECKLISTBOX:
        return &ax_listbox_class;
    case AX_COMBOBOX:
        return &ax_combobox_class;
    case AX_MEMO:
        return &ax_memo_class;
    case AX_SCROLLBAR:
        return &ax_scrollbar_class;
    case AX_TRACKBAR:
        return &ax_trackbar_class;
    case AX_PROGRESSBAR:
        return &ax_progress_class;
    case AX_UPDOWN:
        return &ax_updown_class;
    case AX_TABCONTROL:
    case AX_PAGECONTROL:
        return &ax_tabs_class;
    case AX_STATUSBAR:
        return &ax_statusbar_class;
    case AX_SPLITTER:
        return &ax_splitter_class;
    case AX_BEVEL:
        return &ax_bevel_class;
    case AX_PAINTBOX:
        return &ax_paintbox_class;
    case AX_HEADERCONTROL:
        return &ax_header_class;
    case AX_LISTVIEW:
        return &ax_listview_class;
    case AX_TREEVIEW:
        return &ax_treeview_class;
    case AX_STRINGGRID:
    case AX_DRAWGRID:
        return &ax_grid_class;
    case AX_MONTHCALENDAR:
        return &ax_calendar_class;
    case AX_DATETIMEPICKER:
        return &ax_picker_class;
    case AX_COLORBOX:
        return &ax_combobox_class;
    case AX_TOOLBAR:
        return &ax_toolbar_class;
    case AX_TOOLBUTTON:
        return &ax_toolbutton_class;
    case AX_SPEEDBUTTON:
        return &ax_speed_class;
    case AX_BITBTN:
        return &ax_bitbtn_class;
    case AX_IMAGE:
        return &ax_image_class;
    case AX_SHAPE:
        return &ax_shape_class;
    default:
        if (kind >= AX_EXTRA_FIRST && kind < AX_EXTRA_FIRST + AX_EXTRA_COUNT)
            return ax_extra_class[kind - AX_EXTRA_FIRST];
        return NULL;
    }
}

const struct ax_class *ax_extra_class[AX_EXTRA_COUNT];
const struct ax_edit_ops *ax_extra_edit;
void (*ax_native_msg)(short *m);
void (*ax_theme_hook)(void);
void (*ax_form_open_hook)(AxControl *form);

/* the AES's call: the object drawn by its class */
short ax_ud_draw(PARMBLK *pb)
{
    AxControl *c = (AxControl *)(intptr_t)pb->pb_parm;
    if (c && c->cls && c->cls->draw) {     /* within its own box, as a VCL control is */
        ax_clip_push(pb->pb_x, pb->pb_y, pb->pb_w, pb->pb_h);
        c->cls->draw(c, pb->pb_x, pb->pb_y, pb->pb_w, pb->pb_h);
        ax_clip_pop();
    } else if (c && c->kind == AX_FORM) {
        ax_surface_draw(c, pb->pb_x, pb->pb_y, pb->pb_w, pb->pb_h);
    } else if (c && !ax_nat_blank(c) && ax_more_drawn(c)) {
        ax_clip_push(pb->pb_x, pb->pb_y, pb->pb_w, pb->pb_h);
        ax_more_draw(c, pb->pb_x, pb->pb_y, pb->pb_w, pb->pb_h);
        ax_clip_pop();
    }
    return 0;
}

/* ---- the scroll bar ------------------------------------------------------------------------------------ */

int ax_sb_posmax(const struct ax_sb *s)
{
    int m = s->page > 0 ? s->max - s->page + 1 : s->max;
    return m < s->min ? s->min : m;
}

void ax_sb_set(struct ax_sb *s, int min, int max, int page, int pos)
{
    s->min = min, s->max = max < min ? min : max, s->page = page < 0 ? 0 : page;
    int pm = ax_sb_posmax(s);
    s->pos = pos < min ? min : pos > pm ? pm : pos;
    if (s->small <= 0)
        s->small = 1;
}

/* its geometry: the arrows' length, the track, the thumb */
static void geometry(const struct ax_sb *s, int *len, int *arrow, int *t0, int *tl, int *th0, int *thl)
{
    int L = s->vert ? s->h : s->w, B = s->vert ? s->w : s->h;
    if (s->arrow)
        B = s->arrow;
    int a = B < L / 2 ? B : L / 2;
    int track = L - 2 * a, span = s->max - s->min + 1, pm = ax_sb_posmax(s);
    int thumb = s->page > 0 && span > 0 ? track * s->page / span
              : s->thumb > 0 ? (int)((long long)track * s->thumb / ((long long)span - 1 + s->thumb)) : B;
    if (thumb < 8)
        thumb = 8;
    if (thumb > track)
        thumb = track;
    int at = pm > s->min ? (track - thumb) * (s->pos - s->min) / (pm - s->min) : 0;
    *len = L, *arrow = a, *t0 = a, *tl = track, *th0 = a + at, *thl = thumb;
}

void ax_sb_draw(struct ax_sb *s, short ox, short oy)
{
    int L, a, t0, tl, h0, hl;
    geometry(s, &L, &a, &t0, &tl, &h0, &hl);
    short x = (short)(ox + s->x), y = (short)(oy + s->y);
    int dis = s->disabled || ax_sb_posmax(s) <= s->min ? AXS_DISABLED : 0;
    int v = s->vert ? AXS_VERT : 0, over = s->hover ? AXS_HOVER : 0;
#define ST(part) (dis | over | (s->pressed == (part) ? AXS_PRESSED : s->hot == (part) ? AXS_HOT : 0))
    if (s->vert) {
        ax_part(AXP_SCROLL_TRACK, v | dis, x, (short)(y + t0), s->w, (short)tl);
        ax_part(AXP_SCROLL_ARROW, AXS_UP | ST(SBH_DEC), x, y, s->w, (short)a);
        ax_part(AXP_SCROLL_ARROW, AXS_DOWN | ST(SBH_INC), x, (short)(y + L - a), s->w, (short)a);
        if (!dis)
            ax_part(AXP_SCROLL_THUMB, v | ST(SBH_THUMB), x, (short)(y + h0), s->w, (short)hl);
    } else {
        ax_part(AXP_SCROLL_TRACK, dis, (short)(x + t0), y, (short)tl, s->h);
        ax_part(AXP_SCROLL_ARROW, AXS_LEFT | ST(SBH_DEC), x, y, (short)a, s->h);
        ax_part(AXP_SCROLL_ARROW, AXS_RIGHT | ST(SBH_INC), (short)(x + L - a), y, (short)a, s->h);
        if (!dis)
            ax_part(AXP_SCROLL_THUMB, ST(SBH_THUMB), (short)(x + h0), y, (short)hl, s->h);
    }
#undef ST
}

int ax_sb_hit(const struct ax_sb *s, int x, int y)
{
    if (x < s->x || y < s->y || x >= s->x + s->w || y >= s->y + s->h)
        return SBH_NONE;
    int L, a, t0, tl, h0, hl;
    geometry(s, &L, &a, &t0, &tl, &h0, &hl);
    int p = s->vert ? y - s->y : x - s->x;
    if (p < a)
        return SBH_DEC;
    if (p >= L - a)
        return SBH_INC;
    if (p < h0)
        return SBH_PAGEDEC;
    if (p >= h0 + hl)
        return SBH_PAGEINC;
    return SBH_THUMB;
}

int ax_sb_step(struct ax_sb *s, int part)
{
    int was = s->pos, pm = ax_sb_posmax(s);
    int large = s->large > 0 ? s->large : s->page > 0 ? s->page : 10;
    switch (part) {
    case SBH_DEC: s->pos -= s->small > 0 ? s->small : 1; break;
    case SBH_INC: s->pos += s->small > 0 ? s->small : 1; break;
    case SBH_PAGEDEC: s->pos -= large; break;
    case SBH_PAGEINC: s->pos += large; break;
    }
    if (s->pos < s->min)
        s->pos = s->min;
    if (s->pos > pm)
        s->pos = pm;
    return s->pos != was;
}

/* the mouse on it: pressed on a part, held (moved, or the time passing: arrows and the track repeat), let go */
int ax_sb_mouse(struct ax_sb *s, int ev, int x, int y)
{
    static long long next;
    int was = s->pos;
    if (s->disabled)
        return 0;
    if (ev == AXM_DOWN) {
        s->pressed = ax_sb_hit(s, x, y);
        if (s->pressed == SBH_THUMB) {
            s->grab = s->vert ? y : x;
            s->grab_pos = s->pos;
        } else {
            ax_sb_step(s, s->pressed);
            next = ax_now_ms() + 400;       /* the first repeat after a pause, as Windows's */
        }
        return s->pos != was;
    }
    if (ev == AXM_UP) {
        s->pressed = SBH_NONE;
        return 0;
    }
    if (s->pressed == SBH_THUMB) {
        int L, a, t0, tl, h0, hl;
        geometry(s, &L, &a, &t0, &tl, &h0, &hl);
        int room = tl - hl, pm = ax_sb_posmax(s), d = (s->vert ? y : x) - s->grab;
        if (room > 0)
            s->pos = s->grab_pos + (int)((long long)d * (pm - s->min) / room);
        if (s->pos < s->min)
            s->pos = s->min;
        if (s->pos > pm)
            s->pos = pm;
    } else if (s->pressed != SBH_NONE && ax_now_ms() >= next && ax_sb_hit(s, x, y) == s->pressed) {
        ax_sb_step(s, s->pressed);
        next = ax_now_ms() + 50;
    }
    return s->pos != was;
}

/* ---- TScrollBar ------------------------------------------------------------------------------------------ */

static void sb_init(AxControl *c)
{
    struct ax_sb *s = calloc(1, sizeof(*s));
    s->max = 100, s->small = 1, s->large = 1, s->ask_max = 100;
    c->ud = s;
    c->tab_stop = 1;
    c->width = 121, c->height = ax_sb_size();
}

static void sb_fini(AxControl *c)
{
    free(c->ud);
}

static void sb_place(AxControl *c)
{
    struct ax_sb *s = c->ud;
    s->x = 0, s->y = 0, s->w = (short)c->width, s->h = (short)c->height;
    s->disabled = !ax_effectively_enabled(c);
    s->hover = ax_is_hot(c);
    s->arrow = c->nat ? 17 : 0;             /* (SM_CXHSCROLL) */
}

static void sb_draw(AxControl *c, short x, short y, short w, short h)
{
    (void)w, (void)h;
    sb_place(c);
    ax_sb_draw(c->ud, x, y);
    if (ax_has_keys(c)) {          /* focused: a thin frame, as Windows's thumb blinks */
        struct ax_sb *s = c->ud;
        (void)s;
        ax_focus_rect(x, y, (short)c->width, (short)c->height);
    }
}

static void sb_moved(AxControl *c)
{
    ax_invalidate(c);
    if (!((struct ax_sb *)c->ud)->vb)
        ax_fire(c, EV_SCROLL);
    ax_fire(c, EV_CHANGE);
}

static void sb_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    sb_place(c);
    struct ax_sb *s = c->ud;
    int pressed = s->pressed;
    if (ev == AXM_DOWN)
        s->taken = s->pos;
    int moved = ax_sb_mouse(s, ev, x, y);
    if (moved && s->vb && s->pressed == SBH_THUMB) {    /* (VB6's: Scroll as it is dragged, Change after) */
        ax_invalidate(c);
        ax_fire(c, EV_SCROLL);
    } else if (moved)
        sb_moved(c);
    else if (pressed != s->pressed)
        ax_invalidate(c);
    if (ev == AXM_UP && s->vb && pressed == SBH_THUMB && s->pos != s->taken)
        ax_fire(c, EV_CHANGE);
}

static int sb_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)ks, (void)ch;
    struct ax_sb *s = c->ud;
    int scan = key >> 8, part = -1;
    if (scan == (s->vert ? 0x48 : 0x4B))
        part = SBH_DEC;
    else if (scan == (s->vert ? 0x50 : 0x4D))
        part = SBH_INC;
    else if (scan == 0x49)
        part = SBH_PAGEDEC;
    else if (scan == 0x51)
        part = SBH_PAGEINC;
    else if (scan == 0x47 || scan == 0x4F) {
        int was = s->pos;
        s->pos = scan == 0x47 ? s->min : ax_sb_posmax(s);   /* (Home, End: its first end, its last) */
        if (s->pos != was)
            sb_moved(c);
        return 1;
    }
    if (part < 0)
        return 0;
    if (ax_sb_step(s, part))
        sb_moved(c);
    return 1;
}

static void sb_wheel(AxControl *c, int lines, int ks)
{
    (void)ks;
    struct ax_sb *s = c->ud;
    int was = s->pos;
    ax_sb_set(s, s->min, s->max, s->page, s->pos + lines * (s->small > 0 ? s->small : 1));
    if (s->pos != was)
        sb_moved(c);
}

#ifdef _WIN32
void ax_slider_facts(AxControl *c, struct nat_bar *b)
{
    struct ax_sb *s = c->ud;
    int pm = ax_sb_posmax(s);
    b->lo = s->min, b->hi = s->max, b->page = s->page, b->pos = s->pos, b->vert = s->vert;
    if (s->page <= 0 && s->thumb > 0)       /* (the thumb's length as of a page; Max is reached all the same) */
        b->page = s->thumb, b->hi = pm + s->thumb - 1;
}
#endif

const struct ax_class ax_scrollbar_class = { sb_init, sb_fini, sb_draw, sb_mouse, sb_key, sb_wheel, NULL, 1 };

static struct ax_sb *sb_of(const AxControl *c)
{
    return c && c->kind == AX_SCROLLBAR ? c->ud : NULL;
}

void ax_set_sb_kind(AxControl *c, int kind)
{
    struct ax_sb *s = sb_of(c);
    if (!s || s->vert == (kind == AX_SBVERTICAL))
        return;
    s->vert = kind == AX_SBVERTICAL;
    int w = c->width;                       /* the VCL's: Kind turns it */
    c->width = c->height, c->height = w;
    ax_changed(c);
}

/* its numbers as they were set: Min above Max turns VB6's round (inside, min is the lower one always) */
static void sb_ask(AxControl *c, struct ax_sb *s, int min, int max, int pos)
{
    s->ask_min = min, s->ask_max = max, s->ask_pos = pos;
    s->rev = s->vb && min > max;
    if (s->rev)
        ax_sb_set(s, max, min, s->page, min + max - pos);
    else
        ax_sb_set(s, min, max, s->page, pos);
    ax_invalidate(c);
    ax_wbar_sync(c);
}

static int sb_pos(const struct ax_sb *s)
{
    return s->rev ? s->min + s->max - s->pos : s->pos;
}

void ax_set_sb_vb(AxControl *c, int on)
{
    struct ax_sb *s = sb_of(c);
    if (!s || s->vb == !!on)
        return;
    s->vb = !!on, s->thumb = on ? s->large : 0;
    sb_ask(c, s, s->ask_min, s->ask_max, s->ask_pos);
}

/* (a track bar's, a progress bar's and an up-down's numbers: ax_bars.c's struct ax_range) */
static void range_set(AxControl *c, int min, int max, int pos)
{
    struct ax_range *r = ax_range_of(c);
    r->min = min, r->max = max < min ? min : max;
    int was = r->pos;
    r->pos = pos < r->min ? r->min : pos > r->max ? r->max : pos;
    if (r->pos != was)
        ax_range_moved(c);
    else
        ax_invalidate(c);
}

void ax_set_min(AxControl *c, int v)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    if (s) sb_ask(c, s, v, s->vb ? s->ask_max : s->max, sb_pos(s));
    else if (r) range_set(c, v, r->max, r->pos);
}

void ax_set_max(AxControl *c, int v)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    if (s) sb_ask(c, s, s->vb ? s->ask_min : s->min, v, sb_pos(s));
    else if (r) range_set(c, r->min, v, r->pos);
}

int ax_track_page(const AxControl *c)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    return s ? s->page : r ? r->page : 0;
}

void ax_set_page_size(AxControl *c, int v)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    if (s) { ax_sb_set(s, s->min, s->max, v, s->pos); ax_invalidate(c); ax_wbar_sync(c); }
    else if (r) r->page = v;
}

void ax_set_small_change(AxControl *c, int v)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    if (s) s->small = v;
    else if (r && c->kind == AX_TRACKBAR) r->line = v;
}

void ax_set_large_change(AxControl *c, int v)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    if (s) {
        s->large = v;
        if (s->vb)
            s->thumb = v, ax_invalidate(c);
    } else if (r && c->kind == AX_TRACKBAR)
        r->page = v;
}

int ax_small_change(const AxControl *c)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    return s ? s->small : r ? r->line : 0;
}

int ax_large_change(const AxControl *c)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    return s ? s->large : r ? r->page : 0;
}

int ax_min(const AxControl *c)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    return s ? (s->rev ? s->max : s->min) : r ? r->min : 0;
}

int ax_max(const AxControl *c)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    return s ? (s->rev ? s->min : s->max) : r ? r->max : 0;
}

int ax_position(const AxControl *c)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    if (c && c->kind == AX_UPDOWN && r)
        return ax_updown_pos((AxControl *)c);
    return s ? sb_pos(s) : r ? r->pos : 0;
}

void ax_set_position(AxControl *c, int v)
{
    struct ax_sb *s = sb_of(c);
    struct ax_range *r = ax_range_of(c);
    if (r) {
        range_set(c, r->min, r->max, v);
        return;
    }
    if (!s)
        return;
    int was = s->pos;
    s->ask_pos = v;
    ax_sb_set(s, s->min, s->max, s->page, s->rev ? s->min + s->max - v : v);
    if (s->pos != was) {
        ax_invalidate(c);
        ax_wbar_sync(c);
        ax_fire(c, EV_CHANGE);
    }
}

/* ---- lists of strings -------------------------------------------------------------------------------------- */

void ax_strings_clear(struct ax_strings *l)
{
    for (int i = 0; i < l->n; i++) {
        free(l->s[i]);
        if (l->obj && l->obj[i] && l->free_obj)
            l->free_obj(l->obj[i]);
    }
    free(l->data);
    l->data = NULL;
    l->n = 0;
}

int ax_strings_insert(struct ax_strings *l, int i, const char *s)
{
    if (l->n == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 16;
        l->s = realloc(l->s, (size_t)l->cap * sizeof(*l->s));
        l->fl = realloc(l->fl, (size_t)l->cap * sizeof(*l->fl));
        l->obj = realloc(l->obj, (size_t)l->cap * sizeof(*l->obj));
        if (l->data)
            l->data = realloc(l->data, (size_t)l->cap * sizeof(*l->data));
    }
    if (i < 0 || i > l->n)
        i = l->n;
    memmove(&l->s[i + 1], &l->s[i], (size_t)(l->n - i) * sizeof(*l->s));
    memmove(&l->fl[i + 1], &l->fl[i], (size_t)(l->n - i) * sizeof(*l->fl));
    memmove(&l->obj[i + 1], &l->obj[i], (size_t)(l->n - i) * sizeof(*l->obj));
    if (l->data) {
        memmove(&l->data[i + 1], &l->data[i], (size_t)(l->n - i) * sizeof(*l->data));
        l->data[i] = 0;
    }
    l->s[i] = ax_strdup(s);
    l->fl[i] = 0;
    l->obj[i] = NULL;
    l->n++;
    return i;
}

void ax_strings_delete(struct ax_strings *l, int i)
{
    if (i < 0 || i >= l->n)
        return;
    free(l->s[i]);
    if (l->obj[i] && l->free_obj)
        l->free_obj(l->obj[i]);
    memmove(&l->s[i], &l->s[i + 1], (size_t)(l->n - i - 1) * sizeof(*l->s));
    memmove(&l->fl[i], &l->fl[i + 1], (size_t)(l->n - i - 1) * sizeof(*l->fl));
    memmove(&l->obj[i], &l->obj[i + 1], (size_t)(l->n - i - 1) * sizeof(*l->obj));
    if (l->data)
        memmove(&l->data[i], &l->data[i + 1], (size_t)(l->n - i - 1) * sizeof(*l->data));
    l->n--;
}

void ax_strings_set_text(struct ax_strings *l, const char *text)
{
    ax_strings_clear(l);
    if (!text || !*text)
        return;
    const char *p = text;
    for (;;) {
        const char *e = p;
        while (*e && *e != '\n' && *e != '\r')
            e++;
        char *one = malloc((size_t)(e - p + 1));
        memcpy(one, p, (size_t)(e - p));
        one[e - p] = 0;
        ax_strings_insert(l, l->n, one);
        free(one);
        if (!*e)
            break;
        p = e + (e[0] == '\r' && e[1] == '\n' ? 2 : 1);
        if (!*p)
            break;
    }
}
