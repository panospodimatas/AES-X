/*
 * gx (AES Everywhere A5): forms as nformc -ax writes them, made on AESXCL.  Each layout an AESXCL grid (TLayout;
 * a page control's columns its sheets, each a grid; a splitter's two halves grids beside an AESXCL splitter; a
 * panel, group box, tool bar or scroll box a framed grid), each cell's component made by its .nform word and named
 * as the .nform names it (an array's element "name(i)"), its properties set as the .nform writes them, through the
 * components' descriptors (gx_design); then the form's components not in a cell, its menus, and the struct's
 * fields.  The form is sized to its layout.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <gx/gxform.h>

/* ---- the component a control is (a .nform cell's: check3, popup... not only its class's) -------------------- */

struct comp_of {
    AxControl *c;
    const NComp *comp;
    struct comp_of *next;
};
static struct comp_of *g_comps;

static void remember(AxControl *c, const NComp *comp)
{
    struct comp_of *k = calloc(1, sizeof(*k));
    k->c = c, k->comp = comp, k->next = g_comps;
    g_comps = k;
}

const NComp *gx_comp_of(AxControl *c)
{
    for (struct comp_of *k = g_comps; k; k = k->next)
        if (k->c == c)
            return k->comp;
    return c ? ncomp_find(ax_class_name(c)) : NULL;
}

static void forget(AxControl *c)            /* (the core frees a control: its entry goes) */
{
    for (struct comp_of **k = &g_comps; *k;)
        if ((*k)->c == c) {
            struct comp_of *d = *k;
            *k = d->next;
            free(d);
        } else
            k = &(*k)->next;
}

/* ---- a design property, as the .nform writes it -------------------------------------------------------------- */

static int nc_of(int r)
{
    return r == AX_MEMBER_OK || r == AX_MEMBER_KEPT ? 0 : r == AX_MEMBER_BADVALUE ? 380 : r == AX_MEMBER_BADINDEX ? 381
         : r == AX_MEMBER_READONLY || r == AX_MEMBER_NOTNOW ? 5 : 438;
}

int gx_design(AxControl *c, const NComp *comp, const char *word, const char *value)
{
    if (!c || !word)
        return NC_ERR_CALL;
    if (!comp)
        comp = gx_comp_of(c);
    const NCMember *m = comp ? ncomp_design(comp, word) : NULL;
    if (!m && comp) {                       /* a property the .nform writes by its own name: a timer's interval */
        m = ncomp_member(comp, word, NCL_PASCAL);
        if (m && !(m->flags & NCM_SET))
            m = NULL;
    }
    AxValue v = { AXV_STR, 0, 0, value ? value : "" };
    if (!m) {                               /* the words every control has, the descriptors or not */
        if (!strcmp(word, "disabled")) {
            ax_set_enabled(c, 0);
            return NC_OK;
        }
        if (!strcmp(word, "tooltip"))
            return nc_of(ax_member_set(c, "Hint", NULL, 0, &v));
        if (!strcmp(word, "fontsize"))
            return nc_of(ax_member_set(c, "Font.Size", NULL, 0, &v));
        if (!strcmp(word, "align"))
            return nc_of(ax_member_set(c, "Alignment", NULL, 0, &v));
        if (getenv("GX_DEBUG"))
            fprintf(stderr, "gx: %s: no .nform word %s\n", ax_name(c), word);
        return NC_ERR_MEMBER;
    }
    const char *name = m->name ? m->name : m->basic;
    switch (m->type) {
    case NCT_BOOL:
        v.type = AXV_BOOL, v.i = !(m->flags & NCM_INVERT);
        if (value && (!strcmp(value, "0") || !strcmp(value, "false")))
            v.i = !v.i;
        break;
    case NCT_INT:
        v.type = AXV_INT, v.i = strtoll(v.s, NULL, 10), v.r = (double)v.i;
        break;
    case NCT_REAL:
        v.type = AXV_REAL, v.r = strtod(v.s, NULL), v.i = (long long)v.r;
        break;
    default:                                /* text, a file, a colour ("#RRGGBB"), an enumeration's word, lines */
        break;
    }
    return nc_of(ax_member_set(c, name, NULL, 0, &v));
}

/* ---- the form ------------------------------------------------------------------------------------------------- */

static int align_of(int nf)                 /* .nform's 1 left/top, 2 centre, 3 right/bottom, 4 justify; 0 default */
{
    return nf == 1 ? AX_LA_START : nf == 2 ? AX_LA_CENTER : nf == 3 ? AX_LA_END : nf == 4 ? AX_LA_FILL : -1;
}

/* the properties of a cell or a container, in two passes: lists and the rest, then what depends on them (a list's
 * selection, a slider's value, which the .nform has from 0 to 1); sizes the cell's own */
static int is_list_word(const NComp *comp, const char *w)   /* a word the .nform repeats, one line each */
{
    const NCMember *m = comp ? ncomp_design(comp, w) : NULL;
    return !strcmp(w, "item") || !strcmp(w, "column") || (m && m->type == NCT_LIST);
}

static void apply(AxControl *c, const NComp *comp, const char *const *props, int start, int n, int *fw, int *fh)
{
    enum { NLISTS = 4 };
    struct { const char *word; char *text; } lists[NLISTS] = { { 0 } };
    const char *select = NULL, *value = NULL;
    for (int i = start; i < start + n; i++) {
        const char *w = props[2 * i], *v = props[2 * i + 1];
        char **list = NULL;
        if (is_list_word(comp, w))
            for (int k = 0; k < NLISTS && !list; k++)
                if (!lists[k].word || !strcmp(lists[k].word, w))
                    lists[k].word = w, list = &lists[k].text;
        if (list) {
            size_t a = *list ? strlen(*list) : 0, b = strlen(v);
            *list = realloc(*list, a + b + 2);
            if (a)
                (*list)[a++] = '\n';
            memcpy(*list + a, v, b + 1);
        } else if (!strcmp(w, "select"))
            select = v;
        else if (!strcmp(w, "value"))
            value = v;
        else if (!strcmp(w, "size")) {
            float a = 0, b = 0;
            sscanf(v, "%f %f", &a, &b);
            *fw = (int)a, *fh = (int)b;
        } else if (!strcmp(w, "width"))
            *fw = atoi(v);
        else if (!strcmp(w, "height"))
            *fh = atoi(v);
        else if (!strcmp(w, "length")) {
            if (comp && !strcmp(comp->nform, "vline"))
                *fh = atoi(v);
            else
                *fw = atoi(v);
        } else
            gx_design(c, comp, w, v);
    }
    for (int k = 0; k < NLISTS && lists[k].word; k++) {
        gx_design(c, comp, lists[k].word, lists[k].text);
        free(lists[k].text);
    }
    if (select)
        gx_design(c, comp, "select", select);
    if (value) {                            /* a slider's or progress bar's: 0 to 1 of its range */
        AxValue mn = { 0 }, mx = { 0 };
        double f = strtod(value, NULL);
        if (ax_member_get(c, "Min", NULL, 0, &mn) >= 0 && ax_member_get(c, "Max", NULL, 0, &mx) >= 0) {
            double lo = mn.type == AXV_REAL ? mn.r : (double)mn.i, hi = mx.type == AXV_REAL ? mx.r : (double)mx.i;
            AxValue p = { AXV_REAL, 0, lo + f * (hi - lo), NULL };
            p.i = (long long)p.r;
            ax_member_set(c, "Position", NULL, 0, &p);
        }
    }
}

static void picture(AxControl *c, const GxCell *cell)
{
    int w, h;
    uint32_t *px = cell->picture && cell->npicture ? ax_decode_picture(cell->picture, (int)*cell->npicture, &w, &h) : NULL;
    if (!px)
        return;
    switch (ax_kind(c)) {
    case AX_IMAGE: ax_set_picture_rgba(c, px, w, h); break;
    case AX_BUTTON: case AX_BITBTN: case AX_SPEEDBUTTON: case AX_TOOLBUTTON: ax_set_glyph_rgba(c, px, w, h); break;
    default: break;
    }
    free(px);
}

/* each layout's grids: one, a page control's one a page, a splitter's two halves */
struct built {
    AxControl *outer;                       /* what its parent's cell holds */
    AxControl **grids;                      /* where its cells go: [col] for pages, [half] for a splitter, [0] else */
    int ngrids, kind;                       /* 0 one grid, 1 pages (by column), 2 halves (by column or row) */
};

static const char *prop_of(const GxForm *f, const GxLayout *L, const char *word, int nth)
{
    for (int i = L->props; i < L->props + L->nprops; i++)
        if (!strcmp(f->props[2 * i], word) && nth-- == 0)
            return f->props[2 * i + 1];
    return NULL;
}

static void dims(const GxForm *f, const GxLayout *L, AxControl *grid, int only_col)
{
    const float *d = f->dims + L->dims;
    for (int c = 0; c < L->ncols; c++)
        if (only_col < 0 || c == only_col)
            ax_layout_col(grid, only_col < 0 ? c : 0, (int)d[3 * c], (int)d[3 * c + 1], d[3 * c + 2]);
    for (int r = 0; r < L->nrows; r++) {
        const float *e = d + 3 * L->ncols + 3 * r;
        ax_layout_row(grid, r, (int)e[0], (int)e[1], e[2]);
    }
    ax_layout_margins(grid, (int)L->margin[0], (int)L->margin[1], (int)L->margin[2], (int)L->margin[3]);
}

/* where a cell (col, row) of layout b goes: its grid and its place there */
static AxControl *grid_of(const struct built *b, int col, int row, const GxLayout *L, int *gc, int *gr)
{
    *gc = col, *gr = row;
    if (b->kind == 1) {
        *gc = 0;
        return col < b->ngrids ? b->grids[col] : NULL;
    }
    if (b->kind == 2)
        return b->grids[L->ncols == 2 ? col : row];
    return b->grids[0];
}

static void build_layout(const GxForm *f, int i, struct built *all, AxControl *form)
{
    const GxLayout *L = &f->layouts[i];
    struct built *b = &all[i];
    AxControl *parent = form, *pgrid = NULL;
    int pc = 0, pr = 0;
    if (L->parent >= 0) {
        pgrid = grid_of(&all[L->parent], L->col, L->row, &f->layouts[L->parent], &pc, &pr);
        parent = pgrid;
    }
    if (!parent)
        return;
    const NComp *comp = ncomp_find(L->word);
    const char *name = L->name;
    AxControl *self = NULL;                 /* the component the layout is, if not its outer control (a splitter's) */
    b->ngrids = 1;
    b->grids = calloc((size_t)(L->ncols > 2 ? L->ncols : 2), sizeof(AxControl *));
    if (!strcmp(L->word, "pagecontrol")) {
        AxControl *pcn = ax_create(AX_PAGECONTROL, parent, name);
        b->outer = pcn, b->kind = 1, b->ngrids = L->ncols;
        for (int k = 0; k < L->ncols; k++) {
            char sn[80], cap[64];
            snprintf(sn, sizeof(sn), "%s_page%d", name ? name : "pages", k + 1);
            const char *t = prop_of(f, L, "page", k);
            snprintf(cap, sizeof(cap), "%s", t ? t : "");
            if (!t)
                snprintf(cap, sizeof(cap), "Page %d", k + 1);
            AxControl *sheet = ax_create(AX_TABSHEET, pcn, sn);
            ax_set_caption(sheet, cap);
            b->grids[k] = ax_create_layout(sheet, NULL, 1, L->nrows, NULL);
            ax_set_align(b->grids[k], AX_ALCLIENT);
            dims(f, L, b->grids[k], k);
        }
    } else if (!strcmp(L->word, "tabcontrol")) {
        AxControl *tc = ax_create(AX_TABCONTROL, parent, name);
        for (int k = 0; prop_of(f, L, "tab", k); k++)
            ax_items_add(tc, prop_of(f, L, "tab", k));
        b->outer = tc;
        b->grids[0] = ax_create_layout(tc, NULL, L->ncols, L->nrows, NULL);
        ax_set_align(b->grids[0], AX_ALCLIENT);
        dims(f, L, b->grids[0], -1);
    } else if (!strcmp(L->word, "splitter")) {
        int horz = L->ncols == 2;
        char bn[80];                        /* (the .nform's name is the splitter's; the panel holding it all its own) */
        snprintf(bn, sizeof(bn), "%s_box", name ? name : "split");
        AxControl *box = ax_create(AX_PANEL, parent, bn);
        ax_set_caption(box, "");
        ax_set_bevel_outer(box, AX_BVNONE);
        b->outer = box, b->kind = 2, b->ngrids = 2;
        for (int k = 0; k < 2; k++) {
            char hn[80];
            snprintf(hn, sizeof(hn), "%s_half%d", name ? name : "split", k);
            b->grids[k] = ax_create_layout(box, hn, L->ncols, L->nrows, NULL);
            dims(f, L, b->grids[k], -1);
            if (k == 0) {
                ax_set_align(b->grids[0], horz ? AX_ALLEFT : AX_ALTOP);
                AxControl *sp = ax_create(AX_SPLITTER, box, name);
                self = sp;
                ax_set_align(sp, horz ? AX_ALLEFT : AX_ALTOP);
                if (horz)
                    ax_set_left(sp, 5000);  /* (after the first half: aligned ones in their places' order) */
                else
                    ax_set_top(sp, 5000);
            } else
                ax_set_align(b->grids[1], AX_ALCLIENT);
        }
    } else {                                /* a grid: plain, or a container's (a panel, a group box...) */
        int framed = !strcmp(L->word, "groupbox") || L->group;
        const char *title = L->group ? L->group : prop_of(f, L, "group", 0) ? prop_of(f, L, "group", 0) : prop_of(f, L, "text", 0);
        AxControl *g = ax_create_layout(parent, name, L->ncols, L->nrows, framed ? (title ? title : "") : NULL);
        if (!strcmp(L->word, "panel") || !strcmp(L->word, "scrollbox") || !strcmp(L->word, "toolbar"))
            ax_set_bevel_outer(g, AX_BVLOWERED);
        b->outer = b->grids[0] = g;
        dims(f, L, g, -1);
    }
    if (!self)
        self = b->outer;
    if (self && comp && L->nprops) {        /* a container's own properties (a panel's colour, a splitter's position) */
        int fw = 0, fh = 0;
        for (int p = L->props; p < L->props + L->nprops; p++) {
            const char *w = f->props[2 * p];
            if (strcmp(w, "page") && strcmp(w, "tab") && strcmp(w, "group"))
                apply(self, comp, f->props, p, 1, &fw, &fh);
        }
        if (pgrid && (fw || fh))
            ax_layout_cell(pgrid, pc, pr, align_of(L->halign), align_of(L->valign), fw, fh);
    }
    if (self && comp)
        remember(self, comp);
    if (L->parent < 0) {
        ax_set_align(b->outer, AX_ALCLIENT);
    } else if (pgrid && b->outer) {
        ax_layout_put(pgrid, b->outer, pc, pr);
        if (L->halign || L->valign)
            ax_layout_cell(pgrid, pc, pr, align_of(L->halign), align_of(L->valign), 0, 0);
    }
}

static AxControl *find_indexed(AxControl *form, const char *name, int index)
{
    char n[96];
    if (index < 0)
        return ax_find(form, name);
    snprintf(n, sizeof(n), "%s(%d)", name, index);
    return ax_find(form, n);
}

AxControl *gx_form_find(AxControl *form, const char *name, int index)
{
    return form && name ? find_indexed(form, name, index) : NULL;
}

static void build_menus(const GxForm *f, AxControl *owner, int parent, int own)
{
    for (int i = 0; i < f->nmenus; i++) {
        const GxMenu *m = &f->menus[i];
        if (m->parent != parent || m->owner != own)
            continue;
        char n[96] = "";
        if (m->name && m->index >= 0)
            snprintf(n, sizeof(n), "%s(%d)", m->name, m->index);
        else if (m->name)
            snprintf(n, sizeof(n), "%s", m->name);
        AxControl *it = ax_create(AX_MENUITEM, owner, n);
        if (!it)
            continue;
        ax_set_caption(it, m->separator ? "-" : m->text ? m->text : "");
        if (m->key)
            ax_set_short_cut(it, m->key);
        if (m->checked)
            ax_set_checked(it, 1);
        if (m->disabled)
            ax_set_enabled(it, 0);
        build_menus(f, it, i, own);
    }
}

void *gx_form_layout(const GxForm *f, void *base)
{
    static int hooked;
    if (!hooked) {
        hooked = 1;
        (void)forget;                       /* (the C++ layer owns ax_on_free; entries of freed forms are harmless) */
    }
    AxControl *form = ax_create(AX_FORM, NULL, f->name);
    if (!form)
        return NULL;
    ax_set_caption(form, f->title ? f->title : f->name);
    ax_begin_update(form);
    struct built *all = calloc((size_t)(f->nlayouts > 0 ? f->nlayouts : 1), sizeof(*all));
    for (int i = 0; i < f->nlayouts; i++)
        build_layout(f, i, all, form);
    for (int i = 0; i < f->ncells; i++) {
        const GxCell *cell = &f->cells[i];
        const GxLayout *L = &f->layouts[cell->layout];
        int gc, gr;
        AxControl *grid = grid_of(&all[cell->layout], cell->col, cell->row, L, &gc, &gr);
        if (!grid)
            continue;
        char n[96] = "";
        if (cell->name && cell->index >= 0)
            snprintf(n, sizeof(n), "%s(%d)", cell->name, cell->index);
        else if (cell->name)
            snprintf(n, sizeof(n), "%s", cell->name);
        const NComp *comp = ncomp_find(cell->word);
        AxControl *c = ax_create_component(cell->word, grid, n);
        if (!c) {
            if (getenv("GX_DEBUG"))
                fprintf(stderr, "gx: %s: no component %s\n", n, cell->word);
            continue;
        }
        remember(c, comp);
        int fw = 0, fh = 0;
        apply(c, comp, f->props, cell->props, cell->nprops, &fw, &fh);
        if (fw > 0)                         /* (its own size too, before its grid places it) */
            ax_set_width(c, fw);
        if (fh > 0)
            ax_set_height(c, fh);
        picture(c, cell);
        ax_layout_put(grid, c, gc, gr);
        if (cell->halign || cell->valign || fw || fh)
            ax_layout_cell(grid, gc, gr, align_of(cell->halign), align_of(cell->valign), fw, fh);
    }
    for (int i = 0; i < f->ncomps; i++) {   /* timers, dialogs, image lists, popup menus... */
        const GxComp *k = &f->comps[i];
        AxControl *c = ax_create_component(k->word, form, k->name);
        if (!c)
            continue;
        remember(c, ncomp_find(k->word));
        int fw, fh;
        apply(c, ncomp_find(k->word), f->props, k->props, k->nprops, &fw, &fh);
        if (k->nmenus)
            build_menus(f, c, -1, i);
    }
    int bar = 0;
    for (int i = 0; i < f->nmenus; i++)
        bar |= f->menus[i].owner < 0;
    if (bar) {
        AxControl *mm = ax_create(AX_MAINMENU, form, "MainMenu");
        build_menus(f, mm, -1, -1);
        ax_set_menu(form, mm);
    }
    /* the struct's fields */
    for (int i = 0; i < f->nfields; i++) {
        const GxField *fd = &f->fields[i];
        char *at = (char *)base + fd->offset;
        switch (fd->kind) {
        case 0:
            if (fd->len)
                for (int k = 0; k < fd->len; k++)
                    ((void **)at)[k] = find_indexed(form, fd->name, k);
            else
                *(void **)at = ax_find(form, fd->name);
            break;
        case 1: {
            const char *n = fd->name + 3;   /* nc_<name> */
            for (int k = 0; k < (fd->len ? fd->len : 1); k++) {
                AxControl *c = find_indexed(form, n, fd->len ? k : -1);
                nctl_init((NCtl *)at + k, gx_comp_of(c), c);
            }
            break;
        }
        case 2: {
            char hn[96];
            for (int k = 0; k < 2; k++) {
                snprintf(hn, sizeof(hn), "%.*s_half%d", (int)strlen(fd->name) - 5, fd->name, k);
                ((void **)at)[k] = ax_find(form, hn);
            }
            break;
        }
        case 3:
            *(void **)at = all[0].outer;
            break;
        case 4:
            *(void **)at = form;
            break;
        }
    }
    void *root = f->nlayouts ? all[0].outer : NULL;
    for (int i = 0; i < f->nlayouts; i++)
        free(all[i].grids);
    free(all);
    if (root) {                             /* the form as large as its layout wants */
        int w, h;
        ax_layout_natural(root, &w, &h);
        ax_set_client_size(form, w, h);
    }
    ax_end_update(form);
    return root;
}

void gx_form_fini(const GxForm *f, void *base)
{
    (void)f, (void)base;                    /* (the form goes with its window: its language's run time frees it) */
}

void *gx_form_menubar(const GxForm *f, void *base)
{
    for (int i = 0; i < f->nfields; i++)
        if (f->fields[i].kind == 4) {
            AxControl *form = *(AxControl **)((char *)base + f->fields[i].offset);
            for (int k = 0; form && k < ax_count(form); k++)
                if (ax_kind(ax_control(form, k)) == AX_MAINMENU)
                    return ax_control(form, k);
        }
    return NULL;
}

AxControl *gx_form_of_layout(void *layout)
{
    return layout ? ax_form_of(layout) : NULL;
}
