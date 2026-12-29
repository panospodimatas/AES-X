/*
 * AES-X
 * gxBasic: what a form's .xfm says that its code needs -- the form's name and caption, and its named controls: each
 * one's component (by its VCL class, the descriptors' ncomp_find), its kind, its index in a control array, where
 * Enabled starts, a timer's Interval, its menus' items.
 *
 * The .xfm is AESBuilder's and AESXCL's form file (Delphi's text form format, form/xfm.c reads it); the program
 * carries its text, and AESXCL makes the form from it at run time (gx_form_xfm), every property as written. A
 * control array's element is object <name>_<i> with Index = i (VB6's opt(1)). A menu item is a control of the form;
 * a separator ('-') is not. A tab sheet is no control: its controls are.
 */

#include "gxbasic.inl"
#include "form/xfm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

static FCtl *i_ctl(NBasic *nb, Module *mod, const XfmObj *o, int kind, const NComp *comp)
{
    FCtl *c = ar_alloc(nb, sizeof(FCtl));
    const char *index = xfm_get(o, "Index");
    size_t n = strlen(o->name);
    c->name = ar_printf(nb, "%s", o->name);
    if (index != NULL)
    {
        /* opt_1 with Index = 1: opt(1) */
        char suffix[24];
        snprintf(suffix, sizeof(suffix), "_%d", atoi(index));
        if (n > strlen(suffix) && strcmp(o->name + n - strlen(suffix), suffix) == 0)
            c->name = ar_strndup(nb, o->name, n - strlen(suffix));
        c->index = atoi(index) + 1;
    }
    c->kind = kind;
    c->comp = comp;
    c->line = 1;
    c->disabled = !xfm_bool(o, "Enabled", 1);
    if (comp != NULL && strcmp(comp->nform, "usercontrol") == 0)
    {
        /* (A13 V7: a project's name before it, VB6's Project1.Meter, says nothing) */
        char *of = xfm_string(o, "ControlClass");
        const char *dot = of != NULL ? strrchr(of, '.') : NULL;
        c->uctl = ar_printf(nb, "%s", dot != NULL ? dot + 1 : of != NULL ? of : "");
        free(of);
    }
    if (kind == GX_K_TIMER)
        c->interval = xfm_int(o, "Interval", 1000);
    vec_push(nb, &mod->fctls, c);
    return c;
}

/*---------------------------------------------------------------------------*/

static void i_kids(NBasic *nb, Module *mod, const XfmObj *o);

/* A menu's items: each named one a control of the form (a separator, '-', not) */
static void i_menu(NBasic *nb, Module *mod, const XfmObj *o)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
    {
        const XfmObj *k = o->kids[i];
        char *cap = xfm_string(k, "Caption");
        if (k->name[0] != '\0' && !(cap != NULL && strcmp(cap, "-") == 0))
            i_ctl(nb, mod, k, GX_K_MENUITEM, NULL);
        free(cap);
        i_menu(nb, mod, k);
    }
}

static void i_object(NBasic *nb, Module *mod, const XfmObj *o)
{
    const NComp *comp = ncomp_find(o->cls);
    if (strcmp(o->cls, "TMainMenu") == 0)
    {
        mod->fmenus = 1;
        i_menu(nb, mod, o);
        return;
    }
    if (comp == NULL || o->name[0] == '\0')
    {
        /* a tab sheet, a class the descriptors do not have: its controls are the form's */
        i_kids(nb, mod, o);
        return;
    }
    if (comp->kind == NC_KIND_TIMER)
        i_ctl(nb, mod, o, GX_K_TIMER, NULL);
    else if (comp->kind == NC_KIND_NONVISUAL)
    {
        i_ctl(nb, mod, o, GX_K_NONVISUAL, comp);
        i_menu(nb, mod, o);                 /* (a popup menu's items) */
        return;
    }
    else
        i_ctl(nb, mod, o, (int)comp->kind, comp);
    i_kids(nb, mod, o);
}

static void i_kids(NBasic *nb, Module *mod, const XfmObj *o)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
        i_object(nb, mod, o->kids[i]);
}

/*---------------------------------------------------------------------------*/

void gx_form_scan(NBasic *nb, Module *mod, const char *path, const char *text, uint32_t size)
{
    char err[256] = "";
    char *copy = ar_alloc(nb, (size_t)size + 1);
    XfmObj *root;
    memcpy(copy, text, size);
    copy[size] = '\0';
    mod->nfpath = ar_printf(nb, "%s", path);
    root = xfm_read(copy, err, sizeof(err));
    if (root == NULL)
    {
        Module where;
        memset(&where, 0, sizeof(where));
        where.path = mod->nfpath;
        gx_error(nb, &where, 1, 1, "%s", err[0] != '\0' ? err : "not a form");
        return;
    }
    mod->formname = ar_printf(nb, "%s", root->name[0] != '\0' ? root->name : mod->name);
    {
        char *cap = xfm_string(root, "Caption");
        if (cap != NULL)
            mod->formtitle = ar_printf(nb, "%s", cap);
        free(cap);
    }
    {
        /* (A13 V7) */
        const char *style = xfm_get(root, "FormStyle");
        mod->mdi = style == NULL || mod->uc ? 0 : gx_eq(style, "fsMDIForm") ? 2 : gx_eq(style, "fsMDIChild") ? 1 : 0;
    }
    mod->formtext = copy;
    i_kids(nb, mod, root);
    xfm_free(root);
}
