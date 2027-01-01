/*
 * gx (AES-X A5d): gxPascal's forms on AESXCL (gxpgui.h says what each part does) -- NappBuilder's npgui.c
 * with AESXCL in NAppGUI's place: a form is its .xfm's AESXCL form, a component its control found by name
 * (gxbind.c, as gxBasic's forms have them); what the user does goes to the Pascal object through the dispatcher.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <aes.h>                            /* (wind_get, objc_offset: AESXCL's AES) */
#include <osapp/osmain.h>
#include <nprt/nprt.h>
#include "../basic/gxbind.h"
#include "gxpgui.h"

void gx_osmain_until(long long ms);

typedef struct _hook_t i_Hook;
struct _hook_t                              /* a Pascal object that hears a form's or a component's events */
{
    void *obj;
    i_Hook *next;
};

/* (A13 V7) AESXCL's controls and their Pascal objects: Parent, Controls */
typedef struct _own_t i_Own;
struct _own_t
{
    const AxControl *c;
    void *obj;
    struct _pbind_t *bind;                  /* a component's; NULL a form's */
    i_Own *next;
};

static i_Own *i_OWNS[256];
static AxControl **i_DROPS;                 /* what npg_drop left */
static int i_NDROPS, i_ROOMDROPS;
static struct _pbind_t **i_TRASH;           /* the controls freed by the program, until no event is under way */
static int i_NTRASH, i_ROOMTRASH;
static AxControl **i_GOING;                 /* the forms being destroyed: their controls go with them */
static int i_NGOING;
static AxControl *i_MOVED;                  /* the form whose controls may have moved: i_placed */

static int i_going(const AxControl *c);
static NPGDispatch i_DISPATCH;
static void (*i_DESTROY)(void);
static void (*i_BODY)(void);
static i_Hook *i_HOOKS;
static int i_HIDDEN, i_HIDDEN_MS, i_RUN, i_GUI;
static int i_MAIN;                          /* there is a main form: the program ends when it closes, not when none is shown */
static int32_t i_SHOWN;                     /* forms shown (hidden ones too) */
static void *i_TRAY[16];                    /* the tray icons there are on the screen: with one the program goes on without a form */

static int i_trays(void)
{
    int n = 0;
    for (int i = 0; i < 16; ++i)
        n += i_TRAY[i] != NULL;
    return n;
}

static void i_tray_keep(void *tray, int on)
{
    int i, at = -1;
    for (i = 0; i < 16; ++i)
        if (i_TRAY[i] == tray)
            at = i;
    if (!on && at >= 0)
        i_TRAY[at] = NULL;
    for (i = 0; on && at < 0 && i < 16; ++i)
        if (i_TRAY[i] == NULL)
            i_TRAY[i] = tray, at = i;
}

static i_Hook *i_hook(void *obj)
{
    i_Hook *h = calloc(1, sizeof(i_Hook));
    h->obj = obj, h->next = i_HOOKS;
    i_HOOKS = h;
    return h;
}

static i_Own **i_own_at(const AxControl *c)
{
    i_Own **o = &i_OWNS[((uintptr_t)c >> 4 ^ (uintptr_t)c >> 12) & 255];
    while (*o != NULL && (*o)->c != c)
        o = &(*o)->next;
    return o;
}

static void *i_obj(const AxControl *c)
{
    return c != NULL && *i_own_at(c) != NULL ? (*i_own_at(c))->obj : NULL;
}

/* c's object; NULL: none any more */
static void i_own(const AxControl *c, void *obj)
{
    i_Own **o;
    if (c == NULL)
        return;
    o = i_own_at(c);
    if (obj == NULL)
    {
        i_Own *was = *o;
        if (was != NULL)
            *o = was->next, free(was);
        return;
    }
    if (*o == NULL)
        *o = calloc(1, sizeof(i_Own)), (*o)->c = c;
    (*o)->obj = obj;
}

static int32_t i_send(i_Hook *h, int32_t event, int16_t *key)
{
    return i_DISPATCH != NULL && h != NULL && h->obj != NULL ? i_DISPATCH(h->obj, event, key) : 0;
}

/* ---- the program --------------------------------------------------------------------------------------------- */

void npg_set_dispatch(NPGDispatch fn) { i_DISPATCH = fn; }
void npg_set_destroy(void (*fn)(void)) { i_DESTROY = fn; }
int32_t npg_hidden(void) { return i_HIDDEN; }
void npg_terminate(void) { osapp_finish(); }

static int i_trays(void);
void gx_osmain_loop(void);

/* no form left on the screen, and no main form that may come back, nor a tray icon: the program ends */
static void i_none_left(void)
{
    if (i_RUN && i_SHOWN == 0 && !i_MAIN && i_trays() == 0)
        osapp_finish();
}

void npg_main_form(int32_t on)
{
    i_MAIN = on;
    if (!on)
        i_none_left();
}

/* Application.Run: the loop is in it, and it returns when the program ends */
void npg_run(void)
{
    if (i_RUN)
        return;
    i_RUN = 1;
    i_none_left();
    if (i_HIDDEN && i_HIDDEN_MS == 0)
        osapp_finish();
    else if (i_HIDDEN)
        gx_osmain_until(i_HIDDEN_MS);
    gx_osmain_loop();
}

/* threads' Synchronize and Queue: their work, run in the loop's rounds (nprt's np_sync_check) */
static void i_wake(void)
{
}

static void *i_create(void)
{
    const char *h = getenv("GXRT_GUI_HIDDEN");
    i_HIDDEN = h != NULL && atoi(h) >= 1;
    i_HIDDEN_MS = h != NULL && atoi(h) > 1 ? atoi(h) : 0;
    gx_gui_init();                          /* (MsgBox and InputBox: the system's, the console's when hidden) */
    i_GUI = 1;
    np_sync_wakehook(i_wake);
    i_BODY();
    osapp_finish();                         /* (its loop was in npg_run) */
    return &i_RUN;
}

static void i_trash_out(void);

static void i_destroy(void *app)
{
    (void)app;
    if (i_DESTROY != NULL)
        i_DESTROY();
    i_trash_out();
    while (i_HOOKS != NULL)
    {
        i_Hook *n = i_HOOKS->next;
        free(i_HOOKS);
        i_HOOKS = n;
    }
}

static void i_round(void)
{
    np_sync_check(0);
    i_trash_out();
}

void gx_osmain_round(void (*fn)(void));

int npg_main(int argc, char **argv, void (*body)(void))
{
    i_BODY = body;
    gx_osmain_round(i_round);
    return gx_osmain(argc, argv, i_create, i_destroy);
}

/* ---- (A13) the program's own events, the screen --------------------------------------------------------------- */

static i_Hook *i_APP;
static void **i_CURSORS;                    /* the shapes given to a number: kept till the program's end */
static int i_NCURSORS;

static void i_OnIdle(int *done, void *data)
{
    int16_t on = 1;
    i_send(data, NPG_E_IDLE, &on);
    *done = on != 0;
}

/* each round: what changed since the last */
static void i_watch(void *data)
{
    np_sync_check(0);                       /* (a modal form's rounds are not the program's loop's) */
    if (i_HIDDEN)
        return;
    static const AxControl *form, *control;     /* the last round's */
    static char *hint;
    const AxControl *f = ax_active_form(), *c = f != NULL ? ax_active_control(f) : NULL;
    const char *h = ax_hint_here();
    int newform = f != form, newcontrol = c != control;
    form = f, control = c;
    if (newform)
        i_send(data, NPG_E_ACTIVEFORM, NULL);
    if (newcontrol)
        i_send(data, NPG_E_ACTIVECONTROL, NULL);
    if (strcmp(h, hint != NULL ? hint : "") != 0)
    {
        free(hint);
        hint = malloc(strlen(h) + 1);
        strcpy(hint, h);
        i_send(data, NPG_E_HINT, NULL);
    }
}

void npg_app(void *obj)
{
    if (i_APP == NULL)
        i_APP = i_hook(NULL);
    i_APP->obj = obj;
    ax_on_idle(obj != NULL ? i_OnIdle : NULL, i_APP);
    ax_on_round(obj != NULL ? i_watch : NULL, i_APP);
}

int32_t npg_process(void)
{
    np_sync_check(0);
    ax_process_waiting();
    return 1;
}

/* one round of events, waiting for the first (a quarter of a second the most) */
void npg_wait(void)
{
    np_sync_check(0);
    ax_process_messages();
}

/* ---- the program's own mouse pointers: Graphics' TCursorImage, Screen.Cursors ---- */

void *npg_cursor_new(void *canvas, int32_t hotx, int32_t hoty)
{
    int w = 0, h = 0;
    const uint32_t *px = canvas != NULL ? gx_canvas_pixels(canvas, &w, &h) : NULL;
    return ax_cursor_new(px, w, h, hotx, hoty);
}

/* not one that a number has (its numbers keep it) */
void npg_cursor_free(void *shape)
{
    int i;
    for (i = 0; i < i_NCURSORS; ++i)
        if (i_CURSORS[i] == shape)
            return;
    ax_cursor_free(shape);
}

void npg_set_cursor_shape(int32_t cursor, void *shape)
{
    if (i_NCURSORS % 16 == 0)
        i_CURSORS = realloc(i_CURSORS, sizeof(void *) * (size_t)(i_NCURSORS + 16));
    i_CURSORS[i_NCURSORS++] = shape;
    ax_set_cursor_shape(cursor, shape);
}

void *npg_active_form(void) { return i_HIDDEN ? NULL : i_obj(ax_active_form()); }

GxStr npg_hint_here(void)
{
    const char *h = ax_hint_here();
    return *h != '\0' ? gx_snew(h, (int32_t)strlen(h)) : NULL;
}

int32_t npg_screen(int32_t what)
{
    short x = 0, y = 0, w = 0, h = 0;
    wind_get(0, what < 2 ? WF_CURRXYWH : WF_WORKXYWH, &x, &y, &w, &h);
    switch (what)
    {
    case 0: return x + w;
    case 1: return y + h;
    case 2: return x;
    case 3: return y;
    case 4: return w;
    default: return h;
    }
}

void npg_origin(void *ctl, int32_t *x, int32_t *y)
{
    AxControl *c = ctl, *form = c != NULL ? ax_form_of(c) : NULL;
    short wx = 0, wy = 0, w, h, ox = 0, oy = 0;
    *x = *y = 0;
    if (form == NULL)
        return;
    if (ax_window(form) > 0)
        wind_get(ax_window(form), WF_WORKXYWH, &wx, &wy, &w, &h);
    if (c != form && ax_window(form) > 0 && ax_tree(form) != NULL && ax_object(c) >= 0)
    {
        short rx, ry;                       /* (the tree's root: the window's corner) */
        objc_offset(ax_tree(form), ax_object(c), &ox, &oy);
        objc_offset(ax_tree(form), 0, &rx, &ry);
        *x = wx + ox - rx, *y = wy + oy - ry;
        return;
    }
    *x = wx, *y = wy;
    for (; c != form; c = ax_parent(c))
        *x += ax_left(c), *y += ax_top(c);
}

void npg_mouse_at(int32_t *x, int32_t *y)
{
    short mx = 0, my = 0, b, k;
    graf_mkstate(&mx, &my, &b, &k);
    *x = mx, *y = my;
}

/* ---- forms --------------------------------------------------------------------------------------------------- */

/* its window's close box: the Pascal side closes it (or not) */
static void i_OnCloseQuery(AxControl *sender, int *can_close, void *data)
{
    (void)sender;
    *can_close = 0;
    i_send(data, NPG_E_CLOSE, NULL);
}

static void i_OnLanguageChange(AxControl *sender, void *data)
{
    (void)sender;
    i_send(data, NPG_E_LANGUAGE, NULL);
}

static void i_OnResize(AxControl *sender, void *data)
{
    (void)sender;
    i_send(data, NPG_E_RESIZE, NULL);
}

static int32_t i_shift(unsigned ks);

static void i_OnActivate(AxControl *s, void *data) { (void)s; i_send(data, NPG_E_ACTIVATE, NULL); }
static void i_OnDeactivate(AxControl *s, void *data) { (void)s; i_send(data, NPG_E_DEACTIVATE, NULL); }

static void i_alike(AxControl *c, i_Hook *hook);
static int i_OnShortCut(AxControl *s, uint16_t key, unsigned ks, void *data);

static void i_OnFormWheel(AxControl *s, unsigned ks, int lines, int x, int y, int *handled, void *data)
{
    int32_t q[5] = {lines, x, y, i_shift(ks), 0};
    (void)s;
    if (!(ks & AX_SSHWHEEL))
        i_send(data, NPG_E_WHEEL, (int16_t *)q);
    *handled = q[4] != 0;
}

void *npg_window(void *obj, void *layout, GxStr title, void *menubar)
{
    AxControl *form = layout;
    (void)menubar;
    if (form == NULL)
        return NULL;
    if (gx_cstr(title) != NULL && *gx_cstr(title))
        ax_set_caption(form, gx_cstr(title));
    ax_on_close_query(form, i_OnCloseQuery, i_hook(obj));
    ax_on_language_change(form, i_OnLanguageChange, i_hook(obj));
    ax_on_resize(form, i_OnResize, i_hook(obj));
    ax_on_activate(form, i_OnActivate, i_hook(obj));
    ax_on_deactivate(form, i_OnDeactivate, i_hook(obj));
    ax_on_mouse_wheel(form, i_OnFormWheel, i_hook(obj));
    ax_on_short_cut(form, i_OnShortCut, i_hook(obj));
    i_alike(form, i_hook(obj));
    i_own(form, obj);
    return form;
}

/* ---- languages (A6d): the LangPacks unit's ------------------------------------------------------------------- */

static GxStr i_str(const char *s)
{
    return gx_snew(s, (int32_t)strlen(s));
}

int32_t npl_load(GxStr dir) { return ax_lang_load(gx_cstr(dir) != NULL ? gx_cstr(dir) : ""); }
GxStr npl_tr(GxStr id) { return i_str(ax_tr(gx_cstr(id) != NULL ? gx_cstr(id) : "")); }
GxStr npl_language(void) { return i_str(ax_language()); }
GxStr npl_system_language(void) { return i_str(ax_system_language()); }
void npl_set_language(GxStr lang) { ax_set_language(gx_cstr(lang)); }
void npl_add(GxStr id, GxStr english) { ax_lang_add(gx_cstr(id), gx_cstr(english)); }

/* a form's without a .xfm: 300 x 200 */
void *npg_layout_empty(void)
{
    AxControl *form = ax_create(AX_FORM, NULL, "Form");
    if (form != NULL)
        ax_set_client_size(form, 300, 200);
    return form;
}

void npg_window_title(void *window, GxStr title)
{
    if (window != NULL)
        ax_set_caption(window, gx_cstr(title) != NULL ? gx_cstr(title) : "");
}

/* ---- an MDI form's children (A13 V7): those shown, in the order they were, windows or none ---------------------- */

static AxControl **i_KIDS;
static int i_NKIDS;

static void i_kid(AxControl *form, int shown)
{
    int i;
    for (i = 0; i < i_NKIDS && i_KIDS[i] != form; i++)
        ;
    if (i < i_NKIDS)
        memmove(&i_KIDS[i], &i_KIDS[i + 1], sizeof(AxControl *) * (size_t)(--i_NKIDS - i));
    if (!shown || ax_form_style(form) != AX_FSMDICHILD)
        return;
    i_KIDS = realloc(i_KIDS, sizeof(AxControl *) * (size_t)(i_NKIDS + 1));
    i_KIDS[i_NKIDS++] = form;
}

/* the unit's MDI_ numbers */
int32_t npg_mdi(void *window, int32_t op, int32_t arg)
{
    int frame = window != NULL && ax_form_style(window) == AX_FSMDIFORM;
    if (window == NULL)
        return 0;
    switch (op)
    {
    case 0: return ax_form_style(window);
    case 1: ax_set_form_style(window, arg); break;
    case 2: return frame ? i_NKIDS : 0;
    case 3:
        if (frame && !i_HIDDEN)
            ax_mdi_arrange(window, arg);
        break;
    case 4:
        if (frame && !i_HIDDEN)
            ax_mdi_next(window, arg != 0);
        break;
    case 5: return ax_window_state(window);
    case 6: ax_set_window_state(window, arg); break;
    default: break;
    }
    return 0;
}

/* child index's object, -1 the active one's (hidden: the last one shown) */
void *npg_mdi_form(void *window, int32_t index)
{
    if (window == NULL || ax_form_style(window) != AX_FSMDIFORM || index >= i_NKIDS)
        return NULL;
    if (index < 0)
        return i_HIDDEN ? (i_NKIDS > 0 ? i_obj(i_KIDS[i_NKIDS - 1]) : NULL) : i_obj(ax_mdi_active(window));
    return i_obj(i_KIDS[index]);
}

void *npg_mdi_menu(void *window) { return window != NULL ? i_obj(ax_window_menu(window)) : NULL; }

void npg_window_show(void *window)
{
    i_SHOWN++;
    if (window != NULL)
        i_kid(window, 1);
    if (!i_HIDDEN && window != NULL)
        ax_show(window);
}

void npg_window_hide(void *window)
{
    if (window != NULL)
        i_kid(window, 0);
    if (i_SHOWN > 0)
        i_SHOWN--;
    if (!i_HIDDEN && window != NULL)
        ax_hide(window);
    i_none_left();
}

/* shown, waiting until npg_window_stop_modal: its code (hidden: 0 at once) */
int32_t npg_window_modal(void *window)
{
    if (i_HIDDEN || window == NULL)
        return 0;
    int r = ax_show_modal(window);
    return r == AX_MRNONE ? 2 : r;
}

void npg_window_stop_modal(void *window, int32_t code)
{
    if (!i_HIDDEN && window != NULL)
        ax_set_modal_result(window, code != 0 ? code : AX_MRCANCEL);
}

void npg_window_destroy(void *window)
{
    if (window != NULL)
    {
        ax_on_close_query(window, NULL, NULL);
        i_kid(window, 0);
        i_own(window, NULL);
        if (i_MOVED == window)
            i_MOVED = NULL;
        for (int i = 0; i < i_NGOING; i++)
            if (i_GOING[i] == window)
                i_GOING[i--] = i_GOING[--i_NGOING];
        ax_free(window);
    }
}

void npg_free(void *p)
{
    free(p);
}

void npg_forget(void *obj)
{
    for (i_Hook *h = i_HOOKS; h != NULL; h = h->next)
        if (h->obj == obj)
            h->obj = NULL;
}

/* ---- components ---------------------------------------------------------------------------------------------- */

typedef struct
{
    int32_t button, shift, x, y, held;      /* a view's mouse as its last event left it (TShiftState's bits) */
    long long down_time;
    int32_t down_x, down_y;
    int over;                               /* it is over the control, no button held */
} i_Mouse;

typedef struct _pbind_t i_PBind;
struct _pbind_t
{
    GxBind b;
    i_Hook *hook;
    void *canvas;                           /* its Graphics canvas, NULL none */
    int painting;                           /* its paint runs: the canvas draws on the paint's picture */
    i_Mouse mouse;
};

static void i_fire(void *data, int32_t event, int16_t *key)
{
    i_PBind *p = data;
    i_send(p->hook, event, key);
}

long long ax_now_ms(void);
int ax_alive(const AxControl *c);

/* GEM's keyboard state as TShiftState's: 1 Shift, 2 Alt, 4 Ctrl */
static int32_t i_shift(unsigned ks)
{
    return ((ks & 3) ? 1 : 0) | ((ks & 8) ? 2 : 0) | ((ks & 4) ? 4 : 0);
}

static void i_mouse(i_Mouse *m, int down, int up, int button, unsigned ks, int x, int y, int *dbl)
{
    int32_t bit = button == AX_MBRIGHT ? 16 : button == AX_MBMIDDLE ? 32 : 8;
    *dbl = 0;
    if (down)
    {
        long long now = ax_now_ms();
        *dbl = m->down_time != 0 && now - m->down_time <= 500 && abs(x - m->down_x) <= 4 && abs(y - m->down_y) <= 4;
        m->down_time = *dbl ? 0 : now, m->down_x = x, m->down_y = y;
        m->held |= bit;
    }
    else if (up)
        m->held &= ~bit;
    m->button = bit == 16 ? 1 : bit == 32 ? 2 : 0;
    m->x = x, m->y = y;
    m->shift = i_shift(ks) | m->held | (*dbl ? 64 : 0);
}

static void i_OnDown(AxControl *s, int b, unsigned ks, int x, int y, void *data)
{
    i_PBind *p = data;
    int dbl;
    (void)s;
    i_mouse(&p->mouse, 1, 0, b, ks, x, y, &dbl);
    if (dbl && (p->b.kind == NPG_K_VIEW || p->b.kind == NPG_K_PICTURE || p->b.kind == NPG_K_SHAPE))
        i_fire(p, NC_EV_DBLCLICK, NULL);    /* (Delphi's order: the double click, then the down; the others': AESXCL's) */
    i_fire(p, NC_EV_MOUSEDOWN, NULL);
}

static void i_OnMove(AxControl *s, int b, unsigned ks, int x, int y, void *data)
{
    i_PBind *p = data;
    int dbl;
    (void)s;
    i_mouse(&p->mouse, 0, 0, b, ks, x, y, &dbl);
    i_fire(p, NC_EV_MOUSEMOVE, NULL);
}

/* with no button held: Delphi's OnMouseEnter, OnMouseMove, OnMouseLeave */
static void i_OnOver(AxControl *s, int b, unsigned ks, int x, int y, void *data)
{
    i_PBind *p = data;
    int dbl;
    if (x == -1 && y == -1)
    {
        p->mouse.over = 0;
        i_fire(p, NPG_E_MOUSELEAVE, NULL);
        return;
    }
    if (!p->mouse.over)
    {
        i_Hook *h = p->hook;
        p->mouse.over = 1;
        i_fire(p, NPG_E_MOUSEENTER, NULL);
        if (!ax_alive(s) || h->obj == NULL)
            return;
    }
    i_mouse(&p->mouse, 0, 0, b, ks, x, y, &dbl);
    p->mouse.button = 0;
    i_fire(p, NC_EV_MOUSEMOVE, NULL);
}

static void i_OnWheel(AxControl *s, unsigned ks, int lines, int x, int y, int *handled, void *data)
{
    int32_t q[5] = {lines, x, y, i_shift(ks), 0};
    (void)s;
    *handled = 0;
    if (ks & AX_SSHWHEEL)
        return;
    i_fire(data, NPG_E_WHEEL, (int16_t *)q);
    *handled = q[4] != 0;
}

/* what a control and a form have alike: HOOK the object's */
typedef struct
{
    int32_t what, x, y, answer;
    void *target;                           /* the object under it; NULL none */
} NpgDrag;

static int i_constrain(i_Hook *hook, int *w, int *h, int *limits)
{
    int32_t q[7] = {*w, *h, limits[0], limits[1], limits[2], limits[3], 1};
    i_send(hook, NPG_E_CONSTRAIN, (int16_t *)q);
    *w = q[0], *h = q[1];
    for (int i = 0; i < 4; i++)
        limits[i] = q[2 + i];
    return q[6] != 0;
}

static int i_OnConstrain(AxControl *s, int *w, int *h, int limits[4], void *data) { (void)s; return i_constrain(data, w, h, limits); }

static int i_OnContext(AxControl *s, int x, int y, void *data)
{
    int32_t q[3] = {x, y, 0};
    (void)s;
    i_send(data, NPG_E_CONTEXT, (int16_t *)q);
    return q[2] != 0;
}

static int i_OnShortCut(AxControl *s, uint16_t key, unsigned ks, void *data)
{
    int32_t q[3] = {gxbind_vk(key), (ks & AX_SSALT) != 0, 0};
    (void)s;
    if (q[0] != 0)
        i_send(data, NPG_E_SHORTCUT, (int16_t *)q);
    return q[2] != 0;
}

static int i_OnDrag(AxControl *s, int what, AxControl *target, int x, int y, void *data)
{
    NpgDrag q = {what, x, y, 0, NULL};
    (void)s;
    while (target != NULL && i_obj(target) == NULL)     /* (a part of a control's: the control) */
    {
        q.x += ax_left(target), q.y += ax_top(target);
        target = ax_parent(target);
    }
    q.target = i_obj(target);
    if (target == NULL && what != AX_DRAGSTART && what != AX_DRAGEND)
        return 0;
    i_send(data, NPG_E_DRAG, (int16_t *)&q);
    return q.answer != 0;
}

static void i_alike(AxControl *c, i_Hook *hook)
{
    ax_on_constrain(c, i_OnConstrain, hook);
    ax_on_context_popup(c, i_OnContext, hook);
    ax_on_drag(c, i_OnDrag, hook);
}

static void i_OnScroll(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_SCROLL, NULL); }
static void i_OnMoved(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_MOVED, NULL); }
static void i_OnSheetShow(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_SHOW, NULL); }
static void i_OnSheetHide(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_HIDE, NULL); }

static int i_OnCanResize(AxControl *s, int *size, void *data)
{
    int32_t q[2] = {*size, 1};
    (void)s;
    i_fire(data, NPG_E_CANRESIZE, (int16_t *)q);
    *size = q[0];
    return q[1] != 0;
}

static int i_OnChanging(AxControl *s, void *data)
{
    int32_t q[2] = {0, 1};
    (void)s;
    i_fire(data, NPG_E_CHANGING, (int16_t *)q);
    return q[1] != 0;
}

static void i_OnUp(AxControl *s, int b, unsigned ks, int x, int y, void *data)
{
    i_PBind *p = data;
    int dbl;
    (void)s;
    i_mouse(&p->mouse, 0, 1, b, ks, x, y, &dbl);
    i_fire(p, NC_EV_MOUSEUP, NULL);
}

static void i_keyed(i_PBind *p, int32_t event, uint16_t *key, unsigned ks)
{
    int16_t vk = (int16_t)gxbind_vk(*key);
    p->mouse.shift = i_shift(ks) | p->mouse.held;
    if (vk == 0)
        return;
    i_fire(p, event, &vk);
    if (vk == 0)
        *key = 0;                           /* (the handler took it: the control never has it) */
}

static void i_OnKeyDown(AxControl *s, uint16_t *key, unsigned ks, void *data) { (void)s; i_keyed(data, NPG_E_KEYDOWN, key, ks); }
static void i_OnKeyUp(AxControl *s, uint16_t *key, unsigned ks, void *data) { (void)s; i_keyed(data, NPG_E_KEYUP, key, ks); }

static void i_OnSelect(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_SELECT, NULL); }
static void i_OnChecked(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_CHECKED, NULL); }
static void i_OnColumn(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_COLUMN, NULL); }
static void i_OnColumnSized(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_COLUMNSIZED, NULL); }
static void i_OnExpanded(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_EXPANDED, NULL); }
static void i_OnCollapsed(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_COLLAPSED, NULL); }

static int i_OnNodeQuery(AxControl *s, AxNode n, int what, void *data)
{
    int32_t q[3] = {n, what, 1};
    (void)s;
    i_fire(data, NPG_E_NODEQUERY, (int16_t *)q);
    return q[2] != 0;
}

static int i_OnGridQuery(AxControl *s, int what, int col, int row, void *data)
{
    int32_t q[4] = {what, col, row, 1};
    (void)s;
    i_fire(data, NPG_E_GRIDQUERY, (int16_t *)q);
    return q[3];
}

static void i_OnDrawCell(AxControl *s, int col, int row, int x1, int y1, int x2, int y2, int state, void *data)
{
    (void)s, (void)col, (void)row, (void)x1, (void)y1, (void)x2, (void)y2, (void)state;
    i_fire(data, NC_EV_DRAWCELL, NULL);     /* (the cell: npg_canvas_begin) */
}

int32_t npg_prop_set(void *ctl, GxStr name, GxStr value)
{
    AxValue v = {AXV_STR, 0, 0, gx_cstr(value) != NULL ? gx_cstr(value) : ""};
    return ctl != NULL && ax_member_set(ctl, gx_cstr(name), NULL, 0, &v) >= 0;
}

GxStr npg_prop(void *ctl, GxStr name)
{
    AxValue v = {0};
    if (ctl == NULL || ax_member_get(ctl, gx_cstr(name), NULL, 0, &v) < 0 || v.type != AXV_STR)
        return npg_cstr("");
    return npg_cstr(v.s != NULL ? v.s : "");
}

/* a string grid's cells: the program draws in them too, after the grid */
void npg_grid_draws(void *bind, int32_t on)
{
    i_PBind *p = bind;
    AxControl *c = p != NULL ? nctl_control(&p->b.nc) : NULL;
    if (c != NULL && ax_kind(c) == AX_STRINGGRID)
        ax_on_draw_cell(c, on ? i_OnDrawCell : NULL, p);
}

static void i_OnChosen(AxControl *s, void *data) { (void)s; i_fire(data, NC_EV_CLICK, NULL); }
static void i_OnDropDown(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_DROPDOWN, NULL); }
static void i_OnCloseUp(AxControl *s, void *data) { (void)s; i_fire(data, NPG_E_CLOSEUP, NULL); }

static void i_OnDrawItem(AxControl *s, int index, int x1, int y1, int x2, int y2, int state, void *data)
{
    (void)s, (void)index, (void)x1, (void)y1, (void)x2, (void)y2, (void)state;
    i_fire(data, NPG_E_DRAWITEM, NULL);
}

static void i_OnDrawPanel(AxControl *s, int panel, int x1, int y1, int x2, int y2, void *data)
{
    (void)s, (void)panel, (void)x1, (void)y1, (void)x2, (void)y2;
    i_fire(data, NPG_E_DRAWITEM, NULL);
}

static const char *i_FIND = "";

static int i_OnItemsQuery(AxControl *s, int what, int first, int last, const char *text, void *data)
{
    int32_t q[4] = {what, first, last, -1};
    const char *was = i_FIND;
    (void)s;
    i_FIND = text != NULL ? text : "";
    i_fire(data, NPG_E_ITEMSQUERY, (int16_t *)q);
    i_FIND = was;
    return q[3];
}

/* what an OwnerData list is to find, while it asks */
GxStr npg_find_text(void) { return npg_cstr(i_FIND); }

static int i_OnItemEdit(AxControl *s, int item, int what, const char *text, void *data)
{
    int32_t q[3] = {item, what, 1};
    const char *was = i_FIND;
    (void)s;
    i_FIND = text != NULL ? text : "";
    i_fire(data, NPG_E_ITEMEDIT, (int16_t *)q);
    i_FIND = was;
    return q[2] != 0;
}

static uint32_t i_swapped(int32_t c) { return c == -1 ? AX_CLNONE : ((uint32_t)c & 255) << 16 | ((uint32_t)c & 0xFF00) | ((uint32_t)c >> 16 & 255); }

static int i_OnItemDraw(AxControl *s, int item, int sub, int x1, int y1, int x2, int y2, int state, AxItemLook *look, void *data)
{
    int32_t q[7] = {item, sub, state, 1, -1, -1, -1};
    (void)s, (void)x1, (void)y1, (void)x2, (void)y2;
    i_fire(data, NPG_E_ITEMDRAW, (int16_t *)q);
    look->ink = i_swapped(q[4]), look->ground = i_swapped(q[5]), look->style = q[6];
    return q[3] != 0;
}

void npg_view_draws(void *bind, int32_t what)
{
    i_PBind *p = bind;
    AxControl *c = p != NULL ? nctl_control(&p->b.nc) : NULL;
    if (c != NULL)
        ax_on_item_draw(c, what, what ? i_OnItemDraw : NULL, p);
}

static int i_OnMeasureItem(AxControl *s, int index, int height, void *data)
{
    int32_t q[2] = {index, height};
    (void)s;
    i_fire(data, NPG_E_MEASUREITEM, (int16_t *)q);
    return q[1];
}

static int i_islist(const AxControl *c)
{
    AxKind k = ax_kind(c);
    return k == AX_LISTBOX || k == AX_CHECKLISTBOX || k == AX_COMBOBOX;
}

void npg_draws_items(void *bind, int32_t on, int32_t measures)
{
    i_PBind *p = bind;
    AxControl *c = p != NULL ? nctl_control(&p->b.nc) : NULL;
    if (c == NULL || !i_islist(c))
        return;
    ax_on_draw_item(c, on ? i_OnDrawItem : NULL, p);
    ax_on_measure_item(c, measures ? i_OnMeasureItem : NULL, p);
}

static int i_isgrid(const AxControl *c)
{
    return ax_kind(c) == AX_DRAWGRID || ax_kind(c) == AX_STRINGGRID;
}

static void i_OnPopup(AxControl *sender, void *data)
{
    (void)sender;
    i_fire(data, NPG_E_POPUP, NULL);
}

static void i_listen(i_PBind *p)
{
    static const int32_t all[] = {NC_EV_CLICK, NC_EV_CHANGE, NC_EV_DBLCLICK, NC_EV_GOTFOCUS, NC_EV_LOSTFOCUS, NC_EV_KEYPRESS};
    AxControl *c = nctl_control(&p->b.nc);
    int seen = c != NULL && ax_kind(c) < AX_TIMER;
    gxbind_want_all(&p->b);
    for (size_t i = 0; seen && i < sizeof(all) / sizeof(all[0]); i++)   /* (A13 V7) Delphi's of every control */
        gxbind_want(&p->b, all[i]);
    gxbind_listen(&p->b);
    if (seen)
    {
        ax_on_mouse_down(c, i_OnDown, p);
        ax_on_mouse_move(c, i_OnMove, p);
        ax_on_mouse_up(c, i_OnUp, p);
        ax_on_key_down(c, i_OnKeyDown, p);
        ax_on_key_up(c, i_OnKeyUp, p);
        ax_on_resize(c, i_OnResize, p->hook);
        ax_on_mouse_over(c, i_OnOver, p);
        ax_on_mouse_wheel(c, i_OnWheel, p);
        i_alike(c, p->hook);
    }
    if (seen && ax_kind(c) == AX_SCROLLBAR)
        ax_on_scroll(c, i_OnScroll, p);
    if (seen && ax_kind(c) == AX_SPLITTER)
        ax_on_moved(c, i_OnMoved, p), ax_on_can_resize(c, i_OnCanResize, p);
    if (seen && (ax_kind(c) == AX_PAGECONTROL || ax_kind(c) == AX_TABCONTROL || ax_kind(c) == AX_UPDOWN))
        ax_on_changing(c, i_OnChanging, p);
    if (seen && ax_kind(c) == AX_TABSHEET)
        ax_on_show(c, i_OnSheetShow, p), ax_on_hide(c, i_OnSheetHide, p);
    if (c != NULL && ax_kind(c) == AX_POPUPMENU)
        ax_on_popup(c, i_OnPopup, p);
    if (seen && ax_kind(c) == AX_LISTVIEW)
    {
        ax_on_select(c, i_OnSelect, p);
        ax_on_click_check(c, i_OnChecked, p);
        ax_on_column_click(c, i_OnColumn, p);
        ax_on_section_resize(c, i_OnColumnSized, p);
        ax_on_items_query(c, i_OnItemsQuery, p);
        ax_on_item_edit(c, i_OnItemEdit, p);
    }
    if (seen && ax_kind(c) == AX_HEADERCONTROL)
        ax_on_column_click(c, i_OnColumn, p), ax_on_section_resize(c, i_OnColumnSized, p);
    if (seen && ax_kind(c) == AX_STATUSBAR)
        ax_on_draw_panel(c, i_OnDrawPanel, p);
    if (seen && ax_kind(c) == AX_COMBOBOX)
    {
        ax_on_select(c, i_OnChosen, p);     /* (an item chosen: OnClick, OnSelect) */
        ax_on_drop_down(c, i_OnDropDown, p);
        ax_on_close_up(c, i_OnCloseUp, p);
    }
    if (seen && ax_kind(c) == AX_CHECKLISTBOX)
        ax_on_click_check(c, i_OnChecked, p);
    if (seen && i_isgrid(c))
    {
        ax_on_grid_query(c, i_OnGridQuery, p);
        ax_on_select(c, i_OnSelect, p);
        ax_on_section_resize(c, i_OnColumnSized, p);
    }
    if (seen && ax_kind(c) == AX_TREEVIEW)
    {
        ax_on_expanded(c, i_OnExpanded, p);
        ax_on_collapsed(c, i_OnCollapsed, p);
        ax_on_node_query(c, i_OnNodeQuery, p);
        ax_on_item_edit(c, i_OnItemEdit, p);
    }
    if (c != NULL)
        i_own(c, p->hook->obj), (*i_own_at(c))->bind = p;
}

/* a frame's controls, as its text made them: found by name in it only, two of its kind may be on a form */
typedef struct
{
    int32_t n, w, h;
    AxControl *c[1];
} i_Made;

void *npg_frame(void **nf, const char *text)
{
    AxControl *c = *nf;
    i_Made *m;
    int n = 0, w = 0, h = 0;
    if (c == NULL || !ax_xfm_into(c, text, &w, &h))
    {
        gx_errtext(5, ax_xfm_error()[0] != '\0' ? ax_xfm_error() : "the frame could not be made");
        return NULL;
    }
    while (ax_xfm_made(n) != NULL)
        n++;
    m = malloc(sizeof(i_Made) + sizeof(AxControl *) * (size_t)n);
    m->n = n, m->w = w, m->h = h;
    for (int i = 0; i < n; i++)
        m->c[i] = ax_xfm_made(i);
    if (getenv("GX_DEBUG") && ax_xfm_skipped()[0] != '\0')
        fprintf(stderr, "gx: a frame's .xfm: not set: %s\n", ax_xfm_skipped());
    *nf = m;
    return c;
}

void npg_frame_size(const void *nf, int32_t *w, int32_t *h)
{
    const i_Made *m = nf;
    *w = m != NULL ? m->w : 0, *h = m != NULL ? m->h : 0;
}

static AxControl *i_made(const i_Made *m, const GxCtlDef *d)
{
    char n[96];
    if (d->index < 0)
        snprintf(n, sizeof(n), "%s", d->name);
    else
        snprintf(n, sizeof(n), "%s_%d", d->name, (int)d->index);
    for (int i = 0; i < m->n; i++)
        if (strcmp(ax_name(m->c[i]), n) == 0)
            return m->c[i];
    return NULL;
}

/* the properties a form gives a control of a frame on it */
int32_t npg_over(void *ctl, GxStr text)
{
    return ctl != NULL && ax_xfm_set(ctl, gx_cstr(text) != NULL ? gx_cstr(text) : "");
}

void *npg_bind(const void *defs, int32_t index, void *nf, void *layout, void *window, void *obj)
{
    i_PBind *p = calloc(1, sizeof(i_PBind));
    const GxCtlDef *d = &((const GxCtlDef *)defs)[index];
    (void)window;
    p->hook = i_hook(obj);
    AxControl *made = nf != NULL ? i_made(nf, d) : layout != NULL ? ax_find(layout, d->name) : NULL;
    if (made != NULL && ax_kind(made) == AX_TABSHEET)
        gxbind_sheet(&p->b, made, i_fire, p);
    else if (made != NULL && ax_kind(made) == AX_TOOLBUTTON)
        gxbind_tool(&p->b, made, i_fire, p);
    else if (made != NULL && ax_kind(made) == AX_CODEEDIT)
        gxbind_code(&p->b, made, i_fire, p);
    else if (nf != NULL)
        gxbind_made(&p->b, d, made, i_fire, p);
    else
        gxbind_init(&p->b, d, nf, layout, i_fire, p);
    i_listen(p);
    return p;
}

/* where a menu item or an action the program makes is till it is put in a menu or a list */
static AxControl *i_alone(AxKind kind)
{
    static AxControl *menu, *list;
    AxControl **a = kind == AX_POPUPMENU ? &menu : &list;
    if (*a == NULL)
        *a = ax_create(kind, gxbind_nowhere(), "");
    return *a;
}

static void i_menuitem(i_PBind *p, AxControl *c)
{
    GxCtlDef d;
    memset(&d, 0, sizeof(d));
    d.name = "", d.kind = ax_kind(c) == AX_MENUITEM ? NPG_K_MENUITEM : 0, d.comp = "item", d.enabled = 1, d.index = -1;
    gxbind_made(&p->b, &d, c, i_fire, p);
}

/* ---- (A13) menus: an item's place; actions; the links between components --------------------------------------- */

int32_t npg_menu_count(void *menu) { return menu != NULL ? ax_count(menu) : 0; }

void *npg_menu_child(void *menu, int32_t index)
{
    return menu != NULL && index >= 0 && index < ax_count(menu) ? i_obj(ax_control(menu, index)) : NULL;
}

void *npg_menu_wrap(void *menu, int32_t index, void *obj)
{
    i_PBind *p = calloc(1, sizeof(i_PBind));
    p->hook = i_hook(obj);
    i_menuitem(p, ax_control(menu, index));
    i_listen(p);
    return p;
}

void *npg_obj(void *ctl) { return i_obj(ctl); }

void *npg_popup_of(void *control) { return i_obj(ax_popup_menu(control)); }
void *npg_popup_control(void *menu) { return i_obj(ax_popup_control(menu)); }

void npg_action_out(void *action)
{
    if (action != NULL && !i_going(action))
        ax_move_component(action, i_alone(AX_ACTIONLIST), -1);
}

void npg_menu_out(void *item)
{
    if (item != NULL)
        ax_move_component(item, i_alone(AX_POPUPMENU), -1);
}

static void i_OnExecute(AxControl *sender, void *data)
{
    (void)sender;
    i_send(data, NPG_E_EXECUTE, NULL);
}

static void i_OnUpdate(AxControl *sender, void *data)
{
    (void)sender;
    i_send(data, NPG_E_UPDATE, NULL);
}

void *npg_action_new(void *obj)
{
    AxControl *a = ax_create(AX_ACTION, i_alone(AX_ACTIONLIST), "");
    i_Hook *h = i_hook(obj);
    ax_on_execute(a, i_OnExecute, h);
    ax_on_update(a, i_OnUpdate, h);
    i_own(a, obj);
    return a;
}

static void i_OnEdge(AxControl *c, int side, void *data)
{
    (void)c;
    i_fire(data, side == AX_EBLEFT ? NPG_E_BUTTONLEFT : NPG_E_BUTTONRIGHT, NULL);
}

static void i_OnLink(AxControl *c, const char *ref, int is_id, void *data)
{
    NPGLink k = {ref, is_id};
    (void)c;
    i_fire(data, NPG_E_LINK, (int16_t *)&k);
}

/* a code editor's OnStatusChange: the unit CodeEdit gives it to axcode.h's ax_on_status_change itself (called from here
 * the editor would be in every program with forms) */
static void i_OnStatus(AxControl *c, void *data)
{
    (void)c;
    i_fire(data, NPG_E_STATUS, NULL);
}

void *npg_status_event(void) { return (void *)i_OnStatus; }

void npg_edge_events(void *bind) { ax_on_edit_button(npg_bind_control(bind), i_OnEdge, bind); }
void npg_link_events(void *bind) { ax_on_link(npg_bind_control(bind), i_OnLink, bind); }

static void i_OnTray(AxTray *t, int what, int button, int x, int y, void *data)
{
    int32_t k[4] = {what, button, x, y};
    (void)t;
    i_send(data, NPG_E_TRAY, (int16_t *)k);
}

void *npg_tray_new(void *obj) { return ax_tray_new(i_OnTray, i_hook(obj)); }
void npg_tray_free(void *tray) { i_tray_keep(tray, 0), ax_tray_free(tray); }
int32_t npg_tray_show(void *tray, int32_t on)
{
    int ok = i_HIDDEN ? 0 : ax_tray_show(tray, on);
    i_tray_keep(tray, on && ok);
    return ok;
}
void npg_tray_hint(void *tray, GxStr hint) { ax_tray_set_hint(tray, gx_cstr(hint)); }

void npg_tray_picture(void *tray, void *canvas, void *images, int32_t index)
{
    int w = 0, h = 0;
    const uint32_t *px = images != NULL ? ax_images_pixels(images, index, &w, &h) : NULL;
    if (px == NULL && canvas != NULL)
        px = gx_canvas_pixels(canvas, &w, &h);
    ax_tray_set_picture(tray, w > 0 && h > 0 ? px : NULL, w, h);
}

int32_t npg_tray_balloon(void *tray, GxStr title, GxStr text, int32_t icon, int32_t ms)
{
    char *t = strdup(gx_cstr(title));    /* (gx_cstr's text may go with the next) */
    int32_t ok = ax_tray_balloon(tray, t, gx_cstr(text), icon, ms);
    free(t);
    return ok;
}

void npg_tray_menu(void *menu, int32_t x, int32_t y) { ax_popup(menu, x, y); }

/* a menu item's, a menu's, an action's: its object is freed.  It leaves its menu now, and goes when no event is under
 * way: the event may be its own */
void npg_drop(void *ctl)
{
    AxControl *c = ctl;
    if (c == NULL || i_going(c))
        return;
    if (ax_kind(c) == AX_ACTION)
    {
        ax_on_execute(c, NULL, NULL);
        ax_on_update(c, NULL, NULL);
        ax_move_component(c, i_alone(AX_ACTIONLIST), -1);
    }
    else if (ax_kind(c) == AX_MENUITEM)
        ax_move_component(c, i_alone(AX_POPUPMENU), -1);
    else
        ax_move_component(c, gxbind_nowhere(), -1);
    if (i_NDROPS == i_ROOMDROPS)
        i_DROPS = realloc(i_DROPS, sizeof(AxControl *) * (size_t)(i_ROOMDROPS = i_ROOMDROPS * 2 + 16));
    i_DROPS[i_NDROPS++] = c;
}

int32_t npg_is_text(void *ctl)
{
    AxKind k = ctl != NULL ? ax_kind(ctl) : AX_FORM;
    return k == AX_EDIT || k == AX_MEMO || k == AX_CODEEDIT;
}

void npg_link(void *ctl, GxStr prop, void *target)
{
    const char *n = gx_cstr(prop) != NULL ? gx_cstr(prop) : "";
    if (ctl == NULL)
        return;
    if (strcmp(n, "PopupMenu") == 0)
        ax_set_popup_menu(ctl, target);
    else if (strcmp(n, "Images") == 0)
        ax_set_images(ctl, target);
    else if (strcmp(n, "Associate") == 0)
        ax_set_associate(ctl, target);
    else if (strcmp(n, "FocusControl") == 0)
        ax_set_focus_control(ctl, target);
}

void *npg_bind_alone(GxStr word, void *obj)
{
    i_PBind *p = calloc(1, sizeof(i_PBind));
    p->hook = i_hook(obj);
    if (gx_cstr(word) != NULL && strcmp(gx_cstr(word), "TTabSheet") == 0)
        gxbind_sheet(&p->b, NULL, i_fire, p);
    else if (gx_cstr(word) != NULL && strcmp(gx_cstr(word), "TToolButton") == 0)
        gxbind_tool(&p->b, NULL, i_fire, p);
    else if (gx_cstr(word) != NULL && strcmp(gx_cstr(word), "TCodeEdit") == 0)
        gxbind_code(&p->b, NULL, i_fire, p);
    else if (gx_cstr(word) != NULL && strcmp(gx_cstr(word), "item") == 0)
        i_menuitem(p, ax_create(AX_MENUITEM, i_alone(AX_POPUPMENU), ""));
    else if (gx_cstr(word) != NULL && strcmp(gx_cstr(word), "TMainMenu") == 0)
        i_menuitem(p, ax_create(AX_MAINMENU, gxbind_nowhere(), ""));
    else if (!gxbind_alone(&p->b, gx_cstr(word), i_fire, p) && !gxbind_new(&p->b, gx_cstr(word), i_fire, p))
    {
        p->hook->obj = NULL;
        free(p);
        return NULL;
    }
    i_listen(p);
    return p;
}

void *npg_bind_sheet(void *pages, int32_t index, void *obj)
{
    i_PBind *p;
    if (pages == NULL || index < 0 || index >= ax_page_count(pages))
        return NULL;
    p = calloc(1, sizeof(i_PBind));
    p->hook = i_hook(obj);
    gxbind_sheet(&p->b, ax_page(pages, index), i_fire, p);
    i_listen(p);
    return p;
}

void *npg_sheet(void *pages, int32_t index)
{
    if (pages == NULL || index >= ax_page_count(pages))
        return NULL;
    return i_obj(index < 0 ? ax_active_page(pages) : ax_page(pages, index));
}

void npg_sheet_move(void *sheet, int32_t index) { ax_set_page_index(sheet, index); }

int32_t npg_sheet_index(void *sheet)
{
    const AxControl *pages = sheet != NULL ? ax_parent(sheet) : NULL;
    for (int i = 0; pages != NULL && i < ax_page_count(pages); i++)
        if (ax_page(pages, i) == sheet)
            return i;
    return -1;
}

static AxControl *i_nowhere(const AxControl *c)
{
    return ax_kind(c) == AX_TABSHEET ? gxbind_nowhere_sheet() : ax_kind(c) == AX_TOOLBUTTON ? gxbind_nowhere_tools() : gxbind_nowhere();
}

static int i_going(const AxControl *c)
{
    for (int i = 0; i < i_NGOING; i++)
        if (i_GOING[i] == ax_form_of(c))
            return 1;
    return 0;
}

static void i_unbound(i_PBind *p)
{
    gxbind_fini(&p->b);
    free(p);
}

static void i_trash_out(void)
{
    while (i_NDROPS > 0)
        ax_free(i_DROPS[--i_NDROPS]);
    while (i_NTRASH > 0)
    {
        i_PBind *p = i_TRASH[--i_NTRASH];
        AxControl *c = nctl_control(&p->b.nc);
        i_unbound(p);
        ax_free(c);
    }
}

/* its object is freed.  A control leaves its form at once, and goes when no event is under way (one of its own may
 * be); a form's that goes itself, with its form */
void npg_mdi_set_menu(void *window, void *bind)
{
    if (window != NULL)
        ax_set_window_menu(window, bind != NULL ? nctl_control(&((i_PBind *)bind)->b.nc) : NULL);
}

void npg_unbind(void *bind)
{
    i_PBind *p = bind;
    AxControl *c, *form;
    if (p == NULL)
        return;
    c = nctl_control(&p->b.nc);
    p->hook->obj = NULL;
    i_own(c, NULL);
    gxbind_stop(&p->b);
    if (c == NULL || i_going(c) || ax_kind(c) >= AX_TIMER)
    {
        i_unbound(p);
        return;
    }
    p->canvas = NULL;
    if (p->b.kind == NPG_K_VIEW || p->b.kind == NPG_K_PICTURE)
        ax_on_paint(c, NULL, NULL);
    form = ax_form_of(c);
    ax_set_visible(c, 0);
    if (form != gxbind_nowhere())
        ax_set_parent(c, i_nowhere(c));
    if (i_NTRASH == i_ROOMTRASH)
        i_TRASH = realloc(i_TRASH, sizeof(i_PBind *) * (size_t)(i_ROOMTRASH = i_ROOMTRASH * 2 + 16));
    i_TRASH[i_NTRASH++] = p;
}

/* the controls with an object that are in from's control: into to's, in their order (a component that makes controls
 * of its own as it is made, then takes the one its form's file made for it) */
void npg_move_children(void *from, void *to)
{
    AxControl *a = from != NULL ? nctl_control(&((i_PBind *)from)->b.nc) : NULL;
    AxControl *b = to != NULL ? nctl_control(&((i_PBind *)to)->b.nc) : NULL;
    if (a == NULL || b == NULL || a == b)
        return;
    for (;;)
    {
        AxControl *first = NULL;
        for (int i = 0; i < 256; i++)
            for (i_Own *o = i_OWNS[i]; o != NULL; o = o->next)
                if (ax_parent(o->c) == a && (first == NULL || ax_child_index(o->c) < ax_child_index(first)))
                    first = (AxControl *)o->c;
        if (first == NULL)
            return;
        ax_set_parent(first, b);
        if (ax_parent(first) != b)
            return;
    }
}

int32_t npg_member(void *bind, GxStr name, int32_t op, const void *args, int32_t nargs, void *out)
{
    i_PBind *p = bind;
    const char *n = gx_cstr(name);
    uint32_t event = NC_NOEVENT;
    int32_t r, k = p != NULL ? p->b.kind : 0;
    int o = op == NPG_SET ? GX_LET : (op == NPG_CALL ? GX_METHOD : GX_GET);
    if (p == NULL || n == NULL)
        return NC_NONE;
    /* Delphi's name, or VB6's where Delphi has none (a list's ListCount) */
    if (ncomp_member(p->b.nc.comp, n, NCL_PASCAL) != NULL)
        r = gxbind_member(&p->b, n, NCL_PASCAL, o, args, (uint32_t)nargs, out, &event);
    else
        r = gxbind_member(&p->b, n, NCL_BASIC, o, args, (uint32_t)nargs, out, &event);
    /* what the change makes happen, as Delphi's: setting a list's ItemIndex (a radio group's runs its OnClick), or a
     * combo box's Text, runs no handler */
    if (r == NC_OK && event != NC_NOEVENT &&
        !(op == NPG_SET && strcmp(n, "ItemIndex") == 0 && (k == NPG_K_LISTBOX || k == NPG_K_COMBO || k == NPG_K_POPUP || k == NPG_K_DRIVELIST) && strcmp(p->b.nc.comp->nform, "radiogroup") != 0) &&
        !(op == NPG_SET && strcmp(n, "Text") == 0 && k == NPG_K_COMBO))
        i_fire(p, (int32_t)event, NULL);
    return r;
}

GxStr npg_cstr(const char *s)
{
    return s == NULL || *s == '\0' ? NULL : gx_snew(s, (int32_t)strlen(s));
}

void *npg_bind_control(void *bind)
{
    i_PBind *p = bind;
    return p != NULL ? nctl_control(&p->b.nc) : NULL;
}

int32_t npg_bind_kind(void *bind)
{
    i_PBind *p = bind;
    return p != NULL ? p->b.kind : 0;
}

void npg_focus(void *window, void *ctl)
{
    (void)window;
    if (ctl != NULL && !i_HIDDEN)
        ax_set_focus(ctl);
}

/* ---- (A13 V7) a control made, placed and moved by the program ------------------------------------------------- */

void npg_window_enable(void *window, int32_t on)
{
    if (window != NULL)
        ax_set_enabled(window, on != 0);
}

/* a form's destruction begins: what it holds goes with it */
void npg_window_going(void *window)
{
    i_GOING = realloc(i_GOING, sizeof(AxControl *) * (size_t)(i_NGOING + 1));
    i_GOING[i_NGOING++] = window;
}

int32_t npg_ctl_going(void *ctl) { return ctl != NULL && i_going(ctl); }

/* what holds it, the nearest that is the program's (a page's: its page control) */
void *npg_ctl_parent(void *ctl)
{
    const AxControl *p = ctl != NULL ? ax_parent(ctl) : NULL;
    while (p != NULL && i_obj(p) == NULL)
        p = ax_parent(p);
    return i_obj(p);
}

void *npg_ctl_form(void *ctl) { return ctl != NULL ? i_obj(ax_form_of(ctl)) : NULL; }

/* what a change of a control does to the others' places (Align, Anchors) is seen at once, as Delphi's: done before a
 * place is asked for */
static void i_moved(AxControl *c)
{
    AxControl *form = ax_form_of(c);
    if (i_MOVED != NULL && i_MOVED != form && i_MOVED != gxbind_nowhere())
        ax_place(i_MOVED);
    i_MOVED = form;
}

static void i_placed(void)
{
    AxControl *form = i_MOVED;
    i_MOVED = NULL;
    if (form != NULL && form != gxbind_nowhere() && !i_going(form))
        ax_place(form);
}

/* on parent (a page control: the page that shows; NULL: on none); 0: it holds none such */
int32_t npg_ctl_set_parent(void *ctl, void *parent)
{
    AxControl *c = ctl, *p = parent;
    if (c == NULL)
        return 0;
    if (p == NULL)
        p = i_nowhere(c);
    if (ax_kind(p) == AX_PAGECONTROL && ax_kind(c) != AX_TABSHEET)
        p = ax_active_page(p) != NULL ? ax_active_page(p) : ax_control(p, 0);
    if (p == NULL)
        return 0;
    i_placed();
    if (ax_parent(c) != p)
        ax_set_parent(c, p), i_moved(c);
    return ax_parent(c) == p;
}

/* the controls with objects that p holds, those of its pages too: how many, or (at) that one's */
static void *i_child(const AxControl *p, int32_t *n, int32_t at)
{
    for (int i = 0; i < ax_count(p); i++)
    {
        AxControl *c = ax_control(p, i);
        void *o = i_obj(c);
        if (o == NULL)
        {
            o = i_child(c, n, at);
            if (o != NULL)
                return o;
        }
        else if (ax_kind(c) < AX_TIMER && (*n)++ == at)
            return o;
    }
    return NULL;
}

int32_t npg_ctl_count(void *ctl)
{
    int32_t n = 0;
    if (ctl != NULL)
        i_child(ctl, &n, -1);
    return n;
}

void *npg_ctl_child(void *ctl, int32_t index)
{
    int32_t n = 0;
    return ctl != NULL && index >= 0 ? i_child(ctl, &n, index) : NULL;
}

/* its size may have changed: what is drawn on its canvas outside OnPaint has all of it at once */
static void i_sized(AxControl *c)
{
    const i_Own *o = *i_own_at(c);
    const i_PBind *p = o != NULL ? o->bind : NULL;
    if (p != NULL && p->canvas != NULL && !p->painting && (p->b.kind == NPG_K_VIEW || p->b.kind == NPG_K_PICTURE) && !i_isgrid(c) &&
        (npc_width(p->canvas) != ax_width(c) || npc_height(p->canvas) != ax_height(c)))
        npc_size(p->canvas, ax_width(c), ax_height(c));
}

int32_t npg_ctl_get(void *ctl, int32_t what)
{
    AxControl *c = ctl;
    if (c == NULL)
        return 0;
    if (what <= NPG_P_CLIENTHEIGHT)
        i_placed();
    switch (what)
    {
    case NPG_P_LEFT: return ax_left(c);
    case NPG_P_TOP: return ax_top(c);
    case NPG_P_WIDTH: return ax_width(c);
    case NPG_P_HEIGHT: return ax_height(c);
    case NPG_P_CLIENTWIDTH: return ax_client_width(c);
    case NPG_P_CLIENTHEIGHT: return ax_client_height(c);
    case NPG_P_ALIGN: return ax_align(c);
    case NPG_P_ANCHORS: return ax_anchors(c);
    case NPG_P_CURSOR: return ax_cursor(c);
    case NPG_P_TABORDER: return ax_tab_order(c);
    case NPG_P_TABSTOP: return ax_tab_stop(c);
    case NPG_P_FOCUSED: return ax_focused(c);
    case NPG_P_CANFOCUS: return ax_can_focus(c);
    }
    return 0;
}

void npg_ctl_set(void *ctl, int32_t what, int32_t v)
{
    AxControl *c = ctl;
    if (c == NULL)
        return;
    switch (what)
    {
    case NPG_P_LEFT: ax_set_left(c, v); break;
    case NPG_P_TOP: ax_set_top(c, v); break;
    case NPG_P_WIDTH: ax_set_width(c, v < 0 ? 0 : v), i_sized(c); break;
    case NPG_P_HEIGHT: ax_set_height(c, v < 0 ? 0 : v), i_sized(c); break;
    case NPG_P_ALIGN: ax_set_align(c, v); break;
    case NPG_P_ANCHORS: ax_set_anchors(c, v); break;
    case NPG_P_CURSOR: ax_set_cursor(c, v); break;
    case NPG_P_TABORDER: ax_set_tab_order(c, v); break;
    case NPG_P_TABSTOP: ax_set_tab_stop(c, v); break;
    case NPG_P_FRONT: v ? ax_bring_to_front(c) : ax_send_to_back(c); break;
    case NPG_P_UPDATE: v ? ax_begin_update(ax_form_of(c)) : ax_end_update(ax_form_of(c)); break;
    }
    if (what <= NPG_P_ANCHORS)
        i_moved(c);
}

void npg_ctl_bounds(void *ctl, int32_t left, int32_t top, int32_t width, int32_t height)
{
    if (ctl != NULL)
        ax_set_bounds(ctl, left, top, width < 0 ? 0 : width, height < 0 ? 0 : height), i_sized(ctl), i_moved(ctl);
}

/* the members AESXCL has under their names: Color, Hint, Font.Name, ParentFont ... ; 0: not this control's */
int32_t npg_ctl_member(void *ctl, GxStr name, int32_t set, int32_t *num, GxStr *str)
{
    AxValue v = {0};
    int text = str != NULL, r;
    if (ctl == NULL || gx_cstr(name) == NULL)
        return 0;
    if (set)
    {
        v.type = text ? AXV_STR : AXV_INT;
        if (text)
            v.s = gx_cstr(*str) != NULL ? gx_cstr(*str) : "";
        else
            v.i = *num, v.r = *num;
        return ax_member_set(ctl, gx_cstr(name), NULL, 0, &v) >= 0;
    }
    r = ax_member_get(ctl, gx_cstr(name), NULL, 0, &v);
    if (r < 0)
        return 0;
    if (text)
        *str = npg_cstr(v.type == AXV_STR ? v.s : NULL);
    else
        *num = (int32_t)(v.type == AXV_REAL ? (long long)(v.r + .5) : v.i);
    return 1;
}

/* ---- items: a list's, a combo box's, a memo's lines ---------------------------------------------------------- */

int32_t npg_count(void *ctl, int32_t kind)
{
    (void)kind;
    return ctl != NULL ? ax_items_count(ctl) : 0;
}

GxStr npg_item(void *ctl, int32_t kind, int32_t index)
{
    if (ctl == NULL || index < 0 || index >= npg_count(ctl, kind))
        return NULL;
    return npg_cstr(ax_item(ctl, index));
}

void npg_set_item(void *ctl, int32_t kind, int32_t index, GxStr text)
{
    if (ctl == NULL || index < 0 || index >= npg_count(ctl, kind))
        return;
    int sel = ax_item_index(ctl);
    ax_items_delete(ctl, index);
    ax_items_insert(ctl, index, gx_cstr(text) != NULL ? gx_cstr(text) : "");
    if (sel == index)
        ax_set_item_index(ctl, sel);
}

void npg_insert(void *ctl, int32_t kind, int32_t index, GxStr text)
{
    if (ctl == NULL || index < 0 || index > npg_count(ctl, kind))
        return;
    ax_items_insert(ctl, index, gx_cstr(text) != NULL ? gx_cstr(text) : "");
}

void npg_delete(void *ctl, int32_t kind, int32_t index)
{
    if (ctl != NULL && index >= 0 && index < npg_count(ctl, kind))
        ax_items_delete(ctl, index);
}

void npg_clear(void *ctl, int32_t kind)
{
    if (ctl == NULL)
        return;
    if (kind == NPG_K_TEXTVIEW)
        ax_set_text(ctl, "");
    else
        ax_items_clear(ctl);
}

/* a memo's text, its lines ending as the system's do */
GxStr npg_lines(void *ctl)
{
    const char *t = ctl != NULL ? ax_text(ctl) : NULL;
    if (t == NULL || *t == '\0')
        return NULL;
    size_t n = 0;
    for (const char *c = t; *c; c++)
        n += *c == '\r' || *c == '\n' ? 2 : 1;
    char *b = malloc(n + 1), *o = b;
    for (const char *c = t; *c; c++)
        if (*c == '\r' || *c == '\n')
        {
            if (*c == '\r' && c[1] == '\n')
                c++;
#if defined(_WIN32)
            *o++ = '\r';
#endif
            *o++ = '\n';
        }
        else
            *o++ = *c;
    GxStr r = gx_snew(b, (int32_t)(o - b));
    free(b);
    return r;
}

void npg_set_lines(void *ctl, GxStr text)
{
    if (ctl != NULL)
        ax_set_text(ctl, gx_cstr(text) != NULL ? gx_cstr(text) : "");
}

void npg_progress_undefined(void *ctl, int32_t on)
{
    AxValue v = {AXV_STR, 0, 0, on ? "pbstMarquee" : "pbstNormal"};
    if (ctl != NULL)
        ax_member_set(ctl, "Style", NULL, 0, &v);
}

/* ---- dialogs ------------------------------------------------------------------------------------------------- */

int32_t npg_msgbox(GxStr text, int32_t flags, GxStr title)
{
    fflush(stdout);
    return gx_msgbox_fn(text, flags, title);
}

/* a task dialog (Dialogs' TTaskDialog); without windows it is printed, and answered with its default button */
int32_t npg_task_dialog(void *dialog)
{
    AxTaskDialog *d = dialog;
    const char *texts[] = { d->title, d->text, d->expanded, d->footer, d->verification };
    int n = d->chosen;
    fflush(stdout);
    if (i_GUI && !i_HIDDEN)
        return ax_task_dialog(d);
    for (int i = 0; i < 5; i++)
        if (texts[i] != NULL && texts[i][0] != 0)
            printf("%s\n", texts[i]);
    fflush(stdout);
    for (int i = d->nbuttons - 1; i >= 0; i--)
        if (d->buttons[i].is_default || n == 0)
            n = d->buttons[i].number;
    for (int i = 0; n == 0 && i < 6; i++)
        if (d->common & 1 << i)
            n = ((const int[]){ AX_MROK, AX_MRYES, AX_MRNO, AX_MRCANCEL, AX_MRRETRY, AX_MRCLOSE })[i];
    d->number = n != 0 ? n : AX_MROK;
    d->radio = 0;
    for (int i = d->nradios - 1; i >= 0; i--)
        if (d->radios[i].is_default || (d->radio == 0 && i == 0 && !(d->flags & AX_TFNORADIO)))
            d->radio = d->radios[i].number;
    d->verified = (d->flags & AX_TFVERIFIED) != 0;
    if (d->event != NULL)
    {
        d->event(d, AX_TECONSTRUCTED, 0, NULL);
        d->event(d, AX_TECREATED, 0, NULL);
        d->event(d, AX_TEBUTTON, d->number, NULL);
        d->event(d, AX_TEDESTROYED, 0, NULL);
    }
    return 1;
}

GxStr npg_inputbox(GxStr prompt, GxStr title, GxStr def, int32_t *ok)
{
    char value[1024];
    *ok = 1;
    if (i_HIDDEN)
        return gx_sref(def);
    snprintf(value, sizeof(value), "%s", gx_cstr(def) != NULL ? gx_cstr(def) : "");
    if (!ax_input_query(gx_cstr(title) != NULL ? gx_cstr(title) : "", gx_cstr(prompt) != NULL ? gx_cstr(prompt) : "", value, (int)sizeof(value)))
    {
        *ok = 0;
        return gx_sref(def);
    }
    return npg_cstr(value);
}

/* ---- canvases: a paint box's, a picture box's (drawn under their OnPaint), an image's picture ------------------- */

static void i_repaint(void *control)
{
    if (!i_HIDDEN && control != NULL)
        ax_repaint(control);
}

static void i_image_changed(void *data)
{
    i_PBind *p = data;
    int w, h;
    const uint32_t *px = gx_canvas_pixels(p->canvas, &w, &h);
    if (nctl_control(&p->b.nc) != NULL && px != NULL)
        ax_set_picture_rgba(nctl_control(&p->b.nc), px, w, h);
}

/* a paint box or a picture box drawn: its background, its canvas's picture, what its OnPaint draws, on the window */
static void i_OnCanvasPaint(AxControl *c, void *data)
{
    i_PBind *p = data;
    int w = ax_width(c), h = ax_height(c);
    gx_canvas_live(p->canvas, w, h);
    p->painting = 1;
    i_fire(p, NC_EV_PAINT, NULL);
    p->painting = 0;
    uint32_t *px = gx_canvas_unlive(p->canvas, &w, &h);
    ax_canvas_image(c, 0, 0, px, w, h);
    free(px);
}

void npg_glyph(void *ctl, void *canvas, int32_t set)
{
    int w = 0, h = 0, cw, ch;
    const uint32_t *px;
    if (ctl == NULL || canvas == NULL)
        return;
    px = set ? gx_canvas_pixels(canvas, &w, &h) : ax_picture_pixels(ctl, &w, &h);
    if (px != NULL && w > 0 && h > 0)
    {
        size_t n = sizeof(uint32_t) * (size_t)w * (size_t)h;
        uint32_t *copy = malloc(n);
        memcpy(copy, px, n);
        if (set)
        {
            ax_glyph_key(copy, w, h);
            ax_set_glyph_rgba(ctl, copy, w, h);
        }
        else
        {
            npc_size(canvas, w, h);
            memcpy((uint32_t *)gx_canvas_pixels(canvas, &cw, &ch), copy, n);
        }
        free(copy);
    }
    else if (set)
        ax_set_glyph_rgba(ctl, NULL, 0, 0);
}

void npg_canvas_attach(void *bind, void *canvas)
{
    i_PBind *p = bind;
    AxControl *c = p != NULL ? nctl_control(&p->b.nc) : NULL;
    if (p == NULL || canvas == NULL)
        return;
    p->canvas = canvas;
    if (c == NULL || i_isgrid(c))     /* (a draw grid's: its cells', npg_canvas_begin) */
        return;
    if (p->b.kind == NPG_K_VIEW || p->b.kind == NPG_K_PICTURE)
    {
        /* a control's: clear where nothing is drawn, over clBtnFace; its size the control's */
        npc_back(canvas, (int32_t)0xFF00000F, 1);
        npc_size(canvas, ax_width(c), ax_height(c));
        ax_on_paint(c, i_OnCanvasPaint, p);
        npc_changed(canvas, i_repaint, c);
    }
    else if (p->b.kind == NPG_K_IMAGEVIEW)
    {
        int w, h;
        const uint32_t *px = ax_picture_pixels(c, &w, &h);
        if (px != NULL && npc_width(canvas) == 0)      /* (the form's picture: the canvas starts with it) */
        {
            uint32_t *copy = malloc(sizeof(uint32_t) * (size_t)w * (size_t)h);
            memcpy(copy, px, sizeof(uint32_t) * (size_t)w * (size_t)h);
            npc_size(canvas, w, h);
            int cw, ch;
            uint32_t *dst = (uint32_t *)gx_canvas_pixels(canvas, &cw, &ch);
            memcpy(dst, copy, sizeof(uint32_t) * (size_t)w * (size_t)h);
            free(copy);
        }
        npc_changed(canvas, i_image_changed, p);
    }
}

/* the canvas draws on the paint's picture while its paint runs; a draw grid's on the grid's canvas, in the cell
 * OnDrawCell draws (its column, row and rectangle: left, top, right, bottom) */
int32_t npg_canvas_begin(void *bind, int32_t *col, int32_t *row, int32_t *rect)
{
    i_PBind *p = bind;
    AxControl *c = p != NULL ? nctl_control(&p->b.nc) : NULL;
    int k, r, x1, y1, x2, y2;
    if (p == NULL || p->canvas == NULL)
        return 0;
    if (c != NULL && i_isgrid(c))
    {
        if (!ax_drawing_cell(c, &k, &r, &x1, &y1, &x2, &y2))
            return 0;
        *col = k, *row = r;
        rect[0] = x1, rect[1] = y1, rect[2] = x2, rect[3] = y2;
        gx_canvas_lend(p->canvas, ax_canvas(c));
        return 1;
    }
    if (c != NULL && (i_islist(c) || ax_kind(c) == AX_STATUSBAR))
    {
        r = 0;
        if (i_islist(c) ? !ax_drawing_item(c, &k, &x1, &y1, &x2, &y2, &r) : !ax_drawing_panel(c, &k, &x1, &y1, &x2, &y2))
            return 0;
        *col = k, *row = r;
        rect[0] = x1, rect[1] = y1, rect[2] = x2, rect[3] = y2;
        gx_canvas_lend(p->canvas, ax_canvas(c));
        return 1;
    }
    if (c != NULL && (ax_kind(c) == AX_LISTVIEW || ax_kind(c) == AX_TREEVIEW))
    {
        int sub;
        if (!ax_drawing_view_item(c, &k, &sub, &x1, &y1, &x2, &y2, &r))
            return 0;
        *col = k, *row = r;
        rect[0] = x1, rect[1] = y1, rect[2] = x2, rect[3] = y2;
        gx_canvas_lend(p->canvas, ax_canvas(c));
        return 1;
    }
    return p->painting;
}

void npg_canvas_end(void *bind)
{
    i_PBind *p = bind;
    if (p != NULL && p->canvas != NULL)
        gx_canvas_lend(p->canvas, NULL);
}

void npg_mouse(void *bind, int32_t *button, int32_t *shift, int32_t *x, int32_t *y)
{
    i_PBind *p = bind;
    i_Mouse none = {0};
    const i_Mouse *m = p != NULL ? &p->mouse : &none;
    *button = m->button, *shift = m->shift, *x = m->x, *y = m->y;
}

void npg_invalidate(void *bind)
{
    i_PBind *p = bind;
    if (p != NULL)
        i_repaint(nctl_control(&p->b.nc));
}

void npg_view_size(void *bind, int32_t *width, int32_t *height)
{
    i_PBind *p = bind;
    AxControl *c = p != NULL ? nctl_control(&p->b.nc) : NULL;
    *width = c != NULL ? ax_width(c) : 0;
    *height = c != NULL ? ax_height(c) : 0;
}

/* ---- a form's surface: a form with no controls draws on itself ---------------------------------------------- */

typedef struct
{
    AxControl *box;                         /* a paint box over the form */
    AxControl *form;
    i_Hook *hook;
    void *canvas;
    int painting;
    i_Mouse mouse;
    int32_t key, kshift;
    int32_t back;                           /* the form's Color */
} i_Surface;


static void i_SurfacePaint(AxControl *c, void *data)
{
    i_Surface *s = data;
    int w = ax_width(c), h = ax_height(c);
    if (s->canvas == NULL)
        return;
    gx_canvas_live(s->canvas, w, h);
    s->painting = 1;
    i_send(s->hook, NC_EV_PAINT, NULL);
    s->painting = 0;
    uint32_t *px = gx_canvas_unlive(s->canvas, &w, &h);
    ax_canvas_image(c, 0, 0, px, w, h);
    free(px);
}

static void i_SurfaceClick(AxControl *c, void *data) { (void)c; i_send(((i_Surface *)data)->hook, NC_EV_CLICK, NULL); }

static void i_SurfaceDown(AxControl *c, int b, unsigned ks, int x, int y, void *data)
{
    i_Surface *s = data;
    int dbl;
    (void)c;
    i_mouse(&s->mouse, 1, 0, b, ks, x, y, &dbl);
    if (dbl)
        i_send(s->hook, NC_EV_DBLCLICK, NULL);
    i_send(s->hook, NC_EV_MOUSEDOWN, NULL);
}

static void i_SurfaceOver(AxControl *c, int b, unsigned ks, int x, int y, void *data)
{
    i_Surface *s = data;
    int dbl, was = s->mouse.over;
    (void)c;
    s->mouse.over = !(x == -1 && y == -1);
    if (was != s->mouse.over)
        i_send(s->hook, was ? NPG_E_MOUSELEAVE : NPG_E_MOUSEENTER, NULL);
    if (was && x == -1 && y == -1)
        return;
    i_mouse(&s->mouse, 0, 0, b, ks, x, y, &dbl);
    s->mouse.button = 0;
    i_send(s->hook, NC_EV_MOUSEMOVE, NULL);
}

static void i_SurfaceMove(AxControl *c, int b, unsigned ks, int x, int y, void *data)
{
    i_Surface *s = data;
    int dbl;
    (void)c;
    i_mouse(&s->mouse, 0, 0, b, ks, x, y, &dbl);
    i_send(s->hook, NC_EV_MOUSEMOVE, NULL);
}

static void i_SurfaceUp(AxControl *c, int b, unsigned ks, int x, int y, void *data)
{
    i_Surface *s = data;
    int dbl;
    (void)c;
    i_mouse(&s->mouse, 0, 1, b, ks, x, y, &dbl);
    i_send(s->hook, NC_EV_MOUSEUP, NULL);
}

/* a key: OnKeyDown (which may take it back), then its character, KeyPress */
static void i_SurfaceKey(AxControl *c, uint16_t *key, unsigned shift, void *data)
{
    i_Surface *s = data;
    (void)c;
    s->key = gxbind_vk(*key), s->kshift = i_shift(shift);
    if (s->key == 0)
        return;
    int16_t k = (int16_t)s->key;
    i_send(s->hook, NPG_E_KEYDOWN, &k);
    if (k == 0)
    {
        *key = 0;
        return;
    }
    int16_t ch = (int16_t)(*key & 0xFF);
    if (ch != 0 && !(s->kshift & 6))
    {
        i_send(s->hook, NC_EV_KEYPRESS, &ch);
        if (ch == 0)
            *key = 0;
    }
    i_send(s->hook, NPG_E_KEYUP, &k);
}

/* the form has controls (not a timer, a menu, a dialog): no surface */
static int i_has_controls(AxControl *form)
{
    for (int i = 0; i < ax_count(form); i++)
    {
        AxControl *k = ax_control(form, i);
        AxKind kd = ax_kind(k);
        if (kd != AX_TIMER && kd != AX_MAINMENU && kd != AX_POPUPMENU && kd != AX_MENUITEM && kd != AX_IMAGELIST &&
            kd != AX_ACTIONLIST && kd != AX_OPENDIALOG && kd != AX_SAVEDIALOG && kd != AX_COLORDIALOG &&
            kd != AX_FONTDIALOG && kd != AX_FINDDIALOG && kd != AX_REPLACEDIALOG)
            return 1;
    }
    return 0;
}

/* its keys, those KeyPreview lets it see before its controls (the surface's own are i_SurfaceKey's) */
static void i_formkey(i_Surface *s, int32_t event, uint16_t *key, unsigned shift)
{
    int16_t k = (int16_t)gxbind_vk(*key);
    if (k == 0 || (s->box != NULL && ax_active_control(s->form) == s->box))
        return;
    s->key = k, s->kshift = i_shift(shift);
    i_send(s->hook, event, &k);
    if (k == 0)
        *key = 0;
}

static void i_FormKeyDown(AxControl *c, uint16_t *key, unsigned shift, void *data) { (void)c; i_formkey(data, NPG_E_KEYDOWN, key, shift); }
static void i_FormKeyUp(AxControl *c, uint16_t *key, unsigned shift, void *data) { (void)c; i_formkey(data, NPG_E_KEYUP, key, shift); }

static void i_FormKeyPress(AxControl *c, uint32_t *ch, void *data)
{
    i_Surface *s = data;
    int16_t k = (int16_t)*ch;
    (void)c;
    if (*ch > 0x7FFF || (s->box != NULL && ax_active_control(s->form) == s->box))
        return;
    i_send(s->hook, NC_EV_KEYPRESS, &k);
    if (k != (int16_t)*ch)
        *ch = (uint16_t)k;
}

/* the ground it draws on, under its controls */
static void i_ground(i_Surface *s, int stop)
{
    s->box = ax_create(AX_PAINTBOX, s->form, "gx_surface");
    ax_set_bounds(s->box, 0, 0, ax_client_width(s->form), ax_client_height(s->form));
    ax_set_anchors(s->box, AX_AKLEFT | AX_AKTOP | AX_AKRIGHT | AX_AKBOTTOM);
    ax_send_to_back(s->box);
    ax_set_tab_stop(s->box, stop);
    ax_on_paint(s->box, i_SurfacePaint, s);
    ax_on_click(s->box, i_SurfaceClick, s);
    ax_on_mouse_down(s->box, i_SurfaceDown, s);
    ax_on_mouse_move(s->box, i_SurfaceMove, s);
    ax_on_mouse_over(s->box, i_SurfaceOver, s);
    ax_on_mouse_up(s->box, i_SurfaceUp, s);
    ax_on_key_down(s->box, i_SurfaceKey, s);
}

/* OnPaint: a form with controls has a ground from now on */
void npg_surface_need(void *surface)
{
    i_Surface *s = surface;
    if (s == NULL || s->box != NULL)
        return;
    i_ground(s, 0);
    if (s->canvas != NULL)
        npg_surface_canvas(s, s->canvas);
}

void *npg_surface(void *layout, void *obj)
{
    AxControl *form = layout;
    if (form == NULL)
        return NULL;
    i_Surface *s = calloc(1, sizeof(i_Surface));
    s->form = form;
    s->hook = i_hook(obj);
    s->back = (int32_t)0xFF00000F;          /* clBtnFace */
    ax_on_key_down(form, i_FormKeyDown, s);
    ax_on_key_press(form, i_FormKeyPress, s);
    ax_on_key_up(form, i_FormKeyUp, s);
    if (i_has_controls(form))               /* its own mouse events; it draws nothing yet */
    {
        ax_on_click(form, i_SurfaceClick, s);
        ax_on_mouse_down(form, i_SurfaceDown, s);
        ax_on_mouse_move(form, i_SurfaceMove, s);
        ax_on_mouse_over(form, i_SurfaceOver, s);
        ax_on_mouse_up(form, i_SurfaceUp, s);
    }
    else
        i_ground(s, 1);
    return s;
}

void npg_surface_free(void *surface)
{
    i_Surface *s = surface;
    if (s == NULL)
        return;
    s->hook->obj = NULL;
    free(s);
}

void npg_surface_window(void *surface, void *window)
{
    (void)surface, (void)window;
}

void npg_surface_focus(void *surface)
{
    i_Surface *s = surface;
    if (s != NULL && s->box != NULL && ax_tab_stop(s->box) && !i_HIDDEN)
        ax_set_focus(s->box);
}

void npg_surface_canvas(void *surface, void *canvas)
{
    i_Surface *s = surface;
    if (s == NULL || canvas == NULL)
        return;
    s->canvas = canvas;
    if (s->box == NULL)
        return;
    npc_back(canvas, s->back, 1);
    npc_size(canvas, ax_client_width(s->form), ax_client_height(s->form));
    npc_changed(canvas, i_repaint, s->box);
}

int32_t npg_surface_begin(void *surface)
{
    i_Surface *s = surface;
    return s != NULL && s->canvas != NULL && s->painting;
}

void npg_surface_end(void *surface)
{
    (void)surface;
}

void npg_surface_mouse(void *surface, int32_t *button, int32_t *shift, int32_t *x, int32_t *y)
{
    i_Surface *s = surface;
    i_Mouse none = {0};
    const i_Mouse *m = s != NULL ? &s->mouse : &none;
    *button = m->button, *shift = m->shift, *x = m->x, *y = m->y;
}

int32_t npg_surface_shift(void *surface)
{
    i_Surface *s = surface;
    return s != NULL ? s->kshift : 0;
}

/* 0: it has no ground, the color is the form's own */
int32_t npg_surface_color(void *surface, int32_t color)
{
    i_Surface *s = surface;
    if (s == NULL)
        return 0;
    s->back = color;
    if (s->box == NULL)
        return 0;
    if (s->canvas != NULL)
        npc_back(s->canvas, color, 1);
    i_repaint(s->box);
    return 1;
}

void npg_surface_invalidate(void *surface)
{
    i_Surface *s = surface;
    if (s != NULL)
        i_repaint(s->box);
}

void npg_client_size(void *surface, void *window, int32_t *width, int32_t *height)
{
    (void)surface;
    *width = window != NULL ? ax_client_width(window) : 0;
    *height = window != NULL ? ax_client_height(window) : 0;
}

void npg_set_client_size(void *surface, void *window, int32_t width, int32_t height)
{
    i_Surface *s = surface;
    width = width < 1 ? 1 : width, height = height < 1 ? 1 : height;
    if (window != NULL)
        ax_set_client_size(window, width, height);
    if (s != NULL)
    {
        if (s->box != NULL)
            ax_set_bounds(s->box, 0, 0, width, height);
        if (s->canvas != NULL)
            npc_size(s->canvas, width, height);
    }
}
