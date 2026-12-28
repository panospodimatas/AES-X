/*
 * gx (AES-X A13 V3): what VB6's own controls have beyond a component's members -- a text box's selection, MaxLength,
 * PasswordChar and Alignment; a list box's and a combo box's List(i), ItemData, Selected, NewIndex, TopIndex; a list
 * view's ListItems and ColumnHeaders with their ListItem and ColumnHeader objects; a tab strip's tabs.
 *
 * AESXCL has the texts, the selection and the order; a row's object (its Key and Tag) is made when the program first
 * asks for it, and goes with its row as AESXCL's list does (ax_set_item_data).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include "gxbind.h"

typedef struct _iobj_t i_Obj;

enum { I_ROWS, I_ROW, I_COLS, I_COL, I_TABS, I_TAB, I_SUBS, I_SUB };

struct _iobj_t
{
    GxObj base;
    int what;
    GxItems *own;           /* NULL: its control or its row is gone */
    i_Obj *prev, *next;     /* the objects of the same control */
    int at;                 /* a row's place when last looked for; a sub-item's column */
    int icon, small;
    GxStr key;
    GxVar tag;
    i_Obj *row;             /* a row's sub-items' (a reference) */
};

struct _gxitems_t
{
    AxControl *c;
    i_Obj *all;
    i_Obj **cols, **tabs;   /* a column's, a tab's object by its place, NULL not asked for yet (a reference each) */
    int ncols, ntabs;
    int newindex;           /* a list's NewIndex */
    int sorted, sortkey, sortorder; /* a list view's */
    GxObj *icons, *smallicons;
};

static int i_obj_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
static void i_obj_fields(GxObj *o);

static const GxClass i_CLASS[] = {
    {"ListItems", sizeof(i_Obj), NULL, NULL, i_obj_fields, i_obj_invoke, NULL},
    {"ListItem", sizeof(i_Obj), NULL, NULL, i_obj_fields, i_obj_invoke, NULL},
    {"ColumnHeaders", sizeof(i_Obj), NULL, NULL, i_obj_fields, i_obj_invoke, NULL},
    {"ColumnHeader", sizeof(i_Obj), NULL, NULL, i_obj_fields, i_obj_invoke, NULL},
    {"Tabs", sizeof(i_Obj), NULL, NULL, i_obj_fields, i_obj_invoke, NULL},
    {"Tab", sizeof(i_Obj), NULL, NULL, i_obj_fields, i_obj_invoke, NULL},
    {"ListSubItems", sizeof(i_Obj), NULL, NULL, i_obj_fields, i_obj_invoke, NULL},
    {"ListSubItem", sizeof(i_Obj), NULL, NULL, i_obj_fields, i_obj_invoke, NULL}};

/* ---- values -------------------------------------------------------------------------------------------------- */

static int i_get(const char *name, int32_t kind, int32_t nargs, int32_t n, const char *is)
{
    return (kind & (GX_GET | GX_METHOD)) && nargs == n && gx_ieq(name, is);
}

static int i_let(const char *name, int32_t kind, int32_t nargs, int32_t n, const char *is)
{
    return (kind & (GX_LET | GX_SET)) && nargs == n && gx_ieq(name, is);
}

static int i_call(const char *name, int32_t kind, int32_t nargs, int32_t least, int32_t most, const char *is)
{
    return (kind & GX_METHOD) && nargs >= least && nargs <= most && gx_ieq(name, is);
}

static int i_given(int32_t nargs, const GxVar *args, int32_t i)
{
    return i < nargs && args[i].vt != GXV_ERROR && args[i].vt != GXV_EMPTY;
}

static void i_text(GxVar *result, const char *s)
{
    GxStr t = gx_snew(s, (int32_t)strlen(s));
    *result = gx_vfroms(t);
    gx_sfree(&t);
}

static void i_num(GxVar *result, int64_t n, int32_t vt)
{
    *result = gx_vfromi(n, vt);
}

/* A whole number within bounds, else VB6's error */
static int i_whole(GxVar v, int64_t least, int64_t most, int32_t error)
{
    int64_t n = gx_v2ll(v);
    if (n < least || n > most)
        gx_err(error);
    return (int)n;
}

static void i_give(GxVar *result, GxObj *o)     /* an object the caller keeps */
{
    *result = gx_vfromo(o);
}

/* The common controls' own errors */
static void i_bounds(void) { gx_errtext(35600, "Index out of bounds"); }
static void i_nokey(void) { gx_errtext(35601, "Element not found"); }
static void i_twice(void) { gx_errtext(35602, "Key is not unique in collection"); }
static void i_deleted(void) { gx_errtext(35605, "This item's control has been deleted"); }

/* ---- the objects --------------------------------------------------------------------------------------------- */

static i_Obj *i_new(GxItems *own, int what)
{
    i_Obj *o = (i_Obj *)gx_onew(&i_CLASS[what]);
    o->what = what;
    o->own = own;
    o->next = own->all;
    if (own->all != NULL)
        own->all->prev = o;
    own->all = o;
    return o;
}

static void i_leave(i_Obj *o)
{
    if (o->own == NULL)
        return;
    if (o->prev != NULL)
        o->prev->next = o->next;
    else
        o->own->all = o->next;
    if (o->next != NULL)
        o->next->prev = o->prev;
    o->own = NULL;
    o->prev = o->next = NULL;
}

static void i_obj_fields(GxObj *base)
{
    i_Obj *o = (i_Obj *)base;
    GxObj *row = (GxObj *)o->row;
    i_leave(o);
    gx_sfree(&o->key);
    gx_vfree(&o->tag);
    o->row = NULL;
    gx_ofree(&row);
}

static void i_drop(i_Obj *o)                    /* it leaves its collection: what the program still has is gone */
{
    GxObj *b = (GxObj *)o;
    if (o == NULL)
        return;
    i_leave(o);
    gx_ofree(&b);
}

static GxItems *i_items(GxItems **items, AxControl *c)
{
    if (*items == NULL)
    {
        *items = calloc(1, sizeof(GxItems));
        (*items)->c = c;
        (*items)->newindex = -1;
    }
    return *items;
}

static void i_drop_rows(GxItems *t)
{
    int n = ax_kind(t->c) == AX_LISTVIEW ? ax_items_count(t->c) : 0;
    for (int i = 0; i < n; ++i)
    {
        i_Obj *o = (i_Obj *)ax_item_data(t->c, i);
        if (o != NULL)
        {
            ax_set_item_data(t->c, i, 0);
            i_drop(o);
        }
    }
}

static void i_drop_cols(GxItems *t)
{
    for (int i = 0; i < t->ncols; ++i)
        i_drop(t->cols[i]);
    free(t->cols);
    t->cols = NULL, t->ncols = 0;
}

void gxitems_free(GxItems **items)
{
    GxItems *t = *items;
    if (t == NULL)
        return;
    *items = NULL;
    i_drop_rows(t);
    i_drop_cols(t);
    for (int i = 0; i < t->ntabs; ++i)
        i_drop(t->tabs[i]);
    free(t->tabs);
    while (t->all != NULL)                      /* the program's own: they know nothing any more */
        i_leave(t->all);
    gx_ofree(&t->icons);
    gx_ofree(&t->smallicons);
    free(t);
}

static i_Obj *i_row(GxItems *t, int i)
{
    i_Obj *o = (i_Obj *)ax_item_data(t->c, i);
    if (o == NULL)
    {
        o = i_new(t, I_ROW);
        ax_set_item_data(t->c, i, (intptr_t)o);
    }
    o->at = i;
    return o;
}

static int i_rowindex(i_Obj *o)
{
    AxControl *c;
    int n;
    if (o->own == NULL)
        i_deleted();
    c = o->own->c, n = ax_items_count(c);
    if (o->at < n && ax_item_data(c, o->at) == (intptr_t)o)
        return o->at;
    for (int i = 0; i < n; ++i)
        if (ax_item_data(c, i) == (intptr_t)o)
            return o->at = i;
    i_deleted();
    return -1;
}

static i_Obj *i_slot(GxItems *t, int what, int i)
{
    i_Obj ***list = what == I_COL ? &t->cols : &t->tabs;
    int *n = what == I_COL ? &t->ncols : &t->ntabs;
    if (i >= *n)
    {
        *list = realloc(*list, sizeof(i_Obj *) * (size_t)(i + 1));
        memset(*list + *n, 0, sizeof(i_Obj *) * (size_t)(i + 1 - *n));
        *n = i + 1;
    }
    if ((*list)[i] == NULL)
        (*list)[i] = i_new(t, what);
    return (*list)[i];
}

static int i_slotindex(i_Obj *o)
{
    GxItems *t = o->own;
    i_Obj **list;
    int n;
    if (t == NULL)
        i_deleted();
    list = o->what == I_COL ? t->cols : t->tabs, n = o->what == I_COL ? t->ncols : t->ntabs;
    for (int i = 0; i < n; ++i)
        if (list[i] == o)
            return i;
    i_deleted();
    return -1;
}

/* ---- tabs: a page control's pages, a tab control's items ------------------------------------------------------ */

static int i_tabcount(const AxControl *c)
{
    return ax_kind(c) == AX_PAGECONTROL ? ax_page_count(c) : ax_items_count(c);
}

static const char *i_tabtext(const AxControl *c, int i)
{
    return ax_kind(c) == AX_PAGECONTROL ? ax_caption(ax_page(c, i)) : ax_item(c, i);
}

static void i_settabtext(AxControl *c, int i, const char *s)
{
    if (ax_kind(c) == AX_PAGECONTROL)
        ax_set_caption(ax_page(c, i), s);
    else
        ax_set_item(c, i, s);
}

/* ---- the collections ----------------------------------------------------------------------------------------- */

static int i_count(const i_Obj *o)
{
    AxControl *c = o->own->c;
    return o->what == I_ROWS ? ax_items_count(c) : o->what == I_COLS ? ax_sections_count(c) : o->what == I_TABS ? i_tabcount(c)
           : ax_sub_items_count(c, i_rowindex(o->row));
}

static GxObj *i_member_of(i_Obj *o, int i)      /* a new reference */
{
    if (o->what == I_SUBS)
    {
        i_Obj *s = i_new(o->own, I_SUB);
        s->row = (i_Obj *)gx_oref((GxObj *)o->row);
        s->at = i;
        return (GxObj *)s;
    }
    return gx_oref((GxObj *)(o->what == I_ROWS ? i_row(o->own, i) : i_slot(o->own, o->what == I_COLS ? I_COL : I_TAB, i)));
}

/* Its place by a key, -1 none */
static int i_bykey(i_Obj *o, GxStr key)
{
    int n = i_count(o);
    for (int i = 0; i < n; ++i)
    {
        i_Obj *k = o->what == I_ROWS ? (i_Obj *)ax_item_data(o->own->c, i)
                   : o->what == I_COLS ? (i < o->own->ncols ? o->own->cols[i] : NULL)
                   : o->what == I_TABS ? (i < o->own->ntabs ? o->own->tabs[i] : NULL) : NULL;
        if (k != NULL && k->key != NULL && gx_ieq(gx_cstr(k->key), gx_cstr(key)))
            return i;
    }
    return -1;
}

static int i_place(i_Obj *o, GxVar v)
{
    int64_t n;
    if (v.vt == GXV_STRING)
    {
        GxStr s = gx_v2s(v);
        int i = i_bykey(o, s);
        gx_sfree(&s);
        if (i < 0)
            i_nokey();
        return i;
    }
    n = gx_v2ll(v);
    if (n < 1 || n > i_count(o))
        i_bounds();
    return (int)n - 1;
}

static void i_setkey(i_Obj *in, i_Obj *o, GxVar v)
{
    GxStr s = gx_v2s(v);
    if (gx_cstr(s)[0] != '\0')
    {
        int i = i_bykey(in, s);
        if (i >= 0)
        {
            GxObj *was = i_member_of(in, i);
            int same = was == (GxObj *)o;
            gx_ofree(&was);
            if (!same)
            {
                gx_sfree(&s);
                i_twice();
            }
        }
    }
    gx_smove(&o->key, &s);
}

static int i_textcmp(const char *a, const char *b)
{
    for (;; ++a, ++b)
    {
        int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
        if (x != y || x == 0)
            return x - y;
    }
}

/* A list view's rows by its SortKey (0 the text, else a sub-item) and SortOrder; equal ones stay as they were */
static GxItems *i_SORTING;

static const char *i_sorttext(const GxItems *t, int i)
{
    return t->sortkey == 0 ? ax_item(t->c, i) : ax_sub_item(t->c, i, t->sortkey - 1);
}

static int i_sortcmp(const void *a, const void *b)
{
    int i = *(const int *)a, j = *(const int *)b;
    int r = i_textcmp(i_sorttext(i_SORTING, i), i_sorttext(i_SORTING, j));
    return r == 0 ? i - j : i_SORTING->sortorder ? -r : r;
}

static void i_sort(GxItems *t)
{
    int n = ax_items_count(t->c), *order;
    if (!t->sorted || n < 2)
        return;
    order = malloc(sizeof(int) * (size_t)n);
    for (int i = 0; i < n; ++i)
        order[i] = i;
    i_SORTING = t;
    qsort(order, (size_t)n, sizeof(int), i_sortcmp);
    ax_items_order(t->c, order);
    free(order);
}

static void i_picture(i_Obj *o)                 /* a row's picture: its SmallIcon's, or its Icon's */
{
    ax_set_item_image(o->own->c, i_rowindex(o), (o->small ? o->small : o->icon) - 1);
}

/* An alignment as VB6 has it (0 left, 1 right, 2 center): Delphi's numbers */
static int i_align(GxVar v)
{
    return i_whole(v, 0, 2, 380);
}

/* ListItems.Add([Index], [Key], [Text], [Icon], [SmallIcon]) */
static void i_addrow(i_Obj *o, int32_t nargs, GxVar *args, GxVar *result)
{
    GxItems *t = o->own;
    int n = ax_items_count(t->c), at = i_given(nargs, args, 0) ? i_place(o, args[0]) : n;
    GxStr s = NULL;
    i_Obj *row;
    if (i_given(nargs, args, 1))
    {
        GxStr key = gx_v2s(args[1]);
        int twice = gx_cstr(key)[0] != '\0' && i_bykey(o, key) >= 0;
        gx_sfree(&key);
        if (twice)
            i_twice();
    }
    if (i_given(nargs, args, 2))
        s = gx_v2s(args[2]);
    if (t->sorted)
    {
        const char *text = t->sortkey == 0 ? gx_cstr(s) : "";
        for (at = 0; at < n; ++at)
        {
            int r = i_textcmp(i_sorttext(t, at), text);
            if (t->sortorder ? r < 0 : r > 0)
                break;
        }
    }
    ax_items_insert(t->c, at, gx_cstr(s));
    gx_sfree(&s);
    row = i_row(t, at);
    if (i_given(nargs, args, 1))
        i_setkey(o, row, args[1]);
    if (i_given(nargs, args, 3))
        row->icon = i_whole(args[3], 0, 32767, 380);
    if (i_given(nargs, args, 4))
        row->small = i_whole(args[4], 0, 32767, 380);
    if (row->icon || row->small)
        i_picture(row);
    i_give(result, (GxObj *)row);
}

/* ColumnHeaders.Add([Index], [Key], [Text], [Width], [Alignment], [Icon]) */
static void i_addcol(i_Obj *o, int32_t nargs, GxVar *args, GxVar *result)
{
    GxItems *t = o->own;
    int n = ax_sections_count(t->c), at = i_given(nargs, args, 0) ? i_place(o, args[0]) : n;
    int width = i_given(nargs, args, 3) ? i_whole(args[3], 0, 32767, 380) : 96;     /* (VB6's 1440 twips) */
    int align = i_given(nargs, args, 4) ? i_align(args[4]) : 0;
    GxStr s = NULL;
    i_Obj *col;
    if (i_given(nargs, args, 1))
    {
        GxStr key = gx_v2s(args[1]);
        int twice = gx_cstr(key)[0] != '\0' && i_bykey(o, key) >= 0;
        gx_sfree(&key);
        if (twice)
            i_twice();
    }
    if (i_given(nargs, args, 2))
        s = gx_v2s(args[2]);
    ax_sections_insert(t->c, at, gx_cstr(s), 50);
    ax_set_section_width(t->c, at, width);
    ax_set_section_alignment(t->c, at, align);
    gx_sfree(&s);
    if (at < t->ncols)
    {
        t->cols = realloc(t->cols, sizeof(i_Obj *) * (size_t)(t->ncols + 1));
        memmove(t->cols + at + 1, t->cols + at, sizeof(i_Obj *) * (size_t)(t->ncols - at));
        t->cols[at] = NULL;
        t->ncols++;
    }
    col = i_slot(t, I_COL, at);
    if (i_given(nargs, args, 1))
        i_setkey(o, col, args[1]);
    i_give(result, (GxObj *)col);
}

static void i_remove(i_Obj *o, int at)
{
    GxItems *t = o->own;
    if (o->what == I_ROWS)
    {
        i_Obj *row = (i_Obj *)ax_item_data(t->c, at);
        ax_items_delete(t->c, at);
        i_drop(row);
        return;
    }
    ax_sections_delete(t->c, at);
    if (at < t->ncols)
    {
        i_Obj *col = t->cols[at];
        memmove(t->cols + at, t->cols + at + 1, sizeof(i_Obj *) * (size_t)(t->ncols - at - 1));
        t->ncols--;
        i_drop(col);
    }
}

/* One of a collection's, x.ListItems(i): the collection itself is not made, as an error (no such item) would leave it
 * behind */
static void i_item(GxItems *own, int what, i_Obj *row, GxVar which, GxVar *result)
{
    i_Obj o;
    GxObj *m;
    memset(&o, 0, sizeof(o));
    o.what = what;
    o.own = own;
    o.row = row;
    m = i_member_of(&o, i_place(&o, which));
    i_give(result, m);
    gx_ofree(&m);
}

static int i_coll_invoke(i_Obj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxItems *t = o->own;
    if (i_get(name, kind, nargs, 0, "Count"))
    {
        i_num(result, i_count(o), o->what == I_ROWS || o->what == I_SUBS ? GXV_LONG : GXV_INTEGER);
        return 1;
    }
    if (i_get(name, kind, nargs, 1, "Item") || i_get(name, kind, nargs, 1, ""))
    {
        GxObj *m = i_member_of(o, i_place(o, args[0]));
        i_give(result, m);
        gx_ofree(&m);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "_NewEnum"))
    {
        int n = i_count(o);
        GxVar *items = calloc((size_t)n + 1, sizeof(GxVar));
        for (int i = 0; i < n; ++i)
        {
            GxObj *m = i_member_of(o, i);
            items[i] = gx_vfromo(m);
            gx_ofree(&m);
        }
        result->vt = GXV_ARRAY | GXV_VARIANT;
        result->u.a = gx_varray(n, items);
        for (int i = 0; i < n; ++i)
            gx_vfree(&items[i]);
        free(items);
        return 1;
    }
    if (o->what == I_ROWS && i_call(name, kind, nargs, 0, 5, "Add"))
    {
        i_addrow(o, nargs, args, result);
        return 1;
    }
    if (o->what == I_COLS && i_call(name, kind, nargs, 0, 6, "Add"))
    {
        i_addcol(o, nargs, args, result);
        return 1;
    }
    if (o->what == I_SUBS && i_call(name, kind, nargs, 0, 5, "Add"))
    {
        /* ([Index], [Key], [Text]): after the others; a sub-item has no key here */
        int row = i_rowindex(o->row), n = ax_sub_items_count(t->c, row);
        GxStr s = i_given(nargs, args, 2) ? gx_v2s(args[2]) : NULL;
        GxObj *m;
        if (i_given(nargs, args, 0) && gx_v2ll(args[0]) != n + 1)
        {
            gx_sfree(&s);
            i_bounds();
        }
        if (i_given(nargs, args, 1))
        {
            gx_sfree(&s);
            gx_errtext(5, "A list view's sub-items have no keys here");
        }
        ax_set_sub_item(t->c, row, n, gx_cstr(s));
        gx_sfree(&s);
        m = i_member_of(o, n);
        i_give(result, m);
        gx_ofree(&m);
        return 1;
    }
    if ((o->what == I_ROWS || o->what == I_COLS) && i_call(name, kind, nargs, 1, 1, "Remove"))
    {
        i_remove(o, i_place(o, args[0]));
        return 1;
    }
    if ((o->what == I_ROWS || o->what == I_COLS) && i_call(name, kind, nargs, 0, 0, "Clear"))
    {
        if (o->what == I_ROWS)
        {
            i_drop_rows(t);
            ax_items_clear(t->c);
        }
        else
        {
            i_drop_cols(t);
            ax_sections_clear(t->c);
        }
        return 1;
    }
    return 0;
}

/* ---- their members ------------------------------------------------------------------------------------------- */

/* Text, Key, Tag and Index: every one's; 0 none of them */
static int i_named(i_Obj *o, int index, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    if (i_get(name, kind, nargs, 0, "Index"))
    {
        i_num(result, index + 1, o->what == I_ROW ? GXV_LONG : GXV_INTEGER);
        return 1;
    }
    if (o->what == I_SUB)
        return 0;
    if (i_get(name, kind, nargs, 0, "Key"))
    {
        *result = gx_vfroms(o->key);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Key"))
    {
        i_Obj in;
        memset(&in, 0, sizeof(in));
        in.what = o->what - 1, in.own = o->own; /* (its collection's number is the one before) */
        i_setkey(&in, o, args[0]);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Tag"))
    {
        gx_vset(result, o->tag);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Tag"))
    {
        gx_vset(&o->tag, args[0]);
        return 1;
    }
    return 0;
}

static int64_t i_swap(int64_t c)                /* VB6's &HBBGGRR, AESXCL's 0xRRGGBB */
{
    return ((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF);
}

static int i_row_invoke(i_Obj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int i = i_rowindex(o);
    AxControl *c = o->own->c;
    if (i_named(o, i, name, kind, nargs, args, result))
        return 1;
    if (i_get(name, kind, nargs, 0, "Text"))
    {
        i_text(result, ax_item(c, i));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Text"))
    {
        GxStr s = gx_v2s(args[0]);
        ax_set_item(c, i, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    if (i_get(name, kind, nargs, 1, "SubItems"))
    {
        i_text(result, ax_sub_item(c, i, i_whole(args[0], 1, 32767, 380) - 1));
        return 1;
    }
    if (i_let(name, kind, nargs, 2, "SubItems"))
    {
        /* (VB6's too: a sub-item is a column's) */
        int n = i_whole(args[0], 1, ax_sections_count(c) - 1, 380);
        GxStr s = gx_v2s(args[1]);
        ax_set_sub_item(c, i, n - 1, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    if ((kind & (GX_GET | GX_METHOD)) && nargs <= 1 && gx_ieq(name, "ListSubItems"))
    {
        i_Obj *subs;
        GxObj *s;
        if (nargs == 1)
        {
            i_item(o->own, I_SUBS, o, args[0], result);
            return 1;
        }
        subs = i_new(o->own, I_SUBS);
        s = (GxObj *)subs;
        subs->row = (i_Obj *)gx_oref((GxObj *)o);
        i_give(result, s);
        gx_ofree(&s);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Selected"))
    {
        *result = gx_vfromb(GX_B(ax_selected(c, i)));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Selected"))
    {
        ax_set_selected(c, i, gx_v2b(args[0]) != 0);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Checked"))
    {
        *result = gx_vfromb(GX_B(ax_item_checked(c, i)));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Checked"))
    {
        ax_set_item_checked(c, i, gx_v2b(args[0]) != 0);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "ForeColor"))
    {
        uint32_t rgb = ax_item_color(c, i);
        i_num(result, rgb == AX_CLNONE ? (int64_t)(int32_t)0x80000008 : i_swap(rgb), GXV_LONG);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "ForeColor"))
    {
        int64_t v = gx_v2ll(args[0]);           /* (a system colour: the theme's ink) */
        ax_set_item_color(c, i, v < 0 || v > 0xFFFFFF ? AX_CLNONE : (uint32_t)i_swap(v));
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Icon") || i_get(name, kind, nargs, 0, "SmallIcon"))
    {
        i_num(result, gx_ieq(name, "Icon") ? o->icon : o->small, GXV_LONG);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Icon") || i_let(name, kind, nargs, 1, "SmallIcon"))
    {
        *(gx_ieq(name, "Icon") ? &o->icon : &o->small) = i_whole(args[0], 0, 32767, 380);
        i_picture(o);
        return 1;
    }
    if (i_call(name, kind, nargs, 0, 0, "EnsureVisible"))
    {
        int was = ax_top_index(c);
        ax_show_item(c, i);
        *result = gx_vfromb(GX_B(ax_top_index(c) != was));
        return 1;
    }
    return 0;
}

static int i_col_invoke(i_Obj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int i = i_slotindex(o);
    AxControl *c = o->own->c;
    if (i_named(o, i, name, kind, nargs, args, result))
        return 1;
    if (i_get(name, kind, nargs, 0, "Text"))
    {
        i_text(result, ax_section_text(c, i));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Text"))
    {
        GxStr s = gx_v2s(args[0]);
        ax_set_section_text(c, i, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Width"))
    {
        *result = gx_vfromd(ax_section_width(c, i), GXV_SINGLE);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Width"))
    {
        ax_set_section_width(c, i, i_whole(args[0], 0, 32767, 380));
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Alignment"))
    {
        i_num(result, ax_section_alignment(c, i), GXV_INTEGER);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Alignment"))
    {
        ax_set_section_alignment(c, i, i_align(args[0]));
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "SubItemIndex") || i_get(name, kind, nargs, 0, "Position"))
    {
        i_num(result, gx_ieq(name, "Position") ? i + 1 : i, GXV_INTEGER);
        return 1;
    }
    return 0;
}

static int i_tab_invoke(i_Obj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int i = i_slotindex(o);
    AxControl *c = o->own->c;
    if (i_named(o, i, name, kind, nargs, args, result))
        return 1;
    if (i_get(name, kind, nargs, 0, "Caption"))
    {
        i_text(result, i_tabtext(c, i));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Caption"))
    {
        GxStr s = gx_v2s(args[0]);
        i_settabtext(c, i, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Selected"))
    {
        *result = gx_vfromb(GX_B(ax_tab_index(c) == i));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Selected"))
    {
        if (gx_v2b(args[0]))
            ax_set_tab_index(c, i);
        return 1;
    }
    return 0;
}

static int i_sub_invoke(i_Obj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int row = i_rowindex(o->row);
    AxControl *c = o->own->c;
    if (i_named(o, o->at, name, kind, nargs, args, result))
        return 1;
    if (i_get(name, kind, nargs, 0, "Text"))
    {
        i_text(result, ax_sub_item(c, row, o->at));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Text"))
    {
        GxStr s = gx_v2s(args[0]);
        ax_set_sub_item(c, row, o->at, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    return 0;
}

static int i_obj_invoke(GxObj *base, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Obj *o = (i_Obj *)base;
    if (gx_ieq(name, "_TypeName") || gx_ieq(name, "_IsForm"))
        return 0;                               /* (gxrt's questions: the class's name says it, no form) */
    if (o->own == NULL)
        i_deleted();
    switch (o->what)
    {
    case I_ROW:
        return i_row_invoke(o, name, kind, nargs, args, result);
    case I_COL:
        return i_col_invoke(o, name, kind, nargs, args, result);
    case I_TAB:
        return i_tab_invoke(o, name, kind, nargs, args, result);
    case I_SUB:
        return i_sub_invoke(o, name, kind, nargs, args, result);
    default:
        return i_coll_invoke(o, name, kind, nargs, args, result);
    }
}

/* ---- a control's own members --------------------------------------------------------------------------------- */

/* A text box's (and what an editable combo box has of them); AESXCL counts in characters */
static int i_edit_invoke(AxControl *c, int combo, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    if (i_get(name, kind, nargs, 0, "SelStart") || i_get(name, kind, nargs, 0, "SelLength"))
    {
        i_num(result, gx_ieq(name, "SelStart") ? ax_sel_start(c) : ax_sel_length(c), GXV_LONG);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "SelStart"))
    {
        ax_set_sel_start(c, i_whole(args[0], 0, 0x7FFFFFFF, 380));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "SelLength"))
    {
        ax_set_sel_length(c, i_whole(args[0], 0, 0x7FFFFFFF, 380));
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "SelText"))
    {
        i_text(result, ax_sel_text(c));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "SelText"))
    {
        GxStr s = gx_v2s(args[0]);
        ax_set_sel_text(c, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    if (combo)
        return 0;
    if (i_get(name, kind, nargs, 0, "MaxLength"))
    {
        i_num(result, ax_max_length(c), GXV_LONG);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "MaxLength"))
    {
        ax_set_max_length(c, i_whole(args[0], 0, 65535, 380));
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "PasswordChar"))
    {
        uint32_t ch = ax_password_char(c);
        char s[5] = "";
        if (ch < 0x80)
            s[0] = (char)ch;
        else if (ch < 0x800)
            s[0] = (char)(0xC0 | (ch >> 6)), s[1] = (char)(0x80 | (ch & 63));
        else if (ch < 0x10000)
            s[0] = (char)(0xE0 | (ch >> 12)), s[1] = (char)(0x80 | ((ch >> 6) & 63)), s[2] = (char)(0x80 | (ch & 63));
        else
            s[0] = (char)(0xF0 | (ch >> 18)), s[1] = (char)(0x80 | ((ch >> 12) & 63)), s[2] = (char)(0x80 | ((ch >> 6) & 63)), s[3] = (char)(0x80 | (ch & 63));
        i_text(result, s);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "PasswordChar"))
    {
        GxStr s = gx_v2s(args[0]);
        const unsigned char *p = (const unsigned char *)gx_cstr(s);
        uint32_t ch = p[0];
        int more = ch >= 0xF0 ? 3 : ch >= 0xE0 ? 2 : ch >= 0xC0 ? 1 : 0;
        if (more)
            ch &= 0x3Fu >> more;
        for (int i = 1; i <= more && (p[i] & 0xC0) == 0x80; ++i)
            ch = (ch << 6) | (p[i] & 63);
        gx_sfree(&s);
        ax_set_password_char(c, ch);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Locked"))
    {
        *result = gx_vfromb(GX_B(ax_read_only(c)));
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "MultiLine"))
    {
        *result = gx_vfromb(GX_B(ax_kind(c) == AX_MEMO));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "MultiLine"))
        gx_err(383);                            /* (VB6's: set in the designer) */
    return 0;
}

static void i_choose(AxControl *c, int i, int32_t *event)   /* VB6's: a list's Click, of the program's too */
{
    int was = ax_item_index(c);
    ax_set_item_index(c, i);
    if (was != i)
        *event = GXE_CLICK;
}

/* A list box's, a combo box's */
static int i_list_invoke(GxItems **items, AxControl *c, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result, int32_t *event)
{
    int n = ax_items_count(c), combo = ax_kind(c) == AX_COMBOBOX, checks = ax_kind(c) == AX_CHECKLISTBOX;
    if (i_call(name, kind, nargs, 1, 2, "AddItem"))
    {
        int at = i_given(nargs, args, 1) ? i_whole(args[1], 0, n, 5) : -1;
        GxStr s = gx_v2s(args[0]);
        if (at < 0)
            at = ax_items_add(c, gx_cstr(s));
        else
            ax_items_insert(c, at, gx_cstr(s));
        gx_sfree(&s);
        i_items(items, c)->newindex = at;
        return 1;
    }
    if (i_call(name, kind, nargs, 1, 1, "RemoveItem"))
    {
        ax_items_delete(c, i_whole(args[0], 0, (int64_t)n - 1, 5));
        i_items(items, c)->newindex = -1;
        return 1;
    }
    if (i_call(name, kind, nargs, 0, 0, "Clear"))
    {
        ax_items_clear(c);
        i_items(items, c)->newindex = -1;
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "NewIndex"))
    {
        i_num(result, *items != NULL ? (*items)->newindex : -1, GXV_INTEGER);
        return 1;
    }
    if (i_get(name, kind, nargs, 1, "List"))
    {
        int64_t i = gx_v2ll(args[0]);           /* (VB6's: "" for an index that has no item) */
        i_text(result, i >= 0 && i < n ? ax_item(c, (int)i) : "");
        return 1;
    }
    if (i_let(name, kind, nargs, 2, "List"))
    {
        int i = i_whole(args[0], 0, n, 381);    /* (VB6's too: the one after the last is a new item) */
        GxStr s = gx_v2s(args[1]);
        if (i == n)
            ax_items_insert(c, i, gx_cstr(s));
        else
            ax_set_item(c, i, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    if (i_get(name, kind, nargs, 1, "ItemData"))
    {
        i_num(result, ax_item_data(c, i_whole(args[0], 0, (int64_t)n - 1, 381)), GXV_LONG);
        return 1;
    }
    if (i_let(name, kind, nargs, 2, "ItemData"))
    {
        ax_set_item_data(c, i_whole(args[0], 0, (int64_t)n - 1, 381), i_whole(args[1], INT32_MIN, INT32_MAX, 6));
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Sorted"))
    {
        *result = gx_vfromb(GX_B(ax_sorted(c)));
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Sorted") || i_let(name, kind, nargs, 1, "MultiSelect") || i_let(name, kind, nargs, 1, "Style"))
        gx_err(383);                            /* (VB6's: set in the designer) */
    if (i_get(name, kind, nargs, 0, "Style"))
    {
        i_num(result, combo ? ax_style(c) : checks, GXV_INTEGER);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "TopIndex"))
    {
        i_num(result, ax_top_index(c), GXV_INTEGER);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "TopIndex"))
    {
        ax_set_top_index(c, i_whole(args[0], 0, n > 0 ? n - 1 : 0, 380));
        return 1;
    }
    if (combo ? ax_style(c) == AX_CSDROPDOWNLIST && i_let(name, kind, nargs, 1, "Text") : i_let(name, kind, nargs, 1, "Text"))
    {
        /* the item of that text chosen; no such item: a list box has none then, a drop-down list says no */
        GxStr s = gx_v2s(args[0]);
        int i = ax_items_index_of(c, gx_cstr(s));
        gx_sfree(&s);
        if (i < 0 && combo)
            gx_err(383);
        i_choose(c, i, event);
        return 1;
    }
    if (combo)
        return i_edit_invoke(c, 1, name, kind, nargs, args, result);
    if (i_get(name, kind, nargs, 1, "Selected"))
    {
        int i = i_whole(args[0], 0, (int64_t)n - 1, 381);
        *result = gx_vfromb(GX_B(checks ? ax_item_checked(c, i) : ax_selected(c, i)));
        return 1;
    }
    if (i_let(name, kind, nargs, 2, "Selected"))
    {
        int i = i_whole(args[0], 0, (int64_t)n - 1, 381), on = gx_v2b(args[1]) != 0;
        if (checks)
            ax_set_item_checked(c, i, on);
        else if (ax_selected(c, i) != on)
        {
            ax_set_selected(c, i, on);
            *event = GXE_CLICK;
        }
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "SelCount"))
    {
        int k = ax_sel_count(c);
        if (checks)
        {
            k = 0;
            for (int i = 0; i < n; ++i)
                k += ax_item_checked(c, i) != 0;
        }
        i_num(result, k, GXV_INTEGER);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "MultiSelect"))
    {
        i_num(result, ax_multi_select(c), GXV_INTEGER);
        return 1;
    }
    return 0;
}

/* The control a program's object is: an image list's */
static AxControl *i_imagelist(GxVar v)
{
    GxObj *o = gx_vobj(v);
    AxControl *l = o != NULL ? gxgui_control(o) : NULL;
    if (o != NULL && (l == NULL || ax_kind(l) != AX_IMAGELIST))
        gx_err(380);
    return l;
}

static i_Obj *i_ours(GxItems *t, GxVar v, int what)     /* a row of this list view, a tab of this tab strip; NULL: Nothing */
{
    GxObj *o = gx_vobj(v);
    if (o == NULL)
        return NULL;
    if (o->cls != &i_CLASS[what] || ((i_Obj *)o)->own != t)
        gx_err(380);
    return (i_Obj *)o;
}

static int i_view_invoke(GxItems *t, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const struct { const char *name; int (*get)(const AxControl *); void (*set)(AxControl *, int); } flags[] = {
        {"MultiSelect", ax_multi_select, ax_set_multi_select}, {"Checkboxes", ax_check_boxes, ax_set_check_boxes},
        {"FullRowSelect", ax_row_select, ax_set_row_select}, {"GridLines", ax_grid_lines, ax_set_grid_lines}};
    AxControl *c = t->c;
    if ((kind & (GX_GET | GX_METHOD)) && nargs <= 1 && (gx_ieq(name, "ListItems") || gx_ieq(name, "ColumnHeaders")))
    {
        GxObj *o;
        if (nargs == 1)
        {
            i_item(t, gx_ieq(name, "ListItems") ? I_ROWS : I_COLS, NULL, args[0], result);
            return 1;
        }
        o = (GxObj *)i_new(t, gx_ieq(name, "ListItems") ? I_ROWS : I_COLS);
        i_give(result, o);
        gx_ofree(&o);
        return 1;
    }
    for (size_t i = 0; i < sizeof(flags) / sizeof(flags[0]); ++i)
    {
        if (i_get(name, kind, nargs, 0, flags[i].name))
        {
            *result = gx_vfromb(GX_B(flags[i].get(c)));
            return 1;
        }
        if (i_let(name, kind, nargs, 1, flags[i].name))
        {
            flags[i].set(c, gx_v2b(args[0]) != 0);
            return 1;
        }
    }
    if (i_get(name, kind, nargs, 0, "View"))
    {
        i_num(result, ax_view_style(c), GXV_INTEGER);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "View"))
    {
        ax_set_view_style(c, i_whole(args[0], 0, 3, 380));      /* (VB6's lvwIcon ... lvwReport: AESXCL's numbers) */
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Sorted"))
    {
        *result = gx_vfromb(GX_B(t->sorted));
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "SortKey") || i_get(name, kind, nargs, 0, "SortOrder"))
    {
        i_num(result, gx_ieq(name, "SortKey") ? t->sortkey : t->sortorder, GXV_INTEGER);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Sorted"))
    {
        t->sorted = gx_v2b(args[0]) != 0;
        i_sort(t);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "SortKey"))
    {
        int k = ax_sections_count(c);
        t->sortkey = i_whole(args[0], 0, k > 1 ? k - 1 : 0, 380);
        i_sort(t);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "SortOrder"))
    {
        t->sortorder = i_whole(args[0], 0, 1, 380);
        i_sort(t);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "SelectedItem"))
    {
        int i = ax_item_index(c);
        i_give(result, i >= 0 ? (GxObj *)i_row(t, i) : NULL);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "SelectedItem"))
    {
        i_Obj *row = i_ours(t, args[0], I_ROW);
        ax_set_item_index(c, row != NULL ? i_rowindex(row) : -1);
        if (row != NULL)
            ax_set_selected(c, i_rowindex(row), 1);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "GetFirstVisible"))
    {
        i_give(result, ax_items_count(c) > 0 ? (GxObj *)i_row(t, ax_top_index(c)) : NULL);
        return 1;
    }
    if (i_call(name, kind, nargs, 2, 2, "HitTest"))
    {
        int i = ax_item_at_pos(c, i_whole(args[0], -32768, 32767, 6), i_whole(args[1], -32768, 32767, 6));
        i_give(result, i >= 0 ? (GxObj *)i_row(t, i) : NULL);
        return 1;
    }
    if (i_call(name, kind, nargs, 1, 4, "FindItem"))
    {
        /* (Text, [lvwText 0, lvwSubItem 1, lvwTag 2], [from: an index or a key], [lvwWholeWord 0, lvwPartial 1]) */
        int where = i_given(nargs, args, 1) ? i_whole(args[1], 0, 2, 380) : 0, partial = i_given(nargs, args, 3) ? i_whole(args[3], 0, 1, 380) : 0;
        int n = ax_items_count(c), i = 0, found = -1;
        GxStr s;
        if (i_given(nargs, args, 2))
        {
            i_Obj in;
            memset(&in, 0, sizeof(in));
            in.what = I_ROWS, in.own = t;
            i = i_place(&in, args[2]);
        }
        s = gx_v2s(args[0]);
        for (; i < n && found < 0; ++i)
        {
            if (where == 0)
            {
                const char *a = ax_item(c, i), *b = gx_cstr(s);
                while (*b != '\0' && tolower((unsigned char)*a) == tolower((unsigned char)*b))
                    ++a, ++b;
                if (*b == '\0' && (partial || *a == '\0'))
                    found = i;
            }
            else if (where == 1)
            {
                for (int k = 0; k < ax_sub_items_count(c, i) && found < 0; ++k)
                    if (i_textcmp(ax_sub_item(c, i, k), gx_cstr(s)) == 0)
                        found = i;
            }
            else
            {
                i_Obj *o = (i_Obj *)ax_item_data(c, i);
                if (o != NULL && o->tag.vt != GXV_OBJECT && o->tag.vt != GXV_EMPTY && o->tag.vt != GXV_NULL && !(o->tag.vt & GXV_ARRAY))
                {
                    GxStr g = gx_v2s(o->tag);
                    if (i_textcmp(gx_cstr(g), gx_cstr(s)) == 0)
                        found = i;
                    gx_sfree(&g);
                }
            }
        }
        gx_sfree(&s);
        i_give(result, found >= 0 ? (GxObj *)i_row(t, found) : NULL);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "Icons") || i_get(name, kind, nargs, 0, "SmallIcons"))
    {
        i_give(result, gx_ieq(name, "Icons") ? t->icons : t->smallicons);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Icons") || i_let(name, kind, nargs, 1, "SmallIcons"))
    {
        /* (one image list shows: the small icons' when it has one) */
        i_imagelist(args[0]);
        gx_oset(gx_ieq(name, "Icons") ? &t->icons : &t->smallicons, gx_vobj(args[0]));
        ax_set_images(c, t->smallicons != NULL ? gxgui_control(t->smallicons) : t->icons != NULL ? gxgui_control(t->icons) : NULL);
        return 1;
    }
    return 0;
}

static int i_tabs_invoke(GxItems *t, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result, int32_t *event)
{
    AxControl *c = t->c;
    if (((kind & (GX_GET | GX_METHOD)) && nargs == 1 && gx_ieq(name, "Tabs")) || i_get(name, kind, nargs, 0, "_Tabs"))
    {
        /* Tabs(i), from 1 or by its key; Tabs alone is how many there are, and what is asked of it (Tabs.Count, For
         * Each) comes as _Tabs from the compiler */
        GxObj *o;
        if (nargs == 1)
        {
            i_item(t, I_TABS, NULL, args[0], result);
            return 1;
        }
        o = (GxObj *)i_new(t, I_TABS);
        i_give(result, o);
        gx_ofree(&o);
        return 1;
    }
    if (i_get(name, kind, nargs, 1, "TabCaption"))
    {
        i_text(result, i_tabtext(c, i_whole(args[0], 0, i_tabcount(c) - 1, 381)));
        return 1;
    }
    if (i_let(name, kind, nargs, 2, "TabCaption"))
    {
        int i = i_whole(args[0], 0, i_tabcount(c) - 1, 381);
        GxStr s = gx_v2s(args[1]);
        i_settabtext(c, i, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    if (i_get(name, kind, nargs, 0, "SelectedItem"))
    {
        int i = ax_tab_index(c);
        i_give(result, i >= 0 && i < i_tabcount(c) ? (GxObj *)i_slot(t, I_TAB, i) : NULL);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "SelectedItem"))
    {
        i_Obj *tab = i_ours(t, args[0], I_TAB);
        int was = ax_tab_index(c);
        if (tab == NULL)
            gx_err(91);
        ax_set_tab_index(c, i_slotindex(tab));
        if (ax_tab_index(c) != was)
            *event = GXE_CLICK;
        return 1;
    }
    return 0;
}

int gxitems_invoke(GxItems **items, const GxBind *b, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result, int32_t *event)
{
    AxControl *c = nctl_control(&b->nc);
    *event = -1;
    if (i_get(name, kind, nargs, 0, "Alignment") && (ax_kind(c) == AX_EDIT || ax_kind(c) == AX_LABEL))
    {
        i_num(result, ax_alignment(c), GXV_INTEGER);
        return 1;
    }
    if (i_let(name, kind, nargs, 1, "Alignment") && (ax_kind(c) == AX_EDIT || ax_kind(c) == AX_LABEL))
    {
        ax_set_alignment(c, i_align(args[0]));
        return 1;
    }
    switch (ax_kind(c))
    {
    case AX_EDIT:
    case AX_MEMO:
        return i_edit_invoke(c, 0, name, kind, nargs, args, result);
    case AX_LISTBOX:
    case AX_CHECKLISTBOX:
    case AX_COMBOBOX:
        return b->gfx == NULL && i_list_invoke(items, c, name, kind, nargs, args, result, event);
    case AX_LISTVIEW:
        return i_view_invoke(i_items(items, c), name, kind, nargs, args, result);
    case AX_PAGECONTROL:
    case AX_TABCONTROL:
        return i_tabs_invoke(i_items(items, c), name, kind, nargs, args, result, event);
    default:
        return 0;
    }
}

/* What an event hands over as an object: a list view's row, its column clicked (from 1); a reference of the caller's */
GxObj *gxitems_event(GxItems **items, const GxBind *b, int32_t event, int32_t at)
{
    AxControl *c = nctl_control(&b->nc);
    GxItems *t;
    if (c == NULL || ax_kind(c) != AX_LISTVIEW || at < 1)
        return NULL;
    t = i_items(items, c);
    if (event == GXE_COLUMNCLICK)
        return at <= ax_sections_count(c) ? gx_oref((GxObj *)i_slot(t, I_COL, at - 1)) : NULL;
    return at <= ax_items_count(c) ? gx_oref((GxObj *)i_row(t, at - 1)) : NULL;
}
