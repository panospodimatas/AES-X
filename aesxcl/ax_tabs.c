/* AESXCL (A3b): TTabControl and TPageControl -- self-drawn tabs over a pane.  A tab control's tabs are its
 * items (ax_items_*) and its children lie on its pane; a page control's children are TTabSheets (G_IBOX objects,
 * transparent over the pane), the active one alone shown, the others hidden as the VCL hides them.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "look.h"

struct tabsdata {
    struct ax_strings tabs;                 /* a tab control's */
    int index;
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

/* tab i's place (control-relative); the chosen one stands out by 2 pixels */
static void tab_rect(const AxControl *c, int i, short *x, short *w)
{
    short at = 2;
    for (int k = 0; k <= i; k++) {
        short tw = (short)(ax_text_width(label(c, k)) + 16);
        if (tw < 40)
            tw = 40;
        if (k == i) {
            *x = at, *w = tw;
            return;
        }
        at = (short)(at + tw);
    }
}

static void tabs_draw(AxControl *c, short x, short y, short w, short h)
{
    struct tabsdata *d = c->ud;
    int n = count(c), th = ax_tab_height(), dis = !ax_effectively_enabled(c);
    short ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    ax_fill(x, y, w, (short)th, ax_pen(TC_PAPER));
    ax_part(AXP_TAB_PANE, 0, x, (short)(y + th - 1), w, (short)(h - th + 1));
    for (int pass = 0; pass < 2; pass++)    /* the others, then the chosen one over them */
        for (int i = 0; i < n; i++) {
            int sel = i == d->index;
            if (sel != pass)
                continue;
            short tx, tw;
            tab_rect(c, i, &tx, &tw);
            short ox = (short)(x + tx - (sel ? 2 : 0)), ow = (short)(tw + (sel ? 4 : 0));
            short oy = (short)(y + (sel ? 0 : 2)), oh = (short)(th - (sel ? 0 : 2) + (sel ? 1 : 0));
            ax_part(AXP_TAB, (sel ? AXS_SELECTED : 0) | (dis ? AXS_DISABLED : 0), ox, oy, ow, oh);
            ax_draw_text_in((short)(x + tx), oy, tw, (short)(oh - (sel ? 1 : 0)), label(c, i), ink, AX_TACENTER);
            if (sel && c->form->f->active == c)
                ax_focus_rect((short)(x + tx + 3), (short)(oy + 3), (short)(tw - 6), (short)(oh - 7));
        }
}

/* the tab chosen: by the user (OnChange) or the program */
static void choose(AxControl *c, int i, int user)
{
    struct tabsdata *d = c->ud;
    int n = count(c);
    if (i < 0 || i >= n || i == d->index)
        return;
    d->index = i;
    if (pages(c)) {
        ax_pages_layout(c);
        AxControl *a = c->form->f->active;
        int lost = 0;                       /* the focus was on a page now hidden: the new page's first control */
        for (AxControl *p = a; p; p = p->parent)
            if (p->kind == AX_TABSHEET && !p->visible)
                lost = 1;
        ax_changed(c);
        if (lost)
            ax_focus_to(c->form, c, 0);
    } else {
        ax_invalidate(c);
    }
    if (user)
        ax_fire(c, EV_CHANGE);
}

static void tabs_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    if (ev != AXM_DOWN || y >= ax_tab_height())
        return;
    for (int i = 0, n = count(c); i < n; i++) {
        short tx, tw;
        tab_rect(c, i, &tx, &tw);
        if (x >= tx && x < tx + tw) {
            choose(c, i, 1);
            return;
        }
    }
}

static int tabs_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)ks, (void)ch;
    struct tabsdata *d = c->ud;
    int n = count(c), to = -1;
    switch (key >> 8) {
    case 0x4B: case 0x48: to = d->index - 1; break;
    case 0x4D: case 0x50: to = d->index + 1; break;
    case 0x47: to = 0; break;
    case 0x4F: to = n - 1; break;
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
    choose(pc, (d->index + (back ? n - 1 : 1)) % n, 1);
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

int ax_page_count(const AxControl *c)
{
    return c && c->kind == AX_PAGECONTROL ? count(c) : 0;
}

AxControl *ax_page(const AxControl *c, int i)
{
    return c && c->kind == AX_PAGECONTROL ? sheet(c, i) : NULL;
}
