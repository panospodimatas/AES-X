/* AESXCL (A3d): TActionList and TAction -- one command (its Caption, Enabled, Checked, Visible, ShortCut,
 * ImageIndex, OnExecute) shared by the buttons and menu items linked to it (ax_set_action): they take its
 * properties as they change, and their clicks execute it.  OnUpdate runs while the program is idle, so an action
 * can enable itself as the program's state allows; its shortcut works wherever the focus is in its form.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

static int g_taking;
AxControl *ax_no_click;

/* A control's own Caption, Enabled ... set by the program after its Action: it keeps it (the VCL's IsCaptionLinked ...) */
void ax_action_own(AxControl *c, int what)
{
    if (c->action && !g_taking)
        c->act_own |= (unsigned char)what;
}

/* what an action has, given to a control linked to it */
static void take(AxControl *c, AxControl *a)
{
    int changed = 0, own = c->act_own;
    g_taking++;
    if (!(own & AXO_CAPTION) && (c->kind == AX_EDIT || c->kind == AX_MEMO || c->kind == AX_COMBOBOX || (c->cls && c->cls->set_text)))
        own |= AXO_CAPTION;                 /* (its caption is its text) */
    if (!(own & AXO_CAPTION) && strcmp(c->caption, a->caption)) {
        free(c->caption);
        c->caption = ax_strdup(a->caption);
        free(c->shown);
        c->shown = ax_strdup(a->shown);
        c->ul = a->ul, c->accel = a->accel;
        changed = 1;
    }
    if (!(own & AXO_ENABLED) && c->enabled != a->enabled) {
        if (AX_NONVISUAL(c->kind))
            c->enabled = a->enabled, changed = 1;
        else
            ax_set_enabled(c, a->enabled);
    }
    if (!(own & AXO_VISIBLE) && c->visible != a->visible)
        c->visible = a->visible, changed = 1;
    if ((c->checked != 0) != (a->checked != 0)) {
        if (c->kind == AX_MENUITEM)
            c->checked = a->checked, changed = 1;
        else if (c->kind == AX_CHECKBOX || c->kind == AX_RADIOBUTTON) {     /* (no OnClick for it) */
            ax_no_click = c;
            ax_set_state(c, a->checked);
            ax_no_click = NULL;
        }
    }
    if ((c->kind == AX_TOOLBUTTON || c->kind == AX_SPEEDBUTTON) && ax_down(c) != (a->checked != 0))
        ax_set_down(c, a->checked);
    if (!(own & AXO_SHORTCUT) && c->kind == AX_MENUITEM && a->shortcut && (!c->shortcut || strcmp(c->shortcut, a->shortcut))) {
        ax_set_short_cut(c, a->shortcut);
        changed = 0;                        /* (ax_set_short_cut has said so) */
    }
    if (!(own & AXO_HINT) && strcmp(ax_hint(c), ax_hint(a)))
        ax_set_hint(c, ax_hint(a));
    if (!(own & AXO_IMAGE) && c->image_index != a->image_index)
        c->image_index = a->image_index, changed = 1;
    if (changed)
        ax_changed(c);
    g_taking--;
}

static void link_walk(AxControl *p, AxControl *a)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *k = p->kids[i];
        if (k->action == a)
            take(k, a);
        if (k->nkids)
            link_walk(k, a);
    }
}

/* an action changed: the controls and menu items linked to it, in every form */
void ax_action_changed(AxControl *a)
{
    for (int i = 0; i < ax_nforms; i++)
        link_walk(ax_forms[i], a);
}

void ax_set_action(AxControl *c, AxControl *a)
{
    ax_link_action(c, a, 0);
}

/* own: what of it is its own (AXO_*), not the action's: a form's text says so (Caption = 'Save now' beside Action) */
void ax_link_action(AxControl *c, AxControl *a, int own)
{
    if (!c || (a && a->kind != AX_ACTION))
        return;
    c->action = a;
    c->act_own = (unsigned char)own;
    if (a)
        take(c, a);
}

static void unlink_walk(AxControl *p, const AxControl *a)
{
    for (int i = 0; i < p->nkids; i++) {
        if (p->kids[i]->action == a)
            p->kids[i]->action = NULL;
        unlink_walk(p->kids[i], a);
    }
}

void ax_action_gone(AxControl *a)
{
    for (int i = 0; i < ax_nforms; i++)
        unlink_walk(ax_forms[i], a);
}

AxControl *ax_action(const AxControl *c)
{
    return c ? c->action : NULL;
}

void ax_execute_action(AxControl *a)
{
    if (!a || a->kind != AX_ACTION || !a->enabled)
        return;
    ax_fire(a, EV_EXECUTE);
}

/* a control's click with no OnClick of its own: its action's Execute */
void ax_action_click(AxControl *c)
{
    ax_execute_action(c->action);
}

static void idle_walk(AxControl *p)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *k = p->kids[i];
        if (k->kind == AX_ACTION) {
            if (k->ev[EV_UPDATE].fn)
                ax_fire(k, EV_UPDATE);
        } else if (k->nkids && (k->kind == AX_ACTIONLIST || !AX_NONVISUAL(k->kind))) {
            idle_walk(k);
        }
    }
}

void ax_actions_idle(void)
{
    for (int i = 0; i < ax_nforms; i++)
        idle_walk(ax_forms[i]);
}

/* an action's shortcut, in the form the focus is in: 1 executed */
static AxControl *key_walk(AxControl *p, uint16_t key, int ks)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *k = p->kids[i];
        if (k->kind == AX_ACTION && k->enabled && ax_shortcut_matches(k, key, ks))
            return k;
        if (k->kind == AX_ACTIONLIST) {
            AxControl *f = key_walk(k, key, ks);
            if (f)
                return f;
        }
    }
    return NULL;
}

int ax_actions_key(AxControl *form, uint16_t key, int ks)
{
    AxControl *a = form ? key_walk(form, key, ks) : NULL;
    if (!a)
        return 0;
    ax_execute_action(a);
    return 1;
}
