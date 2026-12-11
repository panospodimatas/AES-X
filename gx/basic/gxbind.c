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
    const NComp *comp = d->comp != NULL ? ncomp_find(d->comp) : NULL;
    AxControl *c = NULL;
    memset(b, 0, sizeof(*b));
    if (comp == NULL)
        comp = ncomp_of_kind((uint32_t)d->kind);
    b->kind = d->kind;
    b->fire = fire;
    b->data = data;
    (void)base;
    c = i_find(form, d->name, d->index);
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

void gxbind_want(GxBind *b, int32_t event)
{
    if (event >= 0 && event < NC_EV_COUNT)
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
