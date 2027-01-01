/*
 * gx (AES-X A5): gxBasic's forms on AESXCL -- NappBuilder's nbgui.c (NappBasic's, on NAppGUI) with AESXCL
 * in NAppGUI's place: a form is its .xfm (AESXCL makes it, gx_form_xfm), its controls objects over their
 * components (gxbind.c), MsgBox and InputBox, the program's loop (gxmain.c's osmain).
 *
 * GXRT_GUI_HIDDEN=1 shows no window (tests): forms are made and their handlers run, MsgBox prints and answers its
 * first button, InputBox gives its default, and the program ends after its Sub Main or first form's Load.
 * GXRT_GUI_HIDDEN=<ms> (more than 1) runs the loop instead, with no window shown, until the forms go or that long
 * has passed: timers tick.
 *
 * A control's members are its component's (ncomp.h): found by their VB6 names in the descriptors, done by AESXCL's
 * member layer (gx's nctl_*), which says what event a change makes happen; Name, Index and SetFocus are the form's,
 * here.  A control array is an object of its own over its elements: opt(1), opt.Count.  Picture boxes, images,
 * shapes and the file system's lists have more members (gxdraw.c).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <osapp/osmain.h>
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__) && !defined(__GEMX__)
#include <aes.h>                            /* (wind_get, graf_mouse: AESXCL's AES) */
#endif
#include "gxbind.h"

#if defined(_WIN32)
#include <windows.h>
extern int aesw_look_on(ULONG_PTR *key);    /* (spike\aes_win.c) */
extern void aesw_look_off(ULONG_PTR key);
#endif

void gx_osmain_until(long long ms);         /* gxmain.c: the loop ends by then too */
void gx_osmain_round(void (*fn)(void));     /* gxmain.c: called each round of the loop, before its events */

typedef struct _bind_t i_Bind;
typedef struct _ext_t i_Ext;
typedef struct _ctl_t i_Ctl;

/* A handler of a form */
struct _bind_t
{
    GxForm *form;
    int32_t control;
    int32_t event;
    void (*fn)(GxForm *f, GxObj *ctl, int32_t index, int16_t *args);
};

/* What a form has beyond GxForm */
struct _ext_t
{
    i_Bind *binds;
    int32_t nbinds;
    GxStr caption;
    int hiding;         /* the program hides it: its window's close is ours */
    int loading;        /* made, not shown yet: its Form_Load may have run */
    int unloaded;       /* Unload Me in its Form_Load: the Show that loaded it shows nothing (VB6's) */
    GxDraw *draw;       /* (A13 V3) what is drawn on it, its Picture and its scale (gxdraw.c), made as needed */
    GxStr tag;
    GxObj *icon;        /* its Icon, kept: AESXCL's windows have none */
    int32_t pointer;
    const char *xfm;    /* (A13 V4) its .xfm's text */
    i_Ctl **more;       /* the controls made while it runs: Load's, Controls.Add's */
    int32_t nmore;
    int noauto;         /* (A13 V7) an MDI form's AutoShowChildren is False */
    /* (A13 V7) a user control's */
    i_Ctl *site;        /* the control it is on its form; NULL when that is gone */
    GxObj *self;        /* gx_uc_self's */
    AxControl **alone;  /* its timers, menus and dialogs: AESXCL has them with the form */
    int32_t nalone;
    int ready;          /* its properties are read: its events are heard */
    int showing;
};

/* A control as an object */
struct _ctl_t
{
    GxObj base;
    GxForm *form;       /* the control lives as long as its form: no reference */
    GxBind b;
    const GxCtlDef *def; /* its line in the form's table; Load's has its model's, Controls.Add's its own (own) */
    GxCtlDef *own;
    int made;           /* (A13 V4) made while the program runs: it may be unloaded */
    int gone;           /* unloaded */
    int32_t index;      /* the line whose handlers are its; -1 none (Controls.Add's: WithEvents has them) */
    int32_t aindex;     /* its index in a control array, -1 none */
    GxStr tag;          /* (A13 V2) its Tag once the program has set it (tagged) */
    int tagged;
    int32_t pointer;    /* its MousePointer, VB6's number */
    GxItems *items;     /* (A13 V3) its rows' and columns' objects (gxitems.c) */
    int ticking;        /* (A13 V5) a timer's handler runs: a DoEvents in it does not start it again */
    GxObj *uc;          /* (A13 V7) a user control: its class's object, which is what the program has */
};

/* A control array: its elements by index (NULL where none); they are the form's, not its */
typedef struct _arr_t i_Arr;
struct _arr_t
{
    GxObj base;
    GxForm *form;       /* (no reference: the array is its) */
    i_Ctl **items;
    int32_t n;
};

const GxDataFns *gx_data_fns = NULL;     /* (A13 V7) gxdata.c's: a program with a Data control */

static int i_HIDDEN = 0;
static int i_HIDDEN_MS = 0;
static int32_t i_SHOWN = 0;
static int32_t i_MODALS = 0;
static int i_RUNNING = 0;
static int i_FINISHED = 0;
static int i_WAITING = 0;               /* (A13 V5) DoEvents runs: what a handler let go stays till it is done */
static GxObj **i_LATER = NULL;          /* references to release when no window event is running */
static int32_t i_NLATER = 0;
static GxForm **i_FORMS = NULL;         /* the forms shown */
static int32_t i_NFORMS = 0;
static GxForm *i_ACTIVE = NULL;         /* (A13) hidden: the form shown last, its Activate had (no window says) */
static GxForm *(*i_MDI)(void) = NULL;   /* (A13 V7) makes the program's MDI form */
static GxForm *i_FRAME = NULL;          /* it, once it is made (its MDIForm_Load may run still) */
static GxForm *i_KID = NULL;            /* its child shown or activated last (hidden: no window says) */

static i_Ext *i_ext(GxForm *f)
{
    return (i_Ext *)f->binds;
}

static AxControl *i_form(GxForm *f)
{
    return (AxControl *)f->window;
}

static int32_t i_DEPTH = 0;              /* (A13) the form handlers running now (i_run, i_form_event, Form_Unload) */

static int i_ENDED = 0;                  /* (A13 V7) past gx_gui_end: nothing releases later any more */

static void i_later(GxObj *o)
{
    if (i_ENDED)                        /* (the default forms go now, a user control's Hide may run) */
    {
        gx_ofree(&o);
        return;
    }
    i_LATER = realloc(i_LATER, sizeof(GxObj *) * (size_t)(i_NLATER + 1));
    i_LATER[i_NLATER++] = o;
}

static void i_flush(void)
{
    while (i_NLATER > 0)
    {
        GxObj *o = i_LATER[--i_NLATER];
        gx_ofree(&o);
    }
}

/* What runs a handler, its form kept alive (Unload Me may drop the last other reference); (A13 V7) an error it leaves to
 * who made it run (cmd.Value = True with On Error) goes on once the form is let go */
#define i_KEPT(form, what)                                                                                             \
    do                                                                                                                 \
    {                                                                                                                  \
        GxObj *const kept = gx_oref((GxObj *)(form));                                                                  \
        const int32_t depth = i_DEPTH;                                                                                 \
        GxFrame frame;                                                                                                 \
        gx_try(&frame);                                                                                                \
        if (setjmp(frame.jb) != 0)                                                                                     \
        {                                                                                                              \
            gx_untry(&frame);                                                                                          \
            i_DEPTH = depth;                                                                                           \
            i_later(kept);                                                                                             \
            gx_reraise();                                                                                              \
        }                                                                                                              \
        frame.mode = 1;                                                                                                \
        i_DEPTH = depth + 1;                                                                                           \
        what;                                                                                                          \
        gx_untry(&frame);                                                                                              \
        i_DEPTH = depth;                                                                                               \
        i_later(kept);                                                                                                 \
    } while (0)

static void i_run(GxForm *f, void (*fn)(GxForm *f, int16_t *key), int16_t *key)
{
    i_KEPT(f, fn(f, key));
}

/* (A13) A form's own event's handler, args as gxrt.h's gxevent_t has them */
static int i_has(GxForm *f, int32_t event)
{
    return f->def != NULL && f->def->event != NULL && (f->def->events & (1u << event)) != 0;
}

static void i_form_event(GxForm *f, int32_t event, int16_t *args)
{
    if (i_has(f, event))
        i_KEPT(f, f->def->event(f, event, args));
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

static void i_shown(GxForm *f, int shown)
{
    if (shown)
    {
        i_FORMS = realloc(i_FORMS, sizeof(GxForm *) * (size_t)(i_NFORMS + 1));
        i_FORMS[i_NFORMS++] = f;
        return;
    }
    for (int32_t i = 0; i < i_NFORMS; ++i)
        if (i_FORMS[i] == f)
        {
            i_NFORMS--;
            memmove(&i_FORMS[i], &i_FORMS[i + 1], sizeof(GxForm *) * (size_t)(i_NFORMS - i));
            return;
        }
}

/* (A13 V7) an MDI form's child, an MDI form */
static int i_style(GxForm *f)
{
    return i_form(f) != NULL && ax_kind(i_form(f)) == AX_FORM ? ax_form_style(i_form(f)) : AX_FSNORMAL;
}

/* MDIForm.ActiveForm: its active child, NULL none */
static GxForm *i_kid(void)
{
    if (!i_HIDDEN && i_FRAME != NULL && i_form(i_FRAME) != NULL)
    {
        AxControl *a = ax_mdi_active(i_form(i_FRAME));
        for (int32_t i = 0; a != NULL && i < i_NFORMS; ++i)
            if (i_form(i_FORMS[i]) == a)
                return i_FORMS[i];
        return NULL;
    }
    if (i_KID != NULL)
        return i_KID;
    for (int32_t i = i_NFORMS; i-- > 0;)
        if (i_style(i_FORMS[i]) == AX_FSMDICHILD)
            return i_FORMS[i];
    return NULL;
}

static void i_uc_shows(GxForm *f, int on);

/* It goes from the screen, as the program or the user had it */
static void i_gone(GxForm *f)
{
    i_uc_shows(f, 0);
    if (i_ACTIVE == f)
        i_ACTIVE = NULL;
    if (i_KID == f)
        i_KID = NULL;
    f->shown = 0;
    i_SHOWN--;
    i_shown(f, 0);
    i_later((GxObj *)f);                    /* the reference Show took */
    i_check_end();
}

static void i_hide(GxForm *f)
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

/* Form_QueryUnload (mode: VB6's UnloadMode, A13); 1 when the form may go */
static int i_queryunload(GxForm *f, int16_t mode)
{
    int16_t a[2] = {0, mode};
    if (i_has(f, GXF_QUERYUNLOAD))
        i_form_event(f, GXF_QUERYUNLOAD, a);
    return a[0] == 0;
}

static int i_unload_now(GxForm *f, int16_t mode);

/* (A13 V7) An MDI form's children before it, as VB6 has them: each one's QueryUnload, then each one's Unload.  0 when
 * one stays */
static int i_unload_kids(void)
{
    int32_t n = i_NFORMS, i;
    int go = 1;
    GxForm **kids = malloc(sizeof(GxForm *) * (size_t)(n + 1));
    for (i = 0, n = 0; i < i_NFORMS; ++i)
        if (i_style(i_FORMS[i]) == AX_FSMDICHILD)
            kids[n++] = (GxForm *)gx_oref((GxObj *)i_FORMS[i]);
    for (i = 0; go && i < n; ++i)
        go = !kids[i]->shown || i_queryunload(kids[i], 4);      /* (vbFormMDIForm) */
    for (i = 0; go && i < n; ++i)
        if (kids[i]->shown)
        {
            go = i_unload_now(kids[i], 4);
            if (go)
                i_hide(kids[i]);
        }
    for (i = 0; i < n; ++i)
        i_later((GxObj *)kids[i]);
    free(kids);
    return go;
}

/* Form_QueryUnload, (A13 V7) an MDI form's children, then the rest */
static int i_unload(GxForm *f, int16_t mode)
{
    if (!i_queryunload(f, mode) || (i_style(f) == AX_FSMDIFORM && !i_unload_kids()))
        return 0;
    return i_unload_now(f, mode);
}

/* Form_Unload, Cancel as it says, then its Data controls' Validate; 1 when the form may go */
static int i_unload_now(GxForm *f, int16_t mode)
{
    int16_t cancel = 0;
    if (f->def->unload != NULL)
        i_KEPT(f, f->def->unload(f, &cancel));
    return cancel == 0 && (gx_data_fns == NULL || gx_data_fns->unloading(f, mode == 0));
}

/* The user closes its window: Form_Unload says whether it may */
static void i_OnCloseQuery(AxControl *sender, int *can_close, void *data)
{
    GxForm *f = data;
    (void)sender;
    if (!i_ext(f)->hiding)
        *can_close = i_unload(f, 0);   /* (vbFormControlMenu) */
}

static void i_OnClose(AxControl *sender, int *action, void *data)
{
    GxForm *f = data;
    (void)sender;
    *action = AX_CAHIDE;
    if (!i_ext(f)->hiding && f->shown)
        i_gone(f);
}

static void i_OnResize(AxControl *sender, void *data)
{
    GxForm *f = data;
    (void)sender;
    if ((f->shown || (f->def->uc && i_ext(f)->ready)) && f->def->resize != NULL)
        i_run(f, f->def->resize, NULL);
}

/* (A13) the form's own events from AESXCL's */
static int16_t i_vbshift(unsigned ks)
{
    return (int16_t)(((ks & AX_SSSHIFT) ? 1 : 0) | ((ks & AX_SSCTRL) ? 2 : 0) | ((ks & AX_SSALT) ? 4 : 0));
}

static void i_FormClick(AxControl *s, void *data) { (void)s; i_form_event(data, GXF_CLICK, NULL); }
static void i_FormDblClick(AxControl *s, void *data) { (void)s; i_form_event(data, GXF_DBLCLICK, NULL); }
static void i_FormActivate(AxControl *s, void *data) { (void)s; i_form_event(data, GXF_ACTIVATE, NULL); }
static void i_FormDeactivate(AxControl *s, void *data) { (void)s; i_form_event(data, GXF_DEACTIVATE, NULL); }
static void i_FormPaint(AxControl *s, void *data) { (void)s; i_form_event(data, GXF_PAINT, NULL); }

static void i_form_key(GxForm *f, int32_t event, uint16_t *key, unsigned shift)
{
    int16_t a[2];
    a[0] = (int16_t)gxbind_vk(*key), a[1] = i_vbshift(shift);
    if (a[0] == 0)
        return;
    i_form_event(f, event, a);
    if (a[0] == 0)
        *key = 0;
}

static void i_FormKeyDown(AxControl *s, uint16_t *key, unsigned shift, void *data) { (void)s; i_form_key(data, GXF_KEYDOWN, key, shift); }
static void i_FormKeyUp(AxControl *s, uint16_t *key, unsigned shift, void *data) { (void)s; i_form_key(data, GXF_KEYUP, key, shift); }

static void i_FormKeyPress(AxControl *s, uint32_t *key, void *data)
{
    (void)s;
    if (*key > 0x7FFF)
        return;
    int16_t k = (int16_t)*key;
    i_form_event(data, GXF_KEYPRESS, &k);
    *key = (uint32_t)(uint16_t)k;
}

static void i_form_mouse(GxForm *f, int32_t event, int button, unsigned shift, int x, int y)
{
    int16_t a[8];
    a[0] = (int16_t)(button == AX_MBLEFT ? 1 : button == AX_MBRIGHT ? 2 : button == AX_MBMIDDLE ? 4 : 0);
    a[1] = i_vbshift(shift);
    gxdraw_mouse(i_ext(f)->draw, x, y, a);
    i_form_event(f, event, a);
}

static void i_FormMouseDown(AxControl *s, int b, unsigned sh, int x, int y, void *data) { (void)s; i_form_mouse(data, GXF_MOUSEDOWN, b, sh, x, y); }
static void i_FormMouseMove(AxControl *s, int b, unsigned sh, int x, int y, void *data) { (void)s; i_form_mouse(data, GXF_MOUSEMOVE, b, sh, x, y); }
static void i_FormMouseUp(AxControl *s, int b, unsigned sh, int x, int y, void *data) { (void)s; i_form_mouse(data, GXF_MOUSEUP, b, sh, x, y); }

static void i_FormMouseOver(AxControl *s, int b, unsigned sh, int x, int y, void *data)
{
    (void)s, (void)b;
    if (x >= 0 && y >= 0)
        i_form_mouse(data, GXF_MOUSEMOVE, AX_MBNONE, sh, x, y);
}

/* A6d: the program's language changed (its .xfm words already are in it): Form_LanguageChange */
static void i_OnLanguageChange(AxControl *sender, void *data)
{
    GxForm *f = data;
    (void)sender;
    if (f->def->language != NULL)
        i_run(f, f->def->language, NULL);
}

static void i_fire_key(i_Ctl *c, int32_t event, int16_t *key);

/* (A13 V7) a scroll bar in Basic: Scroll and Change, Min above Max, the thumb's length as VB6's (Pascal's: Delphi's) */
static void i_vb_ways(i_Ctl *c)
{
    AxControl *a = nctl_control(&c->b.nc);
    if (a != NULL && ax_kind(a) == AX_SCROLLBAR)
        ax_set_sb_vb(a, 1);
}

/* (A13 V7) VB6's Data */
static int i_isdata(const i_Ctl *c)
{
    return c->def->comp != NULL && strcmp(c->def->comp, "data") == 0;
}

/* A control's object is made: what a Data control and the controls bound to one have */
static i_Ctl *i_in(GxObj *o);
static const GxClass *i_uc_named(const char *id);
static void i_uc_unself(GxObj *self);

static void i_ctl_made(i_Ctl *c)
{
    if (i_isdata(c))
        gxbind_want(&c->b, GXE_CLICK);
    if (gx_data_fns != NULL)
        gx_data_fns->made((GxObj *)c);
}

/* What the control's binding hands out: its handlers; then what they let go is let go (a timer's, in the loop) */
static void i_uc_focus(i_Ctl *c, int on);

static void i_ctl_fire(void *data, int32_t event, int16_t *key)
{
    i_Ctl *c = (i_Ctl *)data;
    if (c->uc != NULL && (event == GXE_GOTFOCUS || event == GXE_LOSTFOCUS))
        i_uc_focus(c, event == GXE_GOTFOCUS);
    if (event == GXE_TIMER)
    {
        if (i_FINISHED || c->ticking)
            return;
        c->ticking = 1;
        i_fire_key(c, GXE_TIMER, NULL);
        c->ticking = 0;
        if (!i_WAITING)
            i_flush();
        return;
    }
    if (event == GXE_CLICK && i_isdata(c))
    {
        if (gx_data_fns != NULL && !c->gone)
            i_KEPT(c->form, gx_data_fns->clicked((GxObj *)c));  /* (its Click is no event of the program's) */
        return;
    }
    i_fire_key(c, event, key);
}

static int i_ctl_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
static void i_uc_end(i_Ctl *c);

/* What the program has of a control, and the control of that: a user control is its class's object */
static GxObj *i_out(i_Ctl *c)
{
    return c != NULL && c->uc != NULL ? c->uc : (GxObj *)c;
}

static void i_ctl_fields(GxObj *o)
{
    i_Ctl *c = (i_Ctl *)o;
    i_uc_end(c);
    if (gx_data_fns != NULL)
        gx_data_fns->gone(o);
    gxitems_free(&c->items);
    gxbind_fini(&c->b);
    gx_sfree(&c->tag);
    if (c->own != NULL)
    {
        free((char *)c->own->name);
        free(c->own);
    }
}

static const GxClass i_CONTROL = {"Control", sizeof(i_Ctl), NULL, NULL, i_ctl_fields, i_ctl_invoke, NULL};

static int i_arr_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);

static void i_arr_fields(GxObj *o)
{
    i_Arr *a = (i_Arr *)o;
    free(a->items);
    a->items = NULL;
    a->n = 0;
}

static void i_arr_load(i_Arr *a, GxVar at);

static const GxClass i_ARRAY = {"Object", sizeof(i_Arr), NULL, NULL, i_arr_fields, i_arr_invoke, NULL};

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
static int i_arr_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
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
    if (gx_ieq(name, "Item") && (kind & (GX_GET | GX_METHOD)) && nargs == 1)
    {
        int64_t index = gx_v2ll(args[0]);
        if (index < 0 || index >= a->n || a->items[index] == NULL)
            gx_err(340);
        *result = gx_vfromo(i_out(a->items[index]));
        return 1;
    }
    if ((kind & GX_GET) && nargs == 0 && (gx_ieq(name, "Count") || gx_ieq(name, "LBound") || gx_ieq(name, "UBound")))
    {
        int32_t v = gx_ieq(name, "Count") ? count : (gx_ieq(name, "LBound") ? (lb < 0 ? 0 : lb) : a->n - 1);
        *result = gx_vfromi(v, GXV_LONG);
        return 1;
    }
    if (gx_ieq(name, "_Load") && nargs == 1)    /* (A13 V4) Load cmd(i) */
    {
        i_arr_load(a, args[0]);
        return 1;
    }
    if ((kind & GX_GET) && nargs == 0 && gx_ieq(name, "_NewEnum"))
    {
        GxVar *items = calloc((size_t)(count + 1), sizeof(GxVar));
        int32_t k = 0;
        for (i = 0; i < a->n; ++i)
            if (a->items[i] != NULL)
                items[k++] = gx_vfromo(i_out(a->items[i]));
        result->vt = GXV_ARRAY | GXV_VARIANT;
        result->u.a = gx_varray(count, items);
        for (i = 0; i < count; ++i)
            gx_vfree(&items[i]);
        free(items);
        return 1;
    }
    return 0;
}

/* VB6's Forms: the forms shown, a Collection of them, but counted from 0 (A13 V7) */
typedef struct _forms_t i_Forms;
struct _forms_t
{
    GxObj base;
    GxObj *all;
};

static void i_forms_fields(GxObj *o)
{
    gx_ofree(&((i_Forms *)o)->all);
}

static int i_forms_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxObj *all = ((i_Forms *)o)->all;
    if (gx_ieq(name, "Item") && (kind & (GX_GET | GX_METHOD)) && nargs == 1)
    {
        int64_t i = gx_v2ll(args[0]);
        GxVar at = gx_vfromi(i + 1, GXV_LONG);
        if (i < 0 || i > 0x7FFFFFF)
            gx_err(9);
        return all->cls->invoke(all, name, kind, 1, &at, result);
    }
    if (gx_ieq(name, "_NewEnum") && (kind & GX_GET) && nargs == 0)
    {
        result->vt = GXV_ARRAY | GXV_VARIANT;
        result->u.a = gx_oitems(all);
        return 1;
    }
    return gx_ieq(name, "Count") && all->cls->invoke(all, name, kind, nargs, args, result);
}

static const GxClass i_FORMSCLASS = {"Forms", sizeof(i_Forms), NULL, NULL, i_forms_fields, i_forms_invoke, NULL};

GxObj *gx_forms(void)
{
    i_Forms *forms = (i_Forms *)gx_onew(&i_FORMSCLASS);
    GxObj *c = gx_onew(&gx_collection_class);
    forms->all = c;
    for (int32_t i = 0; i < i_NFORMS; ++i)
    {
        GxVar v = gx_vfromo((GxObj *)i_FORMS[i]), r = gx_vfromi(0, GXV_EMPTY);
        gx_collection_class.invoke(c, "Add", GX_METHOD, 1, &v, &r);
        gx_vfree(&v);
        gx_vfree(&r);
    }
    return (GxObj *)forms;
}

/* A form from its .xfm's text: AESXCL makes it, every property as written (gxBasic's GxFormDef.layout) */
static const char *i_XFM = NULL;             /* the text gx_form_xfm made a form of last */
static i_Ctl *i_SITE = NULL;                 /* (A13 V7) the control a user control is made for */
static int i_SIZED = 0;                      /* and takes its size from its design (Controls.Add) */
static AxControl *i_INTO = NULL;             /* its place, for gx_form_xfm */

void *gx_form_xfm(const char *text)
{
    AxControl *form = i_INTO;
    i_XFM = text;
    if (i_INTO != NULL)
    {
        int w, h;
        i_INTO = NULL;
        if (!ax_xfm_into(form, text, &w, &h))
            form = NULL;
        else if (i_SIZED)
            ax_set_width(form, w), ax_set_height(form, h);
    }
    else
        form = ax_form_read_xfm(NULL, text, NULL, NULL);
    if (form == NULL)
        gx_errtext(5, ax_xfm_error()[0] != '\0' ? ax_xfm_error() : "the form could not be made");
    if (getenv("GX_DEBUG") && ax_xfm_skipped()[0] != '\0')
        fprintf(stderr, "gx: the form's .xfm: not set: %s\n", ax_xfm_skipped());
    return form;
}

/* Its controls: the form's table's, then those made while it runs (A13 V4) */
static int32_t i_nctl(GxForm *f)
{
    i_Ext *x = i_ext(f);
    return f->def->nctl + (x != NULL ? x->nmore : 0);
}

static i_Ctl *i_ctl_at(GxForm *f, int32_t i)
{
    return i < f->def->nctl ? *(i_Ctl **)((char *)f + f->def->ctl[i].field) : i_ext(f)->more[i - f->def->nctl];
}

/* A control's object. index: the line of the table whose handlers are its; aindex: its in its array */
static i_Ctl *i_ctl_new(GxForm *f, const GxCtlDef *d, int32_t index, int32_t aindex)
{
    i_Ctl *c = (i_Ctl *)gx_onew(&i_CONTROL);
    c->form = f;
    c->def = d;
    c->index = index;
    c->aindex = aindex;
    return c;
}

/* (VB6's CheckBox: a click never greys it, only the program does) */
static void i_listen(GxBind *b)
{
    AxControl *c = nctl_control(&b->nc);
    if (c != NULL && ax_kind(c) == AX_CHECKBOX)
        ax_set_allow_grayed(c, 0);
    gxbind_listen(b);
}

static void i_uc_made(GxForm *f, i_Ctl *site);
static void i_uc_make(i_Ctl *c, const GxClass *cls, const char *props, int added);
static const char *i_uc_props(GxForm *f, const i_Ctl *c, char **own);

void gx_form_init(GxForm *f, const GxFormDef *def)
{
    i_Ext *x;
    AxControl *form;
    i_Ctl *site = def->uc ? i_SITE : NULL;
    int32_t i;
    if (def->uc && site == NULL)
        gx_errtext(429, "a user control is made on a form, or by Controls.Add");
    x = calloc(1, sizeof(i_Ext));
    x->loading = 1;
    f->def = def;
    f->binds = x;
    i_XFM = NULL;
    i_INTO = site != NULL ? nctl_control(&site->b.nc) : NULL;
    i_SITE = NULL;
    form = def->layout(f);                  /* the form its .xfm makes (gx_form_xfm) */
    x->xfm = i_XFM;
    f->layout = form;
    f->window = form;
    if (form != NULL && i_style(f) == AX_FSMDIFORM)
        i_FRAME = f;
    if (form == NULL)
        gx_errtext(5, "the form could not be made");
    if (site != NULL)
        i_uc_made(f, site);
    else
    {
        if (def->title != NULL)
            ax_set_caption(form, def->title);
        x->caption = gx_snew(ax_caption(form), (int32_t)strlen(ax_caption(form)));
        ax_on_close_query(form, i_OnCloseQuery, f);
        ax_on_close(form, i_OnClose, f);
    }

    /* The controls' objects */
    for (i = 0; i < def->nctl; ++i)
    {
        const GxCtlDef *d = &def->ctl[i];
        i_Ctl *c = i_ctl_new(f, d, i, d->index);
        {
            /* (a user control's timer or menu: its own, not another's of the same name) */
            AxControl *own = NULL;
            for (int32_t k = 0; own == NULL && k < x->nalone; ++k)
                if (strcmp(ax_name(x->alone[k]), d->name) == 0)
                    own = x->alone[k];
            if (own != NULL)
                gxbind_made(&c->b, d, own, i_ctl_fire, c);
            else
                gxbind_init(&c->b, d, f, form, i_ctl_fire, c);
        }
        i_vb_ways(c);
        *(GxObj **)((char *)f + d->field) = (GxObj *)c;
        if (d->index >= 0)
        {
            i_Arr **a = (i_Arr **)((char *)f + d->array);
            if (*a == NULL)
            {
                *a = (i_Arr *)gx_onew(&i_ARRAY);
                (*a)->form = f;
            }
            i_arr_put(*a, d->index, c);
        }
        i_ctl_made(c);
    }
    if (gx_data_fns != NULL)
        gx_data_fns->form(f);

    /* Their handlers */
    x->binds = calloc((size_t)def->nevt + 1, sizeof(i_Bind));
    x->nbinds = def->nevt;
    for (i = 0; i < def->nevt; ++i)
    {
        const GxEvtDef *e = &def->evt[i];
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
    if (def->language != NULL)
        ax_on_language_change(form, i_OnLanguageChange, f);
    /* (A13) the form's own events: where it has no control (the mouse), no control focused or KeyPreview (keys) */
    if (i_has(f, GXF_CLICK))
        ax_on_click(form, i_FormClick, f);
    if (i_has(f, GXF_DBLCLICK))
        ax_on_dbl_click(form, i_FormDblClick, f);
    if (i_has(f, GXF_KEYDOWN))
        ax_on_key_down(form, i_FormKeyDown, f);
    if (i_has(f, GXF_KEYUP))
        ax_on_key_up(form, i_FormKeyUp, f);
    if (i_has(f, GXF_KEYPRESS))
        ax_on_key_press(form, i_FormKeyPress, f);
    if (i_has(f, GXF_MOUSEDOWN))
        ax_on_mouse_down(form, i_FormMouseDown, f);
    if (i_has(f, GXF_MOUSEMOVE))
    {
        ax_on_mouse_move(form, i_FormMouseMove, f);
        ax_on_mouse_over(form, i_FormMouseOver, f);
    }
    if (i_has(f, GXF_MOUSEUP))
        ax_on_mouse_up(form, i_FormMouseUp, f);
    if (i_has(f, GXF_ACTIVATE))
        ax_on_activate(form, i_FormActivate, f);
    if (i_has(f, GXF_DEACTIVATE))
        ax_on_deactivate(form, i_FormDeactivate, f);
    if (i_has(f, GXF_PAINT))
        ax_on_paint(form, i_FormPaint, f);

    /* What the user does is listened to; the timers tick from now on (in the loop, after Form_Load) */
    for (i = 0; i < def->nctl; ++i)
        i_listen(&(*(i_Ctl **)((char *)f + def->ctl[i].field))->b);

    /* (A13 V7) Its user controls, before its Form_Load */
    for (i = 0; i < def->nctl; ++i)
        if (def->ctl[i].uc != NULL)
        {
            i_Ctl *c = *(i_Ctl **)((char *)f + def->ctl[i].field);
            char *own;
            const char *props = i_uc_props(f, c, &own);
            i_uc_make(c, def->ctl[i].uc, props, 0);
            free(own);
        }
}

/* ---- controls made and unloaded while the program runs (A13 V4) ---- */

/* The unloaded ones, each with the reference its form had: AESXCL's control goes, and the object with it, when no
 * event is under way (a control may unload itself in its own Click) -- between two rounds of the program's loop */
static i_Ctl **i_TRASH = NULL;
static int32_t i_NTRASH = 0;

static void i_trash_out(i_Ctl *c, int with_form)
{
    AxControl *a = nctl_control(&c->b.nc);
    i_uc_end(c);
    gxitems_free(&c->items);
    gxbind_fini(&c->b);
    if (a != NULL && !with_form)
        ax_free(a);
    gx_ofree((GxObj **)&c);
}

static void i_round(void)
{
    while (i_NTRASH > 0)
        i_trash_out(i_TRASH[--i_NTRASH], 0);
}

static void i_more(GxForm *f, i_Ctl *c)
{
    i_Ext *x = i_ext(f);
    x->more = realloc(x->more, sizeof(i_Ctl *) * (size_t)(x->nmore + 1));
    x->more[x->nmore++] = c;
    c->made = 1;
}

static GxObj *i_container(i_Ctl *c);
static void i_setpointer(AxControl *a, int32_t *pointer, int64_t vb);

/* Load cmd(at): a new element like the array's first (its lowest index), as it is now, but not Visible, a list's rows
 * those of the form's file; its handlers are the array's */
static void i_arr_load(i_Arr *arr, GxVar at)
{
    GxForm *f = arr->form;
    int64_t index = gx_v2ll(at);
    i_Ctl *of = NULL, *c;
    AxControl *a, *was;
    char name[160];
    i_Ext *x = f != NULL ? i_ext(f) : NULL;
    if (index < 0 || index > 32767)
        gx_err(341);
    if (index < arr->n && arr->items[index] != NULL)
        gx_err(360);
    for (int32_t i = 0; i < arr->n && of == NULL; ++i)
        of = arr->items[i];
    was = of != NULL ? nctl_control(&of->b.nc) : NULL;
    if (was == NULL || x == NULL)
        gx_err(91);                         /* (its form is gone) */
    snprintf(name, sizeof(name), "%s(%d)", of->def->name, (int)index);
    a = ax_copy_component(was, name);
    if (a == NULL)
        gx_err(361);
    c = i_ctl_new(f, of->def, of->index, (int32_t)index);
    gxbind_made(&c->b, of->def, a, i_ctl_fire, c);
    i_vb_ways(c);
    gxdraw_like(c->b.gfx, of->b.gfx);
    c->tag = gx_sref(of->tag);
    c->tagged = of->tagged;
    if (of->pointer != 0)
        i_setpointer(a, &c->pointer, of->pointer);
    if (c->b.kind == GXK_LISTBOX || c->b.kind == GXK_POPUP || c->b.kind == GXK_COMBO)
    {
        char *rows;
        snprintf(name, sizeof(name), "%s_%d", of->def->name, (int)of->def->index);
        rows = ax_xfm_lines(x->xfm, name, "Items");
        if (rows != NULL)
        {
            AxValue v = {AXV_STR, 0, 0, rows};
            ax_member_set(a, "Items", NULL, 0, &v);
            free(rows);
        }
    }
    if (c->b.kind == GXK_MENUITEM)
    {
        /* after the element before it, or before the one after */
        int32_t i = (int32_t)index;
        while (--i >= 0 && (i >= arr->n || arr->items[i] == NULL))
            ;
        ax_set_menu_index(a, i >= 0 ? ax_menu_index(nctl_control(&arr->items[i]->b.nc)) + 1 : ax_menu_index(was));
    }
    i_arr_put(arr, (int32_t)index, c);
    i_more(f, c);
    i_ctl_made(c);
    if (gx_data_fns != NULL)
        gx_data_fns->form(f);
    for (int32_t i = 0; i < x->nbinds; ++i)
        if (x->binds[i].control == c->index)
            gxbind_want(&c->b, x->binds[i].event);
    i_listen(&c->b);
    if (of->def->uc != NULL)
    {
        char *own;
        const char *props = i_uc_props(f, of, &own);
        i_uc_make(c, of->def->uc, props, 0);
        free(own);
    }
}

/* Unload cmd(i), Controls.Remove: it is gone at once for the program; what it holds that is the form's own goes to
 * its container, hidden */
static void i_ctl_unload(i_Ctl *c)
{
    GxForm *f = c->form;
    AxControl *a = nctl_control(&c->b.nc);
    i_Ext *x;
    int32_t i;
    if (c->gone)
        gx_err(364);
    if (a == NULL)
        gx_err(91);
    if (!c->made)
        gx_err(362);
    x = i_ext(f);
    for (i = 0; i < i_nctl(f); ++i)
    {
        i_Ctl *k = i_ctl_at(f, i);
        if (k == c || nctl_control(&k->b.nc) == NULL || i_container(k) != i_out(c))
            continue;
        if (k->made)
        {
            i_ctl_unload(k);
            i = -1;                         /* (the list is shorter) */
            continue;
        }
        ax_set_visible(nctl_control(&k->b.nc), 0);
        ax_set_parent(nctl_control(&k->b.nc), ax_parent(a));
    }
    if (c->aindex >= 0)
    {
        i_Arr *arr = *(i_Arr **)((char *)f + c->def->array);
        arr->items[c->aindex] = NULL;
        while (arr->n > 0 && arr->items[arr->n - 1] == NULL)
            arr->n--;
    }
    for (i = 0; i < x->nmore && x->more[i] != c; ++i)
        ;
    memmove(&x->more[i], &x->more[i + 1], sizeof(i_Ctl *) * (size_t)(x->nmore - i - 1));
    x->nmore--;
    c->gone = 1;
    if (gx_data_fns != NULL)
        gx_data_fns->gone((GxObj *)c);
    c->b.wants = 0;
    gxbind_stop(&c->b);
    if (c->b.kind != GXK_TIMER && c->b.kind != GXK_NONVISUAL)
        ax_set_visible(a, 0);
    ax_set_name(a, "");
    i_TRASH = realloc(i_TRASH, sizeof(i_Ctl *) * (size_t)(i_NTRASH + 1));
    i_TRASH[i_NTRASH++] = c;
    gx_osmain_round(i_round);               /* (here, not as the program starts: a gxPascal program has its own there) */
}

/* A WithEvents variable has the control: its event is wanted */
static void i_wired(GxObj *o, int32_t event)
{
    i_Ctl *c = (i_Ctl *)o;
    if (o->cls != &i_CONTROL || c->gone || nctl_control(&c->b.nc) == NULL)
        return;
    gxbind_want(&c->b, event);
    i_listen(&c->b);
}

/* (A13 V7) A user control's place is the form's it is on: what it hears there it hears no more, and its timers and menus
 * go */
static void i_uc_gone(GxForm *f)
{
    i_Ext *x = i_ext(f);
    AxControl *a = i_form(f);
    if (a != NULL)
    {
        ax_on_resize(a, NULL, NULL), ax_on_click(a, NULL, NULL), ax_on_dbl_click(a, NULL, NULL), ax_on_paint(a, NULL, NULL);
        ax_on_key_down(a, NULL, NULL), ax_on_key_up(a, NULL, NULL), ax_on_key_press(a, NULL, NULL);
        ax_on_mouse_down(a, NULL, NULL), ax_on_mouse_move(a, NULL, NULL), ax_on_mouse_over(a, NULL, NULL), ax_on_mouse_up(a, NULL, NULL);
    }
    for (int32_t i = x->nalone; i-- > 0;)
        ax_free(x->alone[i]);
    free(x->alone);
    if (x->self != NULL)
        i_uc_unself(x->self);
    gx_ofree(&x->self);
}

void gx_form_fini(GxForm *f)
{
    i_Ext *x = i_ext(f);
    AxControl *form = i_form(f);
    if (f->def == NULL || (f->def->uc && x == NULL))
        return;                             /* (a user control whose form went before it) */
    if (i_FRAME == f)
        i_FRAME = NULL;
    if (i_KID == f)
        i_KID = NULL;
    for (int32_t i = 0; i < i_NTRASH; ++i)
        if (i_TRASH[i]->form == f)
        {
            i_trash_out(i_TRASH[i], 1);     /* (AESXCL's goes with the form) */
            i_TRASH[i--] = i_TRASH[--i_NTRASH];
        }
    for (int32_t i = 0; x != NULL && i < x->nmore; ++i)
        i_trash_out(x->more[i], 1);
    for (int32_t i = 0; f->def != NULL && i < f->def->nctl; ++i)
    {
        /* (an array the program still has: empty) */
        i_Arr *a = f->def->ctl[i].index >= 0 ? *(i_Arr **)((char *)f + f->def->ctl[i].array) : NULL;
        if (a != NULL)
            a->n = 0, a->form = NULL;
    }
    for (int32_t i = 0; f->def != NULL && i < f->def->nctl; ++i)
    {
        i_Ctl *c = *(i_Ctl **)((char *)f + f->def->ctl[i].field);
        if (c != NULL)
        {
            i_uc_end(c);
            if (gx_data_fns != NULL)
                gx_data_fns->gone((GxObj *)c);
            gxbind_stop(&c->b);
            gxitems_free(&c->items);
            nctl_fini(&c->b.nc);            /* (a control's object may outlive its form) */
        }
    }
    if (f->def->uc)
        i_uc_gone(f);
    else if (form != NULL)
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
        gxdraw_destroy(&x->draw);
        gx_sfree(&x->tag);
        gx_ofree(&x->icon);
        gx_sfree(&x->caption);
        free(x->binds);
        free(x->more);
        free(x);
    }
    f->binds = NULL;
}

/* (A13 V7) The program's MDI form, NULL when it has none */
void gx_gui_mdi(GxForm *(*form)(void))
{
    i_MDI = form;
}

/* Hidden, no window to be on top: this one is active now, as its window would be */
static void i_activate(GxForm *f)
{
    GxForm *was = i_ACTIVE;
    if (i_style(f) == AX_FSMDICHILD)
        i_KID = f;
    if (was == f)
        return;
    i_ACTIVE = f;
    if (was != NULL && was->shown)
        i_form_event(was, GXF_DEACTIVATE, NULL);
    i_form_event(f, GXF_ACTIVATE, NULL);
}

/* Show; modal: vbModal (the code waits until the form goes) */
void gx_form_show(GxForm *f, int32_t modal)
{
    i_Ext *x = i_ext(f);
    int style = i_style(f);
    if (modal && style == AX_FSMDIFORM)
        gx_err(403);
    if (modal && style == AX_FSMDICHILD)
        gx_err(404);
    if (f->shown)
        return;
    if (x != NULL && x->loading)
    {
        int gone = x->unloaded;
        x->loading = 0, x->unloaded = 0;
        if (gone)
        {
            i_check_end();                  /* (the startup form: the program ends) */
            return;
        }
    }
    if (style == AX_FSMDICHILD)
    {
        /* (A13 V7) in its MDI form's window, which shows first */
        GxForm *frame = i_FRAME != NULL ? i_FRAME : i_MDI != NULL ? i_MDI() : NULL;
        if (frame == NULL)
            gx_err(366);
        if (!frame->shown)
            gx_form_show(frame, 0);
        if (f->shown)
            return;                         /* (its MDIForm_Load showed it) */
    }
    if (gx_data_fns != NULL)
        gx_data_fns->showing(f);
    f->shown = 1;
    i_SHOWN++;
    i_shown(f, 1);
    gx_oref((GxObj *)f);
    i_uc_shows(f, 1);
    if (f->def->resize != NULL)
        i_run(f, f->def->resize, NULL);
    if (i_HIDDEN)
    {
        i_activate(f);
        return;
    }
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

/* Load x, a form or a control in a variable: a form is there by then; (A13 V7) an MDI form's child shows too, but
 * for its AutoShowChildren = False */
void gx_form_load(GxObj *o)
{
    gx_ochk(o);
    if (o->cls == &i_CONTROL || o->cls == &i_ARRAY)
        gx_err(o->cls == &i_CONTROL && ((i_Ctl *)o)->aindex < 0 ? 343 : 360);
    if (!gx_typeofs(o, "Form"))
        gx_err(361);
    if (i_style((GxForm *)o) == AX_FSMDICHILD && !((GxForm *)o)->shown)
    {
        GxForm *frame = i_FRAME != NULL ? i_FRAME : i_MDI != NULL ? i_MDI() : NULL;
        if (frame == NULL)
            gx_err(366);
        if (!i_ext(frame)->noauto)
            gx_form_show((GxForm *)o, 0);
    }
}

/* Unload x */
void gx_form_unload(GxObj *o)
{
    GxForm *f = (GxForm *)gx_ochk(o);
    i_Ctl *c = i_in(o);
    if (c != NULL)
    {
        i_ctl_unload(c);
        return;
    }
    if (!gx_typeofs(o, "Form"))
        gx_err(361);
    if (f->def == NULL)
        gx_err(13);
    if (i_unload(f, 1))                 /* (vbFormCode) */
    {
        i_Ext *x = i_ext(f);
        int loading = !f->shown && x != NULL && x->loading;
        if (loading)
            x->unloaded = 1;
        i_hide(f);
        /* (A13) the program's own code (Sub Main's, no handler running): what it let go goes now, so a
         * Set x = Nothing after it has the form's Terminate there, as VB6's */
        if (!loading && !i_RUNNING && i_MODALS == 0 && i_DEPTH == 0)
            i_flush();
    }
}

/* Its Controls (A13 V3): Count, Item(i) from 0 or by name (a control array's name: the array), For Each */
typedef struct _ctls_t i_Ctls;
struct _ctls_t
{
    GxObj base;
    GxForm *form;
};

static void i_ctls_fields(GxObj *o)
{
    gx_ofree((GxObj **)&((i_Ctls *)o)->form);
}

/* VB6's names: a letter, then letters, digits and _ (40 at most) */
static int i_name_ok(const char *s)
{
    size_t n = strlen(s);
    if (n == 0 || n > 40 || !((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z')))
        return 0;
    for (size_t i = 0; i < n; ++i)
        if (!((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= '0' && s[i] <= '9') || s[i] == '_'))
            return 0;
    return 1;
}

/* The place of the control a string names, -1 none */
static int32_t i_ctl_named(GxForm *f, const char *name)
{
    for (int32_t i = 0; i < i_nctl(f); ++i)
        if (gx_ieq(name, i_ctl_at(f, i)->def->name))
            return i;
    return -1;
}

/* Controls.Add(ProgID, Name[, Container]): not Visible until the program says so */
static GxVar i_ctls_add(GxForm *f, int32_t nargs, GxVar *args)
{
    AxControl *form = i_form(f), *in = form, *a;
    const NComp *comp;
    char id[80], name[64], text[160];
    GxCtlDef *d;
    i_Ctl *c;
    const GxClass *uc;
    GxStr s = gx_v2s(args[0]);
    snprintf(id, sizeof(id), "%s", gx_cstr(s) != NULL ? gx_cstr(s) : "");
    gx_sfree(&s);
    s = gx_v2s(args[1]);
    snprintf(name, sizeof(name), "%s", gx_cstr(s) != NULL ? gx_cstr(s) : "");
    gx_sfree(&s);
    if (form == NULL)
        gx_err(91);
    uc = i_uc_named(id);
    comp = uc != NULL ? ncomp_find("usercontrol") : ncomp_vb6(id);
    if (comp == NULL)
    {
        snprintf(text, sizeof(text), "Invalid class string. Looking for object with ProgID: %s", id);
        gx_errtext(711, text);
    }
    if (strcmp(comp->nform, "data") == 0 && gx_data_fns == NULL)
        gx_errtext(711, "Controls.Add of a Data control: a form of the program has to have one");
    if (!i_name_ok(name))
        gx_err(380);
    if (i_ctl_named(f, name) >= 0)
    {
        snprintf(text, sizeof(text), "There is already a control with the name '%s'. Control names must be unique", name);
        gx_errtext(727, text);
    }
    if (nargs > 2 && args[2].vt != GXV_ERROR)
    {
        GxObj *o = args[2].vt == GXV_OBJECT ? (GxObj *)args[2].u.o : NULL;
        i_Ctl *to = i_in(o);
        if (o != (GxObj *)f && (to == NULL || to->form != f || to->gone || to->uc != NULL))
            gx_err(380);
        if (o != (GxObj *)f)
            in = nctl_control(&to->b.nc);
    }
    ax_begin_update(form);
    a = ax_create_component(comp->name, in, name);
    if (a != NULL)
    {
        ax_set_visible(a, 0);
        if (ax_kind(a) < AX_TIMER)
            ax_set_left(a, 0), ax_set_top(a, 0);
        if (ax_kind(a) == AX_TIMER)
            ax_set_interval(a, 0);
        if (ax_kind(a) == AX_SCROLLBAR)
            ax_set_max(a, 32767);           /* (VB6's) */
        if (gx_ieq(id + (strchr(id, '.') != NULL ? strchr(id, '.') - id + 1 : 0), "VScrollBar"))
            ax_set_orientation(a, 1);       /* (turned: its width and height change places) */
    }
    ax_end_update(form);
    if (a == NULL)
        gx_err(380);                        /* (one that holds no controls) */
    d = calloc(1, sizeof(GxCtlDef));
    d->name = strdup(name);
    d->kind = (int32_t)comp->kind;
    d->comp = comp->nform;
    d->enabled = 1;
    d->index = -1;
    c = i_ctl_new(f, d, -1, -1);
    c->own = d;
    gxbind_made(&c->b, d, a, i_ctl_fire, c);
    i_vb_ways(c);
    i_more(f, c);
    i_ctl_made(c);
    i_listen(&c->b);
    if (uc != NULL)
    {
        d->uc = uc;
        i_uc_make(c, uc, NULL, 1);
    }
    return gx_vfromo(i_out(c));
}

/* Controls.Remove "name", a control, or its place */
static void i_ctls_remove(GxForm *f, GxVar which)
{
    int64_t i;
    if (which.vt == GXV_OBJECT)
    {
        i_Ctl *c = i_in((GxObj *)which.u.o);
        if (c == NULL || c->form != f)
            gx_err(730);
        i_ctl_unload(c);
        return;
    }
    if (which.vt == GXV_STRING)
    {
        GxStr s = gx_v2s(which);
        i = i_ctl_named(f, gx_cstr(s) != NULL ? gx_cstr(s) : "");
        gx_sfree(&s);
        if (i < 0)
            gx_err(730);
    }
    else
        i = gx_v2ll(which);
    if (i < 0 || i >= i_nctl(f))
        gx_err(340);
    i_ctl_unload(i_ctl_at(f, (int32_t)i));
}

static int i_ctls_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxForm *f = ((i_Ctls *)o)->form;
    int32_t n = i_nctl(f);
    if (gx_ieq(name, "Add") && (kind & (GX_GET | GX_METHOD)) && (nargs == 2 || nargs == 3))
    {
        *result = i_ctls_add(f, nargs, args);
        return 1;
    }
    if (gx_ieq(name, "Remove") && (kind & GX_METHOD) && nargs == 1)
    {
        i_ctls_remove(f, args[0]);
        return 1;
    }
    if (gx_ieq(name, "Count") && (kind & GX_GET) && nargs == 0)
    {
        *result = gx_vfromi(n, GXV_LONG);
        return 1;
    }
    if (gx_ieq(name, "Item") && (kind & (GX_GET | GX_METHOD)) && nargs == 1)
    {
        int32_t i = 0, array = 0;
        if (args[0].vt == GXV_STRING)
        {
            GxStr s = gx_v2s(args[0]);
            i = i_ctl_named(f, gx_cstr(s) != NULL ? gx_cstr(s) : "");
            gx_sfree(&s);
            if (i < 0)
                gx_err(730);
            array = i_ctl_at(f, i)->aindex >= 0;
        }
        else
        {
            int64_t at = gx_v2ll(args[0]);
            if (at < 0 || at >= n)
                gx_err(340);
            i = (int32_t)at;
        }
        *result = gx_vfromo(array ? *(GxObj **)((char *)f + i_ctl_at(f, i)->def->array) : i_out(i_ctl_at(f, i)));
        return 1;
    }
    if (gx_ieq(name, "_NewEnum") && (kind & GX_GET) && nargs == 0)
    {
        GxVar *items = calloc((size_t)n + 1, sizeof(GxVar));
        for (int32_t i = 0; i < n; ++i)
            items[i] = gx_vfromo(i_out(i_ctl_at(f, i)));
        result->vt = GXV_ARRAY | GXV_VARIANT;
        result->u.a = gx_varray(n, items);
        for (int32_t i = 0; i < n; ++i)
            gx_vfree(&items[i]);
        free(items);
        return 1;
    }
    return 0;
}

static const GxClass i_CONTROLS = {"Controls", sizeof(i_Ctls), NULL, NULL, i_ctls_fields, i_ctls_invoke, NULL};

static int i_form_more(GxForm *f, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
static int i_uc_invoke(GxForm *f, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);

/* Controls, Controls(i), Controls("name"), Controls.Add, Controls.Remove; 0 another member */
static int i_form_controls(GxForm *f, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    if (gx_ieq(name, "Controls") && (kind & (GX_GET | GX_METHOD)) && nargs <= 1)
    {
        i_Ctls *c;
        if (nargs == 1)
        {
            /* Controls(i), Controls("name"): without the object, which an error (no such control) would leave behind */
            i_Ctls all;
            memset(&all, 0, sizeof(all));
            all.form = f;
            return i_ctls_invoke((GxObj *)&all, "Item", GX_GET, 1, args, result);
        }
        c = (i_Ctls *)gx_onew(&i_CONTROLS);
        c->form = (GxForm *)gx_oref((GxObj *)f);
        *result = gx_vfromo((GxObj *)c);
        gx_ofree((GxObj **)&c);
        return 1;
    }
    if ((gx_ieq(name, "_ControlsAdd") || gx_ieq(name, "_ControlsRemove")) && i_ext(f) != NULL)
    {
        /* (A13 V4) Controls.Add and Controls.Remove, the same way: the compiler's names for them */
        i_Ctls all;
        memset(&all, 0, sizeof(all));
        all.form = f;
        return i_ctls_invoke((GxObj *)&all, name + 9, GX_GET | GX_METHOD, nargs, args, result);
    }
    return 0;
}

/* A form's own members: Show [modal], Hide, Controls, Caption, Visible; (A13 V3) i_form_more's */
int gx_form_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxForm *f = (GxForm *)o;
    i_Ext *x = i_ext(f);
    if (gx_ieq(name, "_IsUserControl"))     /* (A13 V7) (TypeOf x Is Control) */
        return f->def != NULL && f->def->uc != 0;
    if (f->def != NULL && f->def->uc)
        return !gx_ieq(name, "_IsForm") && !gx_ieq(name, "_IsMDIForm") && i_uc_invoke(f, name, kind, nargs, args, result);
    if (gx_ieq(name, "_IsForm"))            /* (gxrt's TypeOf f Is Form) */
        return 1;
    if (gx_ieq(name, "_IsMDIForm"))
        return i_style(f) == AX_FSMDIFORM;
    if (gx_ieq(name, "Show") && (kind & GX_METHOD) && nargs <= 2)
    {
        gx_form_show(f, nargs > 0 && args[0].vt != GXV_ERROR ? (int32_t)gx_v2ll(args[0]) : 0);
        return 1;
    }
    if (gx_ieq(name, "Hide") && (kind & GX_METHOD) && nargs == 0)
    {
        i_hide(f);
        return 1;
    }
    if (i_form_controls(f, name, kind, nargs, args, result))
        return 1;
    if (gx_ieq(name, "Caption") && (kind & GX_GET) && nargs == 0)
    {
        *result = gx_vfroms(x->caption);
        return 1;
    }
    if (gx_ieq(name, "Caption") && (kind & GX_LET) && nargs == 1)
    {
        GxStr s = gx_v2s(args[0]);
        gx_smove(&x->caption, &s);
        ax_set_caption(i_form(f), gx_cstr(x->caption));
        return 1;
    }
    if (gx_ieq(name, "Visible") && (kind & GX_GET) && nargs == 0)
    {
        *result = gx_vfromb(GX_B(f->shown));
        return 1;
    }
    if (gx_ieq(name, "Visible") && (kind & GX_LET) && nargs == 1)
    {
        if (gx_v2b(args[0]))
            gx_form_show(f, 0);
        else
            i_hide(f);
        return 1;
    }
    if (x == NULL || i_form(f) == NULL)
        return 0;
    if (i_form_more(f, name, kind, nargs, args, result))
        return 1;
    /* (A13 V7) one of its controls, asked of a form no class is known of: ActiveForm.Text1, ActiveForm.cmd(2) */
    if ((kind & GX_GET) && nargs <= 1)
    {
        int32_t i = i_ctl_named(f, name);
        GxObj *c;
        if (i < 0 || (nargs == 1 && i_ctl_at(f, i)->aindex < 0))
            return 0;
        c = i_ctl_at(f, i)->aindex >= 0 ? *(GxObj **)((char *)f + i_ctl_at(f, i)->def->array) : i_out(i_ctl_at(f, i));
        if (nargs == 1)
            return i_arr_invoke(c, "Item", GX_GET, 1, args, result);
        *result = gx_vfromo(c);
        return 1;
    }
    return 0;
}

/* ---- controls ------------------------------------------------------------------------------------------------ */

static GxStr i_str(const char *s)
{
    return gx_snew(s, s != NULL ? (int32_t)strlen(s) : 0);
}

static void i_setstr(GxVar *result, const char *s)
{
    GxStr t = i_str(s);
    *result = gx_vfroms(t);
    gx_sfree(&t);
}

/* The event for the WithEvents variables that have the control (A13 V4): its arguments as VB6's, what a handler may
 * change (KeyAscii, KeyCode) put back */
static void i_raise(i_Ctl *c, int32_t event, int16_t *key)
{
    GxVar a[4];
    int32_t n = 0;
    memset(a, 0, sizeof(a));
    if (key != NULL)
        switch (event)
        {
        case GXE_KEYPRESS: n = 1; break;
        case GXE_KEYDOWN: case GXE_KEYUP: case GXE_VALIDATE: case GXE_ERROR: n = 2; break;
        case GXE_MOUSEDOWN: case GXE_MOUSEMOVE: case GXE_MOUSEUP: n = 4; break;
        case GXE_ITEMCLICK: case GXE_COLUMNCLICK: n = 1; break;
        default: break;
        }
    for (int32_t i = 0; i < n; ++i)
        a[i] = n == 4 && i >= 2 ? gx_vfromd(gx_evt_xy(key, i - 2), GXV_SINGLE) : gx_vfromi(key[i], GXV_INTEGER);
    if (event == GXE_ITEMCLICK || event == GXE_COLUMNCLICK)
    {
        GxObj *row = key != NULL ? gxitems_event(&c->items, &c->b, event, key[0]) : NULL;
        a[0] = gx_vfromo(row);
        gx_ofree(&row);
    }
    gx_raiseevent((GxObj *)c, event, n, a);
    if (n > 0 && (event == GXE_KEYPRESS || event == GXE_KEYDOWN || event == GXE_KEYUP))
        key[0] = (int16_t)gx_v2ll(a[0]);
    if (event == GXE_VALIDATE || event == GXE_ERROR)
        key[0] = (int16_t)gx_v2ll(a[0]), key[1] = (int16_t)gx_v2ll(a[1]);
    for (int32_t i = 0; i < n; ++i)
        gx_vfree(&a[i]);
}

/* The handlers of a control's event (KeyPress: with its key), the form's then the variables', the form kept alive
 * (Unload Me may drop the last other reference); an unloaded control is kept until the loop's next round */
static void i_fire_all(i_Ctl *c, int32_t event, int16_t *key)
{
    GxForm *f = c->form;
    i_Ext *x = i_ext(f);
    for (int32_t i = 0; i < x->nbinds; ++i)
        if (x->binds[i].control == c->index && x->binds[i].event == event)
            x->binds[i].fn(f, (GxObj *)c, c->aindex, key);
    if (c->base.sinks != NULL && !c->gone)
        i_raise(c, event, key);
}

static void i_fire_key(i_Ctl *c, int32_t event, int16_t *key)
{
    GxForm *f = c->form;
    i_Ext *x;
    int ref = 0;
    if (c->gone || nctl_control(&c->b.nc) == NULL)
        return;
    x = i_ext(f);
    if (x == NULL)
        return;
    for (int32_t i = 0; i < x->nbinds; ++i)
        ref |= x->binds[i].control == c->index && x->binds[i].event == event;
    if (!ref && c->base.sinks == NULL)
        return;
    i_KEPT(f, i_fire_all(c, event, key));
}

static void i_fire(i_Ctl *c, int32_t event)
{
    i_fire_key(c, event, NULL);
}

static int i_is(const char *name, int32_t kind, int32_t want, int32_t nargs, int32_t n, const char *a, const char *b)
{
    return (kind & want) && nargs == n && (gx_ieq(name, a) || (b != NULL && gx_ieq(name, b)));
}

/* An argument as the member's type wants it; a string's GxStr in *str, to free */
static NCVal i_val(GxVar v, const nctype_t type, GxStr *str)
{
    switch (type)
    {
    case NCT_STR:
    case NCT_TEXT:
    case NCT_FILE:
    case NCT_ENUM:
    case NCT_LIST:
        *str = gx_v2s(v);
        return ncval_str(gx_cstr(*str));
    case NCT_BOOL:
        return ncval_bool(gx_v2b(v) != 0);
    case NCT_REAL:
        return ncval_real(gx_v2d(v));
    default:
        return ncval_int(gx_v2ll(v));
    }
}

/* A value the run time gives, as VB6 has it: Min, Max and Value of a slider Double, a check box's Value Integer,
 * counts and indexes Long */
static void i_result(const NCMember *m, const NCVal *out, GxVar *result)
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
        *result = gx_vfromb(GX_B(out->i != 0));
        break;
    case NCT_REAL:
        *result = gx_vfromd(out->r, GXV_DOUBLE);
        break;
    default:
        *result = gx_vfromi((int32_t)out->i, gx_ieq(m->basic, "Value") || gx_ieq(m->basic, "Min") || gx_ieq(m->basic, "Max") || gx_ieq(m->basic, "SmallChange") || gx_ieq(m->basic, "LargeChange") ? GXV_INTEGER : GXV_LONG);
        break;
    }
}

/* (A13 V7) What a scroll bar's Min, Max, Value, SmallChange and LargeChange take, as VB6's: an Integer, Value between
 * Min and Max, the changes from 1 */
static void i_scrollbar_let(const AxControl *a, const char *name, GxVar v)
{
    int change = gx_ieq(name, "SmallChange") || gx_ieq(name, "LargeChange"), lo, hi;
    int64_t n;
    if (!change && !gx_ieq(name, "Value") && !gx_ieq(name, "Min") && !gx_ieq(name, "Max"))
        return;
    n = gx_v2ll(v);
    if (n < -32768 || n > 32767)
        gx_err(6);
    lo = ax_min(a), hi = ax_max(a);
    if ((change && n < 1) || (gx_ieq(name, "Value") && (n < (lo < hi ? lo : hi) || n > (lo < hi ? hi : lo))))
        gx_err(380);
}

/* A member of the control's component, by its VB6 name */
static int i_member(i_Ctl *c, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    const NCMember *m = ncomp_member(c->b.nc.comp, name, NCL_BASIC);
    NCVal in[8], out;
    GxStr strs[8];
    nctype_t types[8];
    uint32_t event = NC_NOEVENT, n = 0, req = 0;
    int32_t i;
    int r = NC_NONE;
    if (m == NULL || nargs > 8)
        return 0;
    memset(strs, 0, sizeof(strs));
    memset(&out, 0, sizeof(out));
    if ((kind & GX_LET) && (m->flags & NCM_SET) && nargs == 1)
    {
        AxControl *a = nctl_control(&c->b.nc);
        if (a != NULL && ax_kind(a) == AX_SCROLLBAR)
            i_scrollbar_let(a, name, args[0]);
        if (args[0].vt == GXV_DATE && m->type == NCT_STR && m->name != NULL && (strcmp(m->name, "Date") == 0 || strcmp(m->name, "Time") == 0))
        {
            /* (A13 V7) DTPicker1.Value = Date: AESXCL's dates and times are texts of one form */
            GxStr f = m->name[0] == 'D' ? gx_snew("yyyy-mm-dd", 10) : gx_snew("hh:nn:ss", 8);
            strs[0] = gx_format_v(args[0], f);
            gx_sfree(&f);
            in[0] = ncval_str(gx_cstr(strs[0]));
        }
        else
            in[0] = i_val(args[0], m->type, &strs[0]);
        r = nctl_set(&c->b.nc, m, &in[0], &event);
    }
    else if ((kind & (GX_GET | GX_METHOD)) && (m->flags & NCM_GET) && (n = ncomp_params(m, types, 8, &req)) == (uint32_t)nargs)
    {
        for (i = 0; i < nargs; ++i)
            in[i] = i_val(args[i], types[i], &strs[i]);
        r = nctl_get(&c->b.nc, m, in, (uint32_t)nargs, &out);
        if (r == NC_OK)
            i_result(m, &out, result);
    }
    else if ((kind & GX_METHOD) && (m->flags & NCM_METHOD) && (n = ncomp_params(m, types, 8, &req)) >= (uint32_t)nargs && req <= (uint32_t)nargs)
    {
        for (i = 0; i < nargs; ++i)
            in[i] = i_val(args[i], types[i], &strs[i]);
        r = nctl_call(&c->b.nc, m, in, (uint32_t)nargs, &out, &event);
        if (r == NC_OK && m->type != NCT_VOID)
            i_result(m, &out, result);
    }
    for (i = 0; i < 8; ++i)
        gx_sfree(&strs[i]);
    if (r == NC_NONE)
        return 0;
    if (r != NC_OK)
        gx_err(r);
    if (event != NC_NOEVENT)
        i_fire(c, (int32_t)event);
    return 1;
}

/* ---- (A13 V2) the members every control has: VB6's names, done by AESXCL -------------------------------------- */

#if defined(_WIN32)
extern void *aesw_window_hwnd(int wh, short *wx, short *wy);    /* (spike\aes_win.c: an AES window's HWND) */
#endif

/* AESXCL's answer to a member as VB6's error */
static void i_axerr(int r)
{
    if (r < 0)
        gx_err(r == AX_MEMBER_NONE ? 438 : r == AX_MEMBER_BADINDEX ? 381 : r == AX_MEMBER_READONLY ? 383 : r == AX_MEMBER_NOTNOW ? 5 : 380);
}

/* A place or a size in pixels: what the AES's coordinates hold */
static int i_pixels(GxVar v, int least)
{
    int64_t n = gx_v2ll(v);
    if (n < least || n > 32767)
        gx_err(380);
    return (int)n;
}

static int i_given(int32_t nargs, const GxVar *args, int32_t i)
{
    return i < nargs && args[i].vt != GXV_ERROR;
}

/* The TabIndex: its turn among its container's controls (AESXCL's TabOrder may have gaps and ties) */
static int i_before(const AxControl *p, int i, int j)
{
    int a = ax_tab_order(ax_control(p, i)), b = ax_tab_order(ax_control(p, j));
    return a != b ? a < b : i < j;
}

static int i_shown_kind(const AxControl *a)
{
    return ax_kind(a) < AX_TIMER;
}

static int i_tabindex(const AxControl *a)
{
    const AxControl *p = ax_parent(a);
    int me = 0, n = 0;
    while (ax_control(p, me) != a)
        me++;
    for (int i = 0; i < ax_count(p); ++i)
        n += i != me && i_shown_kind(ax_control(p, i)) && i_before(p, i, me);
    return n;
}

/* Set: the others move over, as VB6's do */
static void i_settabindex(AxControl *a, int at)
{
    AxControl *p = ax_parent(a);
    int n = ax_count(p), k = 0, turn = 0;
    AxControl **order = calloc((size_t)n + 1, sizeof(*order));
    for (int i = 0; i < n; ++i)
        if (ax_control(p, i) != a && i_shown_kind(ax_control(p, i)))
            order[i_tabindex(ax_control(p, i))] = ax_control(p, i), k++;
    if (at > k)
        at = k;
    for (int i = 0; i <= k; ++i)
        if (order[i] != NULL)
        {
            if (turn == at)
                turn++;
            ax_set_tab_order(order[i], turn++);
        }
    ax_set_tab_order(a, at);
    free(order);
}

/* The form's control of an AESXCL one, NULL none (the form itself, a page's inner parts) */
static i_Ctl *i_ctl_of(GxForm *f, const AxControl *a)
{
    for (int32_t i = 0; i < i_nctl(f); ++i)
    {
        i_Ctl *c = i_ctl_at(f, i);
        if (c != NULL && nctl_control(&c->b.nc) == a)
            return c;
    }
    return NULL;
}

/* Its ActiveControl; a user control when the focus is in it */
static GxObj *i_form_active(GxForm *f)
{
    i_Ctl *c = NULL;
    for (AxControl *a = ax_active_control(ax_form_of(i_form(f))); a != NULL && a != i_form(f) && c == NULL; a = ax_parent(a))
        c = i_ctl_of(f, a);
    return i_out(c);
}

/* Container: the control or the form it is in; Set to another of the same form, its place and size kept */
static GxObj *i_container(i_Ctl *c)
{
    for (AxControl *p = ax_parent(nctl_control(&c->b.nc)); p != NULL && ax_kind(p) != AX_FORM; p = ax_parent(p))
    {
        i_Ctl *in = i_ctl_of(c->form, p);
        if (in != NULL)
            return i_out(in);
    }
    return (GxObj *)c->form;
}

static void i_setcontainer(i_Ctl *c, GxObj *to)
{
    AxControl *a = nctl_control(&c->b.nc), *p = NULL;
    i_Ctl *in = i_in(to);
    if (to == (GxObj *)c->form)
        p = i_form(c->form);
    else if (in != NULL && in->uc == NULL && in->form == c->form)
        p = nctl_control(&in->b.nc);
    if (p != NULL)
        ax_set_parent(a, p);
    if (p == NULL || ax_parent(a) != p)     /* (another form's, itself, not one that holds controls) */
        gx_err(380);
}

/* MousePointer: VB6's numbers, AESXCL's Cursor; vbCustom (99) has no MouseIcon: the default */
static void i_setpointer(AxControl *a, int32_t *pointer, int64_t vb)
{
    static const signed char cr[16] = {AX_CRDEFAULT, AX_CRARROW, AX_CRCROSS, AX_CRIBEAM, AX_CRARROW, AX_CRSIZEALL, AX_CRSIZENESW,
        AX_CRSIZENS, AX_CRSIZENWSE, AX_CRSIZEWE, AX_CRUPARROW, AX_CRHOURGLASS, AX_CRNO, AX_CRAPPSTART, AX_CRHELP, AX_CRSIZEALL};
    if ((vb < 0 || vb > 15) && vb != 99)
        gx_err(380);
    *pointer = (int32_t)vb;
    ax_set_cursor(a, vb == 99 ? AX_CRDEFAULT : cr[vb]);
}

/* ToolTipText, the Font's parts and the colours: AESXCL's by name; 0 none of them */
int gxgui_look(AxControl *a, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const struct { const char *name; int32_t vt; } t[] = {
        {"ToolTipText", GXV_STRING}, {"FontName", GXV_STRING}, {"FontSize", GXV_SINGLE}, {"FontBold", GXV_BOOLEAN}, {"FontItalic", GXV_BOOLEAN},
        {"FontUnderline", GXV_BOOLEAN}, {"FontStrikethru", GXV_BOOLEAN}, {"ForeColor", GXV_LONG}, {"BackColor", GXV_LONG}};
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i)
    {
        AxValue v = {AXV_NONE, 0, 0, NULL};
        if (!gx_ieq(name, t[i].name))
            continue;
        if ((kind & GX_GET) && nargs == 0)
        {
            i_axerr(ax_member_get(a, t[i].name, NULL, 0, &v));
            if (t[i].vt == GXV_STRING)
                i_setstr(result, v.s != NULL ? v.s : "");
            else
                *result = t[i].vt == GXV_SINGLE ? gx_vfromd(v.type == AXV_REAL ? v.r : (double)v.i, GXV_SINGLE)
                        : t[i].vt == GXV_BOOLEAN ? gx_vfromb(GX_B(v.i != 0)) : gx_vfromi((int32_t)v.i, GXV_LONG);
            return 1;
        }
        if ((kind & GX_LET) && nargs == 1)
        {
            GxStr s = NULL;
            int r;
            if (t[i].vt == GXV_STRING)
                s = gx_v2s(args[0]), v.type = AXV_STR, v.s = gx_cstr(s);
            else if (t[i].vt == GXV_SINGLE)
                v.type = AXV_REAL, v.r = gx_v2d(args[0]), v.i = (long long)v.r;
            else if (t[i].vt == GXV_BOOLEAN)
                v.type = AXV_BOOL, v.i = gx_v2b(args[0]) != 0;
            else
                v.type = AXV_INT, v.i = gx_v2ll(args[0]), v.r = (double)v.i;
            r = ax_member_set(a, t[i].name, NULL, 0, &v);
            gx_sfree(&s);
            i_axerr(r);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* TypeName, TypeOf: VB6's name of its kind, else its class's without the T ("StringGrid") */
static const char *i_typename(const i_Ctl *c)
{
    static const struct { int32_t kind; const char *name; } t[] = {
        {GXK_LABEL, "Label"}, {GXK_BUTTON, "CommandButton"}, {GXK_CHECK, "CheckBox"}, {GXK_CHECK3, "CheckBox"}, {GXK_RADIO, "OptionButton"},
        {GXK_EDIT, "TextBox"}, {GXK_TEXTVIEW, "TextBox"}, {GXK_POPUP, "ComboBox"}, {GXK_COMBO, "ComboBox"}, {GXK_LISTBOX, "ListBox"},
        {GXK_PROGRESS, "ProgressBar"}, {GXK_UPDOWN, "UpDown"}, {GXK_HLINE, "Line"}, {GXK_VLINE, "Line"}, {GXK_IMAGEVIEW, "Image"},
        {GXK_PICTURE, "PictureBox"}, {GXK_SHAPE, "Shape"}, {GXK_DRIVELIST, "DriveListBox"}, {GXK_DIRLIST, "DirListBox"},
        {GXK_FILELIST, "FileListBox"}, {GXK_MENUITEM, "Menu"}, {GXK_TIMER, "Timer"}};
    AxControl *a = nctl_control(&c->b.nc);
    const char *cls;
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i)
        if (t[i].kind == c->b.kind)
            return t[i].name;
    if (a == NULL)
        return "Control";
    if (ax_kind(a) == AX_SCROLLBAR)
        return ax_orientation(a) ? "VScrollBar" : "HScrollBar";
    if (c->b.kind == GXK_SLIDER)
        return "Slider";
    if (i_isdata(c))
        return "Data";
    if (ax_kind(a) == AX_GROUPBOX)
        return "Frame";
    cls = ax_class_name(a);
    return cls != NULL && *cls != 0 ? cls + (*cls == 'T') : "Control";
}

/* hWnd: its form's window (AESXCL draws the controls): Windows's handle, elsewhere the AES's; 0 while not shown */
static int32_t i_hwnd(GxForm *f)
{
    int32_t h = ax_window(ax_form_of(i_form(f)));
#if defined(_WIN32)
    h = h > 0 ? (int32_t)(intptr_t)aesw_window_hwnd(h, NULL, NULL) : 0;
#endif
    return h;
}

/* (A13 V7) Its place and size, or a line's ends, on what has a scale of its own (a form, a user control or a picture box
 * with a ScaleMode other than pixels): in that scale, as VB6's.  A frame has none: pixels */
static int i_scaled(i_Ctl *c, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const char *const places[] = {"Left", "Top", "Width", "Height"}, *const ends[] = {"X1", "Y1", "X2", "Y2"};
    AxControl *a = nctl_control(&c->b.nc), *p;
    const char *cls = ax_class_name(a);
    const GxDraw *g;
    int line = cls != NULL && strcmp(cls, "TLine") == 0, move = gx_ieq(name, "Move"), at[4], i;
    i_Ctl *in = NULL;
    for (i = 0; i < 4 && !gx_ieq(name, places[i]) && !(line && gx_ieq(name, ends[i])); ++i)
        ;
    if ((i == 4 && !move) || !i_shown_kind(a))
        return 0;
    for (p = ax_parent(a); p != NULL && p != i_form(c->form) && in == NULL; p = ax_parent(p))
        in = i_ctl_of(c->form, p);
    g = in != NULL ? in->b.gfx : i_ext(c->form)->draw;
    if (!gxdraw_scaled(g))
        return 0;
    if (!move && gx_ieq(name, ends[i]))
    {
        AxValue v = {AXV_REAL, 0, 0, NULL};
        if ((kind & GX_GET) && nargs == 0)
        {
            i_axerr(ax_member_get(a, ends[i], NULL, 0, &v));
            *result = gx_vfromd(gxdraw_toscale(g, v.type == AXV_REAL ? v.r : (double)v.i, i % 2 == 0, 0), GXV_SINGLE);
            return 1;
        }
        if (!(kind & GX_LET) || nargs != 1)
            return 0;
        v.i = i_pixels(gx_vfromd(round(gxdraw_topx(g, gx_v2d(args[0]), i % 2 == 0, 0)), GXV_DOUBLE), -32768);
        v.r = (double)v.i;
        i_axerr(ax_member_set(a, ends[i], NULL, 0, &v));
        return 1;
    }
    at[0] = ax_left(a), at[1] = ax_top(a), at[2] = ax_width(a), at[3] = ax_height(a);
    if (!move && (kind & GX_GET) && nargs == 0)
    {
        *result = gx_vfromd(gxdraw_toscale(g, at[i], i % 2 == 0, i >= 2), GXV_SINGLE);
        return 1;
    }
    if (move ? !(kind & GX_METHOD) || nargs < 1 || nargs > 4 : !(kind & GX_LET) || nargs != 1)
        return 0;
    for (int k = 0; k < 4; ++k)
        if (move ? i_given(nargs, args, k) : k == i)
            at[k] = i_pixels(gx_vfromd(round(gxdraw_topx(g, gx_v2d(args[move ? k : 0]), k % 2 == 0, k >= 2)), GXV_DOUBLE), k < 2 ? -32768 : 0);
    ax_set_bounds(a, at[0], at[1], at[2], at[3]);
    return 1;
}

/* A member the control's own component has not: every control's (Tag and Parent a menu item's and a timer's too) */
static int i_common(i_Ctl *c, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const struct { const char *name; int (*get)(const AxControl *); void (*set)(AxControl *, int); int least; } places[] = {
        {"Left", ax_left, ax_set_left, -32768}, {"Top", ax_top, ax_set_top, -32768}, {"Width", ax_width, ax_set_width, 0}, {"Height", ax_height, ax_set_height, 0}};
    AxControl *a = nctl_control(&c->b.nc);
    if (gx_ieq(name, "Tag") && (kind & GX_LET) && nargs == 1)
    {
        GxStr s = gx_v2s(args[0]);
        gx_smove(&c->tag, &s);
        c->tagged = 1;
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Tag", NULL))
    {
        AxValue v = {AXV_NONE, 0, 0, NULL};
        char b[32] = "";
        if (c->tagged)
        {
            *result = gx_vfroms(c->tag);
            return 1;
        }
        ax_member_get(a, "Tag", NULL, 0, &v);   /* the form's file's: a text, or a number */
        if (v.s == NULL && v.i != 0)
            snprintf(b, sizeof(b), "%lld", v.i);
        i_setstr(result, v.s != NULL ? v.s : b);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Parent", NULL))
    {
        *result = gx_vfromo((GxObj *)c->form);
        return 1;
    }
    if (!i_shown_kind(a))
        return 0;
    for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); ++i)
    {
        if (!gx_ieq(name, places[i].name))
            continue;
        if ((kind & GX_GET) && nargs == 0)
            *result = gx_vfromi(places[i].get(a), GXV_LONG);
        else if ((kind & GX_LET) && nargs == 1)
            places[i].set(a, i_pixels(args[0], places[i].least));
        else
            return 0;
        return 1;
    }
    if (gx_ieq(name, "Move") && (kind & GX_METHOD) && nargs >= 1 && nargs <= 4)
    {
        int x = i_given(nargs, args, 0) ? i_pixels(args[0], -32768) : ax_left(a);
        int y = i_given(nargs, args, 1) ? i_pixels(args[1], -32768) : ax_top(a);
        int w = i_given(nargs, args, 2) ? i_pixels(args[2], 0) : ax_width(a);
        int h = i_given(nargs, args, 3) ? i_pixels(args[3], 0) : ax_height(a);
        ax_set_bounds(a, x, y, w, h);
        return 1;
    }
    if (gx_ieq(name, "ZOrder") && (kind & GX_METHOD) && nargs <= 1)
    {
        int64_t back = i_given(nargs, args, 0) ? gx_v2ll(args[0]) : 0;
        if (back != 0 && back != 1)
            gx_err(380);
        back ? ax_send_to_back(a) : ax_bring_to_front(a);
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "Refresh", NULL))
    {
        ax_repaint(a);
        return 1;
    }
    if (gx_ieq(name, "TabIndex") && (((kind & GX_GET) && nargs == 0) || ((kind & GX_LET) && nargs == 1)))
    {
        if (nargs == 0)
            *result = gx_vfromi(i_tabindex(a), GXV_INTEGER);
        else
            i_settabindex(a, i_pixels(args[0], 0));
        return 1;
    }
    if (gx_ieq(name, "TabStop") && (((kind & GX_GET) && nargs == 0) || ((kind & GX_LET) && nargs == 1)))
    {
        if (nargs == 0)
            *result = gx_vfromb(GX_B(ax_tab_stop(a)));
        else
            ax_set_tab_stop(a, gx_v2b(args[0]) != 0);
        return 1;
    }
    if (gx_ieq(name, "MousePointer") && (((kind & GX_GET) && nargs == 0) || ((kind & GX_LET) && nargs == 1)))
    {
        if (nargs == 0)
            *result = gx_vfromi(c->pointer, GXV_INTEGER);
        else
            i_setpointer(a, &c->pointer, gx_v2ll(args[0]));
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Container", NULL))
    {
        *result = gx_vfromo(i_container(c));
        return 1;
    }
    if (gx_ieq(name, "Container") && (kind & (GX_SET | GX_LET)) && nargs == 1)
    {
        i_setcontainer(c, gx_vobj(args[0]));
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "hWnd", NULL))
    {
        *result = gx_vfromi(i_hwnd(c->form), GXV_LONG);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Font", NULL))
    {
        GxObj *f = gx_font_of((GxObj *)c);
        *result = gx_vfromo(f);
        gx_ofree(&f);
        return 1;
    }
    if (gx_ieq(name, "Font") && (kind & (GX_SET | GX_LET)) && nargs == 1)
    {
        gx_font_give(gx_vobj(args[0]), (GxObj *)c);
        return 1;
    }
    return gxgui_look(a, name, kind, nargs, args, result);
}

/* (A13 V3) The form's: its place and size (the whole window's, in pixels), WindowState, KeyPreview, ActiveControl,
 * PopupMenu, SetFocus, ZOrder, its looks; what is drawn on it and its Picture (gxdraw.c) */
static int i_form_more(GxForm *f, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const char *const places[] = {"Left", "Top", "Width", "Height"};
    i_Ext *x = i_ext(f);
    AxControl *a = i_form(f);
    int get = (kind & GX_GET) && nargs == 0, let = (kind & GX_LET) && nargs == 1, at[4], change = 0;
    at[0] = ax_left(a), at[1] = ax_top(a), at[2] = ax_width(a), at[3] = ax_height(a);
    for (int i = 0; i < 4; ++i)
        if (gx_ieq(name, places[i]))
        {
            if (get)
            {
                *result = gx_vfromi(at[i], GXV_LONG);
                return 1;
            }
            if (!let)
                return 0;
            at[i] = i_pixels(args[0], i < 2 ? -32768 : 0);
            change = i < 2 ? 2 : 1;
        }
    if (gx_ieq(name, "Move") && (kind & GX_METHOD) && nargs >= 1 && nargs <= 4)
        for (int i = 0; i < 4; ++i)
            if (i_given(nargs, args, i))
            {
                at[i] = i_pixels(args[i], i < 2 ? -32768 : 0);
                change |= i < 2 ? 2 : 1;
            }
    if (change != 0)
    {
        if (change & 2)
            ax_set_form_position(a, AX_PODESIGNED);     /* (not in the screen's middle any more, when it shows) */
        ax_set_bounds(a, at[0], at[1], at[2], at[3]);
        return 1;
    }
    if (gx_ieq(name, "Name") && get)
    {
        i_setstr(result, ((GxObj *)f)->cls->name);
        return 1;
    }
    if (gx_ieq(name, "Tag") && (get || let))
    {
        if (get)
            *result = gx_vfroms(x->tag);
        else
        {
            GxStr s = gx_v2s(args[0]);
            gx_smove(&x->tag, &s);
        }
        return 1;
    }
    if (gx_ieq(name, "Enabled") && (get || let))
    {
        if (get)
            *result = gx_vfromb(GX_B(ax_enabled(a)));
        else
            ax_set_enabled(a, gx_v2b(args[0]) != 0);
        return 1;
    }
    if (gx_ieq(name, "KeyPreview") && (get || let))
    {
        if (get)
            *result = gx_vfromb(GX_B(ax_key_preview(a)));
        else
            ax_set_key_preview(a, gx_v2b(args[0]) != 0);
        return 1;
    }
    if (gx_ieq(name, "WindowState") && (get || let))
    {
        /* vbNormal, vbMinimized, vbMaximized: AESXCL's numbers */
        int64_t s = let ? gx_v2ll(args[0]) : 0;
        if (s < 0 || s > 2)
            gx_err(380);
        if (get)
            *result = gx_vfromi(ax_window_state(a), GXV_INTEGER);
        else
            ax_set_window_state(a, (int)s);
        return 1;
    }
    if (gx_ieq(name, "MousePointer") && (get || let))
    {
        if (get)
            *result = gx_vfromi(x->pointer, GXV_INTEGER);
        else
            i_setpointer(a, &x->pointer, gx_v2ll(args[0]));
        return 1;
    }
    if (gx_ieq(name, "MDIChild") && (get || let))
    {
        if (let)
            gx_err(382);
        *result = gx_vfromb(GX_B(i_style(f) == AX_FSMDICHILD));
        return 1;
    }
    /* (A13 V7) an MDI form's: ActiveForm, Arrange, AutoShowChildren */
    if (i_style(f) == AX_FSMDIFORM)
    {
        if (gx_ieq(name, "ActiveForm") && get)
        {
            *result = gx_vfromo((GxObj *)i_kid());
            return 1;
        }
        if (gx_ieq(name, "Arrange") && (kind & GX_METHOD) && nargs == 1)
        {
            /* vbCascade, vbTileHorizontal, vbTileVertical, vbArrangeIcons: AESXCL's numbers */
            int64_t how = gx_v2ll(args[0]);
            if (how < 0 || how > 3)
                gx_err(380);
            if (!i_HIDDEN)
                ax_mdi_arrange(a, (int)how);
            return 1;
        }
        if (gx_ieq(name, "AutoShowChildren") && (get || let))
        {
            if (get)
                *result = gx_vfromb(GX_B(!x->noauto));
            else
                x->noauto = !gx_v2b(args[0]);
            return 1;
        }
    }
    if (gx_ieq(name, "ActiveControl") && get)
    {
        *result = gx_vfromo(i_form_active(f));
        return 1;
    }
    if (gx_ieq(name, "hWnd") && get)
    {
        *result = gx_vfromi(i_hwnd(f), GXV_LONG);
        return 1;
    }
    if (gx_ieq(name, "Icon"))
    {
        if (get)
        {
            *result = gx_vfromo(x->icon);
            return 1;
        }
        if ((kind & (GX_SET | GX_LET)) && nargs == 1)
        {
            GxObj *o = gx_oref(gx_vobj(args[0]));
            gx_ofree(&x->icon);
            x->icon = o;
            return 1;
        }
        return 0;
    }
    if (gx_ieq(name, "Font"))
    {
        if (get)
        {
            GxObj *o = gx_font_of((GxObj *)f);
            *result = gx_vfromo(o);
            gx_ofree(&o);
            return 1;
        }
        if ((kind & (GX_SET | GX_LET)) && nargs == 1)
        {
            gx_font_give(gx_vobj(args[0]), (GxObj *)f);
            return 1;
        }
        return 0;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "Refresh", NULL))
    {
        ax_repaint(a);
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "PrintForm", NULL))
    {
        gxprint_form(a);
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "SetFocus", NULL))
    {
        if (!f->shown)
            gx_err(5);
        if (!i_HIDDEN)
            ax_bring_to_front(a);
        else if (i_style(f) == AX_FSMDICHILD)
            i_activate(f);
        return 1;
    }
    if (gx_ieq(name, "ZOrder") && (kind & GX_METHOD) && nargs <= 1)
    {
        int64_t back = i_given(nargs, args, 0) ? gx_v2ll(args[0]) : 0;
        if (back != 0 && back != 1)
            gx_err(380);
        if (!i_HIDDEN)
            back ? ax_send_to_back(a) : ax_bring_to_front(a);
        else if (!back && f->shown && i_style(f) == AX_FSMDICHILD)
            i_activate(f);
        return 1;
    }
    if (x->draw == NULL)
        x->draw = gxdraw_form(a);
    if (gx_ieq(name, "PopupMenu") && (kind & GX_METHOD) && nargs >= 1 && nargs <= 5)
    {
        /* menu[, flags[, x[, y[, boldcommand]]]]: the menu's items, where the pointer is or at x, y; what is chosen
         * has its Click before this comes back.  The flags and the bold one have no say here */
        GxObj *m = gx_ochk(gx_vobj(args[0]));
        int px = 0, py = 0;
        if (m->cls != &i_CONTROL || ((i_Ctl *)m)->b.kind != GXK_MENUITEM)
            gx_err(13);
        if (i_given(nargs, args, 2))
            px = (int)gxdraw_pixels(x->draw, gx_v2d(args[2]), 1);
        if (i_given(nargs, args, 3))
            py = (int)gxdraw_pixels(x->draw, gx_v2d(args[3]), 0);
        if (f->def->uc)                     /* (x, y: in it; AESXCL's: in the form) */
            for (; ax_parent(a) != NULL; a = ax_parent(a))
                px += ax_left(a), py += ax_top(a);
        if (!i_HIDDEN)
            ax_popup_form(nctl_control(&((i_Ctl *)m)->b.nc), a, i_given(nargs, args, 2) ? &px : NULL, i_given(nargs, args, 3) ? &py : NULL);
        return 1;
    }
    return gxdraw_invoke(x->draw, name, kind, nargs, args, result, &change) || (!gx_ieq(name, "ToolTipText") && gxgui_look(a, name, kind, nargs, args, result));
}

/* ---- (A13 V7) user controls: a .ctl's form in a control of another -------------------------------------------- */

static const GxClass **i_UCS = NULL;         /* the program's */
static int32_t i_NUCS = 0;

void gx_uc_class(const GxClass *cls)
{
    i_UCS = realloc(i_UCS, sizeof(GxClass *) * (size_t)(i_NUCS + 1));
    i_UCS[i_NUCS++] = cls;
}

/* Controls.Add's "Project1.Meter", or "Meter" */
static const GxClass *i_uc_named(const char *id)
{
    const char *dot = strrchr(id, '.');
    for (int32_t i = 0; i < i_NUCS; ++i)
        if (gx_ieq(dot != NULL ? dot + 1 : id, i_UCS[i]->name))
            return i_UCS[i];
    return NULL;
}

/* UserControl and Ambient, in its code */
typedef struct _self_t i_Self;
struct _self_t
{
    GxObj base;
    GxForm *form;       /* (no reference: they are its) NULL when it is gone */
    int ambient;
};

static int i_self_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Self *s = (i_Self *)o;
    i_Ext *x = s->form != NULL ? i_ext(s->form) : NULL;
    if (x == NULL || x->site == NULL)
        gx_err(91);
    if (!s->ambient)
    {
        if (i_is(name, kind, GX_GET, nargs, 0, "Name", NULL))
        {
            i_setstr(result, ((GxObj *)s->form)->cls->name);
            return 1;
        }
        return i_uc_invoke(s->form, name, kind, nargs, args, result);
    }
    if (!(kind & GX_GET) || nargs != 0)
        return 0;
    if (gx_ieq(name, "UserMode") || gx_ieq(name, "SupportsMnemonics"))
        *result = gx_vfromb(GX_B(1));
    else if (gx_ieq(name, "UIDead") || gx_ieq(name, "ShowGrabHandles") || gx_ieq(name, "ShowHatching") || gx_ieq(name, "DisplayAsDefault") || gx_ieq(name, "RightToLeft"))
        *result = gx_vfromb(GX_B(0));
    else if (gx_ieq(name, "DisplayName"))
        return i_ctl_invoke((GxObj *)x->site, "Name", GX_GET, 0, NULL, result);
    else if (gx_ieq(name, "ScaleUnits"))
        i_setstr(result, "Pixel");
    else if (gx_ieq(name, "LocaleID") || gx_ieq(name, "TextAlign"))
        *result = gx_vfromi(gx_ieq(name, "LocaleID") ? 1033 : 0, GXV_LONG);
    else if (gx_ieq(name, "BackColor") || gx_ieq(name, "ForeColor") || gx_ieq(name, "Font"))
        return ((GxObj *)x->site->form)->cls->invoke((GxObj *)x->site->form, name, GX_GET, 0, NULL, result);
    else
        return 0;
    return 1;
}

static const GxClass i_SELF = {"UserControl", sizeof(i_Self), NULL, NULL, NULL, i_self_invoke, NULL};
static const GxClass i_AMBIENT = {"AmbientProperties", sizeof(i_Self), NULL, NULL, NULL, i_self_invoke, NULL};

GxObj *gx_uc_self(GxForm *f)
{
    i_Ext *x = i_ext(f);
    return x != NULL ? x->self : NULL;
}

static void i_uc_unself(GxObj *self)
{
    ((i_Self *)self)->form = NULL;
}

/* A user control's object is made, its form on the control's place */
static void i_uc_made(GxForm *f, i_Ctl *site)
{
    i_Ext *x = i_ext(f);
    AxControl *k;
    x->site = site;
    x->self = gx_onew(&i_SELF);
    ((i_Self *)x->self)->form = f;
    site->uc = gx_oref((GxObj *)f);
    for (int i = 0; (k = ax_xfm_made(i)) != NULL; ++i)
        if (ax_kind(k) >= AX_TIMER)
        {
            x->alone = realloc(x->alone, sizeof(AxControl *) * (size_t)(x->nalone + 1));
            x->alone[x->nalone++] = k;
        }
}

static void i_uc_proc(GxForm *f, int32_t which, GxObj *arg)
{
    if (f->def->ucproc != NULL && (f->def->ucprocs & (1u << which)) != 0)
        i_KEPT(f, f->def->ucproc(f, which, arg));
}

/* Its own properties in its form's file, "Name=Value" lines; *own: to be freed */
static const char *i_uc_props(GxForm *f, const i_Ctl *c, char **own)
{
    char name[160];
    if (c->def->index >= 0)
        snprintf(name, sizeof(name), "%s_%d", c->def->name, (int)c->def->index);
    else
        snprintf(name, sizeof(name), "%s", c->def->name);
    *own = ax_xfm_lines(i_ext(f)->xfm, name, "Props");
    return *own;
}

/* Is there one in it that can have the focus? */
static int i_uc_takes(const AxControl *a)
{
    for (int i = 0; i < ax_count(a); ++i)
        if (ax_takes_focus(ax_control(a, i)) || i_uc_takes(ax_control(a, i)))
            return 1;
    return 0;
}

/* A user control on its form: its Initialize, then InitProperties (added: by Controls.Add) or ReadProperties, then its
 * Resize.  One with no ReadProperties has its properties set by their names */
static void i_uc_make(i_Ctl *c, const GxClass *cls, const char *props, int added)
{
    AxControl *a = nctl_control(&c->b.nc);
    GxObj *volatile made = NULL, *volatile read = NULL;
    GxObj *o, *bag;
    GxForm *f;
    i_Ext *x;
    GxFrame frame;
    if (a == NULL)
        return;
    gx_try(&frame);
    if (setjmp(frame.jb) != 0)              /* (its own code's error goes on; nothing of it stays behind) */
    {
        gx_untry(&frame);
        i_SITE = NULL;
        i_SIZED = 0;
        o = made != NULL ? made : c->uc;    /* (made: what gx_onew gives, not yet given in its Initialize) */
        bag = read;
        gx_ofree(&bag);
        gx_ofree(&o);
        gx_reraise();
    }
    frame.mode = 1;
    gxbind_want(&c->b, GXE_GOTFOCUS);
    gxbind_want(&c->b, GXE_LOSTFOCUS);
    i_listen(&c->b);
    i_SITE = c;
    i_SIZED = added;
    o = gx_onew(cls);                       /* (gx_form_init, UserControl_Initialize) */
    made = o;
    i_SIZED = 0;
    f = (GxForm *)o;
    x = i_ext(f);
    if (c->def->ucfield != 0)
        *(GxObj **)((char *)c->form + c->def->ucfield) = gx_oref(o);
    if (i_uc_takes(a))
        ax_set_tab_stop(a, 0);
    read = bag = gx_onew(&gx_propertybag_class);
    if (props != NULL)
        gx_bag_read(bag, props, (int32_t)strlen(props));
    if (added)
        i_uc_proc(f, GXU_INITPROPERTIES, NULL);
    else if ((f->def->ucprocs & (1u << GXU_READPROPERTIES)) != 0)
        i_uc_proc(f, GXU_READPROPERTIES, bag);
    else
        for (int32_t i = 0; i < gx_bag_count(bag); ++i)
        {
            GxVar v, r;
            const char *name = gx_bag_at(bag, i, &v);
            memset(&r, 0, sizeof(r));
            if (!cls->invoke(o, name, GX_LET, 1, &v, &r))
            {
                char t[200];
                snprintf(t, sizeof(t), "%s has no property %s (%s)", cls->name, name, c->def->name);
                gx_errtext(438, t);
            }
            gx_vfree(&r);
        }
    read = NULL;
    gx_ofree(&bag);
    x->loading = 0;
    x->ready = 1;
    if (f->def->resize != NULL)
        i_run(f, f->def->resize, NULL);
    if (c->form->shown || (c->form->def->uc && i_ext(c->form)->showing))
        i_uc_shows(f, 1);
    gx_untry(&frame);
    gx_ofree(&o);
}

/* A form shows or goes: its user controls' Show or Hide, theirs in them; a user control's own when f is one */
static void i_uc_shows(GxForm *f, int on)
{
    i_Ext *x = i_ext(f);
    if (x == NULL)
        return;
    if (f->def->uc)
    {
        if (x->showing == on)
            return;
        x->showing = on;
        if (on && gx_data_fns != NULL)
            gx_data_fns->showing(f);
        i_uc_proc(f, on ? GXU_SHOW : GXU_HIDE, NULL);
    }
    for (int32_t i = 0; i < i_nctl(f); ++i)
    {
        i_Ctl *c = i_ctl_at(f, i);
        if (c != NULL && c->uc != NULL)
            i_uc_shows((GxForm *)c->uc, on);
    }
}

/* The focus came into it, or left it */
static void i_uc_focus(i_Ctl *c, int on)
{
    GxForm *f = (GxForm *)c->uc;
    int own = i_form(f) != NULL && ax_tab_stop(i_form(f));      /* (nothing in it takes the focus) */
    if (c->gone)
        return;
    if (on)
        i_uc_proc(f, GXU_ENTERFOCUS, NULL);
    if (own)
        i_uc_proc(f, on ? GXU_GOTFOCUS : GXU_LOSTFOCUS, NULL);
    if (!on)
        i_uc_proc(f, GXU_EXITFOCUS, NULL);
}

/* Its control goes: the object with it, but where the program still has it */
static void i_uc_end(i_Ctl *c)
{
    GxObj *o = c->uc;
    GxForm *f = (GxForm *)o;
    if (o == NULL)
        return;
    i_uc_shows(f, 0);
    c->uc = NULL;
    if (c->def->ucfield != 0 && c->form != NULL)
        gx_ofree((GxObj **)((char *)c->form + c->def->ucfield));
    if (o->ref > 1)
        gx_form_fini(f);                    /* (its members: error 91 from now on) */
    gx_ofree(&o);
}

/* The control of what the program has of it, NULL: no control */
static i_Ctl *i_in(GxObj *o)
{
    GxVar r;
    if (o == NULL)
        return NULL;
    if (o->cls == &i_CONTROL)
        return (i_Ctl *)o;
    memset(&r, 0, sizeof(r));
    if (o->cls->invoke == NULL || !o->cls->invoke(o, "_IsUserControl", GX_GET, 0, NULL, &r))
        return NULL;
    return i_ext((GxForm *)o) != NULL ? i_ext((GxForm *)o)->site : NULL;
}

void gx_uc_raise(GxObj *o, int32_t event, int32_t nargs, GxVar *args)
{
    i_Ext *x = i_ext((GxForm *)o);
    i_Ctl *c = x != NULL && x->ready ? x->site : NULL;
    GxVar *volatile more = NULL;
    GxFrame frame;
    if (c == NULL || c->gone || i_ext(c->form) == NULL)
        return;
    gx_oref(o);
    gx_try(&frame);
    if (setjmp(frame.jb) != 0)              /* (a handler's error goes on to RaiseEvent) */
    {
        gx_untry(&frame);
        free(more);
        i_later(o);
        gx_reraise();
    }
    frame.mode = 1;
    for (int32_t i = 0; i < c->form->def->nucevt; ++i)
    {
        const GxUcEvt *e = &c->form->def->ucevt[i];
        if (e->control != c->index || e->event != event)
            continue;
        if (c->aindex < 0)
            i_KEPT(c->form, e->fn(c->form, nargs, args));
        else
        {
            GxVar *a = more = calloc((size_t)nargs + 1, sizeof(GxVar));
            a[0] = gx_vfromi(c->aindex, GXV_INTEGER);
            if (nargs > 0)
                memcpy(a + 1, args, sizeof(GxVar) * (size_t)nargs);
            i_KEPT(c->form, e->fn(c->form, nargs + 1, a));
            if (nargs > 0)
                memcpy(args, a + 1, sizeof(GxVar) * (size_t)nargs);
            more = NULL;
            free(a);
        }
        break;
    }
    if (o->sinks != NULL)
        gx_raiseevent(o, event, nargs, args);
    gx_untry(&frame);
    i_later(o);
}

/* SetFocus: the first in it that takes the focus, else it itself */
static int i_uc_setfocus(AxControl *a)
{
    int n = ax_count(a);
    if (ax_can_focus(a))
    {
        ax_set_focus(a);
        return 1;
    }
    for (int turn = 0; turn < n; ++turn)
        for (int i = 0; i < n; ++i)
            if (i_shown_kind(ax_control(a, i)) && i_tabindex(ax_control(a, i)) == turn && i_uc_setfocus(ax_control(a, i)))
                return 1;
    return 0;
}

/* What is no member of its class: what its form gives a control (VB6's Extender) and what a control has of its own to
 * its code (UserControl), under one name each: nothing is in both with another meaning */
static int i_uc_invoke(GxForm *f, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const char *const site[] = {"Name", "Index", "Left", "Top", "Width", "Height", "Move", "Visible", "Enabled", "Tag", "TabIndex", "TabStop",
        "ZOrder", "Container", "ToolTipText", "DragMode", "DataSource", "DataField", "DataChanged", "Parent", "HelpContextID", "CausesValidation", NULL};
    static const char *const none[] = {"Show", "Hide", "Caption", "WindowState", "Icon", "KeyPreview", "PrintForm", "MDIChild", NULL};
    i_Ext *x = i_ext(f);
    if (x == NULL || x->site == NULL || i_form(f) == NULL)
        gx_err(91);
    if (i_is(name, kind, GX_GET, nargs, 0, "Object", "Extender"))
    {
        *result = gx_vfromo((GxObj *)f);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Ambient", NULL))
    {
        GxObj *a = gx_onew(&i_AMBIENT);
        ((i_Self *)a)->form = f;
        ((i_Self *)a)->ambient = 1;
        *result = gx_vfromo(a);
        gx_ofree(&a);
        return 1;
    }
    if (gx_ieq(name, "PropertyChanged") && (kind & GX_METHOD) && nargs <= 1)
        return 1;                           /* (the designer's to know) */
    if (gx_ieq(name, "Size") && (kind & GX_METHOD) && nargs == 2)
    {
        AxControl *a = i_form(f);
        ax_set_bounds(a, ax_left(a), ax_top(a), i_pixels(args[0], 0), i_pixels(args[1], 0));
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "SetFocus", NULL))
    {
        if (!i_HIDDEN)
            i_uc_setfocus(i_form(f));
        return 1;
    }
    for (int i = 0; site[i] != NULL; ++i)
        if (gx_ieq(name, site[i]))
            return i_ctl_invoke((GxObj *)x->site, name, kind, nargs, args, result);
    for (int i = 0; none[i] != NULL; ++i)
        if (gx_ieq(name, none[i]))
            return 0;
    return i_form_controls(f, name, kind, nargs, args, result) || i_form_more(f, name, kind, nargs, args, result);
}

static int i_ctl_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Ctl *c = (i_Ctl *)o;
    if (i_is(name, kind, GX_GET, nargs, 0, "Name", NULL))
    {
        i_setstr(result, c->def->name);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Index", NULL))
    {
        if (c->aindex < 0)
            gx_err(343);                    /* VB6's "Object not an array" */
        *result = gx_vfromi(c->aindex, GXV_INTEGER);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "_TypeName", NULL))
    {
        i_setstr(result, i_typename(c));
        return 1;
    }
    if (c->gone)
        gx_err(364);
    if (gx_ieq(name, "_Load") && nargs == 1)
        gx_err(343);                        /* (Load cmd(1), cmd no array) */
    if (nctl_control(&c->b.nc) == NULL)
        gx_err(91);                         /* (its form is gone) */
    if (c->b.kind == GXK_MENUITEM && gx_ieq(name, "WindowList") && nargs == 0 && (kind & GX_GET))
    {
        *result = gx_vfromb(GX_B(ax_window_menu(i_form(c->form)) == nctl_control(&c->b.nc)));
        return 1;
    }
    if (gx_data_fns != NULL && gx_data_fns->invoke(o, name, kind, nargs, args, result))
        return 1;
    if (i_scaled(c, name, kind, nargs, args, result))
        return 1;
    if (c->b.kind != GXK_MENUITEM && c->b.kind != GXK_TIMER && c->b.kind != GXK_LAYOUT && c->b.kind != GXK_NONVISUAL && c->b.kind != GXK_SHAPE && c->b.kind != GXK_HLINE && c->b.kind != GXK_VLINE && !i_isdata(c) && i_is(name, kind, GX_METHOD, nargs, 0, "SetFocus", NULL))
    {
        if (!i_HIDDEN)
            ax_set_focus(nctl_control(&c->b.nc));
        return 1;
    }
    /* Enabled and Visible first: gxdraw.c's controls have them too */
    if (c->b.gfx != NULL && !gx_ieq(name, "Enabled") && !gx_ieq(name, "Visible"))
    {
        int change = 0;
        if (gxdraw_invoke(c->b.gfx, name, kind, nargs, args, result, &change))
        {
            if (change)
                i_fire(c, GXE_CHANGE);
            return 1;
        }
    }
    {
        int32_t event;
        if (gxitems_invoke(&c->items, &c->b, name, kind, nargs, args, result, &event))
        {
            if (event >= 0)
                i_fire(c, event);
            return 1;
        }
    }
    return i_member(c, name, kind, nargs, args, result) || i_common(c, name, kind, nargs, args, result);
}

float gx_evt_xy(const int16_t *args, int32_t i)
{
    float at[2];
    memcpy(at, args + 4, sizeof(at));       /* (gxdraw_mouse's) */
    return at[i];
}

GxObj *gx_ctl_eventobj(GxObj *ctl, int32_t event, int32_t at)
{
    i_Ctl *c = (i_Ctl *)ctl;
    return gxitems_event(&c->items, &c->b, event, at);
}

GxForm *gxgui_form(GxObj *ctl)
{
    return ((i_Ctl *)ctl)->form;
}

GxObj *gxgui_named(GxForm *f, const char *name)
{
    size_t n = strcspn(name, "(");
    int32_t at = name[n] == '(' ? (int32_t)atoi(name + n + 1) : -1;
    char s[64];
    if (n >= sizeof(s))
        return NULL;
    memcpy(s, name, n);
    s[n] = '\0';
    for (int32_t i = 0; i < i_nctl(f); ++i)
        if (gx_ieq(s, i_ctl_at(f, i)->def->name) && i_ctl_at(f, i)->aindex == at)
            return (GxObj *)i_ctl_at(f, i);
    return NULL;
}

void gxgui_fire(GxObj *ctl, int32_t event, int16_t *args)
{
    i_fire_key((i_Ctl *)ctl, event, args);
}

AxControl *gxgui_control(GxObj *o)
{
    i_Ctl *c = i_in(o);
    if (o == NULL)
        return NULL;
    if (c != NULL)
        return nctl_control(&c->b.nc);
    return gx_typeofs(o, "Form") ? i_form((GxForm *)o) : NULL;
}

/* ---- MsgBox, InputBox ---------------------------------------------------------------------------------------- */

static int16_t (*i_CONSOLE_MSGBOX)(GxStr prompt, int32_t buttons, GxStr title) = NULL;

static const char *i_appname(char *buf, size_t n)
{
    GxStr name = gx_app_exename();
    snprintf(buf, n, "%s", gx_cstr(name));
    gx_sfree(&name);
    return buf;
}

/* MsgBox: the system's message box with VB6's buttons, icons, default and answers (vbOK 1 ... vbNo 7) */
static int16_t i_msgbox(GxStr prompt, int32_t buttons, GxStr title)
{
    char app[256];
    const char *t = title != NULL ? gx_cstr(title) : i_appname(app, sizeof(app));
    if (i_HIDDEN)
        return i_CONSOLE_MSGBOX(prompt, buttons, title);
#if defined(_WIN32)
    {
        /* Windows' own (VB6's): its MB_ and ID_ are VB6's numbers */
        int np = MultiByteToWideChar(CP_UTF8, 0, gx_cstr(prompt), -1, NULL, 0);
        int nt = MultiByteToWideChar(CP_UTF8, 0, t, -1, NULL, 0);
        wchar_t *wp = calloc((size_t)np + 1, sizeof(wchar_t)), *wt = calloc((size_t)nt + 1, sizeof(wchar_t));
        int r;
        MultiByteToWideChar(CP_UTF8, 0, gx_cstr(prompt), -1, wp, np);
        MultiByteToWideChar(CP_UTF8, 0, t, -1, wt, nt);
        ULONG_PTR look;
        int on = aesw_look_on(&look);       /* (its buttons in the present look, whatever the program's manifest) */
        r = MessageBoxW(GetActiveWindow(), wp, wt, (UINT)buttons);
        if (on)
            aesw_look_off(look);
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
        return (int16_t)ax_message_dlg(gx_cstr(prompt), type, sets[(buttons & 7) <= 5 ? buttons & 7 : 0]);
    }
#endif
}

/* InputBox: the text, or "" when cancelled */
static GxStr i_inputbox(GxStr prompt, GxStr title, GxStr def)
{
    char app[256], value[1024];
    if (i_HIDDEN)
        return gx_sref(def);
    snprintf(value, sizeof(value), "%s", gx_cstr(def));
    if (!ax_input_query_at(title != NULL ? gx_cstr(title) : i_appname(app, sizeof(app)), gx_cstr(prompt), value, (int)sizeof(value),
                           gx_ask_x != GX_NOPOS ? gx_ask_x : AX_NOPOS, gx_ask_y != GX_NOPOS ? gx_ask_y : AX_NOPOS))
        return NULL;
    return gx_snew(value, (int32_t)strlen(value));
}

/* ---- the system's clipboard, screen and pointer for gxrt (A11: Linux's, the BSDs'; Windows's, the web's and
 * GemX's are gxrt's own) ---------------------------------------------------------------------------------------- */

#if !defined(_WIN32) && !defined(__GEMX__)
static int i_clip_has(void) { return ax_clipboard_has(AX_CFTEXT); }
#endif

#if !defined(_WIN32) && !defined(__EMSCRIPTEN__) && !defined(__GEMX__)
static void i_screen(int32_t *w, int32_t *h)        /* the AES's desktop, the whole screen */
{
    short x = 0, y = 0, sw = 0, sh = 0;
    wind_get(0, WF_CURRXYWH, &x, &y, &sw, &sh);
    *w = sw;
    *h = sh;
}

static void i_pointer(int32_t vb)                   /* GEM's mouse forms, the nearest (vbDefault: the arrow) */
{
    static const struct { int32_t vb; short form; } forms[] = {
        {2, THIN_CROSS}, {3, TEXT_CRSR}, {5, OUTLN_CROSS}, {11, BUSYBEE}, {13, BUSYBEE}, {14, POINT_HAND}, {15, OUTLN_CROSS}};
    short form = ARROW;
    for (size_t i = 0; i < sizeof(forms) / sizeof(forms[0]); ++i)
        if (forms[i].vb == vb)
            form = forms[i].form;
    graf_mouse(form, NULL);
}
#endif

/* ---- (A13 V5) DoEvents, SendKeys, AppActivate, Screen's -------------------------------------------------------- */

/* All that waits is handled; the number of forms shown */
static int16_t i_doevents(void)
{
    if (!i_FINISHED)
    {
        i_WAITING++;
        ax_process_waiting();
        i_WAITING--;
    }
    return (int16_t)i_SHOWN;
}

/* (A13 V6) The Winsocks' events: a timer looks at them, on a form that is never shown, while there are any */
static void i_sockets_tick(AxControl *sender, void *data)
{
    (void)sender;
    (void)data;
    if (i_FINISHED)
        return;
    gx_sockets_poll();
    if (!i_WAITING)
        i_flush();
}

static void i_sockets(int32_t on)
{
    static AxControl *timer = NULL;
    if (timer == NULL)
    {
        if (!on || i_FINISHED)
            return;
        timer = ax_create(AX_TIMER, ax_create(AX_FORM, NULL, "gxSockets"), "Timer1");
        if (timer == NULL)
            return;
        ax_set_interval(timer, 20);
        ax_on_timer(timer, i_sockets_tick, NULL);
    }
    ax_set_enabled(timer, on != 0);
}

/* A key of SendKeys as GEM's code (a PC keyboard's), for the program's own forms */
static void i_sendkey(int32_t vk, uint32_t ch, int32_t shift)
{
    static const struct { int32_t vk; uint16_t key; } KEYS[] = {
        {8, 0x0E08}, {9, 0x0F09}, {13, 0x1C0D}, {27, 0x011B}, {33, 0x4900}, {34, 0x5100}, {35, 0x4F00}, {36, 0x4700}, {37, 0x4B00},
        {38, 0x4800}, {39, 0x4D00}, {40, 0x5000}, {45, 0x5200}, {46, 0x537F}, {47, 0x6200}, {122, 0x5700}, {123, 0x5800}};
    /* the scan codes of A to Z and 0 to 9 */
    static const uint8_t LETTERS[] = {0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
                                      0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C};
    static const uint8_t DIGITS[] = {0x0B, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A};
    uint16_t key = 0;
    int ks = ((shift & 1) ? 2 : 0) | ((shift & 2) ? AX_SSCTRL : 0) | ((shift & 4) ? AX_SSALT : 0);
    if (vk >= 112 && vk <= 121)
        key = (uint16_t)((0x3B + vk - 112) << 8);
    for (size_t i = 0; i < sizeof(KEYS) / sizeof(KEYS[0]) && vk != 0 && key == 0; ++i)
        if (KEYS[i].vk == vk)
            key = KEYS[i].key;
    if (vk != 0)
    {
        if (key != 0)                       /* (Break, the locks, Print Screen, F13 on: no key of a form's) */
            ax_send_key(key, ks, 0);
        return;
    }
    if (ch < 0x80)
    {
        int up = ch >= 'A' && ch <= 'Z', low = ch >= 'a' && ch <= 'z';
        uint8_t scan = up ? LETTERS[ch - 'A'] : low ? LETTERS[ch - 'a'] : ch >= '0' && ch <= '9' ? DIGITS[ch - '0'] : ch == ' ' ? 0x39 : 0;
        uint32_t c = ch;
        if (up && !(shift & 6))
            ks |= 2;
        if ((shift & 1) && low)
            c = ch - 32;
        if ((shift & 2) && (up || low))
            c = ch & 0x1F;
        ax_send_key((uint16_t)(scan << 8 | c), ks, 0);
        return;
    }
    ax_send_key(0x7F, ks, ch);
}

/* AppActivate off Windows: the form with that caption, or one whose caption begins with it, to the front */
static int i_appactivate(const char *title)
{
    GxForm *hit = NULL;
    size_t n = strlen(title);
    for (int32_t i = 0; i < i_NFORMS; ++i)
    {
        const char *s = ax_caption(i_form(i_FORMS[i]));
        char head[256];
        if (gx_ieq(s, title))
        {
            hit = i_FORMS[i];
            break;
        }
        snprintf(head, sizeof(head), "%.*s", (int)n, s);
        if (hit == NULL && gx_ieq(head, title))
            hit = i_FORMS[i];
    }
    if (hit == NULL)
        return 0;
    if (!i_HIDDEN)
        ax_bring_to_front(i_form(hit));
    return 1;
}

/* Screen.ActiveForm: the one on top; hidden, or with another program's window there, the one shown last */
static GxForm *i_topform(void)
{
    if (!i_HIDDEN)
    {
        AxControl *a = ax_active_form();
        for (int32_t i = 0; a != NULL && i < i_NFORMS; ++i)
            if (i_form(i_FORMS[i]) == a)
                return i_FORMS[i];
    }
    if (i_ACTIVE != NULL)
        return i_ACTIVE;
    return i_NFORMS > 0 ? i_FORMS[i_NFORMS - 1] : NULL;
}

static GxObj *i_activeform(void)
{
    return gx_oref((GxObj *)i_topform());
}

static GxObj *i_activecontrol(void)
{
    GxForm *f = i_topform();
    return f != NULL ? gx_oref(i_form_active(f)) : NULL;
}

static int32_t i_fontcount(void) { return ax_font_count(); }

static const char *i_fontname(int32_t i) { return ax_font_family(i); }

/* ---- the program --------------------------------------------------------------------------------------------- */

int gxgui_hidden(void)
{
    return i_HIDDEN;
}

void gx_gui_init(void)
{
    const char *h = getenv("GXRT_GUI_HIDDEN");
    i_HIDDEN = h != NULL && atoi(h) >= 1;
    i_HIDDEN_MS = h != NULL && atoi(h) > 1 ? atoi(h) : 0;
    i_CONSOLE_MSGBOX = gx_msgbox_fn;
    gx_msgbox_fn = i_msgbox;
    gxprint_init();                         /* (A13 V6) the Printer */
    gx_inputbox_fn = i_inputbox;
    gx_wired_fn = i_wired;
    gx_loadpicture_fn = gxdraw_loadpicture;
    gx_savepicture_fn = gxdraw_savepicture; /* (A13 V5) */
    gx_doevents_fn = i_doevents;
    gx_sockets_fn = i_sockets;              /* (A13 V6) */
    gx_sendkey_fn = i_sendkey;
    gx_appactivate_fn = i_appactivate;
    gx_activeform_fn = i_activeform;
    gx_activecontrol_fn = i_activecontrol;
    gx_fontcount_fn = i_fontcount;
    gx_fontname_fn = i_fontname;
    gx_clip_setdata_fn = gxdraw_clip_set;   /* (A6c: pictures on the clipboard) */
    gx_clip_getdata_fn = gxdraw_clip_get;
    gx_clip_haspic_fn = gxdraw_clip_has;
    gx_tr_fn = ax_tr;                       /* (A6d: AESXCL's language packs) */
    gx_langpack_fn = ax_lang_load;
    gx_language_fn = ax_language;
    gx_setlanguage_fn = ax_set_language;
#if !defined(_WIN32) && !defined(__GEMX__)
    /* (the web's too, A11: AESXCL's clipboard, the browser's beside it, one with its pictures) */
    gx_clip_text_fn = ax_clipboard_text;
    gx_clip_settext_fn = ax_clipboard_set_text;
    gx_clip_clear_fn = ax_clipboard_clear;
    gx_clip_has_fn = i_clip_has;
#endif
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__) && !defined(__GEMX__)
    gx_screen_fn = i_screen;
    gx_pointer_fn = i_pointer;
#endif
}

/* After Sub Main: with no form shown, the program is over */
void gx_gui_running(void)
{
    i_RUNNING = 1;
    i_flush();
    if ((i_HIDDEN && i_HIDDEN_MS == 0) || i_SHOWN == 0)
        i_finish();
    else if (i_HIDDEN)
        gx_osmain_until(i_HIDDEN_MS);
}

void gx_gui_end(void)
{
    /* The forms still shown give back the reference Show took */
    i_RUNNING = 0;
    while (i_NFORMS > 0)
    {
        GxForm *f = i_FORMS[--i_NFORMS];
        f->shown = 0;
        i_SHOWN--;
        i_uc_shows(f, 0);
        i_later((GxObj *)f);
    }
    i_flush();
    free(i_LATER);
    free(i_FORMS);
    i_LATER = NULL;
    i_FORMS = NULL;
    i_round();
    free(i_TRASH);
    i_TRASH = NULL;
    i_ENDED = 1;
}
