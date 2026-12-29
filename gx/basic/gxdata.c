/*
 * gx (AES-X A13 V7): VB6's Data control and the controls bound to it (DataSource, DataField), on the run time's DAO
 * (gxdb.c, gxdbrs.c: SQLite).
 *
 * A Data control opens its RecordSource as its form shows (or at Refresh, which a Form_Load may do), and its bound
 * controls show the current record.  What moves it -- its buttons, or the program's Recordset.MoveNext and the like:
 * the Recordset tells (GxRsWatch) -- asks Validate, saves what the user changed, moves, shows, and says Reposition.
 * A control is changed when it has another text than the record gave it, or the program said DataChanged = True.
 *
 * An error of what a program calls is the program's; one of what the user did is the Data control's Error, then a
 * message box.  In a program none of whose forms has a Data control nothing here is linked (gx_data_init is the
 * compiler's to call), nor SQLite.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include "gxbind.h"

/* VB6's DataValidateConstants, as GxRsWatch's */
enum { V_CANCEL, V_FIRST, V_PREVIOUS, V_NEXT, V_LAST, V_ADDNEW, V_UPDATE, V_DELETE, V_FIND, V_BOOKMARK, V_CLOSE, V_UNLOAD };

typedef struct _data_t
{
    GxObj *ctl;             /* the control's object (no reference: it says when it goes) */
    GxObj *rs;              /* its Recordset */
    int asking;             /* its Validate runs: what that calls is done unasked */
    struct _data_t *next;
} i_Data;

/* What a bound control shows a field as */
typedef enum { B_TEXT, B_CAPTION, B_CHECK, B_LIST, B_DATE, B_PICTURE, B_GRID } i_How;

typedef struct _bound_t
{
    GxObj *ctl;
    i_How how;
    i_Data *data;           /* NULL: its DataSource is none (yet) */
    GxStr field;
    char *shown;            /* the text the record gave it */
    int forced;             /* DataChanged = True */
    int loading;            /* it is being shown: its Change finds DataChanged False */
    struct _bound_t *next;
} i_Bound;

static i_Data *i_DATAS = NULL;
static i_Bound *i_BOUNDS = NULL;        /* in the order they were made */
static int i_BUSY = 0;                  /* they are gone through: one whose control goes stays, with no ctl, till that is done */

static i_Data *i_data_of(const GxObj *ctl)
{
    i_Data *d = i_DATAS;
    while (d != NULL && d->ctl != ctl)
        d = d->next;
    return d;
}

static i_Bound *i_bound_of(const GxObj *ctl)
{
    i_Bound *b = i_BOUNDS;
    while (b != NULL && b->ctl != ctl)
        b = b->next;
    return b;
}

static void i_bound_free(i_Bound **p)
{
    i_Bound *b = *p;
    *p = b->next;
    gx_sfree(&b->field);
    free(b->shown);
    free(b);
}

static void i_sweep(void)
{
    for (i_Bound **p = &i_BOUNDS; *p != NULL;)
        if ((*p)->ctl == NULL)
            i_bound_free(p);
        else
            p = &(*p)->next;
}

/* ---- calls ---------------------------------------------------------------------------------------------------- */

static char *i_dup(const char *s)
{
    char *d = malloc(strlen(s != NULL ? s : "") + 1);
    strcpy(d, s != NULL ? s : "");
    return d;
}

static GxVar i_vstr(const char *s)
{
    GxVar v;
    memset(&v, 0, sizeof(v));
    v.vt = GXV_STRING;
    v.u.s = s != NULL && *s != '\0' ? gx_snew(s, (int32_t)strlen(s)) : NULL;
    return v;
}

/* A member of a Recordset (nobody asked) or of another of DAO's objects: 0, or the number of the error, which Err has */
static int32_t i_try(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxFrame f;
    GxVar none;
    memset(&none, 0, sizeof(none));
    if (result == NULL)
        result = &none;
    memset(result, 0, sizeof(*result));
    gx_try(&f);
    if (setjmp(f.jb) != 0)
    {
        gx_untry(&f);
        return gx_errnum();
    }
    f.mode = 1;
    if (!(o->cls == &gx_recordset_class ? gx_rs_do(o, name, kind, nargs, args, result) : o->cls->invoke(o, name, kind, nargs, args, result)))
        gx_err(438);
    gx_untry(&f);
    if (result == &none)
        gx_vfree(&none);
    return 0;
}

/* A control's member, as the program's own use of it */
static GxVar i_ctl_get(const i_Bound *b, const char *name)
{
    return gx_ocall(b->ctl, name, GX_GET, 0, NULL);
}

/* (an error of the program's Change waits in i_OOPS until what is held here is let go: i_load1) */
static int i_OOPS = 0;

static void i_ctl_let(const i_Bound *b, const char *name, int32_t kind, GxVar v)
{
    if (i_try(b->ctl, name, kind, 1, &v, NULL) != 0)
        i_OOPS = 1;
}

static char *i_text_of(GxVar v)
{
    GxStr s = v.vt == GXV_NULL ? NULL : gx_v2s(v);
    char *t = i_dup(gx_cstr(s));
    gx_sfree(&s);
    return t;
}

/* A property of the Data control that its AESXCL one keeps */
static char *i_prop(const i_Data *d, const char *name)
{
    AxControl *a = gxgui_control(d->ctl);
    AxValue v = {AXV_NONE, 0, 0, NULL};
    if (a != NULL)
        ax_member_get(a, name, NULL, 0, &v);
    return i_dup(v.s);
}

static int32_t i_number(const char *s)
{
    return strcmp(s, "True") == 0 || strcmp(s, "true") == 0 ? -1 : (int32_t)strtol(s, NULL, 0);
}

static int32_t i_propn(const i_Data *d, const char *name)
{
    char *s = i_prop(d, name);
    int32_t n = i_number(s);
    free(s);
    return n;
}

/* ---- what a control shows ------------------------------------------------------------------------------------ */

/* Whether a control can be bound, and to show a field how */
static int i_how(GxObj *ctl, i_How *how)
{
    static const struct { const char *cls; i_How how; } t[] = {
        {"TLabel", B_CAPTION}, {"TStaticText", B_CAPTION}, {"TEdit", B_TEXT}, {"TMemo", B_TEXT}, {"TMaskEdit", B_TEXT}, {"TLabeledEdit", B_TEXT},
        {"TRichEdit", B_TEXT}, {"TCheckBox", B_CHECK}, {"TCheckBox3", B_CHECK}, {"TComboBox", B_TEXT}, {"TDropDownList", B_LIST},
        {"TListBox", B_LIST}, {"TDateTimePicker", B_DATE}, {"TPictureBox", B_PICTURE}, {"TImage", B_PICTURE}, {"TStringGrid", B_GRID}};
    AxControl *a = gxgui_control(ctl);
    const char *cls = a != NULL ? ax_class_name(a) : "";
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i)
        if (gx_ieq(t[i].cls, cls))
        {
            *how = t[i].how;
            if (ax_kind(a) == AX_COMBOBOX)
                *how = ax_style(a) == AX_CSDROPDOWNLIST ? B_LIST : B_TEXT;
            return 1;
        }
    return 0;
}

/* What it has now, as a text (a check box: "0", "1", "2"); a picture none */
static char *i_now(const i_Bound *b)
{
    GxVar v;
    char *t;
    if (b->how == B_PICTURE || b->how == B_GRID)
        return i_dup("");
    if (b->how == B_LIST)
    {
        AxControl *a = gxgui_control(b->ctl);
        int i = ax_item_index(a);
        return i_dup(i >= 0 ? ax_item(a, i) : "");
    }
    v = i_ctl_get(b, b->how == B_CAPTION ? "Caption" : b->how == B_TEXT ? "Text" : "Value");
    t = i_text_of(v);
    gx_vfree(&v);
    return t;
}

/* The same but for how a line ends */
static int i_same(const char *a, const char *b)
{
    for (;;)
    {
        while (*a == '\r')
            ++a;
        while (*b == '\r')
            ++b;
        if (*a != *b)
            return 0;
        if (*a == '\0')
            return 1;
        ++a, ++b;
    }
}

static int i_changed(const i_Bound *b)
{
    char *t;
    int r;
    if (b->loading || b->how == B_GRID)
        return 0;
    if (b->forced || b->how == B_PICTURE)
        return b->forced;
    t = i_now(b);
    r = !i_same(t, b->shown != NULL ? b->shown : "");
    free(t);
    return r;
}

/* DataChanged = False: what it has is the record's */
static void i_unchanged(i_Bound *b)
{
    free(b->shown);
    b->shown = i_now(b);
    b->forced = 0;
}

/* The field's value into the control (Null: a text of none, a check box greyed); Change, Click as from a program's own */
static void i_show(i_Bound *b, GxVar v)
{
    char *t = NULL, *was;
    if (b->ctl == NULL)
        return;
    b->loading = 1;
    b->forced = 0;
    switch (b->how)
    {
    case B_CHECK:
        t = i_dup(v.vt == GXV_NULL ? "2" : v.vt == GXV_STRING ? (atof(gx_cstr(v.u.s)) != 0 || gx_ieq(gx_cstr(v.u.s), "True") ? "1" : "0") : gx_v2d(v) != 0 ? "1" : "0");
        break;
    case B_DATE:
        if (v.vt == GXV_NULL)
            t = i_now(b);                   /* (it has no way to show none) */
        else
        {
            GxStr f = gx_snew("yyyy-mm-dd", 10), s = gx_format_v(v, f);
            t = i_dup(gx_cstr(s));
            gx_sfree(&s);
            gx_sfree(&f);
        }
        break;
    case B_PICTURE:
    {
        GxObj *p = NULL;
        GxVar pv;
        if (v.vt == (GXV_ARRAY | GXV_BYTE) && v.u.a != NULL && v.u.a->ndims == 1 && v.u.a->dim[0].count > 0)
            p = gxdraw_picture(v.u.a->data, v.u.a->dim[0].count);
        if (p == NULL)
            p = gxdraw_picture(NULL, 0);
        pv = gx_vfromo(p);
        gx_ofree(&p);
        i_ctl_let(b, "Picture", GX_SET, pv);
        gx_vfree(&pv);
        b->loading = 0;
        return;
    }
    default:
        t = i_text_of(v);
        break;
    }
    was = i_now(b);
    if (b->how == B_LIST)
    {
        AxControl *a = gxgui_control(b->ctl);
        int i = 0, n = ax_items_count(a);
        while (i < n && strcmp(ax_item(a, i), t) != 0)
            ++i;
        for (i = i < n ? i : 0; i < n && !gx_ieq(ax_item(a, i), t); ++i)
            ;
        if (i == n)
            i = -1;
        free(t);
        t = i_dup(i >= 0 ? ax_item(a, i) : "");
        free(b->shown);
        b->shown = t;
        if (i != ax_item_index(a))
            i_ctl_let(b, "ListIndex", GX_LET, gx_vfromi(i, GXV_INTEGER));
    }
    else
    {
        free(b->shown);
        b->shown = t;
        if (!i_same(was, t))
        {
            GxVar n = b->how == B_CHECK ? gx_vfromi(atoi(t), GXV_INTEGER) : i_vstr(t);
            i_ctl_let(b, b->how == B_CAPTION ? "Caption" : b->how == B_TEXT ? "Text" : "Value", GX_LET, n);
            gx_vfree(&n);
        }
    }
    free(was);
    b->loading = 0;
}

/* What it has, for its field of that type */
static GxVar i_value(const i_Bound *b, int32_t type)
{
    int text = type == 10 || type == 12 || type == 0;       /* (dbText, dbMemo, a column of no type) */
    GxVar v;
    char *t;
    if (b->how == B_PICTURE)
    {
        GxVar p = i_ctl_get(b, "Picture");
        v = gxdraw_picture_bytes(p.vt == GXV_OBJECT ? (GxObj *)p.u.o : NULL);
        gx_vfree(&p);
        return v;
    }
    t = i_now(b);
    if (b->how == B_CHECK)
        v = t[0] == '2' ? gx_vnull() : gx_vfromb(GX_B(t[0] == '1'));
    else if (*t == '\0' && (!text || b->how == B_LIST))
        v = gx_vnull();
    else
        v = i_vstr(t);
    free(t);
    return v;
}

/* All of the Recordset in a grid, its names the first row (its place stays) */
static int32_t i_fill(i_Bound *b)
{
    AxControl *g = gxgui_control(b->ctl);
    GxObj *rs = b->data->rs, *all = NULL;
    GxVar v, k;
    int32_t err, n, i, cols, row = 1;
    if (rs == NULL || !(gx_rs_state(rs) & GX_RSOPEN))
    {
        ax_set_row_count(g, 2);
        for (i = 0; i < ax_col_count(g); ++i)
            ax_set_cell(g, i, 0, ""), ax_set_cell(g, i, 1, "");
        return 0;
    }
    if ((err = i_try(rs, "Clone", GX_METHOD, 0, NULL, &v)) != 0)
        return err;
    all = gx_v2o(v);
    gx_vfree(&v);
    err = i_try(all, "RecordCount", GX_GET, 0, NULL, &v);
    n = (int32_t)gx_v2ll(v);
    if (err != 0)
        goto done;
    for (cols = 0; gx_rs_fieldname(all, cols) != NULL; ++cols)
        ;
    ax_begin_update(ax_form_of(g));
    ax_set_fixed_rows(g, 0), ax_set_fixed_cols(g, 0);
    ax_set_row_count(g, n > 0 ? n + 1 : 2), ax_set_col_count(g, cols > 0 ? cols : 1);
    ax_set_fixed_rows(g, 1);
    for (i = 0; i < cols; ++i)
    {
        ax_set_cell(g, i, 0, gx_rs_fieldname(all, i));
        ax_set_cell(g, i, 1, "");
    }
    if (n > 0 && err == 0)
        err = i_try(all, "MoveFirst", GX_METHOD, 0, NULL, NULL);
    for (; row <= n && err == 0; ++row)
    {
        for (i = 0; i < cols && err == 0; ++i)
        {
            char *t;
            k = gx_vfromi(i, GXV_LONG);
            err = i_try(all, "Item", GX_GET, 1, &k, &v);
            t = v.vt & GXV_ARRAY ? i_dup("") : i_text_of(v);
            ax_set_cell(g, i, row, t);
            free(t);
            gx_vfree(&v);
        }
        if (err == 0)
            err = i_try(all, "MoveNext", GX_METHOD, 0, NULL, NULL);
    }
    ax_end_update(ax_form_of(g));
done:
    gx_ofree(&all);
    return err;
}

/* ---- the record and its controls ------------------------------------------------------------------------------ */

static int32_t i_state(const i_Data *d)
{
    return d->rs != NULL ? gx_rs_state(d->rs) : 0;
}

/* One control shows the current record: an error's number (3265: no such field) */
static int32_t i_load1(i_Bound *b)
{
    int32_t st = i_state(b->data), err = 0;
    GxVar k, v = gx_vnull();
    if (b->how == B_GRID)
        return i_fill(b);
    if (*gx_cstr(b->field) == '\0')
        return 0;
    if (st & (GX_RSROW | GX_RSADD))
    {
        k = gx_vfroms(b->field);
        err = i_try(b->data->rs, "Item", GX_GET, 1, &k, &v);
        gx_vfree(&k);
        if (err != 0)
            return err;
    }
    else if ((st & GX_RSOPEN) && gx_rs_fieldtype(b->data->rs, gx_cstr(b->field)) < 0)
    {
        k = gx_vfroms(b->field);
        err = i_try(b->data->rs, "Item", GX_GET, 1, &k, NULL);
        gx_vfree(&k);
        return err;
    }
    else if (b->how == B_CHECK)
        v = gx_vfromb(0);
    i_OOPS = 0;
    i_show(b, v);
    gx_vfree(&v);
    if (i_OOPS)
    {
        i_OOPS = 0;
        gx_reraise();
    }
    return 0;
}

/* Shown, or an error of a Change of the program's came between */
static void i_loaded(void)
{
    if (--i_BUSY > 0)
        return;
    i_sweep();
    for (i_Bound *b = i_BOUNDS; b != NULL; b = b->next)
        b->loading = 0;
}

/* They all do; grids only when the rows are others (rows). (What a control's Change does may bind and unbind) */
static int32_t i_load(i_Data *d, int rows)
{
    volatile int32_t err = 0;
    GxObj *form = gx_oref((GxObj *)gxgui_form(d->ctl)), *ctl = d->ctl;
    GxFrame f;
    gx_try(&f);
    if (setjmp(f.jb) != 0)
    {
        gx_untry(&f);
        i_loaded();
        gx_ofree(&form);
        gx_reraise();
    }
    f.mode = 1;
    i_BUSY++;
    for (i_Bound *b = i_BOUNDS; b != NULL && i_data_of(ctl) == d; b = b->next)
        if (b->data == d && (rows || b->how != B_GRID))
        {
            int32_t e = i_load1(b);
            err = err != 0 ? err : e;
        }
    gx_untry(&f);
    i_loaded();
    gx_ofree(&form);
    return err;
}

static int i_anychanged(const i_Data *d)
{
    for (const i_Bound *b = i_BOUNDS; b != NULL; b = b->next)
        if (b->data == d && *gx_cstr(b->field) != '\0' && i_changed(b))
            return 1;
    return 0;
}

/* What was changed, into the record; only its fields (update 0: who asked calls Update), or saved and, of a new one,
 * made the current record.  A Recordset not to be changed (a snapshot, several tables') takes nothing */
static int32_t i_save(i_Data *d, int update)
{
    int32_t st = i_state(d), err = 0;
    if (!(st & GX_RSUPDATABLE) || !i_anychanged(d))
        return 0;
    if (!(st & (GX_RSEDIT | GX_RSADD)))
        err = i_try(d->rs, "Edit", GX_METHOD, 0, NULL, NULL);
    for (i_Bound *b = i_BOUNDS; b != NULL && err == 0; b = b->next)
        if (b->data == d && *gx_cstr(b->field) != '\0' && i_changed(b))
        {
            GxVar a[2];
            a[0] = gx_vfroms(b->field);
            a[1] = i_value(b, gx_rs_fieldtype(d->rs, gx_cstr(b->field)));
            err = i_try(d->rs, "Item", GX_LET, 2, a, NULL);
            gx_vfree(&a[0]);
            gx_vfree(&a[1]);
        }
    if (err != 0 || !update)
        return err;
    err = i_try(d->rs, "Update", GX_METHOD, 0, NULL, NULL);
    if (err == 0 && (st & GX_RSADD))
    {
        GxVar m;
        err = i_try(d->rs, "LastModified", GX_GET, 0, NULL, &m);
        if (err == 0)
            err = i_try(d->rs, "Bookmark", GX_LET, 1, &m, NULL);
        gx_vfree(&m);
    }
    for (i_Bound *b = i_BOUNDS; b != NULL && err == 0; b = b->next)
        if (b->data == d)
            i_unchanged(b);
    return err;
}

/* An error of the user's doing: the Error event, and the message unless that says not */
static void i_report(i_Data *d, int32_t err)
{
    int16_t a[2] = {(int16_t)err, 1};
    GxStr text = gx_errdesc();
    gxgui_fire(d->ctl, GXE_ERROR, a);
    if (a[1] != 0)
        gx_msgbox(text, 48, NULL);
    gx_sfree(&text);
    gx_errclear();
}

/* Before the record is left: Validate (Action, Save), then what was changed saved: 1 go on, 0 not.  *err: why not */
static int i_ask(i_Data *d, int32_t *action, int32_t *err)
{
    int16_t a[2];
    int changed = i_anychanged(d);
    GxObj *const ctl = d->ctl;
    GxFrame f;
    *err = 0;
    a[0] = (int16_t)*action, a[1] = changed ? -1 : 0;
    gx_try(&f);
    if (setjmp(f.jb) != 0)
    {
        /* (an error its Validate did not handle: the one's who called) */
        gx_untry(&f);
        if (i_data_of(ctl) == d)
            d->asking = 0;
        gx_reraise();
    }
    f.mode = 1;
    d->asking = 1;
    gxgui_fire(ctl, GXE_VALIDATE, a);
    gx_untry(&f);
    if (i_data_of(ctl) != d)
        return 0;                           /* (it was removed there) */
    d->asking = 0;
    if (a[0] == V_CANCEL)
        return 0;
    if (*action <= V_ADDNEW && a[0] >= V_FIRST && a[0] <= V_ADDNEW)
        *action = a[0];
    if (a[1] != 0 && *action != V_DELETE)
        *err = i_save(d, *action != V_UPDATE);
    else if (changed && *action == V_UPDATE)
        for (i_Bound *b = i_BOUNDS; b != NULL; b = b->next)
            if (b->data == d)
                i_unchanged(b);
    return *err == 0;
}

/* The program's own MoveNext and the like (GxRsWatch) */
static int i_before(void *data, GxObj *rs, int32_t *action)
{
    i_Data *d = data;
    int32_t err;
    if (d->asking || d->rs != rs)
        return 1;
    if (i_ask(d, action, &err))
        return 1;
    if (err != 0)
        gx_reraise();
    return 0;
}

/* The record is another: shown, and said */
static int32_t i_moved(i_Data *d, int rows)
{
    GxObj *ctl = d->ctl;
    int32_t err = i_load(d, rows);
    if (i_data_of(ctl) == d)
        gxgui_fire(ctl, GXE_REPOSITION, NULL);
    return err;
}

static void i_after(void *data, GxObj *rs, int32_t action)
{
    i_Data *d = data;
    if (d->asking || d->rs != rs || action == V_CLOSE)
        return;
    if (action == V_DELETE)
    {
        /* (what the controls show stays till the program moves on, as VB6's) */
        for (i_Bound *b = i_BOUNDS; b != NULL; b = b->next)
            if (b->data == d)
            {
                i_unchanged(b);
                if (b->how == B_GRID)
                    i_load1(b);
            }
        return;
    }
    if ((action == V_UPDATE || action == -1 ? i_load(d, 1) : i_moved(d, 0)) != 0)
        gx_reraise();
}

static const GxRsWatch i_WATCH = {i_before, i_after};

static void i_drop(i_Data *d)
{
    if (d->rs == NULL)
        return;
    gx_rs_watch(d->rs, NULL, NULL);
    gx_ofree(&d->rs);
}

static void i_take(i_Data *d, GxObj *rs)
{
    gx_oref(rs);
    i_drop(d);
    d->rs = rs;
    gx_rs_watch(rs, &i_WATCH, d);
}

/* ---- its members ---------------------------------------------------------------------------------------------- */

/* Its database opened and its RecordSource read; none said: nothing */
static int32_t i_open(i_Data *d, int user)
{
    char *name = i_prop(d, "DatabaseName"), *source = i_prop(d, "RecordSource"), *connect = i_prop(d, "Connect");
    int32_t type = 1, readonly = i_propn(d, "ReadOnly") != 0, err = 0, action = V_CLOSE;
    GxObj *db = NULL;
    GxVar a[4], v;
    {
        char *t = i_prop(d, "RecordsetType");
        if (*t != '\0')
            type = i_number(t);
        free(t);
    }
    memset(a, 0, sizeof(a));
    memset(&v, 0, sizeof(v));
    if (i_state(d) & GX_RSOPEN)
    {
        if (!d->asking && !i_ask(d, &action, &err))
            goto done;
    }
    /* (the database it has, if that is still the one) */
    if (i_state(d) & GX_RSOPEN)
    {
        db = gx_rs_database(d->rs);
        err = i_try(db, "Name", GX_GET, 0, NULL, &v);
        if (err == 0)
        {
            GxVar u;
            int same = strcmp(gx_cstr(v.u.s), name) == 0;
            gx_vfree(&v);
            err = i_try(db, "Updatable", GX_GET, 0, NULL, &u);
            if (!same || (gx_v2ll(u) == 0) != readonly)
                gx_ofree(&db);
        }
        i_drop(d);
    }
    if (db == NULL && err == 0)
    {
        a[0] = i_vstr(name), a[1] = gx_vfromb(0), a[2] = gx_vfromb(GX_B(readonly)), a[3] = i_vstr(connect);
        err = i_try(gx_dbengine(), "OpenDatabase", GX_METHOD, 4, a, &v);
        for (int i = 0; i < 4; ++i)
            gx_vfree(&a[i]);
        if (err == 0)
            db = gx_v2o(v);
        gx_vfree(&v);
    }
    if (err == 0 && *source != '\0')
    {
        a[0] = i_vstr(source), a[1] = gx_vfromi(type == 0 ? 1 : type == 2 ? 4 : 2, GXV_LONG), a[2] = gx_vfromi(i_propn(d, "Options"), GXV_LONG);
        err = i_try(db, "OpenRecordset", GX_METHOD, 3, a, &v);
        for (int i = 0; i < 3; ++i)
            gx_vfree(&a[i]);
        if (err == 0)
        {
            i_take(d, (GxObj *)v.u.o);
            if (!(i_state(d) & GX_RSROWS) && (i_state(d) & GX_RSUPDATABLE) && i_propn(d, "EOFAction") == 2)
                err = i_try(d->rs, "AddNew", GX_METHOD, 0, NULL, NULL);
        }
        gx_vfree(&v);
    }
    if (err == 0)
        err = i_moved(d, 1);
done:
    gx_ofree(&db);
    free(name);
    free(source);
    free(connect);
    if (err != 0)
    {
        if (!user)
            gx_reraise();
        i_report(d, err);
    }
    return err;
}

/* A button: the user's */
static void i_clicked(GxObj *ctl)
{
    i_Data *d = i_data_of(ctl);
    int32_t action = ax_data_button(gxgui_control(ctl)), err = 0, st;
    static const char *const names[] = {NULL, "MoveFirst", "MovePrevious", "MoveNext", "MoveLast", "AddNew"};
    if (d == NULL || action < V_FIRST || action > V_LAST || !(i_state(d) & GX_RSOPEN) || d->asking)
        return;
    if (!i_ask(d, &action, &err))
    {
        if (err != 0 && i_data_of(ctl) == d)
            i_report(d, err);
        return;
    }
    st = i_state(d);
    if (action != V_ADDNEW && !(st & GX_RSROWS))
        action = action >= V_NEXT && (st & GX_RSUPDATABLE) && i_propn(d, "EOFAction") == 2 ? V_ADDNEW : 0;
    if ((action == V_PREVIOUS && (st & GX_RSBOF)) || (action == V_NEXT && (st & GX_RSEOF) && !(st & GX_RSADD) && i_propn(d, "EOFAction") == 1))
        action = 0;                         /* (it is there already) */
    if (action == 0)
        return;
    /* (a new record left as it was is none: past the last one, Next has EOFAction again) */
    if (!(action == V_NEXT && (st & GX_RSEOF)))
        err = i_try(d->rs, names[action], GX_METHOD, 0, NULL, NULL);
    st = i_state(d);
    if (err == 0 && action == V_PREVIOUS && (st & GX_RSBOF) && i_propn(d, "BOFAction") == 0)
        err = i_try(d->rs, "MoveFirst", GX_METHOD, 0, NULL, NULL);
    else if (err == 0 && action == V_NEXT && (st & GX_RSEOF))
    {
        int32_t at = i_propn(d, "EOFAction");
        if (at == 0)
            err = i_try(d->rs, "MoveLast", GX_METHOD, 0, NULL, NULL);
        else if (at == 2 && (st & GX_RSUPDATABLE))
            err = i_try(d->rs, "AddNew", GX_METHOD, 0, NULL, NULL);
    }
    if (err == 0)
        err = i_moved(d, 0);
    if (err != 0 && i_data_of(ctl) == d)
        i_report(d, err);
}

static int i_getting(const char *name, int32_t kind, int32_t nargs, const char *want)
{
    return (kind & GX_GET) && nargs == 0 && gx_ieq(name, want);
}

static int i_calling(const char *name, int32_t kind, int32_t nargs, const char *want)
{
    return (kind & GX_METHOD) && nargs == 0 && gx_ieq(name, want);
}

static int i_data_invoke(i_Data *d, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const struct { const char *name; int32_t vt; } own[] = {
        {"Connect", GXV_STRING}, {"DatabaseName", GXV_STRING}, {"RecordSource", GXV_STRING}, {"DefaultCursorType", GXV_INTEGER},
        {"DefaultType", GXV_INTEGER}, {"RecordsetType", GXV_INTEGER}, {"BOFAction", GXV_INTEGER}, {"EOFAction", GXV_INTEGER}, {"Options", GXV_LONG},
        {"Exclusive", GXV_BOOLEAN}, {"ReadOnly", GXV_BOOLEAN}};
    int let = (kind & GX_LET) && nargs == 1;
    if (i_getting(name, kind, nargs, "Recordset"))
    {
        *result = gx_vfromo(d->rs);
        return 1;
    }
    if (gx_ieq(name, "Recordset") && (kind & (GX_SET | GX_LET)) && nargs == 1)
    {
        GxObj *rs = gx_ochk(gx_vobj(args[0]));
        int32_t action = V_CLOSE, err = 0;
        if (rs->cls != &gx_recordset_class)
            gx_err(13);
        if (rs == d->rs)
            return 1;
        if ((i_state(d) & GX_RSOPEN) && !d->asking && !i_ask(d, &action, &err))
        {
            if (err != 0)
                gx_reraise();
            return 1;
        }
        i_take(d, rs);
        if (i_moved(d, 1) != 0)
            gx_reraise();
        return 1;
    }
    if (i_getting(name, kind, nargs, "Database"))
    {
        GxObj *db = d->rs != NULL ? gx_rs_database(d->rs) : NULL;
        *result = gx_vfromo(db);
        gx_ofree(&db);
        return 1;
    }
    if (i_getting(name, kind, nargs, "EditMode"))
    {
        int32_t st = i_state(d);
        *result = gx_vfromi(st & GX_RSADD ? 2 : st & GX_RSEDIT ? 1 : 0, GXV_INTEGER);
        return 1;
    }
    if (i_calling(name, kind, nargs, "Refresh"))
    {
        i_open(d, 0);
        return 1;
    }
    if (i_calling(name, kind, nargs, "UpdateRecord"))
    {
        /* (no Validate) */
        if (!(i_state(d) & GX_RSOPEN))
            gx_err(91);
        if (i_save(d, 1) != 0 || i_load(d, 1) != 0)
            gx_reraise();
        return 1;
    }
    if (i_calling(name, kind, nargs, "UpdateControls"))
    {
        if (!(i_state(d) & GX_RSOPEN))
            gx_err(91);
        if (((i_state(d) & (GX_RSEDIT | GX_RSADD)) && i_try(d->rs, "CancelUpdate", GX_METHOD, 0, NULL, NULL) != 0) || i_load(d, 0) != 0)
            gx_reraise();
        return 1;
    }
    if (gx_ieq(name, "Align") && (let || i_getting(name, kind, nargs, "Align")))
    {
        /* vbAlignNone, Top, Bottom, Left, Right: AESXCL's numbers */
        AxControl *a = gxgui_control(d->ctl);
        int64_t n = let ? gx_v2ll(args[0]) : 0;
        if (n < 0 || n > 4)
            gx_err(380);
        if (let)
            ax_set_align(a, (int)n);
        else
            *result = gx_vfromi(ax_align(a), GXV_INTEGER);
        return 1;
    }
    for (size_t i = 0; i < sizeof(own) / sizeof(own[0]); ++i)
    {
        AxValue v = {AXV_STR, 0, 0, NULL};
        char *t;
        if (!gx_ieq(name, own[i].name))
            continue;
        if (let)
        {
            GxStr s = NULL;
            char b[24];
            if (own[i].vt == GXV_STRING)
                s = gx_v2s(args[0]), v.s = gx_cstr(s);
            else
            {
                int64_t n = own[i].vt == GXV_BOOLEAN ? gx_v2b(args[0]) : gx_v2ll(args[0]);
                if (own[i].vt == GXV_INTEGER && (n < 0 || n > 2))
                    gx_err(380);
                snprintf(b, sizeof(b), "%lld", (long long)n);
                v.s = b;
            }
            ax_member_set(gxgui_control(d->ctl), own[i].name, NULL, 0, &v);
            gx_sfree(&s);
            return 1;
        }
        if (!i_getting(name, kind, nargs, own[i].name))
            return 0;
        t = i_prop(d, own[i].name);
        if (own[i].vt == GXV_STRING)
            *result = i_vstr(*t == '\0' && gx_ieq(name, "Connect") ? "Access" : t);
        else if (own[i].vt == GXV_BOOLEAN)
            *result = gx_vfromb(GX_B(i_number(t) != 0));
        else
            *result = gx_vfromi(*t == '\0' && gx_ieq(name, "RecordsetType") ? 1 : *t == '\0' && gx_ieq(name, "DefaultType") ? 2 : i_number(t), own[i].vt);
        free(t);
        return 1;
    }
    return 0;
}

/* A control's DataSource, DataField and DataChanged; 0: it is none of them */
static int i_bound_invoke(GxObj *ctl, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int source = gx_ieq(name, "DataSource"), field = gx_ieq(name, "DataField"), changed = gx_ieq(name, "DataChanged");
    int put = (kind & (GX_LET | GX_SET)) && nargs == 1;
    i_Bound *b;
    i_How how;
    if (gx_ieq(name, "Picture") && put && (b = i_bound_of(ctl)) != NULL && b->how == B_PICTURE && !b->loading)
        b->forced = 1;
    if ((!source && !field && !changed) || !(put || ((kind & GX_GET) && nargs == 0)) || !i_how(ctl, &how))
        return 0;
    b = i_bound_of(ctl);
    if (!put)
    {
        *result = source ? gx_vfromo(b != NULL && b->data != NULL ? b->data->ctl : NULL) : field ? gx_vfroms(b != NULL ? b->field : NULL)
                : gx_vfromb(GX_B(b != NULL && b->data != NULL && i_changed(b)));
        return 1;
    }
    if (b == NULL)
    {
        i_Bound **at = &i_BOUNDS;
        while (*at != NULL)
            at = &(*at)->next;
        *at = b = calloc(1, sizeof(i_Bound));
        b->ctl = ctl;
        b->how = how;
        b->shown = i_now(b);
    }
    if (changed)
    {
        if (gx_v2b(args[0]))
            b->forced = 1;
        else
            i_unchanged(b);
        return 1;
    }
    if (source)
    {
        GxObj *o = gx_vobj(args[0]);
        i_Data *d = o != NULL ? i_data_of(o) : NULL;
        if (o != NULL && d == NULL)
            gx_err(380);
        b->data = d;
    }
    else
    {
        GxStr s = gx_v2s(args[0]);
        gx_smove(&b->field, &s);
    }
    b->how = how;
    if (b->data != NULL && (i_state(b->data) & GX_RSOPEN))
    {
        volatile int32_t err = 0;
        GxFrame f;
        gx_try(&f);
        if (setjmp(f.jb) != 0)
        {
            gx_untry(&f);
            i_loaded();
            gx_reraise();
        }
        f.mode = 1;
        i_BUSY++;
        err = i_load1(b);
        gx_untry(&f);
        i_loaded();
        if (err != 0)
            gx_reraise();
    }
    return 1;
}

static int i_invoke(GxObj *ctl, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Data *d = i_data_of(ctl);
    return d != NULL ? i_data_invoke(d, name, kind, nargs, args, result) : i_bound_invoke(ctl, name, kind, nargs, args, result);
}

/* ---- the form's side ------------------------------------------------------------------------------------------ */

/* A control made: a Data control; DataSource and DataField as its form's file has them (or the one Load copied) */
static void i_made(GxObj *ctl)
{
    AxControl *a = gxgui_control(ctl);
    AxValue v = {AXV_NONE, 0, 0, NULL};
    GxVar s;
    if (a == NULL)
        return;
    if (gx_ieq(ax_class_name(a), "TDataControl"))
    {
        i_Data *d = calloc(1, sizeof(i_Data));
        d->ctl = ctl;
        d->next = i_DATAS;
        i_DATAS = d;
        return;
    }
    ax_member_get(a, "DataField", NULL, 0, &v);
    if (v.s == NULL || *v.s == '\0')
    {
        v.s = NULL;
        ax_member_get(a, "DataSource", NULL, 0, &v);
        if (v.s == NULL || *v.s == '\0')
            return;
        v.s = "";
    }
    s = i_vstr(v.s);
    i_bound_invoke(ctl, "DataField", GX_LET, 1, &s, &s);
    gx_vfree(&s);
}

/* All of a form's are made: the DataSources by their names */
static void i_form(GxForm *f)
{
    for (i_Bound *b = i_BOUNDS; b != NULL; b = b->next)
        if (b->ctl != NULL && b->data == NULL && gxgui_form(b->ctl) == f)
        {
            AxValue v = {AXV_NONE, 0, 0, NULL};
            GxObj *o;
            ax_member_get(gxgui_control(b->ctl), "DataSource", NULL, 0, &v);
            o = v.s != NULL && *v.s != '\0' ? gxgui_named(f, v.s) : NULL;
            b->data = o != NULL ? i_data_of(o) : NULL;
        }
}

/* The form is to show, its Form_Load done: those not opened there yet are (and again after an Unload) */
static void i_showing(GxForm *f)
{
    for (i_Data *d = i_DATAS; d != NULL; d = d->next)
        if (gxgui_form(d->ctl) == f && d->rs == NULL)
        {
            char *name = i_prop(d, "DatabaseName"), *source = i_prop(d, "RecordSource");
            int has = *name != '\0' && *source != '\0';
            free(name);
            free(source);
            if (has)
                i_open(d, 1);
        }
}

/* It is to be unloaded: 0 not (Validate said no, or what was changed could not be saved); its records are let go */
static int i_unloading(GxForm *f, int user)
{
    for (i_Data *d = i_DATAS; d != NULL; d = d->next)
        if (gxgui_form(d->ctl) == f && (i_state(d) & GX_RSOPEN) && !d->asking)
        {
            int32_t action = V_UNLOAD, err = 0;
            if (i_ask(d, &action, &err))
                continue;
            if (err != 0 && !user)
                gx_reraise();
            if (err != 0)
                i_report(d, err);
            return 0;
        }
    for (i_Data *d = i_DATAS; d != NULL; d = d->next)
        if (gxgui_form(d->ctl) == f)
            i_drop(d);
    return 1;
}

static void i_gone(GxObj *ctl)
{
    for (i_Data **p = &i_DATAS; *p != NULL; p = &(*p)->next)
        if ((*p)->ctl == ctl)
        {
            i_Data *d = *p;
            for (i_Bound *b = i_BOUNDS; b != NULL; b = b->next)
                if (b->data == d)
                    b->data = NULL;
            *p = d->next;
            i_drop(d);
            free(d);
            return;
        }
    for (i_Bound **p = &i_BOUNDS; *p != NULL; p = &(*p)->next)
        if ((*p)->ctl == ctl)
        {
            if (i_BUSY > 0)
                (*p)->ctl = NULL, (*p)->data = NULL;
            else
                i_bound_free(p);
            return;
        }
}

static const GxDataFns i_FNS = {i_made, i_form, i_showing, i_unloading, i_gone, i_clicked, i_invoke};

void gx_data_init(void)
{
    gx_data_fns = &i_FNS;
}
