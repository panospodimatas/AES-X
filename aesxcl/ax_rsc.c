/* AESXCL (A3r): GEM resources as forms -- a .RSC made in a GEM resource editor (Interface, ResourceMaster, ORCS,
 * DRI's RCS, K-Resource...) loaded by the AES's rsrc_load, its dialog trees made AESXCL forms and its menu trees
 * main menus, each object a component by its type, flags and state, named by the editor's own names file beside it:
 *   .RSO  ORCS                 .HRD  Interface, ResourceMaster, ORCS
 *   .DEF  DRI's RCS 2, K-Resource (and .RSD, the same)      .DFN  DRI's RCS 1
 *   .H    a C header of the editor's (#define NAME n /* ... in tree TREE * /)
 * (the binary ones as ORCS reads them: rscview's fileio.c, th-otto).  The resource stays the program's, as GEM's:
 * rsrc_gaddr reaches its free strings and alerts as ever.
 *
 * Objects to components:
 *   G_BUTTON           EXIT, TOUCHEXIT or plain: a button (DEFAULT: Default and mrOK; a Cancel's: Cancel and
 *                      mrCancel; another EXIT: ModalResult 100 + its object); SELECTABLE alone: a check box; with
 *                      RBUTTON: a radio button; MagiC's group frame: a group box
 *   G_STRING, G_TEXT   a label (MagiC's underlined letter: its shortcut)
 *   G_BOXTEXT          a panel with its text
 *   G_FTEXT, G_FBOXTEXT  EDITABLE: an edit field (the template's '_'s its MaxLength, its text before it a label);
 *                      else a label
 *   G_BOX, G_IBOX      a panel (an IBOX's without a frame); its children in it
 *   G_BOXCHAR          a button of its character when it is clicked, else a label
 *   G_IMAGE, G_ICON    an image (and an icon's text a label under it)
 *   G_EDIT             a memo
 * DISABLED, HIDETREE and SELECTED are Enabled, Visible and Checked.  Each component keeps its object's number:
 * ax_rsc_control(form, obj) finds it, and ax_rsc_exit_object tells which EXIT button closed the form.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

/* ---- the names ------------------------------------------------------------------------------------------------ */

struct rname {
    short tree, obj;                        /* obj -1: the tree's own name */
    short type;                             /* a tree's AX_RT* */
    char name[33];
};

static struct rname *g_names;
static int g_nnames, g_capnames, g_ntrees;
static char g_path[1024], g_names_file[1024];

static void name_add(int tree, int obj, int type, const char *s, int len)
{
    if (tree < 0 || len <= 0)
        return;
    if (g_nnames == g_capnames) {
        g_capnames = g_capnames ? g_capnames * 2 : 64;
        g_names = realloc(g_names, (size_t)g_capnames * sizeof(*g_names));
    }
    struct rname *r = &g_names[g_nnames++];
    r->tree = (short)tree, r->obj = (short)obj, r->type = (short)type;
    if (len > 32)
        len = 32;
    int k = 0;
    for (int i = 0; i < len && s[i]; i++)
        if (s[i] != ' ')
            r->name[k++] = s[i];
    r->name[k] = 0;
    if (!k)
        g_nnames--;
}

static unsigned be16(const unsigned char *p) { return (unsigned)p[0] << 8 | p[1]; }
static unsigned long be32(const unsigned char *p) { return (unsigned long)be16(p) << 16 | be16(p + 2); }

/* the editor's tree kinds (ORCS's RT_*: DRI's numbers) */
static int rt_of(int dri)
{
    return dri >= AX_RTUNKNOWN && dri <= AX_RTFRIMG ? dri : AX_RTUNKNOWN;
}

/* ORCS's .RSO: "RSOH", its header's size, then comments, then each tree (its index, kind, name, comments) and
 * its objects (each its number, name, comments); lengths in a byte, words big-endian */
static int names_rso(const unsigned char *b, size_t n)
{
    if (n < 8 || memcmp(b, "RSOH", 4))
        return 0;
    size_t p = be32(b + 4);
#define SKIP_CMNT() for (; p < n;) { unsigned l = b[p++]; if (!l) break; p += l; }
#define RSO_NAME(dst, len) do { len = p < n ? b[p++] : 0; dst = (const char *)b + p; p += len; } while (0)
    SKIP_CMNT();
    while (p + 2 <= n) {
        unsigned tree = be16(b + p);
        p += 2;
        if (tree == 0xFFFF || p + 2 > n)
            break;
        unsigned type = be16(b + p);
        p += 2;
        const char *s;
        unsigned len;
        RSO_NAME(s, len);
        if (p > n)
            break;
        name_add((int)tree, -1, rt_of((int)type), s, (int)len);
        SKIP_CMNT();
        while (p + 2 <= n) {
            unsigned obj = be16(b + p);
            p += 2;
            if (obj == 0xFFFF)
                break;
            RSO_NAME(s, len);
            if (p > n)
                break;
            name_add((int)tree, (int)obj, 0, s, (int)len);
            SKIP_CMNT();
        }
    }
#undef SKIP_CMNT
#undef RSO_NAME
    return 1;
}

/* .HRD: a header of 8 bytes (version 1), then entries: kind, a filler, the tree's and the object's numbers (words,
 * big-endian), the name to a 0 */
static int names_hrd(const unsigned char *b, size_t n)
{
    if (n < 8 || be16(b) != 1)
        return 0;
    static const int kind[] = { AX_RTDIALOG, AX_RTMENU, AX_RTALERT, AX_RTFRSTR, AX_RTFRIMG };
    for (size_t p = 8; p + 6 <= n;) {
        int t = b[p];
        unsigned tree = be16(b + p + 2), obj = be16(b + p + 4);
        const char *s = (const char *)b + p + 6;
        size_t len = 0;
        while (p + 6 + len < n && s[len])
            len++;
        p += 6 + len + 1;
        if (t == 6)                         /* the end */
            break;
        if (t <= 4)
            name_add((int)tree, -1, kind[t], s, (int)len);
        else if (t == 5)
            name_add((int)tree, (int)obj, 0, s, (int)len);
    }
    return 1;
}

/* .DFN (DRI's RCS 1): records of 14 bytes -- a count (little-endian), the object's and the tree's numbers, the
 * tree's kind, tree name (0) or object name (1), the name in 8 */
static int names_dfn(const unsigned char *b, size_t n)
{
    if (n < 14)
        return 0;
    size_t count = (size_t)(b[0] | b[1] << 8);
    if (!count || count * 14 > n)
        count = n / 14;
    for (size_t i = 0; i < count; i++) {
        const unsigned char *r = b + i * 14;
        int obidx = r[2], treeidx = r[3], ttype = r[4], ntype = r[5];
        if (ntype == 1 && ttype == 0)
            name_add(treeidx, obidx, 0, (const char *)r + 6, 8);
        else if (ntype == 1)                /* a free string's, a free image's */
            name_add(obidx, -1, ttype == 1 ? AX_RTFRSTR : AX_RTFRIMG, (const char *)r + 6, 8);
        else
            name_add(obidx, -1, rt_of(ttype), (const char *)r + 6, 8);
    }
    return 1;
}

/* .DEF, .RSD (DRI's RCS 2, K-Resource): records of 16 bytes -- a count and flags (words, big-endian), the tree's
 * and the object's numbers, tree name (0) or object name (1), the tree's kind, the name in 8 */
static int names_def(const unsigned char *b, size_t n)
{
    if (n < 16)
        return 0;
    for (size_t p = 0; p + 16 <= n; p += 16) {
        const unsigned char *r = b + p;
        int treeidx = r[4], obidx = r[5], ntype = r[6], ttype = r[7];
        if (ntype == 0)
            name_add(obidx, -1, rt_of(ttype), (const char *)r + 8, 8);
        else if (ntype == 1)
            name_add(treeidx, obidx, 0, (const char *)r + 8, 8);
    }
    return 1;
}

/* a C header: "#define NAME n /* ... * /", a tree's comment saying its kind (menu, form/dialog, alert...), an
 * object's naming its tree ("in tree T", "dans l'arbre T", "im Baum T"); without comments, a define after a tree's
 * is its object */
static int names_h(const unsigned char *b, size_t n)
{
    char *text = malloc(n + 1);
    memcpy(text, b, n);
    text[n] = 0;
    int tree = -1, found = 0;
    for (char *line = text; line && *line;) {
        char *nl = strchr(line, '\n');
        if (nl)
            *nl = 0;
        char name[64], rest[256] = "";
        long v;
        if (sscanf(line, " #define %63s %ld%255[^\n]", name, &v, rest) >= 2 && strncmp(name, "NUM_", 4) &&
            strncmp(name, "RSC_", 4)) {
            for (char *r = rest; *r; r++)
                *r = (char)tolower((unsigned char)*r);
            const char *in = strstr(rest, "in tree ");
            const char *arbre = strstr(rest, "l'arbre ");
            const char *baum = strstr(rest, "im baum ");
            int is_obj = in || arbre || baum || strstr(rest, "object");
            int kind = strstr(rest, "menu") ? AX_RTMENU : strstr(rest, "alert") ? AX_RTALERT
                     : strstr(rest, "form") || strstr(rest, "dialog") ? AX_RTDIALOG
                     : strstr(rest, "free string") || strstr(rest, "string") ? AX_RTFRSTR
                     : strstr(rest, "image") ? AX_RTFRIMG : AX_RTUNKNOWN;
            if (!is_obj && (rest[0] || tree < 0)) {
                if (kind != AX_RTFRSTR && kind != AX_RTFRIMG)
                    tree = (int)v;
                name_add((int)v, -1, kind, name, (int)strlen(name));
            } else if (tree >= 0)
                name_add(tree, (int)v, 0, name, (int)strlen(name));
            found = 1;
        }
        line = nl ? nl + 1 : NULL;
    }
    free(text);
    return found;
}

static unsigned char *read_all(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len < 0 || len > (16 << 20)) {
        fclose(f);
        return NULL;
    }
    unsigned char *b = malloc((size_t)len + 1);
    *n = fread(b, 1, (size_t)len, f);
    fclose(f);
    return b;
}

/* the names file beside the resource, in ORCS's order, then a C header */
static void load_names(const char *rsc)
{
    static const struct { const char *ext; int (*read)(const unsigned char *, size_t); } kinds[] = {
        { "rso", names_rso }, { "hrd", names_hrd }, { "dfn", names_dfn }, { "rsd", names_def }, { "def", names_def },
        { "h", names_h } };
    g_nnames = 0;
    g_names_file[0] = 0;
    char base[1024];
    snprintf(base, sizeof(base), "%s", rsc);
    char *dot = strrchr(base, '.'), *sl = strrchr(base, '\\'), *sl2 = strrchr(base, '/');
    if (dot && dot > sl && dot > sl2)
        *dot = 0;
    for (size_t k = 0; k < sizeof(kinds) / sizeof(kinds[0]); k++)
        for (int up = 0; up < 2; up++) {
            char p[1100], ext[8];
            snprintf(ext, sizeof(ext), "%s", kinds[k].ext);
            for (char *e = ext; up && *e; e++)
                *e = (char)toupper((unsigned char)*e);
            snprintf(p, sizeof(p), "%s.%s", base, ext);
            size_t n;
            unsigned char *b = read_all(p, &n);
            if (!b)
                continue;
            int ok = kinds[k].read(b, n);
            free(b);
            if (ok) {
                snprintf(g_names_file, sizeof(g_names_file), "%s", p);
                return;
            }
            g_nnames = 0;
        }
}

/* ---- the resource ---------------------------------------------------------------------------------------------- */

static OBJECT *tree_at(int i)
{
    OBJECT *t = NULL;
    return i >= 0 && rsrc_gaddr(R_TREE, (short)i, &t) && t ? t : NULL;
}

int ax_rsc_load(const char *path)
{
    if (!path || !rsrc_load(path))
        return 0;
    snprintf(g_path, sizeof(g_path), "%s", path);
    g_ntrees = 0;
    while (tree_at(g_ntrees))
        g_ntrees++;
    load_names(path);
    return 1;
}

const char *ax_rsc_names_file(void) { return g_names_file; }
int ax_rsc_tree_count(void) { return g_ntrees; }

static const struct rname *find_name(int tree, int obj, int trees_only)
{
    for (int i = 0; i < g_nnames; i++)
        if (g_names[i].tree == tree && g_names[i].obj == obj &&
            (!trees_only || (g_names[i].type != AX_RTFRSTR && g_names[i].type != AX_RTFRIMG)))
            return &g_names[i];
    return NULL;
}

const char *ax_rsc_tree_name(int tree)
{
    const struct rname *r = find_name(tree, -1, 1);
    return r ? r->name : "";
}

const char *ax_rsc_object_name(int tree, int obj)
{
    const struct rname *r = find_name(tree, obj, 0);
    return r ? r->name : "";
}

/* a tree's kind: the editor's, else a menu when it has titles, else a dialog */
int ax_rsc_tree_type(int tree)
{
    const struct rname *r = find_name(tree, -1, 1);
    if (r && r->type != AX_RTUNKNOWN && r->type != AX_RTFREE)
        return r->type;
    OBJECT *t = tree_at(tree);
    if (!t)
        return AX_RTUNKNOWN;
    for (int i = 0;; i++) {
        if ((t[i].ob_type & 0xFF) == G_TITLE)
            return AX_RTMENU;
        if (t[i].ob_flags & OF_LASTOB || i > 4096)
            break;
    }
    return r && r->type == AX_RTFREE ? AX_RTFREE : AX_RTDIALOG;
}

int ax_rsc_tree_index(const char *name)
{
    if (!name || !*name)
        return -1;
    for (int i = 0; i < g_nnames; i++)
        if (g_names[i].obj < 0 && g_names[i].type != AX_RTFRSTR && g_names[i].type != AX_RTFRIMG &&
            !strcmp(g_names[i].name, name))
            return g_names[i].tree;
    char *end;
    long v = strtol(name, &end, 10);
    return !*end && v >= 0 && v < g_ntrees ? (int)v : -1;
}

/* ---- objects to components ----------------------------------------------------------------------------------- */

struct ctx {
    int tree;                               /* the resource's, -1: a program's own */
    const char *const *names;               /* a program's own names by object number */
    int nnames;
    AxControl *form;
};

static void obj_name(const struct ctx *x, int obj, char *out, size_t room)
{
    const char *s = x->tree >= 0 ? ax_rsc_object_name(x->tree, obj) : obj < x->nnames && x->names[obj] ? x->names[obj] : "";
    if (*s)
        snprintf(out, room, "%s", s);
    else
        snprintf(out, room, "Obj%d", obj);
}

/* a caption with MagiC's underlined letter as its shortcut ('&' before it; '&' itself doubled) */
static char *caption_of(const char *s, int ul)
{
    if (!s)
        s = "";
    while (*s == ' ' && ul != 0)            /* (GEM's leading spaces: the underline counts them) */
        s++, ul--;
    size_t n = strlen(s);
    char *o = malloc(2 * n + 2), *w = o;
    for (size_t i = 0; i < n; i++) {
        if (ul < 0 && s[i] == '[') {        /* FlyDials' and WinDom's: "[X" its shortcut, "[[" a '[' */
            if (s[i + 1] == '[')
                *w++ = '[', i++;
            else if (s[i + 1])
                *w++ = '&';
            continue;
        }
        if ((int)i == ul)
            *w++ = '&';
        if (s[i] == '&')
            *w++ = '&';
        *w++ = s[i];
    }
    while (w > o && w[-1] == ' ')
        w--;
    *w = 0;
    return o;
}

static int is_cancel(const char *s)
{
    static const char *words[] = { "cancel", "abbruch", "abbrechen", "annuler", "annulla", "cancelar", "afbreken",
                                   "avbryt", "ακύρωση", NULL };
    char low[64];
    int k = 0;
    for (; s && *s && k < 63; s++)
        if (*s != ' ' && *s != '&')
            low[k++] = (char)tolower((unsigned char)*s);
    low[k] = 0;
    for (int i = 0; words[i]; i++)
        if (!strcmp(low, words[i]))
            return 1;
    return 0;
}

/* GEM's 16 colours */
static const uint32_t gem_rgb[16] = { 0xFFFFFF, 0x000000, 0xFF0000, 0x00FF00, 0x0000FF, 0x00FFFF, 0xFFFF00, 0xFF00FF,
                                      0xC0C0C0, 0x808080, 0x800000, 0x008000, 0x000080, 0x008080, 0x808000, 0x800080 };

static int bit_at(const void *data, int wb, int x, int y)
{
    const uint16_t *w = data;               /* (the AES gave them in the program's own word order) */
    return (w[(y * wb + x / 8) / 2] >> (15 - (x & 15))) & 1;
}

static void put_image(AxControl *img, const void *mask, const void *data, int wb, int w, int h, uint32_t fg, uint32_t bg)
{
    uint32_t *px = calloc((size_t)w * h, sizeof(uint32_t));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            px[y * w + x] = data && bit_at(data, wb, x, y) ? 0xFF000000u | fg
                          : mask && bit_at(mask, wb, x, y) ? 0xFF000000u | bg : 0;
    ax_set_picture_rgba(img, px, w, h);
    free(px);
}

static AxControl *make_obj(AxControl *parent, OBJECT *t, short o, const struct ctx *x, int ox, int oy);

static void make_kids(AxControl *parent, OBJECT *t, short i, const struct ctx *x, int ox, int oy)
{
    for (short c = t[i].ob_head; c != NIL && c != i; c = t[c].ob_next)
        make_obj(parent, t, c, x, ox, oy);
}

/* GEM's rows (16 pixels: its 8x16 font's) are too low for the system's controls: a row is made as high as a
 * control of the system's wants, and everything down a dialog with it; across, GEM's 8 pixels a character stay */
static int g_row = 16;
static int sy(int v) { return (v * g_row + (v >= 0 ? 8 : -8)) / 16; }

/* a one-row control: its native height, in the middle of its row */
static void fit_row(AxControl *c, int top, int rowh)
{
    if (!c)
        return;
    int lh = ax_line_height(), nh;
    switch (ax_kind(c)) {
    case AX_BUTTON: nh = rowh - 2 < 25 ? rowh - 2 : 25; break;
    case AX_EDIT: case AX_PANEL: nh = rowh - 2 < 23 ? rowh - 2 : 23; break;
    case AX_CHECKBOX: case AX_RADIOBUTTON: nh = lh + 4; break;
    default: nh = lh + 2; break;
    }
    if (nh > rowh)
        nh = rowh;
    ax_set_bounds(c, ax_left(c), top + (rowh - nh) / 2, ax_width(c), nh);
}

static AxControl *put(AxKind k, AxControl *parent, const char *name, int l, int tp, int w, int h)
{
    AxControl *c = ax_create(k, parent, name);
    if (c)
        ax_set_bounds(c, l, tp, w, h);
    return c;
}

static AxControl *make_obj(AxControl *parent, OBJECT *t, short o, const struct ctx *x, int ox, int oy)
{
    OBJECT *ob = &t[o];
    unsigned type = ob->ob_type & 0xFF, flags = ob->ob_flags, state = ob->ob_state;
    unsigned us = (state >> 8) & 0xFF;
    int magic = (state & OS_WHITEBAK) != 0;
    int l = ox + ob->ob_x, tp = oy + sy(ob->ob_y), w = ob->ob_width, h = sy(ob->ob_y + ob->ob_height) - sy(ob->ob_y);
    int one_row = ob->ob_height <= 20;      /* (GEM's one row: a button, a field, a line of text) */
    char name[64];
    obj_name(x, o, name, sizeof(name));
    AxControl *c = NULL;
    int container = 0;
    switch (type) {
    case G_BUTTON: {
        const char *s = ob->ob_spec.free_string;
        int frame = (magic && us == 0xFE) ||  /* MagiC's group frame; a button that is not clicked and higher
                                               * than a row: WinDom's and FlyDials' frames, their title on top */
                    (!(flags & (OF_SELECTABLE | OF_EXIT | OF_TOUCHEXIT | OF_DEFAULT)) && ob->ob_height > 24);
        if (frame) {
            c = put(AX_GROUPBOX, parent, name, l, tp, w, h);
            char *cap = caption_of(s, -1);
            ax_set_caption(c, cap);
            free(cap);
            container = 1;
            break;
        }
        int ul = magic && us != 0xFF ? (int)(us & 0x7F) : -1;
        char *cap = caption_of(s, ul);
        if ((flags & OF_SELECTABLE) && !(flags & (OF_EXIT | OF_TOUCHEXIT)))
            c = put(flags & OF_RBUTTON ? AX_RADIOBUTTON : AX_CHECKBOX, parent, name, l, tp, w, h);
        else {
            c = put(AX_BUTTON, parent, name, l, tp, w, h);
            if (c && (flags & OF_DEFAULT))
                ax_set_default(c, 1);
            if (c && (flags & OF_EXIT)) {
                int cancel = !(flags & OF_DEFAULT) && is_cancel(cap);
                if (cancel)
                    ax_set_cancel(c, 1);
                ax_set_modal_result(c, flags & OF_DEFAULT ? AX_MROK : cancel ? AX_MRCANCEL : 100 + o);
            }
        }
        if (c) {
            ax_set_caption(c, cap);
            if ((c->kind == AX_CHECKBOX || c->kind == AX_RADIOBUTTON) && (state & OS_SELECTED))
                c->checked = AX_CBCHECKED;  /* (as it was made: no OnClick) */
        }
        free(cap);
        break;
    }
    case G_STRING: {
        int ul = magic && us != 0xFF && us != 0xFE ? (int)(us & 0x7F) : -1;
        char *cap = caption_of(ob->ob_spec.free_string, ul);
        c = put(AX_LABEL, parent, name, l, tp, w, h);
        if (c)
            ax_set_caption(c, cap);
        free(cap);
        break;
    }
    case G_TEXT:
    case G_BOXTEXT:
    case G_FTEXT:
    case G_FBOXTEXT: {
        TEDINFO *te = ob->ob_spec.tedinfo;
        const char *txt = te && te->te_ptext ? te->te_ptext : "";
        if (*txt == '@')                    /* RCS's: an empty text */
            txt = "";
        if ((type == G_FTEXT || type == G_FBOXTEXT) && (flags & OF_EDITABLE) && te) {
            const char *tm = te->te_ptmplt ? te->te_ptmplt : "";
            int n = (int)strlen(tm), fu = -1, lu = -1, cells = 0;
            for (int i = 0; i < n; i++)
                if (tm[i] == '_') {
                    if (fu < 0)
                        fu = i;
                    lu = i, cells++;
                }
            int cw = n > 0 ? w / n : 8;
            if (cw < 4)
                cw = 8;
            int after = 0;                  /* where its prompt ends, in the system's font */
            if (fu > 0) {                   /* its prompt: a label before it */
                char pre[256];
                snprintf(pre, sizeof(pre), "%.*s", fu, tm);
                for (int e = (int)strlen(pre); e > 0 && pre[e - 1] == ' ';)
                    pre[--e] = 0;
                char ln[80];
                snprintf(ln, sizeof(ln), "%s_Label", name);
                AxControl *lab = put(AX_LABEL, parent, ln, l, tp, fu * cw, h);
                if (one_row)
                    fit_row(lab, tp, h);
                if (lab) {
                    ax_set_caption(lab, pre);
                    after = ax_left(lab) + ax_width(lab) + 6;
                }
            }
            int el = l + (fu > 0 ? fu * cw : 0), ew = (lu >= fu ? lu - fu + 1 : cells) * cw + 8;
            if (el < after)
                el = after;
            c = put(AX_EDIT, parent, name, el, tp, ew < 40 ? 40 : ew, h);
            if (c) {
                ax_set_max_length(c, cells);
                ax_set_text(c, txt);       /* (its validation string, te_pvalid: not yet applied) */
            }
            break;
        }
        int bordered = type == G_BOXTEXT || type == G_FBOXTEXT;
        c = put(bordered ? AX_PANEL : AX_LABEL, parent, name, l, tp, w, h);
        if (c) {
            ax_set_caption(c, txt);
            int just = te ? te->te_just : 0;
            ax_set_alignment(c, just == 1 ? AX_TARIGHTJUSTIFY : just == 2 ? AX_TACENTER : AX_TALEFTJUSTIFY);
            if (bordered)
                ax_set_bevel_outer(c, te && te->te_thickness ? AX_BVLOWERED : AX_BVNONE);
            else
                ax_set_auto_size(c, 0), ax_set_bounds(c, l, tp, w, h);
        }
        break;
    }
    case G_BOXCHAR: {
        char ch[2] = { (char)((unsigned long)ob->ob_spec.index >> 24), 0 };
        int clickable = (flags & (OF_SELECTABLE | OF_EXIT | OF_TOUCHEXIT)) != 0;
        c = put(clickable ? AX_BUTTON : AX_LABEL, parent, name, l, tp, w, h);
        if (c)
            ax_set_caption(c, ch);
        break;
    }
    case G_IMAGE: {
        BITBLK *bb = ob->ob_spec.bitblk;
        c = put(AX_IMAGE, parent, name, l, tp, w, h);
        if (c && bb && bb->bi_pdata)
            put_image(c, NULL, bb->bi_pdata, bb->bi_wb, bb->bi_wb * 8, bb->bi_hl, gem_rgb[bb->bi_color & 15], 0);
        break;
    }
    case G_ICON:
    case G_CICON: {
        ICONBLK *ib = ob->ob_spec.iconblk;
        if (!ib) {
            c = put(AX_PANEL, parent, name, l, tp, w, h);
            break;
        }
        int wb = (ib->ib_wicon + 15) / 16 * 2;
        c = put(AX_IMAGE, parent, name, l + ib->ib_xicon, tp + ib->ib_yicon, ib->ib_wicon, ib->ib_hicon);
        if (c)
            put_image(c, ib->ib_pmask, ib->ib_pdata, wb, ib->ib_wicon, ib->ib_hicon,
                      gem_rgb[(ib->ib_char >> 12) & 15], gem_rgb[(ib->ib_char >> 8) & 15]);
        if (ib->ib_ptext && *ib->ib_ptext && ib->ib_wtext > 0) {
            char ln[80];
            snprintf(ln, sizeof(ln), "%s_Text", name);
            AxControl *lab = put(AX_LABEL, parent, ln, l + ib->ib_xtext, tp + ib->ib_ytext, ib->ib_wtext, ib->ib_htext);
            if (lab) {
                ax_set_caption(lab, ib->ib_ptext);
                ax_set_alignment(lab, AX_TACENTER);
                ax_set_auto_size(lab, 0), ax_set_bounds(lab, l + ib->ib_xtext, tp + ib->ib_ytext, ib->ib_wtext, ib->ib_htext);
            }
        }
        break;
    }
    case G_EDIT:
        c = put(AX_MEMO, parent, name, l, tp, w, h);
        break;
    default: {                              /* G_BOX, G_IBOX and anything else: a panel */
        c = put(AX_PANEL, parent, name, l, tp, w, h);
        if (c) {
            ax_set_caption(c, "");
            int border = (signed char)(((unsigned long)ob->ob_spec.index >> 16) & 0xFF);
            ax_set_bevel_outer(c, type == G_BOX && border ? AX_BVLOWERED : AX_BVNONE);
        }
        container = 1;
        break;
    }
    }
    if (!c)
        return NULL;
    if (one_row && type != G_IMAGE && type != G_ICON && type != G_CICON && ax_kind(c) != AX_GROUPBOX)
        fit_row(c, tp, h);
    c->rsc_obj = o;
    if (state & OS_DISABLED)
        ax_set_enabled(c, 0);
    if (flags & OF_HIDETREE)
        ax_set_visible(c, 0);
    if (ob->ob_head != NIL) {
        if (container)
            make_kids(c, t, o, x, 0, 0);
        else
            make_kids(parent, t, o, x, l, tp);  /* (an object's children in its place, in its parent) */
    }
    return c;
}

/* the right and bottom edges of an object's children, in pixels from the root */
static void extent(OBJECT *t, short i, int x, int y, int *r, int *b)
{
    for (short c = t[i].ob_head; c != NIL && c != i; c = t[c].ob_next) {
        if (t[c].ob_flags & OF_HIDETREE)
            continue;
        int cx = x + t[c].ob_x, cy = y + t[c].ob_y;
        if (cx + t[c].ob_width > *r)
            *r = cx + t[c].ob_width;
        if (cy + t[c].ob_height > *b)
            *b = cy + t[c].ob_height;
        extent(t, c, cx, cy, r, b);
    }
}

static AxControl *form_of_tree(OBJECT *t, const char *name, const struct ctx *xin)
{
    if (!t)
        return NULL;
    struct ctx x = *xin;
    AxControl *f = ax_create(AX_FORM, NULL, name && *name ? name : "Dialog");
    if (!f)
        return NULL;
    x.form = f;
    ax_set_caption(f, name && *name ? name : "Dialog");
    ax_set_border_style(f, AX_BSDIALOG);
    ax_set_form_position(f, AX_POSCREENCENTER);
    g_row = ax_line_height() + 9;           /* (Windows's 9-point UI font: 16, rows of 25) */
    if (g_row < 16)
        g_row = 16;
    int ex = t[0].ob_width, ey = t[0].ob_height;   /* everything in it: some objects reach past the root's box */
    extent(t, 0, 0, 0, &ex, &ey);
    ax_set_client_size(f, ex + 6, sy(ey) + 8);
    f->rsc_obj = 0;
    f->f->exit_obj = -1;
    ax_begin_update(f);
    make_kids(f, t, 0, &x, 0, 0);
    ax_end_update(f);
    return f;
}

AxControl *ax_form_from_rsc(int tree)
{
    OBJECT *t = tree_at(tree);
    struct ctx x = { tree, NULL, 0, NULL };
    return form_of_tree(t, ax_rsc_tree_name(tree), &x);
}

AxControl *ax_form_from_tree(void *tree, const char *name, const char *const *names, int nnames)
{
    struct ctx x = { -1, names, nnames, NULL };
    return form_of_tree(tree, name, &x);
}

AxControl *ax_form_load_rsc(const char *path, const char *tree)
{
    if (strcmp(path ? path : "", g_path) && !ax_rsc_load(path))
        return NULL;
    int i = ax_rsc_tree_index(tree);
    return i >= 0 ? ax_form_from_rsc(i) : NULL;
}

/* ---- menus ----------------------------------------------------------------------------------------------------- */

/* "  Open...     ^O": the caption and its shortcut ("Ctrl+O") */
static void menu_caption(const char *s, char *cap, size_t room, char *sc, size_t scroom)
{
    while (s && *s == ' ')
        s++;
    snprintf(cap, room, "%s", s ? s : "");
    sc[0] = 0;
    for (int e = (int)strlen(cap); e > 0 && cap[e - 1] == ' ';)
        cap[--e] = 0;
    char *gap = strstr(cap, "  ");
    if (!gap)
        return;
    char *key = gap;
    while (*key == ' ')
        key++;
    if (*key == '^' && key[1])
        snprintf(sc, scroom, "Ctrl+%s", key + 1);
    else if ((*key == 7 || *key == 1) && key[1])   /* Atari's Alternate and Control signs */
        snprintf(sc, scroom, "%s+%s", *key == 7 ? "Alt" : "Ctrl", key + 1);
    else if (key[0] == 'F' && isdigit((unsigned char)key[1]))
        snprintf(sc, scroom, "%s", key);
    else
        return;
    *gap = 0;
}

static int is_line(const char *s)
{
    int dashes = 0;
    for (; s && *s; s++)
        if (*s == '-')
            dashes++;
        else if (*s != ' ')
            return 0;
    return dashes > 0;
}

static AxControl *ax_menu_from_rsc_tree(AxControl *form, OBJECT *t, const struct ctx *x)
{
    if (!form || !t)
        return NULL;
    short bar = t[0].ob_head, active = bar != NIL ? t[bar].ob_head : NIL, screen = bar != NIL ? t[bar].ob_next : NIL;
    if (active == NIL || screen == NIL || screen == 0)
        return NULL;
    char mname[64];
    snprintf(mname, sizeof(mname), "%s", x->tree >= 0 && *ax_rsc_tree_name(x->tree) ? ax_rsc_tree_name(x->tree) : "MainMenu1");
    AxControl *menu = ax_create(AX_MAINMENU, form, mname);
    short drop = t[screen].ob_head;
    int first = 1;
    for (short ti = t[active].ob_head; ti != NIL && ti != active; ti = t[ti].ob_next, first = 0) {
        char name[64], cap[256], sc[32];
        obj_name(x, ti, name, sizeof(name));
        menu_caption(t[ti].ob_spec.free_string, cap, sizeof(cap), sc, sizeof(sc));
        AxControl *top = ax_create(AX_MENUITEM, menu, name);
        if (!top)
            break;
        top->rsc_obj = ti;
        ax_set_caption(top, cap);
        if (drop == NIL || drop == screen)
            continue;
        for (short it = t[drop].ob_head; it != NIL && it != drop; it = t[it].ob_next) {
            const char *s = (t[it].ob_type & 0xFF) == G_STRING ? t[it].ob_spec.free_string : "";
            if (is_line(s)) {
                if (first)                  /* the desk's: its accessories' places after the line go */
                    break;
                AxControl *sep = ax_create(AX_MENUITEM, top, "");
                if (sep)
                    ax_set_caption(sep, "-");
                continue;
            }
            obj_name(x, it, name, sizeof(name));
            menu_caption(s, cap, sizeof(cap), sc, sizeof(sc));
            AxControl *mi = ax_create(AX_MENUITEM, top, name);
            if (!mi)
                break;
            mi->rsc_obj = it;
            ax_set_caption(mi, cap);
            if (*sc)
                ax_set_short_cut(mi, sc);
            if (t[it].ob_state & OS_DISABLED)
                ax_set_enabled(mi, 0);
            if (t[it].ob_state & OS_CHECKED)
                mi->checked = AX_CBCHECKED;
        }
        drop = t[drop].ob_next;
    }
    ax_set_menu(form, menu);
    return menu;
}

AxControl *ax_menu_from_rsc(AxControl *form, int tree)
{
    struct ctx x = { tree, NULL, 0, form };
    return ax_menu_from_rsc_tree(form, tree_at(tree), &x);
}

AxControl *ax_menu_from_tree(AxControl *form, void *tree, const char *const *names, int nnames)
{
    struct ctx x = { -1, names, nnames, form };
    return ax_menu_from_rsc_tree(form, tree, &x);
}

/* ---- by object number ----------------------------------------------------------------------------------------- */

static AxControl *by_obj(const AxControl *c, int obj, int menus)
{
    for (int i = 0; i < c->nkids; i++) {
        AxControl *k = c->kids[i];
        int is_menu = k->kind == AX_MAINMENU || k->kind == AX_MENUITEM;
        if (is_menu != menus)               /* (a dialog's numbers and its menu's are of two trees) */
            continue;
        if (k->rsc_obj == obj && k->kind != AX_MAINMENU)
            return k;
        AxControl *f = by_obj(k, obj, menus);
        if (f)
            return f;
    }
    return NULL;
}

AxControl *ax_rsc_control(const AxControl *form, int obj) { return form ? by_obj(form, obj, 0) : NULL; }
AxControl *ax_rsc_menu_item(const AxControl *form, int obj) { return form ? by_obj(form, obj, 1) : NULL; }
int ax_rsc_object(const AxControl *c) { return c ? c->rsc_obj : -1; }
int ax_rsc_exit_object(const AxControl *form) { return form && form->f ? form->f->exit_obj : -1; }
