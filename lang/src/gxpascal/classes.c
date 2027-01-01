/*
 * AES-X
 * gxPascal: classes and Turbo Pascal's objects: their declarations, members,
 * virtual tables and properties
 *
 * A class is a reference to a C struct that starts with its class table's
 * pointer and holds every field, the ancestors' first. An object (Turbo
 * Pascal's, Pure Pascal's) is the struct itself, a value; when it has virtual
 * methods a _vmt field points at its table, placed where Turbo Pascal puts it:
 * after the fields of the ancestors that had none.
 */

#include "parse.inl"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

int type_isclasslike(const Type *t)
{
    return t != NULL && (t->k == T_CLASS || t->k == T_OBJECT);
}

/*---------------------------------------------------------------------------*/

Sym *class_find(Type *cls, const char *key)
{
    for (; cls != NULL; cls = cls->parent)
    {
        Sym *s;
        if (cls->members == NULL)
            continue;
        s = scope_find(cls->members, key);
        if (s != NULL)
            return s;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

int class_descends(const Type *t, const Type *ancestor)
{
    for (; t != NULL; t = t->parent)
    {
        if (t == ancestor)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static const char *i_visibility_word(P *p, int *vis)
{
    if (TOK.k != TK_ID)
        return NULL;
    if (np_eq(TOK.text, "strict"))
    {
        p_next(p);
        return i_visibility_word(p, vis);
    }
    if (np_eq(TOK.text, "private"))
        *vis = 1;
    else if (np_eq(TOK.text, "protected"))
        *vis = 2;
    else if (np_eq(TOK.text, "public"))
        *vis = 0;
    else if (np_eq(TOK.text, "published"))
        *vis = 3;
    else if (np_eq(TOK.text, "automated"))
        *vis = 0;
    else
        return NULL;
    return TOK.text;
}

/*---------------------------------------------------------------------------*/

static Sym *i_member(P *p, Type *cls, SKind k, const char *name, Pos pos, int vis);
static void i_record_consts(P *p, Type *t, int vis);
static void i_nested_types(P *p, Type *t, int vis);
static void i_body_scope(P *p, Type *t);

static Sym *i_member(P *p, Type *cls, SKind k, const char *name, Pos pos, int vis)
{
    Sym *s;
    const char *key = np_lower(p->np, name);
    Sym *old = scope_find(cls->members, key);
    if (old != NULL && !(old->k == SK_PROC && k == SK_PROC))
        np_error(p->np, pos, "the %s has a member '%s' already", cls->k == T_OBJECT ? "object" : cls->k == T_RECORD ? "record" : "class", name);
    s = ar_alloc(p->np, sizeof(Sym));
    s->k = k;
    s->name = name;
    s->key = key;
    s->unit = p->u;
    s->pos = pos;
    s->visibility = vis;
    s->attrs = p->pendattrs;
    if (old != NULL && k == SK_PROC)
    {
        /* an overload: on the chain of the first */
        Sym *o = old;
        while (o->overload != NULL)
            o = o->overload;
        o->overload = s;
    }
    else
    {
        s->next = cls->members->first;
        cls->members->first = s;
    }
    return s;
}

/*---------------------------------------------------------------------------*/

static int i_same_sig(Proc *a, Proc *b)
{
    int i;
    if (a->nparams != b->nparams)
        return 0;
    for (i = 0; i < a->nparams; i++)
    {
        if (a->params[i].mode != b->params[i].mode || !type_same(a->params[i].ty, b->params[i].ty))
            return 0;
    }
    if ((a->result == NULL) != (b->result == NULL))
        return 0;
    return a->result == NULL || type_same(a->result, b->result);
}

/*---------------------------------------------------------------------------*/

/* The C name a class's members begin with: Unit__TFoo, an instance's own */
static const char *i_owner_cname(P *p, Type *cls)
{
    if (cls->isinst && cls->cname != NULL)
        return cls->cname;
    /* a nested class: its outer type's name in it */
    if (cls->tsym != NULL && cls->tsym->cname != NULL)
        return cls->tsym->cname;
    return ar_printf(p->np, "%s__%s", p->u->cname, cls->tsym != NULL ? cls->tsym->name : "Anon");
}

/*---------------------------------------------------------------------------*/

/* A method's header inside the class: procedure/function/constructor/destructor */
static Proc *i_method(P *p, Type *cls, int vis, int classmethod)
{
    Pos pos = TOK.pos;
    Tok kind = TOK.k;
    const char *name, *start = TOK.at;
    Proc *pr = ar_alloc(p->np, sizeof(Proc));
    Sym *s;
    int k = 0;
    p_next(p);
    name = p_ident(p);
    if (classmethod && (kind == KW_CONSTRUCTOR || kind == KW_DESTRUCTOR))
    {
        /* class constructor, class destructor: run when the unit starts and ends, by names nobody can call (an instance's
           Create may stand beside it); a generic class's instances are the program's */
        Unit *u = cls->isinst && p->np->program != NULL ? p->np->program : p->u;
        name = kind == KW_CONSTRUCTOR ? CLASS_CTOR : CLASS_DTOR;
        vec_push(p->np, kind == KW_CONSTRUCTOR ? &u->classctors : &u->classdtors, pr);
        kind = KW_PROCEDURE;
        pr->isstaticclass = 1;
    }
    if (TOK.k == TK_LT)
    {
        /* procedure Sort<T>(...): a generic method, made for each use */
        p_generic_method_decl(p, cls, kind, classmethod, name, start, pos, vis);
        pr->vslot = -1;
        pr->ofclass = cls;
        return pr;
    }
    p_routine_params(p, &pr->params, &pr->nparams, &pr->result, kind == KW_FUNCTION);
    if (kind == KW_FUNCTION && pr->result == NULL)
    {
        np_error(p->np, pos, "the function '%s' needs a result type", name);
        pr->result = p->np->t_int32;
    }
    p_expect(p, TK_SEMI);
    pr->ofclass = cls;
    pr->isfunc = kind == KW_FUNCTION;
    pr->isctor = kind == KW_CONSTRUCTOR;
    pr->isdtor = kind == KW_DESTRUCTOR;
    pr->isclassmethod = classmethod;
    pr->vslot = -1;
    pr->pos = pos;
    pr->ininterface = 1; /* its body comes later: TFoo.Name */
    /* directives */
    for (;;)
    {
        if (TOK.k != TK_ID)
            break;
        if (np_eq(TOK.text, "virtual") || np_eq(TOK.text, "dynamic"))
            pr->isvirtual = 1;
        else if (np_eq(TOK.text, "override"))
            pr->isoverride = 1;
        else if (np_eq(TOK.text, "abstract"))
            pr->isabstract = 1;
        else if (np_eq(TOK.text, "static"))
            pr->isstaticclass = 1;
        else if (np_eq(TOK.text, "overload"))
            pr->isoverload = 1;
        else if (np_eq(TOK.text, "message"))
        {
            /* message WM_PAINT, message 'text': TObject.Dispatch, DispatchStr find it by that */
            Node *m;
            p_next(p);
            m = p_expr(p);
            if (m->k == E_CONST && m->v.k == V_INT && m->ty->k == T_INT)
            {
                pr->ismsg = 1;
                pr->msgid = m->v.i;
            }
            else if (m->k == E_CONST && m->v.k == V_STR)
            {
                pr->ismsg = 2;
                pr->msgstr = ar_printf(p->np, "%.*s", (int)m->v.slen, m->v.s);
            }
            else if (m->k == E_CONST && m->v.k == V_INT && m->ty->k == T_CHAR)
            {
                pr->ismsg = 2;
                pr->msgstr = ar_printf(p->np, "%c", (int)m->v.i);
            }
            else
                np_error(p->np, m->pos, "message needs a constant number or string");
            if (pr->ismsg != 0 && (cls->k != T_CLASS || pr->isfunc || pr->nparams != 1 || pr->params[0].mode != PM_VAR))
            {
                np_error(p->np, pos, "a message method is a class's procedure with one var parameter");
                pr->ismsg = 0;
            }
            p_expect(p, TK_SEMI);
            continue;
        }
        else if (!(np_eq(TOK.text, "reintroduce") || np_eq(TOK.text, "cdecl") || np_eq(TOK.text, "stdcall") ||
                   np_eq(TOK.text, "pascal") || np_eq(TOK.text, "register") || np_eq(TOK.text, "inline") || np_eq(TOK.text, "final") ||
                   np_eq(TOK.text, "deprecated") || np_eq(TOK.text, "platform")))
            break;
        p_next(p);
        p_expect(p, TK_SEMI);
    }
    s = i_member(p, cls, SK_PROC, name, pos, vis);
    s->proc = pr;
    pr->sym = s;
    if (cls->k == T_INTF)
    {
        /* an interface's method: a slot of its table, written by the classes that implement it */
        pr->isvirtual = 1;
        pr->vslot = cls->vmethods.n;
        vec_push(p->np, &cls->vmethods, pr);
        pr->cname = ar_printf(p->np, "%s__%s", i_owner_cname(p, cls), name);
        s->cname = pr->cname;
        return pr;
    }
    {
        Sym *o = scope_find(cls->members, s->key);
        for (; o != NULL && o != s; o = o->overload)
            k++;
    }
    pr->cname = ar_printf(p->np, "%s__%s", i_owner_cname(p, cls), name);
    if (k > 0)
        pr->cname = ar_printf(p->np, "%s_%d", pr->cname, k);
    s->cname = pr->cname;

    /* the virtual table; Turbo Pascal's objects override by saying virtual again */
    if (pr->isvirtual && !pr->isoverride && cls->k == T_OBJECT && cls->parent != NULL)
    {
        Sym *anc = class_find(cls->parent, s->key);
        for (; anc != NULL && anc->k == SK_PROC; anc = anc->overload)
        {
            if (anc->proc->vslot >= 0)
            {
                pr->isoverride = 1;
                break;
            }
        }
    }
    if (pr->isoverride)
    {
        Sym *anc = cls->parent != NULL ? class_find(cls->parent, s->key) : NULL;
        Proc *found = NULL;
        for (; anc != NULL && anc->k == SK_PROC; anc = anc->overload)
        {
            if (anc->proc->vslot >= 0 && i_same_sig(anc->proc, pr))
            {
                found = anc->proc;
                break;
            }
        }
        if (found == NULL)
            np_error(p->np, pos, "'%s' overrides no virtual method of the ancestors", name);
        else
        {
            pr->vslot = found->vslot;
            pr->overridden = found;
            pr->isvirtual = 1;
            cls->vmethods.p[pr->vslot] = pr;
        }
    }
    else if (pr->isvirtual)
    {
        pr->vslot = cls->vmethods.n;
        vec_push(p->np, &cls->vmethods, pr);
        if (cls->k == T_OBJECT && !cls->hasvmt)
        {
            cls->hasvmt = 1;
            cls->vmtafter = cls->allfields.n;
        }
    }
    if (pr->isabstract && !pr->isvirtual)
        np_error(p->np, pos, "only a virtual method may be abstract");
    if (pr->isctor && cls->k == T_OBJECT && pr->isvirtual)
        np_error(p->np, pos, "an object's constructor cannot be virtual");
    vec_push(p->np, &p->u->procs, pr);
    return pr;
}

/*---------------------------------------------------------------------------*/

static Sym *i_accessor(P *p, Type *cls, Pos *pos)
{
    const char *name;
    Sym *s;
    *pos = TOK.pos;
    name = p_ident(p);
    s = class_find(cls, np_lower(p->np, name));
    if (s == NULL || (s->k != SK_FIELD && s->k != SK_PROC))
    {
        np_error(p->np, *pos, "the class has no field or method '%s'", name);
        return NULL;
    }
    return s;
}

/* read FRect.TopLeft.X: the fields after the first, NULL-ended; NULL when there are none */
static Sym **i_subfields(P *p, Sym *s, Type **ty)
{
    Vec v = {0};
    if (s == NULL || s->k != SK_FIELD)
        return NULL;
    *ty = s->ty;
    while (TOK.k == TK_DOT)
    {
        Pos pos;
        const char *name;
        Sym *f;
        p_next(p);
        pos = TOK.pos;
        name = p_ident(p);
        f = *ty != NULL && (*ty)->k == T_RECORD ? class_find(*ty, np_lower(p->np, name)) : NULL;
        if (f == NULL || f->k != SK_FIELD)
        {
            np_error(p->np, pos, "the record has no field '%s'", name);
            break;
        }
        vec_push(p->np, &v, f);
        *ty = f->ty;
    }
    if (v.n == 0)
        return NULL;
    vec_push(p->np, &v, NULL);
    return (Sym **)v.p;
}

/*---------------------------------------------------------------------------*/

/* After stored: a name by itself, which is a method's that says so, and no constant */
static int i_stored_name(P *p)
{
    Tok k;
    if (TOK.k != TK_ID || np_eq(TOK.text, "true") || np_eq(TOK.text, "false"))
        return 0;
    k = lex_peek(p->lx)->k;
    return k == TK_SEMI || k == TK_ID;
}

/*---------------------------------------------------------------------------*/

/* A property's reader or writer that has overloads (GetP(I): TPage and GetP: Integer): the one
 * with the property's parameters, its index number and, writing, its value */
static Sym *i_accessor_of(Sym *m, const Prop *pp, int writer)
{
    int n = pp->nparams + (pp->hasindex ? 1 : 0) + (writer ? 1 : 0), i;
    Sym *s;
    if (m == NULL || m->k != SK_PROC || m->overload == NULL)
        return m;
    for (s = m; s != NULL; s = s->overload)
    {
        if (s->k != SK_PROC || s->proc->nparams != n || (s->proc->result == NULL) != writer)
            continue;
        for (i = 0; i < pp->nparams && type_same(s->proc->params[i].ty, pp->params[i].ty); i++)
            ;
        if (i == pp->nparams)
            return s;
    }
    return m;
}

static void i_property(P *p, Type *cls, int vis, int classprop)
{
    Pos pos = TOK.pos;
    const char *name;
    Prop *pp = ar_alloc(p->np, sizeof(Prop));
    Sym *s;
    Vec ps = {0};
    int i;
    p_next(p);
    name = p_ident(p);
    if (p_accept(p, TK_LBRACK))
    {
        do
        {
            PMode mode = PM_VALUE;
            Vec names = {0};
            Type *ty;
            if (p_accept(p, KW_CONST))
                mode = PM_CONST;
            else if (p_accept(p, KW_VAR))
                mode = PM_VAR;
            do
                vec_push(p->np, &names, (void *)p_ident(p));
            while (p_accept(p, TK_COMMA));
            p_expect(p, TK_COLON);
            ty = TOK.k == KW_STRING ? p_string_type(p) : p_type(p);
            for (i = 0; i < names.n; i++)
            {
                Param *pa = ar_alloc(p->np, sizeof(Param));
                pa->name = names.p[i];
                pa->ty = ty;
                pa->mode = mode;
                vec_push(p->np, &ps, pa);
            }
        } while (p_accept(p, TK_SEMI));
        p_expect(p, TK_RBRACK);
    }
    if ((TOK.k == TK_SEMI || (TOK.k == TK_ID && (np_eq(TOK.text, "default") || np_eq(TOK.text, "nodefault") || np_eq(TOK.text, "stored")))) && ps.n == 0)
    {
        /* property Name; : an ancestor's, seen more widely; property Name default 1; with
           another default (or stored) */
        Sym *anc = cls->parent != NULL ? class_find(cls->parent, np_lower(p->np, name)) : NULL;
        if (anc == NULL || anc->k != SK_PROPERTY)
        {
            np_error(p->np, pos, "no ancestor has a property '%s'", name);
            while (TOK.k != TK_SEMI && TOK.k != TK_EOF)
                p_next(p);
            p_next(p);
            return;
        }
        s = i_member(p, cls, SK_PROPERTY, name, pos, vis);
        s->ty = anc->ty;
        s->prop = anc->prop;
        if (TOK.k == TK_ID)
        {
            /* its own copy, the reader and writer the ancestor's */
            Prop *np2 = ar_alloc(p->np, sizeof(Prop));
            *np2 = *anc->prop;
            np2->rget = np2->rset = np2->rstored = NULL;
            s->prop = np2;
            while (TOK.k == TK_ID)
            {
                int isdef = np_eq(TOK.text, "default"), isstored = np_eq(TOK.text, "stored");
                p_next(p);
                if (isstored && i_stored_name(p))
                {
                    Sym *m = class_find(cls, TOK.key);
                    np2->storedby = m != NULL && m->k == SK_PROC ? m : NULL;
                    np2->notstored = 0;
                    p_next(p);
                }
                else if (isdef || isstored)
                {
                    Node *v = p_expr(p);
                    if (isdef && v->k == E_CONST && v->v.k == V_INT)
                        np2->hasdefault = 1, np2->defvalue = v->v.i;
                    if (isstored && v->k == E_CONST && v->v.k == V_INT)
                        np2->notstored = v->v.i == 0;
                }
                else
                    np2->hasdefault = 0;
            }
        }
        p_expect(p, TK_SEMI);
        return;
    }
    p_expect(p, TK_COLON);
    s = i_member(p, cls, SK_PROPERTY, name, pos, vis);
    s->ty = TOK.k == KW_STRING ? p_string_type(p) : p_type(p);
    s->prop = pp;
    s->classvar = classprop;
    pp->nparams = ps.n;
    pp->params = ar_alloc(p->np, sizeof(Param) * (size_t)(ps.n ? ps.n : 1));
    for (i = 0; i < ps.n; i++)
        pp->params[i] = *(Param *)ps.p[i];
    for (;;)
    {
        Pos apos;
        if (TOK.k != TK_ID)
            break;
        if (np_eq(TOK.text, "read"))
        {
            Type *rt = NULL;
            p_next(p);
            pp->read = i_accessor_of(i_accessor(p, cls, &apos), pp, 0);
            pp->rsub = i_subfields(p, pp->read, &rt);
            if (pp->read != NULL && pp->read->k == SK_FIELD && !type_same(rt, s->ty) && rt->k != s->ty->k)
                np_error(p->np, apos, "the field '%s' is not %s", pp->read->name, type_name(p->np, s->ty));
        }
        else if (np_eq(TOK.text, "write"))
        {
            Type *wt = NULL;
            p_next(p);
            pp->write = i_accessor_of(i_accessor(p, cls, &apos), pp, 1);
            pp->wsub = i_subfields(p, pp->write, &wt);
        }
        else if (np_eq(TOK.text, "index"))
        {
            p_next(p);
            pp->hasindex = 1;
            pp->index = p_constint(p, NULL);
        }
        else if (np_eq(TOK.text, "default") || np_eq(TOK.text, "stored") || np_eq(TOK.text, "nodefault") || np_eq(TOK.text, "implements"))
        {
            int isdef = np_eq(TOK.text, "default"), isstored = np_eq(TOK.text, "stored");
            p_next(p);
            if (TOK.k == TK_SEMI && isdef)
            {
                /* property Items[...]: T read ...; default; */
                if (ps.n == 0)
                    np_error(p->np, pos, "only an array property can be the default");
                pp->isdefault = 1;
                break;
            }
            if (isstored && i_stored_name(p))
            {
                /* stored IsXStored: a method saying so */
                Sym *m = class_find(cls, TOK.key);
                pp->storedby = m != NULL && m->k == SK_PROC ? m : NULL;
                p_next(p);
            }
            else if (TOK.k != TK_SEMI)
            {
                Node *v = p_expr(p);
                if (isdef && v->k == E_CONST && (v->v.k == V_INT || v->v.k == V_SET))
                {
                    pp->hasdefault = 1;
                    pp->defvalue = v->v.k == V_INT ? v->v.i : (int64_t)(v->v.set[0] | ((uint64_t)v->v.set[1] << 8) | ((uint64_t)v->v.set[2] << 16) | ((uint64_t)v->v.set[3] << 24));
                }
                if (isstored && v->k == E_CONST && v->v.k == V_INT && v->v.i == 0)
                    pp->notstored = 1;
            }
        }
        else
            break;
    }
    p_expect(p, TK_SEMI);
    if (TOK.k == TK_ID && np_eq(TOK.text, "default") && lex_peek(p->lx)->k == TK_SEMI)
    {
        p_next(p);
        p_next(p);
        if (ps.n == 0)
            np_error(p->np, pos, "only an array property can be the default");
        pp->isdefault = 1;
    }
    if (pp->read == NULL && pp->write == NULL)
        np_error(p->np, pos, "the property '%s' needs read or write", name);
}

/*---------------------------------------------------------------------------*/

static void i_fields(P *p, Type *cls, int vis, int classvar)
{
    Vec names = {0}, poss = {0};
    Type *ty;
    int i;
    do
    {
        Pos *pos = ar_alloc(p->np, sizeof(Pos));
        *pos = TOK.pos;
        vec_push(p->np, &names, (void *)p_ident(p));
        vec_push(p->np, &poss, pos);
    } while (p_accept(p, TK_COMMA));
    p_expect(p, TK_COLON);
    ty = TOK.k == KW_STRING ? p_string_type(p) : p_type(p);
    if (TOK.k == TK_SEMI && lex_peek(p->lx)->k == TK_ID && np_eq(lex_peek(p->lx)->text, "static"))
    {
        /* Free Pascal's X: T; static; -- a class var */
        p_next(p);
        p_next(p);
        classvar = 1;
    }
    for (i = 0; i < names.n; i++)
    {
        if (classvar)
        {
            /* class var: one variable for the whole class */
            Sym *s = i_member(p, cls, SK_VAR, names.p[i], *(Pos *)poss.p[i], vis);
            s->ty = ty;
            s->classvar = 1;
            s->cname = ar_printf(p->np, "%s__%s", i_owner_cname(p, cls), s->name);
            vec_push(p->np, &p->u->vars, s);
        }
        else
        {
            Sym *s = i_member(p, cls, SK_FIELD, names.p[i], *(Pos *)poss.p[i], vis);
            int j, dup = 0;
            s->ty = ty;
            /* an ancestor's field of the same name (private there): another C name */
            for (j = 0; j < cls->allfields.n; j++)
                dup |= np_eq(((Sym *)cls->allfields.p[j])->name, s->name);
            s->cname = dup ? ar_printf(p->np, "%s_%d", s->name, cls->allfields.n) : NULL;
            vec_push(p->np, &cls->allfields, s);
            if (ty->managed)
                cls->managed = 1;
        }
    }
    /* the last field's semicolon may be left out before end (ObjectGEM's TEvent) */
    if (TOK.k != KW_END)
        p_expect(p, TK_SEMI);
}

/*---------------------------------------------------------------------------*/

/*
 * class[(Parent)] members end, object[(Parent)] members end; t is the type made
 * for the name (so the members can name it), or a forward declaration's.
 */
/* Does a class (or an ancestor) say it implements interface it, or an interface descended from it? */
static int i_implements(Type *cls, Type *it)
{
    int i;
    for (; cls != NULL; cls = cls->parent)
    {
        for (i = 0; i < cls->intfs.n; i++)
        {
            if (class_descends(cls->intfs.p[i], it))
                return 1;
        }
    }
    return 0;
}

int class_implements(Type *cls, Type *it)
{
    return i_implements(cls, it);
}

/*---------------------------------------------------------------------------*/

/* The class's method for an interface's: by name and parameters */
Proc *class_intf_method(Type *cls, Proc *im)
{
    Sym *s = class_find(cls, im->sym->key);
    for (; s != NULL && s->k == SK_PROC; s = s->overload)
    {
        if (i_same_sig(s->proc, im) && !s->proc->isclassmethod)
            return s->proc;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static void i_check_intfs(P *p, Type *t, Pos pos)
{
    int i, j;
    for (i = 0; i < t->intfs.n; i++)
    {
        Type *it = t->intfs.p[i];
        for (j = 0; j < it->vmethods.n; j++)
        {
            Proc *im = it->vmethods.p[j];
            if (class_intf_method(t, im) == NULL)
                np_error(p->np, pos, "the class '%s' does not have %s's method '%s' (with its parameters)", type_name(p->np, t), type_name(p->np, it), im->sym->name);
        }
    }
}

/*---------------------------------------------------------------------------*/

void p_nest_end(P *p, Scope *outer)
{
    Scope *ns = p->scope;
    Sym *s, *next;
    if (ns == outer || ns == NULL || ns->nestof == NULL)
    {
        p->scope = outer;
        return;
    }
    for (s = ns->first; s != NULL; s = next)
    {
        next = s->next;
        /* the nested types' and constants' copies stay; the rest (enum values) goes out */
        if ((s->k == SK_TYPE || s->k == SK_CONST) && ns->nestof->members != NULL && scope_find(ns->nestof->members, s->key) != NULL)
            continue;
        s->next = outer->first;
        outer->first = s;
    }
    p->scope = outer;
}

/*---------------------------------------------------------------------------*/

void p_class_body(P *p, Type *t)
{
    Scope *outer = p->scope;
    if (p->u->rttivisset && !t->rttivisset)
    {
        memcpy(t->rttivis, p->u->rttivis, sizeof(t->rttivis));
        t->rttivisset = 1;
    }
    int isobject = t->k == T_OBJECT;
    int isintf = t->k == T_INTF;
    int vis = isobject || isintf ? 0 : 3;
    int i;
    Type *parent = NULL;
    Pos bodypos = TOK.pos;
    if (p_accept(p, TK_LPAREN))
    {
        int first = 1;
        do
        {
            Pos pos = TOK.pos;
            Type *pt = p_type(p);
            if (pt->isforward)
                np_error(p->np, pos, "'%s' is not declared fully yet", type_name(p->np, pt));
            else if (isintf)
            {
                if (pt->k != T_INTF || !first)
                    np_error(p->np, pos, "an interface descends from one interface");
                else
                    parent = pt;
            }
            else if (pt->k == T_INTF && !isobject)
                vec_push(p->np, &t->intfs, pt);
            else if (!first || (isobject && pt->k != T_OBJECT) || (!isobject && pt->k != T_CLASS))
                np_error(p->np, pos, isobject ? "an object descends from an object" : "a class descends from a class");
            else
                parent = pt;
            first = 0;
        } while (p_accept(p, TK_COMMA));
        p_expect(p, TK_RPAREN);
    }
    if (parent == NULL && !isobject && !isintf && p->np->t_tobject != NULL && t != p->np->t_tobject)
        parent = p->np->t_tobject;
    if (parent == NULL && isintf && p->np->t_iinterface != NULL && t != p->np->t_iinterface)
        parent = p->np->t_iinterface;
    /* ['{GUID}']: GetInterface finds the interface by it */
    if (isintf && TOK.k == TK_LBRACK)
    {
        Node *g;
        p_next(p);
        g = p_expr(p);
        if (g->k == E_CONST && g->v.k == V_STR)
            t->guid = ar_strndup(p->np, g->v.s, (size_t)g->v.slen);
        p_expect(p, TK_RBRACK);
    }
    t->parent = parent;
    t->isforward = 0;
    if (t->members == NULL)
    {
        t->members = ar_alloc(p->np, sizeof(Scope));
        t->members->unit = p->u;
    }
    if (parent != NULL)
    {
        for (i = 0; i < parent->vmethods.n; i++)
            vec_push(p->np, &t->vmethods, parent->vmethods.p[i]);
        for (i = 0; i < parent->allfields.n; i++)
            vec_push(p->np, &t->allfields, parent->allfields.p[i]);
        t->hasvmt = parent->hasvmt;
        t->vmtafter = parent->vmtafter;
        t->managed = parent->managed;
    }
    /* class(TBase); : complete and empty */
    if (TOK.k == TK_SEMI && (parent != NULL || t->intfs.n > 0))
    {
        i_check_intfs(p, t, bodypos);
        return;
    }
    for (;;)
    {
        int classmember = 0;
        /* [Attr]: the member after them has them */
        p->pendattrs = isintf ? NULL : p_attributes(p);
        if (TOK.k == KW_END || TOK.k == TK_EOF)
            break;
        if (i_visibility_word(p, &vis) != NULL)
        {
            p_next(p);
            continue;
        }
        /* Free Pascal's generic function Name<T> (objfpc's word for a generic method) */
        if (TOK.k == TK_ID && np_eq(TOK.text, "generic") && (lex_peek(p->lx)->k == KW_PROCEDURE || lex_peek(p->lx)->k == KW_FUNCTION || lex_peek(p->lx)->k == KW_CLASS))
            p_next(p);
        if (TOK.k == KW_CLASS)
        {
            p_next(p);
            classmember = 1;
        }
        switch ((int)TOK.k)
        {
        case KW_PROCEDURE:
        case KW_FUNCTION:
        case KW_CONSTRUCTOR:
        case KW_DESTRUCTOR:
            i_method(p, t, vis, classmember);
            continue;
        case KW_PROPERTY:
            i_property(p, t, vis, classmember);
            continue;
        case KW_VAR:
            p_next(p);
            while (TOK.k == TK_ID && i_visibility_word(p, &vis) == NULL)
                i_fields(p, t, vis, classmember);
            continue;
        case KW_CONST:
            /* a class's constants (Delphi's): its members */
            i_record_consts(p, t, vis);
            continue;
        case KW_TYPE:
            /* nested types (Delphi's): TOuter.TInner */
            p->pendattrs = NULL;
            i_nested_types(p, t, vis);
            continue;
        case TK_ID:
            if (np_eq(TOK.text, "property"))
            {
                i_property(p, t, vis, classmember);
                continue;
            }
            i_fields(p, t, vis, classmember);
            continue;
        default:
            np_error(p->np, TOK.pos, "a field, method or property expected, not %s", tok_name(TOK.k));
            p_next(p);
            continue;
        }
    }
    p->pendattrs = NULL;
    p_expect(p, KW_END);
    p_nest_end(p, outer);
    t->size = isintf ? p->np->t_ptr->size * 2 : p->np->t_ptr->size;
    if (isintf)
        t->managed = 1;
    else
        i_check_intfs(p, t, bodypos);
}

/*---------------------------------------------------------------------------*/

/* After '=' in a type section: class, class of, class;, object, interface */
Type *p_class_type(P *p, Sym *tsym, Type *forward)
{
    int isobject = TOK.k == KW_OBJECT;
    Type *t;
    if (TOK.k == KW_INTERFACE)
    {
        p_next(p);
        t = forward != NULL ? forward : type_new(p->np, T_INTF);
        t->unit = p->u;
        t->tsym = tsym;
        t->size = p->np->t_ptr->size * 2;
        t->managed = 1;
        if (tsym != NULL)
            tsym->ty = t;
        if (t->members == NULL)
        {
            t->members = ar_alloc(p->np, sizeof(Scope));
            t->members->unit = p->u;
        }
        if (TOK.k == TK_SEMI)
        {
            t->isforward = 1;
            return t;
        }
        p_class_body(p, t);
        if (tsym != NULL && p->u == p->np->sysunit && np_eq(tsym->name, "IInterface"))
            p->np->t_iinterface = t;
        return t;
    }
    p_next(p);
    /* class sealed, class abstract (Delphi's): read as class */
    if (TOK.k == TK_ID && (np_eq(TOK.text, "sealed") || np_eq(TOK.text, "abstract")) && lex_peek(p->lx)->k != TK_COLON && lex_peek(p->lx)->k != TK_COMMA)
        p_next(p);
    if (!isobject && TOK.k == KW_OF)
    {
        Pos pos;
        Type *c;
        p_next(p);
        pos = TOK.pos;
        if (TOK.k == TK_ID && lex_peek(p->lx)->k == TK_SEMI && p_lookup(p, TOK.key, NULL) == NULL && p_autouse(p, TOK.key) == NULL)
        {
            /* class of TFoo, with TFoo only later in the section: declared now, as TFoo = class; does */
            const char *cname = p_ident(p);
            Sym *cs = p_declare(p, p->scope, SK_TYPE, cname, pos);
            c = type_new(p->np, T_CLASS);
            c->unit = p->u;
            c->tsym = cs;
            c->size = p->np->t_ptr->size;
            c->isforward = 1;
            c->members = ar_alloc(p->np, sizeof(Scope));
            c->members->unit = p->u;
            cs->ty = c;
            if (p->proc == NULL)
                vec_push(p->np, &p->u->types, c);
        }
        else
            c = p_type(p);
        if (c->k != T_CLASS)
            np_error(p->np, pos, "class of needs a class");
        t = type_new(p->np, T_CLASSREF);
        t->base = c;
        t->size = p->np->t_ptr->size;
        t->unit = p->u;
        return t;
    }
    t = forward != NULL ? forward : type_new(p->np, isobject ? T_OBJECT : T_CLASS);
    t->unit = p->u;
    t->tsym = tsym;
    t->size = isobject ? 0 : p->np->t_ptr->size;
    if (tsym != NULL)
        tsym->ty = t;
    if (!isobject && TOK.k == TK_SEMI)
    {
        /* class; : declared now, its body later in the same section */
        t->isforward = 1;
        if (t->members == NULL)
        {
            t->members = ar_alloc(p->np, sizeof(Scope));
            t->members->unit = p->u;
        }
        return t;
    }
    p_class_body(p, t);
    if (tsym != NULL && p->u->issystem == 0 && np_eq(tsym->name, "TObject") && p->u == p->np->sysunit)
        p->np->t_tobject = t;
    return t;
}

/*---------------------------------------------------------------------------*/
/* Records with methods (Delphi's advanced records) */

static int i_is_word(P *p, const char *w)
{
    return TOK.k == TK_ID && np_eq(TOK.text, w);
}

/*---------------------------------------------------------------------------*/

int p_record_word(P *p)
{
    Tok nx;
    switch ((int)TOK.k)
    {
    case KW_PROCEDURE:
    case KW_FUNCTION:
    case KW_CONSTRUCTOR:
    case KW_DESTRUCTOR:
    case KW_PROPERTY:
    case KW_CLASS:
    case KW_CONST:
    case KW_VAR:
        return 1;
    case TK_ID:
        nx = lex_peek(p->lx)->k;
        if (nx == TK_COLON || nx == TK_COMMA)
            return 0;
        return i_is_word(p, "private") || i_is_word(p, "protected") || i_is_word(p, "public") || i_is_word(p, "published") || i_is_word(p, "strict") || i_is_word(p, "property");
    default:
        return 0;
    }
}

/*---------------------------------------------------------------------------*/

/* class operator Add(const A, B: TVec): TVec; its key "operator add", its C name ..._op_Add */
static void i_operator(P *p, Type *t, int vis)
{
    static const char *const ops[] = {"Add", "Subtract", "Multiply", "Divide", "IntDivide", "Modulus", "Negative", "Positive", "LogicalNot",
        "LogicalAnd", "LogicalOr", "LogicalXor", "BitwiseAnd", "BitwiseOr", "BitwiseXor", "LeftShift", "RightShift", "Equal", "NotEqual",
        "LessThan", "LessThanOrEqual", "GreaterThan", "GreaterThanOrEqual", "Implicit", "Explicit", "In", "Inc", "Dec", "Trunc", "Round", NULL};
    /* Free Pascal's management operators: procedures of a var T (Copy's: constref source, var destination) */
    static const char *const mops[] = {"Initialize", "Finalize", "AddRef", "Copy", NULL};
    Pos pos = TOK.pos;
    const char *name;
    Proc *pr = ar_alloc(p->np, sizeof(Proc));
    Sym *s, *old;
    int i, k = 0, m;
    p_next(p);
    name = p_ident(p);
    for (m = 0; mops[m] != NULL && !np_eq(mops[m], name); m++)
        ;
    for (i = 0; ops[i] != NULL && !np_eq(ops[i], name); i++)
        ;
    if (mops[m] != NULL)
        name = mops[m];
    else if (ops[i] == NULL)
        np_error(p->np, pos, "'%s' is no operator a record may have", name);
    else
        name = ops[i];
    p_routine_params(p, &pr->params, &pr->nparams, &pr->result, mops[m] == NULL);
    if (mops[m] != NULL)
    {
        int ok = pr->result == NULL;
        if (m < 3)
            ok = ok && pr->nparams == 1 && pr->params[0].mode == PM_VAR && type_same(pr->params[0].ty, t);
        else
        {
            ok = ok && pr->nparams == 2 && pr->params[0].mode != PM_VAR && pr->params[0].mode != PM_OUT && type_same(pr->params[0].ty, t) &&
                 pr->params[1].mode == PM_VAR && type_same(pr->params[1].ty, t);
            /* (the source by its address, as constref has it) */
            if (pr->nparams >= 1)
                pr->params[0].mode = PM_VAR;
        }
        if (!ok)
            np_error(p->np, pos, m < 3 ? "the operator %s is a procedure of one var parameter of the record's type"
                                       : "the operator %s is a procedure (constref Source: the record's type; var Dest: the record's type)", name);
        else if (t->mop[m] != NULL)
            np_error(p->np, pos, "the record has an operator %s already", name);
        else
            t->mop[m] = pr;
    }
    else if (pr->result == NULL)
    {
        np_error(p->np, pos, "the operator '%s' needs a result type", name);
        pr->result = t;
    }
    p_expect(p, TK_SEMI);
    while (TOK.k == TK_ID && (np_eq(TOK.text, "overload") || np_eq(TOK.text, "inline")))
    {
        p_next(p);
        p_expect(p, TK_SEMI);
    }
    pr->ofclass = t;
    pr->isfunc = mops[m] == NULL;
    pr->isclassmethod = 1;
    pr->isstaticclass = 1;
    pr->isoperator = 1;
    pr->vslot = -1;
    pr->pos = pos;
    pr->ininterface = 1;
    s = ar_alloc(p->np, sizeof(Sym));
    s->k = SK_PROC;
    s->name = name;
    s->key = ar_printf(p->np, "operator %s", np_lower(p->np, name));
    s->unit = p->u;
    s->pos = pos;
    s->visibility = vis;
    s->proc = pr;
    pr->sym = s;
    old = scope_find(t->members, s->key);
    if (old != NULL)
    {
        Sym *o = old;
        k = 1;
        while (o->overload != NULL)
            o = o->overload, k++;
        o->overload = s;
    }
    else
    {
        s->next = t->members->first;
        t->members->first = s;
    }
    pr->cname = ar_printf(p->np, "%s__op_%s", i_owner_cname(p, t), name);
    if (k > 0)
        pr->cname = ar_printf(p->np, "%s_%d", pr->cname, k);
    s->cname = pr->cname;
    vec_push(p->np, &p->u->procs, pr);
}

/*---------------------------------------------------------------------------*/

/* const X = value; inside a record: its constants */
static void i_record_consts(P *p, Type *t, int vis)
{
    p_next(p);
    i_body_scope(p, t);
    while (TOK.k == TK_ID && !p_record_word(p))
    {
        Pos pos = TOK.pos;
        const char *name = p_ident(p);
        Node *e;
        Sym *s, *copy;
        Type *ty = NULL;
        /* a typed constant (X: Integer = 1): a constant of that type */
        if (p_accept(p, TK_COLON))
            ty = p_type(p);
        p_expect(p, TK_EQ);
        e = p_constexpr(p);
        if (ty != NULL)
        {
            Node *c = e;
            e = p_convert(p, e, ty, "the constant");
            /* X: Single = 0.1: the nearest Single, known now */
            if (e->k != E_CONST && c->k == E_CONST && c->v.k == V_REAL && ty->k == T_REAL)
            {
                e = p_const_node(p, ty, pos);
                e->v = c->v;
                if (ty->isreal32)
                    e->v.r = (double)(float)c->v.r;
            }
        }
        s = i_member(p, t, SK_CONST, name, pos, vis);
        if (e->k != E_CONST)
            np_error(p->np, pos, "'%s' needs a value known when compiling", name);
        s->ty = e->ty;
        s->v = e->v;
        /* seen by what follows in the body (a parameter's default value) */
        copy = ar_alloc(p->np, sizeof(Sym));
        *copy = *s;
        copy->next = p->scope->first;
        p->scope->first = copy;
        p_expect(p, TK_SEMI);
    }
}

/*---------------------------------------------------------------------------*/

/* A C name made of Pascal names: a generic instance's (TList<Integer>) characters C has not as _ */
static const char *i_cident(P *p, const char *s)
{
    char *r = ar_strdup(p->np, s), *q;
    for (q = r; *q != '\0'; q++)
    {
        if (!isalnum((unsigned char)*q) && *q != '_')
            *q = '_';
    }
    return r;
}

/* the body's own scope: its nested types and constants seen by what follows in it */
static void i_body_scope(P *p, Type *t)
{
    if (p->scope->nestof != t)
    {
        Scope *ns = ar_alloc(p->np, sizeof(Scope));
        ns->parent = p->scope;
        ns->unit = p->u;
        ns->proc = p->scope->proc;
        ns->nestof = t;
        p->scope = ns;
    }
}

/* type TInner = ...; inside a class or record: members of it, their C names its own's */
static void i_nested_types(P *p, Type *t, int vis)
{
    p_next(p);
    i_body_scope(p, t);
    while (TOK.k == TK_ID && !p_record_word(p))
    {
        Pos pos = TOK.pos;
        const char *name = p_ident(p);
        Sym *s, *copy;
        Type *nt;
        const char *cname = i_cident(p, ar_printf(p->np, "%s__%s_%s", p->u->cname, t->tsym != NULL ? t->tsym->name : "Anon", name));
        p_expect(p, TK_EQ);
        s = i_member(p, t, SK_TYPE, name, pos, vis);
        if ((TOK.k == KW_CLASS || TOK.k == KW_RECORD || TOK.k == KW_TYPE) && lex_peek(p->lx)->k == TK_ID && np_eq(lex_peek(p->lx)->text, "helper"))
        {
            /* a nested class, record or type helper */
            nt = p_helper(p, s);
        }
        else if ((TOK.k == KW_CLASS || TOK.k == KW_OBJECT || TOK.k == KW_INTERFACE) && lex_peek(p->lx)->k != KW_OF && lex_peek(p->lx)->k != TK_SEMI)
        {
            /* a nested class: named before its body (its methods' C names have its outer type's) */
            s->cname = cname;
            nt = p_class_type(p, s, NULL);
            if (nt->k != T_CLASSREF && p->proc == NULL)
                vec_push(p->np, &p->u->types, nt);
        }
        else
            nt = p_type(p);
        s->ty = nt;
        copy = ar_alloc(p->np, sizeof(Sym));
        *copy = *s;
        copy->next = p->scope->first;
        p->scope->first = copy;
        if (nt->tsym == NULL)
        {
            nt->tsym = s;
            /* its C name: the outer type's and its own (two classes may each have a TItem) */
            if (nt->k != T_CLASS && nt->k != T_OBJECT && nt->k != T_INTF && nt->cname == NULL)
                nt->cname = cname;
            if (nt->unit == p->u && p->proc == NULL && (nt->k == T_RECORD || nt->k == T_ARRAY || nt->k == T_PROC || nt->k == T_ENUM || nt->k == T_DYN || nt->k == T_PTR || nt->k == T_SSTR || nt->k == T_SET || nt->k == T_INT))
                vec_push(p->np, &p->u->types, nt);
        }
        p_expect(p, TK_SEMI);
    }
}

/*---------------------------------------------------------------------------*/

int p_record_member(P *p, Type *t, int *vis)
{
    int classmember = 0;
    Pos pos = TOK.pos;
    if (i_visibility_word(p, vis) != NULL)
    {
        p_next(p);
        return 1;
    }
    if (TOK.k == KW_CLASS)
    {
        p_next(p);
        classmember = 1;
        if (i_is_word(p, "operator"))
        {
            i_operator(p, t, *vis);
            return 1;
        }
    }
    switch ((int)TOK.k)
    {
    case KW_PROCEDURE:
    case KW_FUNCTION:
    case KW_CONSTRUCTOR:
    case KW_DESTRUCTOR:
    {
        Tok kind = TOK.k;
        Proc *pr = i_method(p, t, *vis, classmember);
        if (kind == KW_DESTRUCTOR && !classmember)
            np_error(p->np, pos, "a record has no destructor");
        if (pr->isvirtual || pr->isabstract)
            np_error(p->np, pos, "a record's methods are not virtual");
        pr->isvirtual = 0;
        pr->vslot = -1;
        /* a record's constructor: a method on the record; TRec.Create(...) makes one */
        if (pr->isctor)
        {
            pr->isctor = 0;
            pr->isrecctor = 1;
            if (classmember)
                np_error(p->np, pos, "a record's constructor is not a class method");
        }
        /* a record's class methods have no Self (Delphi's: static) */
        if (classmember)
            pr->isstaticclass = 1;
        return 1;
    }
    case KW_PROPERTY:
        i_property(p, t, *vis, classmember);
        return 1;
    case KW_CONST:
        i_record_consts(p, t, *vis);
        return 1;
    case KW_TYPE:
        i_nested_types(p, t, *vis);
        return 1;
    case KW_VAR:
        if (!classmember)
            return 0;
        p_next(p);
        while (TOK.k == TK_ID && !p_record_word(p))
            i_fields(p, t, *vis, 1);
        return 1;
    case TK_ID:
        if (i_is_word(p, "property"))
        {
            i_property(p, t, *vis, classmember);
            return 1;
        }
        if (classmember)
        {
            /* class X: Integer: Delphi has no such; a class var */
            i_fields(p, t, *vis, 1);
            return 1;
        }
        return 0;
    default:
        if (classmember)
            np_error(p->np, pos, "a method, property, operator or var expected after 'class'");
        return 0;
    }
}
