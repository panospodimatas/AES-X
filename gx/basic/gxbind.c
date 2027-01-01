/*
 * gx (AES-X A5): a form's component as a program has it (gxbind.h says what it does; NappBuilder's nbbind was the model).  What the user does comes
 * from AESXCL's events through gx's nctl_listen (NC_EV_ numbers, NappBasic's GXE_ ones too); a KeyPress straight
 * from AESXCL's OnKeyPress, so its key can be changed or taken back.  What a program's change makes happen (VB6's)
 * is gx's nctl_set's to say.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <stdio.h>
#include "gxbind.h"

static void i_fire(GxBind *b, int32_t event, int16_t *key)
{
    if (b->fire != NULL)
        b->fire(b->data, event, key);
}

/* gxdraw's: an event with no key (its own type -- WebAssembly traps a call through a pointer of another, A11) */
static void i_fire_draw(void *ctl, int32_t event)
{
    i_fire((GxBind *)ctl, event, NULL);
}

/* An event of the component's control (gx's listener): to the program when it wants it */
static void i_OnEvent(void *bind, uint32_t event)
{
    GxBind *b = (GxBind *)bind;
    if (b->gfx != NULL && gxdraw_event(b->gfx, (int32_t)event))
        return;
    if (event < 32 && (b->wants & (1u << event)) != 0)
        i_fire(b, (int32_t)event, NULL);
}

/* A key typed: KeyAscii, which the handler may change, or take back as 0 */
static void i_OnKeyPress(AxControl *sender, uint32_t *key, void *bind)
{
    GxBind *b = (GxBind *)bind;
    (void)sender;
    if ((b->wants & (1u << GXE_KEYPRESS)) == 0 || *key > 0x7FFF)
        return;
    int16_t k = (int16_t)*key;
    i_fire(b, GXE_KEYPRESS, &k);
    *key = (uint32_t)(uint16_t)k;
}

/* ---- (A13) gxBasic's events with their arguments, from AESXCL's own (gxrt.h's gxevent_t says which) ---- */

int32_t gxbind_vk(uint16_t key)
{
    int ascii = key & 0xFF, scan = key >> 8;
    if (ascii >= 'a' && ascii <= 'z')
        return ascii - 32;
    if ((ascii >= 'A' && ascii <= 'Z') || (ascii >= '0' && ascii <= '9'))
        return ascii;
    if (scan >= 0x3B && scan <= 0x44)
        return 112 + (scan - 0x3B);         /* F1 .. F10 */
    switch (scan)
    {
    case 0x48: return 38;                   /* up */
    case 0x50: return 40;
    case 0x4B: return 37;
    case 0x4D: return 39;
    case 0x47: return 36;                   /* home */
    case 0x4F: return 35;
    case 0x49: return 33;
    case 0x51: return 34;
    case 0x52: return 45;
    case 0x53: return 46;
    case 0x0E: return 8;                    /* backspace, tab, return, escape (no character with Ctrl) */
    case 0x0F: return 9;
    case 0x1C: case 0x72: return 13;
    case 0x01: return 27;
    default: break;
    }
    if (ascii >= 1 && ascii <= 26)
        return 'A' + ascii - 1;             /* Ctrl and a letter: the letter's key */
    return ascii == 32 ? 32 : 0;
}

/* VB6's Shift: 1 Shift, 2 Ctrl, 4 Alt */
static int16_t i_shift(unsigned ks)
{
    return (int16_t)(((ks & AX_SSSHIFT) ? 1 : 0) | ((ks & AX_SSCTRL) ? 2 : 0) | ((ks & AX_SSALT) ? 4 : 0));
}

static int i_wants(const GxBind *b, int32_t event)
{
    return (b->wants & (1u << event)) != 0;
}

/* KeyDown, KeyUp: KeyCode, which the handler may take back (0), and Shift */
static void i_key(AxControl *sender, uint16_t *key, unsigned shift, GxBind *b, int32_t event)
{
    int16_t a[2];
    (void)sender;
    a[0] = (int16_t)gxbind_vk(*key), a[1] = i_shift(shift);
    if (a[0] == 0 || !i_wants(b, event))
        return;
    i_fire(b, event, a);
    if (a[0] == 0)
        *key = 0;
}

static void i_OnKeyDown(AxControl *s, uint16_t *key, unsigned shift, void *bind) { i_key(s, key, shift, bind, GXE_KEYDOWN); }
static void i_OnKeyUp(AxControl *s, uint16_t *key, unsigned shift, void *bind) { i_key(s, key, shift, bind, GXE_KEYUP); }

/* MouseDown, MouseMove, MouseUp: Button (1 left, 2 right, 4 middle; 0 none held), Shift, X, Y */
static void i_mouse(GxBind *b, int32_t event, int button, unsigned shift, int x, int y)
{
    int16_t a[8];
    if (!i_wants(b, event))
        return;
    a[0] = (int16_t)(button == AX_MBLEFT ? 1 : button == AX_MBRIGHT ? 2 : button == AX_MBMIDDLE ? 4 : 0);
    a[1] = i_shift(shift);
    gxdraw_mouse(b->gfx, x, y, a);
    i_fire(b, event, a);
}

static void i_OnMouseDown(AxControl *s, int bt, unsigned sh, int x, int y, void *bind) { (void)s; i_mouse(bind, GXE_MOUSEDOWN, bt, sh, x, y); }
static void i_OnMouseMove(AxControl *s, int bt, unsigned sh, int x, int y, void *bind) { (void)s; i_mouse(bind, GXE_MOUSEMOVE, bt, sh, x, y); }
static void i_OnMouseUp(AxControl *s, int bt, unsigned sh, int x, int y, void *bind) { (void)s; i_mouse(bind, GXE_MOUSEUP, bt, sh, x, y); }

/* the mouse over it with no button held: MouseMove with Button 0 (not as it leaves: x = y = -1) */
static void i_OnMouseOver(AxControl *s, int bt, unsigned sh, int x, int y, void *bind)
{
    (void)s, (void)bt;
    if (x >= 0 && y >= 0)
        i_mouse(bind, GXE_MOUSEMOVE, AX_MBNONE, sh, x, y);
}

static void i_OnScroll(AxControl *s, void *bind)
{
    (void)s;
    if (i_wants(bind, GXE_SCROLL))
        i_fire(bind, GXE_SCROLL, NULL);
}

/* a table view's row: ItemClick (the row, from 1), then Click */
static void i_OnRowClick(AxControl *s, void *bind)
{
    GxBind *b = bind;
    int16_t row = (int16_t)(ax_item_index(s) + 1);
    if (row > 0 && i_wants(b, GXE_ITEMCLICK))
        i_fire(b, GXE_ITEMCLICK, &row);
    if (i_wants(b, GXE_CLICK))
        i_fire(b, GXE_CLICK, NULL);
}

/* (A13 V3) its column's header clicked: which, from 1 */
static void i_OnColumnClick(AxControl *s, void *bind)
{
    int16_t col = (int16_t)(ax_clicked_section(s) + 1);
    if (col > 0)
        i_fire(bind, GXE_COLUMNCLICK, &col);
}

/* a page control's (VB6's TabStrip's) tab chosen: its Click */
static void i_OnTabClick(AxControl *s, void *bind)
{
    (void)s;
    if (i_wants(bind, GXE_CLICK))
        i_fire(bind, GXE_CLICK, NULL);
}

/* A control of the form by its name; an array's element as the .xfm names it (opt_1), or opt(1) */
static AxControl *i_find(AxControl *form, const char *name, int index)
{
    char n[96];
    AxControl *c;
    if (index < 0)
        return ax_find(form, name);
    snprintf(n, sizeof(n), "%s_%d", name, index);
    c = ax_find(form, n);
    if (c == NULL)
    {
        snprintf(n, sizeof(n), "%s(%d)", name, index);
        c = ax_find(form, n);
    }
    return c;
}

/* The owner of the components a program makes alone: a form never shown (timers tick in its forms' list) */
static AxControl *i_owner(void)
{
    static AxControl *owner;
    if (owner == NULL)
        owner = ax_create(AX_FORM, NULL, "gx_alone");
    return owner;
}

void gxbind_init(GxBind *b, const GxCtlDef *d, void *base, AxControl *form, GxFire fire, void *data)
{
    (void)base;
    gxbind_made(b, d, i_find(form, d->name, d->index), fire, data);
}

void gxbind_made(GxBind *b, const GxCtlDef *d, AxControl *c, GxFire fire, void *data)
{
    const NComp *comp = d->comp != NULL ? ncomp_find(d->comp) : NULL;
    memset(b, 0, sizeof(*b));
    if (comp == NULL)
        comp = ncomp_of_kind((uint32_t)d->kind);
    b->kind = d->kind;
    b->fire = fire;
    b->data = data;
    nctl_init(&b->nc, comp, c);
    if (c != NULL && (d->kind == GXK_PICTURE || d->kind == GXK_SHAPE || d->kind == GXK_IMAGEVIEW || d->kind == GXK_DRIVELIST || d->kind == GXK_DIRLIST || d->kind == GXK_FILELIST))
        b->gfx = gxdraw_create(d->kind, c, d, i_fire_draw, b);
}

int gxbind_alone(GxBind *b, const char *word, GxFire fire, void *data)
{
    const NComp *comp = ncomp_find(word);
    memset(b, 0, sizeof(*b));
    if (comp == NULL || (comp->kind != NC_KIND_TIMER && comp->kind != NC_KIND_NONVISUAL))
        return 0;
    AxControl *c = ax_create_component(word, i_owner(), NULL);
    if (c == NULL)
        return 0;
    b->kind = (int32_t)comp->kind;
    b->fire = fire;
    b->data = data;
    nctl_init(&b->nc, comp, c);
    return 1;
}

int gxbind_new(GxBind *b, const char *word, GxFire fire, void *data)
{
    const NComp *comp = ncomp_find(word);
    GxCtlDef d;
    AxControl *c;
    memset(b, 0, sizeof(*b));
    if (comp == NULL || comp->kind == NC_KIND_TIMER || comp->kind == NC_KIND_NONVISUAL || comp->kind == NC_KIND_MENUITEM || strcmp(comp->nform, "layout") == 0)
        return 0;
    c = ax_create_component(comp->name, i_owner(), NULL);
    if (c == NULL)
        return 0;
    ax_set_left(c, 0), ax_set_top(c, 0);
    memset(&d, 0, sizeof(d));
    d.name = "", d.kind = (int32_t)comp->kind, d.comp = comp->nform, d.enabled = 1, d.index = -1;
    gxbind_made(b, &d, c, fire, data);
    return 1;
}

AxControl *gxbind_nowhere_sheet(void)
{
    static AxControl *pages;
    if (pages == NULL)
        pages = ax_create(AX_PAGECONTROL, i_owner(), NULL);
    return pages;
}

void gxbind_sheet(GxBind *b, AxControl *sheet, GxFire fire, void *data)
{
    memset(b, 0, sizeof(*b));
    b->kind = (int32_t)NC_KIND_LAYOUT;
    b->fire = fire;
    b->data = data;
    nctl_init(&b->nc, NULL, sheet != NULL ? sheet : ax_create(AX_TABSHEET, gxbind_nowhere_sheet(), NULL));
}

/* a tool button is a tool bar's: where those of none are */
AxControl *gxbind_nowhere_tools(void)
{
    static AxControl *bar;
    if (bar == NULL)
        bar = ax_create(AX_TOOLBAR, i_owner(), NULL);
    return bar;
}

/* (the component table has none: a speed button's events) */
void gxbind_tool(GxBind *b, AxControl *button, GxFire fire, void *data)
{
    const NComp *comp = ncomp_find("TSpeedButton");
    GxCtlDef d;
    memset(&d, 0, sizeof(d));
    d.name = "", d.kind = (int32_t)comp->kind, d.comp = comp->nform, d.enabled = 1, d.index = -1;
    gxbind_made(b, &d, button != NULL ? button : ax_create(AX_TOOLBUTTON, gxbind_nowhere_tools(), NULL), fire, data);
}

/* (it has no row of the component table's either: a memo's events) */
void gxbind_code(GxBind *b, AxControl *code, GxFire fire, void *data)
{
    const NComp *comp = ncomp_find("TMemo");
    GxCtlDef d;
    memset(&d, 0, sizeof(d));
    d.name = "", d.kind = (int32_t)comp->kind, d.comp = comp->nform, d.enabled = 1, d.index = -1;
    gxbind_made(b, &d, code != NULL ? code : ax_create(AX_CODEEDIT, i_owner(), NULL), fire, data);
}

AxControl *gxbind_nowhere(void)
{
    return i_owner();
}

void gxbind_want(GxBind *b, int32_t event)
{
    if (event >= 0 && event < 32)
        b->wants |= 1u << event;
}

void gxbind_want_all(GxBind *b)
{
    uint32_t evs = b->nc.comp != NULL ? ncomp_events(b->nc.comp) : 0;
    for (int32_t k = 0; k < NC_EV_COUNT; ++k)
        if ((evs & (1u << k)) != 0)
            gxbind_want(b, k);
}

void gxbind_listen(GxBind *b)
{
    AxControl *c = nctl_control(&b->nc);
    if (c == NULL || (b->wants == 0 && !(b->gfx != NULL && b->kind == GXK_DIRLIST)))
        return;
    nctl_listen(&b->nc, i_OnEvent, b);
    b->nc.listening = 0xFFFFFFFFu;          /* (what it wants is the program's: b->wants) */
    if ((b->wants & (1u << GXE_KEYPRESS)) != 0)
        ax_on_key_press(c, i_OnKeyPress, b);
    /* (A13) gxBasic's events with arguments: AESXCL's own, in place of gx's listener's (which has none) */
    if (i_wants(b, GXE_KEYDOWN))
        ax_on_key_down(c, i_OnKeyDown, b);
    if (i_wants(b, GXE_KEYUP))
        ax_on_key_up(c, i_OnKeyUp, b);
    if (i_wants(b, GXE_MOUSEDOWN))
        ax_on_mouse_down(c, i_OnMouseDown, b);
    if (i_wants(b, GXE_MOUSEMOVE))
    {
        ax_on_mouse_move(c, i_OnMouseMove, b);
        ax_on_mouse_over(c, i_OnMouseOver, b);
    }
    if (i_wants(b, GXE_MOUSEUP))
        ax_on_mouse_up(c, i_OnMouseUp, b);
    if (i_wants(b, GXE_SCROLL))
        ax_on_scroll(c, i_OnScroll, b);
    if (ax_kind(c) == AX_LISTVIEW && (i_wants(b, GXE_ITEMCLICK) || i_wants(b, GXE_CLICK)))
        ax_on_click(c, i_OnRowClick, b);
    if (ax_kind(c) == AX_LISTVIEW && i_wants(b, GXE_COLUMNCLICK))
        ax_on_column_click(c, i_OnColumnClick, b);
    if (ax_kind(c) == AX_PAGECONTROL && i_wants(b, GXE_CLICK) && !i_wants(b, NC_EV_CHANGE))     /* (gxPascal's has OnChange) */
        ax_on_change(c, i_OnTabClick, b);
}

int gxbind_member(GxBind *b, const char *name, const nclang_t lang, const int32_t op, const NCVal *args, const uint32_t nargs, NCVal *out, uint32_t *event)
{
    const NCMember *m = ncomp_member(b->nc.comp, name, lang);
    nctype_t types[8];
    uint32_t ev = NC_NOEVENT, n = 0, req = 0;
    int r = NC_NONE;
    NCVal none;
    if (out == NULL)
        out = &none;
    memset(out, 0, sizeof(*out));
    if (event != NULL)
        *event = NC_NOEVENT;
    if (m == NULL || nargs > 8)
        return NC_NONE;
    if (op == GX_LET && (m->flags & NCM_SET) && nargs == 1)
        r = nctl_set(&b->nc, m, &args[0], &ev);
    else if (op == GX_GET && (m->flags & NCM_GET) && ncomp_params(m, types, 8, &req) == nargs)
        r = nctl_get(&b->nc, m, args, nargs, out);
    else if (op == GX_METHOD && (m->flags & NCM_METHOD) && (n = ncomp_params(m, types, 8, &req)) >= nargs && req <= nargs)
        r = nctl_call(&b->nc, m, args, nargs, out, &ev);
    if (r == NC_OK && ev != NC_NOEVENT)
    {
        if (event != NULL)
            *event = ev;
        else
            i_fire(b, (int32_t)ev, NULL);
    }
    return r;
}

void gxbind_stop(GxBind *b)
{
    AxControl *c = nctl_control(&b->nc);
    if (b->kind == GXK_TIMER && c != NULL)
        ax_set_enabled(c, 0);
}

void gxbind_fini(GxBind *b)
{
    gxdraw_destroy(&b->gfx);
    nctl_fini(&b->nc);
}
