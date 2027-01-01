/* AESXCL: the AI view -- an application's forms as a tree an assistant can read (ax_describe: JSON) and act on
 * (ax_act: what a user does, by a control's name).
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The AES's object tree says what each object is (its type, text, state, place); AESXCL's component tree says
 * more -- each control's name, its VCL class, its properties, a list's items, a memo's lines, a menu's items
 * and shortcuts, which control has the focus.  ax_describe writes that tree, with each control's AES object
 * (its number and type) beside it.  ax_act does what a user would -- click, type a text, choose an item, tick,
 * choose a menu item, close a form -- through the same code the mouse and the keys go through, so the
 * program's handlers run as they would.  A disabled or hidden control refuses, as it would a user.
 *
 * A password field's text is never described (its length only).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ax_int.h"

/* ---- a growing string ---------------------------------------------------------------------------------------- */

struct buf {
    char *s;
    size_t n, cap;
};

static void put(struct buf *b, const char *s, size_t n)
{
    if (b->n + n + 1 > b->cap) {
        b->cap = (b->n + n + 1) * 2;
        b->s = realloc(b->s, b->cap);
    }
    memcpy(b->s + b->n, s, n);
    b->n += n;
    b->s[b->n] = 0;
}

static void puts_(struct buf *b, const char *s)
{
    put(b, s, strlen(s));
}

static void putf(struct buf *b, const char *fmt, long long v)
{
    char t[64];
    snprintf(t, sizeof(t), fmt, v);
    puts_(b, t);
}

static void jstr(struct buf *b, const char *s)
{
    put(b, "\"", 1);
    for (; s && *s; s++) {
        unsigned char c = (unsigned char)*s;
        char e[8];
        if (c == '"' || c == '\\') {
            e[0] = '\\', e[1] = (char)c;
            put(b, e, 2);
        } else if (c == '\n') {
            put(b, "\\n", 2);
        } else if (c == '\r') {
            put(b, "\\r", 2);
        } else if (c == '\t') {
            put(b, "\\t", 2);
        } else if (c < 0x20) {
            snprintf(e, sizeof(e), "\\u%04x", c);
            put(b, e, 6);
        } else {
            put(b, (const char *)s, 1);
        }
    }
    put(b, "\"", 1);
}

static void key(struct buf *b, const char *k)
{
    if (b->n && b->s[b->n - 1] != '{' && b->s[b->n - 1] != '[')
        put(b, ",", 1);
    jstr(b, k);
    put(b, ":", 1);
}

static void kstr(struct buf *b, const char *k, const char *v) { key(b, k); jstr(b, v); }
static void kint(struct buf *b, const char *k, long long v) { key(b, k); putf(b, "%lld", v); }
static void kbool(struct buf *b, const char *k, int v) { key(b, k); puts_(b, v ? "true" : "false"); }

/* ---- the classes' names ---------------------------------------------------------------------------------------- */

static const char *vcl_class(AxKind k)
{
    switch (k) {
    case AX_FORM: return "TForm";
    case AX_LABEL: return "TLabel";
    case AX_BUTTON: return "TButton";
    case AX_EDIT: return "TEdit";
    case AX_CHECKBOX: return "TCheckBox";
    case AX_RADIOBUTTON: return "TRadioButton";
    case AX_PANEL: return "TPanel";
    case AX_GROUPBOX: return "TGroupBox";
    case AX_LISTBOX: return "TListBox";
    case AX_CHECKLISTBOX: return "TCheckListBox";
    case AX_COMBOBOX: return "TComboBox";
    case AX_MEMO: return "TMemo";
    case AX_SCROLLBAR: return "TScrollBar";
    case AX_TRACKBAR: return "TTrackBar";
    case AX_PROGRESSBAR: return "TProgressBar";
    case AX_UPDOWN: return "TUpDown";
    case AX_TABCONTROL: return "TTabControl";
    case AX_PAGECONTROL: return "TPageControl";
    case AX_TABSHEET: return "TTabSheet";
    case AX_STATUSBAR: return "TStatusBar";
    case AX_SPLITTER: return "TSplitter";
    case AX_BEVEL: return "TBevel";
    case AX_PAINTBOX: return "TPaintBox";
    case AX_CODEEDIT: return "TCodeEdit";
    case AX_HEADERCONTROL: return "THeaderControl";
    case AX_LISTVIEW: return "TListView";
    case AX_TREEVIEW: return "TTreeView";
    case AX_STRINGGRID: return "TStringGrid";
    case AX_DRAWGRID: return "TDrawGrid";
    case AX_MONTHCALENDAR: return "TMonthCalendar";
    case AX_DATETIMEPICKER: return "TDateTimePicker";
    case AX_COLORBOX: return "TColorBox";
    case AX_TOOLBAR: return "TToolBar";
    case AX_TOOLBUTTON: return "TToolButton";
    case AX_SPEEDBUTTON: return "TSpeedButton";
    case AX_BITBTN: return "TBitBtn";
    case AX_IMAGE: return "TImage";
    case AX_SHAPE: return "TShape";
    case AX_OPENDIALOG: return "TOpenDialog";
    case AX_SAVEDIALOG: return "TSaveDialog";
    case AX_COLORDIALOG: return "TColorDialog";
    case AX_FONTDIALOG: return "TFontDialog";
    case AX_FINDDIALOG: return "TFindDialog";
    case AX_REPLACEDIALOG: return "TReplaceDialog";
    case AX_IMAGELIST: return "TImageList";
    case AX_ACTIONLIST: return "TActionList";
    case AX_ACTION: return "TAction";
    case AX_TIMER: return "TTimer";
    case AX_MAINMENU: return "TMainMenu";
    case AX_POPUPMENU: return "TPopupMenu";
    case AX_MENUITEM: return "TMenuItem";
    }
    return "TControl";
}

const char *ax_class_name(const AxControl *c)
{
    return !c ? "" : c->vcl ? c->vcl : vcl_class(c->kind);
}

static const char *aes_type(unsigned t)
{
    switch (t & 0xFF) {
    case G_BOX: return "G_BOX";
    case G_TEXT: return "G_TEXT";
    case G_BOXTEXT: return "G_BOXTEXT";
    case G_IMAGE: return "G_IMAGE";
    case G_USERDEF: return "G_USERDEF";
    case G_IBOX: return "G_IBOX";
    case G_BUTTON: return "G_BUTTON";
    case G_BOXCHAR: return "G_BOXCHAR";
    case G_STRING: return "G_STRING";
    case G_FTEXT: return "G_FTEXT";
    case G_FBOXTEXT: return "G_FBOXTEXT";
    case G_ICON: return "G_ICON";
    case G_TITLE: return "G_TITLE";
    case G_CICON: return "G_CICON";
    case G_EDIT: return "G_EDIT";
    }
    return "?";
}

/* a tree view's nodes from n's children, nested; at most *budget of them */
static void nodes(struct buf *b, const AxControl *c, AxNode n, int *budget)
{
    put(b, "[", 1);
    for (int i = 0, k = ax_node_count(c, n); i < k && *budget > 0; i++, (*budget)--) {
        AxNode m = ax_node_child(c, n, i);
        if (i)
            put(b, ",", 1);
        put(b, "{", 1);
        kstr(b, "text", ax_node_text(c, m));
        if (m == ax_selected_node(c))
            kbool(b, "selected", 1);
        if (ax_node_count(c, m)) {
            kbool(b, "expanded", ax_node_expanded(c, m));
            key(b, "nodes");
            nodes(b, c, m, budget);
        }
        put(b, "}", 1);
    }
    put(b, "]", 1);
}

static void strings_array(struct buf *b, const char *k, const AxControl *c, int n, const char *(*get)(const AxControl *, int))
{
    key(b, k);
    put(b, "[", 1);
    for (int i = 0; i < n; i++) {
        if (i)
            put(b, ",", 1);
        jstr(b, get(c, i));
    }
    put(b, "]", 1);
}

/* ---- ax_describe ---------------------------------------------------------------------------------------------- */

static void describe(struct buf *b, const AxControl *c)
{
    put(b, "{", 1);
    kstr(b, "name", c->name);
    kstr(b, "class", ax_class_name(c));
    /* (a TCodeEdit's text too: its document, as ax_text gives it) */
    int text_kind = c->kind == AX_EDIT || c->kind == AX_MEMO || c->kind == AX_COMBOBOX || c->kind == AX_CODEEDIT;
    if (c->kind == AX_EDIT && c->password_char) {
        kint(b, "textLength", (long long)strlen(c->ebuf));
        kbool(b, "password", 1);
    } else if (text_kind) {
        kstr(b, "text", ax_text(c));
    } else if (c->kind != AX_TIMER && c->kind != AX_MAINMENU && c->kind != AX_POPUPMENU && c->kind != AX_SCROLLBAR &&
               c->kind != AX_TRACKBAR && c->kind != AX_PROGRESSBAR && c->kind != AX_UPDOWN && c->kind != AX_TABCONTROL &&
               c->kind != AX_PAGECONTROL && c->kind != AX_STATUSBAR && c->kind != AX_SPLITTER && c->kind != AX_BEVEL &&
               c->kind != AX_HEADERCONTROL && c->kind != AX_LISTVIEW && c->kind != AX_TREEVIEW &&
               c->kind != AX_STRINGGRID && c->kind != AX_DRAWGRID && c->kind != AX_MONTHCALENDAR &&
               c->kind != AX_DATETIMEPICKER && c->kind != AX_COLORBOX && !(c->kind >= AX_OPENDIALOG && c->kind <= AX_IMAGELIST) &&
               c->kind != AX_ACTIONLIST) {
        kstr(b, "caption", c->kind == AX_FORM ? c->caption : c->shown);
        if (c->accel)
            kstr(b, "accelerator", (char[]){ (char)c->accel, 0 });
    }
    if (!c->enabled)
        kbool(b, "enabled", 0);
    if (!c->visible && c->kind != AX_FORM && c->kind != AX_TABSHEET)
        kbool(b, "visible", 0);
    switch (c->kind) {
    case AX_FORM:
        kbool(b, "shown", c->f->whandle != 0);
        if (c->f->active)
            kstr(b, "activeControl", c->f->active->name);
        if (c->f->modal)
            kbool(b, "modal", 1);
        if (c->f->menu)
            kstr(b, "menu", c->f->menu->name);
        if (c->f->whandle)
            kint(b, "window", c->f->whandle);
        break;
    case AX_BUTTON:
        if (c->is_default)
            kbool(b, "default", 1);
        if (c->is_cancel)
            kbool(b, "cancel", 1);
        if (c->modal_result)
            kint(b, "modalResult", c->modal_result);
        break;
    case AX_CHECKBOX:
        kstr(b, "state", c->checked == AX_CBCHECKED ? "checked" : c->checked == AX_CBGRAYED ? "grayed" : "unchecked");
        break;
    case AX_RADIOBUTTON:
        kbool(b, "checked", c->checked == AX_CBCHECKED);
        break;
    case AX_EDIT:
    case AX_MEMO:
        if (c->read_only)
            kbool(b, "readOnly", 1);
        if (c->max_length)
            kint(b, "maxLength", c->max_length);
        break;
    case AX_LISTBOX:
    case AX_CHECKLISTBOX:
    case AX_COMBOBOX: {
        int n = ax_items_count(c);
        key(b, "items");
        put(b, "[", 1);
        for (int i = 0; i < n; i++) {
            if (i)
                put(b, ",", 1);
            jstr(b, ax_item(c, i));
        }
        put(b, "]", 1);
        kint(b, "itemIndex", ax_item_index(c));
        if (c->kind == AX_CHECKLISTBOX) {
            key(b, "checked");
            put(b, "[", 1);
            for (int i = 0, first = 1; i < n; i++)
                if (ax_item_checked(c, i)) {
                    if (!first)
                        put(b, ",", 1);
                    putf(b, "%lld", i);
                    first = 0;
                }
            put(b, "]", 1);
        }
        if (c->kind != AX_COMBOBOX && ax_sel_count(c) > 1) {
            key(b, "selected");
            put(b, "[", 1);
            for (int i = 0, first = 1; i < n; i++)
                if (ax_selected(c, i)) {
                    if (!first)
                        put(b, ",", 1);
                    putf(b, "%lld", i);
                    first = 0;
                }
            put(b, "]", 1);
        }
        if (c->kind == AX_COMBOBOX)
            kstr(b, "style", ax_style(c) >= AX_CSDROPDOWNLIST ? "csDropDownList" : "csDropDown");
        break;
    }
    case AX_TRACKBAR:
    case AX_PROGRESSBAR:
    case AX_UPDOWN:
    case AX_SCROLLBAR:
        kint(b, "position", ax_position(c));
        kint(b, "min", ax_min(c));
        kint(b, "max", ax_max(c));
        break;
    case AX_TIMER:
        kint(b, "interval", c->interval);
        break;
    case AX_TABCONTROL: {
        int n = ax_items_count(c);
        key(b, "tabs");
        put(b, "[", 1);
        for (int i = 0; i < n; i++) {
            if (i)
                put(b, ",", 1);
            jstr(b, ax_item(c, i));
        }
        put(b, "]", 1);
        kint(b, "tabIndex", ax_tab_index(c));
        break;
    }
    case AX_PAGECONTROL:
        if (ax_active_page(c))
            kstr(b, "activePage", ax_active_page(c)->name);
        kint(b, "tabIndex", ax_tab_index(c));
        break;
    case AX_TABSHEET:
        kbool(b, "active", c->visible);
        break;
    case AX_HEADERCONTROL:
        strings_array(b, "sections", c, ax_sections_count(c), ax_section_text);
        break;
    case AX_MONTHCALENDAR:
    case AX_DATETIMEPICKER: {
        int y, m, d, hh, mi, ss;
        char t[32];
        ax_date(c, &y, &m, &d);
        ax_time(c, &hh, &mi, &ss);
        snprintf(t, sizeof(t), "%04d-%02d-%02d", y, m, d);
        kstr(b, "date", t);
        if (c->kind == AX_DATETIMEPICKER) {
            snprintf(t, sizeof(t), "%02d:%02d:%02d", hh, mi, ss);
            kstr(b, "time", t);
        }
        break;
    }
    case AX_COLORBOX: {
        char t[16];
        snprintf(t, sizeof(t), "#%06X", (unsigned)ax_selected_color(c));
        kstr(b, "selected", t);
        kstr(b, "name", ax_text(c));
        strings_array(b, "colors", c, ax_items_count(c), ax_item);
        break;
    }
    case AX_OPENDIALOG:
    case AX_SAVEDIALOG:
        kstr(b, "fileName", ax_file_name(c));
        break;
    case AX_FINDDIALOG:
    case AX_REPLACEDIALOG:
        kstr(b, "findText", ax_find_text(c));
        if (c->kind == AX_REPLACEDIALOG)
            kstr(b, "replaceText", ax_replace_text(c));
        break;
    case AX_IMAGELIST:
        kint(b, "count", ax_images_count(c));
        break;
    case AX_TOOLBUTTON:
    case AX_SPEEDBUTTON:
        if (ax_down(c))
            kbool(b, "down", 1);
        if (c->image_index >= 0)
            kint(b, "imageIndex", c->image_index);
        break;
    case AX_BITBTN:
        if (c->is_default)
            kbool(b, "default", 1);
        if (c->is_cancel)
            kbool(b, "cancel", 1);
        if (c->modal_result)
            kint(b, "modalResult", c->modal_result);
        break;
    case AX_IMAGE: {
        int pw, ph;
        ax_picture_size(c, &pw, &ph);
        key(b, "picture");
        put(b, "[", 1);
        putf(b, "%lld", pw), put(b, ",", 1), putf(b, "%lld", ph);
        put(b, "]", 1);
        break;
    }
    case AX_ACTION:
        if (c->shortcut && *c->shortcut)
            kstr(b, "shortCut", c->shortcut);
        if (c->checked)
            kbool(b, "checked", 1);
        break;
    case AX_LISTVIEW: {
        strings_array(b, "columns", c, ax_sections_count(c), ax_section_text);
        int n = ax_items_count(c), shown = n < 500 ? n : 500;
        kint(b, "itemCount", n);
        kint(b, "itemIndex", ax_item_index(c));
        key(b, "items");
        put(b, "[", 1);
        for (int i = 0; i < shown; i++) {
            if (i)
                put(b, ",", 1);
            put(b, "{", 1);
            kstr(b, "caption", ax_item(c, i));
            int subs = ax_sections_count(c) - 1;
            if (subs > 0) {
                key(b, "subItems");
                put(b, "[", 1);
                for (int k = 0; k < subs; k++) {
                    if (k)
                        put(b, ",", 1);
                    jstr(b, ax_sub_item(c, i, k));
                }
                put(b, "]", 1);
            }
            if (ax_selected(c, i))
                kbool(b, "selected", 1);
            if (ax_item_checked(c, i))
                kbool(b, "checked", 1);
            put(b, "}", 1);
        }
        put(b, "]", 1);
        break;
    }
    case AX_TREEVIEW: {
        int budget = 1000;
        if (ax_selected_node(c) >= 0)
            kstr(b, "selected", ax_node_text(c, ax_selected_node(c)));
        key(b, "nodes");
        nodes(b, c, -1, &budget);
        break;
    }
    case AX_STRINGGRID:
    case AX_DRAWGRID: {
        int cols = ax_col_count(c), rows = ax_row_count(c);
        kint(b, "colCount", cols);
        kint(b, "rowCount", rows);
        kint(b, "col", ax_col(c));
        kint(b, "row", ax_row(c));
        kbool(b, "editing", (ax_grid_options(c) & AX_GOEDITING) != 0);
        if (c->kind == AX_STRINGGRID) {
            key(b, "cells");                /* rows of cells, at most 100 by 50 */
            put(b, "[", 1);
            for (int r = 0; r < rows && r < 100; r++) {
                if (r)
                    put(b, ",", 1);
                put(b, "[", 1);
                for (int k = 0; k < cols && k < 50; k++) {
                    if (k)
                        put(b, ",", 1);
                    jstr(b, ax_cell(c, k, r));
                }
                put(b, "]", 1);
            }
            put(b, "]", 1);
        }
        break;
    }
    case AX_STATUSBAR: {
        int n = ax_panels_count(c);
        key(b, "panels");
        put(b, "[", 1);
        for (int i = 0; i < n; i++) {
            if (i)
                put(b, ",", 1);
            jstr(b, ax_panel_text(c, i));
        }
        put(b, "]", 1);
        break;
    }
    case AX_MENUITEM:
        if (c->shortcut && *c->shortcut)
            kstr(b, "shortCut", c->shortcut);
        if (c->checked)
            kbool(b, "checked", 1);
        if (!strcmp(c->caption, "-"))
            kbool(b, "separator", 1);
        break;
    default:
        break;
    }
    if (c->popup)
        kstr(b, "popupMenu", c->popup->name);
    if (c->action)
        kstr(b, "action", c->action->name);
    if (c->kind != AX_FORM && !AX_NONVISUAL(c->kind)) {
        key(b, "bounds");
        put(b, "[", 1);
        putf(b, "%lld", c->left), put(b, ",", 1), putf(b, "%lld", c->top), put(b, ",", 1);
        putf(b, "%lld", c->width), put(b, ",", 1), putf(b, "%lld", c->height);
        put(b, "]", 1);
    }
    if (ax_has_keys(c))
        kbool(b, "focused", 1);
    if (c->form->f->tree && c->obj >= 0 && !AX_NONVISUAL(c->kind) && c->obj < c->form->f->nobj) {
        key(b, "aes");                      /* the AES object it is */
        put(b, "{", 1);
        kint(b, "object", c->obj);
        kstr(b, "type", ax_nat_blank(c) ? "G_BUTTON" : aes_type(c->form->f->tree[c->obj].ob_type));
        put(b, "}", 1);
    }
    if (c->rsc_obj >= 0 && c->kind != AX_FORM)
        kint(b, "rscObject", c->rsc_obj);   /* its object in the GEM resource it came from (A3r) */
    if (c->nkids) {
        key(b, "controls");
        put(b, "[", 1);
        for (int i = 0; i < c->nkids; i++) {
            if (i)
                put(b, ",", 1);
            describe(b, c->kids[i]);
        }
        put(b, "]", 1);
    }
    put(b, "}", 1);
}

char *ax_describe(const AxControl *c)
{
    struct buf b = { 0 };
    if (c) {
        describe(&b, c);
        return b.s;
    }
    puts_(&b, "{\"forms\":[");
    for (int i = 0; i < ax_nforms; i++) {
        if (i)
            put(&b, ",", 1);
        describe(&b, ax_forms[i]);
    }
    puts_(&b, "]}");
    return b.s;
}

/* ---- ax_act --------------------------------------------------------------------------------------------------- */

/* "Form1.Button1", or "Button1" in any form */
AxControl *ax_find_path(const char *path)
{
    if (!path || !*path)
        return NULL;
    const char *dot = strchr(path, '.');
    for (int i = 0; i < ax_nforms; i++) {
        AxControl *f = ax_forms[i];
        if (dot) {
            size_t n = (size_t)(dot - path);
            if (strlen(f->name) == n && !strncmp(f->name, path, n))
                return ax_find(f, dot + 1);
        } else {
            AxControl *c = ax_find(f, path);
            if (c)
                return c;
        }
    }
    return NULL;
}

static int usable(const AxControl *c)
{
    if (c->kind == AX_MENUITEM) {
        for (const AxControl *p = c; p && p->kind == AX_MENUITEM; p = p->parent)
            if (!p->enabled || !p->visible)
                return 0;
        return 1;
    }
    if (c->kind == AX_FORM)
        return 1;
    return ax_effectively_enabled(c) && ax_effectively_visible(c) && c->form->f->whandle;
}

/* a tree view's node by its path ("A/B/C") or, failing that, the first node of that text */
static AxNode node_text_walk(const AxControl *c, AxNode n, const char *text)
{
    for (int i = 0, k = ax_node_count(c, n); i < k; i++) {
        AxNode m = ax_node_child(c, n, i);
        if (!strcmp(ax_node_text(c, m), text))
            return m;
        AxNode f = node_text_walk(c, m, text);
        if (f >= 0)
            return f;
    }
    return -1;
}

static AxNode find_node(const AxControl *c, const char *path)
{
    AxNode at = -1;
    const char *p = path;
    while (*p) {
        const char *e = strchr(p, '/');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        AxNode found = -1;
        for (int i = 0, k = ax_node_count(c, at); i < k && found < 0; i++) {
            AxNode m = ax_node_child(c, at, i);
            const char *t = ax_node_text(c, m);
            if (strlen(t) == n && !strncmp(t, p, n))
                found = m;
        }
        if (found < 0)
            return strchr(path, '/') ? -1 : node_text_walk(c, -1, path);
        at = found;
        p = e ? e + 1 : p + n;
    }
    return at;
}

int ax_act(const char *path, const char *action, const char *value)
{
    AxControl *c = ax_find_path(path);
    if (!c)
        return AX_ACT_NOTFOUND;
    if (!action)
        return AX_ACT_BADACTION;
    value = value ? value : "";
    if (!usable(c))
        return AX_ACT_REFUSED;
    if (c->form->f->modal == 0) {           /* a modal form's turn: the others wait, as for a user */
        for (int i = 0; i < ax_nforms; i++)
            if (ax_forms[i] != c->form && ax_forms[i]->f->modal && ax_forms[i]->f->whandle && c->kind != AX_MENUITEM)
                return AX_ACT_REFUSED;
    }
    if (!strcmp(action, "click") && c->kind == AX_ACTION) {      /* an action: executed */
        ax_execute_action(c);
        return AX_ACT_OK;
    }
    if (!strcmp(action, "set_date") || !strcmp(action, "set_time")) {   /* "2026-12-03", "14:30:00" */
        if (c->kind != AX_MONTHCALENDAR && c->kind != AX_DATETIMEPICKER)
            return AX_ACT_BADACTION;
        int a = 0, m = 0, d = 0;
        if (action[4] == 'd') {
            if (sscanf(value, "%d-%d-%d", &a, &m, &d) != 3)
                return AX_ACT_BADVALUE;
            int y1, m1, d1;
            ax_set_date(c, a, m, d);
            ax_date(c, &y1, &m1, &d1);
            if (y1 != a || m1 != m || d1 != d)  /* (no such day: the date as it was) */
                return AX_ACT_BADVALUE;
        } else {
            if (sscanf(value, "%d:%d:%d", &a, &m, &d) < 2)
                return AX_ACT_BADVALUE;
            ax_set_time(c, a, m, d);
        }
        ax_fire(c, EV_CHANGE);
        return AX_ACT_OK;
    }
    if (!strcmp(action, "click")) {
        if (c->kind == AX_MENUITEM) {
            if (c->nkids || !strcmp(c->caption, "-"))
                return AX_ACT_BADACTION;
            ax_fire(c, EV_CLICK);
            return AX_ACT_OK;
        }
        if (c->kind == AX_FORM)
            return AX_ACT_BADACTION;
        if (c->form->f->whandle && ax_can_focus(c))
            ax_focus_to(c->form, c, 0);
        ax_do_click(c);
        return AX_ACT_OK;
    }
    if (!strcmp(action, "focus")) {
        if (!ax_can_focus(c))
            return AX_ACT_REFUSED;
        ax_focus_to(c->form, c, 1);
        return AX_ACT_OK;
    }
    if (!strcmp(action, "set_text")) {      /* typed into an edit field, a memo, an editable combo box */
        if ((c->kind != AX_EDIT && c->kind != AX_MEMO && c->kind != AX_COMBOBOX) || c->read_only)
            return AX_ACT_BADACTION;
        if (c->kind == AX_COMBOBOX && ax_style(c) >= AX_CSDROPDOWNLIST)
            return AX_ACT_BADACTION;
        ax_set_text(c, value);
        return AX_ACT_OK;
    }
    if (!strcmp(action, "check")) {         /* "1", "0", "grayed" */
        if (c->kind == AX_CHECKBOX) {
            int st = !strcmp(value, "grayed") ? AX_CBGRAYED : atoi(value) ? AX_CBCHECKED : AX_CBUNCHECKED;
            if (st == AX_CBGRAYED && !c->allow_grayed)
                return AX_ACT_BADVALUE;
            ax_set_state(c, st);
            return AX_ACT_OK;
        }
        if (c->kind == AX_RADIOBUTTON) {
            ax_do_click(c);
            return AX_ACT_OK;
        }
        if (c->kind == AX_MENUITEM) {
            ax_set_checked(c, atoi(value) != 0);
            return AX_ACT_OK;
        }
        return AX_ACT_BADACTION;
    }
    if (!strcmp(action, "check_item") || !strcmp(action, "uncheck_item")) {   /* a check list's item, by index or text */
        if (c->kind != AX_CHECKLISTBOX)
            return AX_ACT_BADACTION;
        int i = isdigit((unsigned char)value[0]) ? atoi(value) : ax_items_index_of(c, value);
        if (i < 0 || i >= ax_items_count(c))
            return AX_ACT_BADVALUE;
        ax_set_item_checked(c, i, action[0] == 'c');
        ax_set_item_index(c, i);
        ax_fire(c, EV_CLICKCHECK);
        return AX_ACT_OK;
    }
    if (!strcmp(action, "select")) {        /* a list's or a combo box's item, by index or text */
        if (c->kind == AX_TABCONTROL || c->kind == AX_PAGECONTROL) {     /* a tab: by index or caption */
            int n = c->kind == AX_PAGECONTROL ? ax_page_count(c) : ax_items_count(c), i = -1;
            if (isdigit((unsigned char)value[0]))
                i = atoi(value);
            else
                for (int k = 0; k < n; k++)
                    if (!strcmp(c->kind == AX_PAGECONTROL ? ax_page(c, k)->shown : ax_item(c, k), value))
                        i = k;
            if (i < 0 || i >= n)
                return AX_ACT_BADVALUE;
            if (i != ax_tab_index(c)) {
                ax_set_tab_index(c, i);
                ax_fire(c, EV_CHANGE);
            }
            return AX_ACT_OK;
        }
        if (c->kind == AX_TREEVIEW) {       /* a node: its path ("Parent/Child") or its text */
            AxNode n = find_node(c, value);
            if (n < 0)
                return AX_ACT_BADVALUE;
            ax_node_select(c, n);
            return AX_ACT_OK;
        }
        if (c->kind != AX_LISTBOX && c->kind != AX_CHECKLISTBOX && c->kind != AX_COMBOBOX && c->kind != AX_LISTVIEW &&
            c->kind != AX_COLORBOX)
            return AX_ACT_BADACTION;
        int i = isdigit((unsigned char)value[0]) ? atoi(value) : ax_items_index_of(c, value);
        if (i < 0 || i >= ax_items_count(c))
            return AX_ACT_BADVALUE;
        if (i == ax_item_index(c))
            return AX_ACT_OK;
        ax_set_item_index(c, i);            /* (no events there: the user's choice's events next) */
        if (c->kind == AX_COMBOBOX || c->kind == AX_COLORBOX) {
            ax_fire(c, EV_CHANGE);
            ax_fire(c, EV_SELECT);
        } else if (c->kind == AX_LISTVIEW) {
            ax_fire(c, EV_SELECT);
        } else {
            ax_fire(c, EV_CLICK);
        }
        return AX_ACT_OK;
    }
    if (!strcmp(action, "expand") || !strcmp(action, "collapse")) {
        if (c->kind != AX_TREEVIEW)
            return AX_ACT_BADACTION;
        AxNode n = find_node(c, value);
        if (n < 0 || !ax_node_count(c, n))
            return AX_ACT_BADVALUE;
        ax_node_expand(c, n, action[0] == 'e');
        return AX_ACT_OK;
    }
    if (!strcmp(action, "select_cell") || !strcmp(action, "set_cell")) {   /* "col,row" and, to set, ",text" */
        if (c->kind != AX_STRINGGRID && c->kind != AX_DRAWGRID)
            return AX_ACT_BADACTION;
        int col = -1, row = -1, used = 0;
        if (sscanf(value, "%d,%d%n", &col, &row, &used) < 2 || col < 0 || row < 0 || col >= ax_col_count(c) ||
            row >= ax_row_count(c))
            return AX_ACT_BADVALUE;
        if (action[1] == 'e') {           /* set_cell: typed in, as a user would (goEditing) */
            if (c->kind != AX_STRINGGRID || !(ax_grid_options(c) & AX_GOEDITING) || value[used] != ',')
                return value[used] != ',' ? AX_ACT_BADVALUE : AX_ACT_REFUSED;
            ax_set_col(c, col), ax_set_row(c, row);
            if (strcmp(ax_cell(c, col, row), value + used + 1)) {
                ax_set_cell(c, col, row, value + used + 1);
                ax_fire(c, EV_CHANGE);
            }
            return AX_ACT_OK;
        }
        ax_set_col(c, col), ax_set_row(c, row);
        return AX_ACT_OK;
    }
    if (!strcmp(action, "set_position")) {
        if (c->kind != AX_SCROLLBAR && c->kind != AX_TRACKBAR && c->kind != AX_UPDOWN)
            return AX_ACT_BADACTION;        /* (a progress bar is the program's to move) */
        ax_set_position(c, atoi(value));
        ax_fire(c, EV_SCROLL);
        return AX_ACT_OK;
    }
    if (!strcmp(action, "close")) {
        if (c->kind != AX_FORM)
            return AX_ACT_BADACTION;
        ax_close(c);
        return AX_ACT_OK;
    }
    return AX_ACT_BADACTION;
}

const char *ax_act_error(int r)
{
    switch (r) {
    case AX_ACT_OK: return "ok";
    case AX_ACT_NOTFOUND: return "no such control";
    case AX_ACT_REFUSED: return "the control takes nothing now (disabled, hidden, or another form is modal)";
    case AX_ACT_BADACTION: return "the control does not do that";
    case AX_ACT_BADVALUE: return "no such value";
    }
    return "?";
}

/* ---- the same as JSON: {"control": "Form1.Button1", "action": "click", "value": "..."} ---------------------- */

/* a string member's value of a flat JSON object (escapes undone); 0 none */
static int member(const char *json, const char *name, char *out, size_t room)
{
    char pat[80];
    snprintf(pat, sizeof(pat), "\"%s\"", name);
    const char *p = strstr(json, pat);
    if (!p)
        return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == ':' || *p == '\t' || *p == '\n' || *p == '\r')
        p++;
    size_t k = 0;
    if (*p != '"') {                        /* a number, true, false */
        while (*p && *p != ',' && *p != '}' && *p != ' ' && k + 1 < room)
            out[k++] = *p++;
        out[k] = 0;
        return 1;
    }
    for (p++; *p && *p != '"' && k + 1 < room; p++) {
        if (*p == '\\' && p[1]) {
            p++;
            char c = *p == 'n' ? '\n' : *p == 't' ? '\t' : *p == 'r' ? '\r' : *p;
            if (*p == 'u' && p[1] && p[2] && p[3] && p[4]) {        /* \uXXXX as UTF-8 */
                unsigned u = (unsigned)strtoul((char[]){ p[1], p[2], p[3], p[4], 0 }, NULL, 16);
                p += 4;
                if (u < 0x80)
                    out[k++] = (char)u;
                else if (u < 0x800 && k + 2 < room)
                    out[k++] = (char)(0xC0 | u >> 6), out[k++] = (char)(0x80 | (u & 0x3F));
                else if (k + 3 < room)
                    out[k++] = (char)(0xE0 | u >> 12), out[k++] = (char)(0x80 | (u >> 6 & 0x3F)),
                    out[k++] = (char)(0x80 | (u & 0x3F));
                continue;
            }
            out[k++] = c;
        } else {
            out[k++] = *p;
        }
    }
    out[k] = 0;
    return 1;
}

char *ax_act_json(const char *json)
{
    struct buf b = { 0 };
    char control[256], action[64];
    size_t room = json ? strlen(json) + 1 : 1;
    char *value = malloc(room);
    value[0] = 0;
    control[0] = action[0] = 0;
    if (!json || !member(json, "control", control, sizeof(control)) || !member(json, "action", action, sizeof(action))) {
        puts_(&b, "{\"ok\":false,\"error\":\"control and action are wanted\"}");
        free(value);
        return b.s;
    }
    member(json, "value", value, room);
    int r = ax_act(control, action, value);
    free(value);
    put(&b, "{", 1);
    kbool(&b, "ok", r == AX_ACT_OK);
    if (r != AX_ACT_OK)
        kstr(&b, "error", ax_act_error(r));
    put(&b, "}", 1);
    return b.s;
}
