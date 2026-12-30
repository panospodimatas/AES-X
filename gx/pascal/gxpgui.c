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
static struct _pbind_t **i_TRASH;           /* the controls freed by the program, until no event is under way */
static int i_NTRASH, i_ROOMTRASH;
static AxControl **i_GOING;                 /* the forms being destroyed: their controls go with them */
static int i_NGOING;
static AxControl *i_MOVED;                  /* the form whose controls may have moved: i_placed */

static NPGDispatch i_DISPATCH;
static void (*i_DESTROY)(void);
static void (*i_BODY)(void);
static i_Hook *i_HOOKS;
static int i_HIDDEN, i_HIDDEN_MS, i_RUN;
static int32_t i_SHOWN;                     /* forms shown (hidden ones too) */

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
void npg_run(void) { i_RUN = 1; }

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
    np_sync_wakehook(i_wake);
    i_BODY();
    if (!i_RUN || i_SHOWN == 0 || (i_HIDDEN && i_HIDDEN_MS == 0))
        osapp_finish();
    else if (i_HIDDEN)
        gx_osmain_until(i_HIDDEN_MS);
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
    if (i_SHOWN == 0 && i_RUN)              /* (no form left: the program ends, as Delphi's when its main form closes) */
        osapp_finish();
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
    return q[3] != 0;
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

static int i_isgrid(const AxControl *c)
{
    return ax_kind(c) == AX_DRAWGRID || ax_kind(c) == AX_STRINGGRID;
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
    }
    if (seen && ax_kind(c) == AX_LISTVIEW)
    {
        ax_on_select(c, i_OnSelect, p);
        ax_on_click_check(c, i_OnChecked, p);
        ax_on_column_click(c, i_OnColumn, p);
        ax_on_section_resize(c, i_OnColumnSized, p);
    }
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
    }
    if (c != NULL)
        i_own(c, p->hook->obj), (*i_own_at(c))->bind = p;
}

void *npg_bind(const void *defs, int32_t index, void *nf, void *layout, void *window, void *obj)
{
    i_PBind *p = calloc(1, sizeof(i_PBind));
    (void)window;
    p->hook = i_hook(obj);
    gxbind_init(&p->b, &((const GxCtlDef *)defs)[index], nf, layout, i_fire, p);
    i_listen(p);
    return p;
}

void *npg_bind_alone(GxStr word, void *obj)
{
    i_PBind *p = calloc(1, sizeof(i_PBind));
    p->hook = i_hook(obj);
    if (gx_cstr(word) != NULL && strcmp(gx_cstr(word), "TTabSheet") == 0)
        gxbind_sheet(&p->b, NULL, i_fire, p);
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
    return ax_kind(c) == AX_TABSHEET ? gxbind_nowhere_sheet() : gxbind_nowhere();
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

void *npg_surface(void *layout, void *obj)
{
    AxControl *form = layout;
    if (form == NULL || i_has_controls(form))
        return NULL;
    i_Surface *s = calloc(1, sizeof(i_Surface));
    s->form = form;
    s->hook = i_hook(obj);
    s->back = (int32_t)0xFF00000F;          /* clBtnFace */
    s->box = ax_create(AX_PAINTBOX, form, "gx_surface");
    ax_set_align(s->box, AX_ALCLIENT);
    ax_set_tab_stop(s->box, 1);
    ax_on_paint(s->box, i_SurfacePaint, s);
    ax_on_click(s->box, i_SurfaceClick, s);
    ax_on_mouse_down(s->box, i_SurfaceDown, s);
    ax_on_mouse_move(s->box, i_SurfaceMove, s);
    ax_on_mouse_up(s->box, i_SurfaceUp, s);
    ax_on_key_down(s->box, i_SurfaceKey, s);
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
    if (s != NULL && !i_HIDDEN)
        ax_set_focus(s->box);
}

void npg_surface_canvas(void *surface, void *canvas)
{
    i_Surface *s = surface;
    if (s == NULL || canvas == NULL)
        return;
    s->canvas = canvas;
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

void npg_surface_color(void *surface, int32_t color)
{
    i_Surface *s = surface;
    if (s == NULL)
        return;
    s->back = color;
    if (s->canvas != NULL)
        npc_back(s->canvas, color, 1);
    i_repaint(s->box);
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
        ax_set_bounds(s->box, 0, 0, width, height);
        if (s->canvas != NULL)
            npc_size(s->canvas, width, height);
    }
}
