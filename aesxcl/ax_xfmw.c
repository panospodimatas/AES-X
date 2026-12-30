/* AESXCL: a form written as .xfm, Delphi's text form format (form/xfm.c writes the text) -- each control an object
 * of its VCL class and name, its place (Left, Top, Width, Height), and the design properties its descriptor has
 * (aesxcl/ncomp) whose values differ from a new control's of its class; its children inside it.  ax_form_read_xfm
 * makes the same form again.
 *
 * What is the form's own is written, what a composite makes for itself is not (a radio group's radio buttons: its
 * Items; a labelled edit's label: EditLabel.Caption; an action list's actions: Actions).  A grid layout (TLayout)
 * with no name is not written: its controls are, where it put them; a named one is a TPanel with no bevel.  A control array's element "opt(1)" is object opt_1 with Index = 1.  A picture is Picture.Data (a 32-bit
 * bitmap, as Delphi's TBitmap); lists are "<name>.Strings"; colours TColor's $00BBGGRR.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "form/xfm.h"
#include "ncomp/ncomp.h"

static AxControl *g_scratch;                /* a form never shown: a new control of each class, to compare with */

static int g_copying;                       /* (A13 V4) ax_copy_component's: one control, no rows, no children */

static AxControl *fresh(const char *cls)
{
    if (!g_scratch)
        g_scratch = ax_create(AX_FORM, NULL, "ax_xfm_defaults");
    for (int i = 0; g_scratch && i < g_scratch->nkids; i++)
        if (!strcmp(ax_class_name(g_scratch->kids[i]), cls) && !strcmp(g_scratch->kids[i]->name, cls))
            return g_scratch->kids[i];
    return g_scratch ? ax_create_component(cls, g_scratch, cls) : NULL;
}

/* a value as the .xfm writes it (malloc'd); NULL: not written */
static char *text_of(const NCMember *m, const AxValue *v)
{
    char b[64];
    switch (m->type) {
    case NCT_BOOL:
        return ax_strdup(v->i ? "True" : "False");
    case NCT_INT:
        snprintf(b, sizeof(b), "%lld", v->type == AXV_REAL ? (long long)v->r : v->i);
        return ax_strdup(b);
    case NCT_REAL:
        if (v->type == AXV_REAL && v->r != (double)(long long)v->r)
            snprintf(b, sizeof(b), "%.17g", v->r);
        else
            snprintf(b, sizeof(b), "%lld", v->type == AXV_REAL ? (long long)v->r : v->i);
        return ax_strdup(b);
    case NCT_COLOR:
        if (v->i < 0)                       /* a system colour */
            snprintf(b, sizeof(b), "%lld", v->i);
        else
            snprintf(b, sizeof(b), "$%08X", (unsigned)(v->i & 0xFFFFFF));
        return ax_strdup(b);
    case NCT_ENUM: {                        /* its word, as an identifier */
        const char *w = v->s && *v->s ? v->s : NULL;
        if (!w) {
            snprintf(b, sizeof(b), "%lld", v->i);
            return ax_strdup(b);
        }
        return ax_strdup(w);
    }
    default:                                /* text, a file's name */
        return xfm_quote(v->type == AXV_STR && v->s ? v->s : "");
    }
}

/* a 32-bit bitmap file of the pixels, as Delphi's Picture.Data has it ("TBitmap", its size, the file): hex text */
static char *bitmap_data(const uint32_t *px, int w, int h, int with_class)
{
    size_t img = (size_t)w * (size_t)h * 4, file = 14 + 40 + img, n = (with_class ? 8 : 0) + 4 + file;
    unsigned char *b = calloc(1, n), *p = b;
    if (with_class) {
        *p++ = 7;
        memcpy(p, "TBitmap", 7), p += 7;
    }
    p[0] = (unsigned char)file, p[1] = (unsigned char)(file >> 8), p[2] = (unsigned char)(file >> 16), p[3] = (unsigned char)(file >> 24);
    p += 4;
    unsigned char *f = p;
    f[0] = 'B', f[1] = 'M';
    f[2] = (unsigned char)file, f[3] = (unsigned char)(file >> 8), f[4] = (unsigned char)(file >> 16), f[5] = (unsigned char)(file >> 24);
    f[10] = 54;
    f[14] = 40;
    f[18] = (unsigned char)w, f[19] = (unsigned char)(w >> 8), f[20] = (unsigned char)(w >> 16), f[21] = (unsigned char)(w >> 24);
    f[22] = (unsigned char)h, f[23] = (unsigned char)(h >> 8), f[24] = (unsigned char)(h >> 16), f[25] = (unsigned char)(h >> 24);
    f[26] = 1, f[28] = 32;
    unsigned char *q = f + 54;
    for (int y = h - 1; y >= 0; y--)        /* (bottom up, B G R A) */
        for (int x = 0; x < w; x++) {
            uint32_t c = px[(size_t)y * (size_t)w + (size_t)x];
            *q++ = (unsigned char)c, *q++ = (unsigned char)(c >> 8), *q++ = (unsigned char)(c >> 16), *q++ = (unsigned char)(c >> 24);
        }
    /* {hex}: 64 hex digits a line */
    char *t = malloc(n * 2 + n / 32 * 4 + 8), *o = t;
    *o++ = '{';
    for (size_t i = 0; i < n; i++) {
        if (i % 32 == 0)
            *o++ = '\n';
        o += sprintf(o, "%02X", b[i]);
    }
    *o++ = '}', *o = 0;
    free(b);
    return t;
}

static int is_buddy_label(const AxControl *c)
{
    if (ax_is_edge(c))
        return 1;
    for (int i = 0; c->parent && i < c->parent->nkids; i++)
        if (c->parent->kids[i]->buddy_label == c)
            return 1;
    return 0;
}

static void write_control(XfmObj *root, XfmObj *parent, AxControl *c, int dx, int dy, const char *(*class_of)(AxControl *));

/* its children into o, at dx, dy from o's own corner (a grid without a name: its children, where it put them) */
static void write_kids(XfmObj *root, XfmObj *o, AxControl *c, int dx, int dy, const char *(*class_of)(AxControl *))
{
    if (c->variant == VAR_RADIOGROUP || c->kind == AX_ACTIONLIST)
        return;                             /* (its Items, its Actions) */
    for (int i = 0; i < c->nkids; i++) {
        AxControl *k = c->kids[i];
        if (is_buddy_label(k))
            continue;
        if (!strcmp(ax_class_name(k), "TLayout") && !k->name[0]) {
            write_kids(root, o, k, dx + k->left, dy + k->top, class_of);
            continue;
        }
        write_control(root, o, k, dx, dy, class_of);
    }
}

/* c into parent (there before its children, so that the names made are unique in the form) */
static void write_control(XfmObj *root, XfmObj *parent, AxControl *c, int dx, int dy, const char *(*class_of)(AxControl *))
{
    const char *cls = class_of ? class_of(c) : NULL;
    if (!cls)
        cls = ax_class_name(c);
    int panel = !strcmp(cls, "TLayout");    /* (a grid with a name or a place: a panel) */
    if (panel)
        cls = "TPanel";
    const NComp *comp = ncomp_find(cls);
    char name[64];
    const char *open = strchr(c->name, '('), *index = NULL;
    if (open) {                             /* an array's element: name_i, Index = i */
        snprintf(name, sizeof(name), "%.*s_%d", (int)(open - c->name), c->name, atoi(open + 1));
        index = open + 1;
    } else if (c->name[0])
        snprintf(name, sizeof(name), "%s", c->name);
    else                                    /* (one the program does not name: Label1, Label2...) */
        xfm_unique_name(root, cls, name, sizeof(name));
    XfmObj *o = xfm_new(cls, name);
    xfm_add(parent, o, -1);
    if (index) {
        char n[16];
        snprintf(n, sizeof(n), "%d", atoi(index));
        xfm_set(o, "Index", n);
    }
    if (!AX_NONVISUAL(c->kind) && c->kind != AX_MENUITEM && c->kind != AX_TABSHEET) {
        xfm_set_int(o, "Left", c->left + dx);
        xfm_set_int(o, "Top", c->top + dy);
        xfm_set_int(o, "Width", c->width);
        xfm_set_int(o, "Height", c->height);
    }
    static const char *aligns[] = { "alNone", "alTop", "alBottom", "alLeft", "alRight", "alClient" };
    if (c->align > 0 && c->align < 6 && c->kind != AX_TABSHEET)
        xfm_set(o, "Align", aligns[c->align]);
    if (panel) {
        xfm_set(o, "BevelOuter", "bvNone");
        xfm_set(o, "Caption", "''");
    }
    if (c->kind == AX_TABSHEET)
        xfm_set_string(o, "Caption", ax_caption(c));
    if (!c->enabled)
        xfm_set(o, "Enabled", "False");
    if (!c->visible && c->kind != AX_TABSHEET && !AX_NONVISUAL(c->kind))
        xfm_set(o, "Visible", "False");
    /* the descriptor's design properties that differ from a new one's */
    AxControl *def = comp && !panel ? fresh(cls) : NULL;
    for (int pass = 0; comp && !panel && pass < 2; pass++) {
        uint32_t n = 0;
        const NCMember *ms = pass ? ncomp_common(comp, &n) : comp->members;
        if (!pass)
            n = comp->nmembers;
        for (uint32_t i = 0; i < n; i++) {
            const NCMember *m = &ms[i];
            /* the design's, and what a program reads and writes (a timer's Interval, a menu item's Caption);
             * not a selection (SelStart...) */
            if (!((m->flags & NCM_DESIGN) || (m->flags & NCM_RW) == NCM_RW) || !m->name || m->type == NCT_SIZE ||
                (m->params && *m->params) || !strncmp(m->name, "Sel", 3))
                continue;
            if (!strcmp(m->name, "Width") || !strcmp(m->name, "Height") || !strcmp(m->name, "Enabled") ||
                !strcmp(m->name, "Visible") || !strcmp(m->name, "Name") || (c->kind == AX_PAGECONTROL && !strcmp(m->name, "Pages")))
                continue;
            if (g_copying && ((m->type == NCT_LIST && !strcmp(m->name, "Items") && c->variant != VAR_RADIOGROUP) ||
                              (c->kind == AX_RADIOBUTTON && !strcmp(m->name, "Checked")) ||
                              (m->type == NCT_FILE && !strcmp(m->name, "Picture"))))
                continue;                   /* (a list's own; two in a group; copied as it is) */
            if (m->type == NCT_FILE && (!strcmp(m->name, "Picture") || !strcmp(m->name, "Glyph"))) {
                int w, h;
                const uint32_t *px = ax_picture_pixels(c, &w, &h);
                if (px && w > 0 && h > 0) {
                    char key[32], *hex = bitmap_data(px, w, h, !strcmp(m->name, "Picture"));
                    snprintf(key, sizeof(key), "%s.Data", m->name);
                    xfm_set(o, key, hex);
                    free(hex);
                }
                continue;
            }
            AxValue v = { 0 }, d = { 0 };
            if (ax_member_get(c, m->name, NULL, 0, &v) < 0)
                continue;
            char *t = m->type == NCT_LIST ? ax_strdup(v.type == AXV_STR && v.s ? v.s : "") : text_of(m, &v);
            char *dt = NULL;
            if (def && ax_member_get(def, m->name, NULL, 0, &d) >= 0)
                dt = m->type == NCT_LIST ? ax_strdup(d.type == AXV_STR && d.s ? d.s : "") : text_of(m, &d);
            if (t && (!dt || strcmp(t, dt))) {
                if (m->type == NCT_LIST) {
                    char key[80];
                    snprintf(key, sizeof(key), "%s.Strings", m->name);
                    if (*t)
                        xfm_set_strings(o, key, t);
                } else
                    xfm_set(o, m->name, t);
            }
            free(t), free(dt);
        }
    }
    if (c->kind == AX_MENUITEM && !strcmp(ax_caption(c), "-"))
        xfm_set(o, "Caption", "'-'");
    if (c->kind == AX_MENUITEM && c->shortcut && *c->shortcut)  /* (as text: 'Ctrl+O') */
        xfm_set_string(o, "ShortCut", c->shortcut);
    if (!g_copying)
        write_kids(root, o, c, 0, 0, class_of);
}

AxControl *ax_copy_component(AxControl *c, const char *name)
{
    if (!c || c->kind == AX_FORM || !c->parent)
        return NULL;
    XfmObj *root = xfm_new("TForm", "copy");
    g_copying = 1;
    write_control(root, root, c, 0, 0, NULL);
    g_copying = 0;
    ax_begin_update(c->form);
    AxControl *n = root->nkids ? ax_create_component(root->kids[0]->cls, c->parent, name) : NULL;
    if (n) {
        int w, h;
        const uint32_t *px = ax_picture_pixels(c, &w, &h);
        ax_set_visible(n, 0);
        ax_xfm_apply(n, root->kids[0]);
        if (px && w > 0 && h > 0)
            ax_set_picture_rgba(n, px, w, h);
        for (int i = 0; c->kind == AX_PAGECONTROL && i < c->nkids; i++)     /* (its tabs: pages with nothing on them) */
            if (c->kids[i]->kind == AX_TABSHEET)
                ax_set_caption(ax_create(AX_TABSHEET, n, NULL), ax_caption(c->kids[i]));
        ax_set_visible(n, 0);
    }
    ax_end_update(c->form);
    xfm_free(root);
    return n;
}

char *ax_form_write_xfm(AxControl *form, const char *(*class_of)(AxControl *c))
{
    if (!form || form->kind != AX_FORM)
        return NULL;
    ax_realign(form);                       /* (its controls in their places, the form not shown) */
    XfmObj *root = xfm_new("TForm", form->name[0] ? form->name : "Form1");
    xfm_set_string(root, "Caption", ax_caption(form));
    xfm_set_int(root, "ClientWidth", ax_client_width(form));
    xfm_set_int(root, "ClientHeight", ax_client_height(form));
    if (form->f && form->f->menu)
        xfm_set(root, "Menu", form->f->menu->name);
    if (form->f->winmenu)
        xfm_set(root, "WindowMenu", form->f->winmenu->name);
    if (form->f->style != AX_FSNORMAL)
        xfm_set(root, "FormStyle", form->f->style == AX_FSMDICHILD ? "fsMDIChild" : form->f->style == AX_FSMDIFORM ? "fsMDIForm" : "fsStayOnTop");
    write_kids(root, root, form, 0, 0, class_of);
    char *text = xfm_write(root);
    xfm_free(root);
    return text;
}

int ax_form_save_xfm(AxControl *form, const char *path, const char *(*class_of)(AxControl *c))
{
    char *text = ax_form_write_xfm(form, class_of);
    FILE *f = text ? fopen(path, "wb") : NULL;
    int ok = f && fwrite(text, 1, strlen(text), f) == strlen(text);
    if (f)
        fclose(f);
    free(text);
    return ok;
}
