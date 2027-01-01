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
 * not, nor a main menu (its items are). A tab sheet's controls are the form's.
 *
 * A class the descriptors do not have is one of the units' (TDBGrid, TDataSource, TSQLQuery, the program's own):
 *   - one that comes from a component's class (TDBEdit from TEdit): AESXCL makes that component, so the text the program
 *     carries says TEdit; the properties the class adds (DataField) are set by the binder, in Pascal;
 *   - another (a TComponent): the binder makes it, and sets all of it; it is not in the program's text.
 * The binder makes them all first, then sets their properties, then those that name other components, then each is
 * Loaded, as Delphi's streaming does.
 *
 * (A13) A .xfm of a TFrame's class is bound the same way, its controls made in the frame's own (npg_frame), and a
 * TDataModule's, whose components a form never shown has. A frame on a form is one of the units' classes, a TPanel for
 * AESXCL; its "inherited" controls are the frame's own, and what the form's file says of them is set after (Over). An
 * action list's TActions are objects of the binder's, linked to what names them as its Action.
 *
 * A form whose class comes from another form's (TBaseForm's descendant, "inherited EditForm: TEditForm"): Delphi reads
 * the ancestor's form file first, then its own over it. Here the two are made one when the program is compiled
 * (i_whole): the ancestor's objects with what the form's own file says of them, then those it adds, bound as one form
 * of the last class -- so a handler of the ancestor's file that the class has anew is the class's own, and each event
 * comes once. Frames and data modules likewise. Places in messages are those of the file that has the line (FSrc).
 */

#include <ctype.h>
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
    XfmObj *o;         /* a class of the units': its object; NULL one of the descriptors' */
    struct _fctl_t *in; /* the one of those it is in (a dataset's field, a list's action) */
    XfmObj *src;       /* its object */
    int action;        /* an action list's */
    int frame;         /* a TFrame's */
    Type *own;         /* its class, found by the binder */
    Type *upto;        /* the class of the component it comes from, NULL none */
    const char *expr;  /* what the binder calls it */
};

/* What a form's file says of a control of a frame on it */
typedef struct _over_t Over;
struct _over_t
{
    FCtl *frame;
    struct _over_t *up;  /* the one it is in, NULL the frame */
    XfmObj *o;
    Pos pos;
    const char *expr;    /* the binder's */
    Type *ty;
    const char *owner;   /* what has it as a component, and that one's class */
    Type *ownerty;
};

/* A form's file: its own, then its ancestors' */
typedef struct _fsrc_t FSrc;
struct _fsrc_t
{
    Unit *u;
    const char *path;
    const char *text;
    const char *root;    /* its form's name */
};

/* What a .xfm is of */
enum { ROOT_FORM, ROOT_FRAME, ROOT_MODULE };

typedef struct _scan_t Scan;
struct _scan_t
{
    NPascal *np;
    const char *path;
    const char *text;    /* the whole form's, for AESXCL */
    Vec srcs;            /* FSrc *: the files it is from */
    int ok;
    const char *formname;
    const char *formclass;
    const char *title;
    Pos formpos;
    FEvent fev[16];      /* the form's own OnXxx */
    int nfev;
    Vec ctls;            /* FCtl * */
    XfmObj *root;
    FCtl *in;            /* the units' object whose objects are being read */
    Vec overs;           /* Over * */
    int kind;            /* ROOT_ */
    const char *add;     /* the call that makes a component, to its class */
};

/*---------------------------------------------------------------------------*/

static const char *i_nextline(const char *p)
{
    while (*p && *p != '\n')
        p++;
    return *p == '\n' ? p + 1 : p;
}

/* A line that starts an object ("object <name>: <class>", inherited, inline): at its name; NULL another line */
static const char *i_objstart(const char *t)
{
    while (*t == ' ' || *t == '\t')
        t++;
    if (strncmp(t, "object ", 7) == 0 || strncmp(t, "inline ", 7) == 0)
        t += 7;
    else if (strncmp(t, "inherited ", 10) == 0)
        t += 10;
    else
        return NULL;
    while (*t == ' ')
        t++;
    return t;
}

/* The line of a file where the object of that name starts */
static int i_objline(const FSrc *f, const char *name, Pos *pos)
{
    const char *p;
    size_t n = strlen(name);
    int line = 1;
    for (p = f->text; *p; p = i_nextline(p), line++)
    {
        const char *w = i_objstart(p);
        if (w != NULL && strncmp(w, name, n) == 0 && (w[n] == ':' || w[n] == ' '))
        {
            pos->file = f->path;
            pos->line = line;
            pos->col = (int)(w - p) + 1;
            return 1;
        }
    }
    return 0;
}

/* Where an object starts: in the form's own file, else in the ancestor's that has it */
static Pos i_objpos(Scan *s, const char *name)
{
    Pos pos = {s->path, 1, 1};
    int i;
    for (i = 0; i < s->srcs.n && !i_objline(s->srcs.p[i], name, &pos); i++)
        ;
    return pos;
}

/* Where an object's property is (from: its object): the first line from there that starts with "<prop> =", before the next
 * object's; none, the ancestor's file has it */
static Pos i_proppos(Scan *s, Pos from, const char *prop)
{
    Pos at = from;
    size_t n = strlen(prop);
    int i;
    for (i = 0; i < s->srcs.n && strcmp(((FSrc *)s->srcs.p[i])->path, from.file) != 0; i++)
        ;
    for (; i < s->srcs.n; i++)
    {
        const FSrc *f = s->srcs.p[i], *up;
        const char *p = f->text, *name;
        Pos pos = at;
        int line;
        for (line = 1; line < at.line && *p; line++)
            p = i_nextline(p);
        name = i_objstart(p);
        for (p = i_nextline(p), line++; *p && i_objstart(p) == NULL; p = i_nextline(p), line++)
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
        if (name == NULL)
            break;
        name = ar_strndup(s->np, name, strcspn(name, ": \r\n"));
        for (up = NULL; i + 1 < s->srcs.n; i++)
        {
            up = s->srcs.p[i + 1];
            if (i_objline(up, strcmp(name, f->root) == 0 ? up->root : name, &at))
                break;
            up = NULL;
        }
        if (up == NULL)
            break;
    }
    return from;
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
    c->src = (XfmObj *)o;
    c->disabled = !xfm_bool(o, "Enabled", 1);
    if (kind == NC_KIND_TIMER)
        c->interval = xfm_int(o, "Interval", 1000);
    c->nev = i_events(s, o, c->pos, c->ev, 16);
    vec_push(s->np, &s->ctls, c);
    return c;
}

/*---------------------------------------------------------------------------*/

static void i_kids(Scan *s, const XfmObj *o);
static void i_object(Scan *s, const XfmObj *o);
static const char *i_basename(NPascal *np, const char *path);

/* A menu's items: each named one a component of the form */
static void i_menu(Scan *s, const XfmObj *o)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
    {
        const XfmObj *k = o->kids[i];
        if (k->name[0] != '\0')
            i_ctl(s, k, NC_KIND_MENUITEM, ncomp_of_kind(NC_KIND_MENUITEM));
        i_menu(s, k);
    }
}

/* A control of a frame's, as the form's file has it, and those in it (one the form adds is the form's) */
static void i_over(Scan *s, XfmObj *o, FCtl *frame, Over *up)
{
    Over *v = ar_alloc(s->np, sizeof(Over));
    int i;
    memset(v, 0, sizeof(*v));
    v->frame = frame, v->up = up, v->o = o;
    v->pos = i_objpos(s, o->name);
    vec_push(s->np, &s->overs, v);
    for (i = 0; i < o->nkids; ++i)
    {
        if (o->kids[i]->inherited == 1)
            i_over(s, o->kids[i], frame, v);
        else
            i_object(s, o->kids[i]);
    }
}

/* The units' classes with no descriptor that are AESXCL's own components: a tool button (bound with TSpeedButton's
 * events), a page (TPanel's), a code editor (TMemo's) */
static const NComp *i_comctl(const char *cls)
{
    static NComp made[3];
    static const char *const names[3][3] = {
        {"TToolButton", "TSpeedButton", "ComCtrls"}, {"TTabSheet", "TPanel", "ComCtrls"}, {"TCodeEdit", "TMemo", "CodeEdit"}};
    int is = 0;
    NComp *c;
    const NComp *like;
    while (is < 3 && strcmp(cls, names[is][0]) != 0)
        ++is;
    if (is == 3)
        return NULL;
    c = &made[is];
    like = ncomp_find(names[is][1]);
    if (like == NULL)
        return NULL;
    *c = *like;
    c->name = names[is][0];
    c->unit = names[is][2];
    c->nevents = 0;                         /* (its class's: i_classevent) */
    return c;
}

static void i_object(Scan *s, const XfmObj *o)
{
    const NComp *comp = ncomp_find(o->cls);
    if (comp == NULL && o->name[0] != '\0')
        comp = i_comctl(o->cls);
    if (o->inherited == 1 && s->in != NULL)
    {
        i_over(s, (XfmObj *)o, s->in, NULL);
        return;
    }
    if (strcmp(o->cls, "TMainMenu") == 0)
    {
        if (o->name[0] != '\0')
            i_ctl(s, o, NC_KIND_NONVISUAL, ncomp_find("TPopupMenu"));   /* (Menus' TMainMenu: i_compname) */
        i_menu(s, o);
        return;
    }
    if (comp == NULL && o->name[0] != '\0')
    {
        /* a class of the units' (i_ownclass finds it) */
        FCtl *was = s->in, *c = i_ctl(s, o, NC_KIND_NONVISUAL, NULL);
        c->o = (XfmObj *)o;
        c->in = was;
        s->in = c;
        i_kids(s, o);
        s->in = was;
        return;
    }
    if (comp == NULL || o->name[0] == '\0' || (comp->kind == NC_KIND_LAYOUT && strcmp(comp->nform, "layout") == 0))
    {
        /* a tab sheet without a name, a plain layout: its controls are the form's */
        i_kids(s, o);
        return;
    }
    if (comp->kind == NC_KIND_NONVISUAL)
    {
        FCtl *list = i_ctl(s, o, NC_KIND_NONVISUAL, comp);
        int i;
        if (strcmp(comp->name, "TActionList") != 0)
            i_menu(s, o); /* (a popup menu's items) */
        for (i = 0; i < o->nkids && strcmp(comp->name, "TActionList") == 0; i++)
            if (o->kids[i]->name[0] != '\0')
            {
                FCtl *c = i_ctl(s, o->kids[i], NC_KIND_NONVISUAL, NULL);
                c->o = o->kids[i];
                c->in = list;
                c->action = 1;
            }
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

/* A unit's form file, read, its place among the form's; NULL: it cannot be (told, but for an ancestor's: its own unit's
 * binder tells) */
static XfmObj *i_load(Scan *s, Unit *u)
{
    NPascal *np = s->np;
    int first = s->srcs.n == 0;
    char err[256] = "", *path = NULL, *text;
    uint32_t size = 0;
    /* '*': the unit's own file name */
    const char *fname = u->nform[0] == '*' ? ar_printf(np, "%s%s", i_basename(np, u->path), u->nform + 1) : u->nform;
    FSrc *f = ar_alloc(np, sizeof(FSrc));
    XfmObj *root;
    text = np->load != NULL ? np->load(np->loaduser, fname, 1, u->path, &path, &size) : NULL;
    if (text == NULL)
    {
        if (first)
            np_error(np, u->nformpos, "cannot find the form's file '%s'", fname);
        return NULL;
    }
    f->u = u;
    f->path = ar_strdup(np, path);
    f->text = ar_strndup(np, text, size);
    free(path);
    free(text);
    root = xfm_read(f->text, err, sizeof(err));
    if (root == NULL)
    {
        Pos pos = {f->path, 1, 1};
        const char *l = strstr(err, "line ");
        if (l != NULL)
            pos.line = atoi(l + 5) > 0 ? atoi(l + 5) : 1;
        if (first)
            np_error(np, pos, "%s", err[0] != '\0' ? err : "not a form");
        return NULL;
    }
    f->root = ar_strdup(np, root->name);
    if (first)
        s->path = f->path, s->text = f->text;
    vec_push(np, &s->srcs, f);
    return root;
}

/*---------------------------------------------------------------------------*/

/* Whether a form file's form is of that class: "object Form1: TForm" (gxBasic's) is of TForm1 */
static int i_isform(NPascal *np, const XfmObj *root, const char *cls)
{
    return np_eq(root->cls, cls) || (np_eq(root->cls, "TForm") && np_eq(ar_printf(np, "T%s", root->name), cls));
}

/* The places ("inherited Button1: TButton [2]") of a file's objects, in their order: -1 none */
static void i_places(Scan *s, const FSrc *f, Vec *at)
{
    const char *p;
    for (p = f->text; *p; p = i_nextline(p))
    {
        const char *w = i_objstart(p), *e = i_nextline(p), *b;
        int *n;
        if (w == NULL)
            continue;
        n = ar_alloc(s->np, sizeof(int));
        *n = -1;
        for (b = w; b < e && *b != '['; b++)
            ;
        if (b < e && b[1] >= '0' && b[1] <= '9')
            *n = atoi(b + 1);
        vec_push(s->np, at, n);
    }
}

/* Whether a component may be a frame, whose controls its own file has: what the form's says of them stays with it */
static int i_mayframe(const XfmObj *o)
{
    return o->inherited == 2 || (ncomp_find(o->cls) == NULL && i_comctl(o->cls) == NULL && strcmp(o->cls, "TMainMenu") != 0);
}

/* The component of that name in a form, none of a frame's */
static XfmObj *i_inform(XfmObj *o, const char *name)
{
    int i;
    for (i = 0; i < o->nkids; i++)
    {
        XfmObj *k = o->kids[i];
        if (np_eq(k->name, name))
            return k;
        k = i_mayframe(k) ? NULL : i_inform(k, name);
        if (k != NULL)
            return k;
    }
    return NULL;
}

/* What an object's own file says, over what its ancestor's does. n: the object's number in its file */
static void i_merge(Scan *s, XfmObj *form, XfmObj *into, const XfmObj *own, const Vec *places, int *n, int frame, const char *was)
{
    /* two names of one thing: the later says it */
    static const char *const twins[][2] = {{"Width", "ClientWidth"}, {"Height", "ClientHeight"}, {"Font.Height", "Font.Size"}};
    size_t t;
    int i;
    (*n)++;
    for (i = 0; i < own->nprops; i++)
    {
        for (t = 0; t < sizeof(twins) / sizeof(twins[0]); t++)
        {
            if (np_eq(own->props[i].name, twins[t][0]))
                xfm_set(into, twins[t][1], NULL);
            else if (np_eq(own->props[i].name, twins[t][1]))
                xfm_set(into, twins[t][0], NULL);
        }
        xfm_set(into, own->props[i].name, own->props[i].value);
    }
    frame |= into != form && i_mayframe(into);
    for (i = 0; i < own->nkids; i++)
    {
        const XfmObj *k = own->kids[i];
        const int *at = *n < places->n ? places->p[*n] : NULL;
        XfmObj *b = NULL;
        int j;
        for (j = 0; j < into->nkids && k->name[0] != '\0' && b == NULL; j++)
            if (np_eq(into->kids[j]->name, k->name))
                b = into->kids[j];
        if (b == NULL && !frame && k->name[0] != '\0')
            b = i_inform(form, k->name);
        if (b == NULL)
        {
            if (k->inherited == 1 && !frame)
            {
                np_error(s->np, i_objpos(s, k->name), "'%s' is inherited, but the form of %s has no such component", k->name, was);
                s->ok = 0;
            }
            b = xfm_new(k->cls, k->name);
            b->inherited = k->inherited;
            xfm_add(into, b, -1);
        }
        i_merge(s, form, b, k, places, n, frame, was);
        if (at != NULL && *at >= 0 && b->parent == into && xfm_index(b) != *at)
        {
            xfm_detach(b);
            xfm_add(into, b, *at);
        }
    }
}

/* A form's whole tree: its own file's over that of the nearest class its class comes from that has one, and so on up */
static XfmObj *i_whole(Scan *s, Unit *u, Type *cls, XfmObj *own)
{
    NPascal *np = s->np;
    const FSrc *mine = s->srcs.p[s->srcs.n - 1];
    Type *t;
    for (t = cls->parent; t != NULL; t = t->parent)
    {
        XfmObj *base;
        Vec places = {0};
        int n = 0, i, k;
        if (t->unit == NULL || t->unit == u || t->unit->nform == NULL || t->tsym == NULL)
            continue;
        base = i_load(s, t->unit);
        if (base == NULL)
            return own;
        if (!i_isform(np, base, t->tsym->name))
        {
            /* (its unit's form is another class's) */
            xfm_free(base);
            s->srcs.n--;
            continue;
        }
        base = i_whole(s, t->unit, t, base);
        i_places(s, mine, &places);
        i_merge(s, base, base, own, &places, &n, 0, t->tsym->name);
        for (i = 0; i < s->srcs.n; i++)
            for (k = 0; k < base->nprops; k++)
                if (np_eq(base->props[k].value, ((FSrc *)s->srcs.p[i])->root))       /* (the form itself) */
                    xfm_set(base, base->props[k].name, own->name);
        snprintf(base->name, sizeof(base->name), "%s", own->name);
        snprintf(base->cls, sizeof(base->cls), "%s", own->cls);
        base->inherited = 0;
        xfm_free(own);
        return base;
    }
    return own;
}

/*---------------------------------------------------------------------------*/

static int i_scan(Scan *s, XfmObj *root)
{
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
    s->root = root;
    i_kids(s, root);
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
    char *buf;
    int n;
    Pos *p = ar_alloc(g->np, sizeof(Pos));
    va_list ap;
    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    buf = ar_alloc(g->np, (size_t)n + 1);
    va_start(ap, fmt);
    vsnprintf(buf, (size_t)n + 1, fmt, ap);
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
    buf_printf(&o->text, "\n%svoid *%s__nform(void **nf, void **menubar, const void **defs);\n\n",
               s->kind == ROOT_FRAME ? "void *npg_frame(void **nf, const char *text);\n" : "", u->cname);
    buf_printf(&o->text, "void *%s__nform(void **nf, void **menubar, const void **defs)\n{\n", u->cname);
    if (s->kind == ROOT_FRAME)
        buf_printf(&o->text, "    *menubar = NULL;\n    *defs = %s;\n    return npg_frame(nf, i_XFM);\n}\n", s->ctls.n > 0 ? "i_CTL" : "NULL");
    else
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

/*===========================================================================*/
/* A component of the units' classes, which the descriptors do not have       */
/*===========================================================================*/

/* The component of the descriptors that a class of the units' comes from (TDBEdit's TEdit; TCustomEdit is TEdit's too; a
 * frame is a TPanel), and the class that is its; NULL none */
static const NComp *i_compof(NPascal *np, Type *t, Type **upto)
{
    for (; t != NULL; t = t->parent)
    {
        const char *n = t->tsym != NULL ? t->tsym->name : "";
        const NComp *k = np_eq(n, "TCustomFrame") ? ncomp_find("TPanel") : ncomp_find(n);
        if (k == NULL && strncmp(n, "TCustom", 7) == 0)
            k = ncomp_find(ar_printf(np, "T%s", n + 7));
        if (k != NULL && k->unit != NULL)
        {
            *upto = t;
            return k;
        }
    }
    return NULL;
}

/* The class a component has by its descriptor: Menus' TMainMenu has none */
static const char *i_compname(const FCtl *c)
{
    return strcmp(c->cls, "TMainMenu") == 0 ? "TMainMenu" : c->comp->name;
}

/* A list's OnExecute with a Sender alone: gxPascal's own (OnNotify), and its actions are the list's, by name */
static int i_onnotify(NPascal *np, Type *ct, const FCtl *c, const FEvent *e)
{
    Sym *m;
    if (strcmp(c->cls, "TActionList") != 0 || strcmp(e->prop, "OnExecute") != 0)
        return 0;
    m = i_method(ct, np, e->handler);
    return m != NULL && m->proc != NULL && m->proc->nparams == 1;
}

/* Its class (the field's, or one of that name in the units the form's uses), and the component's class it comes from.
 * 0: there is none (its controls stay the form's) */
static int i_ownclass(NPascal *np, Scan *sc, Unit *u, Type *ct, FCtl *c)
{
    Sym *f = class_find(ct, np_lower(np, c->name));
    Type *t = f != NULL && f->k == SK_FIELD ? f->ty : NULL;
    int i;
    if (t != NULL && t->k == T_ARRAY)
        t = t->base;
    if (c->action && f == NULL)
    {
        FEvent named = {"OnExecute", ar_printf(np, "%sExecute", c->in->name), c->pos};
        for (i = 0; i < c->in->nev; i++)
            if (strcmp(c->in->ev[i].prop, "OnExecute") == 0)
                named = c->in->ev[i];
        if (i_onnotify(np, ct, c->in, &named))
            return 0;
    }
    if (t == NULL || t->k != T_CLASS || t->tsym == NULL || !np_eq(t->tsym->name, c->cls))
    {
        /* a field of a class it comes from, or none */
        Type *found = NULL;
        int j;
        for (j = 0; j < sc->srcs.n && found == NULL; j++)     /* (an ancestor's unit knows its own) */
        {
            Unit *of = ((FSrc *)sc->srcs.p[j])->u;
            Sym *s = scope_find(of->iface, np_lower(np, c->cls));
            if (s != NULL && s->k == SK_TYPE && s->ty->k == T_CLASS)
                found = s->ty;
            for (i = of->uses.n - 1; i >= 0 && found == NULL; i--)
            {
                s = scope_find(((Unit *)of->uses.p[i])->iface, np_lower(np, c->cls));
                if (s != NULL && s->k == SK_TYPE && s->ty->k == T_CLASS)
                    found = s->ty;
            }
        }
        if (found != NULL && t != NULL && !(t->k == T_CLASS && class_descends(found, t)))
        {
            np_error(np, c->pos, "'%s' is a %s in the .xfm: its field must be a %s (or of a class it comes from)", c->name, c->cls, c->cls);
            return 0;
        }
        t = found;
    }
    if (t == NULL)
    {
        if (f != NULL)
            np_error(np, c->pos, "gxPascal has no class for the .xfm's %s '%s'", c->cls, c->name);
        return 0;
    }
    c->own = t;
    c->comp = i_compof(np, t, &c->upto);
    if (c->comp != NULL)
        c->kind = (int)c->comp->kind;
    for (; t != NULL; t = t->parent)
        c->frame |= t->tsym != NULL && np_eq(t->tsym->name, "TCustomFrame");
    for (t = c->own; t != NULL && !(t->tsym != NULL && np_eq(t->tsym->name, "TComponent")); t = t->parent)
        ;
    if (t == NULL || (c->comp == NULL && i_unitclass(np, "Controls", "TNCComponent", c->pos, u->path) != NULL &&
                      class_descends(c->own, i_unitclass(np, "Controls", "TNCComponent", c->pos, u->path))))
    {
        np_error(np, c->pos, "a %s cannot be on a form: it comes from no component gxPascal has", c->cls);
        c->own = NULL;
        return 0;
    }
    return 1;
}

/* The lines that make it */
static void i_ownmake(G *g, const char *add, Type *ct, FCtl *c, int index, Vec *uses)
{
    NPascal *np = g->np;
    Sym *f = class_find(ct, np_lower(np, c->name));
    const char *cname = c->name, *k = i_classname(np, c->own, uses);
    if (f != NULL && f->k == SK_FIELD)
    {
        cname = f->name;
        if (c->index > 0 && f->ty->k == T_ARRAY)
        {
            c->expr = ar_printf(np, "F.%s[%lld]", f->name, (long long)(f->ty->lo + c->index - 1));
            cname = ar_printf(np, "%s%d", f->name, c->index - 1);
        }
        else
            c->expr = ar_printf(np, "F.%s", f->name);
    }
    if (c->comp != NULL)
        i_line(g, &c->pos, "  C := %s%s, %d, %s);", add, k, index, i_quote(np, cname));
    else
    {
        i_line(g, &c->pos, "  C := %s.Create(F);", k);
        i_line(g, &c->pos, "  C.Name := %s;", i_quote(np, cname));
    }
    i_line(g, &c->pos, "  NPLoading(C);");
    if (c->expr != NULL)
        i_line(g, &c->pos, "  %s := %s(C);", c->expr, k);
    else
        c->expr = ar_printf(np, "%s(F.FindComponent(%s))", k, i_quote(np, cname));
    if (f != NULL && f->k == SK_FIELD && (f->ty->k == T_ARRAY ? f->ty->base : f->ty) != c->own)
        c->expr = ar_printf(np, "%s(%s)", k, c->expr);
}

/*---------------------------------------------------------------------------*/

/* The setting of properties: the lines that name other components wait */
typedef struct _ownset_t OwnSet;
struct _ownset_t
{
    G *g;
    Scan *s;
    Type *ct;
    const char *cls;
    Vec *uses;
    Vec late, latepos;    /* char *, Pos * */
};

static int i_isa(const Type *t, const char *name)
{
    for (; t != NULL; t = t->parent)
        if (t->tsym != NULL && np_eq(t->tsym->name, name))
            return 1;
    return 0;
}

/* A path's property (Title.Font.Style) of a class: its type; *last: its last name's symbol */
static Type *i_path(NPascal *np, Type *t, const char *path, Sym **last)
{
    char *w = np_lower(np, path);
    *last = NULL;
    while (t != NULL && *w != '\0')
    {
        size_t n = strcspn(w, ".");
        Sym *m = NULL;
        if (t->k == T_CLASS || t->k == T_OBJECT)
            m = class_find(t, ar_strndup(np, w, n));
        if (m == NULL || (m->k != SK_PROPERTY && m->k != SK_FIELD) || m->visibility == 1 || m->visibility == 2)
            return NULL;
        *last = m;
        t = m->ty;
        w += n + (w[n] == '.');
    }
    return t;
}

/* After a value's text: a string's lines ('...' + on the next), a list's, a collection's */
static const char *i_valueend(const char *p)
{
    int deep = 0;
    char last = 0;
    for (; *p != '\0'; p++)
    {
        if (*p == '\'')
        {
            for (p++; *p != '\0' && *p != '\''; p++)
                ;
            if (*p == '\0')
                return p;
            last = '\'';
        }
        else if (*p == '(' || *p == '<' || *p == '[' || *p == '{')
            deep++, last = *p;
        else if (*p == ')' || *p == '>' || *p == ']' || *p == '}')
        {
            if (deep == 0)
                return p;
            deep--, last = *p;
        }
        else if (*p == '\n' && deep == 0 && last != '+')
            return p;
        else if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n')
            last = *p;
    }
    return p;
}

static void i_ownprop(OwnSet *w, const Pos *pos, const char *lhs, Type *of, const char *cls, const char *name, const char *value);

/* A collection's items: < item ... end item ... end > */
static void i_ownitems(OwnSet *w, const Pos *pos, const char *lhs, Type *t, const char *v)
{
    NPascal *np = w->g->np;
    /* what its Items are; a class without its own of them: what its Add gives */
    Sym *add = t->k == T_CLASS ? class_find(t, "add") : NULL, *items = t->k == T_CLASS ? class_find(t, "items") : NULL;
    Type *it = items != NULL && items->k == SK_PROPERTY ? items->ty : NULL;
    const char *cls;
    if (it == NULL || !i_isa(it, "TCollectionItem") || (it->tsym != NULL && np_eq(it->tsym->name, "TCollectionItem")))
        it = add != NULL && add->k == SK_PROC && add->proc != NULL ? add->proc->result : NULL;
    if (it == NULL || !i_isa(it, "TCollectionItem") || !i_isa(t, "TCollection"))
    {
        np_warning(np, *pos, "'%s' is not set: its class has no Items or Add of a class of items", lhs);
        return;
    }
    i_adduse(np, w->uses, "Classes");
    cls = i_classname(np, it, w->uses);
    i_line(w->g, pos, "  %s.Clear;", lhs);
    v += *v == '<';
    for (;;)
    {
        size_t n;
        v += strspn(v, " \t\r\n");
        n = strcspn(v, " \t\r\n>");
        if (n != 4 || strncmp(v, "item", 4) != 0)
            break;
        v += strcspn(v, "\n");
        i_line(w->g, pos, "  with %s(TCollection(%s).Add) do begin", cls, lhs);
        for (;;)
        {
            const char *eq, *e;
            char *name, *val;
            size_t k;
            v += strspn(v, " \t\r\n");
            n = strcspn(v, " \t\r\n>=");
            if (n == 0 || (n == 3 && strncmp(v, "end", 3) == 0))
            {
                v += n;
                break;
            }
            name = ar_strndup(np, v, n);
            eq = v + n + strspn(v + n, " \t");
            if (*eq != '=')
                break;
            eq += 1 + strspn(eq + 1, " \t\r\n");
            e = i_valueend(eq);
            val = ar_strndup(np, eq, (size_t)(e - eq));
            for (k = strlen(val); k > 0 && strchr(" \t\r\n", val[k - 1]) != NULL; k--)
                val[k - 1] = '\0';
            i_ownprop(w, pos, "", it, it->tsym != NULL ? it->tsym->name : "item", name, val);
            v = e;
        }
        i_line(w->g, pos, "  end;");
    }
}

/* The form's component of that name as the binder calls it, or NULL */
static const char *i_ownref(OwnSet *w, const char *name)
{
    NPascal *np = w->g->np;
    Sym *f = class_find(w->ct, np_lower(np, name));
    int i;
    if (np_eq(name, w->s->formname))
        return "F";
    if (f != NULL && f->k == SK_FIELD)
        return ar_printf(np, "F.%s", f->name);
    for (i = 0; i < w->s->ctls.n; i++)
    {
        FCtl *c = w->s->ctls.p[i];
        if (np_eq(c->name, name))
            return c->expr != NULL ? c->expr : ar_printf(np, "F.FindComponent(%s)", i_quote(np, c->name));
    }
    return NULL;
}

/* One property: lhs what it is of (nothing in a collection's item), of its class */
static void i_ownprop(OwnSet *w, const Pos *pos, const char *lhs, Type *of, const char *cls, const char *name, const char *value)
{
    NPascal *np = w->g->np;
    const char *dot = lhs[0] != '\0' ? "." : "", *v = value + strspn(value, " \t\r\n");
    size_t n = strlen(name);
    Sym *last;
    Type *t;
    if (n > 8 && np_eq(name + n - 8, ".Strings") && *v == '(')
    {
        char *base = ar_strndup(np, name, n - 8);
        t = i_path(np, of, base, &last);
        if (t != NULL && i_isa(t, "TStrings"))
        {
            XfmObj *tmp = xfm_new("", "");
            char *lines, *l;
            xfm_set(tmp, "S", v);
            lines = xfm_strings(tmp, "S");
            i_line(w->g, pos, "  %s%s%s.Clear;", lhs, dot, base);
            for (l = lines; l != NULL && *l != '\0';)
            {
                size_t k = strcspn(l, "\r\n");
                i_line(w->g, pos, "  %s%s%s.Add(%s);", lhs, dot, base, i_quote(np, ar_strndup(np, l, k)));
                l += k;
                l += *l == '\r';
                l += *l == '\n';
            }
            free(lines);
            xfm_free(tmp);
            return;
        }
    }
    if (n > 5 && np_eq(name + n - 5, ".Data") && *v == '{')     /* (an icon's file, in hexadecimal digits) */
    {
        char *base = ar_strndup(np, name, n - 5);
        t = i_path(np, of, base, &last);
        if (t != NULL && (i_isa(t, "TIcon") || i_isa(t, "TPicture")))
        {
            char hex[2001];
            size_t k = 0;
            const char *fn = i_isa(t, "TIcon") ? "NPIconData" : "NPPictureData";
            i_adduse(np, w->uses, "Graphics");
            for (v++; *v != '\0' && *v != '}'; v++)
            {
                if (*v == ' ' || *v == '\t' || *v == '\r' || *v == '\n')
                    continue;
                hex[k++] = *v;
                if (k == sizeof(hex) - 1)
                {
                    hex[k] = '\0', k = 0;
                    i_line(w->g, pos, "  Graphics.%s(%s%s%s, '%s', False);", fn, lhs, dot, base, hex);
                }
            }
            hex[k] = '\0';
            i_line(w->g, pos, "  Graphics.%s(%s%s%s, '%s', True);", fn, lhs, dot, base, hex);
            return;
        }
    }
    t = i_path(np, of, name, &last);
    if (t == NULL)
    {
        static const char *const left[] = {".Charset", ".Pitch", ".Quality", ".Orientation"};
        size_t i;
        for (i = 0; i < sizeof(left) / sizeof(left[0]); i++)    /* a font's that AESXCL's have not */
            if (n > strlen(left[i]) && np_eq(name + n - strlen(left[i]), left[i]))
                return;
        np_warning(np, *pos, "gxPascal's %s has no property '%s': it is not set", cls, name);
        return;
    }
    if (*v == '<')
    {
        i_ownitems(w, pos, ar_printf(np, "%s%s%s", lhs, dot, name), t, v);
        return;
    }
    if (*v == '{' || *v == '(')
    {
        np_warning(np, *pos, "%s's '%s' is not set: gxPascal does not read such a value", cls, name);
        return;
    }
    if (last->k == SK_PROPERTY && last->prop != NULL && last->prop->write == NULL)
    {
        np_warning(np, *pos, "%s's '%s' is read-only: it is not set", cls, name);
        return;
    }
    if (t->k == T_PROC && t->ofobject)
    {
        Sym *m = i_method(w->ct, np, v);
        if (np_eq(v, "nil"))
            i_line(w->g, pos, "  %s%s%s := nil;", lhs, dot, name);
        else if (m == NULL)
            np_error(np, *pos, "%s has no method '%s'", w->cls, v);
        else
            i_line(w->g, pos, "  %s%s%s := F.%s;", lhs, dot, name, m->name);
        return;
    }
    if (t->k == T_CLASS)
    {
        /* another component, the form's or another unit's (DataModule1.Source1) */
        const char *d = strchr(v, '.'), *r = d == NULL ? i_ownref(w, v) : NULL, *k = i_classname(np, t, w->uses);
        char *line;
        if (np_eq(v, "nil"))
            return;
        if (d == NULL && r == NULL)
        {
            np_error(np, *pos, "the form has no component '%s'", v);
            return;
        }
        if (d != NULL && np_eq(ar_strndup(np, v, (size_t)(d - v)), w->s->formname))
            r = i_ownref(w, d + 1);
        if (r != NULL)
            line = ar_printf(np, "  %s%s%s := %s(%s);", lhs, dot, name, k, r);
        else
            line = ar_printf(np, "  if %.*s <> nil then %s%s%s := %s;", (int)(d - v), v, lhs, dot, name, v);
        if (lhs[0] == '\0')
            i_line(w->g, pos, "%s", line);     /* (an item's: now, all of them are made) */
        else
        {
            Pos *at = ar_alloc(np, sizeof(Pos));
            *at = *pos;
            vec_push(np, &w->late, line);
            vec_push(np, &w->latepos, at);
        }
        return;
    }
    {
        /* a number, a string, a set, a name: as Pascal has it, on one line */
        char *one = ar_strdup(np, v);
        const Type *b = t->k == T_SET ? t->base : t;
        size_t i;
        for (i = 0; one[i] != '\0'; i++)
            if (one[i] == '\n' || one[i] == '\r')
                one[i] = ' ';
        if (np_eq(name, "ShortCut") && one[0] == '\'')      /* ('Ctrl+S': AESBuilder's; Delphi's is a number) */
        {
            i_adduse(np, w->uses, "Menus");
            one = ar_printf(np, "Menus.TextToShortCut(%s)", one);
        }
        while (b != NULL && b->base != NULL && b->k != T_ENUM)
            b = b->base;
        if (b != NULL && b->k == T_ENUM && b->unit != NULL && b->unit != np->sysunit)
            i_adduse(np, w->uses, b->unit->name);
        i_line(w->g, pos, "  %s%s%s := %s;", lhs, dot, name, one);
    }
}

/* What a component names that AESXCL does not have: an action of the binder's, another unit's component; and what a menu
 * item has in Pascal alone. Each goes from the object's text */
static void i_links(OwnSet *w, XfmObj *o, const Pos *pos, const char *expr, int item)
{
    static const char *const refs[] = {"Action", "Images", "PopupMenu", "Associate", "FocusControl"};
    static const char *const owns[] = {"Caption", "Enabled", "Visible", "ShortCut", "Hint", "ImageIndex"};
    static const int bits[] = {1, 2, 4, 16, 32, 64};      /* aesxcl.h's AXO_ */
    static const char *const items[] = {"AutoCheck", "Default", "GroupIndex"};
    NPascal *np = w->g->np;
    size_t i, k;
    for (i = 0; i < sizeof(refs) / sizeof(refs[0]); i++)
    {
        const char *v = xfm_get(o, refs[i]), *dot = v != NULL ? strchr(v, '.') : NULL, *to = NULL;
        Pos at;
        int j;
        if (v == NULL)
            continue;
        at = i_proppos(w->s, *pos, refs[i]);
        if (dot != NULL && np_eq(ar_strndup(np, v, (size_t)(dot - v)), w->s->formname))
            v = dot + 1, dot = NULL;
        if (dot != NULL)
            to = ar_printf(np, "if %.*s <> nil then ", (int)(dot - v), v), v = ar_strdup(np, v);
        for (j = 0; j < w->s->ctls.n && to == NULL; j++)
        {
            const FCtl *c = w->s->ctls.p[j];
            if (np_eq(c->name, v) && c->own != NULL && c->comp == NULL && c->expr != NULL)
                to = "", v = c->expr;
        }
        if (to == NULL)
            continue;
        if (i == 0)
        {
            int own = 0;
            for (k = 0; k < sizeof(owns) / sizeof(owns[0]); k++)
                if (xfm_get(o, owns[k]) != NULL)
                    own |= bits[k];
            if ((own & 1) != 0)
            {
                char *cap = xfm_string(o, "Caption");
                if (cap != NULL && strcmp(cap, o->name) == 0)
                    own &= ~1;
                free(cap);
            }
            i_line(w->g, &at, "  %sTNCComponent(%s).NPSetAction(%s, %d);", to, expr, v, own);
        }
        else
            i_line(w->g, &at, "  %sNPLink(TNCComponent(%s), '%s', %s);", to, expr, refs[i], v);
        xfm_set(o, refs[i], NULL);
    }
    for (i = 0; item && i < sizeof(items) / sizeof(items[0]); i++)
    {
        const char *v = xfm_get(o, items[i]);
        Pos at;
        if (v == NULL)
            continue;
        at = i_proppos(w->s, *pos, items[i]);
        i_adduse(np, w->uses, "Menus");
        i_line(w->g, &at, "  Menus.TMenuItem(%s).%s := %s;", expr, items[i], v);
        xfm_set(o, items[i], NULL);
    }
}

/* What the form's file says of a control of a frame's: its events and what its class adds in Pascal, the rest AESXCL's */
static void i_overset(OwnSet *w, Over *v)
{
    NPascal *np = w->g->np;
    const NComp *comp;
    Type *upto = NULL, *t;
    XfmObj *rest;
    Sym *f;
    char *text;
    int i, more = 0;
    if (v->frame->own == NULL || (v->up != NULL && v->up->expr == NULL))
        return;
    if (v->up == NULL)
        v->owner = v->frame->expr, v->ownerty = v->frame->own;
    else if (i_isa(v->up->ty, "TCustomFrame"))
        v->owner = v->up->expr, v->ownerty = v->up->ty;
    else
        v->owner = v->up->owner, v->ownerty = v->up->ownerty;
    if (v->o->name[0] == '\0')
        return;
    f = class_find(v->ownerty, np_lower(np, v->o->name));
    if (f != NULL && f->k == SK_FIELD && f->ty->k == T_CLASS && f->visibility != 1 && f->visibility != 2)
    {
        v->ty = f->ty;
        v->expr = ar_printf(np, "%s(%s).%s", i_classname(np, v->ownerty, w->uses), v->owner, f->name);
    }
    else
    {
        comp = ncomp_find(v->o->cls);
        v->ty = comp != NULL && comp->unit != NULL ? i_unitclass(np, comp->unit, comp->name, v->pos, w->s->path) : NULL;
        if (v->ty == NULL)
        {
            np_warning(np, v->pos, "'%s' of the frame '%s' is not set: gxPascal has no class '%s' here", v->o->name, v->frame->name, v->o->cls);
            return;
        }
        v->expr = ar_printf(np, "%s(%s.FindComponent(%s))", i_classname(np, v->ty, w->uses), v->owner, i_quote(np, v->o->name));
    }
    comp = i_compof(np, v->ty, &upto);
    if (comp != NULL)
        i_links(w, v->o, &v->pos, v->expr, 0);
    rest = xfm_new(v->o->cls, v->o->name);
    for (i = 0; i < v->o->nprops; i++)
    {
        const char *name = v->o->props[i].name, *value = v->o->props[i].value;
        const char *first = np_lower(np, ar_strndup(np, name, strcspn(name, ".")));
        Pos at = i_proppos(w->s, v->pos, name);
        for (t = v->ty; t != upto && !(t->members != NULL && scope_find(t->members, first) != NULL); t = t->parent)
            ;
        if (t != upto || comp == NULL || (strncmp(name, "On", 2) == 0 && name[2] >= 'A' && name[2] <= 'Z'))
            i_ownprop(w, &at, v->expr, v->ty, v->o->cls, name, value);
        else
            xfm_set(rest, name, value), more = 1;
    }
    text = xfm_write(rest);
    if (more)
        i_line(w->g, &v->pos, "  NPOver(%s, %s);", v->expr, i_quote(np, text));
    free(text);
    xfm_free(rest);
}

/* The lines that set them all, once they are made */
/* A form's picture that is a TGIFImage: its frames are the program's (GIFImg); AESXCL has the first one */
static int i_isgif(const char *v)
{
    static const char name[] = "0954474946496D616765";     /* its length and its name, in hexadecimal digits */
    int i = 0;
    for (v += *v == '{'; name[i] != '\0' && *v != '\0'; v++)
        if (strchr(" \t\r\n", *v) == NULL && toupper((unsigned char)*v) != name[i++])
            return 0;
    return name[i] == '\0';
}

/* What a component's class keeps itself, its AESXCL control knows nothing of: set in Pascal */
static int i_keptset(OwnSet *w, FCtl *c, const char *path)
{
    static const char *const kept[][2] = {
        {"TToolButton", "Marked"}, {"TToolButton", "Indeterminate"}, {"TToolButton", "Wrap"}, {"TToolButton", "MenuItem"},
        {"TImageList", "Masked"}, {"TImageList", "ColorDepth"}, {"TImageList", "BkColor"},
        {"TColorDialog", "CustomColors.Strings"}, {"TEdit", "AutoSize"},
        {"TImage", "Picture.Data"}};
    NPascal *np = w->g->np;
    int n = 0;
    size_t k;
    for (k = 0; k < sizeof(kept) / sizeof(kept[0]); k++)
    {
        const char *v = strcmp(c->comp->name, kept[k][0]) == 0 ? xfm_get(c->src, kept[k][1]) : NULL;
        Type *t = v != NULL && c->comp->unit != NULL ? i_unitclass(np, c->comp->unit, c->comp->name, c->pos, path) : NULL;
        Pos at;
        if (t == NULL)
            continue;
        if (strcmp(kept[k][1], "Picture.Data") == 0)
        {
            if (!i_isgif(v))
                continue;
            i_adduse(np, w->uses, "GIFImg");
        }
        at = i_proppos(w->s, c->pos, kept[k][1]);
        i_adduse(np, w->uses, c->comp->unit);
        i_ownprop(w, &at, ar_printf(np, "%s(%s)", i_classname(np, t, w->uses), c->expr), t, c->comp->name, kept[k][1], v);
        xfm_set(c->src, kept[k][1], NULL);
        n++;
    }
    return n;
}

/* How many it took out of the form's text */
static int i_ownset(G *g, Scan *s, Type *ct, const char *cls, Vec *uses, const char *path)
{
    NPascal *np = g->np;
    OwnSet w;
    int i, j, sets, taken = 0;
    memset(&w, 0, sizeof(w));
    w.g = g, w.s = s, w.ct = ct, w.cls = cls, w.uses = uses;
    for (i = 0; i < s->ctls.n; i++)
    {
        FCtl *c = s->ctls.p[i];
        if (c->own == NULL)
            continue;
        for (j = 0; j < c->o->nprops; j++)
        {
            const char *name = c->o->props[j].name, *value = c->o->props[j].value;
            const char *first = np_lower(np, ar_strndup(np, name, strcspn(name, ".")));
            Pos at = i_proppos(s, c->pos, name);
            if (c->comp != NULL && strncmp(name, "On", 2) != 0)
            {
                /* what its class adds; the rest AESXCL sets */
                const Type *t;
                for (t = c->own; t != c->upto && !(t->members != NULL && scope_find(t->members, first) != NULL); t = t->parent)
                    ;
                if (t == c->upto)
                    continue;
            }
            else if (c->comp == NULL && class_find(c->own, first) == NULL &&
                     (np_eq(name, "Left") || np_eq(name, "Top") || np_eq(name, "Width") || np_eq(name, "Height")))
                continue;                  /* (the designer's place for it) */
            i_ownprop(&w, &at, c->expr, c->own, c->cls, name, value);
        }
        if (c->in != NULL && (c->in->own != NULL || c->action) && c->comp == NULL)
            i_line(g, &c->pos, "  NPInto(%s, %s);", c->expr, c->in->expr);
    }
    for (i = 0; i < s->overs.n; i++)
        i_overset(&w, s->overs.p[i]);
    for (i = 0; i < s->ctls.n; i++)
    {
        FCtl *c = s->ctls.p[i];
        if (c->comp != NULL && c->expr != NULL && c->own == NULL)
            taken += i_keptset(&w, c, path);
        if (c->comp != NULL && c->expr != NULL)
            i_links(&w, c->src, &c->pos, c->expr, c->kind == NC_KIND_MENUITEM);
    }
    for (i = 0; i < w.late.n; i++)
        i_line(g, w.latepos.p[i], "%s", (const char *)w.late.p[i]);
    /* a dataset opens as it is Loaded: its connection first */
    for (sets = 0; sets < 2; sets++)
        for (i = 0; i < s->ctls.n; i++)
        {
            FCtl *c = s->ctls.p[i];
            if (c->own != NULL && i_isa(c->own, "TDataSet") == sets)
                i_line(g, &c->pos, "  NPLoaded(%s);", c->expr);
        }
    return taken;
}

/* The form's text for AESXCL: without them, or as the components they come from */
static char *i_owntext(Scan *s)
{
    int i, j;
    for (i = s->overs.n - 1; i >= 0; i--)
    {
        /* (a control the form adds in one of the frame's: the frame has it) */
        Over *v = s->overs.p[i];
        if (v->frame->own == NULL)
            continue;
        while (v->o->nkids > 0)
        {
            XfmObj *k = v->o->kids[0];
            xfm_detach(k);
            xfm_add(v->frame->o, k, -1);
        }
        xfm_detach(v->o);
        xfm_free(v->o);
    }
    for (i = s->ctls.n - 1; i >= 0; i--)
    {
        FCtl *c = s->ctls.p[i];
        if (c->own == NULL)
            continue;
        if (c->comp == NULL)
        {
            xfm_detach(c->o);
            xfm_free(c->o);
            continue;
        }
        for (j = c->o->nprops - 1; j >= 0; j--)
        {
            const char *name = c->o->props[j].name;
            const char *first = np_lower(s->np, ar_strndup(s->np, name, strcspn(name, ".")));
            const Type *t;
            for (t = c->own; t != c->upto; t = t->parent)
                if (t->members != NULL && scope_find(t->members, first) != NULL)
                {
                    xfm_set(c->o, ar_strdup(s->np, name), NULL);
                    break;
                }
        }
        if (c->frame)
        {
            xfm_set(c->o, "BevelOuter", "bvNone");
            xfm_set(c->o, "Caption", "''");
        }
        snprintf(c->o->cls, sizeof(c->o->cls), "%s", c->comp->name);
    }
    return xfm_write(s->root);
}

/*---------------------------------------------------------------------------*/

/* The binder unit of u's form */
static void i_binder(NPascal *np, Unit *u)
{
    Scan s;
    G g;
    XfmObj *root;
    int nown = 0, far = 0;
    const char *cls;
    Sym *cs;
    Type *ct;
    Vec uses = {0};
    Buf ub = {0};
    int i, j;
    LineMap *map;
    Unit *bu;
    static const char *const formevents[][2] = {{"FormCreate", "OnCreate"}, {"FormShow", "OnShow"}, {"FormHide", "OnHide"}, {"FormClose", "OnClose"}, {"FormCloseQuery", "OnCloseQuery"}, {"FormDestroy", "OnDestroy"},
                                                {"FormPaint", "OnPaint"}, {"FormClick", "OnClick"}, {"FormDblClick", "OnDblClick"}, {"FormMouseDown", "OnMouseDown"},
                                                {"FormMouseMove", "OnMouseMove"}, {"FormMouseUp", "OnMouseUp"}, {"FormKeyDown", "OnKeyDown"}, {"FormKeyUp", "OnKeyUp"},
                                                {"FormKeyPress", "OnKeyPress"}, {"FormLanguageChange", "OnLanguageChange"}, {"FormResize", "OnResize"}};
    static const char *const moduleevents[][2] = {{"DataModuleCreate", "OnCreate"}, {"DataModuleDestroy", "OnDestroy"}};
    const char *const (*events)[2] = formevents;
    int nevents = (int)(sizeof(formevents) / sizeof(formevents[0]));

    u->nformdone = 1;
    memset(&s, 0, sizeof(s));
    s.np = np;
    s.ok = 1;
    root = i_load(&s, u);
    if (root == NULL)
        return;

    /* the class: the .xfm's (object Form1: TForm1), from TForm */
    cls = ar_strdup(np, root->cls);
    cs = scope_find(u->iface, np_lower(np, cls));
    if (cs == NULL)
        cs = scope_find(u->impl, np_lower(np, cls));
    if (cs == NULL && np_eq(cls, "TForm"))
    {
        /* object Form1: TForm (a form of gxBasic's): the unit's T<name> */
        cls = ar_printf(np, "T%s", root->name);
        cs = scope_find(u->iface, np_lower(np, cls));
        if (cs == NULL)
            cs = scope_find(u->impl, np_lower(np, cls));
    }
    if (cs == NULL || cs->k != SK_TYPE || cs->ty == NULL || cs->ty->k != T_CLASS)
    {
        np_error(np, i_objpos(&s, root->name), "the form '%s' needs a class '%s' in this unit", root->name, cls);
        xfm_free(root);
        return;
    }
    ct = cs->ty;
    cls = cs->name;
    root = i_whole(&s, u, ct, root);
    if (!i_scan(&s, root))
        return;
    if (i_unitclass(np, "Forms", "TForm", u->nformpos, u->path) == NULL)
        return;
    s.add = "F.NPAdd(";
    if (i_isa(ct, "TCustomFrame"))
        s.kind = ROOT_FRAME, nevents = 0;
    else if (i_isa(ct, "TDataModule"))
    {
        s.kind = ROOT_MODULE, s.add = "NPModuleAdd(F, ";
        events = moduleevents, nevents = (int)(sizeof(moduleevents) / sizeof(moduleevents[0]));
    }
    else if (!i_isa(ct, "TForm"))
    {
        np_error(np, s.formpos, "the form's class '%s' must come from TForm, TFrame or TDataModule", cls);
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
    for (j = s.srcs.n - 1; j >= 0; j--)
    {
        Unit *of = ((FSrc *)s.srcs.p[j])->u;
        for (i = 0; i < of->nifaceuses; i++)
        {
            Unit *v = of->uses.p[i];
            if (v != np->sysunit)
                i_adduse(np, &uses, v->name);
        }
        i_adduse(np, &uses, of->name);
    }
    for (i = 0; i < s.ctls.n; i++)
    {
        FCtl *c = s.ctls.p[i];
        if (c->o != NULL && i_ownclass(np, &s, u, ct, c))
            nown++;
        for (j = 0; j < c->src->nprops; j++)                     /* (Images = DataModule1.ImageList1) */
        {
            const char *v = c->src->props[j].value;
            far |= v != NULL && ((*v >= 'A' && *v <= 'Z') || (*v >= 'a' && *v <= 'z')) && strchr(v, '.') != NULL;
        }
    }
    if (nown > 0 || far)
    {
        /* (what their properties say: a colour, another unit's component) */
        i_adduse(np, &uses, "Graphics");
        for (j = s.srcs.n - 1; j >= 0; j--)
        {
            Unit *of = ((FSrc *)s.srcs.p[j])->u;
            for (i = of->nifaceuses; i < of->uses.n; i++)
                if (of->uses.p[i] != np->sysunit)
                    i_adduse(np, &uses, ((Unit *)of->uses.p[i])->name);
        }
    }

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
    i_line(&g, NULL, "procedure _NPBind(AForm: TComponent);");
    i_line(&g, NULL, "var");
    i_line(&g, NULL, "  F: %s;", cls);
    i_line(&g, NULL, "  NF, M, D, L: Pointer;");
    i_line(&g, NULL, "  X: TNCComponent;");
    if (nown > 0)
        i_line(&g, NULL, "  C: TComponent;");
    i_line(&g, NULL, "begin");
    i_line(&g, NULL, "  F := %s(AForm);", cls);
    i_line(&g, NULL, "  NF := nil;");
    i_line(&g, NULL, "  M := nil;");
    i_line(&g, NULL, "  D := nil;");
    if (s.kind == ROOT_FRAME)
        i_line(&g, NULL, "  NF := F.Handle;");
    i_line(&g, NULL, "  L := _NPMake(NF, M, D);");
    i_line(&g, NULL, "  %sL, M, NF, D, %s);", s.kind == ROOT_MODULE ? "NPModuleLayout(F, " : "F.NPSetLayout(", i_quote(np, s.title != NULL ? s.title : ""));
    if (s.kind != ROOT_FRAME && s.formname[0] != '\0')
        i_line(&g, NULL, "  NPNamed(F, %s);", i_quote(np, s.formname));
    for (i = 0; i < s.ctls.n; i++)
    {
        FCtl *c = s.ctls.p[i];
        Type *kt = c->comp != NULL && c->comp->unit != NULL ? i_unitclass(np, c->comp->unit, i_compname(c), c->pos, u->path) : NULL;
        Type *made = kt;
        Sym *f = class_find(ct, np_lower(np, c->name));
        const char *target = NULL, *cname = c->name, *madename, *kname;
        int isarray = 0;
        int64_t lo = 0;
        if (c->o != NULL)
        {
            if (c->own != NULL)
                i_ownmake(&g, s.add, ct, c, i, &uses);
            continue;
        }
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
        if (c->index > 0 && cname == c->name)
            cname = ar_printf(np, "%s%d", c->name, c->index - 1);
        i_line(&g, &c->pos, "  X := %s%s, %d, %s);", s.add, madename, i, i_quote(np, cname));
        if (target != NULL)
            i_line(&g, &c->pos, "  %s := %s(X);", target, kname);
        c->expr = target != NULL ? target : ar_printf(np, "F.FindComponent(%s)", i_quote(np, cname));
        /* the .xfm's OnXxx = Method */
        for (j = 0; j < c->nev; j++)
        {
            FEvent *e = &c->ev[j];
            Sym *m;
            if (np_eq(e->handler, "nil"))       /* (the ancestor's, taken away) */
                continue;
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
            i_line(&g, &e->pos, "  %s(X).%s := F.%s;", madename, i_onnotify(np, ct, c, e) ? "OnNotify" : e->prop, m->name);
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
                    FEvent named = {prop, m->name, c->pos};
                    i_line(&g, &c->pos, "  %s(X).%s := F.%s;", madename, i_onnotify(np, ct, c, &named) ? "OnNotify" : prop, m->name);
                    if (k == n + 1)
                        break;
                }
            }
        }
    }
    far |= i_ownset(&g, &s, ct, cls, &uses, u->path) > 0;
    /* the form's own: the .xfm's OnCreate = FormCreate ..., then Delphi's IDE's names for the rest */
    for (j = 0; j < s.nfev; j++)
    {
        FEvent *e = &s.fev[j];
        Sym *m;
        int known = 0;
        if (np_eq(e->handler, "nil"))
            continue;
        for (i = 0; i < nevents; i++)
            known |= strcmp(events[i][1], e->prop) == 0;
        if (!known && !i_classevent(np, ct, e->prop))
        {
            np_error(np, e->pos, "gxPascal has no '%s' event for a %s yet", e->prop, s.kind == ROOT_FORM ? "form" : s.kind == ROOT_FRAME ? "frame" : "data module");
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
    for (i = 0; i < nevents; i++)
    {
        Sym *m = i_method(ct, np, events[i][0]);
        int bound = 0;
        for (j = 0; j < s.nfev; j++)
            bound |= strcmp(s.fev[j].prop, events[i][1]) == 0;
        if (m != NULL && !bound)
            i_line(&g, &m->pos, "  F.%s := F.%s;", events[i][1], m->name);
    }
    i_line(&g, NULL, "end;");
    i_line(&g, NULL, "initialization");
    i_line(&g, NULL, "  RegisterFormBinder(%s, @_NPBind);", cls);
    i_line(&g, NULL, "end.");
    if (np->nerrors > 0)
    {
        buf_free(&g.text);
        xfm_free(s.root);
        return;
    }
    if (nown > 0 || far || s.srcs.n > 1)
    {
        char *t = i_owntext(&s);
        s.text = ar_strdup(np, t);
        free(t);
    }
    xfm_free(s.root);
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
