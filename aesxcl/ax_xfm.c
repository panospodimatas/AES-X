/* AESXCL (A4): forms from files in Delphi's text form format -- AESBuilder's .xfm, Delphi's and C++Builder's text
 * .dfm -- made at run time: each object a component by its class name (the descriptors, ax_desc.c), each property set
 * by its name (ax_member_set), lists ("Items.Strings") first, references to other components (Associate, PopupMenu,
 * Menu, ActivePage...) once all are made, collections (a status bar's Panels, a list view's Columns, a header's
 * Sections) item by item, and each event ("OnClick = Button1Click") given to the program's binder, which finds
 * the handler of that name (C: a table, ax_form_load_xfm_table; C++: the form class's own, aesxcl.hpp).
 * What it cannot set (binary data, an unknown class or property) is listed by ax_xfm_skipped.
 * The text is read by AESBuilder's parser (form/xfm.c).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "form/xfm.h"

static char g_skipped[4096], g_error[256];

static void skip_note(const XfmObj *o, const char *what)
{
    size_t n = strlen(g_skipped);
    if (n + 80 < sizeof(g_skipped))
        snprintf(g_skipped + n, sizeof(g_skipped) - n, "%s%s.%s", n ? "; " : "", o->name, what);
}

const char *ax_xfm_skipped(void) { return g_skipped; }
const char *ax_xfm_error(void) { return g_error; }

/* ---- events by name ------------------------------------------------------------------------------------------ */

static const struct { const char *name; int ev; } g_events[] = {
    { "OnClick", EV_CLICK }, { "OnDblClick", EV_DBLCLICK }, { "OnChange", EV_CHANGE }, { "OnEnter", EV_ENTER },
    { "OnExit", EV_EXIT }, { "OnKeyPress", EV_KEYPRESS }, { "OnKeyDown", EV_KEYDOWN }, { "OnResize", EV_RESIZE },
    { "OnShow", EV_SHOW }, { "OnHide", EV_HIDE }, { "OnClose", EV_CLOSE }, { "OnCloseQuery", EV_CLOSEQUERY },
    { "OnTimer", EV_TIMER }, { "OnSelect", EV_SELECT }, { "OnSelectCell", EV_SELECT }, { "OnDropDown", EV_DROPDOWN },
    { "OnCloseUp", EV_CLOSEUP }, { "OnClickCheck", EV_CLICKCHECK }, { "OnScroll", EV_SCROLL }, { "OnPopup", EV_POPUP },
    { "OnMoved", EV_MOVED }, { "OnColumnClick", EV_COLUMNCLICK }, { "OnSectionClick", EV_COLUMNCLICK },
    { "OnSectionResize", EV_SECTIONRESIZE }, { "OnExpanded", EV_EXPANDED }, { "OnCollapsed", EV_COLLAPSED },
    { "OnFind", EV_FIND }, { "OnReplace", EV_REPLACE }, { "OnExecute", EV_EXECUTE }, { "OnUpdate", EV_UPDATE },
    { "OnPaint", EV_PAINT }, { "OnMouseDown", EV_MOUSEDOWN }, { "OnMouseMove", EV_MOUSEMOVE }, { "OnMouseUp", EV_MOUSEUP },
    { "OnSetEditText", EV_CHANGE }, { "OnDrawCell", EV_DRAWCELL }, { "OnDrawItem", EV_DRAWITEM }, { "OnLanguageChange", EV_LANGUAGE },
    { "OnKeyUp", EV_KEYUP }, { "OnActivate", EV_ACTIVATE }, { "OnDeactivate", EV_DEACTIVATE },
};

/* an event's handler by the event's name ("OnClick"): the function's type is the event's (AxNotifyEvent,
 * AxKeyPressEvent, AxMouseEvent...); 0 no such event */
int ax_on_event(AxControl *c, const char *event, void (*fn)(void), void *data)
{
    for (size_t i = 0; c && event && i < sizeof(g_events) / sizeof(g_events[0]); i++)
        if (!strcmp(g_events[i].name, event)) {
            ax_set_ev(c, g_events[i].ev, fn, data);
            return 1;
        }
    return 0;
}

/* ---- values ------------------------------------------------------------------------------------------------- */

static int ieq(const char *a, const char *b)
{
    for (; *a && tolower((unsigned char)*a) == tolower((unsigned char)*b); a++, b++)
        ;
    return tolower((unsigned char)*a) == tolower((unsigned char)*b);
}

/* a property's text as a value: a string, a Boolean, a number, an identifier or a set (as text); 0 something else
 * (a list, a collection, binary data) */
static int value_of(const char *text, AxValue *v, char **owned)
{
    *owned = NULL;
    while (*text == ' ')
        text++;
    memset(v, 0, sizeof(*v));
    if (*text == '\'' || *text == '#') {
        *owned = xfm_unquote(text);
        v->type = AXV_STR, v->s = *owned ? *owned : "";
        return 1;
    }
    if (ieq(text, "True") || ieq(text, "False")) {
        v->type = AXV_BOOL, v->i = ieq(text, "True");
        return 1;
    }
    if (*text == '$' && isxdigit((unsigned char)text[1])) {     /* Delphi's hex ($00FF0000: a TColor) */
        v->type = AXV_INT, v->i = (long long)(int32_t)strtoul(text + 1, NULL, 16), v->r = (double)v->i;
        return 1;
    }
    if (isdigit((unsigned char)*text) || ((*text == '-' || *text == '+') && isdigit((unsigned char)text[1]))) {
        if (strpbrk(text, ".eE")) {
            v->type = AXV_REAL, v->r = strtod(text, NULL), v->i = (long long)v->r;
        } else {
            v->type = AXV_INT, v->i = strtoll(text, NULL, 10), v->r = (double)v->i;
        }
        return 1;
    }
    if (*text == '[' || isalpha((unsigned char)*text) || *text == '_') {
        v->type = AXV_STR, v->s = text;
        return 1;
    }
    return 0;
}

/* a collection's items: "<item ... end item ... end>", each item's "Name = value" lines */
static void collection(AxControl *c, const XfmObj *o, const char *prop, const char *text)
{
    int panels = c->kind == AX_STATUSBAR && ieq(prop, "Panels");
    int columns = c->kind == AX_LISTVIEW && ieq(prop, "Columns");
    int sections = c->kind == AX_HEADERCONTROL && ieq(prop, "Sections");
    if (!panels && !columns && !sections) {
        skip_note(o, prop);
        return;
    }
    char cap[256] = "";
    int width = 0, align = 0, bevel = 1, own = 0, least = 0, most = 0, image = -1, click = 1;
    for (const char *l = text; *l;) {
        while (*l == ' ' || *l == '\r' || *l == '\n' || *l == '<')
            l++;
        const char *eol = l;
        while (*eol && *eol != '\r' && *eol != '\n')
            eol++;
        char line[512];
        snprintf(line, sizeof(line), "%.*s", (int)(eol - l), l);
        l = eol;
        char *eq = strchr(line, '=');
        size_t wl = strcspn(line, " \t>");
        if (!eq && wl == 4 && !strncmp(line, "item", 4)) {
            *cap = 0, width = panels ? 50 : 80, align = AX_TALEFTJUSTIFY, bevel = 1, own = 0;
            least = 0, most = sections ? 10000 : 0, image = -1, click = 1;
        } else if (!eq && wl == 3 && !strncmp(line, "end", 3)) {
            int i;
            if (panels) {
                i = ax_panels_add(c, width);
                ax_set_panel_text(c, i, cap);
                ax_set_panel_alignment(c, i, align);
                ax_set_panel_bevel(c, i, bevel);
                ax_set_panel_owner_draw(c, i, own);
            } else {
                i = ax_sections_add(c, cap, width);
                ax_set_section_alignment(c, i, align);
                ax_set_section_limits(c, i, least, most);
                ax_set_section_image(c, i, image);
                ax_set_section_click(c, i, click);
            }
        } else if (eq) {
            *eq = 0;
            char *name = line, *val = eq + 1;
            for (char *e = name + strlen(name); e > name && e[-1] == ' ';)
                *--e = 0;
            while (*val == ' ')
                val++;
            if (ieq(name, "Width"))
                width = atoi(val);
            else if (ieq(name, "MinWidth"))
                least = atoi(val);
            else if (ieq(name, "MaxWidth"))
                most = atoi(val);
            else if (ieq(name, "ImageIndex"))
                image = atoi(val);
            else if (ieq(name, "AllowClick"))
                click = !ieq(val, "False");
            else if (ieq(name, "Alignment"))
                align = ieq(val, "taRightJustify") ? AX_TARIGHTJUSTIFY : ieq(val, "taCenter") ? AX_TACENTER : AX_TALEFTJUSTIFY;
            else if (ieq(name, "Bevel"))
                bevel = !ieq(val, "pbNone");
            else if (ieq(name, "Style"))
                own = ieq(val, "psOwnerDraw");
            else if (ieq(name, "Text") || ieq(name, "Caption")) {
                char *s = xfm_unquote(val);
                snprintf(cap, sizeof(cap), "%s", s ? s : "");
                free(s);
            }
        }
    }
}

/* Picture.Data, Glyph.Data: Delphi's {hex}, a graphic's class name (Picture's: a length byte and the name), its
 * size (a bitmap's: 4 bytes), then the file's bytes (BMP, PNG, JPEG, GIF); 1 when it was a picture and set */
static int picture_data(AxControl *c, const char *prop, const char *text)
{
    size_t n = strlen(prop);
    int glyph = n >= 10 && !strcmp(prop + n - 10, "Glyph.Data");
    if (!glyph && !(n >= 12 && !strcmp(prop + n - 12, "Picture.Data")))
        return 0;
    unsigned char *b = malloc(strlen(text) / 2 + 1);
    size_t k = 0;
    int hi = -1;
    for (const char *p = text; *p && *p != '}'; p++) {
        int d = isdigit((unsigned char)*p) ? *p - '0' : isxdigit((unsigned char)*p) ? tolower((unsigned char)*p) - 'a' + 10 : -1;
        if (d < 0)
            continue;
        if (hi < 0)
            hi = d;
        else
            b[k++] = (unsigned char)(hi << 4 | d), hi = -1;
    }
    size_t at = 0;
    if (!glyph && k > 0 && b[0] > 0 && b[0] < 64 && (size_t)b[0] + 1 <= k && isalpha(b[1]))
        at = 1 + b[0];                      /* (TPngImage, TBitmap, TJPEGImage...) */
    uint32_t *px = NULL;
    int w = 0, h = 0;
    for (int tries = 0; tries < 2 && !px && at < k; tries++, at += 4)   /* (a bitmap's size before its file) */
        px = ax_decode_picture(b + at, (int)(k - at), &w, &h);
    free(b);
    if (!px)
        return 0;
    if (glyph)
        ax_glyph_key(px, w, h), ax_set_glyph_rgba(c, px, w, h);
    else
        ax_set_picture_rgba(c, px, w, h);
    free(px);
    return 1;
}

/* what a value depends on the others for: set after them */
static int is_late(const char *n)
{
    static const char *names[] = { "Position", "ItemIndex", "Value", "Selected", "Row", "Col", "ActivePageIndex",
                                   "TabIndex", "FilterIndex", "SelStart", "SelLength", "SelEnd", "Date", "Time", "EndDate", NULL };
    for (int i = 0; names[i]; i++)
        if (!strcmp(n, names[i]))
            return 1;
    return 0;
}

/* the designer's own, nothing at run time */
static int g_into;                          /* (A13 V7) a user control's own form's: its place is the control's */
static int g_uc;                            /* ax_xfm_into is at work */
static AxControl **g_made;                  /* what it made, all of it */
static int g_nmade, g_capmade;

static int designers(const char *n)
{
    if (g_into) {
        static const char *places[] = { "Left", "Top", "Width", "Height", "ClientWidth", "ClientHeight", "Caption", "Position",
                                        "BorderStyle", "BorderIcons", "FormStyle", "Visible", "Menu", "WindowState", "Icon.Data", NULL };
        for (int i = 0; places[i]; i++)
            if (!strcmp(n, places[i]))
                return 1;
    }
    static const char *names[] = { "PixelsPerInch", "TextHeight", "OldCreateOrder", "DesignSize", "ExplicitLeft",
                                   "ExplicitTop", "ExplicitWidth", "ExplicitHeight", "Font.Charset",
                                   "ParentBiDiMode", "Ctl3D", "ParentCtl3D", "StyleElements", "Version", "TabOrder" , NULL };
    for (int i = 0; names[i]; i++)
        if (!strcmp(n, names[i]))
            return 1;
    return !strncmp(n, "Touch.", 6);
}

struct ref {
    AxControl *c;
    char prop[48], target[64];
    int own;                                /* an Action's: what the object says of its own (AXO_*) */
};
static struct ref *g_refs;
static int g_nrefs, g_caprefs;

/* What of an action's an object with one has of its own: only what differs from the action's is in a VCL form's text (a
 * caption that is the object's name is a designer's, nobody's) */
static int own_of(const XfmObj *o)
{
    static const struct { const char *prop; int own; } t[] = {
        { "Enabled", AXO_ENABLED }, { "Visible", AXO_VISIBLE }, { "ShortCut", AXO_SHORTCUT }, { "Hint", AXO_HINT },
        { "ImageIndex", AXO_IMAGE } };
    int own = 0;
    char *cap = xfm_string(o, "Caption");
    if (cap && strcmp(cap, o->name))
        own |= AXO_CAPTION;
    free(cap);
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++)
        if (xfm_get(o, t[i].prop))
            own |= t[i].own;
    return own;
}

static int is_ref(const char *n)
{
    static const char *names[] = { "Associate", "FocusControl", "PopupMenu", "Images", "Action", "Menu", "ActivePage",
                                   "WindowMenu", "DropdownMenu", "DropDownMenu", NULL };
    for (int i = 0; names[i]; i++)
        if (!strcmp(n, names[i]))
            return 1;
    return 0;
}

/* A6b: a form's Font that is the designer's stock one (Delphi writes it always: MS Sans Serif or Tahoma 8pt,
 * Segoe UI 9pt, the window text's colour, no style) stays the system's, so a form looks as the system does */
static int stock_font(const XfmObj *o, const char *name)
{
    if (strncmp(name, "Font.", 5))
        return 0;
    char *fam = xfm_string(o, "Font.Name");
    int h = xfm_int(o, "Font.Height", 0), sz = xfm_int(o, "Font.Size", 0);
    int stock = (!fam || !strcmp(fam, "MS Sans Serif") || !strcmp(fam, "Tahoma") || !strcmp(fam, "Segoe UI")) &&
                (h == 0 || h == -11 || h == -12) && (sz == 0 || sz == 8 || sz == 9);
    free(fam);
    if (!stock)
        return 0;
    const char *v = xfm_get(o, name);
    if (!strcmp(name, "Font.Style"))
        return v && !strcmp(v, "[]");
    if (!strcmp(name, "Font.Color"))
        return v && (!strcmp(v, "clWindowText") || !strcmp(v, "clBlack"));
    return 1;
}

static int g_as_is;                         /* (A13 V4) a copy's words: in the language already, the program's from now on */

static void apply(AxControl *c, const XfmObj *o, AxXfmBinder bind, void *data)
{
    /* a label's AutoSize and WordWrap before its Width (Delphi writes them after it): with them as made, the width
     * would be its text's, none yet */
    if (c->kind == AX_LABEL) {
        const char *as = xfm_get(o, "AutoSize"), *ww = xfm_get(o, "WordWrap");
        if (as && strstr(as, "False"))
            ax_set_auto_size(c, 0);
        if (ww && strstr(ww, "True"))
            ax_set_word_wrap(c, 1);
    }
    /* lists first: the items before the index into them */
    for (int i = 0; i < o->nprops; i++) {
        const XfmProp *p = &o->props[i];
        const char *v = p->value;
        while (*v == ' ')
            v++;
        if (*v != '(')
            continue;
        char base[64];
        snprintf(base, sizeof(base), "%s", p->name);
        char *dot = strstr(base, ".Strings");
        if (dot)
            *dot = 0;
        char *lines = xfm_strings(o, p->name);
        AxValue val = { AXV_STR, 0, 0, lines ? lines : "" };
        if (lines && !g_as_is && ax_lang_translatable(base))     /* (A6d: Items in the language) */
            val.s = (char *)ax_lang_form_text(c, base, lines);
        int r = ax_member_set(c, base, NULL, 0, &val);
        if (r == AX_MEMBER_NONE && !strcmp(base, "Lines"))
            r = ax_member_set(c, "Text", NULL, 0, &val);
        if (r < 0)
            skip_note(o, p->name);
        free(lines);
    }
    /* then the rest; what depends on them (a position in its range, an index into a list) last */
    for (int i = 0; i < 2 * o->nprops; i++) {
        const XfmProp *p = &o->props[i % o->nprops];
        if ((i < o->nprops) == is_late(p->name))
            continue;
        const char *v = p->value;
        while (*v == ' ')
            v++;
        if (*v == '(' || designers(p->name))
            continue;
        if (c->kind == AX_FORM && stock_font(o, p->name))
            continue;                       /* (A6b: the system's font) */
        if (AX_NONVISUAL(c->kind) && (!strcmp(p->name, "Left") || !strcmp(p->name, "Top")))
            continue;                       /* (where the designer shows a timer, a menu, a dialog) */
        if (!strncmp(p->name, "On", 2) && isupper((unsigned char)p->name[2])) {
            if (bind)
                bind(c, p->name, v, data);
            continue;
        }
        if (*v == '<') {
            collection(c, o, p->name, v);
            continue;
        }
        if (*v == '{') {                    /* binary data: a picture, a glyph (others: skipped) */
            if (!picture_data(c, p->name, v))
                skip_note(o, p->name);
            continue;
        }
        if (is_ref(p->name)) {
            if (g_nrefs == g_caprefs) {
                g_caprefs = g_caprefs ? g_caprefs * 2 : 16;
                g_refs = realloc(g_refs, (size_t)g_caprefs * sizeof(*g_refs));
            }
            struct ref *r = &g_refs[g_nrefs++];
            r->c = c;
            r->own = strcmp(p->name, "Action") ? 0 : own_of(o);
            snprintf(r->prop, sizeof(r->prop), "%s", p->name);
            snprintf(r->target, sizeof(r->target), "%s", v);
            continue;
        }
        AxValue val;
        char *owned;
        if (!value_of(v, &val, &owned)) {
            skip_note(o, p->name);
            continue;
        }
        if (owned && !g_as_is && ax_lang_translatable(p->name))  /* (A6d: a quoted word in the language) */
            val.s = (char *)ax_lang_form_text(c, p->name, owned);
        int r = ax_member_set(c, p->name, NULL, 0, &val);
        if (r == AX_MEMBER_NONE && (!strncmp(p->name, "Font.", 5) || !strncmp(p->name, "Parent", 6)))
            r = AX_MEMBER_KEPT;             /* (a component with no font, no colour: nothing to set) */
        if (r < 0)
            skip_note(o, p->name);
        free(owned);
    }
}

static void make_kids(AxControl *parent, const XfmObj *o, AxXfmBinder bind, void *data)
{
    for (int i = 0; i < o->nkids; i++) {
        const XfmObj *k = o->kids[i];
        /* (a user control's menu bar: its menus are for PopupMenu) */
        AxControl *c = ax_create_component(g_uc && !strcmp(k->cls, "TMainMenu") ? "TPopupMenu" : k->cls, parent, k->name);
        if (!c) {
            skip_note(k, k->cls);
            continue;
        }
        if (g_uc) {
            if (g_nmade == g_capmade)
                g_made = realloc(g_made, (size_t)(g_capmade *= 2) * sizeof(*g_made));
            g_made[g_nmade++] = c;
        }
        apply(c, k, bind, data);
        if (k->nkids)
            make_kids(c, k, bind, data);
    }
}

static void resolve_refs(AxControl *form)
{
    for (int i = 0; i < g_nrefs; i++) {
        struct ref *r = &g_refs[i];
        AxControl *t = NULL;
        for (int j = 0; g_uc && j < g_nmade && !t; j++)
            if (!strcmp(g_made[j]->name, r->target))
                t = g_made[j];
        if (!t)
            t = ax_find(form, r->target);
        if (!t)
            continue;
        if (!strcmp(r->prop, "Associate"))
            ax_set_associate(r->c, t);
        else if (!strcmp(r->prop, "FocusControl"))
            ax_set_focus_control(r->c, t);
        else if (!strcmp(r->prop, "PopupMenu"))
            ax_set_popup_menu(r->c, t);
        else if (!strcmp(r->prop, "DropdownMenu") || !strcmp(r->prop, "DropDownMenu"))
            ax_set_drop_down_menu(r->c, t);
        else if (!strcmp(r->prop, "Images"))
            ax_set_images(r->c, t);
        else if (!strcmp(r->prop, "Action"))
            ax_link_action(r->c, t, r->own);
        else if (!strcmp(r->prop, "Menu"))
            ax_set_menu(r->c, t);
        else if (!strcmp(r->prop, "WindowMenu"))
            ax_set_window_menu(r->c, t);
        else if (!strcmp(r->prop, "ActivePage"))
            ax_set_active_page(r->c, t);
    }
    g_nrefs = 0;
}

void ax_xfm_apply(AxControl *c, const XfmObj *o)
{
    g_skipped[0] = 0;
    g_as_is = 1;
    apply(c, o, NULL, NULL);
    g_as_is = 0;
    resolve_refs(ax_form_of(c));
}

int ax_xfm_set(AxControl *c, const char *text)
{
    XfmObj *o = c ? xfm_read(text ? text : "", g_error, sizeof(g_error)) : NULL;
    if (!o)
        return 0;
    ax_xfm_apply(c, o);
    xfm_free(o);
    return 1;
}

char *ax_xfm_lines(const char *text, const char *object, const char *prop)
{
    char key[80], err[128];
    XfmObj *root = xfm_read(text ? text : "", err, sizeof(err)), *o = root ? xfm_find(root, object) : NULL;
    char *lines = NULL;
    snprintf(key, sizeof(key), "%s.Strings", prop);
    if (o && xfm_get(o, key))
        lines = xfm_strings(o, key);
    if (root)
        xfm_free(root);
    return lines;
}

/* the form in text into form (NULL: a new one); the form, NULL when the text is not one (ax_xfm_error says why) */
AxControl *ax_form_read_xfm(AxControl *form, const char *text, AxXfmBinder bind, void *data)
{
    g_skipped[0] = g_error[0] = 0;
    XfmObj *root = xfm_read(text ? text : "", g_error, sizeof(g_error));
    if (!root)
        return NULL;
    if (!form) {
        form = ax_create(AX_FORM, NULL, root->name);
        if (!form) {
            xfm_free(root);
            snprintf(g_error, sizeof(g_error), "no room for another form");
            return NULL;
        }
    } else if (root->name[0])
        ax_set_name(form, root->name);
    ax_begin_update(form);
    apply(form, root, bind, data);
    make_kids(form, root, bind, data);
    resolve_refs(form);
    ax_end_update(form);
    xfm_free(root);
    return form;
}

/* (A13 V7) a user control's form, in text, into control c: what is on it, its colours and its font; c keeps its place and
 * its size, and the controls follow it by their Anchors from the size of the design (*w, *h).  ax_xfm_made(0...): what was
 * made, till the next call */
int ax_xfm_into(AxControl *c, const char *text, int *w, int *h)
{
    int cw = ax_width(c), ch = ax_height(c);
    g_skipped[0] = g_error[0] = 0;
    XfmObj *root = xfm_read(text ? text : "", g_error, sizeof(g_error));
    if (!root)
        return 0;
    if (!g_made)
        g_made = malloc((size_t)(g_capmade = 32) * sizeof(*g_made));
    g_nmade = 0, g_uc = 1;
    *w = xfm_int(root, "ClientWidth", xfm_int(root, "Width", cw)), *h = xfm_int(root, "ClientHeight", xfm_int(root, "Height", ch));
    ax_begin_update(c->form);
    g_into = 1;
    apply(c, root, NULL, NULL);
    g_into = 0;
    ax_set_bounds(c, ax_left(c), ax_top(c), *w, *h);
    make_kids(c, root, NULL, NULL);
    resolve_refs(c);
    ax_set_bounds(c, ax_left(c), ax_top(c), cw, ch);
    ax_end_update(c->form);
    g_uc = 0;
    xfm_free(root);
    return 1;
}

AxControl *ax_xfm_made(int i)
{
    return i >= 0 && i < g_nmade ? g_made[i] : NULL;
}

AxControl *ax_form_load_xfm(AxControl *form, const char *path, AxXfmBinder bind, void *data)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(g_error, sizeof(g_error), "%s: not read", path);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *text = malloc((size_t)(n > 0 ? n : 0) + 1);
    size_t got = fread(text, 1, (size_t)(n > 0 ? n : 0), f);
    fclose(f);
    text[got] = 0;
    AxControl *r = ax_form_read_xfm(form, text, bind, data);
    free(text);
    return r;
}

/* C's binder: handlers from a table by name */
static void table_bind(AxControl *c, const char *event, const char *handler, void *data)
{
    const AxXfmHandler *t = data;
    for (; t && t->name; t++)
        if (!strcmp(t->name, handler)) {
            ax_on_event(c, event, t->fn, t->data);
            return;
        }
}

AxControl *ax_form_load_xfm_table(const char *path, const AxXfmHandler *handlers)
{
    return ax_form_load_xfm(NULL, path, table_bind, (void *)handlers);
}
