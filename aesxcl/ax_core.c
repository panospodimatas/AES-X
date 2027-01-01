/* AESXCL: the controls -- made, freed, their properties, their places (Align, Anchors) and their objects.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * A form's controls are one AES object tree, built again when controls come or go (ax_tree_build) and kept in
 * step with the properties (ax_obj_sync).  Which object each kind is:
 *   form         the root: a G_BOX, hollow (the theme's paper), the window's work area
 *   label        G_TEXT (its alignment), or MagiC's styled G_STRING when its shortcut is underlined
 *   button       G_BUTTON, SELECTABLE | EXIT, DEFAULT for the default button; its shortcut MagiC's
 *   check box    MagiC's styled G_BUTTON (WHITEBAK, ob_state's high byte 0x80 | the shortcut); SELECTED is
 *                checked, SELECTED | CROSSED grayed (GemX's)
 *   radio button the same with RBUTTON
 *   edit         the AES's editor object (G_EDIT) in one line with a field's frame (aesx_edit.h)
 *   panel        G_BOXTEXT, its caption in the middle; its bevel the AES's 3D (FL3DBAK, SELECTED lowered)
 *   group box    MagiC's styled G_BUTTON frame (0xFE)
 * The AES draws them, in the system's look (on Windows, look_win.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"

AxControl *ax_forms[64];
int ax_nforms;

#define str_dup ax_strdup

char *ax_strdup(const char *s)
{
    s = s ? s : "";
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    memcpy(d, s, n);
    return d;
}

/* ---- the UI font -------------------------------------------------------------------------------------------- */

short ax_ui_font(short *points)
{
    static short id = -1;
    const struct theme *t = look();
    if (points)
        *points = (short)(t->font[TF_UI].points > 0 ? t->font[TF_UI].points : 10);
    if (id >= 0)
        return id;
    short vh = aes_screen_handle();
    id = 1;
    short n = (short)(1 + vst_load_fonts(vh, 0));
    for (short k = 2; k <= n; k++) {
        char name[64] = "";
        short f = vqt_name(vh, k, name);
        if (!strcmp(name, t->font[TF_UI].family)) {
            id = f;
            break;
        }
    }
    return id;
}

static void ui_font_on(short vh)
{
    short pts, cw, ch, bw, bh, ha, va;
    vst_font(vh, ax_ui_font(&pts));
    vst_point(vh, pts, &cw, &ch, &bw, &bh);
    vst_effects(vh, 0);
    vst_alignment(vh, 0, 5, &ha, &va);
}

int ax_line_height(void)
{
    static int h;
    if (!h) {
        short vh = aes_screen_handle(), ext[8];
        ui_font_on(vh);
        vqt_extent(vh, "Ag", ext);
        h = ext[5] - ext[1];
        if (h <= 0)
            h = 16;
        vst_font(vh, 1);
    }
    return h;
}

int ax_text_width(const char *s)
{
    short vh = aes_screen_handle(), ext[8];
    ui_font_on(vh);
    vqt_extent(vh, (char *)s, ext);
    vst_font(vh, 1);
    return ext[2] - ext[0];
}

/* ---- captions: the '&' --------------------------------------------------------------------------------------- */

static void parse_caption(AxControl *c)
{
    const char *s = c->caption;
    size_t n = strlen(s);
    free(c->shown);
    c->shown = malloc(n + 1);
    c->ul = -1;
    c->accel = 0;
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '&' && c->kind != AX_FORM && c->kind != AX_EDIT && ax_more(c, AM_SHOWACCEL)) {
            if (s[i + 1] == '&') {
                c->shown[k++] = '&';
                i++;
            } else if (s[i + 1] && c->ul < 0) {
                c->ul = (int)k;
                unsigned char a = (unsigned char)s[i + 1];
                c->accel = a < 0x80 ? (unsigned)tolower(a) : 0;
            }
            continue;
        }
        c->shown[k++] = s[i];
    }
    c->shown[k] = 0;
}

void ax_caption_again(AxControl *c)
{
    if (c->caption)
        parse_caption(c);
}

/* ---- made, freed ------------------------------------------------------------------------------------------- */

static void add_kid(AxControl *p, AxControl *c)
{
    if (p->nkids == p->capkids) {
        p->capkids = p->capkids ? p->capkids * 2 : 8;
        p->kids = realloc(p->kids, (size_t)p->capkids * sizeof(*p->kids));
    }
    p->kids[p->nkids++] = c;
    if (p->flow)
        ax_flow_added(p, c);
}

AxControl *ax_create(AxKind kind, AxControl *parent, const char *name)
{
    if ((kind == AX_FORM) != (parent == NULL))
        return NULL;
    if (kind == AX_ACTION) {                /* an action list's */
        if (parent->kind != AX_ACTIONLIST)
            return NULL;
    } else if (kind == AX_MENUITEM) {       /* a menu's, or another item's */
        if (parent->kind != AX_MAINMENU && parent->kind != AX_POPUPMENU && parent->kind != AX_MENUITEM)
            return NULL;
    } else if (AX_NONVISUAL(kind)) {        /* a timer, a menu: the form's */
        parent = parent->form;
    } else if (kind == AX_TOOLBUTTON) {     /* a tool bar's */
        if (parent->kind != AX_TOOLBAR)
            return NULL;
    } else if (kind == AX_TABSHEET) {       /* a page control's page, and nothing else's */
        if (parent->kind != AX_PAGECONTROL)
            return NULL;
    } else if (parent && parent->kind != AX_FORM && parent->kind != AX_PANEL && parent->kind != AX_GROUPBOX &&
               parent->kind != AX_TABSHEET && parent->kind != AX_TABCONTROL && parent->kind != AX_TOOLBAR && !ax_itemx_inside) {
        return NULL;                        /* only these hold controls (a page control holds pages) */
    }
    if (kind == AX_FORM && ax_nforms >= 64)
        return NULL;
    AxControl *c = calloc(1, sizeof(*c));
    c->kind = kind;
    snprintf(c->name, sizeof(c->name), "%s", name ? name : "");
    c->parent = parent;
    c->form = parent ? parent->form : c;
    c->enabled = c->visible = 1;
    c->obj = -1;
    c->rsc_obj = -1;
    c->base_w = c->base_h = -1;
    c->image_index = kind == AX_TABSHEET ? 0 : -1;  /* (a TTabSheet's is 0 in Delphi, every other's none) */
    c->anchors = AX_AKLEFT | AX_AKTOP;
    c->font_color = c->back_color = AX_CLNONE;  /* (A6b: the theme's) */
    c->caption = str_dup("");
    parse_caption(c);
    switch (kind) {
    case AX_FORM:
        c->width = 640, c->height = 480;
        c->visible = 0;
        c->f = calloc(1, sizeof(*c->f));
        c->f->exit_obj = -1;
        c->f->border_style = AX_BSSIZEABLE;
        c->f->position = AX_PODEFAULTPOSONLY;
        ax_forms[ax_nforms++] = c;
        break;
    case AX_LABEL:
        c->auto_size = 1;
        c->width = 0, c->height = ax_line_height();
        break;
    case AX_BUTTON:
        c->width = 75, c->height = 25, c->tab_stop = 1;
        break;
    case AX_EDIT:
        c->width = 121, c->height = 23, c->tab_stop = 1;
        c->ebuf = calloc(1, AX_EDIT_ROOM);
        break;
    case AX_CHECKBOX:
        c->width = 97, c->height = 17, c->tab_stop = 1, c->alignment = AX_TARIGHTJUSTIFY;
        break;
    case AX_RADIOBUTTON:
        c->width = 113, c->height = 17, c->tab_stop = 1, c->alignment = AX_TARIGHTJUSTIFY;
        break;
    case AX_PANEL:
        c->width = 185, c->height = 41;
        c->bevel_outer = AX_BVRAISED;
        c->alignment = AX_TACENTER;
        break;
    case AX_GROUPBOX:
        c->width = 185, c->height = 105;
        break;
    case AX_TIMER:
        c->interval = 1000;
        c->due = 0;
        break;
    default:
        break;
    }
    c->cls = ax_class_of(kind);
    if (c->cls && c->cls->init)
        c->cls->init(c);
    if (kind >= AX_OPENDIALOG)              /* a dialog's, an image list's, an action's own state (A3d) */
        ax_nonvisual_init(c);
    if (parent) {
        c->tab_order = parent->nkids;
        add_kid(parent, c);
        if (AX_NONVISUAL(kind)) {
            if (kind == AX_MENUITEM)
                ax_menu_changed(c);
        } else {
            c->form->f->dirty = 1;
            ax_changed(c);
        }
    }
    return c;
}

static void (*g_free_hook)(AxControl *c);

void ax_on_free(void (*fn)(AxControl *c)) { g_free_hook = fn; }

static void free_one(AxControl *c)
{
    for (int i = 0; i < c->nkids; i++)
        free_one(c->kids[i]);
    if (g_free_hook)
        g_free_hook(c);
    if (c->kind == AX_ACTION)
        ax_action_gone(c);
    ax_nat_drop(c);
    if (c->cls && c->cls->fini)
        c->cls->fini(c);
    if (c->kind >= AX_OPENDIALOG)
        ax_nonvisual_fini(c);
    ax_menu_free(c);
    ax_kept_free(c);
    ax_itemx_free(c);
    free(c->hot);
    ax_flow_free(c);
    ax_flow_gone(NULL, c);
    ax_more_free(c);
    ax_cv_release(c->canvas);              /* (freed as its paint ends if it paints now) */
    free(c->hint);
    free(c->hint_text);
    free(c->shortcut);
    free(c->kids);
    if (c->xe)
        edit_delete(c->xe);
    ax_edges_free(c);
    free(c->ebuf);
    free(c->caption);
    free(c->shown);
    free(c->seltext);
    free(c);
}

void ax_free(AxControl *c)
{
    if (!c)
        return;
    AxControl *form = c->form;
    if (c->buddy_label) {                   /* a labelled edit's label goes with it */
        AxControl *l = c->buddy_label;
        c->buddy_label = NULL;
        ax_free(l);
    }
    ax_edges_drop(c);
    ax_hints_forget(c);                     /* (the look's hot and focused controls, if c or within c) */
    if (c->kind == AX_FORM) {
        ax_form_free(c);
        ax_mdi_free(c);
        for (int i = 0; i < ax_nforms; i++)
            if (ax_forms[i] == c) {
                memmove(&ax_forms[i], &ax_forms[i + 1], (size_t)(ax_nforms - i - 1) * sizeof(*ax_forms));
                ax_nforms--;
                break;
            }
        ax_lang_forget(c);
        ax_scroll_free(c);
        free(c->f->tree);
        free(c->f->objctl);
        ax_surface_free(c);
        free(c->f->winitem);
        free(c->f);
        free_one(c);
        return;
    }
    if (form->f->active && (form->f->active == c || ax_form_of(form->f->active) == form)) {
        for (AxControl *a = form->f->active; a; a = a->parent)
            if (a == c) {
                form->f->active = NULL;
                ax_look_focus(NULL);
                break;
            }
    }
    ax_hint_forget(c);                      /* (A6b: its tool tip) */
    for (AxControl *a = form->f->winmenu; a; a = a->parent)
        if (a == c) {                       /* (A13 V7: an MDI form's WindowMenu) */
            form->f->winmenu = NULL, free(form->f->winitem), form->f->winitem = NULL;
            break;
        }
    for (int k = 0; k < 2; k++)             /* (the window's own slider: the window keeps its kind until it closes) */
        if (form->f->wbar[k] == c)
            form->f->wbar[k] = NULL;
    if (form->f->hot)
        for (AxControl *a = form->f->hot; a; a = a->parent)
            if (a == c) {
                form->f->hot = NULL;
                ax_look_hot(NULL);
                break;
            }
    AxControl *p = c->parent;
    for (int i = 0; i < p->nkids; i++)
        if (p->kids[i] == c) {
            memmove(&p->kids[i], &p->kids[i + 1], (size_t)(p->nkids - i - 1) * sizeof(*p->kids));
            p->nkids--;
            if (c->kind == AX_TABSHEET)
                ax_page_gone(p, i);
            break;
        }
    int nonvisual = AX_NONVISUAL(c->kind);
    free_one(c);
    if (nonvisual) {
        if (p->kind == AX_MENUITEM || p->kind == AX_MAINMENU || p->kind == AX_POPUPMENU)
            ax_menu_changed(p);
        return;
    }
    form->f->dirty = 1;
    ax_changed(p);
}

AxKind ax_kind(const AxControl *c) { return c->kind; }
const char *ax_name(const AxControl *c) { return c->name; }

void ax_set_name(AxControl *c, const char *name)
{
    if (c)
        snprintf(c->name, sizeof(c->name), "%s", name ? name : "");
}

static void set_form(AxControl *c, AxControl *form)
{
    c->form = form;
    for (int i = 0; i < c->nkids; i++)
        set_form(c->kids[i], form);
}

/* (A13) a component moved, with what is in it: an action to another list, a menu item to another menu or item, a main
 * menu or an action list to another form; index: its place there, -1 the last.  0: it cannot be there */
int ax_move_component(AxControl *c, AxControl *parent, int index)
{
    AxControl *was = c ? c->parent : NULL;
    if (!was || !parent || !AX_NONVISUAL(c->kind))
        return 0;
    if (c->kind == AX_ACTION ? parent->kind != AX_ACTIONLIST
        : c->kind == AX_MENUITEM ? parent->kind != AX_MAINMENU && parent->kind != AX_POPUPMENU && parent->kind != AX_MENUITEM
                                 : parent->kind != AX_FORM)
        return 0;
    for (const AxControl *p = parent; p; p = p->parent)
        if (p == c)
            return 0;
    for (int i = 0; i < was->nkids; i++)
        if (was->kids[i] == c) {
            memmove(&was->kids[i], &was->kids[i + 1], (size_t)(was->nkids - i - 1) * sizeof(*was->kids));
            was->nkids--;
            break;
        }
    if (c->form->f->menu == c)
        ax_set_menu(c->form, NULL);
    add_kid(parent, c);
    if (index >= 0 && index < parent->nkids - 1) {
        memmove(&parent->kids[index + 1], &parent->kids[index], (size_t)(parent->nkids - 1 - index) * sizeof(*parent->kids));
        parent->kids[index] = c;
    }
    c->parent = parent;
    set_form(c, parent->form);
    if (c->kind == AX_MENUITEM) {
        ax_menu_changed(was);
        ax_menu_changed(c);
    }
    return 1;
}

static int holds(const AxControl *p, AxKind k)        /* may p hold a control of kind k (as ax_create's rules) */
{
    if (AX_NONVISUAL(k))
        return p->kind == AX_FORM;
    if (k == AX_TABSHEET)
        return p->kind == AX_PAGECONTROL;
    if (k == AX_TOOLBUTTON)
        return p->kind == AX_TOOLBAR;
    return p->kind == AX_FORM || p->kind == AX_PANEL || p->kind == AX_GROUPBOX || p->kind == AX_TABSHEET ||
           p->kind == AX_TABCONTROL || p->kind == AX_TOOLBAR;
}

void ax_set_parent(AxControl *c, AxControl *parent)
{
    if (!c || !parent || c->kind == AX_FORM || c->parent == parent || !holds(parent, c->kind))
        return;
    for (AxControl *a = parent; a; a = a->parent)   /* not into itself */
        if (a == c)
            return;
    AxControl *old = c->parent, *oform = c->form;
    if (oform->f->active)                   /* the old form's focus and hover, if they were in it */
        for (AxControl *a = oform->f->active; a; a = a->parent)
            if (a == c) {
                oform->f->active = NULL;
                break;
            }
    if (oform->f->hot)
        for (AxControl *a = oform->f->hot; a; a = a->parent)
            if (a == c) {
                oform->f->hot = NULL;
                break;
            }
    for (int i = 0; i < old->nkids; i++)
        if (old->kids[i] == c) {
            memmove(&old->kids[i], &old->kids[i + 1], (size_t)(old->nkids - i - 1) * sizeof(*old->kids));
            old->nkids--;
            if (old->flow)
                ax_flow_gone(old, c);
            if (c->kind == AX_TABSHEET)
                ax_page_gone(old, i);
            break;
        }
    c->parent = parent;
    c->tab_order = parent->nkids;
    add_kid(parent, c);
    set_form(c, parent->form);
    ax_edges_parent(c);
    if (c->kind == AX_TABSHEET)
        ax_pages_layout(parent);
    if (AX_NONVISUAL(c->kind))
        return;
    oform->f->dirty = 1;
    parent->form->f->dirty = 1;
    if (oform != parent->form)
        ax_changed(old);
    ax_changed(c);
}
AxControl *ax_parent(const AxControl *c) { return c->parent; }
AxControl *ax_form_of(const AxControl *c) { return c ? c->form : NULL; }
int ax_count(const AxControl *c) { return c->nkids; }
AxControl *ax_control(const AxControl *c, int i) { return i >= 0 && i < c->nkids ? c->kids[i] : NULL; }

AxControl *ax_find(const AxControl *c, const char *name)
{
    if (!c || !name)
        return NULL;
    if (!strcmp(c->name, name))
        return (AxControl *)c;
    for (int i = 0; i < c->nkids; i++) {
        AxControl *f = ax_find(c->kids[i], name);
        if (f)
            return f;
    }
    return NULL;
}

int ax_effectively_enabled(const AxControl *c)
{
    for (; c; c = c->parent)
        if (!c->enabled)
            return 0;
    return 1;
}

int ax_effectively_visible(const AxControl *c)
{
    for (; c; c = c->parent)
        if (!c->visible)
            return 0;
    return 1;
}

/* ---- events -------------------------------------------------------------------------------------------- */

static int g_sizes;                         /* some control, not a form, has an OnResize */

void ax_set_ev(AxControl *c, int ev, void (*fn)(void), void *data)
{
    if (!c)
        return;
    c->ev[ev].fn = fn, c->ev[ev].data = data;
    if (ev == EV_RESIZE && fn && c->kind != AX_FORM) {
        int open = c->form && c->form->f->whandle;  /* (it is told of what comes; a form not open yet tells it once) */
        g_sizes = 1;
        c->told_w = open ? c->width : -1, c->told_h = open ? c->height : -1;
    }
}

void ax_on_click(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_CLICK, (void (*)(void))fn, d); }
void ax_on_dbl_click(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_DBLCLICK, (void (*)(void))fn, d); }
void ax_on_change(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_CHANGE, (void (*)(void))fn, d); }
void ax_on_enter(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_ENTER, (void (*)(void))fn, d); }
void ax_on_exit(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_EXIT, (void (*)(void))fn, d); }
void ax_on_key_press(AxControl *c, AxKeyPressEvent fn, void *d) { ax_set_ev(c, EV_KEYPRESS, (void (*)(void))fn, d); }
void ax_on_key_down(AxControl *c, AxKeyEvent fn, void *d) { ax_set_ev(c, EV_KEYDOWN, (void (*)(void))fn, d); }
void ax_on_key_up(AxControl *c, AxKeyEvent fn, void *d) { ax_set_ev(c, EV_KEYUP, (void (*)(void))fn, d); }
void ax_on_activate(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_ACTIVATE, (void (*)(void))fn, d); }
void ax_on_deactivate(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_DEACTIVATE, (void (*)(void))fn, d); }
void ax_on_resize(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_RESIZE, (void (*)(void))fn, d); }
void ax_on_show(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_SHOW, (void (*)(void))fn, d); }
void ax_on_hide(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_HIDE, (void (*)(void))fn, d); }
void ax_on_close(AxControl *c, AxCloseEvent fn, void *d) { ax_set_ev(c, EV_CLOSE, (void (*)(void))fn, d); }
void ax_on_close_query(AxControl *c, AxCloseQueryEvent fn, void *d) { ax_set_ev(c, EV_CLOSEQUERY, (void (*)(void))fn, d); }
void ax_on_timer(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_TIMER, (void (*)(void))fn, d); }
void ax_on_select(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_SELECT, (void (*)(void))fn, d); }
void ax_on_drop_down(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_DROPDOWN, (void (*)(void))fn, d); }
void ax_on_close_up(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_CLOSEUP, (void (*)(void))fn, d); }
void ax_on_click_check(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_CLICKCHECK, (void (*)(void))fn, d); }
void ax_on_scroll(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_SCROLL, (void (*)(void))fn, d); }
void ax_on_popup(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_POPUP, (void (*)(void))fn, d); }
void ax_on_changing(AxControl *c, AxChangingEvent fn, void *d) { ax_set_ev(c, EV_CHANGING, (void (*)(void))fn, d); }
void ax_on_constrain(AxControl *c, AxConstrainEvent fn, void *d) { ax_set_ev(c, EV_CONSTRAIN, (void (*)(void))fn, d); }
void ax_on_context_popup(AxControl *c, AxContextEvent fn, void *d) { ax_set_ev(c, EV_CONTEXT, (void (*)(void))fn, d); }
void ax_on_short_cut(AxControl *c, AxShortCutEvent fn, void *d) { ax_set_ev(c, EV_SHORTCUT, (void (*)(void))fn, d); }
void ax_on_drag(AxControl *c, AxDragEvent fn, void *d) { ax_set_ev(c, EV_DRAG, (void (*)(void))fn, d); }
void ax_on_can_resize(AxControl *c, AxCanResizeEvent fn, void *d) { ax_set_ev(c, EV_CANRESIZE, (void (*)(void))fn, d); }
void ax_on_moved(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_MOVED, (void (*)(void))fn, d); }
void ax_on_column_click(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_COLUMNCLICK, (void (*)(void))fn, d); }
void ax_on_section_resize(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_SECTIONRESIZE, (void (*)(void))fn, d); }
void ax_on_expanded(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_EXPANDED, (void (*)(void))fn, d); }
void ax_on_collapsed(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_COLLAPSED, (void (*)(void))fn, d); }
void ax_on_find(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_FIND, (void (*)(void))fn, d); }
void ax_on_replace(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_REPLACE, (void (*)(void))fn, d); }
void ax_on_execute(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_EXECUTE, (void (*)(void))fn, d); }
void ax_on_update(AxControl *c, AxNotifyEvent fn, void *d) { ax_set_ev(c, EV_UPDATE, (void (*)(void))fn, d); }
void ax_fire(AxControl *c, int ev)
{
    if (c && ev == EV_CLICK)
        ax_trace("click %s", ax_trace_name(c));
    if (c && ev == EV_CLICK && c->action && !c->ev[EV_CLICK].fn) {   /* no OnClick of its own: its action */
        ax_action_click(c);
        return;
    }
    if (c && c->ev[ev].fn)
        ((AxNotifyEvent)c->ev[ev].fn)(c, c->ev[ev].data);
}

/* a control whose size its OnResize has not been told, p's own children first to last, each before its children */
static AxControl *untold(AxControl *p)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (c->ev[EV_RESIZE].fn && !AX_NONVISUAL(c->kind) && (c->told_w != c->width || c->told_h != c->height))
            return c;
        if ((c = untold(c)) != NULL)
            return c;
    }
    return NULL;
}

/* The VCL's: with the form open, each control sized by its form, its parent or the program has its OnResize, after
 * all are in their places. A handler may size, make and free controls: the search begins again after each. */
int ax_tell_sizes(AxControl *form)
{
    AxControl *c;
    for (;;) {
        int i = 0;
        while (i < ax_nforms && ax_forms[i] != form)
            i++;
        if (i == ax_nforms || !form->f->whandle)
            return 0;
        if (!g_sizes || !(c = untold(form)))
            return 1;
        c->told_w = c->width, c->told_h = c->height;
        ax_fire(c, EV_RESIZE);
    }
}

/* ---- places: Align and Anchors ----------------------------------------------------------------------------- */

/* the part of a control its children are placed in */
void ax_client_area(const AxControl *c, int *x, int *y, int *w, int *h)
{
    int l = 0, t = 0, r = 0, b = 0;
    if (c->kind == AX_PANEL)
        l = t = r = b = ax_panel_edge(c);
    else if (c->kind == AX_GROUPBOX)
        l = r = b = 2, t = ax_line_height();
    else if (c->kind == AX_TABCONTROL || c->kind == AX_PAGECONTROL)
        ax_tabs_edges(c, &l, &t, &r, &b);
    if (c->more && c->kind != AX_FORM)      /* (Padding) */
        l += c->more->v[AM_PADLEFT], t += c->more->v[AM_PADTOP], r += c->more->v[AM_PADRIGHT], b += c->more->v[AM_PADBOTTOM];
    ax_scroll_bars_room(c, &r, &b);
    *x = l, *y = t;
    *w = c->width - l - r;
    *h = c->height - t - b;
    if (c->kind == AX_FORM) {
        short wx, wy, ww, wh;
        ax_foot_fit((AxControl *)c);
        wind_calc(WC_WORK, ax_foot_kind(c), 0, 0, (short)c->width, (short)c->height, &wx, &wy, &ww, &wh);
        *x = 0, *y = 0, *w = ww, *h = wh;
        int fw, fh;
        if (ax_mdi_frame_size(c, &fw, &fh))     /* (A13 V7: an MDI child's frame is AESXCL's) */
            *w = c->width - fw, *h = c->height - fh;
    }
    if (*w < 0)
        *w = 0;
    if (*h < 0)
        *h = 0;
}

void ax_realign(AxControl *p);

void ax_place(AxControl *c)
{
    if (!c)
        return;
    ax_realign(c);
    for (int i = 0; i < c->nkids; i++)
        if (c->kids[i]->nkids)
            ax_place(c->kids[i]);
}

static int by_top(const void *a, const void *b) { return (*(AxControl *const *)a)->top - (*(AxControl *const *)b)->top; }
static int by_left(const void *a, const void *b) { return (*(AxControl *const *)a)->left - (*(AxControl *const *)b)->left; }

void ax_realign(AxControl *p)
{
    int x, y, w, h;
    ax_scroll_layout(p);
    ax_client_area(p, &x, &y, &w, &h);
    int cw = w, ch = h;                     /* the children's coordinates are the control's, not its client's */
    if (p->kind == AX_PAGECONTROL)          /* its pages: its client, the active one alone shown */
        ax_pages_layout(p);
    for (int i = 0; i < p->nkids; i++)      /* a tool bar's height comes from its buttons, before it is aligned */
        if (p->kids[i]->kind == AX_TOOLBAR)
            ax_toolbar_layout(p->kids[i]);
    if (p->kind == AX_TOOLBAR)
        ax_toolbar_layout(p);
    if (p->variant == VAR_LAYOUT) {         /* a grid layout: its cells, not the anchors and aligns (A5) */
        ax_layout_arrange(p);
        goto kids;
    }
    if (p->flow) {                          /* a flow panel, a grid panel: its own (A13) */
        int fx = x, fy = y, fw = w, fh = h;
        ax_scroll_origin(p, &fx, &fy, &fw, &fh);
        ax_flow_arrange(p, fx, fy, fw, fh);
        goto kids;
    }
    /* Anchors: what the client grew or shrank by since each was placed */
    for (int i = 0; i < p->nkids; i++) {
        AxControl *k = p->kids[i];
        if (k->align != AX_ALNONE || AX_NONVISUAL(k->kind) || k->kind == AX_TABSHEET || p->kind == AX_TOOLBAR)
            continue;
        if (k->base_w >= 0) {
            int dw = cw - k->base_w, dh = ch - k->base_h;
            int al = k->anchors & AX_AKLEFT, ar = k->anchors & AX_AKRIGHT;
            int at = k->anchors & AX_AKTOP, ab = k->anchors & AX_AKBOTTOM;
            if (al && ar)
                k->width += dw;
            else if (ar)
                k->left += dw;
            else if (!al)
                k->left += dw / 2;
            if (at && ab)
                k->height += dh;
            else if (ab)
                k->top += dh;
            else if (!at)
                k->top += dh / 2;
            if (k->width < 0)
                k->width = 0;
            if (k->height < 0)
                k->height = 0;
        }
        k->base_w = cw, k->base_h = ch;
    }
    ax_scroll_origin(p, &x, &y, &w, &h);
    /* Align: top ones from the top, bottom ones from the bottom, left, right, then the client */
    AxControl *list[256];
    int n;
    int l = x, t = y, r = x + w, b = y + h;
    int fr, fb, gap;
    AxControl *foot = p->kind == AX_FORM ? ax_form_foot(p, &fr, &fb, &gap) : NULL;
    if (foot) {                             /* the status bar: under the window's sliders, as wide as the window */
        foot->left = x, foot->width = w + fr - gap, foot->top = b + fb - foot->height;
        b -= foot->height;
    }
    for (int pass = AX_ALTOP; pass <= AX_ALCLIENT; pass++) {
        n = 0;
        for (int i = 0; i < p->nkids && n < 256; i++)
            if (p->kids[i]->align == pass && p->kids[i]->visible && p->kids[i] != foot)
                list[n++] = p->kids[i];
        if (pass == AX_ALTOP || pass == AX_ALBOTTOM)
            qsort(list, (size_t)n, sizeof(*list), by_top);
        else if (pass == AX_ALLEFT || pass == AX_ALRIGHT)
            qsort(list, (size_t)n, sizeof(*list), by_left);
        for (int j = 0; j < n; j++) {
            AxControl *k = list[pass == AX_ALBOTTOM || pass == AX_ALRIGHT ? n - 1 - j : j];
            int ml = 0, mt = 0, mr = 0, mb = 0;     /* AlignWithMargins: its Margins kept free around it */
            if (k->more && k->more->v[AM_WITHMARGINS])
                ml = k->more->v[AM_MARLEFT], mt = k->more->v[AM_MARTOP], mr = k->more->v[AM_MARRIGHT], mb = k->more->v[AM_MARBOTTOM];
            l += ml, t += mt, r -= mr, b -= mb;
            switch (pass) {
            case AX_ALTOP:
                k->left = l, k->top = t, k->width = r - l;
                t += k->height;
                break;
            case AX_ALBOTTOM:
                k->left = l, k->width = r - l, k->top = b - k->height;
                b -= k->height;
                break;
            case AX_ALLEFT:
                k->left = l, k->top = t, k->height = b - t;
                l += k->width;
                break;
            case AX_ALRIGHT:
                k->top = t, k->height = b - t, k->left = r - k->width;
                r -= k->width;
                break;
            case AX_ALCLIENT:
                k->left = l, k->top = t, k->width = r - l, k->height = b - t;
                break;
            }
            l -= pass == AX_ALLEFT ? -mr : ml, t -= pass == AX_ALTOP ? -mb : mt;
            r += pass == AX_ALRIGHT ? -ml : mr, b += pass == AX_ALBOTTOM ? -mt : mb;
            if (k->width < 0)
                k->width = 0;
            if (k->height < 0)
                k->height = 0;
        }
    }
kids:
    for (int i = 0; i < p->nkids; i++)
        if (p->kids[i]->nkids && !AX_NONVISUAL(p->kids[i]->kind))
            ax_realign(p->kids[i]);
}

/* ---- the objects --------------------------------------------------------------------------------------------- */

/* (timers and menus have no object: they are left out of the tree) */
static int count_tree(const AxControl *c)
{
    int n = 1;
    for (int i = 0; i < c->nkids; i++)
        if (!AX_NONVISUAL(c->kids[i]->kind))
            n += count_tree(c->kids[i]);
    return n;
}

static void number(AxControl *c, AxControl **objctl, int *at)
{
    c->obj = (short)*at;
    objctl[(*at)++] = c;
    for (int i = 0; i < c->nkids; i++)
        if (!AX_NONVISUAL(c->kids[i]->kind))
            number(c->kids[i], objctl, at);
}

static void link(AxControl *c, OBJECT *t)
{
    OBJECT *o = &t[c->obj];
    o->ob_head = o->ob_tail = NIL;
    AxControl *prev = NULL;
    for (int i = 0; i < c->nkids; i++) {
        AxControl *k = c->kids[i];
        if (AX_NONVISUAL(k->kind))
            continue;
        if (!prev)
            o->ob_head = k->obj;
        else
            t[prev->obj].ob_next = k->obj;
        o->ob_tail = k->obj;
        t[k->obj].ob_next = c->obj;
        prev = k;
        link(k, t);
    }
}

void ax_tree_build(AxControl *form)
{
    struct ax_form *f = form->f;
    (void)ax_nat_under(form);
    int n = count_tree(form);
    free(f->tree);
    free(f->objctl);
    f->tree = calloc((size_t)n, sizeof(OBJECT));
    f->objctl = calloc((size_t)n, sizeof(AxControl *));
    f->nobj = n;
    int at = 0;
    number(form, f->objctl, &at);
    f->tree[0].ob_next = NIL;
    link(form, f->tree);
    f->tree[n - 1].ob_flags |= OF_LASTOB;
    f->dirty = 0;
    ax_tree_sync(form);
    ax_hints_again(form);
}

void ax_tree_sync(AxControl *form)
{
    struct ax_form *f = form->f;
    if (!f->tree)
        return;
    for (int i = 0; i < f->nobj; i++)
        ax_obj_sync(f->objctl[i]);
}

/* a styled object's state: WHITEBAK, the high byte */
static unsigned short styled(unsigned us)
{
    return (unsigned short)(OS_WHITEBAK | (us << 8));
}

void ax_obj_sync(AxControl *c)
{
    struct ax_form *f = c->form->f;
    if (!f->tree || c->obj < 0)
        return;
    OBJECT *o = &f->tree[c->obj];
    unsigned short last = o->ob_flags & OF_LASTOB;
    unsigned short flags = 0, state = 0;
    if (c->kind != AX_FORM) {
        o->ob_x = (short)c->left, o->ob_y = (short)c->top;
        o->ob_width = (short)c->width, o->ob_height = (short)c->height;
        if (c->edges)
            ax_edges_place(c, o);
    } else {
        int x, y, w, h;
        int fr = 0, fb = 0;
        ax_client_area(c, &x, &y, &w, &h);
        ax_form_foot(c, &fr, &fb, NULL);
        o->ob_width = (short)(w + fr), o->ob_height = (short)(h + fb);
    }
    if (!c->visible)
        flags |= OF_HIDETREE;
    if (!c->enabled && c->kind != AX_FORM)
        state |= OS_DISABLED;
    if (ax_more_drawn(c)) {                 /* (A6b, A13: what the AES's kind does not do, ax_more.c) */
        if (c->kind == AX_BUTTON)
            state |= o->ob_state & OS_SELECTED;
        o->ob_type = G_USERDEF;
        c->ub.ub_code = ax_ud_draw;
        c->ub.ub_parm = (intptr_t)c;
        o->ob_spec.userblk = &c->ub;
        o->ob_flags = (unsigned short)(flags | last);
        o->ob_state = state;
        return;
    }
    switch (c->kind) {
    case AX_FORM:
        o->ob_type = G_BOX;
        o->ob_spec.index = 0x00001100L;     /* no frame, hollow: the theme's paper */
        flags &= (unsigned short)~OF_HIDETREE;
        if (f->surface) {                   /* (A13 V3: something is drawn on it, ax_desc.c) */
            o->ob_type = G_USERDEF;
            c->ub.ub_code = ax_ud_draw;
            c->ub.ub_parm = (intptr_t)c;
            o->ob_spec.userblk = &c->ub;
        }
        break;
    case AX_LABEL:
        if (c->ul >= 0 && c->ul < 16 && c->alignment == AX_TALEFTJUSTIFY) {
            o->ob_type = G_STRING;
            o->ob_spec.free_string = c->shown;
            state |= styled((unsigned)c->ul);
        } else {
            o->ob_type = G_TEXT;
            memset(&c->ted, 0, sizeof(c->ted));
            c->ted.te_ptext = c->shown, c->ted.te_ptmplt = "", c->ted.te_pvalid = "";
            c->ted.te_font = 3;
            c->ted.te_just = (short)(c->alignment == AX_TARIGHTJUSTIFY ? TE_RIGHT : c->alignment == AX_TACENTER ? TE_CNTR : TE_LEFT);
            c->ted.te_color = 0x1100;       /* the ink, transparent */
            c->ted.te_txtlen = (short)(strlen(c->shown) + 1);
            o->ob_spec.tedinfo = &c->ted;
        }
        break;
    case AX_BUTTON: {
        o->ob_type = G_BUTTON;
        o->ob_spec.free_string = c->shown;
        flags |= OF_SELECTABLE | OF_EXIT;
        AxControl *a = f->keys_off ? NULL : f->active;
        /* the default button's ring, unless another button has the focus (Windows's rule) */
        if ((c->is_default && !(a && (a->kind == AX_BUTTON || a->kind == AX_BITBTN) && a != c)) || (a == c))
            flags |= OF_DEFAULT;
        if (c->ul >= 0 && c->ul < 0x80)
            state |= styled((unsigned)c->ul);
        state |= o->ob_state & OS_SELECTED;     /* pressed: the mouse's, kept */
        break;
    }
    case AX_CHECKBOX:
    case AX_RADIOBUTTON:
        o->ob_type = G_BUTTON;
        o->ob_spec.free_string = c->shown;
        flags |= OF_SELECTABLE | (c->kind == AX_RADIOBUTTON ? OF_RBUTTON : 0);
        state |= styled(c->ul >= 0 && c->ul < 0x7F ? 0x80u | (unsigned)c->ul : 0xFFu);
        if (c->checked == AX_CBCHECKED)
            state |= OS_SELECTED;
        else if (c->checked == AX_CBGRAYED)
            state |= OS_SELECTED | OS_CROSSED;
        break;
    case AX_GROUPBOX:
        o->ob_type = G_BUTTON;
        o->ob_spec.free_string = c->shown;
        state |= styled(0xFE);
        break;
    case AX_TABSHEET:                       /* transparent over its page control's pane */
        o->ob_type = G_IBOX;
        o->ob_spec.index = 0;
        break;
    case AX_LISTBOX:
    case AX_CHECKLISTBOX:
    case AX_COMBOBOX:
    case AX_MEMO:
    case AX_SCROLLBAR:
    case AX_TRACKBAR:
    case AX_PROGRESSBAR:
    case AX_UPDOWN:
    case AX_TABCONTROL:
    case AX_PAGECONTROL:
    case AX_STATUSBAR:
    case AX_SPLITTER:
    case AX_BEVEL:
    case AX_HEADERCONTROL:
    case AX_LISTVIEW:
    case AX_TREEVIEW:
    case AX_STRINGGRID:
    case AX_DRAWGRID:
    case AX_PAINTBOX:
    case AX_CODEEDIT:                       /* self-drawn: its class draws it (ax_ud.c) */
    case AX_MONTHCALENDAR:
    case AX_DATETIMEPICKER:
    case AX_COLORBOX:
    case AX_TOOLBAR:
    case AX_TOOLBUTTON:
    case AX_SPEEDBUTTON:
    case AX_BITBTN:
    case AX_IMAGE:
    case AX_SHAPE:                          /* self-drawn: its class draws it (ax_ud.c) */
        o->ob_type = G_USERDEF;
        c->ub.ub_code = ax_ud_draw;
        c->ub.ub_parm = (intptr_t)c;
        o->ob_spec.userblk = &c->ub;
        break;
    case AX_PANEL:
        if (c->cls && c->cls->draw) {       /* (a data bar) */
            o->ob_type = G_USERDEF;
            c->ub.ub_code = ax_ud_draw;
            c->ub.ub_parm = (intptr_t)c;
            o->ob_spec.userblk = &c->ub;
            break;
        }
        o->ob_type = G_BOXTEXT;
        memset(&c->ted, 0, sizeof(c->ted));
        c->ted.te_ptext = c->shown, c->ted.te_ptmplt = "", c->ted.te_pvalid = "";
        c->ted.te_font = 3;
        c->ted.te_just = (short)(c->alignment == AX_TARIGHTJUSTIFY ? TE_RIGHT : c->alignment == AX_TALEFTJUSTIFY ? TE_LEFT : TE_CNTR);
        c->ted.te_color = 0x1100;
        c->ted.te_thickness = 0;
        c->ted.te_txtlen = (short)(strlen(c->shown) + 1);
        if (!ax_more(c, AM_SHOWCAPTION))
            c->ted.te_ptext = "", c->ted.te_txtlen = 1;
        o->ob_spec.tedinfo = &c->ted;
        if (c->bevel_outer == AX_BVRAISED || c->bevel_outer == AX_BVLOWERED)
            flags |= OF_FL3DBAK;
        if (c->bevel_outer == AX_BVLOWERED)
            state |= OS_SELECTED;
        break;
    case AX_EDIT:
        o->ob_type = G_EDIT;
        if (!c->xe)
            c->xe = edit_create();
        o->ob_spec.indirect = c->xe;
        break;
    }
    o->ob_flags = (unsigned short)(flags | last);
    o->ob_state = state;
    if (c->kind == AX_EDIT)
        ax_edit_setup(c);
}

/* the editor object: its buffer (the control's), its mode and font */
void ax_edit_setup(AxControl *c)
{
    OBJECT *t = c->form->f->tree;
    if (!t || c->obj < 0 || !c->xe)
        return;
    if (!c->xe_ready) {
        edit_set_buf(t, c->obj, c->ebuf, AX_EDIT_ROOM);
        ax_edit_font(t, c->obj, c);
        edit_x_set_text(t, c->obj, NULL);
        c->changes = edit_x_changes(t, c->obj);
        c->xe_ready = 1;
        if (c->want_sel || c->want_len)
            ax_sel_apply(c, t, c->obj);
    } else
        ax_edit_font(t, c->obj, c);         /* (A6b: its Font, Color as they are now) */
    edit_x_hint(t, c->obj, c->hint_text);   /* A6b: TextHint, Alignment */
    edit_x_align(t, c->obj, (short)(c->alignment == AX_TACENTER ? 1 : c->alignment == AX_TARIGHTJUSTIFY ? 2 : 0));
    short mode = (short)(EDIT_X_SINGLE | (ax_more(c, AM_BORDER) ? EDIT_X_FRAME : 0));
    if (c->read_only)
        mode |= EDIT_X_READONLY;
    if (!ax_effectively_enabled(c))
        mode |= EDIT_X_DISABLED;
    edit_x_mode(t, c->obj, mode, (long)c->password_char, c->max_length);
}

/* ---- a property changed ---------------------------------------------------------------------------------------- */

static void auto_size(AxControl *c)
{
    if (c->kind == AX_LABEL && c->auto_size && c->word_wrap)   /* (the VCL's: its width kept, its height its lines') */
        c->height = ax_label_wrap_height(c);
    else if (c->kind == AX_LABEL && c->auto_size) {
        c->width = ax_text_width_of(c, c->shown);
        c->height = ax_line_height_of(c);
    }
}

/* a font changed (A6b): the labels that use it sized again (the control's, its children's with ParentFont) */
void ax_font_applied(AxControl *c)
{
    auto_size(c);
    const struct ax_class *k = c->cls ? c->cls : ax_class_of(c->kind);
    if (k && k->font)
        k->font(c);
    for (int i = 0; i < c->nkids; i++)
        if (!c->kids[i]->own_font)
            ax_font_applied(c->kids[i]);
}

void ax_changed(AxControl *c)
{
    AxControl *form = c->form;
    if (AX_NONVISUAL(c->kind)) {            /* a menu's tree again; an action's controls; a timer: nothing */
        if (c->kind == AX_ACTION)
            ax_action_changed(c);
        else
            ax_menu_changed(c);
        return;
    }
    auto_size(c);
    if (!form->f->tree && !form->f->whandle) {
        ax_flow_again(c->parent);           /* (its place is known before its form shows) */
        return;
    }
    ax_realign(form);
    if (form->f->dirty)
        ax_tree_build(form);
    else
        ax_tree_sync(form);
    if (form->f->whandle) {
        ax_form_paint(form, NULL);
        ax_tell_sizes(form);
    }
}

/* ---- the common properties ---------------------------------------------------------------------------------- */

static void parent_base(AxControl *c)
{
    if (c->parent) {
        int x, y, w, h;
        ax_client_area(c->parent, &x, &y, &w, &h);
        c->base_w = w, c->base_h = h;
    }
}

void ax_set_bounds(AxControl *c, int l, int t, int w, int h)
{
    if (c->more || c->ev[EV_CONSTRAIN].fn)
        ax_constrain(c, &w, &h);
    c->left = l, c->top = t, c->width = w < 0 ? 0 : w, c->height = h < 0 ? 0 : h;
    if (c->kind == AX_LABEL && c->auto_size)
        c->auto_size = 0, auto_size(c), c->auto_size = 1;      /* (a label's size is its text's) */
    parent_base(c);
    if (c->parent && c->parent->flow)
        ax_flow_sized(c);
    if (c->kind == AX_FORM && c->f->whandle) {
        wind_set(c->f->whandle, WF_CURRXYWH, (short)l, (short)t, (short)c->width, (short)c->height);
        ax_form_place_root(c);
    }
    if (c->variant)
        ax_desc_moved(c);                   /* a composite's parts with it (ax_desc.c) */
    ax_changed(c);
}

void ax_set_left(AxControl *c, int v) { ax_set_bounds(c, v, c->top, c->width, c->height); }
void ax_set_top(AxControl *c, int v) { ax_set_bounds(c, c->left, v, c->width, c->height); }
void ax_set_width(AxControl *c, int v) { ax_set_bounds(c, c->left, c->top, v, c->height); }
void ax_set_height(AxControl *c, int v) { ax_set_bounds(c, c->left, c->top, c->width, v); }
int ax_left(const AxControl *c) { return c->left; }
int ax_top(const AxControl *c) { return c->top; }
int ax_width(const AxControl *c) { return c->width; }
int ax_height(const AxControl *c) { return c->height; }

void ax_set_client_size(AxControl *c, int w, int h)
{
    int x, y, cw, ch;
    ax_client_area(c, &x, &y, &cw, &ch);
    ax_set_bounds(c, c->left, c->top, c->width + (w - cw), c->height + (h - ch));
    if (c->kind == AX_FORM)
        c->f->cs_w = c->width, c->f->cs_h = c->height, c->f->cs_foot = ax_foot_has_sizer(c);
}

int ax_client_width(const AxControl *c)
{
    int x, y, w, h;
    ax_client_area(c, &x, &y, &w, &h);
    return w;
}

int ax_client_height(const AxControl *c)
{
    int x, y, w, h;
    ax_client_area(c, &x, &y, &w, &h);
    return h;
}

void ax_set_align(AxControl *c, int a) { c->align = a; ax_changed(c); }
int ax_align(const AxControl *c) { return c->align; }
void ax_set_anchors(AxControl *c, int a) { c->anchors = a; parent_base(c); }
int ax_anchors(const AxControl *c) { return c->anchors; }

void ax_set_caption(AxControl *c, const char *s)
{
    if (c->kind == AX_EDIT || c->kind == AX_MEMO || c->kind == AX_COMBOBOX || (c->cls && c->cls->set_text)) {
        ax_set_text(c, s);
        return;
    }
    ax_action_own(c, AXO_CAPTION);
    free(c->caption);
    c->caption = str_dup(s);
    parse_caption(c);
    if (c->kind == AX_FORM && c->f->whandle)
        wind_set_str(c->f->whandle, WF_NAME, c->caption);
    ax_changed(c);
}

const char *ax_caption(const AxControl *c)
{
    if (c->kind == AX_COMBOBOX || c->kind == AX_COLORBOX)
        return ax_combo_text((AxControl *)c);
    if (c->cls && c->cls->get_text)
        return c->cls->get_text((AxControl *)c);
    return c->kind == AX_EDIT || c->kind == AX_MEMO ? c->ebuf : c->caption;
}

void ax_set_text(AxControl *c, const char *s)
{
    ax_undo_drop(c);
    if (c->kind == AX_MEMO) {
        ax_memo_set_text(c, s);
        return;
    }
    if (c->kind == AX_COMBOBOX || c->kind == AX_COLORBOX) {
        ax_combo_set_text(c, s ? s : "");
        return;
    }
    if (c->cls && c->cls->set_text) {
        c->cls->set_text(c, s ? s : "");
        return;
    }
    if (c->kind != AX_EDIT) {
        ax_set_caption(c, s);
        return;
    }
    s = s ? s : "";
    OBJECT *t = c->form->f->tree;
    if (t && c->xe_ready) {
        edit_x_set_text(t, c->obj, s);
        c->changes = edit_x_changes(t, c->obj);
    } else {
        snprintf(c->ebuf, AX_EDIT_ROOM, "%s", s);
        c->want_sel = c->want_len = 0;
    }
    ax_case_fix(c);
    ax_invalidate(c);
    ax_fire(c, EV_CHANGE);                  /* the VCL's: OnChange when the program sets Text too */
}

const char *ax_text(const AxControl *c)
{
    return ax_caption(c);
}

void ax_set_enabled(AxControl *c, int on)
{
    ax_action_own(c, AXO_ENABLED);
    c->enabled = on != 0;
    AxControl *form = c->form;
    if (!on && form->f->active)
        for (AxControl *a = form->f->active; a; a = a->parent)
            if (a == c) {
                ax_focus_to(form, NULL, 0);
                break;
            }
    if (form->f->tree)
        ax_tree_sync(form);                 /* the edit fields inside see it */
    ax_changed(c);
}

int ax_enabled(const AxControl *c) { return c->enabled; }

void ax_set_visible(AxControl *c, int on)
{
    if (c->kind == AX_FORM) {
        if (on)
            ax_show(c);
        else
            ax_hide(c);
        return;
    }
    ax_action_own(c, AXO_VISIBLE);
    c->visible = on != 0;
    AxControl *form = c->form;
    if (!on && form->f->active)
        for (AxControl *a = form->f->active; a; a = a->parent)
            if (a == c) {
                ax_focus_to(form, NULL, 0);
                break;
            }
    ax_changed(c);
}

int ax_visible(const AxControl *c) { return c->visible; }
void ax_set_tab_order(AxControl *c, int order) { c->tab_order = order; }
int ax_tab_order(const AxControl *c) { return c->tab_order; }
void ax_set_tab_stop(AxControl *c, int on) { c->tab_stop = on != 0; }
int ax_tab_stop(const AxControl *c) { return c->tab_stop; }
void ax_set_tag(AxControl *c, intptr_t tag) { c->tag = tag; }
intptr_t ax_tag(const AxControl *c) { return c->tag; }
/* (a form's own: its OnPaint too, as the VCL's Repaint and VB6's Refresh) */
void ax_repaint(AxControl *c)
{
    ax_invalidate(c);
    if (c && c->kind == AX_FORM && c->f->whandle)
        ax_form_onpaint(c);
}

/* ---- a button --------------------------------------------------------------------------------------------- */

static void undefault(AxControl *p, AxControl *keep)
{
    if (p != keep)
        p->is_default = 0;
    for (int i = 0; i < p->nkids; i++)
        undefault(p->kids[i], keep);
}

void ax_set_default(AxControl *c, int on)
{
    if (c->kind == AX_MENUITEM) {           /* one in a menu: shown bold where the system does (Windows) */
        for (int i = 0; on && c->parent && i < c->parent->nkids; i++)
            c->parent->kids[i]->menu_default = 0;
        c->menu_default = on != 0;
        ax_menu_changed(c);
        return;
    }
    if (on)                                 /* one default button in a form */
        undefault(c->form, c);
    c->is_default = on != 0;
    ax_changed(c);
}

int ax_default(const AxControl *c) { return c->kind == AX_MENUITEM ? c->menu_default : c->is_default; }
void ax_set_cancel(AxControl *c, int on) { c->is_cancel = on != 0; }
int ax_cancel(const AxControl *c) { return c->is_cancel; }
void ax_set_modal_result(AxControl *c, int mr) { c->modal_result = mr; }
int ax_modal_result(const AxControl *c) { return c->modal_result; }
void ax_click(AxControl *c) { ax_do_click(c); }

/* ---- a check box, a radio button ------------------------------------------------------------------------------ */

void ax_set_state(AxControl *c, int st)
{
    if (st == c->checked)
        return;
    c->checked = st;
    if (c->kind == AX_ACTION) {             /* an action: its controls checked so; no OnExecute */
        ax_action_changed(c);
        return;
    }
    if (c->kind == AX_MENUITEM) {           /* a menu item: shown checked, no OnClick; a radio item's group */
        if (c->radio && st)
            for (int i = 0; i < c->parent->nkids; i++) {
                AxControl *o = c->parent->kids[i];
                if (o != c && o->radio)
                    o->checked = 0;
            }
        ax_menu_changed(c);
        return;
    }
    if (c->kind == AX_RADIOBUTTON && st == AX_CBCHECKED) {     /* the others in its parent let go */
        for (int i = 0; i < c->parent->nkids; i++) {
            AxControl *o = c->parent->kids[i];
            if (o != c && o->kind == AX_RADIOBUTTON && o->checked) {
                o->checked = AX_CBUNCHECKED;
                ax_obj_sync(o);
                ax_invalidate(o);
            }
        }
    }
    ax_obj_sync(c);
    ax_invalidate(c);
    if (c != ax_no_click)
        ax_fire(c, EV_CLICK);               /* the VCL's: setting Checked clicks */
}

void ax_set_checked(AxControl *c, int on) { ax_set_state(c, on ? AX_CBCHECKED : AX_CBUNCHECKED); }
int ax_checked(const AxControl *c) { return c->checked == AX_CBCHECKED; }
int ax_state(const AxControl *c) { return c->checked; }
void ax_set_allow_grayed(AxControl *c, int on) { c->allow_grayed = on != 0; }
int ax_allow_grayed(const AxControl *c) { return c->allow_grayed; }

/* ---- an edit field -------------------------------------------------------------------------------------------- */

/* the editor object of an edit field (its object in the form's tree), a memo or a combo box (its own tree's object 0) */
static OBJECT *edit_tree(AxControl *c, short *obj)
{
    *obj = 0;
    if (c->kind == AX_MEMO)
        return ax_memo_tree(c);
    if (c->kind == AX_COMBOBOX)
        return ax_combo_tree(c);
    *obj = c->obj;
    OBJECT *t = c->kind == AX_EDIT ? c->form->f->tree : NULL;
    return t && c->xe_ready ? t : NULL;
}

static char *edit_buf(AxControl *c)
{
    return c->kind == AX_COMBOBOX ? ax_combo_buf(c) : c->ebuf;
}

void ax_set_read_only(AxControl *c, int on)
{
    const struct ax_edit_ops *e = AX_EDIT_OPS(c);
    c->read_only = on != 0;
    if (e)
        e->edit(c, AXE_READONLY, on != 0);
    else
        ax_changed(c);
}
int ax_read_only(const AxControl *c) { return c->read_only; }
void ax_set_max_length(AxControl *c, int n) { c->max_length = n < 0 ? 0 : n; ax_changed(c); }
int ax_max_length(const AxControl *c) { return c->max_length; }
void ax_set_password_char(AxControl *c, uint32_t ch) { c->password_char = ch; ax_changed(c); }
uint32_t ax_password_char(const AxControl *c) { return c->password_char; }

/* characters to bytes and back, in the text */
static long to_byte(const char *s, long chars)
{
    long b = 0;
    for (; s[b] && chars > 0; chars--)
        for (b++; ((unsigned char)s[b] & 0xC0) == 0x80; b++)
            ;
    return b;
}

static int to_chars(const char *s, long bytes)
{
    int n = 0;
    for (long i = 0; i < bytes && s[i]; i++)
        n += ((unsigned char)s[i] & 0xC0) != 0x80;
    return n;
}

/* the selection in characters, from c's editor; before there is one (the form is not open yet) as it will be */
static void get_sel(const AxControl *cc, int *start, int *len)
{
    AxControl *c = (AxControl *)cc;
    short o; OBJECT *t = edit_tree(c, &o);
    char *buf = edit_buf(c);
    const struct ax_edit_ops *e = AX_EDIT_OPS(c);
    *start = *len = 0;
    if (e)
        e->get_sel(c, start, len);
    if (!buf)
        return;
    if (!t) {
        int n = to_chars(buf, (long)strlen(buf));
        *start = c->want_sel < n ? c->want_sel : n;
        *len = c->want_len < n - *start ? c->want_len : n - *start;
        return;
    }
    long bs, es, cur;
    edit_x_get_select(t, o, &bs, &es, &cur);
    *start = to_chars(buf, bs), *len = to_chars(buf, es) - *start;
}

static void set_sel(AxControl *c, int start, int len)
{
    short o; OBJECT *t = edit_tree(c, &o);
    char *buf = edit_buf(c);
    const struct ax_edit_ops *e = AX_EDIT_OPS(c);
    if (e)
        e->set_sel(c, start < 0 ? 0 : start, len < 0 ? 0 : len);
    if (!buf)
        return;
    c->want_sel = start < 0 ? 0 : start, c->want_len = len < 0 ? 0 : len;
    if (t)
        ax_sel_apply(c, t, o);
    ax_invalidate(c);
}

void ax_sel_apply(AxControl *c, OBJECT *t, short o)
{
    char *buf = edit_buf(c);
    if (buf)
        edit_x_select(t, o, to_byte(buf, c->want_sel), to_byte(buf, (long)c->want_sel + c->want_len));
    c->want_sel = c->want_len = 0;
}

void ax_set_sel_start(AxControl *c, int n) { set_sel(c, n, 0); }

int ax_sel_start(const AxControl *c)
{
    int s, n;
    get_sel(c, &s, &n);
    return s;
}

void ax_set_sel_length(AxControl *c, int n)
{
    int s, was;
    get_sel(c, &s, &was);
    set_sel(c, s, n);
}

int ax_sel_length(const AxControl *c)
{
    int s, n;
    get_sel(c, &s, &n);
    return n;
}

void ax_select_all(AxControl *c)
{
    char *buf = edit_buf(c);
    const struct ax_edit_ops *e = AX_EDIT_OPS(c);
    if (e)
        e->edit(c, AXE_SELECTALL, 0);
    if (buf)
        set_sel(c, 0, to_chars(buf, (long)strlen(buf)));
}

const char *ax_sel_text(AxControl *c)
{
    int s, n;
    char *buf = edit_buf(c);
    const struct ax_edit_ops *e = AX_EDIT_OPS(c);
    free(c->seltext);
    c->seltext = NULL;
    if (e)
        c->seltext = e->sel_text(c);
    if (!buf)
        return c->seltext ? c->seltext : "";
    get_sel(c, &s, &n);
    long bs = to_byte(buf, s), es = to_byte(buf, (long)s + n);
    c->seltext = malloc((size_t)(es - bs + 1));
    memcpy(c->seltext, buf + bs, (size_t)(es - bs));
    c->seltext[es - bs] = 0;
    return c->seltext;
}

char *ax_edit_chars(AxControl *c) { return edit_buf(c); }
OBJECT *ax_edit_object(AxControl *c, short *obj) { return edit_tree(c, obj); }

void ax_edit_seen(AxControl *c)
{
    short o; OBJECT *t = edit_tree(c, &o);
    if (t)
        *(c->kind == AX_COMBOBOX ? ax_combo_changes(c) : &c->changes) = edit_x_changes(t, o);
}

void ax_edit_done(AxControl *c)
{
    short o; OBJECT *t = edit_tree(c, &o);
    if (!t)
        return;
    long n = edit_x_changes(t, o), *last = c->kind == AX_COMBOBOX ? ax_combo_changes(c) : &c->changes;
    if (n != *last) {
        *last = n;
        ax_case_fix(c);
        ax_undo_after(c);
        ax_nat_push(c);
        ax_fire(c, EV_CHANGE);
    }
}

/* a character the user typed that the AES cannot */
void ax_type_text(AxControl *c, const char *s)
{
    short o; OBJECT *t = edit_tree(c, &o);
    if (t && !c->read_only) {
        ax_undo_before(c);
        edit_x_insert(t, o, c->form->f->whandle, s);
        ax_edit_done(c);
    }
}

void ax_set_sel_text(AxControl *c, const char *s)
{
    ax_undo_drop(c);
    short o; OBJECT *t = edit_tree(c, &o);
    char *buf = edit_buf(c);
    const struct ax_edit_ops *e = AX_EDIT_OPS(c);
    s = s ? s : "";
    if (e)
        e->insert(c, s);
    if (!buf)
        return;
    if (t) {
        edit_x_insert(t, o, c->form->f->whandle, s);
        ax_edit_done(c);
        return;
    }
    int at, n;                              /* no editor yet: in the text itself, the cursor after it */
    get_sel(c, &at, &n);
    long bs = to_byte(buf, at), es = to_byte(buf, (long)at + n);
    size_t total = strlen(buf), k = strlen(s);
    char *whole = malloc(total + k + 1);
    memcpy(whole, buf, (size_t)bs), memcpy(whole + bs, s, k);
    memcpy(whole + bs + k, buf + es, total - (size_t)es + 1);
    ax_set_text(c, whole);
    free(whole);
    c->want_sel = at + to_chars(s, (long)k), c->want_len = 0;
}

void ax_caret_pos(AxControl *c, int *x, int *y)
{
    short o; OBJECT *t = edit_tree(c, &o);
    const char *buf = edit_buf(c);
    long b = 0, e = 0, at = 0, line = 0;
    *x = *y = 0;
    if (AX_EDIT_OPS(c))
        AX_EDIT_OPS(c)->caret(c, 0, x, y);
    if (!buf)
        return;
    if (t)
        edit_x_get_select(t, o, &b, &e, &at);
    else
        at = to_byte(buf, (long)c->want_sel + c->want_len);
    for (long i = 0; i < at && buf[i]; i++)
        if (buf[i] == '\n')
            ++*y, line = i + 1;
    *x = (int)to_chars(buf + line, at - line);
}

void ax_set_caret_pos(AxControl *c, int x, int y)
{
    const char *buf = edit_buf(c), *p = buf, *q;
    if (AX_EDIT_OPS(c))
        AX_EDIT_OPS(c)->caret(c, 1, &x, &y);
    if (!buf)
        return;
    while (y-- > 0 && (q = strchr(p, '\n')) != NULL)
        p = q + 1;
    long line = (long)strcspn(p, "\n"), n = to_chars(p, line);
    ax_set_sel_start(c, (int)(to_chars(buf, (long)(p - buf)) + (x < 0 ? 0 : x > n ? n : x)));
    ax_set_sel_length(c, 0);
}

void ax_clear(AxControl *c) { ax_set_text(c, ""); }

void ax_copy_to_clipboard(AxControl *c)
{
    short o; OBJECT *t = edit_tree(c, &o);
    if (t)
        edit_x_copy(t, o);
    else if (AX_EDIT_OPS(c))
        AX_EDIT_OPS(c)->edit(c, AXE_COPY, 0);
}

void ax_cut_to_clipboard(AxControl *c)
{
    short o; OBJECT *t = edit_tree(c, &o);
    if (t) {
        ax_undo_before(c);
        edit_x_cut(t, o, c->form->f->whandle);
        ax_edit_done(c);
    } else if (AX_EDIT_OPS(c)) {
        AX_EDIT_OPS(c)->edit(c, AXE_CUT, 0);
    }
}

void ax_paste_from_clipboard(AxControl *c)
{
    if (c && c->hot)
        return;
    short o; OBJECT *t = edit_tree(c, &o);
    if (t) {
        ax_undo_before(c);
        edit_x_paste(t, o, c->form->f->whandle);
        ax_edit_done(c);
    } else if (AX_EDIT_OPS(c)) {
        AX_EDIT_OPS(c)->edit(c, AXE_PASTE, 0);
    }
}

/* ---- a label, a panel, a form -------------------------------------------------------------------------------- */

void ax_set_alignment(AxControl *c, int a)
{
    c->alignment = a;
    if ((c->kind == AX_CHECKBOX || c->kind == AX_RADIOBUTTON) && c->form->f)
        c->form->f->dirty = 1;              /* (its object another kind: the tree again) */
    ax_changed(c);
}
int ax_alignment(const AxControl *c) { return c->alignment; }
void ax_set_auto_size(AxControl *c, int on)
{
    c->auto_size = on != 0;
    if (c->kind == AX_IMAGE)
        ax_image_again(c);
    else
        ax_changed(c);
}
void ax_set_word_wrap(AxControl *c, int on)
{
    if (c->kind == AX_MEMO) {               /* (Windows's control: ax_nat_win.c; the AES's editor has none yet) */
        c->word_wrap = on != 0;
        ax_changed(c);
        return;
    }
    if ((c->kind != AX_LABEL && c->kind != AX_BUTTON && c->kind != AX_CHECKBOX && c->kind != AX_RADIOBUTTON) ||
        (on != 0) == c->word_wrap)
        return;
    c->word_wrap = on != 0;
    if (c->form->f)
        c->form->f->dirty = 1;              /* (its object another kind: the tree again) */
    ax_changed(c);
}
#ifndef _WIN32
int ax_native_controls(int on)
{
    (void)on;
    return 0;
}
#endif
int ax_word_wrap(const AxControl *c) { return c->word_wrap; }
int ax_auto_size(const AxControl *c) { return c->auto_size; }
void ax_set_focus_control(AxControl *label, AxControl *c) { label->focus_control = c; }
void ax_set_bevel_outer(AxControl *c, int b) { c->bevel_outer = b; ax_realign(c); ax_changed(c); }
int ax_bevel_outer(const AxControl *c) { return c->bevel_outer; }
/* (its client size stays while it has no window, whatever frame the style gives it: a form file may have its
 * ClientWidth before its BorderStyle) */
void ax_set_border_style(AxControl *form, int s)
{
    int x, y, w, h;
    if (!form->f || form->f->border_style == s)
        return;
    if (form->f->whandle) {
        form->f->border_style = s;
        return;
    }
    ax_client_area(form, &x, &y, &w, &h);
    form->f->border_style = s;
    ax_set_client_size(form, w, h);
}
int ax_border_style(const AxControl *form) { return form->f ? form->f->border_style : 0; }
void ax_set_form_position(AxControl *form, int p) { if (form->f) form->f->position = p; }
int ax_form_position(const AxControl *form) { return form->f ? form->f->position : 0; }
void ax_set_key_preview(AxControl *form, int on) { if (form->f) form->f->key_preview = on != 0; }
int ax_key_preview(const AxControl *form) { return form->f ? form->f->key_preview : 0; }

void ax_client_rect(const AxControl *c, int *x, int *y, int *w, int *h)
{
    int ax = 0, ay = 0;
    for (const AxControl *p = c; p && p->kind != AX_FORM; p = p->parent)
        ax += p->left, ay += p->top;
    *x = ax, *y = ay, *w = c->width, *h = c->height;
}
