/*
 * gx (AES Everywhere A5): NappBuilder's nbbind on AESXCL (nbbind.h says what it does).  What the user does comes
 * from AESXCL's events through gx's nctl_listen (NC_EV_ numbers, NappBasic's NBE_ ones too); a KeyPress straight
 * from AESXCL's OnKeyPress, so its key can be changed or taken back.  What a program's change makes happen (VB6's)
 * is gx's nctl_set's to say.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <gx/gxform.h>
#include "nbbind.h"

static void i_fire(NBBind *b, int32_t event, int16_t *key)
{
    if (b->fire != NULL)
        b->fire(b->data, event, key);
}

/* An event of the component's control (gx's listener): to the program when it wants it */
static void i_OnEvent(void *bind, uint32_t event)
{
    NBBind *b = (NBBind *)bind;
    if (b->gfx != NULL && nbgfx_event(b->gfx, (int32_t)event))
        return;
    if (event < 32 && (b->wants & (1u << event)) != 0)
        i_fire(b, (int32_t)event, NULL);
}

/* A key typed: KeyAscii, which the handler may change, or take back as 0 */
static void i_OnKeyPress(AxControl *sender, uint32_t *key, void *bind)
{
    NBBind *b = (NBBind *)bind;
    (void)sender;
    if ((b->wants & (1u << NBE_KEYPRESS)) == 0 || *key > 0x7FFF)
        return;
    int16_t k = (int16_t)*key;
    i_fire(b, NBE_KEYPRESS, &k);
    *key = (uint32_t)(uint16_t)k;
}

/* The owner of the components a program makes alone: a form never shown (timers tick in its forms' list) */
static AxControl *i_owner(void)
{
    static AxControl *owner;
    if (owner == NULL)
        owner = ax_create(AX_FORM, NULL, "gx_alone");
    return owner;
}

void nbbind_init(NBBind *b, const NBCtlDef *d, void *base, AxControl *form, NBFire fire, void *data)
{
    const NComp *comp = d->comp != NULL ? ncomp_find(d->comp) : NULL;
    AxControl *c = NULL;
    memset(b, 0, sizeof(*b));
    if (comp == NULL)
        comp = ncomp_of_kind((uint32_t)d->kind);
    b->kind = d->kind;
    b->fire = fire;
    b->data = data;
    if (d->kind == NBK_MENUITEM && d->item != 0)
        c = *(AxControl **)((char *)base + d->item);            /* nformc's field of the menu item */
    else if ((d->kind == NBK_NONVISUAL || d->kind == NBK_TIMER) && d->item != 0)
        c = nctl_control((NCtl *)((char *)base + d->item));     /* nformc's NCtl of one not in a cell */
    else
        c = gx_form_find(form, d->name, d->index);
    nctl_init(&b->nc, comp, c);
    if (c != NULL && (d->kind == NBK_PICTURE || d->kind == NBK_SHAPE || d->kind == NBK_IMAGEVIEW || d->kind == NBK_DRIVELIST || d->kind == NBK_DIRLIST || d->kind == NBK_FILELIST))
        b->gfx = nbgfx_create(d->kind, c, d, (void (*)(void *, int32_t))i_fire, b);
}

int nbbind_alone(NBBind *b, const char *word, NBFire fire, void *data)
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

void nbbind_want(NBBind *b, int32_t event)
{
    if (event >= 0 && event < NC_EV_COUNT)
        b->wants |= 1u << event;
}

void nbbind_want_all(NBBind *b)
{
    uint32_t evs = b->nc.comp != NULL ? ncomp_events(b->nc.comp) : 0;
    for (int32_t k = 0; k < NC_EV_COUNT; ++k)
        if ((evs & (1u << k)) != 0)
            nbbind_want(b, k);
}

void nbbind_listen(NBBind *b)
{
    AxControl *c = nctl_control(&b->nc);
    if (c == NULL || (b->wants == 0 && !(b->gfx != NULL && b->kind == NBK_DIRLIST)))
        return;
    nctl_listen(&b->nc, i_OnEvent, b);
    b->nc.listening = 0xFFFFFFFFu;          /* (what it wants is the program's: b->wants) */
    if ((b->wants & (1u << NBE_KEYPRESS)) != 0)
        ax_on_key_press(c, i_OnKeyPress, b);
}

int nbbind_member(NBBind *b, const char *name, const nclang_t lang, const int32_t op, const NCVal *args, const uint32_t nargs, NCVal *out, uint32_t *event)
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
    if (op == NB_LET && (m->flags & NCM_SET) && nargs == 1)
        r = nctl_set(&b->nc, m, &args[0], &ev);
    else if (op == NB_GET && (m->flags & NCM_GET) && ncomp_params(m, types, 8, &req) == nargs)
        r = nctl_get(&b->nc, m, args, nargs, out);
    else if (op == NB_METHOD && (m->flags & NCM_METHOD) && (n = ncomp_params(m, types, 8, &req)) >= nargs && req <= nargs)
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

void nbbind_stop(NBBind *b)
{
    AxControl *c = nctl_control(&b->nc);
    if (b->kind == NBK_TIMER && c != NULL)
        ax_set_enabled(c, 0);
}

void nbbind_fini(NBBind *b)
{
    nbgfx_destroy(&b->gfx);
    nctl_fini(&b->nc);
}
