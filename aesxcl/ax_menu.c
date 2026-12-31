/* AESXCL: TMainMenu, TPopupMenu and TMenuItem -- GEM menu trees the AES shows, with each system's own menus
 * (the shell: Windows's menu bar and pop-up menus; GemX: the AES's own).
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * A main menu is GEM's menu tree: the root; the bar, its active part and a title for each top item; the screen,
 * a drop-down box for each title in the same order, then a box for each item that has items (a submenu),
 * attached to it with menu_attach.  A pop-up menu is a tree whose first box holds its items, submenus after
 * it.  The trees are built again whenever an item changes, and shown again (menu_bar).
 *
 * An item's text is GEM's way: two spaces, the caption, its shortcut after two spaces more ("  Open...  Ctrl+O"),
 * which each shell turns into its own (Windows: the shortcut after a tab).  The shortcuts are AESXCL's to
 * act on (ax_menu_key): GEM's menus have none of their own.
 *
 * The shell numbers a chosen item in the copy of the tree libaes makes for it -- the tree, then the tree again
 * for each submenu (they are all this tree): the item's object is the number modulo the tree's size.
 *
 * GEM's bar begins with the program's own menu (GemX's D83, D123: the first title becomes the program's name, as
 * Atari's Desk): AESXCL puts one there -- About NAME..., a line, Quit NAME -- before the main menu's items, so the
 * first of them (File) stays a menu of its own; unless that first item is the program's menu already -- a GEM
 * resource's bar's first title (its Desk, ax_rsc.c), or the program's name (NetSurf's "NetSurf").  Its objects come
 * after the program's, linked in first, so every
 * number the program and its tests know stays (Windows's shell has no such menu: its bar is the main menu's).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ax_int.h"

struct menutree {
    OBJECT *t;
    AxControl **ctl;
    char **text;
    int n, cap;
    short attached[64];                     /* the items with a submenu attached */
    int nattached;
    int dirty;
    short prog_title, prog_about, prog_quit;    /* (GEM) the program's menu: its title and items, 0 none */
    int extra;                              /* its objects, after the main menu's */
};

static AxControl *g_bar_form;               /* the form whose menu is the bar */

#ifdef _WIN32
/* Windows's menus are its own (spike/aes_win.c): what a GEM tree has no place for, told as they are made */
struct aesw_mmore {
    const char *caption, *shortcut;
    int radio, dflt;
    const uint32_t *px;
    int pw, ph;
};
extern int (*aesw_menu_more)(int obj, int popup, struct aesw_mmore *out);
extern int aesw_menu_keys(int wh, unsigned letter);
static AxControl *g_bar_menu, *g_popup_menu;    /* the bar's menu; the pop-up's while it shows */

static int menu_more(int obj, int popup, struct aesw_mmore *out)
{
    AxControl *menu = popup ? g_popup_menu : g_bar_menu, *c = ax_menu_item_of(menu, (short)obj), *list;
    if (!c || !strcmp(c->caption, "-"))
        return 0;
    out->caption = c->caption, out->shortcut = c->shortcut;
    out->radio = c->radio, out->dflt = c->menu_default;
    list = menu->images ? menu->images : c->action && c->action->parent ? c->action->parent->images : NULL;
    out->px = ax_images_pixels(list, c->image_index, &out->pw, &out->ph);
    return 1;
}
#endif

/* the bar's title with the letter (0: F10) opened, where the system's menus are its own (Windows) */
int ax_menu_letter(AxControl *form, short wh, unsigned letter)
{
#ifdef _WIN32
    AxControl *menu = form && form->kind == AX_FORM ? form->f->menu : NULL;
    if (!menu || menu != g_bar_menu)
        return 0;
    for (int i = 0; letter && i < menu->nkids; i++) {
        AxControl *k = menu->kids[i];
        if (k->visible && k->ul >= 0 && (unsigned)tolower((unsigned char)k->shown[k->ul]) == letter)
            return aesw_menu_keys(wh, letter);
    }
    return letter ? 0 : aesw_menu_keys(wh, 0);
#else
    (void)form, (void)wh, (void)letter;
    return 0;
#endif
}

static struct menutree *mt(AxControl *menu)
{
    if (!menu->menu)
        menu->menu = calloc(1, sizeof(struct menutree));
    return menu->menu;
}

static AxControl *menu_of(AxControl *c)
{
    while (c && c->kind == AX_MENUITEM)
        c = c->parent;
    return c && (c->kind == AX_MAINMENU || c->kind == AX_POPUPMENU) ? c : NULL;
}

static void tree_free(struct menutree *m)
{
    if (!m)
        return;
    for (int k = 0; k < m->nattached; k++)
        menu_attach(ME_REMOVE, m->t, m->attached[k], NULL);
    m->nattached = 0;
    for (int i = 0; i < m->n; i++)
        free(m->text[i]);
    free(m->t);
    free(m->ctl);
    free(m->text);
    m->t = NULL, m->ctl = NULL, m->text = NULL;
    m->n = m->cap = 0;
    m->prog_title = m->prog_about = m->prog_quit = 0;
    m->extra = 0;
}

static short add(struct menutree *m, unsigned type, AxControl *ctl, const char *text, long spec)
{
    if (m->n == m->cap) {
        m->cap = m->cap ? m->cap * 2 : 32;
        m->t = realloc(m->t, (size_t)m->cap * sizeof(OBJECT));
        m->ctl = realloc(m->ctl, (size_t)m->cap * sizeof(AxControl *));
        m->text = realloc(m->text, (size_t)m->cap * sizeof(char *));
    }
    short i = (short)m->n++;
    OBJECT *o = &m->t[i];
    memset(o, 0, sizeof(*o));
    o->ob_next = o->ob_head = o->ob_tail = NIL;
    o->ob_type = (unsigned short)type;
    m->ctl[i] = ctl;
    m->text[i] = text ? ax_strdup(text) : NULL;
    if (text)
        o->ob_spec.free_string = m->text[i];
    else
        o->ob_spec.index = spec;
    return i;
}

/* child appended to parent's children (GEM's links: the last child's next is the parent) */
static void adopt(struct menutree *m, short parent, short child)
{
    OBJECT *p = &m->t[parent];
    if (p->ob_tail == NIL)
        p->ob_head = child;
    else
        m->t[p->ob_tail].ob_next = child;
    p->ob_tail = child;
    m->t[child].ob_next = parent;
}

/* the bar's height: the desktop's work area begins below it (an Atari's 8 pixel high font: 11) */
#ifdef AESXCL_TOS
static short bar_h(void)
{
    short x, y, w, h;
    wind_get(0, WF_WORKXYWH, &x, &y, &w, &h);
    return y > 0 ? y : 19;
}
#define BAR_H   bar_h()
#else
#define BAR_H   19
#endif

static int sep(const AxControl *c)
{
    return !strcmp(c->caption, "-");
}

/* "  Caption  Ctrl+O " */
static char *item_text(const AxControl *c)
{
    static char s[512];
    if (sep(c)) {
        snprintf(s, sizeof(s), "--------------------");
        return s;
    }
    if (c->shortcut && *c->shortcut)
        snprintf(s, sizeof(s), "  %s  %s ", c->shown, c->shortcut);
    else
        snprintf(s, sizeof(s), "  %s ", c->shown);
    return s;
}

static void item_state(struct menutree *m, short o, const AxControl *c)
{
    unsigned short st = 0;
    if (!c->enabled || sep(c))
        st |= OS_DISABLED;
    if (c->checked)
        st |= OS_CHECKED;
    m->t[o].ob_state = st;
    if (!c->visible)
        m->t[o].ob_flags |= OF_HIDETREE;
}

/* a box of c's visible items, at (x, y) in its parent; the items with items get a box of their own later */
static short box_of(struct menutree *m, short parent, AxControl *c, short x, short y, short *subs, AxControl **subc,
                    int *nsub)
{
    int w = 0, n = 0;
    for (int i = 0; i < c->nkids; i++) {
        int tw = ax_text_width(item_text(c->kids[i])) + 24;
        if (tw > w)
            w = tw;
        n++;
    }
    short box = add(m, G_BOX, NULL, NULL, 0x00FF1100L);
    adopt(m, parent, box);
    int ih = ax_line_height() + 4;
    m->t[box].ob_x = x, m->t[box].ob_y = y, m->t[box].ob_width = (short)w, m->t[box].ob_height = (short)(n * ih);
    int row = 0;
    for (int i = 0; i < c->nkids; i++) {
        AxControl *k = c->kids[i];
        short o = add(m, G_STRING, k, item_text(k), 0);
        adopt(m, box, o);
        m->t[o].ob_x = 0, m->t[o].ob_y = (short)(row++ * ih), m->t[o].ob_width = (short)w,
        m->t[o].ob_height = (short)ih;
        item_state(m, o, k);
        k->obj = o;
        if (k->nkids && *nsub < 64) {
            subs[*nsub] = o;
            subc[(*nsub)++] = k;
        }
    }
    return box;
}

/* the submenus' boxes, each under `under`, attached to their items */
static void submenus(struct menutree *m, short under, short *subs, AxControl **subc, int nsub)
{
    for (int k = 0; k < nsub; k++) {
        short more[64];
        AxControl *morec[64];
        int nmore = 0;
        short box = box_of(m, under, subc[k], 0, 0, more, morec, &nmore);
        m->t[subs[k]].ob_flags |= OF_SUBMENU;
        subc[k]->obj = subs[k];
        /* attached once the tree stands (its pointers final, attach_all): the item remembered, and the box
         * knows its item */
        if (m->nattached < 64)
            m->attached[m->nattached++] = subs[k];
        m->ctl[box] = subc[k];
        if (nmore)
            submenus(m, under, more, morec, nmore);
    }
}

static void attach_all(struct menutree *m)
{
    int n = m->nattached;
    m->nattached = 0;
    for (int k = 0; k < n; k++) {
        short item = m->attached[k];
        short box = -1;
        for (int i = 0; i < m->n; i++)          /* its box: the one that knows the item's control */
            if (m->t[i].ob_type == G_BOX && m->ctl[i] == m->ctl[item] && i != item)
                box = (short)i;
        if (box < 0)
            continue;
        MENU md = { m->t, box, m->t[box].ob_head, 0, 0 };
        if (menu_attach(ME_ATTACH, m->t, item, &md))
            m->attached[m->nattached++] = item;
    }
}

/* the program's name, as GEM's bar shows it: its file's, a name in capitals only (an 8.3 file's) as a word */
static const char *prog_name(void)
{
    static char s[64];
    const char *n = ax_trace_program_name();
    snprintf(s, sizeof(s), "%s", n && *n ? n : "Program");
    int upper = 1;
    for (char *c = s; *c; c++)
        if (islower((unsigned char)*c))
            upper = 0;
    for (char *c = s + 1; upper && *c; c++)
        *c = (char)tolower((unsigned char)*c);
    return s;
}

#if !defined(_WIN32) && !defined(AESXCL_X11)   /* (A8: X11's bar as Windows's) */
/* the main menu's first item the program's menu already: a GEM resource's first title (GEM's Desk), or its
 * caption the program's name */
static int own_prog_menu(AxControl *menu)
{
    if (!menu->nkids || !menu->kids[0]->visible)
        return 0;
    if (menu->kids[0]->rsc_obj > 0)
        return 1;
    const char *a = menu->kids[0]->shown, *b = prog_name();
    while (*a == ' ')
        a++;
    size_t n = strlen(b);
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return 0;
    for (a += n; *a == ' '; a++)
        ;
    return *a == 0;
}

static void link_first(struct menutree *m, short parent, short child)
{
    OBJECT *p = &m->t[parent];
    m->t[child].ob_next = p->ob_head == NIL ? parent : p->ob_head;
    if (p->ob_tail == NIL)
        p->ob_tail = child;
    p->ob_head = child;
}

/* the program's menu (GEM's first): its title at the bar's left, its box first on the screen -- objects added last */
static void prog_menu(struct menutree *m, short active, short screen, short w)
{
    char title[96], about[160], quit[160], f[96];
    const char *name = prog_name();
    int n0 = m->n;
    snprintf(title, sizeof(title), " %s ", name);
    m->prog_title = add(m, G_TITLE, NULL, title, 0);
    link_first(m, active, m->prog_title);
    m->t[m->prog_title].ob_width = w, m->t[m->prog_title].ob_height = BAR_H;
    snprintf(f, sizeof(f), "%s", ax_tr("AX_ABOUT_APP"));
    snprintf(about, sizeof(about), "  ");
    snprintf(about + 2, sizeof(about) - 2, strstr(f, "%s") ? f : "%s", name);
    strncat(about, " ", sizeof(about) - strlen(about) - 1);
    snprintf(f, sizeof(f), "%s", ax_tr("AX_QUIT_APP"));
    snprintf(quit, sizeof(quit), "  ");
    snprintf(quit + 2, sizeof(quit) - 2, strstr(f, "%s") ? f : "%s", name);
    strncat(quit, " ", sizeof(quit) - strlen(quit) - 1);
    const char *lines[3] = { about, "--------------------", quit };
    int bw = 0;
    for (int i = 0; i < 3; i++) {
        int tw = ax_text_width(lines[i]) + 24;
        if (tw > bw)
            bw = tw;
    }
    short box = add(m, G_BOX, NULL, NULL, 0x00FF1100L);
    link_first(m, screen, box);
    int ih = ax_line_height() + 4;
    m->t[box].ob_width = (short)bw, m->t[box].ob_height = (short)(3 * ih);
    for (int i = 0; i < 3; i++) {
        short o = add(m, G_STRING, NULL, lines[i], 0);
        adopt(m, box, o);
        m->t[o].ob_y = (short)(i * ih), m->t[o].ob_width = (short)bw, m->t[o].ob_height = (short)ih;
        if (i == 1)
            m->t[o].ob_state = OS_DISABLED;
        if (i == 0)
            m->prog_about = o;
        if (i == 2)
            m->prog_quit = o;
    }
    m->extra = m->n - n0;
}
#endif

static void build_bar(AxControl *menu)
{
    struct menutree *m = mt(menu);
    tree_free(m);
    short dx, dy, dw, dh;
    wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
    short root = add(m, G_IBOX, NULL, NULL, 0);
    m->t[root].ob_width = dw, m->t[root].ob_height = (short)(dy + dh);
    short bar = add(m, G_BOX, NULL, NULL, 0x00001100L);
    adopt(m, root, bar);
    m->t[bar].ob_width = dw, m->t[bar].ob_height = BAR_H;
    short active = add(m, G_IBOX, NULL, NULL, 0);
    adopt(m, bar, active);
    m->t[active].ob_x = 2, m->t[active].ob_height = BAR_H;
    short tx = 0, titles[128];
    int nt = 0;
#if !defined(_WIN32) && !defined(AESXCL_X11)   /* (A8: X11's bar as Windows's) */
    char pt[96];                            /* (the program's title first: room for it) */
    snprintf(pt, sizeof(pt), " %s ", prog_name());
    int prog = !own_prog_menu(menu);
    short pw = prog ? (short)(ax_text_width(pt) + 4) : 0;
    tx = pw;
#endif
    for (int i = 0; i < menu->nkids && nt < 128; i++) {
        AxControl *k = menu->kids[i];
        if (!k->visible) {                  /* (no title, and no gap for one: not every system's bar heeds a flag) */
            k->obj = 0;
            continue;
        }
        char s[300];
        snprintf(s, sizeof(s), " %s ", k->shown);
        short o = add(m, G_TITLE, k, s, 0);
        adopt(m, active, o);
        short w = (short)(ax_text_width(s) + 4);
        m->t[o].ob_x = tx, m->t[o].ob_width = w, m->t[o].ob_height = BAR_H;
        m->t[o].ob_state = k->enabled ? 0 : OS_DISABLED;
        k->obj = o;
        titles[nt++] = o;
        tx = (short)(tx + w);
    }
    m->t[active].ob_width = tx;
    short screen = add(m, G_IBOX, NULL, NULL, 0);
    adopt(m, root, screen);
    m->t[screen].ob_y = BAR_H, m->t[screen].ob_width = dw, m->t[screen].ob_height = dh;
    short subs[64];
    AxControl *subc[64];
    int nsub = 0;
    for (int t = 0; t < nt; t++)
        box_of(m, screen, m->ctl[titles[t]], m->t[titles[t]].ob_x, 0, subs, subc, &nsub);
    submenus(m, screen, subs, subc, nsub);
#if !defined(_WIN32) && !defined(AESXCL_X11)   /* (A8: X11's bar as Windows's) */
    if (prog)
        prog_menu(m, active, screen, pw);
#endif
    m->t[m->n - 1].ob_flags |= OF_LASTOB;
    attach_all(m);
    m->dirty = 0;
}

static void build_popup(AxControl *menu)
{
    struct menutree *m = mt(menu);
    tree_free(m);
    short root = add(m, G_IBOX, NULL, NULL, 0);
    short subs[64];
    AxControl *subc[64];
    int nsub = 0;
    short box = box_of(m, root, menu, 0, 0, subs, subc, &nsub);
    m->t[root].ob_width = m->t[box].ob_width, m->t[root].ob_height = m->t[box].ob_height;
    submenus(m, root, subs, subc, nsub);
    m->t[m->n - 1].ob_flags |= OF_LASTOB;
    attach_all(m);
    m->dirty = 0;
}

/* (A7b, AXTRACE) a bar item's submenu's items: numbered as the shells number them (the item's object in the tree's copy
 * for that submenu: the object plus the tree's size for each copy before it), where GemX's AES opens the submenu --
 * to the right of its item, kept on the screen -- and the item to rest on first ("via") */
static void sub_trace(struct menutree *m, AxControl *it, AxControl *title, short ix, short iy, short tx, short ty)
{
    if (!it->nkids)
        return;
    int copy = -1;
    for (int k = 0; k < m->nattached; k++)
        if (m->attached[k] == it->obj)
            copy = k;
    short box = -1;
    for (int i = 0; i < m->n; i++)          /* its box: the one that knows the item's control (attach_all's) */
        if (m->t[i].ob_type == G_BOX && m->ctl[i] == it && i != it->obj)
            box = (short)i;
    if (copy < 0 || box < 0)
        return;
    OBJECT *t = m->t;
    short sx, sy, sw, sh;
    wind_get(0, WF_CURRXYWH, &sx, &sy, &sw, &sh);
    short bx = (short)(ix + t[it->obj].ob_width), by = iy;
    if (bx + t[box].ob_width > sx + sw)
        bx = (short)(sx + sw - t[box].ob_width);
    for (int j = 0; j < it->nkids; j++) {
        AxControl *s = it->kids[j];
        if (!s->visible || s->obj <= 0 || s->kind != AX_MENUITEM)
            continue;
        ax_trace("menu item %d %s at %d,%d %dx%d, title %s at %d,%d %dx%d, via %s at %d,%d %dx%d",
                 s->obj + (m->n - m->extra) * (copy + 1), ax_trace_q(s->shown), bx + t[s->obj].ob_x, by + t[s->obj].ob_y,
                 t[s->obj].ob_width, t[s->obj].ob_height, ax_trace_q(title->shown), tx, ty, t[title->obj].ob_width,
                 t[title->obj].ob_height, ax_trace_q(it->shown), ix, iy, t[it->obj].ob_width, t[it->obj].ob_height);
    }
}

void ax_menu_bar_show(AxControl *form)
{
    if (!form) {                            /* the bar given up (hidden by the caller) */
        g_bar_form = NULL;
        return;
    }
    AxControl *menu = form->f->menu;
    if (!menu) {
        if (g_bar_form == form && form) {
            menu_bar(NULL, MENU_HIDE);
            g_bar_form = NULL;
        }
        return;
    }
    build_bar(menu);
#ifdef _WIN32
    g_bar_menu = menu, aesw_menu_more = menu_more;
#endif
    menu_bar(mt(menu)->t, MENU_SHOW);
    g_bar_form = form;
    if (ax_tracing()) {                     /* (A7a) the bar's titles: the program's name first, as GEM shows it */
        char line[1024];
        int n = snprintf(line, sizeof(line), "menu bar %s", ax_trace_q(ax_trace_program_name()));
        for (int i = 0; i < menu->nkids && n < (int)sizeof(line) - 1; i++)
            if (menu->kids[i]->visible)
                n += snprintf(line + n, sizeof(line) - (size_t)n, " %s", ax_trace_q(menu->kids[i]->shown));
        static char last[1024];             /* (shown again unchanged: one line) */
        if (strcmp(line, last)) {
            ax_trace("%s", line);
            /* (A7b) each title's items: their object (a test's menu:N) and where the AES has them -- its menu_bar
             * puts the places it draws them at in the tree (GemX's server moves the titles and their drop-downs) */
            OBJECT *t = mt(menu)->t;
            for (int i = 0; i < menu->nkids; i++) {
                AxControl *k = menu->kids[i];
                if (!k->visible || k->obj <= 0)
                    continue;
                short tx, ty, ix, iy;
                objc_offset(t, k->obj, &tx, &ty);
                for (int j = 0; j < k->nkids; j++) {
                    AxControl *it = k->kids[j];
                    if (!it->visible || it->obj <= 0 || it->kind != AX_MENUITEM)
                        continue;
                    objc_offset(t, it->obj, &ix, &iy);
                    ax_trace("menu item %d %s at %d,%d %dx%d, title %s at %d,%d %dx%d", it->obj,
                             ax_trace_q(it->shown), ix, iy, t[it->obj].ob_width, t[it->obj].ob_height,
                             ax_trace_q(k->shown), tx, ty, t[k->obj].ob_width, t[k->obj].ob_height);
                    sub_trace(mt(menu), it, k, ix, iy, tx, ty);
                }
            }
            struct menutree *pm = mt(menu);         /* the program's menu: its items' own numbers */
#if !defined(_WIN32) && !defined(AESXCL_X11)   /* (A8: X11's bar as Windows's) */
            if (pm->prog_title <= 0 && menu->nkids)  /* (or the main menu's first item, the program's own) */
                ax_trace("menu program own %s", ax_trace_q(menu->kids[0]->shown));
#endif
            if (pm->prog_title > 0) {
                short tx, ty, ix, iy;
                objc_offset(t, pm->prog_title, &tx, &ty);
                const short items[2] = { pm->prog_about, pm->prog_quit };
                for (int i = 0; i < 2; i++) {
                    objc_offset(t, items[i], &ix, &iy);
                    ax_trace("menu item %d %s at %d,%d %dx%d, title %s at %d,%d %dx%d", items[i],
                             ax_trace_q(t[items[i]].ob_spec.free_string), ix, iy, t[items[i]].ob_width,
                             t[items[i]].ob_height, ax_trace_q(prog_name()), tx, ty, t[pm->prog_title].ob_width,
                             t[pm->prog_title].ob_height);
                }
            }
        }
        snprintf(last, sizeof(last), "%s", line);
    }
}

AxControl *ax_menu_bar_form(void)
{
    return g_bar_form;
}

void ax_menu_changed(AxControl *c)
{
    AxControl *menu = menu_of(c);
    if (!menu)
        return;
    mt(menu)->dirty = 1;
    if (menu->kind == AX_MAINMENU && g_bar_form && g_bar_form->f->menu == menu)
        ax_menu_bar_show(g_bar_form);
}

/* ---- MenuIndex (A13 V4) ---- */

int ax_menu_index(const AxControl *c)
{
    if (c && c->kind == AX_MENUITEM && c->parent)
        for (int i = 0; i < c->parent->nkids; i++)
            if (c->parent->kids[i] == c)
                return i;
    return -1;
}

void ax_set_menu_index(AxControl *c, int index)
{
    int at = ax_menu_index(c);
    if (at < 0)
        return;
    AxControl *p = c->parent;
    if (index < 0)
        index = 0;
    if (index >= p->nkids)
        index = p->nkids - 1;
    for (; at < index; at++)
        p->kids[at] = p->kids[at + 1];
    for (; at > index; at--)
        p->kids[at] = p->kids[at - 1];
    p->kids[at] = c;
    ax_menu_changed(p);
}

void ax_menu_free(AxControl *c)
{
    if (c->kind != AX_MAINMENU && c->kind != AX_POPUPMENU)
        return;
#ifdef _WIN32
    if (g_bar_menu == c)
        g_bar_menu = NULL;
#endif
    if (g_bar_form && g_bar_form->f->menu == c) {
        menu_bar(NULL, MENU_HIDE);
        g_bar_form->f->menu = NULL;
        g_bar_form = NULL;
    }
    for (int i = 0; i < ax_nforms; i++)
        if (ax_forms[i]->f->menu == c)
            ax_forms[i]->f->menu = NULL;
    tree_free(c->menu);
    free(c->menu);
    c->menu = NULL;
}

AxControl *ax_menu_item_of(AxControl *menu, short obj)
{
    struct menutree *m = menu ? menu->menu : NULL;
    if (!m || !m->n)
        return NULL;
    obj = (short)(obj % m->n);
    AxControl *c = m->ctl[obj];
    return c && c->kind == AX_MENUITEM && m->t[obj].ob_type != G_BOX ? c : NULL;
}

static void item_click(AxControl *c)
{
    if (!c || !c->enabled || sep(c) || c->nkids)
        return;
    ax_fire(c, EV_CLICK);
}

/* MN_SELECTED: the bar's item chosen */
void ax_menu_selected(short title, short item)
{
    AxControl *form = g_bar_form;
    if (!form || !form->f->menu)
        return;
    AxControl *menu = form->f->menu;
    struct menutree *m = menu->menu;
    if (m && m->t && title > 0 && title < m->n)
        menu_tnormal(m->t, title, 1);
    short o = m && m->n ? (short)(item % m->n) : -1;
    if (m && o > 0 && o == m->prog_about) {         /* the program's menu: About, Quit */
        char s[160];
        snprintf(s, sizeof(s), "%s\n\nAESXCL", prog_name());
        if (ax_tracing())
            ax_trace("menu program about");
        ax_show_message(s);
        return;
    }
    if (m && o > 0 && o == m->prog_quit) {
        if (ax_tracing())
            ax_trace("menu program quit");
        AxControl *mf = ax_main_form();
        if (mf)
            ax_close(mf);
        return;
    }
    item_click(ax_menu_item_of(menu, item));
}

void ax_set_menu(AxControl *form, AxControl *menu)
{
    if (!form || form->kind != AX_FORM)
        return;
    form->f->menu = menu && menu->kind == AX_MAINMENU ? menu : NULL;
    if (form->f->whandle || g_bar_form == form)
        ax_menu_bar_show(form);
}

AxControl *ax_menu(const AxControl *form) { return form && form->f ? form->f->menu : NULL; }

void ax_set_popup_menu(AxControl *c, AxControl *popup)
{
    if (c)
        c->popup = popup && popup->kind == AX_POPUPMENU ? popup : NULL;
}

AxControl *ax_popup_menu(const AxControl *c) { return c ? c->popup : NULL; }

/* a bar's menu shown as a pop-up: its own tree gone, the bar's made again (the items are its objects) */
static void popup_done(AxControl *menu)
{
    tree_free(menu->menu);
    free(menu->menu);
    menu->menu = NULL;
    ax_menu_changed(menu);
}

void ax_popup(AxControl *menu, int x, int y)
{
    int own = menu && menu->kind == AX_MENUITEM && menu->nkids;     /* (A13 V3) a menu of the bar's: its items */
    if (!menu || (menu->kind != AX_POPUPMENU && !own))
        return;
    ax_fire(menu, EV_POPUP);
    build_popup(menu);
    struct menutree *m = menu->menu;
    if (!m || m->n < 2 || m->t[1].ob_head == NIL) {
        if (own)
            popup_done(menu);
        return;
    }
    MENU in = { m->t, 1, m->t[1].ob_head, 0, 0 }, out;
    memset(&out, 0, sizeof(out));
    if (ax_tracing()) {
        /* (A7b) its items by place (a test's pick:N, 0 the first) and where they will be: the box with its first item
         * at x, y, kept on the screen below the bar -- as the AES's menu_popup puts it (GemX's menu.c) */
        short sx, sy, sw, sh, bx, by, fx, fy;
        wind_get(0, WF_CURRXYWH, &sx, &sy, &sw, &sh);
        objc_offset(m->t, 1, &bx, &by);
        objc_offset(m->t, in.mn_item, &fx, &fy);
        int nx = x - (fx - bx), ny = y - (fy - by), bw = m->t[1].ob_width, bh = m->t[1].ob_height;
        if (nx + bw > sx + sw)
            nx = sx + sw - bw;
        if (ny + bh > sy + sh)
            ny = sy + sh - bh;
        nx = nx < 0 ? 0 : nx, ny = ny < BAR_H ? BAR_H : ny;
        int k = 0;
        for (short o = m->t[1].ob_head; o != NIL && o != 1; o = m->t[o].ob_next, k++) {
            AxControl *it = m->ctl[o];
            ax_trace("popup item %d %s at %d,%d %dx%d", k, ax_trace_q(it ? it->shown : ""), nx + m->t[o].ob_x,
                     ny + m->t[o].ob_y, m->t[o].ob_width, m->t[o].ob_height);
        }
    }
    AxControl *hit = NULL;
#ifdef _WIN32
    g_popup_menu = menu, aesw_menu_more = menu_more;
#endif
    if (menu_popup(&in, (short)x, (short)y, &out) && out.mn_tree == m->t)
        hit = ax_menu_item_of(menu, out.mn_item);
#ifdef _WIN32
    g_popup_menu = NULL;
#endif
    if (own)
        popup_done(menu);
    item_click(hit);
}

/* (A13 V3) at a place of an open form's client area; x or y NULL: where the pointer is */
void ax_popup_form(AxControl *menu, AxControl *form, const int *x, const int *y)
{
    short mx, my, mb, ks, wx, wy, ww, wh, h = form ? ax_window(form) : 0;
    if (!h)
        return;
    graf_mkstate(&mx, &my, &mb, &ks);
    wind_get(h, WF_WORKXYWH, &wx, &wy, &ww, &wh);
    ax_popup(menu, x ? wx + *x : mx, y ? wy + *y : my);
}

/* ---- shortcuts --------------------------------------------------------------------------------------------- */

static const struct { const char *name; unsigned char scan; } keys[] = {
    { "F1", 0x3B }, { "F2", 0x3C }, { "F3", 0x3D }, { "F4", 0x3E }, { "F5", 0x3F }, { "F6", 0x40 }, { "F7", 0x41 },
    { "F8", 0x42 }, { "F9", 0x43 }, { "F10", 0x44 }, { "F11", 0x57 }, { "F12", 0x58 }, { "Del", 0x53 },
    { "Delete", 0x53 }, { "Ins", 0x52 }, { "Insert", 0x52 }, { "Esc", 0x01 }, { "Enter", 0x1C }, { "Home", 0x47 },
    { "End", 0x4F }, { "PgUp", 0x49 }, { "PgDn", 0x51 }, { "Up", 0x48 }, { "Down", 0x50 }, { "Left", 0x4B },
    { "Right", 0x4D }, { "Tab", 0x0F }, { "BkSp", 0x0E }, { "Space", 0x39 },
};

static int ieq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
    return !*a && !*b;
}

void ax_set_short_cut(AxControl *c, const char *s)
{
    if (!c)
        return;
    ax_action_own(c, AXO_SHORTCUT);
    free(c->shortcut);
    c->shortcut = ax_strdup(s ? s : "");
    c->sc_key = 0, c->sc_ks = 0;
    char buf[64];
    snprintf(buf, sizeof(buf), "%s", c->shortcut);
    char *p = buf;
    for (;;) {                              /* "Ctrl+Shift+X": the modifiers, then the key */
        char *plus = strchr(p, '+');
        if (!plus || !plus[1])
            break;
        *plus = 0;
        if (ieq(p, "Ctrl"))
            c->sc_ks |= AX_SSCTRL;
        else if (ieq(p, "Shift"))
            c->sc_ks |= AX_SSSHIFT;
        else if (ieq(p, "Alt"))
            c->sc_ks |= AX_SSALT;
        p = plus + 1;
    }
    for (size_t k = 0; k < sizeof(keys) / sizeof(keys[0]); k++)
        if (ieq(p, keys[k].name))
            c->sc_key = (uint16_t)(keys[k].scan << 8);
    if (!c->sc_key && p[0] && !p[1])
        c->sc_key = (uint16_t)tolower((unsigned char)p[0]);
    if (c->kind == AX_ACTION)
        ax_action_changed(c);
    ax_menu_changed(c);
}

const char *ax_short_cut(const AxControl *c)
{
    return c && c->shortcut ? c->shortcut : "";
}

int ax_radio_item(const AxControl *c) { return c && c->radio; }

void ax_set_radio_item(AxControl *c, int on)
{
    if (c && c->radio != (on != 0)) {
        c->radio = on != 0;
        ax_menu_changed(c);
    }
}

static int matches(const AxControl *c, uint16_t key, int ks)
{
    if (!c->sc_key)
        return 0;
    int want = c->sc_ks, have = ks & (AX_SSCTRL | AX_SSALT | AX_SSSHIFT);
    if ((want & AX_SSSHIFT) != (have & AX_SSSHIFT ? AX_SSSHIFT : 0) && (want & AX_SSSHIFT))
        return 0;
    if (((want & AX_SSCTRL) != 0) != ((have & AX_SSCTRL) != 0) || ((want & AX_SSALT) != 0) != ((have & AX_SSALT) != 0))
        return 0;
    if (!(want & AX_SSSHIFT) && (have & AX_SSSHIFT) && (c->sc_key >> 8))
        return 0;
    if (c->sc_key >> 8)                     /* a key by its scan code */
        return (key >> 8) == (c->sc_key >> 8);
    int a = key & 0xFF, letter = c->sc_key & 0xFF;
    if ((want & AX_SSCTRL) && letter >= 'a' && letter <= 'z')
        return a == letter - 'a' + 1 || tolower(a) == letter;     /* Ctrl's letters come as control characters */
    return tolower(a) == letter;
}

int ax_shortcut_matches(const AxControl *c, uint16_t key, int ks)
{
    return matches(c, key, ks);
}

static AxControl *find_key(AxControl *p, uint16_t key, int ks)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (!c->enabled || !c->visible)
            continue;
        if (c->kind == AX_MENUITEM && !c->nkids && matches(c, key, ks))
            return c;
        AxControl *in = c->nkids ? find_key(c, key, ks) : NULL;
        if (in)
            return in;
    }
    return NULL;
}

int ax_menu_key(AxControl *form, uint16_t key, int ks)
{
    if (!form)
        return 0;
    /* the form's main menu, then its pop-up menus (the VCL's IsShortCut) */
    AxControl *hit = form->f->menu ? find_key(form->f->menu, key, ks) : NULL;
    for (int i = 0; !hit && i < form->nkids; i++)
        if (form->kids[i]->kind == AX_POPUPMENU)
            hit = find_key(form->kids[i], key, ks);
    if (!hit)
        return 0;
    item_click(hit);
    return 1;
}
