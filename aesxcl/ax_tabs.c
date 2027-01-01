/* AESXCL (A3b): TTabControl and TPageControl -- self-drawn tabs over a pane.  A tab control's tabs are its
 * items (ax_items_*) and its children lie on its pane; a page control's children are TTabSheets (G_IBOX objects,
 * transparent over the pane), the active one alone shown, the others hidden as the VCL hides them.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "look.h"
#ifdef _WIN32
#include "ax_nat.h"
#endif

struct tabsdata {
    struct ax_strings tabs;                 /* a tab control's */
    int index;
    int first;                              /* the first one seen, of a row too long */
};

int ax_tab_height(void)
{
    return ax_line_height() + 8;
}

static int pages(const AxControl *c)
{
    return c->kind == AX_PAGECONTROL;
}

static int count(const AxControl *c)
{
    if (!pages(c))
        return ((struct tabsdata *)c->ud)->tabs.n;
    int n = 0;
    for (int i = 0; i < c->nkids; i++)
        n += c->kids[i]->kind == AX_TABSHEET;
    return n;
}

static AxControl *sheet(const AxControl *c, int i)
{
    for (int k = 0, n = 0; k < c->nkids; k++)
        if (c->kids[k]->kind == AX_TABSHEET && n++ == i)
            return c->kids[k];
    return NULL;
}

static const char *label(const AxControl *c, int i)
{
    if (!pages(c)) {
        struct tabsdata *d = c->ud;
        return i >= 0 && i < d->tabs.n ? d->tabs.s[i] : "";
    }
    AxControl *s = sheet(c, i);
    return s ? s->shown : "";
}

static void tabs_init(AxControl *c)
{
    struct tabsdata *d = calloc(1, sizeof(*d));
    c->ud = d;
    c->tab_stop = 1;
    c->width = 289, c->height = 193;
}

static void tabs_fini(AxControl *c)
{
    struct tabsdata *d = c->ud;
    ax_strings_clear(&d->tabs);
    free(d->tabs.s), free(d->tabs.fl), free(d->tabs.obj);
    free(d);
}

struct ax_strings *ax_tabs_items(const AxControl *c)
{
    return c && c->kind == AX_TABCONTROL ? &((struct tabsdata *)c->ud)->tabs : NULL;
}

/* a tab: its place, control-relative; w 0: not seen (TabVisible False, or scrolled out) */
struct tabrect {
    int x, y, w, h;
};

static int hidden(const AxControl *c, int i)
{
    return pages(c) && ax_more(sheet(c, i), AM_TABHIDDEN);
}

/* a tab's picture in the control's Images: a page's ImageIndex, a tab control's tab's own number */
static int picture(const AxControl *c, int i)
{
    const AxControl *s = pages(c) ? sheet(c, i) : NULL;
    return !c->images ? -1 : s ? s->image_index : i;
}

static int tab_high(const AxControl *c)
{
    int h = ax_more(c, AM_TABHEIGHT), iw, ih;
    if (h <= 0) {
        h = ax_tab_height();
        if (c->images) {
            ax_images_size(c->images, &iw, &ih);
            if (h < ih + 8)
                h = ih + 8;
        }
    }
    return h;
}

static int tab_wide(const AxControl *c, int i)
{
    int w = ax_more(c, AM_TABWIDTH), iw, ih;
    if (hidden(c, i))
        return 0;
    if (w <= 0) {
        w = ax_text_width(label(c, i)) + 16;
        if (picture(c, i) >= 0) {
            ax_images_size(c->images, &iw, &ih);
            w += iw + 4;
        }
        if (w < 40)
            w = 40;
    }
    return w;
}

/* TabPosition's: the tabs at the left and right are one under the other, their words level */
static int upright(const AxControl *c) { return ax_more(c, AM_TABPOS) >= 2; }

#define ARROWS  34                          /* the two arrows of tabs too many for one row */

/* every tab's place in r (count of them; NULL: only how thick their band is); *over: they do not fit, the arrows */
static int tabs_place(const AxControl *c, struct tabrect *r, int *over)
{
    const struct tabsdata *d = c->ud;
    int n = count(c), th = tab_high(c), pos = ax_more(c, AM_TABPOS), rows = 1, at = 2, all = 0, skip = 0, mine = 0, wide = 40;
    if (over)
        *over = 0;
    for (int i = 0; i < n; i++) {
        int w = tab_wide(c, i);
        all += w;
        if (i < d->first)
            skip += w;
        if (w > wide)
            wide = w;
    }
    if (upright(c)) {
        for (int i = 0, y = 2; r && i < n; i++) {
            r[i] = (struct tabrect){ pos == 2 ? 0 : c->width - wide, y, tab_wide(c, i) ? wide : 0, th };
            y += r[i].w ? th : 0;
        }
        return wide;
    }
    int lines = ax_more(c, AM_MULTILINE), too = !lines && all > c->width - 4;
    if (over)
        *over = too;
    if (too)
        at -= skip;
    for (int i = 0; i < n; i++) {
        int w = tab_wide(c, i);
        if (lines && at > 2 && w && at + w > c->width - 2)
            rows++, at = 2;
        if (r)
            r[i] = (struct tabrect){ at, rows - 1, too && (i < d->first || at >= c->width - ARROWS) ? 0 : w, th };
        if (i == d->index)
            mine = rows - 1;
        at += w;
    }
    for (int i = 0; r && i < n; i++)        /* the chosen tab's row is the one at the pane */
        r[i].y = pos ? c->height - rows * th + (r[i].y - mine + rows) % rows * th : (r[i].y + rows - 1 - mine) % rows * th;
    return rows * th;
}

/* the pane's insides from the control's edges */
void ax_tabs_edges(const AxControl *c, int *l, int *t, int *r, int *b)
{
    int band = tabs_place(c, NULL, NULL), pos = ax_more(c, AM_TABPOS), *side[4] = { t, b, l, r };
    *l = *r = *b = *t = 3;
    *side[pos & 3] = band + 2;
}

static void tab_draw(AxControl *c, int i, const struct tabrect *r, short x, short y, int dis)
{
    struct tabsdata *d = c->ud;
    int sel = i == d->index, pos = ax_more(c, AM_TABPOS), style = ax_more(c, AM_TABSTYLE), out = sel ? 2 : 0;
    short ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    int bx = x + r->x, by = y + r->y, bw = r->w, bh = r->h;
    if (style) {                            /* buttons, flat ones */
        if (style == 1 || sel)
            ax_part(style == 1 ? AXP_PUSHBUTTON : AXP_TOOL_BUTTON, (sel ? AXS_PRESSED : 0) | (dis ? AXS_DISABLED : 0), (short)bx,
                    (short)by, (short)(bw - 2), (short)(bh - 2));
        bw -= 2, bh -= 2;
    } else if (pos == 0) {
        by += 2 - out, bh -= 2 - out;
        ax_part(AXP_TAB, (sel ? AXS_SELECTED : 0) | (dis ? AXS_DISABLED : 0), (short)(bx - out), (short)by, (short)(bw + 2 * out),
                (short)(bh + (sel ? 1 : 0)));
    } else {                                /* no look has these: a frame open to the pane */
        short line = ax_pen(TC_SCROLL_LINE), face = ax_pen(sel ? TC_WINDOW : TC_PAPER);
        if (pos == 1)
            by -= sel, bh -= 2 - out - sel;
        else if (pos == 2)
            bx += 2 - out, bw -= 2 - out - sel;
        else
            bx -= sel, bw -= 2 - out - sel;
        ax_fill((short)bx, (short)by, (short)bw, (short)bh, face);
        ax_frame((short)bx, (short)by, (short)bw, (short)bh, line);
        if (sel && pos == 1)
            ax_fill((short)(bx + 1), (short)by, (short)(bw - 2), 1, face);
        else if (sel)
            ax_fill((short)(pos == 2 ? bx + bw - 1 : bx), (short)(by + 1), 1, (short)(bh - 2), face);
    }
    int p = picture(c, i), iw = 0, ih = 0, tw = ax_text_width(label(c, i)), tx = bx + 2;
    if (p >= 0) {
        ax_images_size(c->images, &iw, &ih);
        int left = bx + (bw - iw - (tw ? 4 : 0) - tw) / 2;
        if (left < bx + 2)
            left = bx + 2;
        ax_images_draw(c->images, p, (short)left, (short)(by + (bh - ih) / 2), dis);
        tx = left + iw + 4;
        ax_draw_text_in((short)tx, (short)by, (short)(bx + bw - 2 - tx), (short)bh, label(c, i), ink, AX_TALEFTJUSTIFY);
    } else
        ax_draw_text_in((short)tx, (short)by, (short)(bw - 4), (short)bh, label(c, i), ink, AX_TACENTER);
    if (sel && ax_has_keys(c))
        ax_focus_rect((short)(bx + 3), (short)(by + 3), (short)(bw - 6), (short)(bh - 6));
}

static void tabs_draw(AxControl *c, short x, short y, short w, short h)
{
    struct tabsdata *d = c->ud;
    int n = count(c), over, dis = !ax_effectively_enabled(c), pos = ax_more(c, AM_TABPOS);
    struct tabrect *r = calloc((size_t)n + 1, sizeof(*r));
    int band = tabs_place(c, r, &over);
    int px = x + (pos == 2 ? band - 1 : 0), py = y + (pos == 0 ? band - 1 : 0);
    ax_fill(x, y, w, h, ax_pen(TC_PAPER));
    if (!ax_more(c, AM_TABSTYLE))
        ax_part(AXP_TAB_PANE, 0, (short)px, (short)py, (short)(w - (pos >= 2 ? band - 1 : 0)), (short)(h - (pos < 2 ? band - 1 : 0)));
    if (over)
        ax_clip_push(x, y, (short)(w - ARROWS), h);
    for (int pass = 0; pass < 2; pass++)    /* the others, then the chosen one over them */
        for (int i = 0; i < n && !ax_nat_shows(c); i++)     /* (Windows's own tabs: the pane alone) */
            if (r[i].w && (i == d->index) == pass)
                tab_draw(c, i, &r[i], x, y, dis);
    if (over) {
        ax_clip_pop();
        for (int k = 0; k < 2 && !ax_nat_shows(c); k++) {
            short bx = (short)(x + w - ARROWS + k * 17), by = (short)(pos ? y + h - 20 : y + band - 20);
            ax_part(AXP_PUSHBUTTON, dis ? AXS_DISABLED : 0, bx, by, 17, 18);
            ax_arrow(bx, by, 17, 18, k ? AXS_RIGHT : AXS_LEFT, ax_pen(dis ? TC_MENU_DISABLED : TC_INK));
        }
    }
    free(r);
}

/* the first tab of a row too long moved so that the chosen one is seen */
static void reveal(AxControl *c)
{
    struct tabsdata *d = c->ud;
    int over, n = count(c);
    struct tabrect *r = calloc((size_t)n + 1, sizeof(*r));
    if (d->index < d->first)
        d->first = d->index < 0 ? 0 : d->index;
    for (;;) {
        tabs_place(c, r, &over);
        if (!over || d->index < 0 || d->first >= d->index || (r[d->index].w && r[d->index].x + r[d->index].w <= c->width - ARROWS))
            break;
        d->first++;
    }
    if (!over)
        d->first = 0;
    free(r);
}

/* the tab chosen: by the user (OnChanging, OnChange) or the program */
static void choose(AxControl *c, int i, int user)
{
    struct tabsdata *d = c->ud;
    int n = count(c);
    if (i < 0 || i >= n || i == d->index)
        return;
    AxChangingEvent ask = (AxChangingEvent)c->ev[EV_CHANGING].fn;
    if (user && ask && !ask(c, c->ev[EV_CHANGING].data))
        return;
    AxControl *was = pages(c) ? sheet(c, d->index) : NULL;
    d->index = i;
    reveal(c);
    if (pages(c)) {
        ax_pages_layout(c);
        AxControl *a = c->form->f->active, *now = sheet(c, i);
        int lost = 0;                       /* the focus was on a page now hidden: the new page's first control */
        for (AxControl *p = a; p; p = p->parent)
            if (p->kind == AX_TABSHEET && !p->visible)
                lost = 1;
        ax_changed(c);
        if (lost)
            ax_focus_to(c->form, c, 0);
        if (was)
            ax_fire(was, EV_HIDE);
        if (now)
            ax_fire(now, EV_SHOW);
    } else {
        ax_invalidate(c);
    }
    if (user)
        ax_fire(c, EV_CHANGE);
}

static void tabs_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct tabsdata *d = c->ud;
    int over, n = count(c), hit = -1;
    if (ev != AXM_DOWN)
        return;
    if (c->nat) {
        int part;
        hit = ax_nat_hit(c, x, y, &part);
        if (hit >= 0)
            choose(c, hit, 1);
        return;
    }
    struct tabrect *r = calloc((size_t)n + 1, sizeof(*r));
    int band = tabs_place(c, r, &over), in = ax_more(c, AM_TABPOS) == 1 ? y >= c->height - band : y < band;
    if (over && in && x >= c->width - ARROWS) {
        if (x >= c->width - ARROWS / 2 && r[n - 1].x + tab_wide(c, n - 1) > c->width - ARROWS)
            d->first++;
        else if (x < c->width - ARROWS / 2 && d->first > 0)
            d->first--;
        ax_invalidate(c);
    } else
        for (int i = 0; i < n; i++)
            if (r[i].w && x >= r[i].x && x < r[i].x + r[i].w && y >= r[i].y && y < r[i].y + r[i].h)
                hit = i;
    free(r);
    if (hit >= 0)
        choose(c, hit, 1);
}

static int tabs_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)ks, (void)ch;
    struct tabsdata *d = c->ud;
    int n = count(c), to = -1;
    switch (key >> 8) {
    case 0x4B: case 0x48: for (to = d->index - 1; to >= 0 && hidden(c, to); to--); break;
    case 0x4D: case 0x50: for (to = d->index + 1; to < n && hidden(c, to); to++); break;
    case 0x47: for (to = 0; to < n && hidden(c, to); to++); break;
    case 0x4F: for (to = n - 1; to >= 0 && hidden(c, to); to--); break;
    default: return 0;
    }
    if (to >= 0 && to < n)
        choose(c, to, 1);
    return 1;
}

static void tabs_focus(AxControl *c, int on)
{
    (void)on;
    ax_invalidate(c);
}

const struct ax_class ax_tabs_class = { tabs_init, tabs_fini, tabs_draw, tabs_mouse, tabs_key, NULL, tabs_focus, 1 };

void ax_pages_layout(AxControl *c)
{
    struct tabsdata *d = c->ud;
    int x, y, w, h;
    ax_client_area(c, &x, &y, &w, &h);
    if (d->index >= count(c))
        d->index = count(c) - 1;
    if (d->index < 0)
        d->index = 0;
    for (int k = 0, n = 0; k < c->nkids; k++) {
        AxControl *s = c->kids[k];
        if (s->kind != AX_TABSHEET)
            continue;
        s->left = x, s->top = y, s->width = w, s->height = h;
        s->visible = n++ == d->index;
    }
}

void ax_page_gone(AxControl *c, int i)
{
    struct tabsdata *d = c->ud;
    if (i < d->index)
        d->index--;
    ax_pages_layout(c);
}

int ax_pages_key(AxControl *form, AxControl *a, int back)
{
    AxControl *pc = NULL;
    for (AxControl *p = a; p && !pc; p = p->parent)
        if (p->kind == AX_PAGECONTROL)
            pc = p;
    if (!pc)
        return 0;
    struct tabsdata *d = pc->ud;
    int n = count(pc);
    if (n < 2)
        return 1;
    int to = d->index;
    do
        to = (to + (back ? n - 1 : 1)) % n;
    while (to != d->index && hidden(pc, to));
    choose(pc, to, 1);
    (void)form;
    return 1;
}

void ax_set_tab_index(AxControl *c, int i)
{
    if (c && (c->kind == AX_TABCONTROL || c->kind == AX_PAGECONTROL))
        choose(c, i, 0);
}

int ax_tab_index(const AxControl *c)
{
    return c && (c->kind == AX_TABCONTROL || c->kind == AX_PAGECONTROL) ? ((struct tabsdata *)c->ud)->index : -1;
}

void ax_set_active_page(AxControl *c, AxControl *s)
{
    if (!c || c->kind != AX_PAGECONTROL)
        return;
    for (int i = 0, n = count(c); i < n; i++)
        if (sheet(c, i) == s)
            choose(c, i, 0);
}

AxControl *ax_active_page(const AxControl *c)
{
    return c && c->kind == AX_PAGECONTROL ? sheet(c, ((struct tabsdata *)c->ud)->index) : NULL;
}

void ax_set_page_index(AxControl *s, int to)
{
    AxControl *p = s && s->kind == AX_TABSHEET ? s->parent : NULL;
    if (!p || p->kind != AX_PAGECONTROL || to < 0 || to >= ax_page_count(p) || ax_page(p, to) == s)
        return;
    struct tabsdata *d = p->ud;
    AxControl *active = ax_active_page(p), *at = ax_page(p, to);
    int from = 0, dest = 0;
    for (int i = 0; i < p->nkids; i++) {
        if (p->kids[i] == s)
            from = i;
        if (p->kids[i] == at)
            dest = i;
    }
    for (int i = from; i != dest; i += dest > from ? 1 : -1)
        p->kids[i] = p->kids[i + (dest > from ? 1 : -1)];
    p->kids[dest] = s;
    for (int i = 0; i < ax_page_count(p); i++)
        if (ax_page(p, i) == active)
            d->index = i;
    if (p->form->f)
        p->form->f->dirty = 1;
    ax_changed(p);
}

int ax_page_count(const AxControl *c)
{
    return c && c->kind == AX_PAGECONTROL ? count(c) : 0;
}

AxControl *ax_page(const AxControl *c, int i)
{
    return c && c->kind == AX_PAGECONTROL ? sheet(c, i) : NULL;
}

#ifdef _WIN32
/* ---- what Windows's own tabs ask for (ax_nat.h) ---- */

void ax_tabs_facts(AxControl *c, struct nat_bar *b)
{
    b->items = count(c), b->index = ((struct tabsdata *)c->ud)->index;
    b->tab_style = ax_more(c, AM_TABSTYLE), b->multiline = ax_more(c, AM_MULTILINE), b->hot_track = ax_more(c, AM_HOTTRACK);
    b->tab_w = ax_more(c, AM_TABWIDTH), b->tab_h = tab_high(c);
    if (b->tab_w < 0)
        b->tab_w = 0;
    b->band = tabs_place(c, NULL, NULL) + 1;
}

void ax_tab_item(AxControl *c, int i, struct nat_item *t)
{
    t->text = label(c, i), t->image = picture(c, i), t->hidden = hidden(c, i);
}
#endif
