/*
 * AES Everywhere
 * gxBasic: what the editor asks, from the parsed modules (no C made)
 *
 * The text of the line up to the caret says what is wanted: a word alone
 * gets every name the place can see; after a dot ("Login.user.") the chain
 * before it is worked out from the declarations (variables' types, functions'
 * results, a form's controls) and its members come back.
 */

#include "gxbasic.inl"
#include <stdlib.h>
#include <string.h>

/* What a chain of names stands for */
typedef enum _ref_t
{
    R_NONE,
    R_MODULE,  /* a standard module: its public members */
    R_OBJECT,  /* an object of a class or a form (mod) */
    R_UDT,     /* a variable of a Type */
    R_ENUM,    /* an Enum's name */
    R_CONTROL, /* a form's control (ctl: its gxkind_t) */
    R_ERR,
    R_DEBUG,
    R_COLL,
    R_DLG
} ref_t;

typedef struct _ref_s Ref;
struct _ref_s
{
    int kind;
    Module *mod;
    Udt *udt;
    EnumDef *en;
    int ctl;
    const NComp *comp; /* R_CONTROL: its component (NULL: its kind's) */
    int array; /* R_CONTROL: a control array's (opt, or opt(i): the chain has no arguments) */
};

/* Where the caret is */
typedef struct _place_t Place;
struct _place_t
{
    NBasic *nb;
    Module *mod;
    Proc *proc;
    int line;
};

/* Where a name is declared */
typedef struct _loc_t Loc;
struct _loc_t
{
    const char *path;
    int line;
    int col;
};

/* The names found so far */
typedef struct _names_t Names;
struct _names_t
{
    NBasic *nb;
    const char *prefix;
    Vec v;
};

static const char *i_FORM_MEMBERS[] = {"Show", "Hide", "Caption", "Visible", NULL};
static const char *i_ERR_MEMBERS[] = {"Number", "Description", "Source", "LastDllError", "Raise", "Clear", NULL};
static const char *i_DEBUG_MEMBERS[] = {"Print", NULL};
static const char *i_COLL_MEMBERS[] = {"Add", "Count", "Item", "Remove", NULL};
static const char *i_DLG_MEMBERS[] = {"CancelError", "Color", "DefaultExt", "DialogTitle", "FileName", "FileTitle", "Filter", "FilterIndex", "Flags",
                                      "FontBold", "FontItalic", "FontName", "FontSize", "FontStrikethru", "FontUnderline", "InitDir", "MaxFileSize",
                                      "ShowColor", "ShowFont", "ShowOpen", "ShowSave", NULL};

/* Words of statements that are not keywords of the lexer */
static const char *i_WORDS[] = {"Debug", "Err", "Open", "Close", "Input", "Line", "Write", "Get", "Put", "Name", "Randomize", "Lib", "Alias", "PtrSafe", "LongPtr",
                                "Event", "RaiseEvent", "Implements", "WithEvents", "Collection", "CommonDialog", "Attribute", "Explicit",
                                "Base", "Compare", "Text", "Binary", "Output", "Append", "Random", "Access", "Read", NULL};

/*---------------------------------------------------------------------------*/

static int i_starts(const char *name, const char *prefix)
{
    for (; *prefix != '\0'; ++prefix, ++name)
    {
        char a = *name, b = *prefix;
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = (char)(b - 'A' + 'a');
        if (a != b)
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static void i_add(void *data, const char *name)
{
    Names *ns = data;
    int i;
    if (name == NULL || *name == '\0' || !i_starts(name, ns->prefix))
        return;
    for (i = 0; i < ns->v.n; ++i)
    {
        if (gx_eq(ns->v.p[i], name))
            return;
    }
    vec_push(ns->nb, &ns->v, (void *)name);
}

/*---------------------------------------------------------------------------*/

static void i_add_list(Names *ns, const char **list)
{
    for (; *list != NULL; ++list)
        i_add(ns, *list);
}

/*---------------------------------------------------------------------------*/

static int i_icmp(const void *a, const void *b)
{
    const char *x = *(const char *const *)a, *y = *(const char *const *)b;
    for (;; ++x, ++y)
    {
        char p = *x, q = *y;
        if (p >= 'A' && p <= 'Z')
            p = (char)(p - 'A' + 'a');
        if (q >= 'A' && q <= 'Z')
            q = (char)(q - 'A' + 'a');
        if (p != q || p == '\0')
            return (unsigned char)p - (unsigned char)q;
    }
}

/*---------------------------------------------------------------------------*/

static int i_is_ident(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || (unsigned char)c >= 0x80;
}

/*---------------------------------------------------------------------------*/

static void i_parse_all(NBasic *nb)
{
    int i;
    if (nb->parsed)
        return;
    for (i = 0; i < nb->modules.n; ++i)
        gx_parse(nb, nb->modules.p[i]);
    nb->parsed = 1;
}

/*---------------------------------------------------------------------------*/

static int i_same_path(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; ++a, ++b)
    {
        char x = *a == '\\' ? '/' : *a, y = *b == '\\' ? '/' : *b;
        if (x >= 'A' && x <= 'Z')
            x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z')
            y = (char)(y - 'A' + 'a');
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

/* The module of pathname and the procedure line is in */
static int i_place(NBasic *nb, const char *pathname, uint32_t line, Place *pl)
{
    int i;
    memset(pl, 0, sizeof(*pl));
    pl->nb = nb;
    pl->line = (int)line;
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        if (i_same_path(mod->path, pathname))
            pl->mod = mod;
    }
    if (pl->mod == NULL)
        return 0;
    /* A procedure without its End yet goes on to the next one */
    for (i = 0; i < pl->mod->procs.n; ++i)
    {
        Proc *p = pl->mod->procs.p[i];
        if (p->line <= pl->line && (p->endline == 0 || pl->line <= p->endline) && (pl->proc == NULL || p->line > pl->proc->line))
            pl->proc = p;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static Module *i_module(NBasic *nb, const char *name)
{
    int i;
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        if (gx_eq(mod->name, name))
            return mod;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static Udt *i_udt(NBasic *nb, const char *name)
{
    int i, k;
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        for (k = 0; k < mod->types.n; ++k)
        {
            Udt *u = mod->types.p[k];
            if (gx_eq(u->name, name))
                return u;
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static Ref i_of_type(NBasic *nb, const Ty *ty)
{
    Ref r;
    memset(&r, 0, sizeof(r));
    if (ty->k == TY_UDT && ty->tname != NULL)
    {
        Module *mod = i_module(nb, ty->tname);
        if (mod != NULL && mod->is_class)
            r.kind = R_OBJECT, r.mod = mod;
        else if ((r.udt = i_udt(nb, ty->tname)) != NULL)
            r.kind = R_UDT;
        else if (gx_eq(ty->tname, "Collection"))
            r.kind = R_COLL;
        else if (gx_eq(ty->tname, "CommonDialog"))
            r.kind = R_DLG;
    }
    return r;
}

/*---------------------------------------------------------------------------*/

/* Calls func on every statement of body, inside blocks too */
static void i_walk(Vec *body, void (*func)(void *, Stmt *), void *data)
{
    int i, k;
    for (i = 0; i < body->n; ++i)
    {
        Stmt *s = body->p[i];
        func(data, s);
        i_walk(&s->body, func, data);
        i_walk(&s->els, func, data);
        for (k = 0; k < s->cases.n; ++k)
            i_walk(&((Case *)s->cases.p[k])->body, func, data);
    }
}

/*---------------------------------------------------------------------------*/

/* A local or a parameter of the procedure */
typedef struct _find_t Find;
struct _find_t
{
    const char *name;
    Decl *decl;
    Stmt *with; /* the innermost With around line */
    int line;
};

static void i_find_local(void *data, Stmt *s)
{
    Find *f = data;
    int i;
    if ((s->kind == ST_DIM || s->kind == ST_CONST) && f->decl == NULL && f->name != NULL)
    {
        for (i = 0; i < s->decls.n; ++i)
        {
            Decl *d = s->decls.p[i];
            if (gx_eq(d->name, f->name))
                f->decl = d;
        }
    }
    if (s->kind == ST_WITH && s->line < f->line && (s->endline == 0 || f->line <= s->endline) && (f->with == NULL || s->line > f->with->line))
        f->with = s;
}

/*---------------------------------------------------------------------------*/

static Param *i_param(Proc *p, const char *name)
{
    int i;
    for (i = 0; p != NULL && i < p->params.n; ++i)
    {
        Param *pm = p->params.p[i];
        if (gx_eq(pm->name, name))
            return pm;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* A declaration at the module's level; pub: only the public ones */
static Decl *i_mod_decl(Module *mod, const char *name, int pub)
{
    int i, k;
    for (i = 0; i < mod->decls.n; ++i)
    {
        Stmt *s = mod->decls.p[i];
        if (pub && s->flag != SC_PUBLIC)
            continue;
        for (k = 0; k < s->decls.n; ++k)
        {
            Decl *d = s->decls.p[k];
            if (gx_eq(d->name, name))
                return d;
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static Proc *i_mod_proc(Module *mod, const char *name, int pub)
{
    int i;
    Proc *found = NULL;
    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        if ((!pub || !p->is_private) && gx_eq(p->name, name))
        {
            /* A property's Get says its type */
            if (found == NULL || p->prop == 1)
                found = p;
        }
    }
    return found;
}

/*---------------------------------------------------------------------------*/

static FCtl *i_control(Module *mod, const char *name)
{
    int i;
    for (i = 0; mod->is_form && i < mod->fctls.n; ++i)
    {
        FCtl *c = mod->fctls.p[i];
        if (gx_eq(c->name, name))
            return c;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static EnumDef *i_enum(Module *mod, const char *name, int pub)
{
    int i;
    for (i = 0; i < mod->enums.n; ++i)
    {
        EnumDef *e = mod->enums.p[i];
        if ((!pub || !e->is_private) && gx_eq(e->name, name))
            return e;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static void i_loc(Loc *loc, const Module *mod, int line, int col)
{
    if (loc != NULL)
    {
        loc->path = mod->path;
        loc->line = line;
        loc->col = col;
    }
}

/*---------------------------------------------------------------------------*/

/* A member of what r stands for: its type, and where it is declared */
static Ref i_member(Place *pl, const Ref *r, const char *name, Loc *loc)
{
    Ref none;
    memset(&none, 0, sizeof(none));
    switch (r->kind)
    {
    case R_MODULE:
    case R_OBJECT:
    {
        /* Inside the class itself (Me) the private members count too */
        int pub = r->mod != pl->mod;
        Decl *d = NULL;
        Proc *p = NULL;
        FCtl *c = NULL;
        EnumDef *e = NULL;
        if (r->kind == R_OBJECT && (c = i_control(r->mod, name)) != NULL)
        {
            Ref ref = none;
            ref.kind = R_CONTROL;
            ref.ctl = c->kind;
            ref.comp = c->comp;
            ref.array = c->index > 0;
            if (loc != NULL)
            {
                loc->path = r->mod->nfpath;
                loc->line = c->line;
                loc->col = 1;
            }
            return ref;
        }
        if ((d = i_mod_decl(r->mod, name, pub)) != NULL)
        {
            i_loc(loc, r->mod, d->line, d->col);
            return i_of_type(pl->nb, &d->ty);
        }
        if ((p = i_mod_proc(r->mod, name, pub)) != NULL)
        {
            i_loc(loc, r->mod, p->line, p->col);
            return i_of_type(pl->nb, &p->ret);
        }
        if (r->kind == R_MODULE && (e = i_enum(r->mod, name, pub)) != NULL)
        {
            Ref ref = none;
            ref.kind = R_ENUM;
            ref.en = e;
            i_loc(loc, r->mod, e->line, e->col);
            return ref;
        }
        return none;
    }

    case R_UDT:
    {
        int i;
        for (i = 0; i < r->udt->members.n; ++i)
        {
            Decl *d = r->udt->members.p[i];
            if (gx_eq(d->name, name))
            {
                i_loc(loc, r->udt->mod, d->line, d->col);
                return i_of_type(pl->nb, &d->ty);
            }
        }
        return none;
    }

    case R_ENUM:
    {
        int i;
        for (i = 0; i < r->en->members.n; ++i)
        {
            Decl *d = r->en->members.p[i];
            if (gx_eq(d->name, name) && loc != NULL)
            {
                int m;
                for (m = 0; m < pl->nb->modules.n; ++m)
                {
                    Module *mod = pl->nb->modules.p[m];
                    int k;
                    for (k = 0; k < mod->enums.n; ++k)
                    {
                        if (mod->enums.p[k] == r->en)
                            i_loc(loc, mod, d->line, d->col);
                    }
                }
            }
        }
        return none;
    }

    default:
        return none;
    }
}

/*---------------------------------------------------------------------------*/

/* A name alone, where the caret is: its type, and where it is declared */
static Ref i_name(Place *pl, const char *name, Loc *loc)
{
    Ref r;
    Find f;
    Param *pm;
    int i;
    memset(&r, 0, sizeof(r));
    memset(&f, 0, sizeof(f));

    if (gx_eq(name, "Me") && pl->mod->is_class)
    {
        r.kind = R_OBJECT;
        r.mod = pl->mod;
        return r;
    }

    /* The procedure's own */
    if ((pm = i_param(pl->proc, name)) != NULL)
    {
        i_loc(loc, pl->mod, pm->line, pm->col);
        return i_of_type(pl->nb, &pm->ty);
    }
    if (pl->proc != NULL)
    {
        f.name = name;
        f.line = pl->line;
        i_walk(&pl->proc->body, i_find_local, &f);
        if (f.decl != NULL)
        {
            i_loc(loc, pl->mod, f.decl->line, f.decl->col);
            return i_of_type(pl->nb, &f.decl->ty);
        }
        if (pl->proc->is_func && gx_eq(pl->proc->name, name))
        {
            i_loc(loc, pl->mod, pl->proc->line, pl->proc->col);
            return i_of_type(pl->nb, &pl->proc->ret);
        }
    }

    /* The module's own, private ones too */
    {
        Ref self;
        memset(&self, 0, sizeof(self));
        self.kind = pl->mod->is_class ? R_OBJECT : R_MODULE;
        self.mod = pl->mod;
        r = i_member(pl, &self, name, loc);
        if (r.kind != R_NONE || i_mod_decl(pl->mod, name, 0) != NULL || i_mod_proc(pl->mod, name, 0) != NULL)
            return r;
        if (pl->mod->is_class && i_enum(pl->mod, name, 0) != NULL)
        {
            r.kind = R_ENUM;
            r.en = i_enum(pl->mod, name, 0);
            i_loc(loc, pl->mod, r.en->line, r.en->col);
            return r;
        }
    }

    /* Modules, and what other modules make public */
    for (i = 0; i < pl->nb->modules.n; ++i)
    {
        Module *mod = pl->nb->modules.p[i];
        if (gx_eq(mod->name, name) && (!mod->is_class || mod->is_form))
        {
            /* A form's name is its default instance */
            r.kind = mod->is_form ? R_OBJECT : R_MODULE;
            r.mod = mod;
            i_loc(loc, mod, 1, 1);
            return r;
        }
    }
    for (i = 0; i < pl->nb->modules.n; ++i)
    {
        Module *mod = pl->nb->modules.p[i];
        Ref m;
        memset(&m, 0, sizeof(m));
        m.kind = R_MODULE;
        m.mod = mod;
        if (mod->is_class || mod == pl->mod)
            continue;
        if (i_mod_decl(mod, name, 1) != NULL || i_mod_proc(mod, name, 1) != NULL || i_enum(mod, name, 1) != NULL)
            return i_member(pl, &m, name, loc);
    }
    for (i = 0; i < pl->nb->modules.n; ++i)
    {
        Module *mod = pl->nb->modules.p[i];
        Udt *u = NULL;
        if (gx_eq(mod->name, name) && mod->is_class)
        {
            /* A class's name: where it is, nothing to complete after it */
            i_loc(loc, mod, 1, 1);
            return r;
        }
        if ((u = i_udt(pl->nb, name)) != NULL && u->mod == mod)
        {
            i_loc(loc, mod, u->line, u->col);
            return r;
        }
    }

    if (gx_eq(name, "Err"))
        r.kind = R_ERR;
    else if (gx_eq(name, "Debug"))
        r.kind = R_DEBUG;
    return r;
}

/*---------------------------------------------------------------------------*/

/* The innermost With's object around the caret */
static Ref i_expr_ref(Place *pl, Expr *e);

static Ref i_with(Place *pl)
{
    Find f;
    Ref none;
    memset(&f, 0, sizeof(f));
    memset(&none, 0, sizeof(none));
    if (pl->proc == NULL)
        return none;
    f.line = pl->line;
    i_walk(&pl->proc->body, i_find_local, &f);
    return f.with != NULL ? i_expr_ref(pl, f.with->a) : none;
}

/*---------------------------------------------------------------------------*/

static Ref i_expr_ref(Place *pl, Expr *e)
{
    Ref r, base;
    memset(&r, 0, sizeof(r));
    if (e == NULL)
        return r;
    switch (e->kind)
    {
    case EX_NAME:
        return i_name(pl, e->s, NULL);
    case EX_CALL:
        return i_expr_ref(pl, e->a);
    case EX_MEMBER:
        base = e->a != NULL ? i_expr_ref(pl, e->a) : i_with(pl);
        return i_member(pl, &base, e->s, NULL);
    case EX_PAREN:
        return i_expr_ref(pl, e->a);
    default:
        return r;
    }
}

/*---------------------------------------------------------------------------*/

/*
 * The chain before the word at the end of text (len bytes): its names, last
 * first, in names; *with when it starts with a dot (a With's object).
 * The word itself: [*word, len).
 */
static int i_chain(NBasic *nb, const char *text, int len, const char **names, int max, int *with, int *word)
{
    int i = len, n = 0;
    while (i > 0 && i_is_ident(text[i - 1]))
        i--;
    *word = i;
    *with = 0;
    while (i > 0 && text[i - 1] == '.' && n < max)
    {
        int end;
        i--;
        /* f(x).y: the call's arguments do not matter */
        if (i > 0 && text[i - 1] == ')')
        {
            int depth = 0;
            while (i > 0)
            {
                char c = text[--i];
                if (c == ')')
                    depth++;
                else if (c == '(' && --depth == 0)
                    break;
            }
        }
        if (i > 0 && strchr("$%&!#@", text[i - 1]) != NULL && text[i - 1] != '\0')
            i--;
        end = i;
        while (i > 0 && i_is_ident(text[i - 1]))
            i--;
        if (end == i)
        {
            /* A dot after nothing: With's object */
            *with = 1;
            break;
        }
        names[n++] = ar_strndup(nb, text + i, (size_t)(end - i));
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* What the chain names[n-1] ... names[0] stands for */
static Ref i_resolve(Place *pl, const char **names, int n, int with)
{
    Ref r;
    int i;
    if (with)
    {
        r = i_with(pl);
        i = n;
    }
    else
    {
        r = i_name(pl, names[n - 1], NULL);
        i = n - 1;
    }
    while (i > 0 && r.kind != R_NONE)
    {
        i--;
        r = i_member(pl, &r, names[i], NULL);
    }
    return r;
}

/*---------------------------------------------------------------------------*/

static void i_add_decls(Names *ns, Vec *decls, int pub)
{
    int i, k;
    for (i = 0; i < decls->n; ++i)
    {
        Stmt *s = decls->p[i];
        if (pub && s->flag != SC_PUBLIC)
            continue;
        for (k = 0; k < s->decls.n; ++k)
            i_add(ns, ((Decl *)s->decls.p[k])->name);
    }
}

/*---------------------------------------------------------------------------*/

static void i_add_procs(Names *ns, Module *mod, int pub)
{
    int i;
    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        if (!pub || !p->is_private)
            i_add(ns, p->name);
    }
}

/*---------------------------------------------------------------------------*/

static void i_add_enums(Names *ns, Module *mod, int pub, int members)
{
    int i, k;
    for (i = 0; i < mod->enums.n; ++i)
    {
        EnumDef *e = mod->enums.p[i];
        if (pub && e->is_private)
            continue;
        i_add(ns, e->name);
        for (k = 0; members && k < e->members.n; ++k)
            i_add(ns, ((Decl *)e->members.p[k])->name);
    }
}

/*---------------------------------------------------------------------------*/

/* A control's members by VB6's names, from its component's descriptor (ncomp.h) */
static void i_add_control(Names *ns, int kind, const NComp *comp)
{
    if (comp == NULL)
        comp = ncomp_of_kind((uint32_t)kind);
    const NCMember *common = NULL;
    uint32_t i, n = 0;
    if (comp == NULL)
        return;
    common = ncomp_common(comp, &n);
    for (i = 0; i < n; ++i)
    {
        if ((common[i].flags & NCM_HIDDEN) == 0)
            i_add(ns, common[i].basic);
    }
    for (i = 0; i < comp->nmembers; ++i)
    {
        const NCMember *m = &comp->members[i];
        if ((m->flags & (NCM_GET | NCM_SET | NCM_METHOD)) != 0 && (m->flags & NCM_HIDDEN) == 0)
            i_add(ns, m->basic);
    }
}

/*---------------------------------------------------------------------------*/

static void i_add_members(Names *ns, Place *pl, const Ref *r)
{
    int i, pub = r->mod != pl->mod;
    switch (r->kind)
    {
    case R_MODULE:
        i_add_decls(ns, &r->mod->decls, pub);
        i_add_procs(ns, r->mod, pub);
        i_add_enums(ns, r->mod, pub, 0);
        break;
    case R_OBJECT:
        if (r->mod->is_form)
        {
            i_add_list(ns, i_FORM_MEMBERS);
            for (i = 0; i < r->mod->fctls.n; ++i)
                i_add(ns, ((FCtl *)r->mod->fctls.p[i])->name);
        }
        i_add_decls(ns, &r->mod->decls, pub);
        i_add_procs(ns, r->mod, pub);
        break;
    case R_UDT:
        for (i = 0; i < r->udt->members.n; ++i)
            i_add(ns, ((Decl *)r->udt->members.p[i])->name);
        break;
    case R_ENUM:
        for (i = 0; i < r->en->members.n; ++i)
            i_add(ns, ((Decl *)r->en->members.p[i])->name);
        break;
    case R_CONTROL:
        i_add_control(ns, r->ctl, r->comp);
        if (r->array)
        {
            static const char *array[] = {"Index", "Item", "Count", "LBound", "UBound", NULL};
            i_add_list(ns, array);
        }
        break;
    case R_ERR:
        i_add_list(ns, i_ERR_MEMBERS);
        break;
    case R_DEBUG:
        i_add_list(ns, i_DEBUG_MEMBERS);
        break;
    case R_COLL:
        i_add_list(ns, i_COLL_MEMBERS);
        break;
    case R_DLG:
        i_add_list(ns, i_DLG_MEMBERS);
        break;
    default:
        break;
    }
}

/*---------------------------------------------------------------------------*/

static void i_add_local(void *data, Stmt *s)
{
    Names *ns = data;
    int i;
    if (s->kind == ST_DIM || s->kind == ST_CONST)
    {
        for (i = 0; i < s->decls.n; ++i)
            i_add(ns, ((Decl *)s->decls.p[i])->name);
    }
}

/*---------------------------------------------------------------------------*/

/* Every name the place sees */
static void i_add_all(Names *ns, Place *pl)
{
    int i;
    if (pl->proc != NULL)
    {
        for (i = 0; i < pl->proc->params.n; ++i)
            i_add(ns, ((Param *)pl->proc->params.p[i])->name);
        i_walk(&pl->proc->body, i_add_local, ns);
    }

    /* The module's own; a form's controls and Me */
    i_add_decls(ns, &pl->mod->decls, 0);
    i_add_procs(ns, pl->mod, 0);
    i_add_enums(ns, pl->mod, 0, 1);
    for (i = 0; i < pl->mod->types.n; ++i)
        i_add(ns, ((Udt *)pl->mod->types.p[i])->name);
    if (pl->mod->is_class)
        i_add(ns, "Me");
    for (i = 0; pl->mod->is_form && i < pl->mod->fctls.n; ++i)
        i_add(ns, ((FCtl *)pl->mod->fctls.p[i])->name);

    /* The program's modules, classes, forms and what standard modules make public */
    for (i = 0; i < pl->nb->modules.n; ++i)
    {
        Module *mod = pl->nb->modules.p[i];
        int k;
        i_add(ns, mod->name);
        for (k = 0; k < mod->types.n; ++k)
        {
            Udt *u = mod->types.p[k];
            if (!u->is_private)
                i_add(ns, u->name);
        }
        if (mod->is_class || mod == pl->mod)
            continue;
        i_add_decls(ns, &mod->decls, 1);
        i_add_procs(ns, mod, 1);
        i_add_enums(ns, mod, 1, 1);
    }

    for (i = KW_AND; i < KW_LAST; ++i)
        i_add(ns, gx_kwname(i));
    i_add_list(ns, i_WORDS);
    gx_builtin_names(i_add, ns);
}

/*---------------------------------------------------------------------------*/

const char *nbasic_complete(NBasic *nb, const char *pathname, uint32_t line, const char *before)
{
    Place pl;
    Names ns;
    const char *chain[16];
    int len = (int)strlen(before), word = 0, with = 0, n, i;
    Buf out = {NULL, 0, 0};
    char *text;
    i_parse_all(nb);
    if (!i_place(nb, pathname, line, &pl))
        return NULL;

    /* Not in a comment or a string: count the quotes before the caret */
    {
        int quotes = 0;
        for (i = 0; i < len; ++i)
        {
            if (before[i] == '"')
                quotes++;
            else if (before[i] == '\'' && quotes % 2 == 0)
                return NULL;
        }
        if (quotes % 2 == 1)
            return NULL;
    }

    memset(&ns, 0, sizeof(ns));
    ns.nb = nb;
    n = i_chain(nb, before, len, chain, 16, &with, &word);
    ns.prefix = ar_strndup(nb, before + word, (size_t)(len - word));
    if (n > 0 || with)
    {
        Ref r = i_resolve(&pl, chain, n, with);
        i_add_members(&ns, &pl, &r);
    }
    else
    {
        i_add_all(&ns, &pl);
    }

    if (ns.v.n == 0)
        return NULL;
    qsort(ns.v.p, (size_t)ns.v.n, sizeof(void *), i_icmp);
    for (i = 0; i < ns.v.n; ++i)
    {
        if (i > 0)
            buf_add(&out, "\n");
        buf_add(&out, ns.v.p[i]);
    }
    text = ar_strndup(nb, out.p, out.len);
    buf_free(&out);
    return text;
}

/*---------------------------------------------------------------------------*/

int nbasic_definition(NBasic *nb, const char *pathname, uint32_t line, const char *before, const char **defpath, uint32_t *defline, uint32_t *defcol)
{
    Place pl;
    Loc loc;
    const char *chain[16];
    int len = (int)strlen(before), word = 0, with = 0, n;
    const char *name;
    i_parse_all(nb);
    if (!i_place(nb, pathname, line, &pl))
        return 0;
    n = i_chain(nb, before, len, chain, 16, &with, &word);
    if (word == len)
        return 0;
    name = ar_strndup(nb, before + word, (size_t)(len - word));
    memset(&loc, 0, sizeof(loc));
    if (n > 0 || with)
    {
        Ref r = i_resolve(&pl, chain, n, with);
        i_member(&pl, &r, name, &loc);
    }
    else
    {
        i_name(&pl, name, &loc);
    }
    if (loc.path == NULL || loc.line <= 0)
        return 0;
    *defpath = loc.path;
    *defline = (uint32_t)loc.line;
    *defcol = (uint32_t)(loc.col > 0 ? loc.col : 1);
    return 1;
}

/*---------------------------------------------------------------------------*/

/* By GXE number (the descriptors' NC_EV_) */
uint32_t nbasic_form_events(uint32_t kind)
{
    const NComp *comp = ncomp_of_kind(kind);
    return comp != NULL ? ncomp_events(comp) : 0;
}
