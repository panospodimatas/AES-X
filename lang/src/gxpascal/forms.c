/*
 * AES-X
 * gxPascal: a unit's form, {$R *.xfm}
 *
 * The .xfm is AESBuilder's and AESXCL's form file (Delphi's text form format, as a
 * .dfm's text; aesxcl/form/xfm.c reads it): object Form1: TForm1, its controls
 * objects in it, each with its VCL class (the descriptors', ncomp.h) and its
 * properties as written. The program carries the text, and AESXCL makes the form
 * from it at run time (gx_form_xfm), every property as written. For a unit with a
 * form the compiler makes two more things:
 *   - <Unit>.nf.c: the .xfm's text, the form's table of components (gxrt.h's
 *     GxCtlDef: each one's name, kind, component; the run time finds it in the
 *     form by its name) and <Unit>__nform, which makes the form;
 *   - a binder unit, <Unit>__Form, in Pascal: as a form of the .xfm's class (TForm1)
 *     is made (Forms' RegisterFormBinder), the AESXCL form becomes its window and each
 *     component an object (Forms' NPAdd, which binds it to its line of the table) in
 *     the field of its name, of the field's class (which must come from the
 *     component's: TButton for a button) or of the component's class (a field of a
 *     class it comes from); each OnXxx = Method of the .xfm the object's event (the
 *     form's own too). Handlers the .xfm does not name are found by Delphi's IDE's
 *     names: FormCreate ..., <timer>Timer, <name>Paint, <name>MouseDown ...
 * The binder unit's lines stand for the .xfm's (LineMap), so what is wrong with a
 * component or a handler shows at its line there.
 *
 * A control array (gxPascal's, as gxBasic's): objects <name>_<i> with Index = i, an
 * array field <name>. Menu items are components of the form; a separator ('-') is
 * not, nor a main menu (its items are). A class the descriptors do not have (a tab
 * sheet): its controls are the form's.
 */

#include "np.inl"
#include "form/xfm.h"
#include <ncomp/ncomp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct _fevent_t FEvent;
struct _fevent_t
{
    const char *prop;    /* OnClick ... */
    const char *handler;
    Pos pos;
};

typedef struct _fctl_t FCtl;
struct _fctl_t
{
    const char *name;
    const char *cls;   /* its VCL class, as the .xfm has it */
    const NComp *comp;
    int kind;          /* NC_KIND_ */
    int index;         /* an element of a control array: its index + 1; 0 none */
    int disabled;
    int interval;      /* a timer's */
    Pos pos;
    FEvent ev[16];
    int nev;
};

typedef struct _scan_t Scan;
struct _scan_t
{
    NPascal *np;
    const char *path;
    const char *text;
    int ok;
    const char *formname;
    const char *formclass;
    const char *title;
    Pos formpos;
    FEvent fev[16];      /* the form's own OnXxx */
    int nfev;
    Vec ctls;            /* FCtl * */
};

/*---------------------------------------------------------------------------*/

/* Where an object starts in the .xfm: the line of "object <name>:" (inherited, inline) */
static Pos i_objpos(Scan *s, const char *name)
{
    Pos pos = {s->path, 1, 1};
    const char *p = s->text;
    size_t n = strlen(name);
    int line = 1;
    while (*p)
    {
        const char *t = p, *w = NULL;
        while (*t == ' ' || *t == '\t')
            t++;
        if (strncmp(t, "object ", 7) == 0)
            w = t + 7;
        else if (strncmp(t, "inherited ", 10) == 0)
            w = t + 10;
        else if (strncmp(t, "inline ", 7) == 0)
            w = t + 7;
        if (w != NULL)
        {
            while (*w == ' ')
                w++;
            if (strncmp(w, name, n) == 0 && (w[n] == ':' || w[n] == ' '))
            {
                pos.line = line;
                pos.col = (int)(w - p) + 1;
                return pos;
            }
        }
        while (*p && *p != '\n')
            p++;
        if (*p == '\n')
            p++;
        line++;
    }
    return pos;
}

/* Where an object's property is: the first line from the object's that starts with "<prop> =" */
static Pos i_proppos(Scan *s, Pos from, const char *prop)
{
    Pos pos = from;
    const char *p = s->text;
    size_t n = strlen(prop);
    int line = 1;
    while (*p)
    {
        if (line > from.line)
        {
            const char *t = p;
            while (*t == ' ' || *t == '\t')
                t++;
            if (strncmp(t, prop, n) == 0 && (t[n] == ' ' || t[n] == '='))
            {
                pos.line = line;
                pos.col = (int)(t - p) + 1;
                return pos;
            }
        }
        while (*p && *p != '\n')
            p++;
        if (*p == '\n')
            p++;
        line++;
    }
    return pos;
}

/* An object's OnXxx = Method properties */
static int i_events(Scan *s, const XfmObj *o, Pos at, FEvent *ev, int max)
{
    int i, n = 0;
    for (i = 0; i < o->nprops; ++i)
    {
        const char *pn = o->props[i].name, *v = o->props[i].value;
        if (strncmp(pn, "On", 2) != 0 || pn[2] < 'A' || pn[2] > 'Z' || v == NULL || strchr(pn, '.') != NULL)
            continue;
        if (n == max)
        {
            np_error(s->np, at, "too many events");
            s->ok = 0;
            break;
        }
        ev[n].prop = ar_strdup(s->np, pn);
        ev[n].handler = ar_strdup(s->np, v);
        ev[n].pos = i_proppos(s, at, pn);
        n++;
    }
    return n;
}

/*---------------------------------------------------------------------------*/

static FCtl *i_ctl(Scan *s, const XfmObj *o, int kind, const NComp *comp)
{
    FCtl *c = ar_alloc(s->np, sizeof(FCtl));
    const char *index = xfm_get(o, "Index");
    size_t n = strlen(o->name);
    memset(c, 0, sizeof(*c));
    c->name = ar_strdup(s->np, o->name);
    c->cls = ar_strdup(s->np, o->cls);
    c->pos = i_objpos(s, o->name);
    if (index != NULL && kind != NC_KIND_MENUITEM)
    {
        /* opt_1 with Index = 1: an element of the array opt */
        char suffix[24];
        snprintf(suffix, sizeof(suffix), "_%d", atoi(index));
        if (n > strlen(suffix) && strcmp(o->name + n - strlen(suffix), suffix) == 0)
        {
            c->name = ar_strndup(s->np, o->name, n - strlen(suffix));
            c->index = atoi(index) + 1;
        }
    }
    c->kind = kind;
    c->comp = comp;
    c->disabled = !xfm_bool(o, "Enabled", 1);
    if (kind == NC_KIND_TIMER)
        c->interval = xfm_int(o, "Interval", 1000);
    c->nev = i_events(s, o, c->pos, c->ev, 16);
    vec_push(s->np, &s->ctls, c);
    return c;
}

/*---------------------------------------------------------------------------*/

static void i_kids(Scan *s, const XfmObj *o);

/* A menu's items: each named one a component of the form (a separator, '-', not) */
static void i_menu(Scan *s, const XfmObj *o)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
    {
        const XfmObj *k = o->kids[i];
        char *cap = xfm_string(k, "Caption");
        if (k->name[0] != '\0' && !(cap != NULL && strcmp(cap, "-") == 0))
            i_ctl(s, k, NC_KIND_MENUITEM, ncomp_of_kind(NC_KIND_MENUITEM));
        free(cap);
        i_menu(s, k);
    }
}

static void i_object(Scan *s, const XfmObj *o)
{
    const NComp *comp = ncomp_find(o->cls);
    if (strcmp(o->cls, "TMainMenu") == 0)
    {
        i_menu(s, o);
        return;
    }
    if (comp == NULL || o->name[0] == '\0' || (comp->kind == NC_KIND_LAYOUT && strcmp(comp->nform, "layout") == 0))
    {
        /* a tab sheet, a plain layout: its controls are the form's */
        i_kids(s, o);
        return;
    }
    if (comp->kind == NC_KIND_NONVISUAL)
    {
        i_ctl(s, o, NC_KIND_NONVISUAL, comp);
        i_menu(s, o); /* (a popup menu's items) */
        return;
    }
    i_ctl(s, o, (int)comp->kind, comp);
    i_kids(s, o);
}

static void i_kids(Scan *s, const XfmObj *o)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
        i_object(s, o->kids[i]);
}

/*---------------------------------------------------------------------------*/

static int i_scan(Scan *s, const char *text, uint32_t size)
{
    char err[256] = "";
    char *copy = ar_alloc(s->np, (size_t)size + 1);
    XfmObj *root;
    memcpy(copy, text, size);
    copy[size] = '\0';
    s->text = copy;
    s->ok = 1;
    root = xfm_read(copy, err, sizeof(err));
    if (root == NULL)
    {
        Pos pos = {s->path, 1, 1};
        const char *l = strstr(err, "line ");
        if (l != NULL)
            pos.line = atoi(l + 5) > 0 ? atoi(l + 5) : 1;
        np_error(s->np, pos, "%s", err[0] != '\0' ? err : "not a form");
        return 0;
    }
    s->formname = ar_strdup(s->np, root->name);
    s->formclass = ar_strdup(s->np, root->cls);
    s->formpos = i_objpos(s, root->name);
    {
        char *cap = xfm_string(root, "Caption");
        if (cap != NULL)
            s->title = ar_strdup(s->np, cap);
        free(cap);
    }
    s->nfev = i_events(s, root, s->formpos, s->fev, 16);
    i_kids(s, root);
    xfm_free(root);
    return s->ok;
}

/*===========================================================================*/
/* The binder                                                                */
/*===========================================================================*/

typedef struct _gen_t G;
struct _gen_t
{
    NPascal *np;
    Buf text;
    int line;  /* the line being written, from 1 */
    Vec map;   /* Pos * by line */
    Pos where; /* the {$R}'s: lines with no place of their own */
};

/* A line of the binder unit, standing for pos */
static void i_line(G *g, const Pos *pos, const char *fmt, ...)
{
    char buf[2048];
    Pos *p = ar_alloc(g->np, sizeof(Pos));
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    buf_add(&g->text, buf);
    buf_add(&g->text, "\n");
    *p = pos != NULL ? *pos : g->where;
    vec_push(g->np, &g->map, p);
    g->line++;
}

/*---------------------------------------------------------------------------*/

/* A Pascal string literal */
static const char *i_quote(NPascal *np, const char *s)
{
    Buf b = {0};
    const char *r;
    buf_add(&b, "'");
    for (; *s; s++)
    {
        if (*s == '\'')
            buf_add(&b, "''");
        else if (*s == '\n')
            buf_add(&b, "'#10'");
        else if (*s == '\r')
            buf_add(&b, "'#13'");
        else if (*s == '\t')
            buf_add(&b, "'#9'");
        else
            buf_addn(&b, s, 1);
    }
    buf_add(&b, "'");
    r = ar_strdup(np, b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* The .xfm's text as C string literals, a line each */
static void i_ctext(Buf *o, const char *s)
{
    buf_add(o, "    \"");
    for (; *s; s++)
    {
        if (*s == '\r')
            continue;
        if (*s == '\n')
        {
            buf_add(o, "\\n\"");
            if (s[1] != '\0')
                buf_add(o, "\n    \"");
            else
                return;
        }
        else if (*s == '"' || *s == '\\')
        {
            char e[3] = {'\\', *s, 0};
            buf_add(o, e);
        }
        else if (*s == '\t')
            buf_add(o, "\\t");
        else if (*s == '?')
            buf_add(o, "\\?");
        else
            buf_addn(o, s, 1);
    }
    buf_add(o, "\"");
}

/*---------------------------------------------------------------------------*/

/* The event (NC_EV_) of a form designer's word, -1 none */
static int i_evid(const char *word)
{
    if (strcmp(word, "click") == 0 || strcmp(word, "select") == 0)
        return NC_EV_CLICK;
    if (strcmp(word, "change") == 0 || strcmp(word, "moved") == 0)
        return NC_EV_CHANGE;
    if (strcmp(word, "focus") == 0)
        return NC_EV_GOTFOCUS;
    return -1;
}

/*---------------------------------------------------------------------------*/

/* The event property of a form designer's word for a component, NULL: none */
static const char *i_evprop(const NComp *comp, const char *word)
{
    int id = i_evid(word);
    const NCEvent *e = NULL;
    if (comp == NULL || id < 0)
        return NULL;
    /* Delphi's TUpDown: its OnClick tells which arrow (ComCtrls) */
    if (strcmp(comp->nform, "updown") == 0 && id == NC_EV_CLICK)
        return "OnClick";
    e = ncomp_event(comp, (uint32_t)id);
    return e != NULL ? e->name : NULL;
}

/*---------------------------------------------------------------------------*/

/* Whether a class of gxPascal's units has an event of that name: a property that holds a method */
static int i_classevent(NPascal *np, Type *cls, const char *prop)
{
    Sym *s = cls != NULL ? class_find(cls, np_lower(np, prop)) : NULL;
    return s != NULL && s->k == SK_PROPERTY && s->visibility != 1 && s->visibility != 2 && s->ty != NULL && s->ty->k == T_PROC && s->ty->ofobject;
}

/* Whether gxPascal binds an event property of a component: its descriptor's, or its class's */
static int i_hasevent(NPascal *np, const FCtl *c, Type *cls, const char *prop)
{
    uint32_t k;
    if (i_classevent(np, cls, prop))
        return 1;
    if (c->comp == NULL)
        return 0;
    if (c->kind == NC_KIND_TIMER && strcmp(prop, "OnTimer") == 0)
        return 1;
    if (strcmp(c->comp->nform, "updown") == 0 && strcmp(prop, "OnClick") == 0)
        return 1;
    if (c->comp->kind == NC_KIND_VIEW && !ncomp_drawn(c->comp) && strcmp(prop, "OnPaint") == 0)
        return 1;
    for (k = 0; k < c->comp->nevents; k++)
    {
        if (strcmp(c->comp->events[k].name, prop) == 0)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* The class's method of that name, or NULL */
static Sym *i_method(Type *cls, NPascal *np, const char *name)
{
    Sym *m = class_find(cls, np_lower(np, name));
    return m != NULL && m->k == SK_PROC ? m : NULL;
}

/*---------------------------------------------------------------------------*/

static void i_adduse(NPascal *np, Vec *uses, const char *name)
{
    int i;
    for (i = 0; i < uses->n; i++)
    {
        if (np_eq(uses->p[i], name))
            return;
    }
    vec_push(np, uses, (void *)name);
}

/*---------------------------------------------------------------------------*/

/* The base name of a path, without its extension */
static const char *i_basename(NPascal *np, const char *path)
{
    const char *b = path + strlen(path), *dot = NULL;
    while (b > path && b[-1] != '/' && b[-1] != '\\')
        b--;
    dot = strrchr(b, '.');
    return dot != NULL ? ar_strndup(np, b, (size_t)(dot - b)) : ar_strdup(np, b);
}

/*---------------------------------------------------------------------------*/

static Out *i_out(NPascal *np, const char *name)
{
    Out *o = ar_alloc(np, sizeof(Out));
    o->name = name;
    vec_push(np, &np->outs, o);
    return o;
}

/*---------------------------------------------------------------------------*/

/* <Unit>.nf.c: the .xfm's text, the form's table of components (gxrt.h's GxCtlDef), by their names, and its maker */
static void i_glue(NPascal *np, Unit *u, Scan *s, const char *source)
{
    Out *o = i_out(np, ar_printf(np, "%s.nf.c", u->cname));
    Buf tab = {0};
    int i;
    buf_printf(&o->text, "/* %s.nf.c: the form of %s for gxPascal, by gxpascal */\n\n", u->cname, source);
    buf_add(&o->text, "#include <gxrt/gxrt.h>\n#include <stddef.h>\n\nstatic const char i_XFM[] =\n");
    i_ctext(&o->text, s->text);
    buf_add(&o->text, ";\n");
    for (i = 0; i < s->ctls.n; i++)
    {
        FCtl *c = s->ctls.p[i];
        buf_printf(&tab, "%s    {\"%s\", %d, 0, NULL, 0, %d, 0, %d, %d, 0, NULL, NULL, 0, 0, 0, 0, 0, 0, NULL, \"%s\", 0, NULL}", i > 0 ? ",\n" : "",
                   c->name, c->kind, !c->disabled, c->interval, c->index - 1, c->comp != NULL ? c->comp->nform : "");
    }
    if (s->ctls.n > 0)
        buf_printf(&o->text, "\nstatic const GxCtlDef i_CTL[] = {\n%s};\n", tab.p);
    buf_free(&tab);
    buf_printf(&o->text, "\nvoid *%s__nform(void **nf, void **menubar, const void **defs);\n\n", u->cname);
    buf_printf(&o->text, "void *%s__nform(void **nf, void **menubar, const void **defs)\n{\n", u->cname);
    buf_printf(&o->text, "    *nf = NULL;\n    *menubar = NULL;\n    *defs = %s;\n    return gx_form_xfm(i_XFM);\n}\n", s->ctls.n > 0 ? "i_CTL" : "NULL");
}

/*---------------------------------------------------------------------------*/

/* The class of a field, or NULL (with a message) when it cannot hold the component's objects;
 * *made: the class the object is (the field's, or the component's when the field's is one it comes from) */
static Type *i_fieldclass(NPascal *np, FCtl *c, Sym *f, Type *compcls, int *isarray, int64_t *lo, Type **made)
{
    Type *t = f->ty;
    *isarray = 0;
    if (c->index > 0)
    {
        if (t == NULL || t->k != T_ARRAY)
        {
            np_error(np, c->pos, "'%s' is a control array in the .xfm: its field must be an array", c->name);
            return NULL;
        }
        *isarray = 1;
        *lo = t->lo;
        t = t->base;
    }
    if (t != NULL && t->k == T_CLASS && class_descends(t, compcls))
    {
        *made = t;
        return t;
    }
    if (t != NULL && t->k == T_CLASS && class_descends(compcls, t))
    {
        *made = compcls;
        return t;
    }
    np_error(np, c->pos, "'%s' is a %s in the .xfm: its field must be a %s (or of a class from it)", c->name, c->cls, compcls->tsym != NULL ? compcls->tsym->name : "control");
    return NULL;
}

/*---------------------------------------------------------------------------*/

static Type *i_unitclass(NPascal *np, const char *unit, const char *name, Pos pos, const char *from)
{
    Unit *v = np_unit(np, unit, pos, from);
    Sym *s = v != NULL ? scope_find(v->iface, np_lower(np, name)) : NULL;
    return s != NULL && s->k == SK_TYPE ? s->ty : NULL;
}

/*---------------------------------------------------------------------------*/

/* A class's name as the binder writes it: Unit.TName when it is not the component's own */
static const char *i_classname(NPascal *np, Type *t, Vec *uses)
{
    if (t->tsym == NULL)
        return "TNCComponent";
    if (t->unit != NULL)
    {
        i_adduse(np, uses, t->unit->name);
        return ar_printf(np, "%s.%s", t->unit->name, t->tsym->name);
    }
    return t->tsym->name;
}

/*---------------------------------------------------------------------------*/

/* The binder unit of u's form */
static void i_binder(NPascal *np, Unit *u)
{
    Scan s;
    G g;
    char *path = NULL, *text;
    uint32_t size = 0;
    const char *file = u->nform, *cls;
    char *fname;
    Sym *cs;
    Type *ct, *tform;
    Vec uses = {0};
    Buf ub = {0};
    int i, j;
    LineMap *map;
    Unit *bu;
    static const char *const formevents[][2] = {{"FormCreate", "OnCreate"}, {"FormShow", "OnShow"}, {"FormHide", "OnHide"}, {"FormClose", "OnClose"}, {"FormCloseQuery", "OnCloseQuery"}, {"FormDestroy", "OnDestroy"},
                                                {"FormPaint", "OnPaint"}, {"FormClick", "OnClick"}, {"FormDblClick", "OnDblClick"}, {"FormMouseDown", "OnMouseDown"},
                                                {"FormMouseMove", "OnMouseMove"}, {"FormMouseUp", "OnMouseUp"}, {"FormKeyDown", "OnKeyDown"}, {"FormKeyUp", "OnKeyUp"},
                                                {"FormKeyPress", "OnKeyPress"}, {"FormLanguageChange", "OnLanguageChange"}, {"FormResize", "OnResize"}};

    u->nformdone = 1;
    /* '*': the unit's own file name */
    if (file[0] == '*')
        fname = ar_printf(np, "%s%s", i_basename(np, u->path), file + 1);
    else
        fname = ar_strdup(np, file);
    text = np->load != NULL ? np->load(np->loaduser, fname, 1, u->path, &path, &size) : NULL;
    if (text == NULL)
    {
        np_error(np, u->nformpos, "cannot find the form's file '%s'", fname);
        return;
    }
    memset(&s, 0, sizeof(s));
    s.np = np;
    s.path = ar_strdup(np, path);
    free(path);
    if (!i_scan(&s, text, size))
    {
        free(text);
        return;
    }
    free(text);

    /* the class: the .xfm's (object Form1: TForm1), from TForm */
    cls = s.formclass;
    cs = scope_find(u->iface, np_lower(np, cls));
    if (cs == NULL)
        cs = scope_find(u->impl, np_lower(np, cls));
    if (cs == NULL && np_eq(cls, "TForm"))
    {
        /* object Form1: TForm (a form of gxBasic's): the unit's T<name> */
        cls = ar_printf(np, "T%s", s.formname);
        cs = scope_find(u->iface, np_lower(np, cls));
        if (cs == NULL)
            cs = scope_find(u->impl, np_lower(np, cls));
    }
    if (cs == NULL || cs->k != SK_TYPE || cs->ty == NULL || cs->ty->k != T_CLASS)
    {
        np_error(np, s.formpos, "the form '%s' needs a class '%s' in this unit", s.formname, cls);
        return;
    }
    ct = cs->ty;
    cls = cs->name;
    tform = i_unitclass(np, "Forms", "TForm", u->nformpos, u->path);
    if (tform == NULL)
        return;
    if (!class_descends(ct, tform))
    {
        np_error(np, s.formpos, "the form's class '%s' must come from TForm", cls);
        return;
    }

    /* the binder unit's uses: Controls, Forms, the components' units, the form's unit and what it uses */
    i_adduse(np, &uses, "Classes");
    i_adduse(np, &uses, "Controls");
    i_adduse(np, &uses, "Forms");
    for (i = 0; i < s.ctls.n; i++)
    {
        FCtl *c = s.ctls.p[i];
        if (c->comp != NULL && c->comp->unit != NULL)
            i_adduse(np, &uses, c->comp->unit);
    }
    for (i = 0; i < u->nifaceuses; i++)
    {
        Unit *v = u->uses.p[i];
        if (v != np->sysunit)
            i_adduse(np, &uses, v->name);
    }
    i_adduse(np, &uses, u->name);

    memset(&g, 0, sizeof(g));
    g.np = np;
    g.where = s.formpos;
    g.line = 1;
    for (i = 0; i < uses.n; i++)
        buf_printf(&ub, "%s%s", i > 0 ? ", " : "", (const char *)uses.p[i]);
    i_line(&g, NULL, "unit %s__Form;", u->name);
    i_line(&g, NULL, "{ %s's form, bound to %s by gxpascal }", u->name, s.path);
    i_line(&g, NULL, "interface");
    i_line(&g, NULL, "implementation");
    i_line(&g, NULL, "uses %s;", ub.p);
    buf_free(&ub);
    i_line(&g, NULL, "function _NPMake(var NF, MenuBar, Defs: Pointer): Pointer; external name '%s__nform';", u->cname);
    i_line(&g, NULL, "procedure _NPBind(AForm: TForm);");
    i_line(&g, NULL, "var");
    i_line(&g, NULL, "  F: %s;", cls);
    i_line(&g, NULL, "  NF, M, D, L: Pointer;");
    i_line(&g, NULL, "  X: TNCComponent;");
    i_line(&g, NULL, "begin");
    i_line(&g, NULL, "  F := %s(AForm);", cls);
    i_line(&g, NULL, "  NF := nil;");
    i_line(&g, NULL, "  M := nil;");
    i_line(&g, NULL, "  D := nil;");
    i_line(&g, NULL, "  L := _NPMake(NF, M, D);");
    i_line(&g, NULL, "  F.NPSetLayout(L, M, NF, D, %s);", i_quote(np, s.title != NULL ? s.title : ""));
    for (i = 0; i < s.ctls.n; i++)
    {
        FCtl *c = s.ctls.p[i];
        Type *kt = c->comp != NULL && c->comp->unit != NULL ? i_unitclass(np, c->comp->unit, c->comp->name, c->pos, u->path) : NULL;
        Type *made = kt;
        Sym *f = class_find(ct, np_lower(np, c->name));
        const char *target = NULL, *cname = c->name, *madename, *kname;
        int isarray = 0;
        int64_t lo = 0;
        if (kt == NULL)
        {
            np_error(np, c->pos, "gxPascal has no class for the .xfm's %s '%s'", c->cls, c->name);
            continue;
        }
        if (f != NULL && f->k != SK_FIELD)
        {
            np_error(np, c->pos, "'%s' of the .xfm is not a field of %s", c->name, cls);
            continue;
        }
        if (f != NULL)
        {
            Type *ft = i_fieldclass(np, c, f, kt, &isarray, &lo, &made);
            if (ft == NULL)
                continue;
            target = isarray ? ar_printf(np, "F.%s[%lld]", f->name, (long long)(lo + c->index - 1)) : ar_printf(np, "F.%s", f->name);
            /* the component's Name: the field's, as the code spells it */
            cname = isarray ? ar_printf(np, "%s%d", f->name, c->index - 1) : f->name;
            madename = i_classname(np, made, &uses);
            kname = i_classname(np, ft, &uses);
        }
        else
        {
            madename = i_classname(np, made, &uses);
            kname = madename;
        }
        i_line(&g, &c->pos, "  X := F.NPAdd(%s, %d, %s);", madename, i, i_quote(np, c->index > 0 && cname == c->name ? ar_printf(np, "%s%d", c->name, c->index - 1) : cname));
        if (target != NULL)
            i_line(&g, &c->pos, "  %s := %s(X);", target, kname);
        /* the .xfm's OnXxx = Method */
        for (j = 0; j < c->nev; j++)
        {
            FEvent *e = &c->ev[j];
            Sym *m;
            if (!i_hasevent(np, c, kt, e->prop))
            {
                np_error(np, e->pos, "gxPascal has no '%s' event for a %s yet", e->prop, c->cls);
                continue;
            }
            m = i_method(ct, np, e->handler);
            if (m == NULL)
            {
                np_error(np, e->pos, "%s has no method '%s'", cls, e->handler);
                continue;
            }
            i_line(&g, &e->pos, "  %s(X).%s := F.%s;", madename, e->prop, m->name);
        }
        /* the events the .xfm does not name: <name><Event> (<name>Timer, paintPaint, boardMouseDown), as
         * Delphi's IDE names their handlers */
        if (c->comp != NULL)
        {
            uint32_t k, n = c->comp->nevents;
            for (k = 0; k <= n + 1; k++)
            {
                const char *prop = NULL;
                Sym *m;
                int bound = 0;
                if (k < n)
                {
                    const NCEvent *ev = &c->comp->events[k];
                    if (ev->id == NC_EV_CLICK || ev->id == NC_EV_CHANGE || ev->id == NC_EV_GOTFOCUS)
                        continue;
                    prop = ev->name;
                }
                else if (k == n && c->comp->kind == NC_KIND_VIEW && !ncomp_drawn(c->comp))
                    prop = "OnPaint"; /* a paint box's own */
                else if (k == n + 1 && c->kind == NC_KIND_TIMER)
                    prop = "OnTimer";
                if (prop == NULL)
                    continue;
                for (j = 0; j < c->nev; j++)
                {
                    if (strcmp(c->ev[j].prop, prop) == 0)
                        bound = 1;
                }
                if (k < n && c->kind == NC_KIND_TIMER && strcmp(prop, "OnTimer") == 0)
                    continue; /* (k == n + 1's) */
                m = bound ? NULL : i_method(ct, np, ar_printf(np, "%s%s", c->name, prop + 2));
                if (m != NULL)
                {
                    i_line(&g, &c->pos, "  %s(X).%s := F.%s;", madename, prop, m->name);
                    if (k == n + 1)
                        break;
                }
            }
        }
    }
    /* the form's own: the .xfm's OnCreate = FormCreate ..., then Delphi's IDE's names for the rest */
    for (j = 0; j < s.nfev; j++)
    {
        FEvent *e = &s.fev[j];
        Sym *m;
        int known = 0;
        for (i = 0; i < (int)(sizeof(formevents) / sizeof(formevents[0])); i++)
            known |= strcmp(formevents[i][1], e->prop) == 0;
        if (!known && !i_classevent(np, tform, e->prop))
        {
            np_error(np, e->pos, "gxPascal has no '%s' event for a form yet", e->prop);
            continue;
        }
        m = i_method(ct, np, e->handler);
        if (m == NULL)
        {
            np_error(np, e->pos, "%s has no method '%s'", cls, e->handler);
            continue;
        }
        i_line(&g, &e->pos, "  F.%s := F.%s;", e->prop, m->name);
    }
    for (i = 0; i < (int)(sizeof(formevents) / sizeof(formevents[0])); i++)
    {
        Sym *m = i_method(ct, np, formevents[i][0]);
        int bound = 0;
        for (j = 0; j < s.nfev; j++)
            bound |= strcmp(s.fev[j].prop, formevents[i][1]) == 0;
        if (m != NULL && !bound)
            i_line(&g, &m->pos, "  F.%s := F.%s;", formevents[i][1], m->name);
    }
    i_line(&g, NULL, "end;");
    i_line(&g, NULL, "initialization");
    i_line(&g, NULL, "  RegisterFormBinder(%s, @_NPBind);", cls);
    i_line(&g, NULL, "end.");
    if (np->nerrors > 0)
    {
        buf_free(&g.text);
        return;
    }
    /* units a class needed, added after the uses line was written */
    if (uses.n > 0)
    {
        Buf all = {0}, fixed = {0};
        const char *p = strstr(g.text.p, "\nuses ");
        const char *e = p != NULL ? strchr(p + 1, '\n') : NULL;
        for (i = 0; i < uses.n; i++)
            buf_printf(&all, "%s%s", i > 0 ? ", " : "", (const char *)uses.p[i]);
        if (p != NULL && e != NULL)
        {
            buf_addn(&fixed, g.text.p, (size_t)(p - g.text.p));
            buf_printf(&fixed, "\nuses %s;", all.p);
            buf_add(&fixed, e);
            buf_free(&g.text);
            g.text = fixed;
        }
        buf_free(&all);
    }

    map = ar_alloc(np, sizeof(LineMap));
    map->n = g.map.n;
    map->pos = ar_alloc(np, sizeof(Pos) * (size_t)(g.map.n > 0 ? g.map.n : 1));
    for (i = 0; i < g.map.n; i++)
        map->pos[i] = *(Pos *)g.map.p[i];
    i_glue(np, u, &s, i_basename(np, s.path));
    bu = np_unit_text(np, ar_printf(np, "%s__Form", u->name), s.path, g.text.p, (uint32_t)g.text.len, map);
    buf_free(&g.text);
    if (bu != NULL && np->program != NULL)
        vec_push(np, &np->program->uses, bu);
}

/*---------------------------------------------------------------------------*/

int np_forms(NPascal *np)
{
    int i, made = 0;
    for (i = 0; i < np->units.n; i++)
    {
        Unit *u = np->units.p[i];
        if (u->nform != NULL && !u->nformdone && u->state == U_DONE)
        {
            i_binder(np, u);
            made = 1;
        }
    }
    return made;
}

/*---------------------------------------------------------------------------*/

/* The component of a form designer's word (or of a kind, when the word says none) */
static const NComp *i_formcomp_of(uint32_t kind, const char *comp)
{
    const NComp *c = comp != NULL ? ncomp_find(comp) : NULL;
    return c != NULL ? c : ncomp_of_kind(kind);
}

/*---------------------------------------------------------------------------*/

const char *npascal_form_class(uint32_t kind, const char *comp)
{
    const NComp *c = i_formcomp_of(kind, comp);
    if (c == NULL || kind == 0 || (c->kind == NC_KIND_LAYOUT && strcmp(c->nform, "layout") == 0))
        return NULL;
    return c->name;
}

/*---------------------------------------------------------------------------*/

const char *npascal_form_event(uint32_t kind, const char *comp, const char *event)
{
    return event != NULL ? i_evprop(i_formcomp_of(kind, comp), event) : NULL;
}

/*---------------------------------------------------------------------------*/

const char *npascal_form_params(uint32_t kind, const char *comp, const char *event)
{
    const NComp *c = i_formcomp_of(kind, comp);
    int id = event != NULL ? i_evid(event) : -1;
    const NCEvent *e = c != NULL && id >= 0 ? ncomp_event(c, (uint32_t)id) : NULL;
    /* TUpDown's OnClick: TUDClickEvent */
    if (c != NULL && strcmp(c->nform, "updown") == 0 && id == NC_EV_CLICK)
        return "(Sender: TObject; Button: TUDBtnType)";
    if (e != NULL && e->id == NC_EV_KEYPRESS)
        return "(Sender: TObject; var Key: Char)";
    if (e != NULL && (e->id == NC_EV_MOUSEDOWN || e->id == NC_EV_MOUSEUP))
        return "(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer)";
    if (e != NULL && e->id == NC_EV_MOUSEMOVE)
        return "(Sender: TObject; Shift: TShiftState; X, Y: Integer)";
    return "(Sender: TObject)";
}
