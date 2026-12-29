/*
 * gx (AES-X A5): NappBuilder's NCtl API on AESXCL -- a member by the descriptors' name to
 * ax_member_get/set/call, values NCVal to AxValue and back, AESXCL's results to VB6's error numbers (ncomprt.h),
 * what the user does to the listener as NC_EV_ events (AESXCL's events by name, ax_on_event).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <ncomp/ncomprt.h>


/* the component a control is (a form's maker may say: a .nform cell's check3, popup...), else its class's */
struct comp_of {
    AxControl *c;
    const NComp *comp;
    struct comp_of *next;
};
static struct comp_of *g_comps;

void gx_comp_remember(AxControl *c, const NComp *comp)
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

/* ---- a design property, as a form maker has it (a .nform's word and value) ---------------------------------- */

static int nc_of(int r);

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

NCVal ncval_int(const int64_t i) { NCVal v = { NCT_INT, i, (double)i, NULL }; return v; }
NCVal ncval_real(const double r) { NCVal v = { NCT_REAL, (int64_t)r, r, NULL }; return v; }
NCVal ncval_bool(const int b) { NCVal v = { NCT_BOOL, b != 0, b != 0, NULL }; return v; }
NCVal ncval_str(const char *s) { NCVal v = { NCT_STR, 0, 0, s ? s : "" }; return v; }

void nctl_init(NCtl *ctl, const NComp *comp, AxControl *ax)
{
    memset(ctl, 0, sizeof(*ctl));
    ctl->comp = comp ? comp : ax ? gx_comp_of(ax) : NULL;
    ctl->ax = ax;
}

void nctl_fini(NCtl *ctl)
{
    ctl->ax = NULL;
    ctl->fn = NULL;
}

AxControl *nctl_control(const NCtl *ctl) { return ctl ? ctl->ax : NULL; }

static AxValue to_ax(const NCVal *v)
{
    AxValue a = { AXV_NONE, 0, 0, NULL };
    switch (v->type) {
    case NCT_STR: case NCT_TEXT: case NCT_FILE: case NCT_LIST: case NCT_ENUM:
        a.type = v->s ? AXV_STR : AXV_INT, a.s = v->s, a.i = v->i;
        break;
    case NCT_BOOL: a.type = AXV_BOOL, a.i = v->i != 0; break;
    case NCT_REAL: a.type = AXV_REAL, a.r = v->r, a.i = (long long)v->r; break;
    default: a.type = AXV_INT, a.i = v->i, a.r = (double)v->i; break;     /* INT, COLOR (TColor) */
    }
    return a;
}

/* an AESXCL value as the member's type wants it */
static NCVal from_ax(const AxValue *a, nctype_t t)
{
    NCVal v = { t, 0, 0, NULL };
    switch (t) {
    case NCT_STR: case NCT_TEXT: case NCT_FILE: case NCT_LIST:
        v.s = a->type == AXV_STR ? (a->s ? a->s : "") : "";
        if (a->type != AXV_STR) {           /* (a number asked for as text) */
            static char b[32];
            if (a->type == AXV_REAL)
                snprintf(b, sizeof(b), "%g", a->r);
            else
                snprintf(b, sizeof(b), "%lld", a->i);
            v.s = b;
        }
        break;
    case NCT_ENUM:                          /* the word (AESXCL gives it with its index), and its index */
        v.s = a->s ? a->s : "";
        v.i = a->type == AXV_STR ? -1 : a->i;
        break;
    case NCT_REAL:
        v.r = a->type == AXV_REAL ? a->r : a->type == AXV_STR && a->s ? strtod(a->s, NULL) : (double)a->i;
        v.i = (int64_t)v.r;
        break;
    default:
        v.i = a->type == AXV_REAL ? (int64_t)a->r : a->type == AXV_STR && a->s ? strtoll(a->s, NULL, 0) : a->i;
        v.r = (double)v.i;
        break;
    }
    return v;
}

static int nc_of(int r)
{
    return r == AX_MEMBER_OK || r == AX_MEMBER_KEPT ? NC_OK : r == AX_MEMBER_BADVALUE ? NC_ERR_VALUE
         : r == AX_MEMBER_BADINDEX ? NC_ERR_INDEX : r == AX_MEMBER_READONLY || r == AX_MEMBER_NOTNOW ? NC_ERR_CALL
         : r == AX_MEMBER_NONE ? NC_NONE    /* (not one AESXCL has: the run time's own, or VB6's 438) */
         : NC_ERR_MEMBER;
}

static const char *name_of(const NCMember *m) { return m->name ? m->name : m->basic; }

#define MAXARGS 8

int nctl_get(NCtl *ctl, const NCMember *m, const NCVal *args, const uint32_t nargs, NCVal *out)
{
    if (!ctl || !ctl->ax || !m)
        return NC_ERR_MEMBER;
    AxValue a[MAXARGS], o = { 0 };
    for (uint32_t i = 0; i < nargs && i < MAXARGS; i++)
        a[i] = to_ax(&args[i]);
    int r = ax_member_get(ctl->ax, name_of(m), a, (int)nargs, &o);
    if (out)
        *out = from_ax(&o, m->type);
    return nc_of(r);
}

/* ---- what a program's change makes happen ------------------------------------------------------------------
 * As NappBuilder's run time has it (VB6's): a list's ListIndex set is its Click (a drive list's Change), an edit's
 * or a combo box's Text its Change, a button's Value = True its Click, a check box's Click as its Value changes, a
 * radio button's as it becomes True, a slider's Change as its (whole) value changes, a grid's Col or Row its Click,
 * an action list's Execute of an enabled action its Execute.  The event is given back (*event), or told to the
 * listener (nctl_tell); AESXCL's own events are held while the change is made, so none comes twice. */

static int g_quiet;                         /* a set or a call is being made: AESXCL's events held */

static int is_m(const NCMember *m, const char *n)
{
    return (m->name && !strcmp(m->name, n)) || (m->basic && !strcmp(m->basic, n));
}

static double num_of(AxControl *c, const char *name)
{
    AxValue o = { 0 };
    if (ax_member_get(c, name, NULL, 0, &o) < 0)
        return 0;
    return o.type == AXV_REAL ? o.r : (double)o.i;
}

static uint32_t event_of_set(NCtl *ctl, const NCMember *m, const NCVal *v, double was)
{
    uint32_t kind = ctl->comp ? ctl->comp->kind : 0;
    const char *w = ctl->comp ? ctl->comp->nform : "";
    if (is_m(m, "ListIndex") || is_m(m, "ItemIndex"))
        return kind == NC_KIND_DRIVELIST ? NC_EV_CHANGE : NC_EV_CLICK;
    if (is_m(m, "Text") && (kind == NC_KIND_EDIT || kind == NC_KIND_COMBO || kind == NC_KIND_TEXTVIEW))
        return NC_EV_CHANGE;
    if (is_m(m, "Value") || is_m(m, "Checked")) {
        if (kind == NC_KIND_BUTTON)
            return v->i ? NC_EV_CLICK : NC_NOEVENT;
        if (kind == NC_KIND_CHECK || kind == NC_KIND_CHECK3)
            return (double)v->i != was ? NC_EV_CLICK : NC_NOEVENT;
        if (kind == NC_KIND_RADIO)
            return v->i && !was ? NC_EV_CLICK : NC_NOEVENT;
        if (kind == NC_KIND_SLIDER)
            return (long long)(was + .5) != (m->type == NCT_INT ? (long long)v->i : (long long)(v->r + .5)) ? NC_EV_CHANGE : NC_NOEVENT;
    }
    if ((is_m(m, "Col") || is_m(m, "Row")) && (!strcmp(w, "stringgrid") || !strcmp(w, "drawgrid")))
        return NC_EV_CLICK;
    return NC_NOEVENT;
}

int nctl_set(NCtl *ctl, const NCMember *m, const NCVal *value, uint32_t *event)
{
    if (event)
        *event = NC_NOEVENT;
    if (!ctl || !ctl->ax || !m || !value)
        return NC_ERR_MEMBER;
    double was = 0;
    if (is_m(m, "Value") || is_m(m, "Checked"))
        was = num_of(ctl->ax, name_of(m));
    AxValue v = to_ax(value);
    g_quiet++;
    int r = nc_of(ax_member_set(ctl->ax, name_of(m), NULL, 0, &v));
    g_quiet--;
    if (r == NC_OK && event)
        *event = event_of_set(ctl, m, value, was);
    return r;
}

int nctl_call(NCtl *ctl, const NCMember *m, const NCVal *args, const uint32_t nargs, NCVal *out, uint32_t *event)
{
    if (event)
        *event = NC_NOEVENT;
    if (!ctl || !ctl->ax || !m)
        return NC_ERR_MEMBER;
    AxValue a[MAXARGS], o = { 0 };
    for (uint32_t i = 0; i < nargs && i < MAXARGS; i++)
        a[i] = to_ax(&args[i]);
    g_quiet++;
    int r = ax_member_call(ctl->ax, name_of(m), a, (int)nargs, &o);
    g_quiet--;
    if (out)
        *out = from_ax(&o, m->type);
    if (nc_of(r) == NC_OK && event && is_m(m, "Execute") && ctl->comp && !strcmp(ctl->comp->nform, "actionlist") &&
        o.i)                                /* (an enabled action ran) */
        *event = NC_EV_EXECUTE;
    return nc_of(r);
}

int nctl_design(NCtl *ctl, const char *word, const char *value)
{
    return ctl && ctl->ax ? gx_design(ctl->ax, ctl->comp, word, value) : NC_ERR_MEMBER;
}

int nctl_tell(NCtl *ctl, const int r, const uint32_t *event)
{
    if (ctl && ctl->fn && event && *event != NC_NOEVENT)
        ctl->fn(ctl->data, *event);
    return r;
}

void nctl_start(NCtl *ctl, const int on) { (void)ctl, (void)on; }

/* ---- what the user does: AESXCL's events to NC_EV_ numbers ---------------------------------------------------- */

static void ev(NCtl *ctl, uint32_t e)
{
    if (g_quiet && e != NC_EV_TIMER)        /* (a program's change: its event is the one given back) */
        return;
    if (ctl->fn && (ctl->listening & (1u << e)))
        ctl->fn(ctl->data, e);
}

static void on_click(AxControl *s, void *d) { (void)s; ev(d, NC_EV_CLICK); }
static void on_change(AxControl *s, void *d) { (void)s; ev(d, NC_EV_CHANGE); }
static void on_timer(AxControl *s, void *d) { (void)s; ev(d, NC_EV_TIMER); }
static void on_enter(AxControl *s, void *d) { (void)s; ev(d, NC_EV_GOTFOCUS); }
static void on_leave(AxControl *s, void *d) { (void)s; ev(d, NC_EV_LOSTFOCUS); }   /* (glibc has an on_exit) */
static void on_dbl(AxControl *s, void *d) { (void)s; ev(d, NC_EV_DBLCLICK); }
static void on_paint(AxControl *s, void *d) { (void)s; ev(d, NC_EV_PAINT); }
static void on_find(AxControl *s, void *d) { (void)s; ev(d, NC_EV_FIND); }
static void on_replace(AxControl *s, void *d) { (void)s; ev(d, NC_EV_REPLACE); }
static void on_execute(AxControl *s, void *d) { (void)s; ev(d, NC_EV_EXECUTE); }
static void on_keypress(AxControl *s, uint32_t *key, void *d) { (void)s, (void)key; ev(d, NC_EV_KEYPRESS); }
static void on_mdown(AxControl *s, int b, unsigned sh, int x, int y, void *d) { (void)s, (void)b, (void)sh, (void)x, (void)y; ev(d, NC_EV_MOUSEDOWN); }
static void on_mmove(AxControl *s, int b, unsigned sh, int x, int y, void *d) { (void)s, (void)b, (void)sh, (void)x, (void)y; ev(d, NC_EV_MOUSEMOVE); }
static void on_mup(AxControl *s, int b, unsigned sh, int x, int y, void *d) { (void)s, (void)b, (void)sh, (void)x, (void)y; ev(d, NC_EV_MOUSEUP); }
static void on_drawcell(AxControl *s, int col, int row, int x1, int y1, int x2, int y2, int state, void *d)
{
    (void)s, (void)col, (void)row, (void)x1, (void)y1, (void)x2, (void)y2, (void)state;
    ev(d, NC_EV_DRAWCELL);                  /* (the cell: ax_drawing_cell, DrawCol and DrawRow) */
}

void nctl_listen(NCtl *ctl, void (*fn)(void *data, uint32_t event), void *data)
{
    if (!ctl || !ctl->ax)
        return;
    ctl->fn = fn, ctl->data = data;
    ctl->listening = ctl->comp ? ncomp_events(ctl->comp) : 0xFFFFFFFFu;
    static const struct { const char *name; void (*fn)(void); } map[] = {
        { "OnClick", (void (*)(void))on_click }, { "OnChange", (void (*)(void))on_change },
        { "OnTimer", (void (*)(void))on_timer }, { "OnEnter", (void (*)(void))on_enter },
        { "OnExit", (void (*)(void))on_leave }, { "OnDblClick", (void (*)(void))on_dbl },
        { "OnPaint", (void (*)(void))on_paint }, { "OnFind", (void (*)(void))on_find },
        { "OnReplace", (void (*)(void))on_replace }, { "OnExecute", (void (*)(void))on_execute },
        { "OnKeyPress", (void (*)(void))on_keypress }, { "OnMouseDown", (void (*)(void))on_mdown },
        { "OnMouseMove", (void (*)(void))on_mmove }, { "OnMouseUp", (void (*)(void))on_mup },
        { "OnDrawCell", (void (*)(void))on_drawcell },
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++)
        ax_on_event(ctl->ax, map[i].name, map[i].fn, ctl);
}
