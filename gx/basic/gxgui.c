/*
 * gx (AES Everywhere A5): gxBasic's forms on AESXCL -- NappBuilder's nbgui.c (NappBasic's, on NAppGUI) with AESXCL
 * in NAppGUI's place: a form is its .xfm (AESXCL makes it, nb_form_xfm), its controls objects over their
 * components (gxbind.c), MsgBox and InputBox, the program's loop (gxmain.c's osmain).
 *
 * NBRT_GUI_HIDDEN=1 shows no window (tests): forms are made and their handlers run, MsgBox prints and answers its
 * first button, InputBox gives its default, and the program ends after its Sub Main or first form's Load.
 * NBRT_GUI_HIDDEN=<ms> (more than 1) runs the loop instead, with no window shown, until the forms go or that long
 * has passed: timers tick.
 *
 * A control's members are its component's (ncomp.h): found by their VB6 names in the descriptors, done by AESXCL's
 * member layer (gx's nctl_*), which says what event a change makes happen; Name, Index and SetFocus are the form's,
 * here.  A control array is an object of its own over its elements: opt(1), opt.Count.  Picture boxes, images,
 * shapes and the file system's lists have more members (gxdraw.c).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <osapp/osmain.h>
#include "gxbind.h"

#if defined(_WIN32)
#include <windows.h>
#endif

void gx_osmain_until(long long ms);         /* gxmain.c: the loop ends by then too */

typedef struct _bind_t i_Bind;
typedef struct _ext_t i_Ext;
typedef struct _ctl_t i_Ctl;

/* A handler of a form */
struct _bind_t
{
    NBForm *form;
    int32_t control;
    int32_t event;
    void (*fn)(NBForm *f, int16_t *key);
};

/* What a form has beyond NBForm */
struct _ext_t
{
    i_Bind *binds;
    int32_t nbinds;
    NBStr caption;
    int hiding;         /* the program hides it: its window's close is ours */
};

/* A control as an object */
struct _ctl_t
{
    NBObj base;
    NBForm *form;       /* the control lives as long as its form: no reference */
    GxBind b;
    int32_t index;
    int32_t aindex;     /* its index in a control array, -1 none */
};

/* A control array: its elements by index (NULL where none); they are the form's, not its */
typedef struct _arr_t i_Arr;
struct _arr_t
{
    NBObj base;
    i_Ctl **items;
    int32_t n;
};

static int i_HIDDEN = 0;
static int i_HIDDEN_MS = 0;
static int32_t i_SHOWN = 0;
static int32_t i_MODALS = 0;
static int i_RUNNING = 0;
static int i_FINISHED = 0;
static NBObj **i_LATER = NULL;          /* references to release when no window event is running */
static int32_t i_NLATER = 0;
static NBForm **i_FORMS = NULL;         /* the forms shown */
static int32_t i_NFORMS = 0;

static i_Ext *i_ext(NBForm *f)
{
    return (i_Ext *)f->binds;
}

static AxControl *i_form(NBForm *f)
{
    return (AxControl *)f->window;
}

static void i_later(NBObj *o)
{
    i_LATER = realloc(i_LATER, sizeof(NBObj *) * (size_t)(i_NLATER + 1));
    i_LATER[i_NLATER++] = o;
}

static void i_flush(void)
{
    while (i_NLATER > 0)
    {
        NBObj *o = i_LATER[--i_NLATER];
        nb_ofree(&o);
    }
}

/* A handler with its form kept alive (Unload Me may drop the last other reference) */
static void i_run(NBForm *f, void (*fn)(NBForm *f, int16_t *key), int16_t *key)
{
    nb_oref((NBObj *)f);
    fn(f, key);
    i_later((NBObj *)f);
}

static void i_finish(void)
{
    if (i_FINISHED == 0)
    {
        i_FINISHED = 1;
        osapp_finish();
    }
}

/* No window left: the program ends, as VB6's does when its last form goes */
static void i_check_end(void)
{
    if (i_RUNNING && i_SHOWN == 0 && i_MODALS == 0)
        i_finish();
}

static void i_shown(NBForm *f, int shown)
{
    if (shown)
    {
        i_FORMS = realloc(i_FORMS, sizeof(NBForm *) * (size_t)(i_NFORMS + 1));
        i_FORMS[i_NFORMS++] = f;
        return;
    }
    for (int32_t i = 0; i < i_NFORMS; ++i)
        if (i_FORMS[i] == f)
        {
            i_FORMS[i] = i_FORMS[--i_NFORMS];
            return;
        }
}

/* It goes from the screen, as the program or the user had it */
static void i_gone(NBForm *f)
{
    f->shown = 0;
    i_SHOWN--;
    i_shown(f, 0);
    i_later((NBObj *)f);                    /* the reference Show took */
    i_check_end();
}

static void i_hide(NBForm *f)
{
    i_Ext *x = i_ext(f);
    if (!f->shown)
        return;
    if (!i_HIDDEN && i_form(f) != NULL)
    {
        x->hiding = 1;
        if (f->modal)
            ax_close(i_form(f));            /* (ax_show_modal returns) */
        else
            ax_hide(i_form(f));
        x->hiding = 0;
    }
    i_gone(f);
}

/* Form_Unload, Cancel as it says; 1 when the form may go */
static int i_unload(NBForm *f)
{
    int16_t cancel = 0;
    if (f->def->unload != NULL)
    {
        nb_oref((NBObj *)f);
        f->def->unload(f, &cancel);
        i_later((NBObj *)f);
    }
    return cancel == 0;
}

/* The user closes its window: Form_Unload says whether it may */
static void i_OnCloseQuery(AxControl *sender, int *can_close, void *data)
{
    NBForm *f = data;
    (void)sender;
    if (!i_ext(f)->hiding)
        *can_close = i_unload(f);
}

static void i_OnClose(AxControl *sender, int *action, void *data)
{
    NBForm *f = data;
    (void)sender;
    *action = AX_CAHIDE;
    if (!i_ext(f)->hiding && f->shown)
        i_gone(f);
}

static void i_OnResize(AxControl *sender, void *data)
{
    NBForm *f = data;
    (void)sender;
    if (f->shown && f->def->resize != NULL)
        i_run(f, f->def->resize, NULL);
}

static void i_fire_key(i_Ctl *c, int32_t event, int16_t *key);

/* What the control's binding hands out: its handlers; then what they let go is let go (a timer's, in the loop) */
static void i_ctl_fire(void *data, int32_t event, int16_t *key)
{
    i_Ctl *c = (i_Ctl *)data;
    if (event == NBE_TIMER)
    {
        if (i_FINISHED)
            return;
        i_fire_key(c, NBE_TIMER, NULL);
        i_flush();
        return;
    }
    i_fire_key(c, event, key);
}

static int i_ctl_invoke(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result);

static void i_ctl_fields(NBObj *o)
{
    gxbind_fini(&((i_Ctl *)o)->b);
}

static const NBClass i_CONTROL = {"Control", sizeof(i_Ctl), NULL, NULL, i_ctl_fields, i_ctl_invoke, NULL};

static int i_arr_invoke(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result);

static void i_arr_fields(NBObj *o)
{
    i_Arr *a = (i_Arr *)o;
    free(a->items);
    a->items = NULL;
    a->n = 0;
}

static const NBClass i_ARRAY = {"Object", sizeof(i_Arr), NULL, NULL, i_arr_fields, i_arr_invoke, NULL};

static void i_arr_put(i_Arr *a, int32_t index, i_Ctl *c)
{
    if (index >= a->n)
    {
        a->items = realloc(a->items, sizeof(i_Ctl *) * (size_t)(index + 1));
        memset(a->items + a->n, 0, sizeof(i_Ctl *) * (size_t)(index + 1 - a->n));
        a->n = index + 1;
    }
    a->items[index] = c;
}

/* opt(i) (Item), Count, LBound, UBound, For Each */
static int i_arr_invoke(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result)
{
    i_Arr *a = (i_Arr *)o;
    int32_t i, count = 0, lb = -1;
    for (i = 0; i < a->n; ++i)
        if (a->items[i] != NULL)
        {
            count++;
            if (lb < 0)
                lb = i;
        }
    if (nb_ieq(name, "Item") && (kind & (NB_GET | NB_METHOD)) && nargs == 1)
    {
        int64_t index = nb_v2ll(args[0]);
        if (index < 0 || index >= a->n || a->items[index] == NULL)
            nb_err(340);
        *result = nb_vfromo((NBObj *)a->items[index]);
        return 1;
    }
    if ((kind & NB_GET) && nargs == 0 && (nb_ieq(name, "Count") || nb_ieq(name, "LBound") || nb_ieq(name, "UBound")))
    {
        int32_t v = nb_ieq(name, "Count") ? count : (nb_ieq(name, "LBound") ? (lb < 0 ? 0 : lb) : a->n - 1);
        *result = nb_vfromi(v, NBV_LONG);
        return 1;
    }
    if ((kind & NB_GET) && nargs == 0 && nb_ieq(name, "_NewEnum"))
    {
        NBVar *items = calloc((size_t)(count + 1), sizeof(NBVar));
        int32_t k = 0;
        for (i = 0; i < a->n; ++i)
            if (a->items[i] != NULL)
                items[k++] = nb_vfromo((NBObj *)a->items[i]);
        result->vt = NBV_ARRAY | NBV_VARIANT;
        result->u.a = nb_varray(count, items);
        for (i = 0; i < count; ++i)
            nb_vfree(&items[i]);
        free(items);
        return 1;
    }
    return 0;
}

/* VB6's Forms: the forms shown, a Collection of them */
NBObj *nb_forms(void)
{
    NBObj *c = nb_onew(&nb_collection_class);
    for (int32_t i = 0; i < i_NFORMS; ++i)
    {
        NBVar v = nb_vfromo((NBObj *)i_FORMS[i]), r = nb_vfromi(0, NBV_EMPTY);
        nb_collection_class.invoke(c, "Add", NB_METHOD, 1, &v, &r);
        nb_vfree(&v);
        nb_vfree(&r);
    }
    return c;
}

/* A form from its .xfm's text: AESXCL makes it, every property as written (gxBasic's NBFormDef.layout) */
void *nb_form_xfm(const char *text)
{
    AxControl *form = ax_form_read_xfm(NULL, text, NULL, NULL);
    if (form == NULL)
        nb_errtext(5, ax_xfm_error()[0] != '\0' ? ax_xfm_error() : "the form could not be made");
    if (getenv("GX_DEBUG") && ax_xfm_skipped()[0] != '\0')
        fprintf(stderr, "gx: the form's .xfm: not set: %s\n", ax_xfm_skipped());
    return form;
}

void nb_form_init(NBForm *f, const NBFormDef *def)
{
    i_Ext *x = calloc(1, sizeof(i_Ext));
    AxControl *form;
    int32_t i;
    f->def = def;
    f->binds = x;
    form = def->layout(f);                  /* the form its .xfm makes (nb_form_xfm) */
    f->layout = form;
    f->window = form;
    if (form == NULL)
        nb_errtext(5, "the form could not be made");
    if (def->title != NULL)
        ax_set_caption(form, def->title);
    x->caption = nb_snew(ax_caption(form), (int32_t)strlen(ax_caption(form)));
    ax_on_close_query(form, i_OnCloseQuery, f);
    ax_on_close(form, i_OnClose, f);

    /* The controls' objects */
    for (i = 0; i < def->nctl; ++i)
    {
        const NBCtlDef *d = &def->ctl[i];
        i_Ctl *c = (i_Ctl *)nb_onew(&i_CONTROL);
        c->form = f;
        c->index = i;
        c->aindex = d->index;
        gxbind_init(&c->b, d, f, form, i_ctl_fire, c);
        *(NBObj **)((char *)f + d->field) = (NBObj *)c;
        if (d->index >= 0)
        {
            i_Arr **a = (i_Arr **)((char *)f + d->array);
            if (*a == NULL)
                *a = (i_Arr *)nb_onew(&i_ARRAY);
            i_arr_put(*a, d->index, c);
        }
    }

    /* Their handlers */
    x->binds = calloc((size_t)def->nevt + 1, sizeof(i_Bind));
    x->nbinds = def->nevt;
    for (i = 0; i < def->nevt; ++i)
    {
        const NBEvtDef *e = &def->evt[i];
        i_Bind *b = &x->binds[i];
        i_Ctl *c = *(i_Ctl **)((char *)f + def->ctl[e->control].field);
        b->form = f;
        b->control = e->control;
        b->event = e->event;
        b->fn = e->fn;
        gxbind_want(&c->b, e->event);
    }

    /* Form_Resize: when the form shows, and as its window changes size */
    if (def->resize != NULL)
        ax_on_resize(form, i_OnResize, f);

    /* What the user does is listened to; the timers tick from now on (in the loop, after Form_Load) */
    for (i = 0; i < def->nctl; ++i)
        gxbind_listen(&(*(i_Ctl **)((char *)f + def->ctl[i].field))->b);
}

void nb_form_fini(NBForm *f)
{
    i_Ext *x = i_ext(f);
    AxControl *form = i_form(f);
    for (int32_t i = 0; f->def != NULL && i < f->def->nctl; ++i)
    {
        i_Ctl *c = *(i_Ctl **)((char *)f + f->def->ctl[i].field);
        if (c != NULL)
        {
            gxbind_stop(&c->b);
            nctl_fini(&c->b.nc);            /* (a control's object may outlive its form) */
        }
    }
    if (form != NULL)
    {
        ax_on_close_query(form, NULL, NULL);
        ax_on_close(form, NULL, NULL);
        ax_on_resize(form, NULL, NULL);
        ax_free(form);
    }
    f->window = NULL;
    f->layout = NULL;
    if (x != NULL)
    {
        nb_sfree(&x->caption);
        free(x->binds);
        free(x);
    }
    f->binds = NULL;
}

/* Show; modal: vbModal (the code waits until the form goes) */
void nb_form_show(NBForm *f, int32_t modal)
{
    if (f->shown)
        return;
    f->shown = 1;
    i_SHOWN++;
    i_shown(f, 1);
    nb_oref((NBObj *)f);
    if (f->def->resize != NULL)
        i_run(f, f->def->resize, NULL);
    if (i_HIDDEN)
        return;
    if (modal)
    {
        f->modal = 1;
        i_MODALS++;
        ax_show_modal(i_form(f));
        i_MODALS--;
        f->modal = 0;
        if (f->shown)
            i_hide(f);
    }
    else
        ax_show(i_form(f));
}

/* Unload x */
void nb_form_unload(NBObj *o)
{
    NBForm *f = (NBForm *)nb_ochk(o);
    if (f->def == NULL)
        nb_err(13);
    if (i_unload(f))
        i_hide(f);
}

/* A form's own members: Show [modal], Hide, Controls, Caption, Visible */
int nb_form_invoke(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result)
{
    NBForm *f = (NBForm *)o;
    i_Ext *x = i_ext(f);
    if (nb_ieq(name, "Show") && (kind & NB_METHOD) && nargs <= 2)
    {
        nb_form_show(f, nargs > 0 && args[0].vt != NBV_ERROR ? (int32_t)nb_v2ll(args[0]) : 0);
        return 1;
    }
    if (nb_ieq(name, "Hide") && (kind & NB_METHOD) && nargs == 0)
    {
        i_hide(f);
        return 1;
    }
    if (nb_ieq(name, "Controls") && (kind & NB_GET) && nargs == 0)
    {
        NBObj *c = nb_onew(&nb_collection_class);
        for (int32_t i = 0; i < f->def->nctl; ++i)
        {
            NBObj *ctl = *(NBObj **)((char *)f + f->def->ctl[i].field);
            NBVar v, r = nb_vfromi(0, NBV_EMPTY);
            if (ctl == NULL)
                continue;
            v = nb_vfromo(ctl);
            nb_collection_class.invoke(c, "Add", NB_METHOD, 1, &v, &r);
            nb_vfree(&v);
            nb_vfree(&r);
        }
        *result = nb_vfromo(c);
        nb_ofree(&c);
        return 1;
    }
    if (nb_ieq(name, "Caption") && (kind & NB_GET) && nargs == 0)
    {
        *result = nb_vfroms(x->caption);
        return 1;
    }
    if (nb_ieq(name, "Caption") && (kind & NB_LET) && nargs == 1)
    {
        NBStr s = nb_v2s(args[0]);
        nb_smove(&x->caption, &s);
        ax_set_caption(i_form(f), nb_cstr(x->caption));
        return 1;
    }
    if (nb_ieq(name, "Visible") && (kind & NB_GET) && nargs == 0)
    {
        *result = nb_vfromb(NB_B(f->shown));
        return 1;
    }
    if (nb_ieq(name, "Visible") && (kind & NB_LET) && nargs == 1)
    {
        if (nb_v2b(args[0]))
            nb_form_show(f, 0);
        else
            i_hide(f);
        return 1;
    }
    return 0;
}

/* ---- controls ------------------------------------------------------------------------------------------------ */

static NBStr i_str(const char *s)
{
    return nb_snew(s, s != NULL ? (int32_t)strlen(s) : 0);
}

static void i_setstr(NBVar *result, const char *s)
{
    NBStr t = i_str(s);
    *result = nb_vfroms(t);
    nb_sfree(&t);
}

/* The handlers of a control's event (KeyPress: with its key) */
static void i_fire_key(i_Ctl *c, int32_t event, int16_t *key)
{
    i_Ext *x = i_ext(c->form);
    if (x == NULL)
        return;
    for (int32_t i = 0; i < x->nbinds; ++i)
        if (x->binds[i].control == c->index && x->binds[i].event == event)
            i_run(c->form, x->binds[i].fn, key);
}

static void i_fire(i_Ctl *c, int32_t event)
{
    i_fire_key(c, event, NULL);
}

static int i_is(const char *name, int32_t kind, int32_t want, int32_t nargs, int32_t n, const char *a, const char *b)
{
    return (kind & want) && nargs == n && (nb_ieq(name, a) || (b != NULL && nb_ieq(name, b)));
}

/* An argument as the member's type wants it; a string's NBStr in *str, to free */
static NCVal i_val(NBVar v, const nctype_t type, NBStr *str)
{
    switch (type)
    {
    case NCT_STR:
    case NCT_TEXT:
    case NCT_FILE:
    case NCT_ENUM:
    case NCT_LIST:
        *str = nb_v2s(v);
        return ncval_str(nb_cstr(*str));
    case NCT_BOOL:
        return ncval_bool(nb_v2b(v) != 0);
    case NCT_REAL:
        return ncval_real(nb_v2d(v));
    default:
        return ncval_int(nb_v2ll(v));
    }
}

/* A value the run time gives, as VB6 has it: Min, Max and Value of a slider Double, a check box's Value Integer,
 * counts and indexes Long */
static void i_result(const NCMember *m, const NCVal *out, NBVar *result)
{
    switch (m->type)
    {
    case NCT_STR:
    case NCT_TEXT:
    case NCT_FILE:
    case NCT_ENUM:
    case NCT_LIST:
        i_setstr(result, out->s);
        break;
    case NCT_BOOL:
        *result = nb_vfromb(NB_B(out->i != 0));
        break;
    case NCT_REAL:
        *result = nb_vfromd(out->r, NBV_DOUBLE);
        break;
    default:
        *result = nb_vfromi((int32_t)out->i, nb_ieq(m->basic, "Value") ? NBV_INTEGER : NBV_LONG);
        break;
    }
}

/* A member of the control's component, by its VB6 name */
static int i_member(i_Ctl *c, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result)
{
    const NCMember *m = ncomp_member(c->b.nc.comp, name, NCL_BASIC);
    NCVal in[8], out;
    NBStr strs[8];
    nctype_t types[8];
    uint32_t event = NC_NOEVENT, n = 0, req = 0;
    int32_t i;
    int r = NC_NONE;
    if (m == NULL || nargs > 8)
        return 0;
    memset(strs, 0, sizeof(strs));
    memset(&out, 0, sizeof(out));
    if ((kind & NB_LET) && (m->flags & NCM_SET) && nargs == 1)
    {
        in[0] = i_val(args[0], m->type, &strs[0]);
        r = nctl_set(&c->b.nc, m, &in[0], &event);
    }
    else if ((kind & (NB_GET | NB_METHOD)) && (m->flags & NCM_GET) && (n = ncomp_params(m, types, 8, &req)) == (uint32_t)nargs)
    {
        for (i = 0; i < nargs; ++i)
            in[i] = i_val(args[i], types[i], &strs[i]);
        r = nctl_get(&c->b.nc, m, in, (uint32_t)nargs, &out);
        if (r == NC_OK)
            i_result(m, &out, result);
    }
    else if ((kind & NB_METHOD) && (m->flags & NCM_METHOD) && (n = ncomp_params(m, types, 8, &req)) >= (uint32_t)nargs && req <= (uint32_t)nargs)
    {
        for (i = 0; i < nargs; ++i)
            in[i] = i_val(args[i], types[i], &strs[i]);
        r = nctl_call(&c->b.nc, m, in, (uint32_t)nargs, &out, &event);
        if (r == NC_OK && m->type != NCT_VOID)
            i_result(m, &out, result);
    }
    for (i = 0; i < 8; ++i)
        nb_sfree(&strs[i]);
    if (r == NC_NONE)
        return 0;
    if (r != NC_OK)
        nb_err(r);
    if (event != NC_NOEVENT)
        i_fire(c, (int32_t)event);
    return 1;
}

static int i_ctl_invoke(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result)
{
    i_Ctl *c = (i_Ctl *)o;
    if (i_is(name, kind, NB_GET, nargs, 0, "Name", NULL))
    {
        i_setstr(result, c->form->def->ctl[c->index].name);
        return 1;
    }
    if (i_is(name, kind, NB_GET, nargs, 0, "Index", NULL))
    {
        if (c->aindex < 0)
            nb_err(343);                    /* VB6's "Object not an array" */
        *result = nb_vfromi(c->aindex, NBV_INTEGER);
        return 1;
    }
    if (nctl_control(&c->b.nc) == NULL)
        nb_err(91);                         /* (its form is gone) */
    if (c->b.kind != NBK_MENUITEM && c->b.kind != NBK_TIMER && c->b.kind != NBK_LAYOUT && c->b.kind != NBK_NONVISUAL && i_is(name, kind, NB_METHOD, nargs, 0, "SetFocus", NULL))
    {
        if (!i_HIDDEN)
            ax_set_focus(nctl_control(&c->b.nc));
        return 1;
    }
    /* Enabled and Visible first: gxdraw.c's controls have them too */
    if (c->b.gfx != NULL && !nb_ieq(name, "Enabled") && !nb_ieq(name, "Visible"))
    {
        int change = 0;
        if (gxdraw_invoke(c->b.gfx, name, kind, nargs, args, result, &change))
        {
            if (change)
                i_fire(c, NBE_CHANGE);
            return 1;
        }
    }
    return i_member(c, name, kind, nargs, args, result);
}

/* ---- MsgBox, InputBox ---------------------------------------------------------------------------------------- */

static int16_t (*i_CONSOLE_MSGBOX)(NBStr prompt, int32_t buttons, NBStr title) = NULL;

static const char *i_appname(char *buf, size_t n)
{
    NBStr name = nb_app_exename();
    snprintf(buf, n, "%s", nb_cstr(name));
    nb_sfree(&name);
    return buf;
}

/* MsgBox: the system's message box with VB6's buttons, icons, default and answers (vbOK 1 ... vbNo 7) */
static int16_t i_msgbox(NBStr prompt, int32_t buttons, NBStr title)
{
    char app[256];
    const char *t = title != NULL ? nb_cstr(title) : i_appname(app, sizeof(app));
    if (i_HIDDEN)
        return i_CONSOLE_MSGBOX(prompt, buttons, title);
#if defined(_WIN32)
    {
        /* Windows' own (VB6's): its MB_ and ID_ are VB6's numbers */
        int np = MultiByteToWideChar(CP_UTF8, 0, nb_cstr(prompt), -1, NULL, 0);
        int nt = MultiByteToWideChar(CP_UTF8, 0, t, -1, NULL, 0);
        wchar_t *wp = calloc((size_t)np + 1, sizeof(wchar_t)), *wt = calloc((size_t)nt + 1, sizeof(wchar_t));
        int r;
        MultiByteToWideChar(CP_UTF8, 0, nb_cstr(prompt), -1, wp, np);
        MultiByteToWideChar(CP_UTF8, 0, t, -1, wt, nt);
        r = MessageBoxW(GetActiveWindow(), wp, wt, (UINT)buttons);
        free(wp);
        free(wt);
        return (int16_t)r;
    }
#else
    {
        /* AESXCL's: Delphi's buttons and types; its answers are VB6's numbers (mrOK 1 ... mrNo 7) */
        static const int sets[6] = {0x04, 0x0C, 0x70, 0x0B, 0x03, 0x18};   /* mbOK, mbOKCancel... as bits */
        int icon = buttons & 0x70, type = icon == 16 ? 1 : icon == 32 ? 3 : icon == 48 ? 0 : icon == 64 ? 2 : 4;
        (void)t;
        return (int16_t)ax_message_dlg(nb_cstr(prompt), type, sets[(buttons & 7) <= 5 ? buttons & 7 : 0]);
    }
#endif
}

/* InputBox: the text, or "" when cancelled */
static NBStr i_inputbox(NBStr prompt, NBStr title, NBStr def)
{
    char app[256], value[1024];
    if (i_HIDDEN)
        return nb_sref(def);
    snprintf(value, sizeof(value), "%s", nb_cstr(def));
    if (!ax_input_query(title != NULL ? nb_cstr(title) : i_appname(app, sizeof(app)), nb_cstr(prompt), value, (int)sizeof(value)))
        return NULL;
    return nb_snew(value, (int32_t)strlen(value));
}

/* ---- the program --------------------------------------------------------------------------------------------- */

void nb_gui_init(void)
{
    const char *h = getenv("NBRT_GUI_HIDDEN");
    i_HIDDEN = h != NULL && atoi(h) >= 1;
    i_HIDDEN_MS = h != NULL && atoi(h) > 1 ? atoi(h) : 0;
    i_CONSOLE_MSGBOX = nb_msgbox_fn;
    nb_msgbox_fn = i_msgbox;
    nb_inputbox_fn = i_inputbox;
    nb_loadpicture_fn = gxdraw_loadpicture;
}

/* After Sub Main: with no form shown, the program is over */
void nb_gui_running(void)
{
    i_RUNNING = 1;
    i_flush();
    if ((i_HIDDEN && i_HIDDEN_MS == 0) || i_SHOWN == 0)
        i_finish();
    else if (i_HIDDEN)
        gx_osmain_until(i_HIDDEN_MS);
}

void nb_gui_end(void)
{
    /* The forms still shown give back the reference Show took */
    i_RUNNING = 0;
    while (i_NFORMS > 0)
    {
        NBForm *f = i_FORMS[--i_NFORMS];
        f->shown = 0;
        i_SHOWN--;
        i_later((NBObj *)f);
    }
    i_flush();
    free(i_LATER);
    free(i_FORMS);
    i_LATER = NULL;
    i_FORMS = NULL;
}
