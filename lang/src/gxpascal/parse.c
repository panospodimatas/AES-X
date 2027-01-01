/*
 * AES-X
 * gxPascal: units, declarations, types and statements
 */

#include "parse.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

void p_next(P *p)
{
    NPascal *np = p->np;
    lex_next(p->lx);
    /* the editor's caret: the names this place sees */
    if (np->probefile != NULL && np->probeunit == NULL && TOK.pos.file != NULL && (TOK.pos.line > np->probeline || (TOK.pos.line == np->probeline && TOK.pos.col >= np->probecol)) && np_same_file(TOK.pos.file, np->probefile))
    {
        np->probescope = p->scope;
        np->probeunit = p->u;
    }
}

/*---------------------------------------------------------------------------*/

int p_accept(P *p, Tok k)
{
    if (TOK.k == k)
    {
        p_next(p);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

void p_expect(P *p, Tok k)
{
    if (TOK.k == k)
        p_next(p);
    else if (k == TK_GT && TOK.k == KW_SHR && TOK.at != NULL && TOK.at[0] == '>')
    {
        /* TList<TArray<T>>: the '>>' closes two lists; the second '>' stays */
        TOK.k = TK_GT;
        TOK.at++;
        TOK.pos.col++;
    }
    else if (k == TK_GT && TOK.k == TK_GE)
    {
        /* TList<T>=class: the '>' closes the list; the '=' stays */
        TOK.k = TK_EQ;
        if (TOK.at != NULL)
            TOK.at++;
        TOK.pos.col++;
    }
    else
    {
        const char *got = TOK.k == TK_ID ? ar_printf(p->np, "'%s'", TOK.text) : tok_name(TOK.k);
        np_error(p->np, TOK.pos, "%s expected, not %s", tok_name(k), got);
    }
}

/*---------------------------------------------------------------------------*/

const char *p_ident(P *p)
{
    if (TOK.k == TK_ID)
    {
        const char *s = TOK.text;
        p_next(p);
        return s;
    }
    /* words that are reserved in one mode only, and a few the grammar allows as names */
    np_error(p->np, TOK.pos, "a name expected, not %s", tok_name(TOK.k));
    if (TOK.k != TK_EOF && TOK.k != TK_SEMI)
        p_next(p);
    return "_";
}

/*---------------------------------------------------------------------------*/

Mode p_mode(const P *p)
{
    return p->u->mode;
}

/*---------------------------------------------------------------------------*/

Node *node_new(P *p, NKind k, Pos pos)
{
    Node *n = ar_alloc(p->np, sizeof(Node));
    n->k = k;
    n->pos = pos;
    n->temp = -1;
    return n;
}

/*---------------------------------------------------------------------------*/

/* A unit's own symbols: implementation's, then interface's */
static Sym *i_unit_find(Unit *u, const char *key, int own)
{
    Sym *s = NULL;
    if (own && u->impl != NULL)
        s = scope_find(u->impl, key);
    if (s == NULL && u->iface != NULL)
        s = scope_find(u->iface, key);
    return s;
}

/*---------------------------------------------------------------------------*/

Sym *p_lookup(P *p, const char *key, int *withno)
{
    Scope *s;
    Sym *sym;
    int i;
    Mode m = p_mode(p);
    if (withno != NULL)
        *withno = -1;
    for (s = p->scope; s != NULL; s = s->parent)
    {
        if (s->selfclass != NULL)
        {
            /* a method's body: its class's members (through Self), a helper's first */
            Sym *m = s->selfclass->helperfor == NULL ? p_helper_member(p, s->selfclass, key) : NULL;
            if (m == NULL)
                m = class_find(s->selfclass, key);
            if (m != NULL)
            {
                if (withno != NULL)
                    *withno = -2;
                return m;
            }
            continue;
        }
        if (s->withtype != NULL && (type_isclasslike(s->withtype) || (s->withtype->k == T_RECORD && s->withtype->members != NULL)))
        {
            /* a helper's member first, as on Self */
            Sym *m = s->withtype->helperfor == NULL ? p_helper_member(p, s->withtype, key) : NULL;
            if (m == NULL)
                m = class_find(s->withtype, key);
            /* another unit's class's private member is not seen: an outer name is */
            if (m != NULL && m->visibility == 1 && m->unit != NULL && m->unit != p->u && type_isclasslike(s->withtype))
                m = NULL;
            if (m != NULL)
            {
                if (withno != NULL)
                    *withno = s->withtemp;
                return m;
            }
            continue;
        }
        if (s->withtype != NULL)
        {
            Type *t = s->withtype;
            for (i = 0; i < t->nfields; i++)
            {
                if (strcmp(t->fields[i]->key, key) == 0)
                {
                    if (withno != NULL)
                        *withno = s->withtemp;
                    return t->fields[i];
                }
            }
            continue;
        }
        sym = scope_find(s, key);
        if (sym != NULL)
            return sym;
    }
    /* the units used, the last first */
    for (i = p->u->uses.n - 1; i >= 0; i--)
    {
        Unit *v = p->u->uses.p[i];
        int hid = 0, j;
        /* a unit a re-exporting one brought: its name is not this unit's to know (Pure Pascal's vdi()) */
        for (j = 0; j < p->u->hidden.n; j++)
            hid |= p->u->hidden.p[j] == v;
        if (!hid && strcmp(v->key, key) == 0)
        {
            Sym *us = ar_alloc(p->np, sizeof(Sym));
            us->k = SK_UNIT;
            us->name = v->name;
            us->key = v->key;
            us->ofunit = v;
            return us;
        }
        sym = i_unit_find(v, key, 0);
        if (sym != NULL)
            return sym;
    }
    if (strcmp(p->u->key, key) == 0)
    {
        Sym *us = ar_alloc(p->np, sizeof(Sym));
        us->k = SK_UNIT;
        us->name = p->u->name;
        us->key = p->u->key;
        us->ofunit = p->u;
        return us;
    }
    /* string's meaning per unit: {$H-} and the old modes make it short */
    if (MODE_ST(m) && (sym = scope_find(p->np->sysst, key)) != NULL)
        return sym;
    if ((sym = scope_find(MODE_OLD(m) ? p->np->sysold : p->np->sysdelphi, key)) != NULL)
        return sym;
    if ((sym = scope_find(p->np->sysscope, key)) != NULL)
        return sym;
    if (strcmp(key, "system") == 0)
    {
        Sym *us = ar_alloc(p->np, sizeof(Sym));
        us->k = SK_UNIT;
        us->name = "System";
        us->key = "system";
        us->ofunit = p->np->system;
        return us;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

Sym *p_declare(P *p, Scope *s, SKind k, const char *name, Pos pos)
{
    Sym *sym;
    const char *key = np_lower(p->np, name);
    Sym *old = scope_find(s, key);
    /* in a unit's implementation, its interface's names too */
    if (old == NULL && s == p->u->impl && p->u->iface != NULL && s != p->u->iface)
        old = scope_find(p->u->iface, key);
    if (old != NULL && !(old->k == SK_PROC && k == SK_PROC))
        np_error(p->np, pos, "'%s' is declared already", name);
    sym = ar_alloc(p->np, sizeof(Sym));
    sym->k = k;
    sym->name = name;
    sym->key = key;
    sym->unit = p->u;
    sym->owner = p->proc;
    sym->pos = pos;
    sym->next = s->first;
    s->first = sym;
    return sym;
}

/*---------------------------------------------------------------------------*/
/* Types */

/*
 * Delphi's Variant (System's there) is the Variants unit's here: a unit naming it without
 * using that unit uses it now (among its interface's units, so its header has it), and the
 * name is looked up again
 */
Sym *p_autouse(P *p, const char *key)
{
    Unit *v;
    int i;
    if (strcmp(key, "variant") != 0 && strcmp(key, "olevariant") != 0)
        return NULL;
    if (np_eq(p->u->name, "variants"))
        return NULL;
    for (i = 0; i < p->u->uses.n; i++)
    {
        if (np_eq(((Unit *)p->u->uses.p[i])->name, "variants"))
            return NULL;
    }
    v = np_unit(p->np, "Variants", TOK.pos, p->u->path);
    if (v == NULL)
        return NULL;
    vec_push(p->np, &p->u->uses, v);
    for (i = p->u->uses.n - 1; i > p->u->nifaceuses; i--)
        p->u->uses.p[i] = p->u->uses.p[i - 1];
    p->u->uses.p[p->u->nifaceuses] = v;
    p->u->nifaceuses++;
    return p_lookup(p, key, NULL);
}

/* The unit in use that a dotted name says: its own name, or Delphi's (System.SysUtils is SysUtils) */
static Unit *i_dotted_unit(P *p, const char *name)
{
    const char *key = np_lower(p->np, name), *base = np_unit_base(key);
    int i, j, hid;
    for (i = p->u->uses.n - 1; i >= 0; i--)
    {
        Unit *v = p->u->uses.p[i];
        for (j = 0, hid = 0; j < p->u->hidden.n; j++)
            hid |= p->u->hidden.p[j] == v;
        if (!hid && (strcmp(v->key, key) == 0 || strcmp(v->key, base) == 0))
            return v;
    }
    if (strcmp(p->u->key, key) == 0)
        return p->u;
    return NULL;
}

/*---------------------------------------------------------------------------*/

void p_dotted(P *p)
{
    const char *start, *ends[6], *first;
    Sym *s;
    int n;
    if (TOK.k != TK_ID || lex_peek(p->lx)->k != TK_DOT)
        return;
    s = p_lookup(p, TOK.key, NULL);
    /* a variable, a field, a type of that name: its member */
    if (s != NULL && s->k != SK_UNIT)
        return;
    first = TOK.text;
    for (n = lex_dots(p->lx, &start, ends, 6) - 1; n > 0; n--)
    {
        /* System.SysUtils.Format: the unit's name as one, the longest first */
        Unit *v = i_dotted_unit(p, ar_printf(p->np, "%s.%s", first, ar_strndup(p->np, start, (uint32_t)(ends[n - 1] - start))));
        if (v != NULL)
        {
            lex_rename(p->lx, v->name, ends[n - 1]);
            s = NULL;
            break;
        }
    }
    /* Generics.Collections.TList<Integer>: a generic is found by its name alone */
    if ((n > 0 || s != NULL) && lex_dots(p->lx, &start, ends, 1) == 1)
    {
        const char *q = ends[0], *name = ar_strndup(p->np, start, (uint32_t)(ends[0] - start));
        while (*q == ' ')
            q++;
        if (*q == '<' && p_generic_named(p, np_lower(p->np, name)))
        {
            p_next(p);
            p_next(p);
        }
    }
}

/*---------------------------------------------------------------------------*/

static Type *i_named_type(P *p, Pos pos)
{
    const char *name = p_ident(p);
    Sym *sym = p_lookup(p, np_lower(p->np, name), NULL);
    if (sym == NULL)
        sym = p_autouse(p, np_lower(p->np, name));
    if (sym != NULL && sym->k == SK_UNIT && TOK.k == TK_DOT)
    {
        Unit *v = sym->ofunit;
        const char *key;
        p_next(p);
        name = p_ident(p);
        key = np_lower(p->np, name);
        sym = i_unit_find(v, key, 0);
        /* System.Integer: the compiler's own types */
        if (sym == NULL && (v->issystem || v == p->np->sysunit))
        {
            sym = scope_find(MODE_OLD(p_mode(p)) ? p->np->sysold : p->np->sysdelphi, key);
            if (sym == NULL)
                sym = scope_find(p->np->sysscope, key);
        }
    }
    /* TOuter.TInner: a class's or record's nested type */
    while (sym != NULL && sym->k == SK_TYPE && sym->ty != NULL && sym->ty->members != NULL && TOK.k == TK_DOT && lex_peek(p->lx)->k == TK_ID)
    {
        Sym *m = scope_find(sym->ty->members, lex_peek(p->lx)->key);
        if (m == NULL || m->k != SK_TYPE)
            break;
        p_next(p);
        name = p_ident(p);
        sym = m;
    }
    if (sym == NULL)
    {
        np_error(p->np, pos, "unknown type '%s'", name);
        return p->np->t_int32;
    }
    if (sym->k != SK_TYPE)
    {
        np_error(p->np, pos, "'%s' is not a type", name);
        return p->np->t_int32;
    }
    /* a type being declared: TTest = record f: array of TTest end */
    if (sym->ty == NULL || sym->ty->infields)
    {
        np_error(p->np, pos, "the type '%s' cannot be used inside its own declaration (only ^%s can)", name, name);
        return p->np->t_int32;
    }
    return sym->ty;
}

/*---------------------------------------------------------------------------*/

/* The smallest C integer that holds lo..hi */
static void i_int_size(NPascal *np, Type *t)
{
    if (t->lo >= 0 && t->hi <= 255)
        t->size = 1, t->cname = "uint8_t", t->isunsigned = 1;
    else if (t->lo >= -128 && t->hi <= 127)
        t->size = 1, t->cname = "int8_t";
    else if (t->lo >= 0 && t->hi <= 65535)
        t->size = 2, t->cname = "uint16_t", t->isunsigned = 1;
    else if (t->lo >= -32768 && t->hi <= 32767)
        t->size = 2, t->cname = "int16_t";
    else if (t->lo >= 0 && t->hi <= 4294967295LL)
        t->size = 4, t->cname = "uint32_t", t->isunsigned = 1;
    else if (t->lo >= INT32_MIN && t->hi <= INT32_MAX)
        t->size = 4, t->cname = "int32_t";
    else
        t->size = 8, t->cname = "int64_t";
    (void)np;
}

/*---------------------------------------------------------------------------*/

static Type *i_subrange(P *p, Node *lo, Pos pos)
{
    Node *hi;
    Type *t, *host;
    p_expect(p, TK_DOTDOT);
    hi = p_constexpr(p);
    host = type_host(lo->ty);
    if (lo->k != E_CONST || hi->k != E_CONST || !type_ordinal(lo->ty) || !type_ordinal(hi->ty))
    {
        np_error(p->np, pos, "a subrange needs constant ordinal bounds");
        return p->np->t_int32;
    }
    t = type_new(p->np, host->k);
    t->base = host;
    t->lo = lo->v.i;
    t->hi = hi->v.i;
    t->unit = p->u;
    if (t->lo > t->hi)
        np_error(p->np, pos, "the subrange's low bound is above its high bound");
    if (host->k == T_INT)
        i_int_size(p->np, t);
    else
    {
        t->size = host->size;
        t->cname = host->cname;
        t->values = host->values;
        t->nvalues = host->nvalues;
    }
    return t;
}

/*---------------------------------------------------------------------------*/

static Type *i_enum(P *p)
{
    Type *t = type_new(p->np, T_ENUM);
    Vec vals = {0};
    int64_t v = 0;
    Scope *own = NULL;
    if (p->u->scopedenums)
    {
        own = ar_alloc(p->np, sizeof(Scope));
        own->np = p->np;
        own->unit = p->u;
    }
    p_expect(p, TK_LPAREN);
    t->unit = p->u;
    do
    {
        Pos pos = TOK.pos;
        const char *name = p_ident(p);
        Sym *s = p_declare(p, own != NULL ? own : p->scope, SK_CONST, name, pos);
        /* Delphi's explicit values: (a = 1, b = 5); Free Pascal's a := 1 too */
        if (p_accept(p, TK_EQ) || p_accept(p, TK_ASSIGN))
            v = p_constint(p, NULL);
        s->ty = t;
        s->v.k = V_INT;
        s->v.i = v++;
        vec_push(p->np, &vals, s);
    } while (p_accept(p, TK_COMMA));
    p_expect(p, TK_RPAREN);
    t->values = (Sym **)vals.p;
    t->nvalues = vals.n;
    t->lo = vals.n ? ((Sym *)vals.p[0])->v.i : 0;
    t->hi = vals.n ? ((Sym *)vals.p[vals.n - 1])->v.i : 0;
    {
        int i;
        for (i = 0; i < vals.n; i++)
        {
            Sym *s = vals.p[i];
            if (s->v.i < t->lo)
                t->lo = s->v.i;
            if (s->v.i > t->hi)
                t->hi = s->v.i;
        }
    }
    if (t->hi <= 255 && t->lo >= 0 && p->u->enumsize < 2)
        t->size = 1, t->cname = "uint8_t";
    else if (t->hi <= 65535 && t->lo >= 0 && p->u->enumsize < 4)
        t->size = 2, t->cname = "uint16_t";
    else
        t->size = 4, t->cname = "int32_t";
    return t;
}

/*---------------------------------------------------------------------------*/

static int i_type_managed(Type *t)
{
    int i;
    if (t == NULL)
        return 0;
    switch (t->k)
    {
    case T_STR:
    case T_INTF:
    case T_DYN:
        return 1;
    case T_ARRAY:
        return i_type_managed(t->base);
    case T_RECORD:
        if (t->mop[0] != NULL || t->mop[1] != NULL || t->mop[2] != NULL || t->mop[3] != NULL)
            return 1;
        for (i = 0; i < t->nfields; i++)
        {
            if (i_type_managed(t->fields[i]->ty))
                return 1;
        }
        return 0;
    default:
        return 0;
    }
}

/*---------------------------------------------------------------------------*/

/*
 * Attributes: [Name], [Name(args)], [A, B(1)], one group after another, before a type, a
 * member, a parameter. Name is NameAttribute's, else Name's class; one that names no attribute
 * class is left out (as Delphi does, which warns).
 */
Attr *p_attributes(P *p)
{
    Attr *first = NULL, *last = NULL;
    Sym *base = NULL;
    while (TOK.k == TK_LBRACK)
    {
        p_next(p);
        for (;;)
        {
            const char *name, *args = "";
            Sym *s;
            Type *cls = NULL;
            if (TOK.k != TK_ID)
            {
                np_error(p->np, TOK.pos, "an attribute's name expected, not %s", tok_name(TOK.k));
                break;
            }
            name = p_ident(p);
            while (TOK.k == TK_DOT && lex_peek(p->lx)->k == TK_ID)
            {
                p_next(p);
                name = p_ident(p);
            }
            s = p_lookup(p, np_lower(p->np, ar_printf(p->np, "%sattribute", name)), NULL);
            if (s == NULL || s->k != SK_TYPE || s->ty == NULL || s->ty->k != T_CLASS)
                s = p_lookup(p, np_lower(p->np, name), NULL);
            if (base == NULL)
                base = p_lookup(p, "tcustomattribute", NULL);
            if (s != NULL && s->k == SK_TYPE && s->ty != NULL && s->ty->k == T_CLASS && base != NULL && base->ty != NULL && class_descends(s->ty, base->ty))
                cls = s->ty;
            if (TOK.k == TK_LPAREN)
            {
                /* its arguments: their text, read again in the routine that makes it */
                const char *start = TOK.at;
                int depth = 0;
                do
                {
                    if (TOK.k == TK_LPAREN)
                        depth++;
                    else if (TOK.k == TK_RPAREN)
                        depth--;
                    p_next(p);
                } while (depth > 0 && TOK.k != TK_EOF);
                if (start != NULL && TOK.at != NULL && TOK.at > start)
                {
                    const char *end = TOK.at;
                    while (end > start && end[-1] != ')')
                        end--;
                    args = ar_strndup(p->np, start, (size_t)(end - start));
                }
            }
            if (cls != NULL)
            {
                Attr *a = ar_alloc(p->np, sizeof(Attr));
                a->cls = cls;
                a->args = args;
                if (last != NULL)
                    last->next = a;
                else
                    first = a;
                last = a;
            }
            if (!p_accept(p, TK_COMMA))
                break;
        }
        p_expect(p, TK_RBRACK);
    }
    return first;
}

/* Field lists: a; b, c: T; case [tag:] T of v: (fields); ... */
static void i_fields(P *p, Type *rec, Vec *fields, Scope *fs, int64_t variant)
{
    /* a record's methods, properties ... (advanced records) end the fields here */
    for (;;)
    {
        Vec names = {0};
        Vec poss = {0};
        Type *ft;
        int i;
        Attr *attrs = p_attributes(p);
        if (!(TOK.k == TK_ID && (variant != 0 || !p_record_word(p))))
        {
            /* (a method's, a property's: i_member gives them) */
            p->pendattrs = attrs;
            break;
        }
        do
        {
            Pos *pos = ar_alloc(p->np, sizeof(Pos));
            *pos = TOK.pos;
            vec_push(p->np, &names, (void *)p_ident(p));
            vec_push(p->np, &poss, pos);
        } while (p_accept(p, TK_COMMA));
        p_expect(p, TK_COLON);
        ft = p_type(p);
        for (i = 0; i < names.n; i++)
        {
            Sym *f;
            if (scope_find(fs, np_lower(p->np, names.p[i])) != NULL)
                np_error(p->np, *(Pos *)poss.p[i], "the record has a field '%s' already", (char *)names.p[i]);
            f = ar_alloc(p->np, sizeof(Sym));
            f->k = SK_FIELD;
            f->name = names.p[i];
            f->key = np_lower(p->np, f->name);
            f->ty = ft;
            f->unit = p->u;
            f->pos = *(Pos *)poss.p[i];
            f->typedconst = variant; /* which variant part it is in (0 none) */
            f->attrs = attrs;
            f->next = fs->first;
            fs->first = f;
            vec_push(p->np, fields, f);
        }
        if (!p_accept(p, TK_SEMI))
            break;
    }
    if (TOK.k == KW_CASE)
    {
        Type *tagty;
        int arm = 0;
        p_next(p);
        /* case tag: T of, or case T of */
        if (TOK.k == TK_ID && lex_peek(p->lx)->k == TK_COLON)
        {
            Pos pos = TOK.pos;
            const char *name = p_ident(p);
            Sym *f = ar_alloc(p->np, sizeof(Sym));
            p_expect(p, TK_COLON);
            tagty = p_type(p);
            f->k = SK_FIELD;
            f->name = name;
            f->key = np_lower(p->np, name);
            f->ty = tagty;
            f->unit = p->u;
            f->pos = pos;
            f->next = fs->first;
            fs->first = f;
            vec_push(p->np, fields, f);
        }
        else
            tagty = p_type(p);
        if (!type_ordinal(tagty))
            np_error(p->np, TOK.pos, "a variant part's tag must be ordinal");
        p_expect(p, KW_OF);
        while (TOK.k != KW_END && TOK.k != TK_RPAREN && TOK.k != TK_EOF)
        {
            int first = fields->n;
            int i;
            do
            {
                Node *c = p_constexpr(p);
                if (p_accept(p, TK_DOTDOT))
                    (void)p_constexpr(p);
                (void)c;
            } while (p_accept(p, TK_COMMA));
            p_expect(p, TK_COLON);
            p_expect(p, TK_LPAREN);
            arm++;
            i_fields(p, rec, fields, fs, 1000 * ((int64_t)variant + 1) + arm);
            /* the fields of this arm: marked with the arm, so emit.c makes a struct of them */
            for (i = first; i < fields->n; i++)
            {
                Sym *f = fields->p[i];
                if (f->typedconst == 0)
                    f->typedconst = 1000 * ((int64_t)variant + 1) + arm;
            }
            p_expect(p, TK_RPAREN);
            if (!p_accept(p, TK_SEMI))
                break;
        }
    }
}

/*---------------------------------------------------------------------------*/

/*
 * record ... end into t: its fields, and Delphi's methods, properties, constants,
 * class vars and operators among them (members: the fields and those)
 */
static Type *i_record_into(P *p, Type *t)
{
    t->packrec = p->u->packrecords;
    if (p->u->rttivisset && !t->rttivisset)
    {
        memcpy(t->rttivis, p->u->rttivis, sizeof(t->rttivis));
        t->rttivisset = 1;
    }
    Vec fields = {0};
    Scope *outer = p->scope;
    Scope *fs = ar_alloc(p->np, sizeof(Scope));
    int vis = 0;
    fs->unit = p->u;
    p_expect(p, KW_RECORD);
    t->unit = p->u;
    t->members = fs;
    for (;;)
    {
        t->infields = 1;
        i_fields(p, t, &fields, fs, 0);
        t->infields = 0;
        if (TOK.k == KW_END || TOK.k == TK_EOF || TOK.k == KW_CASE)
            break;
        if (TOK.k == KW_VAR)
        {
            /* var: more fields */
            p_next(p);
            continue;
        }
        if (!p_record_member(p, t, &vis))
            break;
        p->pendattrs = NULL;
    }
    if (TOK.k == KW_CASE)
    {
        t->infields = 1;
        i_fields(p, t, &fields, fs, 0);
        t->infields = 0;
    }
    p_expect(p, KW_END);
    p_nest_end(p, outer);
    t->fields = (Sym **)fields.p;
    t->nfields = fields.n;
    t->managed = i_type_managed(t);
    return t;
}

/*---------------------------------------------------------------------------*/

static Type *i_record(P *p)
{
    return i_record_into(p, type_new(p->np, T_RECORD));
}

/*---------------------------------------------------------------------------*/

static Type *i_index_type(P *p)
{
    Pos pos = TOK.pos;
    /* a type name (Boolean, Char, an enum, a subrange), or lo..hi */
    if (TOK.k == TK_ID)
    {
        Sym *s = p_lookup(p, TOK.key, NULL);
        if (s != NULL && s->k == SK_TYPE)
        {
            Token *nx = lex_peek(p->lx);
            if (nx->k != TK_DOTDOT)
            {
                Type *t = p_type(p);
                if (!type_ordinal(t))
                    np_error(p->np, pos, "an array's index must be ordinal");
                return t;
            }
        }
    }
    if (TOK.k == TK_LPAREN)
        return i_enum(p);
    {
        Node *lo = p_constexpr(p);
        return i_subrange(p, lo, pos);
    }
}

/*---------------------------------------------------------------------------*/

static Type *i_array(P *p)
{
    Vec idx = {0};
    Type *elem, *t = NULL;
    int i;
    p_expect(p, KW_ARRAY);
    if (p_accept(p, TK_LBRACK))
    {
        do
            vec_push(p->np, &idx, i_index_type(p));
        while (p_accept(p, TK_COMMA));
        p_expect(p, TK_RBRACK);
    }
    p_expect(p, KW_OF);
    elem = p_type(p);
    if (idx.n == 0)
    {
        t = type_new(p->np, T_DYN);
        t->base = elem;
        t->size = p->np->t_ptr->size;
        t->managed = 1;
        t->unit = p->u;
        return t;
    }
    for (i = idx.n - 1; i >= 0; i--)
    {
        Type *ix = idx.p[i];
        t = type_new(p->np, T_ARRAY);
        t->index = ix;
        t->lo = ix->lo;
        t->hi = ix->hi;
        t->base = elem;
        t->unit = p->u;
        t->size = (int)(elem->size * type_count(ix));
        t->managed = i_type_managed(elem);
        elem = t;
    }
    return t;
}

/*---------------------------------------------------------------------------*/

Type *p_string_type(P *p)
{
    /* string, string[N]; the mode says what plain string is */
    p_expect(p, KW_STRING);
    if (p_accept(p, TK_LBRACK))
    {
        Pos pos = TOK.pos;
        int64_t n = p_constint(p, NULL);
        Type *t;
        p_expect(p, TK_RBRACK);
        if (n < 1 || n > 255)
        {
            np_error(p->np, pos, "a short string holds 1 to 255 characters");
            n = 255;
        }
        if (n == 255)
            return p->np->t_sstr;
        t = type_new(p->np, T_SSTR);
        t->sslen = (int)n;
        t->size = (int)n + 1;
        t->unit = p->u;
        return t;
    }
    if (MODE_ST(p_mode(p)))
        return p->np->t_sstr80;
    return p->u->shortstrings ? p->np->t_sstr : p->np->t_str;
}

/*---------------------------------------------------------------------------*/

/* Pointers to types not declared yet (^TNode before TNode): resolved at the end of the type section */
typedef struct _fwd_t Fwd;
struct _fwd_t
{
    Type *ptr;
    const char *name;
    Pos pos;
};

static Vec *i_fwds = NULL;

/* A record or array made bitpacked: an array's ordinal elements by their bits, its arrays'
 * too (array[A, B] of Boolean); a record's ordinal fields C bit-fields (emit.c) */
void p_bitpack(P *p, Type *t)
{
    (void)p;
    if (t->k == T_RECORD)
    {
        /* each field's place in bits: an ordinal one by its bits, a member of its own (an address
           of its own, as Free Pascal's) when it starts a byte and fills its bytes; the others
           from the next byte; each variant part from the byte after the fixed fields */
        int64_t off = 0, base = 0;
        int i, pass;
        t->packed = 1;
        t->bitpacked = 1;
        for (pass = 0; pass < 2; pass++)
        {
            int arm = -1;
            if (pass == 1)
                base = (off + 7) / 8 * 8;
            for (i = 0; i < t->nfields; i++)
            {
                Sym *f = t->fields[i];
                Type *ft = f->ty;
                if ((pass == 0) != (f->typedconst == 0))
                    continue;
                if (pass == 1 && f->typedconst != arm)
                {
                    arm = f->typedconst;
                    off = base;
                }
                if (type_ordinal(ft))
                {
                    int sg, bits = type_bits(ft, &sg);
                    f->bitw = off % 8 == 0 && bits == ft->size * 8 ? 0 : bits;
                    off += bits;
                }
                else
                {
                    f->bitw = 0;
                    off = (off + 7) / 8 * 8 + (int64_t)(ft->k == T_SET ? 32 : ft->size) * 8;
                }
            }
        }
        return;
    }
    if (t->k != T_ARRAY || t->base == NULL)
        return;
    if (t->base->k == T_ARRAY && t->base->tsym == NULL)
        p_bitpack(p, t->base);
    t->bitpacked = 1;
    if (type_ordinal(t->base))
    {
        int sg, bits = type_bits(t->base, &sg);
        if (bits < t->base->size * 8)
        {
            t->ebits = bits;
            t->esigned = sg;
            t->size = (int)((type_count(t) * bits + 7) / 8);
            return;
        }
    }
    t->size = (int)(type_count(t) * (t->base->k == T_SET ? 32 : t->base->size));
}

Type *p_type(P *p)
{
    Pos pos = TOK.pos;
    Type *t;
    /* Free Pascal's specialize TList<Integer> (objfpc's word for a generic's use) */
    if (TOK.k == TK_ID && np_eq(TOK.text, "specialize") && lex_peek(p->lx)->k == TK_ID)
        p_next(p);
    if (TOK.k == TK_ID && np_eq(TOK.text, "bitpacked") && (lex_peek(p->lx)->k == KW_RECORD || lex_peek(p->lx)->k == KW_ARRAY))
    {
        /* Free Pascal's bitpacked: ordinals by their bits (a record's as C bit-fields, an array's
           elements in a bit string) */
        p_next(p);
        t = p_type(p);
        p_bitpack(p, t);
        return t;
    }
    if (p_accept(p, KW_PACKED))
    {
        /* packed record: no padding (binary files' records); packed arrays and sets as they are --
           bitpacked in Mac Pascal's mode and under {$BITPACKING ON} */
        t = p_type(p);
        if (p->u->bitpacking && (t->k == T_RECORD || t->k == T_ARRAY))
            p_bitpack(p, t);
        else if (t->k == T_RECORD)
            t->packed = 1;
        return t;
    }
    switch ((int)TOK.k)
    {
    case TK_CARET:
    {
        const char *name;
        Sym *s;
        p_next(p);
        t = type_new(p->np, T_PTR);
        t->size = p->np->t_ptr->size;
        t->unit = p->u;
        if (TOK.k == KW_STRING)
        {
            t->base = p_string_type(p);
            return t;
        }
        name = p_ident(p);
        s = p_lookup(p, np_lower(p->np, name), NULL);
        /* TNode = record Next: ^TNode end: TNode has no type yet, so it is a forward
           pointer too, settled at the end of the type section; a type of another unit with
           the name may be the one declared below (PPoint = ^TPoint over Objects' TPoint) */
        if (s != NULL && s->k == SK_TYPE && (i_fwds == NULL || (s->owner == p->proc && s->unit == p->u)) && !(s->ty == NULL && i_fwds != NULL))
            t->base = s->ty;
        else if (i_fwds != NULL)
        {
            Fwd *f = ar_alloc(p->np, sizeof(Fwd));
            f->ptr = t;
            f->name = name;
            f->pos = pos;
            vec_push(p->np, i_fwds, f);
        }
        else
        {
            np_error(p->np, pos, "unknown type '%s'", name);
            t->base = p->np->t_int32;
        }
        return t;
    }
    case KW_ARRAY:
        return i_array(p);
    case KW_RECORD:
        return i_record(p);
    case KW_SET:
    {
        Type *el;
        p_next(p);
        p_expect(p, KW_OF);
        el = p_type(p);
        t = type_new(p->np, T_SET);
        t->base = el;
        t->size = 32;
        t->cname = "NPSet";
        if (type_ordinal(el) && el->lo >= 0 && el->hi <= 255)
        {
            /* Free Pascal's SizeOf: 4 or 32 bytes, or by {$PACKSET n}'s n bytes from the first
               element's (3 is 4) */
            int64_t lo = el->lo, hi = el->hi;
            if (el->k == T_BOOL)
                lo = 0, hi = 1;
            if (p->u->setalloc == 0)
                t->size = hi < 32 ? 4 : 32;
            else
            {
                int64_t bits = p->u->setalloc * 8, base = lo & ~(bits - 1);
                t->size = (int)(p->u->setalloc * ((hi + bits - base) / bits));
                if (t->size == 3)
                    t->size = 4;
            }
        }
        t->unit = p->u;
        if (!type_ordinal(el))
            np_error(p->np, pos, "a set's elements must be ordinal");
        else if (el->lo < 0 || el->hi > 255)
            np_error(p->np, pos, "a set holds elements 0 to 255 only");
        return t;
    }
    case KW_FILE:
        p_next(p);
        if (p_accept(p, KW_OF))
        {
            t = type_new(p->np, T_FILE);
            t->base = p_type(p);
            t->cname = "NPFile";
            t->size = p->np->t_file->size;
            t->unit = p->u;
            return t;
        }
        return p->np->t_file;
    case KW_STRING:
        return p_string_type(p);
    case KW_PROCEDURE:
    case KW_FUNCTION:
    {
        int isfunc = TOK.k == KW_FUNCTION;
        p_next(p);
        t = type_new(p->np, T_PROC);
        t->size = p->np->t_ptr->size;
        t->unit = p->u;
        p_routine_params(p, &t->params, &t->nparams, &t->result, isfunc);
        if (TOK.k == KW_OF)
        {
            p_next(p);
            p_expect(p, KW_OBJECT);
            t->ofobject = 1;
            /* a method pointer: its code and its object */
            t->size = 2 * p->np->t_ptr->size;
        }
        else if (TOK.k == KW_IS && lex_peek(p->lx)->k == TK_ID && np_eq(lex_peek(p->lx)->text, "nested"))
        {
            /* Free Pascal's "is nested": read, a plain procedure type here */
            p_next(p);
            p_next(p);
        }
        /* calling conventions change nothing here */
        while (TOK.k == TK_SEMI && lex_peek(p->lx)->k == TK_ID &&
               (np_eq(lex_peek(p->lx)->text, "cdecl") || np_eq(lex_peek(p->lx)->text, "stdcall") || np_eq(lex_peek(p->lx)->text, "pascal") ||
                np_eq(lex_peek(p->lx)->text, "register") || np_eq(lex_peek(p->lx)->text, "far")))
        {
            p_next(p);
            p_next(p);
        }
        return t;
    }
    case TK_LPAREN:
        return i_enum(p);
    case KW_CLASS:
    case KW_OBJECT:
        t = p_class_type(p, NULL, NULL);
        if (t->k != T_CLASSREF && p->proc == NULL)
            vec_push(p->np, &p->u->types, t);
        return t;
    case TK_ID:
    {
        /* a type name, or a subrange whose low bound is a constant */
        Sym *s;
        p_dotted(p);
        if (lex_peek(p->lx)->k == TK_LT && p_generic_named(p, TOK.key))
            return p_generic_use(p);
        if (np_eq(TOK.text, "reference") && lex_peek(p->lx)->k == KW_TO)
        {
            /* reference to procedure/function (...): an anonymous method's type */
            Param *params;
            int nparams, isfunc;
            Type *result;
            p_next(p);
            p_next(p);
            isfunc = TOK.k == KW_FUNCTION;
            if (TOK.k != KW_FUNCTION && TOK.k != KW_PROCEDURE)
                np_error(p->np, TOK.pos, "reference to procedure or function expected");
            else
                p_next(p);
            p_routine_params(p, &params, &nparams, &result, isfunc);
            return p_ref_type(p, params, nparams, result);
        }
        s = p_lookup(p, TOK.key, NULL);
        if (s == NULL)
            s = p_autouse(p, TOK.key);
        if (s != NULL && s->k == SK_TYPE && s->ty == p->np->t_str && lex_peek(p->lx)->k == TK_LPAREN)
        {
            /* AnsiString(CodePage): a string of that code page (Free Pascal's) */
            Node *c;
            Type *u = type_new(p->np, T_STR);
            int id = u->id;
            p_next(p);
            p_expect(p, TK_LPAREN);
            c = p_constexpr(p);
            p_expect(p, TK_RPAREN);
            *u = *p->np->t_str;
            u->id = id;
            u->tsym = NULL;
            u->rttiid = 0;
            u->unit = p->u;
            if (c == NULL || c->k != E_CONST || c->v.k != V_INT || c->v.i < 0 || c->v.i > 65535)
                np_error(p->np, pos, "AnsiString's code page must be a constant from 0 to 65535");
            else
                u->cp = (int)c->v.i;
            return u;
        }
        if (s != NULL && (s->k == SK_TYPE || s->k == SK_UNIT) && lex_peek(p->lx)->k != TK_DOTDOT && !(s->k == SK_TYPE && lex_peek(p->lx)->k == TK_LPAREN))
            return i_named_type(p, pos);
        if (s == NULL)
        {
            /* no such type: said once, and read on as if it were Integer */
            int nx = lex_peek(p->lx)->k;
            if (nx == TK_SEMI || nx == TK_RPAREN || nx == TK_EQ || nx == TK_COMMA || nx == TK_GT || nx == KW_END)
            {
                np_error(p->np, pos, "unknown type '%s'", TOK.text);
                p_next(p);
                return p->np->t_int32;
            }
        }
        break;
    }
    default:
        break;
    }
    {
        Node *lo = p_constexpr(p);
        return i_subrange(p, lo, pos);
    }
}

/*---------------------------------------------------------------------------*/
/* Declarations */

/* resourcestring and threadvar are names, not words: a section of their own starts there */
/* {$R+}: an ordinal value going into a narrower ordinal (a subrange, a Byte from a LongInt)
   is checked (run-time error 201); E_CONV op 3 */
static Node *i_rangecheck(P *p, Node *v, Type *to, int on)
{
    Type *from;
    Node *n;
    (void)p;
    if (!on || v == NULL || to == NULL || (from = v->ty) == NULL || v->k == E_CONST)
        return v;
    if (!type_ordinal(to) || !type_ordinal(from) || to->k == T_BOOL || from->k == T_BOOL)
        return v;
    if (to->size == 8 || (from->size == 8 && from->isunsigned))
        return v;
    if (to->lo <= from->lo && to->hi >= from->hi)
        return v;
    n = node_new(p, E_CONV, v->pos);
    n->a = v;
    n->ty = to;
    n->op = 3;
    return n;
}

/* Free Pascal's operator + (...): "operator" a routine's word, not a name (operator = (...) in
   Free Pascal's modes only, where it is a word) */
static int i_operator_word(P *p)
{
    Tok nx;
    if (TOK.k != TK_ID || !np_eq(TOK.text, "operator"))
        return 0;
    nx = lex_peek(p->lx)->k;
    if (nx == TK_COLON || nx == TK_COMMA || nx == TK_LT || nx == TK_SEMI || nx == TK_DOT || nx == TK_LPAREN)
        return 0;
    return nx != TK_EQ || p->u->fpcdialect || p_mode(p) == MODE_FPC;
}

static int i_section_word(P *p)
{
    /* also Free Pascal's operator + (...) after a section: a routine */
    return TOK.k == TK_ID && (np_eq(TOK.text, "resourcestring") || np_eq(TOK.text, "threadvar") || i_operator_word(p));
}

/*
 * Free Pascal's linkage after a variable or typed constant: "public [name 'x'];", "export;",
 * "cvar;", "external ['lib'] [name 'x'];". A public one keeps the program's own C name (a library
 * may have the one asked for: Free Pascal's aes unit's aes_global is GemX's libaes's too); an
 * external one is another unit's public variable of that name, or C's.
 */
static void i_linkage(P *p, Sym **syms, int n)
{
    int i, j;
    while (TOK.k == TK_ID && (np_eq(TOK.text, "public") || np_eq(TOK.text, "export") || np_eq(TOK.text, "cvar") || np_eq(TOK.text, "external")))
    {
        int ext = np_eq(TOK.text, "external");
        const char *name = NULL;
        p_next(p);
        if (TOK.k == TK_ID && np_eq(TOK.text, "name"))
        {
            p_next(p);
            if (TOK.k == TK_STR)
            {
                name = TOK.str;
                p_next(p);
            }
        }
        else if (ext && TOK.k == TK_STR)
        {
            /* external 'lib' [name 'x']: the library is the linker's */
            p_next(p);
            if (TOK.k == TK_ID && np_eq(TOK.text, "name"))
            {
                p_next(p);
                if (TOK.k == TK_STR)
                {
                    name = TOK.str;
                    p_next(p);
                }
            }
        }
        for (i = 0; i < n; i++)
        {
            Sym *s = syms[i];
            if (!ext)
            {
                /* public name 'x': a unit's external variable may be this one */
                if (name != NULL && n == 1)
                {
                    if (s->cname == NULL)
                        s->cname = ar_printf(p->np, "%s__%s", p->u->cname, s->name);
                    vec_push(p->np, &p->np->pubnames, (void *)name);
                    vec_push(p->np, &p->np->pubsyms, s);
                }
                continue;
            }
            s->isextern = 1;
            s->extname = name != NULL ? name : s->name;
            for (j = 0; j < p->np->pubnames.n; j++)
                if (strcmp((const char *)p->np->pubnames.p[j], s->extname) == 0)
                    s->extof = p->np->pubsyms.p[j];
        }
        p_expect(p, TK_SEMI);
    }
}

static void i_const_section(P *p)
{
    p_next(p);
    while (TOK.k == TK_ID && !i_section_word(p))
    {
        Pos pos = TOK.pos;
        const char *name = p_ident(p);
        Sym *s;
        if (p_accept(p, TK_COLON))
        {
            /* a typed constant: a variable with a value, kept between calls */
            Type *ty = p_type(p);
            s = p_declare(p, p->scope, SK_VAR, name, pos);
            s->ty = ty;
            s->typedconst = 1;
            p_expect(p, TK_EQ);
            s->init = p_typedconst(p, ty);
            if (p->proc != NULL)
                vec_push(p->np, &p->proc->locals, s);
            else
                vec_push(p->np, &p->u->vars, s);
        }
        else
        {
            Node *e;
            p_expect(p, TK_EQ);
            e = p_constexpr(p);
            s = p_declare(p, p->scope, SK_CONST, name, pos);
            /* Pointer(0): a pointer constant made of a number (ObjectGEM's SIG_DFL) */
            if (e->k == E_CONV && e->ty != NULL && e->ty->k == T_PTR && e->a != NULL && e->a->k == E_CONST && e->a->v.k == V_INT)
            {
                s->ty = e->ty;
                s->v = e->a->v;
            }
            else
            {
                if (e->k != E_CONST)
                    np_error(p->np, pos, "'%s' needs a value known when compiling", name);
                s->ty = e->ty;
                s->v = e->v;
            }
        }
        /* deprecated, platform ... */
        while (TOK.k == TK_ID && (np_eq(TOK.text, "deprecated") || np_eq(TOK.text, "platform") || np_eq(TOK.text, "experimental")))
        {
            p_next(p);
            if (TOK.k == TK_STR)
                p_next(p);
        }
        p_expect(p, TK_SEMI);
        i_linkage(p, &s, 1);
    }
}

/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* Generics: a generic type's text, read again for each instance with its parameters bound */

static void i_method_impl_cls(P *p, Pos pos, Tok kind, Type *cls, const char *cname, int classmethod, int isop, const char *start, Pos spos);

static Type *i_record_into(P *p, Type *t);

static void i_generic_routine(P *p, Pos pos, Tok kind, const char *name, Vec *names, int interface, const char *start, Pos spos, Type *cls, int classmethod);

static void i_proc_body(P *p, Proc *pr, Pos pos);

static Generic *i_generic_find(P *p, const char *key, int n)
{
    Sym *s = p_lookup(p, ar_printf(p->np, "%s`%d", key, n), NULL);
    return s != NULL && s->k == SK_TYPE ? s->gen : NULL;
}

/*---------------------------------------------------------------------------*/

int p_generic_kind(P *p, const char *key)
{
    int n;
    for (n = 1; n <= 6; n++)
    {
        Generic *g = i_generic_find(p, key, n);
        if (g != NULL)
            return g->isroutine ? 2 : 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

int p_generic_named(P *p, const char *key)
{
    int n;
    for (n = 1; n <= 6; n++)
    {
        if (i_generic_find(p, key, n) != NULL)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* The text from TOK (its start, line and path) */
static void i_text_start(P *p, GenText *g)
{
    g->path = TOK.pos.file;
    g->start = TOK.at;
    g->line = TOK.pos.line;
    g->linestart = TOK.at - (TOK.pos.col - 1);
    g->scope = p->scope;
}

/*---------------------------------------------------------------------------*/

/* A type's text, up to its ';': class/record/object/interface ... end, or anything else */
static void i_skip_typedecl(P *p)
{
    int depth = 0, parens = 0;
    for (;;)
    {
        switch ((int)TOK.k)
        {
        case TK_EOF:
            return;
        case TK_SEMI:
            /* (not a parameter list's: reference to procedure(A: T1; B: T2)) */
            if (depth == 0 && parens == 0)
                return;
            break;
        case TK_LPAREN:
            parens++;
            break;
        case TK_RPAREN:
            if (parens > 0)
                parens--;
            break;
        case KW_RECORD:
        case KW_OBJECT:
        case KW_INTERFACE:
            depth++;
            break;
        case KW_CLASS:
        {
            Tok nx = lex_peek(p->lx)->k;
            /* class function ... in a body; at the top (after '=') it is a class whose first
             * member is a method (TBox<T> = class function Make: T; ... end) */
            if (nx == KW_OF || (nx == TK_ID && (np_eq(lex_peek(p->lx)->text, "operator") || np_eq(lex_peek(p->lx)->text, "helper"))))
                break;
            if (depth > 0 && (nx == KW_PROCEDURE || nx == KW_FUNCTION || nx == KW_CONSTRUCTOR || nx == KW_DESTRUCTOR || nx == KW_VAR || nx == KW_PROPERTY))
                break;
            p_next(p);
            if (TOK.k == TK_LPAREN)
            {
                int parens = 0;
                do
                {
                    if (TOK.k == TK_LPAREN)
                        parens++;
                    else if (TOK.k == TK_RPAREN)
                        parens--;
                    p_next(p);
                } while (parens > 0 && TOK.k != TK_EOF);
                /* class(TBase); : no body */
                if (TOK.k == TK_SEMI && depth == 0)
                    return;
            }
            depth++;
            continue;
        }
        case KW_END:
            depth--;
            break;
        default:
            break;
        }
        p_next(p);
    }
}

/*---------------------------------------------------------------------------*/

/*
 * The unit an instance (or a template) is read in: the generic's unit's names in
 * view. Each read its own, as one instance may make another while it is read.
 */
static Unit *i_gen_unit(NPascal *np, Unit **slot, const char *name, Generic *g)
{
    Unit *u = NULL;
    int i;
    if (u == NULL)
    {
        u = ar_alloc(np, sizeof(Unit));
        u->name = name;
        u->key = np_lower(np, name);
        u->cname = name;
        u->path = name;
        u->iface = ar_alloc(np, sizeof(Scope));
        u->iface->np = np;
        u->iface->unit = u;
        u->impl = ar_alloc(np, sizeof(Scope));
        u->impl->np = np;
        u->impl->unit = u;
        u->impl->parent = u->iface;
        *slot = u;
        if (slot == &np->genunit)
            vec_push(np, &np->genunits, u);
    }
    memset(&u->uses, 0, sizeof(u->uses));
    for (i = 0; i < g->unit->uses.n; i++)
        vec_push(np, &u->uses, g->unit->uses.p[i]);
    vec_push(np, &u->uses, g->unit);
    u->nifaceuses = u->uses.n;
    u->mode = g->unit->mode;
    u->shortstrings = g->unit->shortstrings;
    u->iocheck = g->unit->iocheck;
    return u;
}

/*---------------------------------------------------------------------------*/

/* A C-friendly part of a name: letters and digits */
static void i_cpart(Buf *b, const char *s)
{
    for (; *s != '\0'; s++)
    {
        char c = *s;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
            buf_addn(b, &c, 1);
        else if (b->len > 0 && b->p[b->len - 1] != '_')
            buf_add(b, "_");
    }
}

/*---------------------------------------------------------------------------*/

/*
 * An instance: the generic's text read with its parameters bound to args, in its
 * unit's view (template: read once with placeholders, errors not said, thrown away)
 */
static Type *i_inst_new(NPascal *np, Generic *g, Type **args, int n, int template)
{
    Unit *u = template ? i_gen_unit(np, &np->tplunit, "NPTemplates", g) : i_gen_unit(np, &np->genunit, "NPGenerics", g);
    Scope *bs = ar_alloc(np, sizeof(Scope));
    Sym *ts = ar_alloc(np, sizeof(Sym));
    Buf name = {0}, cn = {0}, rt = {0};
    Lexer lx;
    P q;
    Type *t = NULL;
    int i, first = np->typeid + 1, quiet = np->quiet;
    Tok k;
    bs->parent = g->scope;
    bs->unit = u;
    for (i = 0; i < n && i < g->nparams; i++)
    {
        Sym *ps = ar_alloc(np, sizeof(Sym));
        ps->k = SK_TYPE;
        ps->name = g->pnames[i];
        ps->key = np_lower(np, g->pnames[i]);
        ps->ty = args[i];
        ps->unit = u;
        ps->next = bs->first;
        bs->first = ps;
    }
    /* TList<Integer>: its name; np_G<n>_TList_Integer: its C name; TList<System.Integer> its
       ClassName (Free Pascal's: TList<System.LongInt>) */
    buf_printf(&name, "%s<", g->name);
    buf_printf(&cn, "np_G%d_", g->id);
    buf_printf(&rt, "%s<", g->name);
    i_cpart(&cn, g->name);
    for (i = 0; i < n; i++)
    {
        const char *an = args[i]->k == T_STR ? "string" : type_name(np, args[i]);
        int fpc = np->program != NULL && np->program->fpcdialect;
        const char *rn = args[i]->k == T_STR ? (fpc ? "AnsiString" : "string") : fpc && args[i] == np->t_int32 ? "LongInt" : an;
        const char *un = args[i]->tsym != NULL && args[i]->tsym->unit != NULL && args[i]->tsym->unit->name != NULL ? args[i]->tsym->unit->name : "System";
        buf_printf(&name, "%s%s", i > 0 ? ", " : "", an);
        buf_printf(&rt, "%s%s%s%s", i > 0 ? "," : "", strchr(rn, '.') == NULL && strchr(rn, '<') == NULL ? un : "", strchr(rn, '.') == NULL && strchr(rn, '<') == NULL ? "." : "", rn);
        buf_add(&cn, "_");
        i_cpart(&cn, an);
        buf_printf(&cn, "%d", args[i]->id);
    }
    buf_add(&name, ">");
    buf_add(&rt, ">");
    ts->rtname = ar_strdup(np, rt.p);
    ts->k = SK_TYPE;
    ts->name = ar_strdup(np, name.p);
    ts->key = np_lower(np, ts->name);
    ts->unit = u;
    ts->pos.file = g->body.path;
    ts->pos.line = g->body.line;
    ts->pos.col = 1;

    memset(&q, 0, sizeof(q));
    q.np = np;
    q.u = u;
    q.scope = bs;
    lex_open_range(&lx, np, u, g->body.path, g->body.start, g->body.end, g->body.line, g->body.linestart);
    q.lx = &lx;
    np->quiet = template ? np->quiet + 1 : 0;
    p_accept(&q, KW_TYPE);
    p_accept(&q, KW_PACKED);
    k = lx.tok.k;
    if (k == KW_CLASS || k == KW_OBJECT || k == KW_INTERFACE || k == KW_RECORD)
    {
        /* made first, so that its text may name it (TList<T> in TList<T>) */
        t = type_new(np, k == KW_CLASS ? T_CLASS : k == KW_OBJECT ? T_OBJECT : k == KW_INTERFACE ? T_INTF : T_RECORD);
        t->tsym = ts;
        t->unit = u;
        ts->ty = t;
    }
    if (t != NULL)
    {
        t->isinst = !template;
        t->ofgen = g;
        t->genargs = ar_alloc(np, sizeof(Type *) * (size_t)(n ? n : 1));
        memcpy(t->genargs, args, sizeof(Type *) * (size_t)n);
        t->ngenargs = n;
        t->cname = template ? NULL : ar_strdup(np, cn.p);
        if (template)
            g->tpl = t;
        else
            vec_push(np, &g->insts, t);
        if (k == KW_RECORD)
            i_record_into(&q, t);
        else
        {
            if (k == KW_CLASS)
                t->isforward = 1;
            (void)p_class_type(&q, ts, t);
        }
    }
    else
    {
        /* TArray<T> = array of T, and other types: no members */
        t = p_type(&q);
        if (t->tsym == NULL && t->id >= first)
            t->tsym = ts;
        ts->ty = t;
        if (!template)
        {
            /* a type this read made is the instance; one that was there (TFoo<T> = T) is copied */
            if (t->id < first)
            {
                Type *c = type_new(np, t->k);
                int keep = c->id;
                *c = *t;
                c->id = keep;
                t = c;
            }
            t->tsym = ts;
            ts->ty = t;
            t->isinst = 1;
            t->emitted = 0;
            t->cname = ar_strdup(np, cn.p);
            t->ofgen = g;
            t->genargs = ar_alloc(np, sizeof(Type *) * (size_t)(n ? n : 1));
            memcpy(t->genargs, args, sizeof(Type *) * (size_t)n);
            t->ngenargs = n;
            t->bodiesdone = 1;
            vec_push(np, &g->insts, t);
        }
        else
            g->tpl = t;
    }
    if (lx.tok.k != TK_EOF && !template)
        np_error(np, lx.tok.pos, "the generic type's text goes on past its end");
    np->quiet = quiet;
    if (!template)
    {
        /* what it made is written, guarded, in each unit that uses it */
        for (i = 0; i < np->alltypes.n; i++)
        {
            Type *x = np->alltypes.p[i];
            if (x->id >= first)
                x->isinst = 1;
        }
        if (t->k == T_CLASS || t->k == T_OBJECT || t->k == T_INTF || t->k == T_RECORD)
            vec_push(np, &u->types, t);
        vec_push(np, &np->insts, t);
    }
    buf_free(&name);
    buf_free(&cn);
    return t;
}

/*---------------------------------------------------------------------------*/

/* Name<Args>: the instance, made once per program */
static int i_check_cons(P *p, Generic *g, Type **args, int n, Pos pos);

static Type *i_instantiate(P *p, Generic *g, Type **args, int n, Pos pos)
{
    int i, j;
    if (n != g->nparams)
    {
        np_error(p->np, pos, "%s takes %d type%s", g->name, g->nparams, g->nparams == 1 ? "" : "s");
        return p->np->t_int32;
    }
    /* inside a generic's own text, read with placeholders: its template */
    for (i = 0; i < n; i++)
    {
        if (args[i] == NULL || args[i]->isgenparam || (args[i]->ofgen != NULL && !args[i]->isinst))
            return g->tpl != NULL ? g->tpl : args[i];
    }
    for (i = 0; i < g->insts.n; i++)
    {
        Type *t = g->insts.p[i];
        for (j = 0; j < n && type_same(t->genargs[j], args[j]); j++)
            ;
        if (j == n)
            return t;
    }
    if (!i_check_cons(p, g, args, n, pos))
        return p->np->t_int32;
    return i_inst_new(p->np, g, args, n, 0);
}

/*---------------------------------------------------------------------------*/

Type *p_generic_use(P *p)
{
    Pos pos = TOK.pos;
    const char *key = TOK.key, *text = TOK.text;
    Type *args[8];
    int n = 0;
    Generic *g;
    p_next(p);
    p_expect(p, TK_LT);
    do
    {
        Type *t = p_type(p);
        if (n < 8)
            args[n++] = t;
    } while (p_accept(p, TK_COMMA));
    p_expect(p, TK_GT);
    g = i_generic_find(p, key, n);
    if (g == NULL)
    {
        np_error(p->np, pos, "no generic type '%s' of %d parameter%s", text, n, n == 1 ? "" : "s");
        return p->np->t_int32;
    }
    return i_instantiate(p, g, args, n, pos);
}

/*---------------------------------------------------------------------------*/

/* Its parameters: <T, U: class, constructor; V> (constraints read, not checked yet) */
static void i_generic_params(P *p, Vec *names)
{
    Vec cons = {0};
    int any = 0;
    p->gcons = NULL;
    p_expect(p, TK_LT);
    for (;;)
    {
        int first = names->n, k;
        GenCons *c = NULL;
        do
            vec_push(p->np, names, (void *)p_ident(p));
        while (p_accept(p, TK_COMMA));
        if (p_accept(p, TK_COLON))
        {
            c = ar_alloc(p->np, sizeof(GenCons));
            any = 1;
            do
            {
                if (p_accept(p, KW_CLASS))
                    c->flags |= 1;
                else if (p_accept(p, KW_RECORD))
                    c->flags |= 2;
                else if (p_accept(p, KW_CONSTRUCTOR))
                    c->flags |= 4;
                else if (TOK.k == TK_ID && lex_peek(p->lx)->k == TK_LT)
                {
                    /* IComparable<T>: a generic interface of the parameters themselves (not checked) */
                    int depth = 0;
                    p_next(p);
                    do
                    {
                        if (TOK.k == TK_LT)
                        {
                            depth++;
                            p_next(p);
                        }
                        else if (TOK.k == TK_GT || TOK.k == KW_SHR || TOK.k == TK_GE)
                        {
                            p_expect(p, TK_GT);
                            depth--;
                        }
                        else
                            p_next(p);
                    } while (depth > 0 && TOK.k != TK_EOF);
                }
                else if (TOK.k == TK_ID)
                {
                    Pos cpos = TOK.pos;
                    Type *ct = p_type(p);
                    if (ct != NULL && (ct->k == T_CLASS || ct->k == T_INTF))
                        vec_push(p->np, &c->types, ct);
                    else if (ct != NULL)
                        np_error(p->np, cpos, "a constraint is a class, an interface, class, record or constructor");
                }
                else
                {
                    np_error(p->np, TOK.pos, "a constraint is a class, an interface, class, record or constructor");
                    break;
                }
            } while (p_accept(p, TK_COMMA));
        }
        for (k = first; k < names->n; k++)
            vec_push(p->np, &cons, c);
        if (!p_accept(p, TK_SEMI))
            break;
    }
    p_expect(p, TK_GT);
    p->gcons = any ? (GenCons **)cons.p : NULL;
}

/*---------------------------------------------------------------------------*/

/* The instance's types against the generic's constraints: 0 (said) when one does not fit */
static int i_check_cons(P *p, Generic *g, Type **args, int n, Pos pos)
{
    int i, j, ok = 1;
    if (g->cons == NULL)
        return 1;
    for (i = 0; i < n && i < g->nparams; i++)
    {
        GenCons *c = g->cons[i];
        Type *a = args[i];
        const char *an;
        if (c == NULL || a == NULL || a->isgenparam)
            continue;
        an = a->k == T_STR ? "string" : type_name(p->np, a);
        if ((c->flags & 5) != 0 && a->k != T_CLASS)
        {
            np_error(p->np, pos, "%s's %s must be a class (it is %s)", g->name, g->pnames[i], an);
            ok = 0;
            continue;
        }
        if ((c->flags & 2) != 0 && (a->k == T_CLASS || a->k == T_INTF || a->k == T_STR || a->k == T_DYN || a->k == T_PTR || a->k == T_CLASSREF || a->k == T_NIL))
        {
            np_error(p->np, pos, "%s's %s must be a value type, a record constraint's (it is %s)", g->name, g->pnames[i], an);
            ok = 0;
            continue;
        }
        for (j = 0; j < c->types.n; j++)
        {
            Type *ct = c->types.p[j];
            int fits;
            if (ct->k == T_CLASS)
                fits = a->k == T_CLASS && class_descends(a, ct);
            else
                fits = (a->k == T_CLASS && class_implements(a, ct)) || (a->k == T_INTF && class_descends(a, ct));
            if (!fits)
            {
                np_error(p->np, pos, "%s's %s must %s %s (it is %s)", g->name, g->pnames[i], ct->k == T_CLASS ? "descend from" : "have", type_name(p->np, ct), an);
                ok = 0;
            }
        }
    }
    return ok;
}

/*---------------------------------------------------------------------------*/

/* A placeholder for a parameter, while a generic's text is read without types */
static Type *i_placeholder(P *p, const char *name)
{
    Type *t = type_new(p->np, T_RECORD);
    Sym *s = ar_alloc(p->np, sizeof(Sym));
    s->k = SK_TYPE;
    s->name = name;
    s->key = np_lower(p->np, name);
    s->ty = t;
    t->tsym = s;
    t->isgenparam = 1;
    t->unit = p->u;
    t->size = 8;
    return t;
}

/*---------------------------------------------------------------------------*/

/* type Name<T, U> = ...; its text kept, its template read */
static void i_generic_decl(P *p, const char *name, Pos pos)
{
    Generic *g = ar_alloc(p->np, sizeof(Generic));
    Vec names = {0};
    Sym *s = ar_alloc(p->np, sizeof(Sym));
    Type **ph;
    int i;
    i_generic_params(p, &names);
    p_expect(p, TK_EQ);
    g->name = name;
    g->nparams = names.n;
    g->pnames = (const char **)names.p;
    g->cons = p->gcons;
    g->unit = p->u;
    g->scope = p->scope;
    g->id = ++p->np->ngenerics;
    i_text_start(p, &g->body);
    i_skip_typedecl(p);
    g->body.end = TOK.at;
    p_expect(p, TK_SEMI);
    s->k = SK_TYPE;
    s->name = name;
    s->key = ar_printf(p->np, "%s`%d", np_lower(p->np, name), g->nparams);
    s->unit = p->u;
    s->owner = p->proc;
    s->pos = pos;
    s->gen = g;
    if (scope_find(p->scope, s->key) != NULL)
        np_error(p->np, pos, "'%s' is declared already", name);
    s->next = p->scope->first;
    p->scope->first = s;
    /* its template: the members, for its methods' text */
    ph = ar_alloc(p->np, sizeof(Type *) * (size_t)(g->nparams ? g->nparams : 1));
    for (i = 0; i < g->nparams; i++)
        ph[i] = i_placeholder(p, g->pnames[i]);
    (void)i_inst_new(p->np, g, ph, g->nparams, 1);
}

/*---------------------------------------------------------------------------*/

/* procedure TList<T>.Add(...): its text kept for the instances; read once, without types, for its end */
static void i_generic_impl(P *p, Pos pos, Tok kind, const char *gname, int classmethod, int isop, const char *start, Pos spos, Vec *pnames)
{
    Vec names = *pnames;
    Generic *g;
    GenText *m = ar_alloc(p->np, sizeof(GenText));
    Scope *bs = ar_alloc(p->np, sizeof(Scope)), *saved = p->scope;
    int i;
    g = i_generic_find(p, np_lower(p->np, gname), names.n);
    m->path = spos.file;
    m->start = start;
    m->line = spos.line;
    m->linestart = start - (spos.col - 1);
    m->scope = p->scope;
    bs->parent = p->scope;
    bs->unit = p->u;
    for (i = 0; i < names.n; i++)
    {
        Type *ph = g != NULL && g->tpl != NULL && g->tpl->ngenargs > i ? g->tpl->genargs[i] : i_placeholder(p, names.p[i]);
        Sym *ps = ar_alloc(p->np, sizeof(Sym));
        ps->k = SK_TYPE;
        ps->name = names.p[i];
        ps->key = np_lower(p->np, names.p[i]);
        ps->ty = ph;
        ps->next = bs->first;
        bs->first = ps;
    }
    if (g == NULL)
        np_error(p->np, pos, "no generic type '%s' of %d parameter%s", gname, names.n, names.n == 1 ? "" : "s");
    p->scope = bs;
    p->np->quiet++;
    i_method_impl_cls(p, pos, kind, g != NULL ? g->tpl : NULL, gname, classmethod, isop, start, spos);
    p->np->quiet--;
    p->scope = saved;
    m->end = TOK.at;
    if (g != NULL)
        vec_push(p->np, &g->methods, m);
}

/*---------------------------------------------------------------------------*/

/* Free Pascal's objfpc: a generic class's method implemented without its parameters (procedure
 * TList.Add, TList being generic TList<T>), when no type of that plain name is seen: 1 if it is */
static int i_objfpc_impl(P *p, Pos pos, Tok kind, const char *cname, int classmethod, int isop, const char *start, Pos spos)
{
    const char *key = np_lower(p->np, cname);
    Sym *plain = p_lookup(p, key, NULL);
    Generic *g = NULL;
    Vec names = {0};
    int n, i;
    if (plain != NULL && plain->k == SK_TYPE)
        return 0;
    for (n = 1; n <= 6 && g == NULL; n++)
    {
        g = i_generic_find(p, key, n);
        if (g != NULL && g->isroutine)
            g = NULL;
    }
    if (g == NULL)
        return 0;
    for (i = 0; i < g->nparams; i++)
        vec_push(p->np, &names, (void *)g->pnames[i]);
    i_generic_impl(p, pos, kind, cname, classmethod, isop, start, spos, &names);
    return 1;
}

/*---------------------------------------------------------------------------*/
/* Generic routines: function Max<T>(...), class procedure TArray.Sort<T>(...) */

static void i_skip_directives(P *p)
{
    while (TOK.k == TK_ID && (np_eq(TOK.text, "overload") || np_eq(TOK.text, "inline") || np_eq(TOK.text, "static") || np_eq(TOK.text, "forward") ||
                              np_eq(TOK.text, "cdecl") || np_eq(TOK.text, "stdcall") || np_eq(TOK.text, "register") || np_eq(TOK.text, "reintroduce") ||
                              np_eq(TOK.text, "virtual") || np_eq(TOK.text, "deprecated") || np_eq(TOK.text, "platform")))
    {
        p_next(p);
        p_accept(p, TK_SEMI);
    }
}

/*---------------------------------------------------------------------------*/

/* Two headers read with placeholders, the same parameters: their types the same, a placeholder
 * standing for the same one of its generic's types */
static int i_same_type_ph(Generic *g, Type *a, Type **ph, Type *b)
{
    int i, ia = -1, ib = -1;
    if (a == NULL || b == NULL)
        return a == b;
    if (a->isgenparam || b->isgenparam)
    {
        for (i = 0; i < g->nparams; i++)
        {
            if (g->ph[i] == a)
                ia = i;
            if (ph[i] == b)
                ib = i;
        }
        return ia >= 0 && ia == ib;
    }
    if (a->k == b->k && (a->k == T_OPEN || a->k == T_DYN || a->k == T_PTR || a->k == T_ARRAY) && a->tsym == NULL && b->tsym == NULL)
        return i_same_type_ph(g, a->base, ph, b->base);
    return type_same(a, b);
}

static int i_same_header(Generic *g, Param *params, int nparams, Type **ph)
{
    int i;
    if (g->ph == NULL || g->tnparams != nparams)
        return 0;
    for (i = 0; i < nparams; i++)
    {
        if (g->tparams[i].mode != params[i].mode || !i_same_type_ph(g, g->tparams[i].ty, ph, params[i].ty))
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static Generic *i_new_generic_routine(P *p, const char *name, Vec *names, Type *cls, GenCons **cons)
{
    Generic *g = ar_alloc(p->np, sizeof(Generic));
    g->cons = cons;
    g->isroutine = 1;
    g->name = name;
    g->nparams = names->n;
    g->pnames = (const char **)names->p;
    g->unit = p->u;
    g->scope = p->scope;
    g->id = ++p->np->ngenerics;
    g->ofclass = cls;
    return g;
}

/*---------------------------------------------------------------------------*/

/* The header and (outside an interface) the body of a generic routine: kept, read once without types */
static void i_generic_routine(P *p, Pos pos, Tok kind, const char *name, Vec *names, int interface, const char *start, Pos spos, Type *cls, int classmethod)
{
    const char *key = ar_printf(p->np, "%s`%d", np_lower(p->np, name), names->n);
    Scope *where = cls != NULL ? cls->members : p->scope;
    Sym *s = scope_find(where, key);
    Generic *g;
    Scope *bs = ar_alloc(p->np, sizeof(Scope)), *saved = p->scope;
    GenText text;
    Param *params;
    int nparams, i;
    Type *result;
    GenCons **cons = p->gcons;
    Type **ph;
    if (s == NULL && cls == NULL)
        s = p_lookup(p, key, NULL);
    text.path = spos.file;
    text.start = start;
    text.line = spos.line;
    text.linestart = start - (spos.col - 1);
    text.scope = p->scope;
    bs->parent = p->scope;
    bs->unit = p->u;
    ph = ar_alloc(p->np, sizeof(Type *) * (size_t)(names->n ? names->n : 1));
    for (i = 0; i < names->n; i++)
    {
        Sym *ps = ar_alloc(p->np, sizeof(Sym));
        ps->k = SK_TYPE;
        ps->name = names->p[i];
        ps->key = np_lower(p->np, names->p[i]);
        ps->ty = ph[i] = i_placeholder(p, names->p[i]);
        ps->next = bs->first;
        bs->first = ps;
    }
    p->scope = bs;
    p->np->quiet++;
    p_routine_params(p, &params, &nparams, &result, kind == KW_FUNCTION);
    /* the generic this header is: one declared with the same parameters (its implementation now),
     * else a new one, an overload of those of its name */
    g = NULL;
    if (s != NULL && s->gen != NULL)
    {
        Generic *o, *last = NULL;
        for (o = s->gen; o != NULL && g == NULL; o = o->next)
        {
            if (i_same_header(o, params, nparams, ph))
                g = o;
            last = o;
        }
        if (g == NULL && last != NULL && last->ph == NULL)
            g = last;
        if (g == NULL)
        {
            g = i_new_generic_routine(p, name, names, cls, cons);
            last->next = g;
        }
    }
    else
    {
        g = i_new_generic_routine(p, name, names, cls, cons);
        s = ar_alloc(p->np, sizeof(Sym));
        s->k = SK_TYPE;
        s->name = name;
        s->key = key;
        s->unit = p->u;
        s->pos = pos;
        s->gen = g;
        s->next = where->first;
        where->first = s;
    }
    if (g->cons == NULL)
        g->cons = cons;
    if (cls != NULL)
        g->classmethod = classmethod;
    /* its header with placeholders: a call's arguments infer its types from it */
    if (g->tparams == NULL && g->ph == NULL)
    {
        g->tparams = params;
        g->tnparams = nparams;
        g->ph = ph;
    }
    p_expect(p, TK_SEMI);
    i_skip_directives(p);
    if (interface)
    {
        text.end = TOK.at;
        g->decl = text;
    }
    else
    {
        Proc *d = ar_alloc(p->np, sizeof(Proc));
        d->params = params;
        d->nparams = nparams;
        d->result = result;
        d->isfunc = kind == KW_FUNCTION;
        d->parent = p->proc;
        d->level = p->proc != NULL ? p->proc->level + 1 : 0;
        d->vslot = -1;
        d->cname = "np_unknown_";
        i_proc_body(p, d, pos);
        text.end = TOK.at;
        g->rbody = text;
        g->hasbody = 1;
        if (g->decl.start == NULL)
            g->decl = text;
    }
    p->np->quiet--;
    p->scope = saved;
}

/*---------------------------------------------------------------------------*/

void p_generic_method_decl(P *p, Type *cls, Tok kind, int classmethod, const char *name, const char *start, Pos spos, int vis)
{
    Vec names = {0};
    (void)vis;
    i_generic_params(p, &names);
    i_generic_routine(p, spos, kind, name, &names, 1, start, spos, cls, classmethod);
}

/*---------------------------------------------------------------------------*/

/* The scope an instance of a generic routine is read in: its types bound, its class's members seen */
static Scope *i_rscope(NPascal *np, Generic *g, Unit *u, Type **args, int n)
{
    Scope *bs = ar_alloc(np, sizeof(Scope)), *outer = g->scope;
    int i;
    if (g->ofclass != NULL)
    {
        Scope *ms = ar_alloc(np, sizeof(Scope));
        ms->parent = g->scope;
        ms->unit = u;
        ms->selfclass = g->ofclass;
        outer = ms;
    }
    bs->parent = outer;
    bs->unit = u;
    for (i = 0; i < n && i < g->nparams; i++)
    {
        Sym *ps = ar_alloc(np, sizeof(Sym));
        ps->k = SK_TYPE;
        ps->name = g->pnames[i];
        ps->key = np_lower(np, g->pnames[i]);
        ps->ty = args[i];
        ps->unit = u;
        ps->next = bs->first;
        bs->first = ps;
    }
    return bs;
}

/*---------------------------------------------------------------------------*/

/* A routine's text up to its parameters: [class] procedure [TFoo.]Name<T, U> */
static Tok i_rheader(P *q)
{
    Tok kind;
    p_accept(q, KW_CLASS);
    kind = q->lx->tok.k;
    p_next(q);
    while (q->lx->tok.k != TK_LT && q->lx->tok.k != TK_EOF)
        p_next(q);
    {
        int depth = 0;
        do
        {
            if (q->lx->tok.k == TK_LT)
                depth++;
            else if (q->lx->tok.k == TK_GT)
                depth--;
            else if (q->lx->tok.k == KW_SHR && q->lx->tok.at != NULL && q->lx->tok.at[0] == '>')
                depth -= 2;
            p_next(q);
        } while (depth > 0 && q->lx->tok.k != TK_EOF);
    }
    return kind;
}

/*---------------------------------------------------------------------------*/

/* Max<Integer>: the instance (its header read now; its body when all is read) */
static Proc *i_rinstantiate(P *p, Generic *g, Type **args, int n, Pos pos)
{
    NPascal *np = p->np;
    Unit *u;
    Lexer lx;
    P q;
    Proc *pr;
    Sym *s;
    Buf name = {0}, cn = {0};
    int i, j, quiet = np->quiet;
    Tok kind;
    if (n != g->nparams)
    {
        np_error(np, pos, "%s takes %d type%s", g->name, g->nparams, g->nparams == 1 ? "" : "s");
        return NULL;
    }
    for (i = 0; i < n; i++)
    {
        if (args[i] == NULL || args[i]->isgenparam || (args[i]->ofgen != NULL && !args[i]->isinst))
            return NULL;
    }
    for (i = 0; i < g->rinsts.n; i++)
    {
        Proc *o = g->rinsts.p[i];
        for (j = 0; j < n && type_same(o->genargs[j], args[j]); j++)
            ;
        if (j == n)
            return o;
    }
    if (!i_check_cons(p, g, args, n, pos))
        return NULL;
    if (g->decl.start == NULL)
    {
        np_error(np, pos, "the generic routine '%s' has no header yet", g->name);
        return NULL;
    }
    u = i_gen_unit(np, &np->genunit, "NPGenerics", g);
    memset(&q, 0, sizeof(q));
    q.np = np;
    q.u = u;
    q.scope = i_rscope(np, g, u, args, n);
    lex_open_range(&lx, np, u, g->decl.path, g->decl.start, g->decl.end, g->decl.line, g->decl.linestart);
    q.lx = &lx;
    np->quiet = 0;
    pr = ar_alloc(np, sizeof(Proc));
    kind = i_rheader(&q);
    p_routine_params(&q, &pr->params, &pr->nparams, &pr->result, kind == KW_FUNCTION);
    np->quiet = quiet;
    buf_printf(&name, "%s<", g->name);
    buf_printf(&cn, "np_GR%d_", g->id);
    i_cpart(&cn, g->name);
    for (i = 0; i < n; i++)
    {
        const char *an = args[i]->k == T_STR ? "string" : type_name(np, args[i]);
        buf_printf(&name, "%s%s", i > 0 ? ", " : "", an);
        buf_add(&cn, "_");
        i_cpart(&cn, an);
        buf_printf(&cn, "%d", args[i]->id);
    }
    buf_add(&name, ">");
    pr->isfunc = kind == KW_FUNCTION;
    pr->vslot = -1;
    pr->pos = pos;
    pr->cname = ar_strdup(np, cn.p);
    pr->ofgen = g;
    pr->isinst = 1;
    if (g->ofclass != NULL)
    {
        pr->ofclass = g->ofclass;
        pr->isclassmethod = g->classmethod;
    }
    pr->genargs = ar_alloc(np, sizeof(Type *) * (size_t)(n ? n : 1));
    memcpy(pr->genargs, args, sizeof(Type *) * (size_t)n);
    pr->ngenargs = n;
    s = ar_alloc(np, sizeof(Sym));
    s->k = SK_PROC;
    s->name = ar_strdup(np, name.p);
    s->key = np_lower(np, s->name);
    s->unit = u;
    s->proc = pr;
    s->cname = pr->cname;
    s->pos = pos;
    pr->sym = s;
    vec_push(np, &u->procs, pr);
    vec_push(np, &g->rinsts, pr);
    vec_push(np, &np->instprocs, pr);
    buf_free(&name);
    buf_free(&cn);
    return pr;
}

/*---------------------------------------------------------------------------*/

/* A generic routine instance's body: its text read with the types bound */
static void i_rinst_body(NPascal *np, Proc *pr)
{
    Generic *g = pr->ofgen;
    Unit *u = i_gen_unit(np, &np->genunit, "NPGenerics", g);
    Lexer lx;
    P q;
    Pos pos;
    int quiet = np->quiet;
    Param *params;
    int nparams;
    Type *result;
    Tok kind;
    if (!g->hasbody)
    {
        np_error(np, pr->pos, "the generic routine '%s' has no body", g->name);
        return;
    }
    memset(&q, 0, sizeof(q));
    q.np = np;
    q.u = u;
    {
        /* (the body's names: its unit's implementation's, where it is written) */
        Scope *keep = g->scope;
        if (g->rbody.scope != NULL)
            g->scope = g->rbody.scope;
        q.scope = i_rscope(np, g, u, pr->genargs, pr->ngenargs);
        g->scope = keep;
    }
    lex_open_range(&lx, np, u, g->rbody.path, g->rbody.start, g->rbody.end, g->rbody.line, g->rbody.linestart);
    q.lx = &lx;
    np->quiet = 0;
    pos = lx.tok.pos;
    kind = i_rheader(&q);
    p_routine_params(&q, &params, &nparams, &result, kind == KW_FUNCTION);
    p_expect(&q, TK_SEMI);
    i_skip_directives(&q);
    i_proc_body(&q, pr, pos);
    np->quiet = quiet;
}

/*---------------------------------------------------------------------------*/

/* Name<Args>, TOK at Name: the generic and its types */
static Generic *i_generic_args(P *p, Type **args, int *n, Scope *members)
{
    Pos pos = TOK.pos;
    const char *key = TOK.key, *text = TOK.text;
    Generic *g = NULL;
    *n = 0;
    if (TOK.k != TK_LT)
        p_next(p);
    p_expect(p, TK_LT);
    do
    {
        Type *t = p_type(p);
        if (*n < 8)
            args[(*n)++] = t;
    } while (p_accept(p, TK_COMMA));
    p_expect(p, TK_GT);
    (void)pos;
    (void)text;
    if (members == NULL)
        g = i_generic_find(p, key, *n);
    return g;
}

/*---------------------------------------------------------------------------*/

/* The tokens of a call's arguments, read and dropped (an instance that cannot be made) */
static void i_skip_args(P *p)
{
    int depth = 0;
    if (TOK.k != TK_LPAREN)
        return;
    do
    {
        if (TOK.k == TK_LPAREN)
            depth++;
        else if (TOK.k == TK_RPAREN)
            depth--;
        p_next(p);
    } while (depth > 0 && TOK.k != TK_EOF);
}

/*---------------------------------------------------------------------------*/

/* The template's parameter type pt against an argument's type at: the placeholders it binds
 * (bound[i]); 0 when they cannot fit */
static int i_unify(Generic *g, Type *pt, Type *at, Type **bound)
{
    int i;
    if (pt == NULL || at == NULL)
        return 1;
    if (pt->isgenparam)
    {
        for (i = 0; i < g->nparams; i++)
        {
            if (g->ph[i] != pt)
                continue;
            if (bound[i] == NULL)
                bound[i] = at;
            else if (!type_same(bound[i], at))
            {
                /* two integers, two reals: the wider */
                if (type_integer(bound[i]) && type_integer(at))
                    bound[i] = at->size > bound[i]->size ? at : bound[i];
                else if (bound[i]->k == T_REAL && (at->k == T_REAL || type_integer(at)))
                    ;
                else if (at->k == T_REAL && type_integer(bound[i]))
                    bound[i] = at;
                else
                    return 0;
            }
            return 1;
        }
        return 1;
    }
    /* array of T, TArray<T>, ^T: their elements */
    if ((pt->k == T_OPEN || pt->k == T_DYN || pt->k == T_ARRAY) && (at->k == T_OPEN || at->k == T_DYN || at->k == T_ARRAY))
        return i_unify(g, pt->base, at->base, bound);
    if (pt->k == T_PTR && at->k == T_PTR)
        return i_unify(g, pt->base, at->base, bound);
    return 1;
}

/*---------------------------------------------------------------------------*/

/* A call's choice among instances: a list of copies of their symbols, linked as overloads (an
 * instance's own symbol is shared, its overload link left alone) */
static Sym *i_chain_add(P *p, Sym *chain, Proc *pr)
{
    Sym *c = ar_alloc(p->np, sizeof(Sym)), *t;
    *c = *pr->sym;
    c->overload = NULL;
    if (chain == NULL)
        return c;
    for (t = chain; t->overload != NULL; t = t->overload)
        if (t->proc == pr)
            return chain;
    if (t->proc != pr)
        t->overload = c;
    return chain;
}

/*---------------------------------------------------------------------------*/

/* Every overload of a generic routine with these types: their instances, a chain to choose from */
static Sym *i_instances(P *p, Generic *g, Type **args, int n, Pos pos)
{
    Sym *chain = NULL;
    for (; g != NULL; g = g->next)
    {
        Proc *pr = i_rinstantiate(p, g, args, n, pos);
        if (pr != NULL)
            chain = i_chain_add(p, chain, pr);
    }
    return chain;
}

/*---------------------------------------------------------------------------*/

/* One generic (of one number of types) for a call's arguments: its instance, or NULL */
static Proc *i_infer_one(P *p, Generic *g, Node **args, int nargs, Pos pos)
{
    Type *bound[8];
    int i, ok = 1;
    if (g == NULL || !g->isroutine || g->ph == NULL || g->nparams > 8 || nargs > g->tnparams)
        return NULL;
    /* the parameters without a default need their arguments */
    for (i = nargs; i < g->tnparams; i++)
    {
        if (g->tparams[i].def == NULL)
            return NULL;
    }
    memset(bound, 0, sizeof(bound));
    for (i = 0; i < nargs && ok; i++)
        ok = i_unify(g, g->tparams[i].ty, p_arg_type(p, args[i]), bound);
    for (i = 0; i < g->nparams && ok; i++)
        ok = bound[i] != NULL;
    if (!ok)
        return NULL;
    return i_rinstantiate(p, g, bound, g->nparams, pos);
}

/*---------------------------------------------------------------------------*/

Sym *p_generic_infer(P *p, const char *key, Type *cls, Node **args, int nargs, Pos pos, int report)
{
    int n;
    const char *name = key;
    Sym *chain = NULL;
    for (n = 1; n <= 6; n++)
    {
        Generic *g = NULL;
        if (cls != NULL)
        {
            Sym *s = class_find(cls, ar_printf(p->np, "%s`%d", key, n));
            g = s != NULL ? s->gen : NULL;
        }
        else
            g = i_generic_find(p, key, n);
        for (; g != NULL; g = g->next)
        {
            Proc *pr;
            name = g->name;
            pr = i_infer_one(p, g, args, nargs, pos);
            if (pr != NULL)
                chain = i_chain_add(p, chain, pr);
        }
    }
    if (chain != NULL)
        return chain;
    if (report)
        np_error(p->np, pos, "the types of the generic '%s' cannot be inferred from these arguments: give them (%s<...>)", name, name);
    return NULL;
}

/*---------------------------------------------------------------------------*/

Node *p_generic_call(P *p)
{
    Pos pos = TOK.pos;
    const char *text = TOK.text;
    Type *args[8];
    int n;
    Generic *g = i_generic_args(p, args, &n, NULL);
    Sym *chain;
    if (g == NULL || !g->isroutine)
    {
        np_error(p->np, pos, "no generic routine '%s' of %d type%s", text, n, n == 1 ? "" : "s");
        i_skip_args(p);
        return p_int_node(p, 0, NULL, pos);
    }
    chain = i_instances(p, g, args, n, pos);
    if (chain == NULL)
    {
        i_skip_args(p);
        return p_int_node(p, 0, p->np->t_int32, pos);
    }
    return p_generic_invoke(p, NULL, chain, pos);
}

/*---------------------------------------------------------------------------*/

/* A call of a generic routine's instances (chain), its arguments still to read: a method's
 * through obj, or Self when obj is NULL (Name<T>(...) in a method of its class) */
Node *p_generic_invoke(P *p, Node *obj, Sym *chain, Pos pos)
{
    Proc *pr = chain->proc;
    if (pr->ofclass == NULL || (pr->isclassmethod && pr->ofclass->k == T_RECORD && obj == NULL))
        return p_args_call(p, chain, NULL, pos);
    if (obj == NULL && (obj = p_self_node(p, pos)) == NULL)
    {
        np_error(p->np, pos, "'%s' needs an object", chain->name);
        i_skip_args(p);
        return p_int_node(p, 0, pr->result, pos);
    }
    return p_method_call(p, obj, chain, pos);
}

/*---------------------------------------------------------------------------*/

Node *p_generic_member_call(P *p, Node *obj, Type *cls, const char *name, Pos pos)
{
    Type *args[8];
    int n;
    Sym *s, *chain;
    (void)i_generic_args(p, args, &n, cls->members);
    s = class_find(cls, ar_printf(p->np, "%s`%d", np_lower(p->np, name), n));
    if (s == NULL || s->gen == NULL)
    {
        np_error(p->np, pos, "%s has no generic method '%s' of %d type%s", type_name(p->np, cls), name, n, n == 1 ? "" : "s");
        i_skip_args(p);
        return p_int_node(p, 0, NULL, pos);
    }
    chain = i_instances(p, s->gen, args, n, pos);
    if (chain == NULL)
    {
        i_skip_args(p);
        return p_int_node(p, 0, p->np->t_int32, pos);
    }
    if (obj == NULL)
        return p_args_call(p, chain, NULL, pos);
    return p_generic_invoke(p, obj, chain, pos);
}

/*---------------------------------------------------------------------------*/

/* One instance's methods: each implementation's text, read with the instance's types */
static void i_inst_bodies(NPascal *np, Type *t)
{
    Generic *g = t->ofgen;
    int i, j, quiet = np->quiet;
    np->quiet = 0;
    for (i = 0; i < g->methods.n; i++)
    {
        GenText *m = g->methods.p[i];
        Unit *u = i_gen_unit(np, &np->genunit, "NPGenerics", g);
        Scope *bs = ar_alloc(np, sizeof(Scope));
        Lexer lx;
        P q;
        Pos pos;
        Tok kind;
        int classmethod = 0, isop = 0;
        const char *cname;
        memset(&q, 0, sizeof(q));
        q.np = np;
        q.u = u;
        bs->parent = m->scope;
        bs->unit = u;
        q.scope = bs;
        lex_open_range(&lx, np, u, m->path, m->start, m->end, m->line, m->linestart);
        q.lx = &lx;
        if (lx.tok.k == KW_CLASS)
        {
            classmethod = 1;
            p_next(&q);
        }
        pos = lx.tok.pos;
        kind = lx.tok.k;
        if (kind == TK_ID && np_eq(lx.tok.text, "operator"))
            kind = KW_FUNCTION, isop = 1;
        p_next(&q);
        cname = p_ident(&q);
        /* <T, U>: the names the implementation gives the types (objfpc's has none: the generic's) */
        if (!p_accept(&q, TK_LT))
        {
            for (j = 0; j < g->nparams; j++)
            {
                Sym *ps = ar_alloc(np, sizeof(Sym));
                ps->k = SK_TYPE;
                ps->name = g->pnames[j];
                ps->key = np_lower(np, ps->name);
                ps->ty = j < t->ngenargs ? t->genargs[j] : np->t_int32;
                ps->next = bs->first;
                bs->first = ps;
            }
        }
        else
        {
            j = 0;
            do
            {
                Sym *ps = ar_alloc(np, sizeof(Sym));
                ps->k = SK_TYPE;
                ps->name = p_ident(&q);
                ps->key = np_lower(np, ps->name);
                ps->ty = j < t->ngenargs ? t->genargs[j] : np->t_int32;
                ps->next = bs->first;
                bs->first = ps;
                j++;
            } while (p_accept(&q, TK_COMMA));
            p_expect(&q, TK_GT);
        }
        i_method_impl_cls(&q, pos, kind, t, cname, classmethod, isop, m->start, pos);
    }
    np->quiet = quiet;
}

/*---------------------------------------------------------------------------*/

int np_generic_bodies(NPascal *np)
{
    int i, did = 0;
    for (i = 0; i < np->insts.n; i++)
    {
        Type *t = np->insts.p[i];
        if (t->bodiesdone)
            continue;
        t->bodiesdone = 1;
        did = 1;
        i_inst_bodies(np, t);
    }
    for (i = 0; i < np->instprocs.n; i++)
    {
        Proc *pr = np->instprocs.p[i];
        if (pr->bodydone)
            continue;
        pr->bodydone = 1;
        did = 1;
        i_rinst_body(np, pr);
    }
    return did;
}

/*---------------------------------------------------------------------------*/

void np_generic_merge(NPascal *np)
{
    Unit *prog = np->program;
    int i, j;
    if (prog == NULL)
        return;
    for (j = 0; j < np->genunits.n; j++)
    {
        Unit *g = np->genunits.p[j];
        for (i = 0; i < g->procs.n; i++)
            vec_push(np, &prog->procs, g->procs.p[i]);
        for (i = 0; i < g->types.n; i++)
            vec_push(np, &prog->types, g->types.p[i]);
        for (i = 0; i < g->vars.n; i++)
            vec_push(np, &prog->vars, g->vars.p[i]);
        g->procs.n = g->types.n = g->vars.n = 0;
    }
}

/*---------------------------------------------------------------------------*/

/*
 * class helper for T / record helper for T: methods, properties, class methods and
 * constants a T (a class and its descendants, a record, string, Integer ...) seems to
 * have where the helper is seen. No fields.
 */
static Type *i_helper(P *p, Sym *s)
{
    Scope *outer;
    Type *t = type_new(p->np, T_RECORD);
    int vis = 0, isclass = TOK.k == KW_CLASS, istype = TOK.k == KW_TYPE;
    Pos pos = TOK.pos;
    p_next(p);
    p_next(p);
    if (TOK.k == TK_LPAREN)
    {
        /* helper(TParentHelper): the ancestor helper's members are this one's too */
        Type *ph;
        p_next(p);
        ph = p_type(p);
        if (ph != NULL && ph->helperfor != NULL)
            t->parent = ph;
        p_expect(p, TK_RPAREN);
    }
    p_expect(p, KW_FOR);
    t->helperfor = p_type(p);
    t->tsym = s;
    t->unit = p->u;
    s->ty = t;
    t->members = ar_alloc(p->np, sizeof(Scope));
    t->members->unit = p->u;
    if (isclass && t->helperfor->k != T_CLASS)
        np_error(p->np, pos, "a class helper is for a class");
    if (!isclass && !istype && (t->helperfor->k == T_CLASS || t->helperfor->k == T_INTF))
        np_error(p->np, pos, "a record helper is for a record or a simple type");
    outer = p->scope;
    while (TOK.k != KW_END && TOK.k != TK_EOF)
    {
        if (!p_record_member(p, t, &vis))
        {
            np_error(p->np, TOK.pos, "a helper has methods, properties and constants, not %s", tok_name(TOK.k));
            p_next(p);
        }
    }
    p_nest_end(p, outer);
    p_expect(p, KW_END);
    vec_push(p->np, &p->u->helpers, t);
    return t;
}

Type *p_helper(P *p, Sym *s)
{
    return i_helper(p, s);
}

/*---------------------------------------------------------------------------*/

static int i_helps(Type *h, Type *t)
{
    Type *f = h->helperfor;
    if (f == NULL || t == NULL)
        return 0;
    if (f->k == T_CLASS && t->k == T_CLASS)
        return class_descends(t, f);
    return type_same(f, t);
}

/*---------------------------------------------------------------------------*/

Type *p_helper_for(P *p, Type *t)
{
    int i, j;
    Unit *u = p->u;
    if (t == NULL)
        return NULL;
    for (i = u->helpers.n - 1; i >= 0; i--)
    {
        if (i_helps(u->helpers.p[i], t))
            return u->helpers.p[i];
    }
    for (j = u->uses.n - 1; j >= 0; j--)
    {
        Unit *v = u->uses.p[j];
        for (i = v->helpers.n - 1; i >= 0; i--)
        {
            Type *h = v->helpers.p[i];
            /* a used unit's helpers of its interface */
            if (h->tsym != NULL && v->iface != NULL && scope_find(v->iface, h->tsym->key) == h->tsym && i_helps(h, t))
                return h;
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/*
 * A member of t's helper that hides t's own: a helper's member comes before the
 * helped class's (and its ancestors'), but a descendant's own member between t and
 * the helped class comes first (a helper for TBase, t a TSub with its own Test).
 */
Sym *p_helper_member(P *p, Type *t, const char *key)
{
    Type *h = p_helper_for(p, t), *c;
    Sym *m = h != NULL ? class_find(h, key) : NULL;
    if (m == NULL)
        return NULL;
    if (t->k == T_CLASS && h->helperfor != t)
    {
        for (c = t; c != NULL && c != h->helperfor; c = c->parent)
        {
            if (c->members != NULL && scope_find(c->members, key) != NULL)
                return NULL;
        }
    }
    return m;
}

/*---------------------------------------------------------------------------*/

static void i_type_section(P *p)
{
    Vec fwds = {0};
    Vec *saved = i_fwds;
    int i;
    Attr *pend = NULL;
    const char *pendname = NULL;
    i_fwds = &fwds;
    p_next(p);
    for (;;)
    {
        Pos pos;
        const char *name;
        /* attributes: the type declared after them has them (its own name's, not an alias's) */
        if (pend != NULL && pendname != NULL)
        {
            Sym *ts = scope_find(p->scope, np_lower(p->np, pendname));
            if (ts != NULL && ts->k == SK_TYPE && ts->ty != NULL && ts->ty->tsym == ts)
                ts->ty->attrs = pend;
        }
        pend = p_attributes(p);
        pendname = TOK.k == TK_ID ? TOK.text : NULL;
        if (!(TOK.k == TK_ID && !i_section_word(p) &&
              !(np_eq(TOK.text, "generic") && (lex_peek(p->lx)->k == KW_FUNCTION || lex_peek(p->lx)->k == KW_PROCEDURE))))
            break;
        /* Free Pascal's generic TList<T> = ... (objfpc's word for a generic type) */
        if (np_eq(TOK.text, "generic") && lex_peek(p->lx)->k == TK_ID)
            p_next(p);
        pos = TOK.pos;
        name = p_ident(p);
        Sym *s;
        Type *t;
        int packed = 0;
        if (TOK.k == TK_LT)
        {
            /* a generic type: TList<T> = class ... */
            i_generic_decl(p, name, pos);
            continue;
        }
        p_expect(p, TK_EQ);
        if (TOK.k == KW_TYPE && lex_peek(p->lx)->k == TK_ID && np_eq(lex_peek(p->lx)->text, "helper") &&
            !(p_lookup(p, "helper", NULL) != NULL && p_lookup(p, "helper", NULL)->k == SK_TYPE))
        {
            /* Free Pascal's type helper for Integer: a record helper */
            s = p_declare(p, p->scope, SK_TYPE, name, pos);
            t = i_helper(p, s);
            p_expect(p, TK_SEMI);
            continue;
        }
        /* type T = type Integer: a new type, the same here */
        p_accept(p, KW_TYPE);
        packed = p_accept(p, KW_PACKED);
        if (packed && p->u->bitpacking && TOK.k == KW_RECORD)
            packed = 2;
        if (!packed && TOK.k == TK_ID && np_eq(TOK.text, "bitpacked") && lex_peek(p->lx)->k == KW_RECORD)
        {
            /* Free Pascal's bitpacked record: its ordinal fields by their bits */
            p_next(p);
            packed = 2;
        }
        if ((TOK.k == KW_CLASS || TOK.k == KW_RECORD) && lex_peek(p->lx)->k == TK_ID && np_eq(lex_peek(p->lx)->text, "helper"))
        {
            /* class helper for TFoo, record helper for string */
            s = p_declare(p, p->scope, SK_TYPE, name, pos);
            t = i_helper(p, s);
            p_expect(p, TK_SEMI);
            continue;
        }
        if (TOK.k == KW_CLASS || TOK.k == KW_OBJECT || TOK.k == KW_INTERFACE)
        {
            /* a class may name itself in its members: its type exists before its body */
            Sym *prior = scope_find(p->scope, np_lower(p->np, name));
            Type *fwd = NULL;
            if (prior != NULL && prior->k == SK_TYPE && prior->ty != NULL && prior->ty->isforward && ((prior->ty->k == T_CLASS && TOK.k == KW_CLASS) || (prior->ty->k == T_INTF && TOK.k == KW_INTERFACE)))
            {
                s = prior;
                fwd = prior->ty;
            }
            else
                s = p_declare(p, p->scope, SK_TYPE, name, pos);
            t = p_class_type(p, s, fwd);
            if (t->k == T_CLASSREF && t->tsym == NULL)
                t->tsym = s;
            s->ty = t;
            if (fwd == NULL && p->proc == NULL && t->unit == p->u)
                vec_push(p->np, &p->u->types, t);
            while (TOK.k == TK_ID && (np_eq(TOK.text, "deprecated") || np_eq(TOK.text, "platform") || np_eq(TOK.text, "sealed") || np_eq(TOK.text, "abstract")))
                p_next(p);
            p_expect(p, TK_SEMI);
            continue;
        }
        s = p_declare(p, p->scope, SK_TYPE, name, pos);
        if (TOK.k == KW_RECORD)
        {
            /* a record may name itself in its methods: its type exists before its body */
            t = type_new(p->np, T_RECORD);
            t->tsym = s;
            t->packed = packed != 0;
            s->ty = t;
            i_record_into(p, t);
            if (packed == 2)
                p_bitpack(p, t);
        }
        else
        {
            t = p_type(p);
            /* packed array under bitpacking (Mac Pascal's mode, {$BITPACKING ON}): bitpacked */
            if (packed && p->u->bitpacking && t->k == T_ARRAY && t->tsym == NULL)
                p_bitpack(p, t);
        }
        s->ty = t;
        if (t->tsym == NULL)
            t->tsym = s;
        if (t->unit == p->u && (t->k == T_RECORD || t->k == T_ARRAY || t->k == T_PROC || t->k == T_ENUM || t->k == T_DYN || t->k == T_PTR || t->k == T_SSTR || t->k == T_SET || t->k == T_INT))
        {
            if (p->proc == NULL)
                vec_push(p->np, &p->u->types, t);
        }
        while (TOK.k == TK_ID && (np_eq(TOK.text, "deprecated") || np_eq(TOK.text, "platform")))
        {
            p_next(p);
            if (TOK.k == TK_STR)
                p_next(p);
        }
        p_expect(p, TK_SEMI);
    }
    {
        Sym *s;
        for (s = p->scope->first; s != NULL; s = s->next)
        {
            if (s->k == SK_TYPE && s->ty != NULL && (s->ty->k == T_CLASS || s->ty->k == T_INTF) && s->ty->isforward && s->ty->unit == p->u)
            {
                np_error(p->np, s->pos, "the class '%s' is declared but its body never comes", s->name);
                s->ty->isforward = 0;
            }
        }
    }
    for (i = 0; i < fwds.n; i++)
    {
        Fwd *f = fwds.p[i];
        Sym *s = p_lookup(p, np_lower(p->np, f->name), NULL);
        if (s == NULL || s->k != SK_TYPE)
        {
            np_error(p->np, f->pos, "unknown type '%s'", f->name);
            f->ptr->base = p->np->t_int32;
        }
        else
            f->ptr->base = s->ty;
    }
    i_fwds = saved;
}

/*---------------------------------------------------------------------------*/

/* A local variable's value (var N: Integer = 5): given at each call, before the routine's first
 * statement. An array's, a record's comes from a typed constant of its own (np_v_N). */
static void i_local_value(P *p, Sym *s, Node *init, Pos pos)
{
    Node *n = node_new(p, S_ASSIGN, pos);
    n->a = p_var_node(p, s, pos);
    if (init->k == E_CONST && s->ty->k != T_SET)
        n->b = init;
    else
    {
        Sym *c = p_declare(p, p->scope, SK_VAR, ar_printf(p->np, "np_v_%s", s->name), pos);
        c->ty = s->ty;
        c->typedconst = 1;
        c->init = init;
        vec_push(p->np, &p->proc->locals, c);
        n->b = p_var_node(p, c, pos);
    }
    vec_push(p->np, &p->proc->localvalues, n);
}

/*---------------------------------------------------------------------------*/

static void i_var_section(P *p)
{
    p_next(p);
    while (TOK.k == TK_ID && !i_section_word(p))
    {
        Vec names = {0};
        Vec poss = {0};
        Type *ty;
        Node *init = NULL;
        Sym *absvar = NULL;
        int64_t absaddr = -1;
        Pos ipos = TOK.pos;
        Vec made = {0};
        int i;
        do
        {
            Pos *pos = ar_alloc(p->np, sizeof(Pos));
            *pos = TOK.pos;
            vec_push(p->np, &names, (void *)p_ident(p));
            vec_push(p->np, &poss, pos);
        } while (p_accept(p, TK_COMMA));
        p_expect(p, TK_COLON);
        ty = p_type(p);
        if (TOK.k == TK_ID && np_eq(TOK.text, "absolute"))
        {
            Pos pos;
            p_next(p);
            pos = TOK.pos;
            if (TOK.k == TK_ID)
            {
                absvar = p_lookup(p, TOK.key, NULL);
                p_next(p);
                if (absvar == NULL || (absvar->k != SK_VAR && absvar->k != SK_PARAM))
                {
                    np_error(p->np, pos, "'absolute' needs a variable");
                    absvar = NULL;
                }
            }
            else
            {
                /* the Atari's system variables (var hz200: LongInt absolute $4BA): nprt's
                   page of them (np_lowmem) */
                Node *a = p_expr(p);
                if (a->k != E_CONST || a->v.k != V_INT || a->v.i < 0 || a->v.i >= 0x2000)
                    np_error(p->np, pos, "'absolute' with an address: one of the Atari's system variables ($0..$1FFF)");
                else
                    absaddr = a->v.i;
            }
        }
        if (p_accept(p, TK_EQ))
        {
            ipos = TOK.pos;
            init = p_typedconst(p, ty);
        }
        for (i = 0; i < names.n; i++)
        {
            Sym *s = p_declare(p, p->scope, SK_VAR, names.p[i], *(Pos *)poss.p[i]);
            s->threadvar = p->np->inthreadvar && p->proc == NULL;
            vec_push(p->np, &made, s);
            s->ty = ty;
            if (init != NULL && p->proc != NULL && absvar == NULL && absaddr < 0)
                i_local_value(p, s, init, ipos);
            else
                s->init = init;
            if (absvar != NULL)
            {
                s->absolute = 1;
                s->absvar = absvar;
            }
            else if (absaddr >= 0)
            {
                s->absolute = 1;
                s->absaddr = absaddr;
            }
            if (p->proc != NULL)
                vec_push(p->np, &p->proc->locals, s);
            else
                vec_push(p->np, &p->u->vars, s);
        }
        p_expect(p, TK_SEMI);
        i_linkage(p, (Sym **)made.p, made.n);
    }
}

/*---------------------------------------------------------------------------*/

static void i_label_section(P *p)
{
    p_next(p);
    do
    {
        Pos pos = TOK.pos;
        const char *name;
        Sym *s;
        if (TOK.k == TK_INT)
        {
            name = ar_printf(p->np, "%lld", (long long)TOK.ival);
            p_next(p);
        }
        else
            name = p_ident(p);
        s = p_declare(p, p->scope, SK_LABEL, name, pos);
        if (p->proc != NULL)
            vec_push(p->np, &p->proc->labels, s);
    } while (p_accept(p, TK_COMMA));
    p_expect(p, TK_SEMI);
}

/*---------------------------------------------------------------------------*/

void p_routine_params(P *p, Param **params, int *nparams, Type **result, int isfunc)
{
    Vec ps = {0};
    int i;
    if (p_accept(p, TK_LPAREN))
    {
        if (TOK.k != TK_RPAREN)
        {
            do
            {
                PMode mode = PM_VALUE;
                int byref = 0;
                Vec names = {0};
                Type *ty = NULL;
                Node *def = NULL;
                Attr *attrs = p_attributes(p);
                if (p_accept(p, KW_VAR))
                    mode = PM_VAR;
                else if (p_accept(p, KW_CONST))
                    mode = PM_CONST;
                else if (TOK.k == TK_ID && np_eq(TOK.text, "constref") && lex_peek(p->lx)->k == TK_ID)
                {
                    /* Free Pascal's constref: a const parameter here, its address in an external routine */
                    p_next(p);
                    mode = PM_CONST;
                    byref = 1;
                }
                else if (TOK.k == TK_ID && np_eq(TOK.text, "out") && lex_peek(p->lx)->k == TK_ID)
                {
                    p_next(p);
                    mode = PM_OUT;
                }
                do
                    vec_push(p->np, &names, (void *)p_ident(p));
                while (p_accept(p, TK_COMMA));
                if (p_accept(p, TK_COLON))
                {
                    if (TOK.k == KW_ARRAY)
                    {
                        p_next(p);
                        p_expect(p, KW_OF);
                        ty = type_new(p->np, T_OPEN);
                        if (TOK.k == KW_CONST)
                        {
                            /* array of const: TVarRecs, each saying what it holds */
                            p_next(p);
                            ty->base = p->np->t_varrec;
                        }
                        else
                            ty->base = p_type(p);
                        ty->unit = p->u;
                    }
                    else if (TOK.k == KW_STRING)
                        ty = p_string_type(p);
                    else if (TOK.k == KW_FILE)
                    {
                        p_next(p);
                        ty = p->np->t_file;
                    }
                    else
                        ty = p_type(p);
                    if (p_accept(p, TK_EQ))
                        def = p_constexpr(p);
                }
                else
                {
                    if (mode == PM_VALUE)
                        np_error(p->np, TOK.pos, "a value parameter needs a type");
                    ty = p->np->t_untyped;
                }
                for (i = 0; i < names.n; i++)
                {
                    Param *pa = ar_alloc(p->np, sizeof(Param));
                    pa->name = names.p[i];
                    pa->ty = ty;
                    pa->mode = mode;
                    pa->def = def;
                    pa->attrs = attrs;
                    pa->byref = byref;
                    vec_push(p->np, &ps, pa);
                }
            } while (p_accept(p, TK_SEMI));
        }
        p_expect(p, TK_RPAREN);
    }
    *nparams = ps.n;
    *params = ar_alloc(p->np, sizeof(Param) * (size_t)(ps.n ? ps.n : 1));
    for (i = 0; i < ps.n; i++)
        (*params)[i] = *(Param *)ps.p[i];
    *result = NULL;
    if (isfunc)
    {
        if (p_accept(p, TK_COLON))
        {
            if (TOK.k == KW_STRING)
                *result = p_string_type(p);
            else
                *result = p_type(p);
        }
        else
            *result = NULL; /* the implementation of a function declared before */
    }
}

/*---------------------------------------------------------------------------*/

static int i_same_params(Proc *a, Param *ps, int n, Type *result)
{
    int i;
    if (a->nparams != n)
        return 0;
    for (i = 0; i < n; i++)
    {
        if (a->params[i].mode != ps[i].mode || !type_same(a->params[i].ty, ps[i].ty))
            return 0;
    }
    if (result != NULL && a->result != NULL && !type_same(a->result, result))
        return 0;
    return 1;
}

/*---------------------------------------------------------------------------*/

static const char *i_ckeyword(NPascal *np, const char *name)
{
    static const char *const kw[] = {"auto", "break", "char", "continue", "default", "double", "enum", "extern", "float", "int", "long", "register",
        "return", "short", "signed", "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned", "void", "volatile", "inline", "restrict",
        "main", "errno", "stdin", "stdout", "stderr", "NULL", "EOF", "bool", "true", "false", "asm", "_Bool", "assert", "offsetof", "setjmp", "longjmp",
        "jmp_buf", "exit", "abort", "malloc", "free", "memcpy", "memset", "strlen", "printf", "abs", "sin", "cos", "exp", "log", "sqrt", "floor", "ceil",
        "fabs", "time", "clock", "signal", "raise", "remove", "rename", "system", "min", "max", "INFINITY", "NAN", "M_PI", "unix", "linux", "WIN32",
        "_WIN32", "near", "far", "small", "Result", "Self", NULL};
    int i;
    for (i = 0; kw[i] != NULL; i++)
    {
        if (strcmp(kw[i], name) == 0)
            return ar_printf(np, "%s_", name);
    }
    /* names the C code itself uses (_f, _up, _tN, np_..., gx_...) */
    if (name[0] == '_' || strncmp(name, "np_", 3) == 0 || strncmp(name, "gx_", 3) == 0 || strncmp(name, "NP", 2) == 0 || strncmp(name, "Gx", 2) == 0 || strncmp(name, "GX", 2) == 0)
        return ar_printf(np, "%s_", name);
    return name;
}

/*---------------------------------------------------------------------------*/

/* external 'lib' name 'x': a constant string (a Char's too), NULL and the message for anything else */
static const char *i_extstr(P *p, const char *what)
{
    Pos pos = TOK.pos;
    Node *e = p_expr(p);
    if (e->k == E_CONST && e->v.k == V_STR)
        return e->v.s;
    if (e->k == E_CONST && e->ty != NULL && e->ty->k == T_CHAR)
    {
        char c = (char)e->v.i;
        return ar_strndup(p->np, &c, 1);
    }
    np_error(p->np, pos, "%s", what);
    return NULL;
}

/*---------------------------------------------------------------------------*/

static void i_block(P *p, int isprogram);

static Node *i_compound(P *p);

static void i_proc_body(P *p, Proc *pr, Pos pos);

/* TFoo.Name's header and body, after the class's name */
static void i_method_impl(P *p, Pos pos, Tok kind, const char *cname, int classmethod, int isop, const char *start, Pos spos)
{
    Sym *cs = p_lookup(p, np_lower(p->np, cname), NULL);
    i_method_impl_cls(p, pos, kind, cs != NULL && cs->k == SK_TYPE ? cs->ty : NULL, cname, classmethod, isop, start, spos);
}

/* TFoo.Name's header and body, TOK at the '.': cls the class, object or record (NULL if cname is none) */
static void i_method_impl_cls(P *p, Pos pos, Tok kind, Type *cls, const char *cname, int classmethod, int isop, const char *start, Pos spos)
{
    const char *name;
    Param *params;
    int nparams;
    Type *result;
    Proc *pr = NULL;
    Sym *s;
    p_expect(p, TK_DOT);
    name = p_ident(p);
    /* TOuter.TInner.Method: a nested class's method */
    while (TOK.k == TK_DOT && cls != NULL && cls->members != NULL)
    {
        Sym *m = scope_find(cls->members, np_lower(p->np, name));
        if (m == NULL || m->k != SK_TYPE || m->ty == NULL)
            break;
        cls = m->ty;
        cname = name;
        p_next(p);
        name = p_ident(p);
    }
    if (classmethod && (kind == KW_CONSTRUCTOR || kind == KW_DESTRUCTOR))
    {
        name = kind == KW_CONSTRUCTOR ? CLASS_CTOR : CLASS_DTOR;
        kind = KW_PROCEDURE;
    }
    if (TOK.k == TK_LT && cls != NULL)
    {
        /* class procedure TArray.Sort<T>(...): a generic method's body, kept for its instances */
        Vec names = {0};
        i_generic_params(p, &names);
        i_generic_routine(p, pos, kind, name, &names, 0, start, spos, cls, classmethod);
        return;
    }
    if (cls != NULL && cls->members != NULL && (type_isclasslike(cls) || cls->k == T_RECORD))
    {
        /* the header sees the class's own types (function TFoo.Get: TFoo.TKind written TKind) */
        Scope cs, *saved = p->scope;
        memset(&cs, 0, sizeof(cs));
        cs.parent = p->scope;
        cs.unit = p->u;
        cs.proc = p->scope != NULL ? p->scope->proc : NULL;
        cs.selfclass = cls;
        p->scope = &cs;
        p_routine_params(p, &params, &nparams, &result, kind == KW_FUNCTION);
        p->scope = saved;
    }
    else
        p_routine_params(p, &params, &nparams, &result, kind == KW_FUNCTION);
    p_expect(p, TK_SEMI);
    while (TOK.k == TK_ID && (np_eq(TOK.text, "overload") || np_eq(TOK.text, "virtual") || np_eq(TOK.text, "override") || np_eq(TOK.text, "cdecl") ||
                              np_eq(TOK.text, "stdcall") || np_eq(TOK.text, "inline") || np_eq(TOK.text, "reintroduce") || np_eq(TOK.text, "pascal") ||
                              np_eq(TOK.text, "register") || np_eq(TOK.text, "static")))
    {
        p_next(p);
        p_expect(p, TK_SEMI);
    }
    if (cls == NULL || !(type_isclasslike(cls) || (cls->k == T_RECORD && cls->members != NULL)))
    {
        np_error(p->np, pos, "'%s' is not a class, object or record", cname);
        return;
    }
    /* the Copy operator's constref source: by its address (as its declaration has it) */
    if (isop && np_eq(name, "copy") && nparams == 2 && params[0].mode != PM_VAR && params[0].mode != PM_OUT)
        params[0].mode = PM_VAR;
    s = cls->members != NULL ? scope_find(cls->members, isop ? ar_printf(p->np, "operator %s", np_lower(p->np, name)) : np_lower(p->np, name)) : NULL;
    for (; s != NULL && s->k == SK_PROC; s = s->overload)
    {
        Proc *o = s->proc;
        int i, same = o->nparams == nparams;
        if (o->defined)
            continue;
        if (nparams == 0 && result == NULL)
        {
            /* no header repeated: the one without parameters, else the first still to be written */
            if (pr == NULL || o->nparams == 0)
                pr = o;
            if (o->nparams == 0)
                break;
            continue;
        }
        for (i = 0; same && i < nparams; i++)
            same = o->params[i].mode == params[i].mode && type_same(o->params[i].ty, params[i].ty);
        if (same)
        {
            pr = o;
            break;
        }
    }
    if (pr == NULL)
    {
        np_error(p->np, pos, "the %s '%s' has no %s '%s' with these parameters (or it is written already)", cls->k == T_OBJECT ? "object" : cls->k == T_RECORD ? "record" : "class", cname, isop ? "operator" : "method", name);
        /* its body, read for the errors in it */
        pr = ar_alloc(p->np, sizeof(Proc));
        pr->params = params;
        pr->nparams = nparams;
        pr->result = result;
        pr->ofclass = cls;
        pr->vslot = -1;
        pr->cname = "np_unknown_";
    }
    else if (pr->isabstract)
        np_error(p->np, pos, "'%s' is abstract: it has no body", name);
    if ((kind == KW_CONSTRUCTOR) != (pr->isctor != 0 || pr->isrecctor != 0) || (kind == KW_DESTRUCTOR) != (pr->isdtor != 0) || classmethod != pr->isclassmethod)
        np_error(p->np, pos, "'%s' is declared as another kind of method", name);
    pr->pos = pos;
    i_proc_body(p, pr, pos);
}

/* procedure or function: header, directives, body (or forward/external) */
static void i_generic_impl(P *p, Pos pos, Tok kind, const char *gname, int classmethod, int isop, const char *start, Pos spos, Vec *pnames);

/*
 * Free Pascal's global operator: operator <op> (params) [R]: T, a function "operator <name>"
 * (Add, Negative, Implicit ... as a record's class operators) that i_op_call finds too
 */
static const char *i_operator_header(P *p, Param **params, int *nparams, Type **result, const char **resname)
{
    const char *op = NULL;
    int k = (int)TOK.k;
    Pos pos = TOK.pos;
    switch (k)
    {
    case TK_PLUS: op = "Add"; break;
    case TK_MINUS: op = "Subtract"; break;
    case TK_STAR: op = "Multiply"; break;
    case TK_SLASH: op = "Divide"; break;
    case KW_DIV: op = "IntDivide"; break;
    case KW_MOD: op = "Modulus"; break;
    case TK_EQ: op = "Equal"; break;
    case TK_NE: op = "NotEqual"; break;
    case TK_LT: op = "LessThan"; break;
    case TK_LE: op = "LessThanOrEqual"; break;
    case TK_GT: op = "GreaterThan"; break;
    case TK_GE: op = "GreaterThanOrEqual"; break;
    case KW_AND: op = "LogicalAnd"; break;
    case KW_OR: op = "LogicalOr"; break;
    case KW_XOR: op = "LogicalXor"; break;
    case KW_NOT: op = "LogicalNot"; break;
    case KW_SHL: op = "LeftShift"; break;
    case KW_SHR: op = "RightShift"; break;
    case KW_IN: op = "In"; break;
    case TK_ASSIGN: op = "Implicit"; break;
    case TK_ID:
        op = np_eq(TOK.text, "explicit") ? "Explicit" : np_eq(TOK.text, "inc") ? "Inc" : np_eq(TOK.text, "dec") ? "Dec" : np_eq(TOK.text, "enumerator") ? "Enumerator" : NULL;
        break;
    default:
        break;
    }
    if (op == NULL)
        np_error(p->np, pos, "an operator expected, not %s", tok_name(TOK.k));
    p_next(p);
    if (k == TK_STAR && TOK.k == TK_STAR)
    {
        op = "Power";
        p_next(p);
    }
    p_routine_params(p, params, nparams, result, 0);
    if (TOK.k == TK_ID)
        *resname = p_ident(p);
    p_expect(p, TK_COLON);
    *result = TOK.k == KW_STRING ? p_string_type(p) : p_type(p);
    if (*nparams == 1 && k == TK_MINUS)
        op = "Negative";
    else if (*nparams == 1 && k == TK_PLUS)
        op = "Positive";
    p->np->globalops = 1;
    return ar_printf(p->np, "operator %s", op != NULL ? op : "None");
}

static void i_routine(P *p, int interface)
{
    Pos pos = TOK.pos;
    const char *start = TOK.at;
    Tok kind = TOK.k;
    int isfunc = TOK.k == KW_FUNCTION;
    const char *name, *resname = NULL;
    Param *params;
    int nparams;
    Type *result;
    Sym *sym = NULL, *prev;
    Proc *pr, *existing = NULL;
    int overload = 0, isoper = TOK.k == TK_ID;
    if (isoper)
        kind = KW_FUNCTION, isfunc = 1;
    p_next(p);
    if (isoper)
        name = i_operator_header(p, &params, &nparams, &result, &resname);
    else
    {
        name = p_ident(p);
        if (TOK.k == TK_DOT && i_objfpc_impl(p, pos, kind, name, 0, 0, start, pos))
            return;
        if (TOK.k == TK_DOT)
        {
            i_method_impl(p, pos, kind, name, 0, 0, start, pos);
            return;
        }
        if (TOK.k == TK_LT)
        {
            /* TList<T>.Add's implementation, or a generic routine: Max<T>(...) */
            Vec names = {0};
            i_generic_params(p, &names);
            if (TOK.k == TK_DOT)
                i_generic_impl(p, pos, kind, name, 0, 0, start, pos, &names);
            else
                i_generic_routine(p, pos, kind, name, &names, interface, start, pos, NULL, 0);
            return;
        }
        if (kind == KW_CONSTRUCTOR || kind == KW_DESTRUCTOR)
            np_error(p->np, pos, "a %s belongs to a class or object: TFoo.%s", kind == KW_CONSTRUCTOR ? "constructor" : "destructor", name);
        p_routine_params(p, &params, &nparams, &result, isfunc);
    }
    p_expect(p, TK_SEMI);

    pr = ar_alloc(p->np, sizeof(Proc));
    pr->params = params;
    pr->nparams = nparams;
    pr->result = result;
    pr->isfunc = isfunc;
    pr->parent = p->proc;
    pr->level = p->proc != NULL ? p->proc->level + 1 : 0;
    pr->pos = pos;
    pr->ininterface = interface;
    pr->resname = resname;

    /* directives */
    for (;;)
    {
        if (TOK.k == TK_LBRACK)
        {
            /* Free Pascal's old [public, alias: 'x'], [external name 'x'] */
            p_next(p);
            while (TOK.k != TK_RBRACK && TOK.k != TK_EOF)
            {
                if (TOK.k == TK_ID && np_eq(TOK.text, "external"))
                    pr->external = 1;
                else if (TOK.k == TK_ID && np_eq(TOK.text, "name") && lex_peek(p->lx)->k == TK_STR && pr->external)
                {
                    p_next(p);
                    pr->extname = TOK.str;
                }
                p_next(p);
            }
            p_expect(p, TK_RBRACK);
            p_accept(p, TK_SEMI);
            continue;
        }
        if (TOK.k != TK_ID)
            break;
        if (np_eq(TOK.text, "forward"))
            pr->forward = 1;
        else if (np_eq(TOK.text, "overload"))
            overload = 1;
        else if (np_eq(TOK.text, "cdecl"))
            pr->cdecl = 1;
        else if (np_eq(TOK.text, "inline"))
            pr->inlined = 1;
        else if ((np_eq(TOK.text, "gemdos") || np_eq(TOK.text, "bios") || np_eq(TOK.text, "xbios")) && lex_peek(p->lx)->k == TK_LPAREN)
        {
            /* ST Pascal, Personal Pascal: a TOS call by its number */
            pr->trap = np_eq(TOK.text, "gemdos") ? 1 : np_eq(TOK.text, "bios") ? 2 : 3;
            pr->external = 1;
            p_next(p);
            p_next(p);
            pr->trapno = (int)p_constint(p, NULL);
            p_expect(p, TK_RPAREN);
            p_accept(p, TK_SEMI);
            continue;
        }
        else if (np_eq(TOK.text, "noreturn"))
            ; /* Free Pascal's: the routine never returns (as C, it would not matter here) */
        else if (np_eq(TOK.text, "alias") && lex_peek(p->lx)->k == TK_COLON)
        {
            /* Free Pascal's alias: 'name' -- another symbol for the routine; the program has its own */
            p_next(p);
            p_next(p);
            if (TOK.k == TK_STR)
                p_next(p);
            p_accept(p, TK_SEMI);
            continue;
        }
        else if (np_eq(TOK.text, "syscall") && (lex_peek(p->lx)->k == TK_INT || lex_peek(p->lx)->k == TK_ID))
        {
            /* Free Pascal's Atari units: syscall <trap> <function>, TOS's traps 1 (GEMDOS), 13 (BIOS)
               and 14 (XBIOS) */
            Pos at = TOK.pos;
            int64_t t;
            p_next(p);
            t = p_constint(p, NULL);
            pr->trapno = (int)p_constint(p, NULL);
            pr->trap = t == 1 ? 1 : t == 13 ? 2 : t == 14 ? 3 : 0;
            if (pr->trap == 0)
                np_error(p->np, at, "syscall %d: only TOS's traps 1, 13 and 14", (int)t);
            pr->external = 1;
            p_accept(p, TK_SEMI);
            continue;
        }
        else if (np_eq(TOK.text, "c") && MODE_ST(p_mode(p)))
            pr->cdecl = 1;
        else if (np_eq(TOK.text, "external"))
        {
            p_next(p);
            pr->external = 1;
            if (TOK.k == TK_STR || (TOK.k == TK_ID && !np_eq(TOK.text, "name") && !np_eq(TOK.text, "index")))
                pr->extlib = i_extstr(p, "the library's name as a string expected");
            if (TOK.k == TK_ID && np_eq(TOK.text, "name"))
            {
                p_next(p);
                pr->extname = i_extstr(p, "the external name as a string expected");
            }
            else if (TOK.k == TK_ID && np_eq(TOK.text, "index") && pr->extlib != NULL)
            {
                p_next(p);
                pr->extindex = (int)p_constint(p, NULL);
            }
            if (TOK.k == TK_ID && np_eq(TOK.text, "delayed"))
                p_next(p); /* Delphi's: the library loaded at the first call */
            p_accept(p, TK_SEMI);
            continue;
        }
        else if (!(np_eq(TOK.text, "stdcall") || np_eq(TOK.text, "pascal") || np_eq(TOK.text, "register") || np_eq(TOK.text, "far") ||
                   np_eq(TOK.text, "near") || np_eq(TOK.text, "export") || np_eq(TOK.text, "assembler") || np_eq(TOK.text, "deprecated") ||
                   np_eq(TOK.text, "platform") || np_eq(TOK.text, "safecall") || np_eq(TOK.text, "interrupt") ||
                   np_eq(TOK.text, "ms_abi_default") || np_eq(TOK.text, "ms_abi_cdecl") || np_eq(TOK.text, "sysv_abi_default") ||
                   np_eq(TOK.text, "sysv_abi_cdecl") || np_eq(TOK.text, "vectorcall") || np_eq(TOK.text, "public")))
            break;
        p_next(p);
        p_expect(p, TK_SEMI);
    }

    /* the routine declared before: in the interface, or forward */
    if (p->proc == NULL)
        prev = i_unit_find(p->u, np_lower(p->np, name), 1);
    else
        prev = scope_find(p->scope, np_lower(p->np, name));
    for (sym = prev; sym != NULL && sym->k == SK_PROC; sym = sym->overload)
    {
        Proc *o = sym->proc;
        if (!o->defined && !o->external && (o->forward || o->ininterface) && !interface && (nparams == 0 && result == NULL && !pr->forward ? 1 : i_same_params(o, params, nparams, result)))
        {
            /* no header repeated: the one without parameters, else the first still to be written */
            if (existing == NULL || o->nparams == 0)
                existing = o;
            if (nparams > 0 || result != NULL || pr->forward || o->nparams == 0)
                break;
        }
    }
    if (existing != NULL)
    {
        /* the implementation may leave out the parameters */
        if (nparams == 0 && existing->nparams > 0)
        {
            pr->params = existing->params;
            pr->nparams = existing->nparams;
        }
        if (result == NULL)
            pr->result = existing->result;
        if (resname != NULL)
            existing->resname = resname;
        existing->forward = 0;
        existing->ininterface = interface;
        /* keep the first Proc (calls already point at it): give it this body */
        existing->pos = pos;
        existing->cdecl |= pr->cdecl;
        pr = existing;
        sym = pr->sym;
    }
    else
    {
        if (isfunc && result == NULL)
        {
            np_error(p->np, pos, "the function '%s' needs a result type", name);
            pr->result = p->np->t_int32;
        }
        if (prev != NULL && prev->k != SK_PROC)
        {
            np_error(p->np, pos, "'%s' is declared already", name);
            prev = NULL;
        }
        sym = ar_alloc(p->np, sizeof(Sym));
        sym->k = SK_PROC;
        sym->name = name;
        sym->key = np_lower(p->np, name);
        sym->unit = p->u;
        sym->owner = p->proc;
        sym->pos = pos;
        sym->proc = pr;
        pr->sym = sym;
        {
            Scope *s = interface ? p->u->iface : p->scope;
            int k = 0;
            Sym *o;
            if (prev != NULL)
            {
                /* an overload: the chain from the first */
                for (o = prev; o->overload != NULL; o = o->overload)
                    k++;
                o->overload = sym;
                k++;
                (void)overload;
            }
            else
            {
                sym->next = s->first;
                s->first = sym;
            }
            if (p->proc != NULL)
                pr->cname = ar_printf(p->np, "%s__%s", p->proc->cname, isoper ? ar_printf(p->np, "op_%s", name + 9) : name);
            else
                pr->cname = ar_printf(p->np, "%s__%s", p->u->cname, isoper ? ar_printf(p->np, "op_%s", name + 9) : name);
            if (k > 0)
                pr->cname = ar_printf(p->np, "%s_%d", pr->cname, k);
            /* (a TOS call by its number keeps the unit's name: its C is written here) */
            if (pr->external && pr->extlib == NULL && pr->trap == 0)
                pr->cname = pr->extname != NULL ? pr->extname : name;
        }
        sym->cname = pr->cname;
        if (p->proc != NULL)
            vec_push(p->np, &p->proc->nested, pr);
        else
            vec_push(p->np, &p->u->procs, pr);
    }
    for (nparams = 0; !(pr->external && pr->trap == 0) && nparams < pr->nparams; nparams++)
        pr->params[nparams].byref = 0;
    if (interface || pr->forward || pr->external)
        return;

    i_proc_body(p, pr, pos);
}

/*---------------------------------------------------------------------------*/

/* A routine's body: its parameters, Self and Result as names, the block */
static void i_proc_body(P *p, Proc *pr, Pos pos)
{
    int i;
    {
        Proc *saved = p->proc;
        Scope *ss = p->scope;
        Scope *ps = ar_alloc(p->np, sizeof(Scope));
        ps->parent = p->scope;
        if (pr->ofclass != NULL && pr->ofclass->helperfor != NULL)
        {
            /* a helper's method: its members, the helped type's, Self the helped value (by reference unless an object) */
            Type *tg = pr->ofclass->helperfor;
            Scope *ms = ar_alloc(p->np, sizeof(Scope));
            ms->parent = p->scope;
            ms->unit = p->u;
            if (type_isclasslike(tg) || (tg->k == T_RECORD && tg->members != NULL))
            {
                Scope *ts = ar_alloc(p->np, sizeof(Scope));
                ts->parent = p->scope;
                ts->unit = p->u;
                ts->selfclass = tg;
                ms->parent = ts;
            }
            ms->selfclass = pr->ofclass;
            ps->parent = ms;
            if (!pr->isclassmethod)
            {
                Sym *self = ar_alloc(p->np, sizeof(Sym));
                self->k = SK_PARAM;
                self->name = "Self";
                self->key = "self";
                self->unit = p->u;
                self->owner = pr;
                self->cname = "Self";
                self->pos = pos;
                self->ty = tg;
                self->pmode = tg->k == T_CLASS || tg->k == T_INTF ? PM_VALUE : PM_VAR;
                self->next = ps->first;
                ps->first = self;
                pr->selfsym = self;
                ms->selfsym = self;
            }
        }
        else if (pr->ofclass != NULL && pr->ofclass->k == T_RECORD && pr->isclassmethod)
        {
            /* a record's class method or operator: its members, no Self */
            Scope *ms = ar_alloc(p->np, sizeof(Scope));
            ms->parent = p->scope;
            ms->unit = p->u;
            ms->selfclass = pr->ofclass;
            ps->parent = ms;
        }
        else if (pr->ofclass != NULL)
        {
            /* a method sees its class's members, then the unit's names */
            Scope *ms = ar_alloc(p->np, sizeof(Scope));
            Sym *self = ar_alloc(p->np, sizeof(Sym));
            ms->parent = p->scope;
            ms->unit = p->u;
            ms->selfclass = pr->ofclass;
            ps->parent = ms;
            self->k = SK_PARAM;
            self->name = "Self";
            self->key = "self";
            self->unit = p->u;
            self->owner = pr;
            self->cname = "Self";
            self->pos = pos;
            if (pr->isclassmethod)
            {
                Type *cr = type_new(p->np, T_CLASSREF);
                cr->base = pr->ofclass;
                cr->size = p->np->t_ptr->size;
                self->ty = cr;
            }
            else
                self->ty = pr->ofclass;
            /* an object's Self is the object itself: a var parameter */
            self->pmode = (pr->ofclass->k == T_OBJECT || pr->ofclass->k == T_RECORD) && !pr->isclassmethod ? PM_VAR : PM_VALUE;
            self->next = ps->first;
            ps->first = self;
            pr->selfsym = self;
            ms->selfsym = self;
        }
        ps->unit = p->u;
        ps->proc = pr;
        pr->scope = ps;
        p->scope = ps;
        p->proc = pr;
        pr->defined = 1;
        if (pr->level > 0 && saved != NULL)
            saved->hasframe = 1;
        pr->psyms = ar_alloc(p->np, sizeof(Sym *) * (size_t)(pr->nparams ? pr->nparams : 1));
        for (i = 0; i < pr->nparams; i++)
        {
            Sym *ps2 = p_declare(p, ps, SK_PARAM, pr->params[i].name, pos);
            ps2->ty = pr->params[i].ty;
            ps2->pmode = pr->params[i].mode;
            ps2->cname = i_ckeyword(p->np, ps2->name);
            pr->psyms[i] = ps2;
        }
        if (pr->result != NULL)
        {
            Sym *r = ar_alloc(p->np, sizeof(Sym));
            r->k = SK_VAR;
            r->name = "Result";
            r->key = "result";
            r->ty = pr->result;
            r->owner = pr;
            r->unit = p->u;
            r->cname = "Result";
            pr->resultvar = r;
            /* Result as a name: Delphi's; the function's own name always */
            if (!MODE_OLD(p_mode(p)))
            {
                r->next = ps->first;
                ps->first = r;
            }
            if (pr->resname != NULL)
            {
                /* Free Pascal's operator ... R: T: R is the result */
                Sym *r2 = ar_alloc(p->np, sizeof(Sym));
                *r2 = *r;
                r2->name = pr->resname;
                r2->key = np_lower(p->np, pr->resname);
                r2->next = ps->first;
                ps->first = r2;
            }
        }
        {
            /* an anonymous method's body ends with its end: the statement goes on */
            int anon = p->anon;
            p->anon = 0;
            i_block(p, 0);
            if (!anon)
                p_expect(p, TK_SEMI);
        }
        /* locals' C names */
        for (i = 0; i < pr->locals.n; i++)
        {
            Sym *l = pr->locals.p[i];
            if (l->cname == NULL)
                l->cname = l->typedconst || l->init ? ar_printf(p->np, "%s__%s", pr->cname, l->name) : i_ckeyword(p->np, l->name);
        }
        for (i = 0; i < pr->labels.n; i++)
        {
            Sym *l = pr->labels.p[i];
            if (l->labelused && !l->labeldefined)
                np_error(p->np, l->pos, "the label '%s' is never placed", l->name);
        }
        p->proc = saved;
        p->scope = ss;
    }
}

/*---------------------------------------------------------------------------*/

static void i_declarations(P *p, int interface)
{
    for (;;)
    {
        switch ((int)TOK.k)
        {
        case KW_CONST:
            i_const_section(p);
            break;
        case KW_TYPE:
            i_type_section(p);
            break;
        case KW_VAR:
            i_var_section(p);
            break;
        case KW_LABEL:
            i_label_section(p);
            break;
        case KW_PROCEDURE:
        case KW_FUNCTION:
            i_routine(p, interface);
            break;
        case KW_CONSTRUCTOR:
        case KW_DESTRUCTOR:
            i_routine(p, interface);
            break;
        case KW_CLASS:
        {
            /* class procedure TFoo.Name */
            Pos pos, spos = TOK.pos;
            Tok kind;
            const char *cname, *start = TOK.at;
            int isop = 0;
            p_next(p);
            pos = TOK.pos;
            kind = TOK.k;
            /* class operator TVec.Add(...) */
            if (kind == TK_ID && np_eq(TOK.text, "operator"))
            {
                isop = 1;
                kind = KW_FUNCTION;
            }
            else if (kind != KW_PROCEDURE && kind != KW_FUNCTION && kind != KW_CONSTRUCTOR && kind != KW_DESTRUCTOR)
            {
                np_error(p->np, pos, "procedure or function expected after 'class'");
                break;
            }
            p_next(p);
            cname = p_ident(p);
            if (TOK.k == TK_LT && p_generic_named(p, np_lower(p->np, cname)))
            {
                Vec names = {0};
                i_generic_params(p, &names);
                i_generic_impl(p, pos, kind, cname, 1, isop, start, spos, &names);
                break;
            }
            if (TOK.k == TK_DOT && i_objfpc_impl(p, pos, kind, cname, 1, isop, start, spos))
                break;
            i_method_impl(p, pos, kind, cname, 1, isop, start, spos);
            break;
        }
        case TK_ID:
            if (i_operator_word(p))
            {
                i_routine(p, interface);
                break;
            }
            /* Free Pascal's generic function Max<T> (objfpc's word for a generic routine) */
            if (np_eq(TOK.text, "generic") && (lex_peek(p->lx)->k == KW_PROCEDURE || lex_peek(p->lx)->k == KW_FUNCTION || lex_peek(p->lx)->k == KW_CLASS))
            {
                p_next(p);
                break;
            }
            if (np_eq(TOK.text, "resourcestring"))
            {
                i_const_section(p);
                break;
            }
            if (np_eq(TOK.text, "threadvar"))
            {
                /* each thread's own variables */
                p->np->inthreadvar = 1;
                i_var_section(p);
                p->np->inthreadvar = 0;
                break;
            }
            return;
        default:
            return;
        }
    }
}

/*---------------------------------------------------------------------------*/

static Node *i_compound(P *p)
{
    Node *b = node_new(p, S_BLOCK, TOK.pos);
    Vec list = {0};
    /* inline declarations make a scope for the block, which ends with it */
    Scope *saved = p->scope, *savedblock = p->block;
    p->block = NULL;
    p_expect(p, KW_BEGIN);
    for (;;)
    {
        Node *s;
        Pos at = TOK.pos;
        if (TOK.k == KW_END)
            break;
        s = p_statement(p);
        if (s != NULL)
            vec_push(p->np, &list, s);
        if (p_accept(p, TK_SEMI))
            continue;
        if (TOK.k != KW_END)
        {
            p_expect(p, TK_SEMI);
            if (TOK.k == TK_EOF)
                break;
            /* go on at the next statement; a word that ends none here (until, else)
               would be an empty statement again and again, so it is passed over too */
            if (TOK.k != KW_END && (s == NULL || (TOK.pos.line == at.line && TOK.pos.col == at.col)))
                p_next(p);
        }
    }
    p_expect(p, KW_END);
    p->scope = saved;
    p->block = savedblock;
    b->args = (Node **)list.p;
    b->nargs = list.n;
    return b;
}

/*---------------------------------------------------------------------------*/

static void i_block(P *p, int isprogram)
{
    i_declarations(p, 0);
    if (isprogram && p->proc == NULL)
        p_rtti_thunks(p);
    if (TOK.k == KW_ASM)
    {
        np_error(p->np, TOK.pos, "assembler blocks are not available");
        while (TOK.k != KW_END && TOK.k != TK_EOF)
            p_next(p);
        p_next(p);
        return;
    }
    if (p->proc != NULL)
    {
        Vec *lv = &p->proc->localvalues;
        p->proc->body = i_compound(p);
        if (lv->n > 0)
        {
            /* the locals' values, then the routine's statements */
            Node *b = node_new(p, S_BLOCK, p->proc->body->pos);
            vec_push(p->np, lv, p->proc->body);
            b->args = (Node **)lv->p;
            b->nargs = lv->n;
            p->proc->body = b;
        }
    }
    else if (isprogram)
        p->u->init = i_compound(p);
}

/*---------------------------------------------------------------------------*/
/* Statements */

static Node *i_loop_body(P *p, Node *loop)
{
    Node *b;
    loop->loop = ++p->nloops;
    vec_push(p->np, &p->loops, loop);
    b = p_statement(p);
    p->loops.n--;
    return b;
}

/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* Inline declarations (Delphi 10.3 and later) */

/* The scope inline declarations go in: the begin..end's, made by the first */
static Scope *i_block_scope(P *p)
{
    if (p->block == NULL)
    {
        Scope *s = ar_alloc(p->np, sizeof(Scope));
        s->parent = p->scope;
        s->unit = p->u;
        s->proc = p->proc;
        p->scope = s;
        p->block = s;
    }
    return p->block;
}

/*---------------------------------------------------------------------------*/

/* A C name no other variable of the routine (or the unit's main part) has */
static const char *i_unique_cname(P *p, const char *base)
{
    Vec *list = p->proc != NULL ? &p->proc->locals : &p->u->vars;
    const char *c = base;
    int n = 1, i, clash;
    do
    {
        clash = 0;
        for (i = 0; i < list->n && !clash; i++)
        {
            const Sym *o = list->p[i];
            clash = o->cname != NULL && strcmp(o->cname, c) == 0;
        }
        for (i = 0; p->proc != NULL && i < p->proc->nparams && !clash; i++)
            clash = p->proc->psyms != NULL && p->proc->psyms[i] != NULL && p->proc->psyms[i]->cname != NULL && strcmp(p->proc->psyms[i]->cname, c) == 0;
        if (clash)
            c = ar_printf(p->np, "%s_%d", base, ++n);
    } while (clash);
    return c;
}

/*---------------------------------------------------------------------------*/

/* A variable of the routine's (a global of the main part's) declared in its body: in scope s when not NULL */
static Sym *i_inline_sym(P *p, Scope *s, const char *name, Pos pos, Type *ty)
{
    Sym *v;
    if (s != NULL)
        v = p_declare(p, s, SK_VAR, name, pos);
    else
    {
        v = ar_alloc(p->np, sizeof(Sym));
        v->k = SK_VAR;
        v->name = name;
        v->key = np_lower(p->np, name);
        v->unit = p->u;
        v->owner = p->proc;
        v->pos = pos;
    }
    v->ty = ty;
    v->cname = i_unique_cname(p, p->proc != NULL ? i_ckeyword(p->np, name) : ar_printf(p->np, "%s__%s", p->u->cname, name));
    if (p->proc != NULL)
        vec_push(p->np, &p->proc->locals, v);
    else
        vec_push(p->np, &p->u->vars, v);
    return v;
}

/*---------------------------------------------------------------------------*/

/* The type a variable gets from its value (var X := ...): a constant's a usual one */
static Type *i_infer(P *p, Node *e)
{
    Type *t = e->ty;
    if (t == NULL)
        return p->np->t_int32;
    if (e->k == E_CONST && t->k == T_INT)
        return e->v.i >= INT32_MIN && e->v.i <= INT32_MAX ? p->np->t_int32 : p->np->t_int64;
    if (e->k == E_CONST && t->k == T_REAL)
        return p->np->t_real;
    if (t->k == T_SSTR && e->k == E_CONST)
        return p->u->shortstrings ? t : p->np->t_str;
    if (t->k == T_NIL)
        return p->np->t_ptr;
    if (t->k == T_INT && t->tsym == NULL)
        return t->size <= 4 ? (t->isunsigned && t->size == 4 ? p->np->t_uint32 : p->np->t_int32) : t;
    return t;
}

/*---------------------------------------------------------------------------*/

/* var A, B: T; var A: T := e; var A := e (an assignment, or nothing) */
static Node *i_inline_var(P *p, Pos pos)
{
    Vec names = {0}, poss = {0};
    Type *ty = NULL;
    Node *init = NULL, *n;
    Sym *v = NULL;
    int i;
    p_next(p);
    do
    {
        Pos *ps = ar_alloc(p->np, sizeof(Pos));
        *ps = TOK.pos;
        vec_push(p->np, &names, (void *)p_ident(p));
        vec_push(p->np, &poss, ps);
    } while (p_accept(p, TK_COMMA));
    if (p_accept(p, TK_COLON))
        ty = p_type(p);
    if (p_accept(p, TK_ASSIGN))
    {
        if (names.n > 1)
            np_error(p->np, pos, "a value is for one variable");
        init = p_expr(p);
        if (ty == NULL)
            ty = i_infer(p, init);
    }
    else if (ty == NULL)
    {
        np_error(p->np, pos, "the variable needs a type or a value");
        ty = p->np->t_int32;
    }
    for (i = 0; i < names.n; i++)
        v = i_inline_sym(p, i_block_scope(p), names.p[i], *(Pos *)poss.p[i], ty);
    if (init == NULL || v == NULL)
        return node_new(p, S_EMPTY, pos);
    n = node_new(p, S_ASSIGN, pos);
    n->a = p_var_node(p, v, pos);
    n->b = p_convert(p, init, ty, "the variable's value");
    return n;
}

/*---------------------------------------------------------------------------*/

/* const X = e; const X: T = e (a constant of the block) */
static Node *i_inline_const(P *p, Pos pos)
{
    const char *name;
    Pos npos;
    Type *ty = NULL;
    Node *e;
    Sym *s;
    p_next(p);
    npos = TOK.pos;
    name = p_ident(p);
    if (p_accept(p, TK_COLON))
        ty = p_type(p);
    p_expect(p, TK_EQ);
    e = p_constexpr(p);
    if (ty != NULL)
        e = p_convert(p, e, ty, "the constant");
    s = p_declare(p, i_block_scope(p), SK_CONST, name, npos);
    if (e->k != E_CONST)
        np_error(p->np, npos, "'%s' needs a value known when compiling", name);
    s->ty = ty != NULL ? ty : e->ty;
    s->v = e->v;
    return node_new(p, S_EMPTY, pos);
}

/*---------------------------------------------------------------------------*/

/* One of the compiler's own variables (np_inN): no name the program sees */
static Sym *i_own_var(P *p, Type *ty, Pos pos)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "np_in%d", ++p->ninline);
    return i_inline_sym(p, NULL, ar_strdup(p->np, buf), pos, ty);
}

/*---------------------------------------------------------------------------*/

static Node *i_assign(P *p, Node *lhs, Node *rhs, Pos pos)
{
    Node *n = node_new(p, S_ASSIGN, pos);
    n->a = lhs;
    n->b = p_convert(p, rhs, lhs->ty, "the loop's variable");
    return n;
}

/*---------------------------------------------------------------------------*/

static Node *i_block2(P *p, Node *a, Node *b, Pos pos)
{
    Node *n = node_new(p, S_BLOCK, pos);
    n->args = ar_alloc(p->np, sizeof(Node *) * 2);
    n->args[0] = a;
    n->args[1] = b;
    n->nargs = 2;
    return n;
}

/*---------------------------------------------------------------------------*/

/*
 * for x in c do s, after "in": an array's, a string's, a set's elements as a counted
 * loop over c (kept in a variable of its own unless it is one):
 *   np_i := low to high do begin x := c[np_i]; s end
 *   (a set: np_i := its type's low to high do if np_i in c then begin x := np_i; s end)
 * A class, record or interface: its enumerator, GetEnumerator's, as Delphi's
 *   np_e := c.GetEnumerator; [try] while np_e.MoveNext do begin x := np_e.Current; s end
 *   [finally np_e.Free end: an object's]
 */
static Node *i_for_enum(P *p, Node *n, Node *x, Node *c, Node *get, Pos pos)
{
    Node *ev, *cond, *cur, *pre, *body;
    Sym *e;
    Type *et;
    if (get == NULL || get->ty == NULL || get->ty->k == T_VOID)
    {
        np_error(p->np, c->pos, "%s has no GetEnumerator for for..in", type_name(p->np, c->ty));
        p_expect(p, KW_DO);
        (void)i_loop_body(p, n);
        return node_new(p, S_EMPTY, pos);
    }
    e = i_own_var(p, get->ty, pos);
    ev = p_var_node(p, e, pos);
    pre = i_assign(p, ev, get, pos);
    cond = p_member(p, p_var_node(p, e, pos), "MoveNext", pos);
    cur = p_member(p, p_var_node(p, e, pos), "Current", pos);
    if (cond == NULL || cur == NULL)
    {
        np_error(p->np, c->pos, "the enumerator %s needs MoveNext and Current", type_name(p->np, get->ty));
        p_expect(p, KW_DO);
        (void)i_loop_body(p, n);
        return node_new(p, S_EMPTY, pos);
    }
    et = cur->ty;
    if (x->ty == NULL)
    {
        x->ty = et;
        x->sym->ty = et;
    }
    n->k = S_WHILE;
    n->a = p_convert(p, cond, p->np->t_bool, "MoveNext");
    if (get->ty->k == T_CLASS)
    {
        /* GetEnumerator's nil: no loop (Free Pascal's) */
        Node *nl = p_const_node(p, p->np->t_nil, pos);
        nl->v.k = V_NIL;
        n->a = p_binop(p, KW_AND, p_binop(p, TK_NE, p_var_node(p, e, pos), nl, pos), n->a, pos);
    }
    p_expect(p, KW_DO);
    body = i_loop_body(p, n);
    n->b = i_block2(p, i_assign(p, x, cur, pos), body, pos);
    n->c = n->d = NULL;
    if (get->ty->k == T_CLASS)
    {
        /* an object: freed after the loop, however it ends */
        Node *t = node_new(p, S_TRY, pos), *fr = p_member(p, p_var_node(p, e, pos), "Free", pos), *call;
        t->op = 1;
        t->b = n;
        call = node_new(p, S_CALL, pos);
        call->a = fr;
        t->c = fr != NULL ? call : node_new(p, S_EMPTY, pos);
        return i_block2(p, pre, t, pos);
    }
    return i_block2(p, pre, n, pos);
}

/*---------------------------------------------------------------------------*/

static Node *i_for_in(P *p, Node *n, Node *x, Pos pos)
{
    Node *c = p_expr(p);
    Type *t = c->ty;
    Node *pre = NULL, *coll, *lo, *hi, *body, *get;
    Sym *i;
    Type *et;
    if (c->k == E_PROP)
        c = p_prop_read(p, c);
    t = c->ty;
    /* Free Pascal's operator Enumerator (C: T), then the type's own GetEnumerator */
    if (t != NULL && (get = p_enumerator(p, c, pos)) != NULL)
        return i_for_enum(p, n, x, c, get, pos);
    if (t != NULL && (type_isclasslike(t) || t->k == T_INTF || (t->k == T_RECORD && t->members != NULL)))
        return i_for_enum(p, n, x, c, p_member(p, c, "GetEnumerator", pos), pos);
    if (t == NULL || !(t->k == T_ARRAY || t->k == T_DYN || t->k == T_OPEN || t->k == T_STR || t->k == T_SSTR || t->k == T_SET))
    {
        np_error(p->np, c->pos, "for..in needs an array, a string, a set or something with GetEnumerator");
        p_expect(p, KW_DO);
        (void)i_loop_body(p, n);
        return node_new(p, S_EMPTY, pos);
    }
    et = t->k == T_STR || t->k == T_SSTR ? p->np->t_char : t->base;
    if (et == NULL)
        et = p->np->t_int32;
    if (x->ty == NULL)
    {
        /* for var x in: its type is the elements' */
        x->ty = et;
        x->sym->ty = et;
    }
    if (!p_assignable(p, x->ty, (Node *)&(Node){.k = E_VAR, .ty = et}))
        np_error(p->np, x->pos, "the loop's variable must take %s", type_name(p->np, et));
    /* the collection: a variable already, or one of its own */
    if (c->k == E_VAR && t->k != T_SET)
        coll = c;
    else if (t->k == T_SET && c->k == E_VAR)
        coll = c;
    else
    {
        Sym *cv = i_own_var(p, t->k == T_OPEN ? t : t, pos);
        coll = p_var_node(p, cv, pos);
        pre = i_assign(p, coll, c, pos);
    }
    if (t->k == T_SET)
    {
        Type *bt = t->base != NULL ? t->base : p->np->t_uint8;
        i = i_own_var(p, bt, pos);
        lo = p_int_node(p, bt->lo, bt, pos);
        hi = p_int_node(p, bt->hi, bt, pos);
        get = p_var_node(p, i, pos);
    }
    else if (t->k == T_ARRAY)
    {
        Type *it = t->index != NULL ? t->index : p->np->t_int32;
        i = i_own_var(p, it, pos);
        lo = p_int_node(p, t->lo, it, pos);
        hi = p_int_node(p, t->hi, it, pos);
        get = p_index(p, coll, p_var_node(p, i, pos));
    }
    else
    {
        int str = t->k == T_STR || t->k == T_SSTR;
        i = i_own_var(p, str ? p->np->t_int32 : p->np->t_nint, pos);
        lo = p_int_node(p, str ? 1 : 0, i->ty, pos);
        hi = str ? p_length(p, coll, pos) : p_binop(p, TK_MINUS, p_length(p, coll, pos), p_int_node(p, 1, NULL, pos), pos);
        get = p_index(p, coll, p_var_node(p, i, pos));
    }
    n->a = p_var_node(p, i, pos);
    n->b = p_convert(p, lo, i->ty, "the loop's start");
    n->c = p_convert(p, hi, i->ty, "the loop's end");
    p_expect(p, KW_DO);
    body = i_loop_body(p, n);
    body = i_block2(p, i_assign(p, x, get, pos), body, pos);
    if (t->k == T_SET)
    {
        Node *iff = node_new(p, S_IF, pos);
        iff->a = p_binop(p, KW_IN, p_var_node(p, i, pos), coll, pos);
        iff->b = body;
        body = iff;
    }
    n->d = body;
    return pre != NULL ? i_block2(p, pre, n, pos) : n;
}

/*---------------------------------------------------------------------------*/

static Node *i_for(P *p, Pos pos)
{
    Node *n = node_new(p, S_FOR, pos);
    Node *v;
    Scope *saved = p->scope;
    p_next(p);
    /* for var I := ... / for var X in ...: a variable of the loop */
    if (TOK.k == KW_VAR)
    {
        Pos vpos;
        const char *name;
        Type *ty = NULL;
        Scope *ls = ar_alloc(p->np, sizeof(Scope));
        Sym *s;
        Node *r;
        p_next(p);
        vpos = TOK.pos;
        name = p_ident(p);
        if (p_accept(p, TK_COLON))
            ty = p_type(p);
        ls->parent = p->scope;
        ls->unit = p->u;
        ls->proc = p->proc;
        if (TOK.k == KW_IN)
        {
            p_next(p);
            s = i_inline_sym(p, ls, name, vpos, ty);
            v = p_var_node(p, s, vpos);
            p->scope = ls;
            r = i_for_in(p, n, v, pos);
            p->scope = saved;
            return r;
        }
        p_expect(p, TK_ASSIGN);
        {
            Node *start = p_expr(p);
            if (ty == NULL)
                ty = i_infer(p, start);
            s = i_inline_sym(p, ls, name, vpos, ty);
            v = p_var_node(p, s, vpos);
            n->a = v;
            n->b = p_convert(p, start, ty, "the loop's start");
        }
        if (!type_ordinal(ty))
            np_error(p->np, vpos, "a for loop's variable must be an ordinal variable");
        if (TOK.k == KW_DOWNTO)
            n->down = 1, p_next(p);
        else
            p_expect(p, KW_TO);
        n->c = p_convert(p, p_expr(p), ty, "the loop's end");
        p_expect(p, KW_DO);
        p->scope = ls;
        n->d = i_loop_body(p, n);
        p->scope = saved;
        return n;
    }
    v = p_designator(p, 0);
    if (TOK.k == KW_IN)
    {
        p_next(p);
        if (v->k == E_PROP || !v->lvalue)
            np_error(p->np, v->pos, "a for..in loop's variable must be a variable");
        return i_for_in(p, n, v, pos);
    }
    if (v->k != E_VAR || !type_ordinal(v->ty))
        np_error(p->np, v->pos, "a for loop's variable must be an ordinal variable");
    else if (v->sym->k == SK_PARAM && v->sym->pmode != PM_VALUE)
        np_error(p->np, v->pos, "a for loop's variable must be a local variable");
    n->a = v;
    p_expect(p, TK_ASSIGN);
    n->b = p_convert(p, p_expr(p), v->ty, "the loop's start");
    if (TOK.k == KW_DOWNTO)
        n->down = 1, p_next(p);
    else
        p_expect(p, KW_TO);
    n->c = p_convert(p, p_expr(p), v->ty, "the loop's end");
    p_expect(p, KW_DO);
    n->d = i_loop_body(p, n);
    return n;
}

/*---------------------------------------------------------------------------*/

static Node *i_case(P *p, Pos pos)
{
    Node *n = node_new(p, S_CASE, pos);
    Vec arms = {0};
    Type *ty;
    int i;
    p_next(p);
    n->a = p_expr(p);
    ty = n->a->ty;
    if (!type_ordinal(ty) && !type_isstring(ty))
        np_error(p->np, n->a->pos, "case needs an ordinal value");
    p_expect(p, KW_OF);
    while (TOK.k != KW_END && TOK.k != KW_ELSE && TOK.k != TK_EOF && !(TOK.k == TK_ID && np_eq(TOK.text, "otherwise")))
    {
        CaseArm *arm = ar_alloc(p->np, sizeof(CaseArm));
        Vec labels = {0};
        do
        {
            Pos lp = TOK.pos;
            Node *l = p_constexpr(p);
            if (p_accept(p, TK_DOTDOT))
            {
                Node *r = node_new(p, E_RANGE, lp);
                r->a = l;
                r->b = p_constexpr(p);
                r->ty = l->ty;
                if (l->k != E_CONST || r->b->k != E_CONST)
                    np_error(p->np, lp, "case labels must be constants");
                else if (!p_assignable(p, ty, l) || !p_assignable(p, ty, r->b))
                    np_error(p->np, lp, "the label's type does not match the case's");
                l = r;
            }
            else if (l->k != E_CONST)
                np_error(p->np, lp, "case labels must be constants");
            else if (!p_assignable(p, ty, l))
                np_error(p->np, lp, "the label's type does not match the case's");
            vec_push(p->np, &labels, l);
        } while (p_accept(p, TK_COMMA));
        p_expect(p, TK_COLON);
        arm->labels = (Node **)labels.p;
        arm->nlabels = labels.n;
        if (TOK.k == TK_SEMI || TOK.k == KW_END)
            arm->body = NULL;
        else
            arm->body = p_statement(p);
        vec_push(p->np, &arms, arm);
        if (!p_accept(p, TK_SEMI))
            break;
    }
    if (TOK.k == KW_ELSE || (TOK.k == TK_ID && np_eq(TOK.text, "otherwise")))
    {
        Node *b = node_new(p, S_BLOCK, TOK.pos);
        Vec list = {0};
        p_next(p);
        p_accept(p, TK_COLON);
        while (TOK.k != KW_END && TOK.k != TK_EOF)
        {
            Node *s = p_statement(p);
            if (s != NULL)
                vec_push(p->np, &list, s);
            if (!p_accept(p, TK_SEMI))
                break;
        }
        b->args = (Node **)list.p;
        b->nargs = list.n;
        n->elsepart = b;
    }
    p_expect(p, KW_END);
    n->arms = ar_alloc(p->np, sizeof(CaseArm) * (size_t)(arms.n ? arms.n : 1));
    for (i = 0; i < arms.n; i++)
        n->arms[i] = *(CaseArm *)arms.p[i];
    n->narms = arms.n;
    return n;
}

/*---------------------------------------------------------------------------*/

static Node *i_with(P *p, Pos pos)
{
    Node *n = node_new(p, S_WITH, pos);
    Vec recs = {0};
    Scope *saved = p->scope;
    int i;
    p_next(p);
    do
    {
        Node *r = p_expr(p);
        Scope *ws;
        Node *w = node_new(p, S_WITH, r->pos);
        if (r->ty == NULL || (r->ty->k != T_RECORD && !type_isclasslike(r->ty)))
        {
            np_error(p->np, r->pos, "with needs a record, an object or a class");
            continue;
        }
        /* a record value (a function's, ObjectGEM's with Rect do): its copy (emit.c) */
        if (!r->lvalue && r->ty->k != T_CLASS && r->ty->k != T_RECORD)
            np_error(p->np, r->pos, "with needs a variable");
        w->a = r;
        w->withno = ++p->nwiths;
        /* by its number, for the names it makes visible */
        while (p->withs.n <= w->withno)
            vec_push(p->np, &p->withs, NULL);
        p->withs.p[w->withno] = w;
        ws = ar_alloc(p->np, sizeof(Scope));
        ws->parent = p->scope;
        ws->unit = p->u;
        ws->proc = p->proc;
        ws->withtype = r->ty;
        ws->withtemp = w->withno;
        p->scope = ws;
        vec_push(p->np, &recs, w);
    } while (p_accept(p, TK_COMMA));
    p_expect(p, KW_DO);
    n->b = p_statement(p);
    p->scope = saved;
    n->args = (Node **)recs.p;
    n->nargs = recs.n;
    for (i = 0; i < recs.n; i++)
        ((Node *)recs.p[i])->ty = ((Node *)recs.p[i])->a->ty;
    return n;
}

/*---------------------------------------------------------------------------*/

static Sym *i_label_ref(P *p, int place)
{
    Pos pos = TOK.pos;
    const char *name;
    Sym *s;
    if (TOK.k == TK_INT)
    {
        name = ar_printf(p->np, "%lld", (long long)TOK.ival);
        p_next(p);
    }
    else
        name = p_ident(p);
    s = p_lookup(p, np_lower(p->np, name), NULL);
    if (s == NULL || s->k != SK_LABEL)
    {
        np_error(p->np, pos, "'%s' is not a declared label", name);
        return NULL;
    }
    if (s->owner != p->proc)
    {
        np_error(p->np, pos, "goto only within the same routine");
        return NULL;
    }
    if (place)
    {
        if (s->labeldefined)
            np_error(p->np, pos, "the label '%s' is placed already", name);
        s->labeldefined = 1;
    }
    else
        s->labelused = 1;
    if (s->cname == NULL)
        s->cname = ar_printf(p->np, "L_%s", name);
    return s;
}

/*---------------------------------------------------------------------------*/

/* Statements up to one of two words (not read) */
static Node *i_list(P *p, Tok a, Tok b, int otherwise)
{
    Node *n = node_new(p, S_BLOCK, TOK.pos);
    Vec list = {0};
    while (TOK.k != a && TOK.k != b && TOK.k != TK_EOF && !(otherwise && TOK.k == TK_ID && np_eq(TOK.text, "on")))
    {
        Node *s = p_statement(p);
        if (s != NULL)
            vec_push(p->np, &list, s);
        if (!p_accept(p, TK_SEMI))
            break;
    }
    n->args = (Node **)list.p;
    n->nargs = list.n;
    return n;
}

/*---------------------------------------------------------------------------*/

/* try ... except [on [E:] T do s; ...] [else ...] end, try ... finally ... end */
static Node *i_try(P *p, Pos pos)
{
    Node *n = node_new(p, S_TRY, pos);
    Vec ons = {0};
    p_next(p);
    n->b = i_list(p, KW_EXCEPT, KW_FINALLY, 0);
    if (p_accept(p, KW_FINALLY))
    {
        n->op = 1;
        n->c = i_list(p, KW_END, KW_END, 0);
        p_expect(p, KW_END);
        return n;
    }
    p_expect(p, KW_EXCEPT);
    p->nhandlers++;
    if (TOK.k == TK_ID && np_eq(TOK.text, "on"))
    {
        while (TOK.k == TK_ID && np_eq(TOK.text, "on"))
        {
            Node *h = node_new(p, S_ON, TOK.pos);
            Scope *saved = p->scope;
            const char *vname = NULL;
            Pos vpos;
            p_next(p);
            vpos = TOK.pos;
            if (TOK.k == TK_ID && lex_peek(p->lx)->k == TK_COLON)
            {
                vname = p_ident(p);
                p_next(p);
            }
            h->ty = p_type(p);
            if (h->ty->k != T_CLASS)
                np_error(p->np, vpos, "on needs a class (an exception's)");
            h->withno = p->nhandlers;
            if (vname != NULL)
            {
                /* E: a variable of the handler, the exception (not to be freed by the program) */
                Scope *hs = ar_alloc(p->np, sizeof(Scope));
                Sym *v = ar_alloc(p->np, sizeof(Sym));
                hs->parent = p->scope;
                hs->unit = p->u;
                hs->proc = p->proc;
                v->k = SK_VAR;
                v->name = vname;
                v->key = np_lower(p->np, vname);
                v->ty = h->ty;
                v->unit = p->u;
                v->owner = p->proc;
                v->pos = vpos;
                v->cname = ar_printf(p->np, "np_on%d_%s", ++p->non, vname);
                v->next = hs->first;
                hs->first = v;
                if (p->proc != NULL)
                    vec_push(p->np, &p->proc->locals, v);
                else
                {
                    v->cname = ar_printf(p->np, "%s__np_on%d_%s", p->u->cname, p->non, vname);
                    vec_push(p->np, &p->u->vars, v);
                }
                h->sym = v;
                p->scope = hs;
            }
            p_expect(p, KW_DO);
            h->a = p_statement(p);
            p->scope = saved;
            vec_push(p->np, &ons, h);
            if (!p_accept(p, TK_SEMI))
                break;
        }
        if (p_accept(p, KW_ELSE))
            n->elsepart = i_list(p, KW_END, KW_END, 0);
    }
    else
        n->elsepart = i_list(p, KW_END, KW_END, 0); /* every exception */
    p->nhandlers--;
    p_expect(p, KW_END);
    n->args = (Node **)ons.p;
    n->nargs = ons.n;
    n->withno = p->nhandlers + 1;
    return n;
}

/*---------------------------------------------------------------------------*/

Node *p_statement(P *p)
{
    Pos pos = TOK.pos;
    Node *n;
    switch ((int)TOK.k)
    {
    case TK_SEMI:
    case KW_END:
    case KW_UNTIL:
    case KW_ELSE:
        return node_new(p, S_EMPTY, pos);
    case TK_INT:
    {
        Node *l;
        Sym *s;
        if (lex_peek(p->lx)->k != TK_COLON)
            break;
        s = i_label_ref(p, 1);
        p_expect(p, TK_COLON);
        l = node_new(p, S_LABEL, pos);
        l->sym = s;
        l->a = p_statement(p);
        return l;
    }
    case KW_BEGIN:
        return i_compound(p);
    case KW_VAR:
        /* an inline variable (Delphi's newer ones; not in the old modes) */
        if (MODE_OLD(p_mode(p)))
            break;
        return i_inline_var(p, pos);
    case KW_CONST:
        if (MODE_OLD(p_mode(p)))
            break;
        return i_inline_const(p, pos);
    case KW_IF:
        n = node_new(p, S_IF, pos);
        p_next(p);
        n->a = p_convert(p, p_expr(p), p->np->t_bool, "the condition");
        p_expect(p, KW_THEN);
        n->b = p_statement(p);
        if (p_accept(p, KW_ELSE))
            n->c = p_statement(p);
        return n;
    case KW_WHILE:
        n = node_new(p, S_WHILE, pos);
        p_next(p);
        n->a = p_convert(p, p_expr(p), p->np->t_bool, "the condition");
        p_expect(p, KW_DO);
        n->b = i_loop_body(p, n);
        return n;
    case KW_REPEAT:
    {
        Node *b = node_new(p, S_BLOCK, pos);
        Vec list = {0};
        n = node_new(p, S_REPEAT, pos);
        p_next(p);
        n->loop = ++p->nloops;
        vec_push(p->np, &p->loops, n);
        while (TOK.k != KW_UNTIL && TOK.k != TK_EOF)
        {
            Node *s = p_statement(p);
            if (s != NULL)
                vec_push(p->np, &list, s);
            if (!p_accept(p, TK_SEMI))
                break;
        }
        p->loops.n--;
        p_expect(p, KW_UNTIL);
        b->args = (Node **)list.p;
        b->nargs = list.n;
        n->b = b;
        n->a = p_convert(p, p_expr(p), p->np->t_bool, "the condition");
        return n;
    }
    case KW_LOOP:
    {
        /* ST Pascal: LOOP statements; EXIT IF c; statements END */
        Node *b = node_new(p, S_BLOCK, pos);
        Vec list = {0};
        n = node_new(p, S_LOOP, pos);
        p_next(p);
        n->loop = ++p->nloops;
        vec_push(p->np, &p->loops, n);
        while (TOK.k != KW_END && TOK.k != TK_EOF)
        {
            Node *s = p_statement(p);
            if (s != NULL)
                vec_push(p->np, &list, s);
            if (!p_accept(p, TK_SEMI))
                break;
        }
        p->loops.n--;
        p_expect(p, KW_END);
        b->args = (Node **)list.p;
        b->nargs = list.n;
        n->b = b;
        return n;
    }
    case KW_FOR:
        return i_for(p, pos);
    case KW_CASE:
        return i_case(p, pos);
    case KW_WITH:
        return i_with(p, pos);
    case KW_GOTO:
        n = node_new(p, S_GOTO, pos);
        p_next(p);
        n->sym = i_label_ref(p, 0);
        return n;
    case KW_ASM:
        np_error(p->np, pos, "assembler blocks are not available");
        while (TOK.k != KW_END && TOK.k != TK_EOF)
            p_next(p);
        p_accept(p, KW_END);
        return node_new(p, S_EMPTY, pos);
    case KW_TRY:
        return i_try(p, pos);
    case KW_RAISE:
        n = node_new(p, S_RAISE, pos);
        p_next(p);
        if (TOK.k != TK_SEMI && TOK.k != KW_END && TOK.k != KW_ELSE && TOK.k != KW_EXCEPT && TOK.k != KW_FINALLY && TOK.k != KW_UNTIL)
        {
            n->a = p_expr(p);
            if (n->a->ty == NULL || n->a->ty->k != T_CLASS)
                np_error(p->np, n->a->pos, "raise needs an object of a class (an exception)");
            /* raise E at Address: ExceptAddr gives it */
            if (TOK.k == TK_ID && np_eq(TOK.text, "at"))
            {
                p_next(p);
                n->b = p_expr(p);
                if (n->b->ty != NULL && n->b->ty->k != T_NIL)
                    n->b = p_convert(p, n->b, p->np->t_ptr, "the address");
                if (p_accept(p, TK_COMMA))
                    (void)p_expr(p); /* (the frame) */
            }
        }
        else if (p->nhandlers == 0)
            np_error(p->np, pos, "raise without an exception only inside an except handler");
        else
            n->withno = p->nhandlers;
        return n;
    case KW_INHERITED:
    {
        /* (inherited Items[I] := x; inherited Items[I].Free) */
        Node *e = p_designator(p, 1);
        if (TOK.k == TK_ASSIGN && e->k == E_PROP)
        {
            p_next(p);
            return p_prop_write(p, e, p_expr(p), pos);
        }
        if (e->k == E_CALL)
        {
            n = node_new(p, S_CALL, pos);
            n->a = e;
            return n;
        }
        if (TOK.k == TK_ASSIGN)
        {
            int rc = p->u->rangecheck;
            p_next(p);
            n = node_new(p, S_ASSIGN, pos);
            n->a = e;
            n->b = i_rangecheck(p, p_convert(p, p_expr(p), e->ty, "the assignment"), e->ty, rc);
            return n;
        }
        return node_new(p, S_EMPTY, pos);
    }
    case TK_ID:
    {
        Token *nx = lex_peek(p->lx);
        Sym *s;
        /* a label: name ':' */
        if (nx->k == TK_COLON)
        {
            Node *l;
            Sym *ls = i_label_ref(p, 1);
            p_expect(p, TK_COLON);
            l = node_new(p, S_LABEL, pos);
            l->sym = ls;
            l->a = p_statement(p);
            return l;
        }
        /* ST Pascal: EXIT IF c leaves the loop */
        if (np_eq(TOK.text, "exit") && nx->k == KW_IF && MODE_ST(p_mode(p)))
        {
            n = node_new(p, S_EXITIF, pos);
            p_next(p);
            p_next(p);
            n->a = p_convert(p, p_expr(p), p->np->t_bool, "the condition");
            if (p->loops.n == 0)
                np_error(p->np, pos, "EXIT IF outside a loop");
            else
            {
                n->loop = ((Node *)p->loops.p[p->loops.n - 1])->loop;
                ((Node *)p->loops.p[p->loops.n - 1])->field |= 1;
            }
            return n;
        }
        /* the function's result: F := value */
        s = p_lookup(p, TOK.key, NULL);
        if (s != NULL && s->k == SK_PROC && nx->k == TK_ASSIGN)
        {
            Proc *pr;
            for (pr = p->proc; pr != NULL; pr = pr->parent)
            {
                if (pr->sym == s || (pr->sym != NULL && strcmp(pr->sym->key, s->key) == 0 && pr->sym->unit == s->unit))
                    break;
            }
            if (pr != NULL && pr->resultvar != NULL)
            {
                Node *lhs = node_new(p, E_VAR, pos);
                lhs->sym = pr->resultvar;
                lhs->ty = pr->result;
                lhs->lvalue = 1;
                p_next(p);
                p_next(p);
                n = node_new(p, S_ASSIGN, pos);
                n->a = lhs;
                n->b = p_convert(p, p_expr(p), lhs->ty, "the result");
                return n;
            }
        }
        break;
    }
    default:
        break;
    }
    /* Delphi's @P := Pointer: a procedure variable set from a pointer (GetProcAddress) */
    if (TOK.k == TK_AT)
    {
        Node *e, *v;
        p_next(p);
        e = p_designator(p, 0);
        p_expect(p, TK_ASSIGN);
        v = p_expr(p);
        if (e->ty == NULL || e->ty->k != T_PROC || e->ty->ofobject || !e->lvalue)
        {
            np_error(p->np, pos, "'@... :=' needs a procedure variable");
            return node_new(p, S_EMPTY, pos);
        }
        if (v->ty == NULL || (v->ty->k != T_PTR && v->ty->k != T_NIL && v->ty->k != T_PROC))
            np_error(p->np, v->pos, "'@%s :=' needs a pointer", "...");
        n = node_new(p, S_ASSIGN, pos);
        n->a = e;
        n->b = node_new(p, E_CONV, v->pos);
        n->b->a = v;
        n->b->ty = e->ty;
        return n;
    }
    /* assignment or call */
    {
        Node *e = p_designator(p, 1);
        if (TOK.k == TK_PLUSEQ || TOK.k == TK_MINUSEQ || TOK.k == TK_STAREQ || TOK.k == TK_SLASHEQ)
            return p_op_assign(p, e, TOK.k, pos);
        if (TOK.k == TK_ASSIGN && e->k == E_PROP)
        {
            p_next(p);
            return p_prop_write(p, e, p_expr(p), pos);
        }
        if (e->k == E_PROP)
            e = p_prop_read(p, e);
        if (TOK.k != TK_ASSIGN)
            e = p_ref_statement(p, e);
        if (TOK.k == TK_ASSIGN)
        {
            int rc = p->u->rangecheck;
            p_next(p);
            n = node_new(p, S_ASSIGN, pos);
            p_check_lvalue(p, e, "the assignment");
            n->a = e;
            n->b = i_rangecheck(p, p_convert(p, p_expr(p), e->ty, "the assignment"), e->ty, rc);
            return n;
        }
        if (e->k == E_CALL || e->k == E_BUILTIN)
        {
            if (e->k == E_BUILTIN && (e->op == B_EXIT || e->op == B_BREAK || e->op == B_CONTINUE))
            {
                if (e->op == B_EXIT)
                {
                    n = node_new(p, S_EXIT, pos);
                    n->a = e->nargs ? e->args[0] : NULL;
                    return n;
                }
                if (p->loops.n == 0)
                {
                    np_error(p->np, pos, "%s outside a loop", e->op == B_BREAK ? "Break" : "Continue");
                    return node_new(p, S_EMPTY, pos);
                }
                n = node_new(p, e->op == B_BREAK ? S_BREAK : S_CONTINUE, pos);
                n->loop = ((Node *)p->loops.p[p->loops.n - 1])->loop;
                n->a = p->loops.p[p->loops.n - 1];
                n->a->field |= e->op == B_BREAK ? 1 : 2;
                return n;
            }
            if (e->k == E_CALL && e->field == 99)
                np_error(p->np, pos, "'%s' needs arguments", e->sym->name);
            n = node_new(p, S_CALL, pos);
            n->a = e;
            return n;
        }
        np_error(p->np, pos, "a statement expected");
        return NULL;
    }
}

/*---------------------------------------------------------------------------*/
/* Units */

static void i_uses(P *p, int iface)
{
    p_next(p);
    do
    {
        Pos pos = TOK.pos;
        const char *name = p_ident(p);
        Unit *v;
        /* Delphi's dotted names: Generics.Collections (its file Generics.Collections.pas) */
        while (TOK.k == TK_DOT)
        {
            p_next(p);
            name = ar_printf(p->np, "%s.%s", name, p_ident(p));
        }
        /* FPC's: uses X in 'path' */
        if (TOK.k == KW_IN)
        {
            p_next(p);
            if (TOK.k == TK_STR)
                p_next(p);
        }
        if (np_eq(name, "system"))
            continue;
        p->np->usermode = (int)p->u->mode;
        v = np_unit(p->np, name, pos, p->u->path);
        if (v != NULL)
        {
            int i, j, dup = 0;
            /* a unit that re-exports: the units its interface uses first (found after it) */
            for (j = 0; v->reexport && j < v->nifaceuses; j++)
            {
                Unit *w = v->uses.p[j];
                int seen = 0;
                for (i = 0; i < p->u->uses.n; i++)
                    seen |= p->u->uses.p[i] == w;
                if (!seen)
                {
                    vec_push(p->np, &p->u->uses, w);
                    vec_push(p->np, &p->u->hidden, w);
                }
            }
            for (i = 0; i < p->u->uses.n; i++)
                dup |= p->u->uses.p[i] == v;
            if (!dup)
                vec_push(p->np, &p->u->uses, v);
        }
    } while (p_accept(p, TK_COMMA));
    p_expect(p, TK_SEMI);
    if (iface)
        p->u->nifaceuses = p->u->uses.n;
}

/*---------------------------------------------------------------------------*/

static void i_parser(P *p, NPascal *np, Unit *u)
{
    memset(p, 0, sizeof(*p));
    p->np = np;
    p->u = u;
    p->lx = &u->lx;
}

/*---------------------------------------------------------------------------*/

static void i_unit_names(NPascal *np, Unit *u)
{
    int i;
    for (i = 0; i < u->vars.n; i++)
    {
        Sym *s = u->vars.p[i];
        if (s->isextern)
            s->cname = s->extof != NULL ? s->extof->cname : s->extname;
        if (s->cname == NULL)
            s->cname = ar_printf(np, "%s__%s", u->cname, s->name);
    }
}

/*---------------------------------------------------------------------------*/

static char *i_cname(NPascal *np, const char *name)
{
    /* a C-friendly prefix: dots of Delphi's unit names become _ */
    char *c = ar_strdup(np, name);
    char *q;
    for (q = c; *q; q++)
    {
        if (*q == '.')
            *q = '_';
    }
    return c;
}

/*---------------------------------------------------------------------------*/

Unit *np_unit(NPascal *np, const char *name, Pos pos, const char *from)
{
    int i;
    char *path = NULL;
    uint32_t size = 0;
    char *text;
    Unit *u;
    for (i = 0; i < np->units.n; i++)
    {
        u = np->units.p[i];
        if (np_eq(u->name, name))
        {
            if (u->state == U_INTERFACE)
            {
                np_error(np, pos, "the units' interfaces use each other in a circle (through '%s')", name);
                return NULL;
            }
            return u;
        }
    }
    if (np_eq(name, "system"))
    {
        /* the System unit's Pascal part is the compiler's own */
        extern const char *np_sysunit_text;
        size = (uint32_t)strlen(np_sysunit_text);
        text = malloc(size + 1);
        memcpy(text, np_sysunit_text, size + 1);
        path = malloc(16);
        strcpy(path, "System.pas");
    }
    else
    {
        np->fromtp = 0;
        text = np->load != NULL ? np->load(np->loaduser, name, 0, from, &path, &size) : NULL;
    }
    if (text == NULL && np_unit_base(name) != name)
    {
        /* Delphi's own by its full name: System.SysUtils is SysUtils */
        const char *base = np_unit_base(name);
        for (i = 0; i < np->units.n; i++)
        {
            if (np_eq(((Unit *)np->units.p[i])->name, base))
                return np_unit(np, base, pos, from);
        }
        text = np->load != NULL ? np->load(np->loaduser, base, 0, from, &path, &size) : NULL;
        if (text != NULL)
            name = base;
    }
    if (text == NULL)
    {
        np_error(np, pos, "cannot find the unit '%s'", name);
        return NULL;
    }
    u = np_unit_text(np, name, path, text, size, NULL);
    free(text);
    free(path);
    return u;
}

/*---------------------------------------------------------------------------*/

Unit *np_unit_text(NPascal *np, const char *name, const char *path, const char *text, uint32_t size, LineMap *map)
{
    Unit *u;
    P pp, *p = &pp;
    u = ar_alloc(np, sizeof(Unit));
    u->path = ar_strdup(np, path);
    u->text = ar_strndup(np, text, size);
    u->size = size;
    u->linemap = map;
    u->mode = np->mode;
    u->shortstrings = MODE_OLD(np->mode);
    u->fpcdialect = np->mode == MODE_FPC;
    u->iocheck = 1;
    u->enumsize = np->mode == MODE_FPC ? 4 : 0;
    u->setalloc = np->mode == MODE_FPC ? 0 : 1;
    u->state = U_INTERFACE;
    np_unit_defines(np, u);
    if (np->fromtp)
    {
        /* a unit of Turbo Pascal's world (npascal_search_tp's folders): Free Pascal's mode, as Free Pascal
           reads them; used by an Atari Pascal's unit, that Pascal's (ObjectGEM's units, Pure Pascal's,
           say no mode) -- a {$MODE} in the unit has the last word */
        u->mode = np->usermode == MODE_PUREPASCAL || MODE_ST((Mode)np->usermode) ? (Mode)np->usermode : MODE_FPC;
        u->shortstrings = 1;
        u->fpcdialect = u->mode == MODE_FPC;
    }
    u->name = ar_strdup(np, name);
    u->key = np_lower(np, name);
    u->cname = i_cname(np, name);
    vec_push(np, &np->units, u);
    u->iface = ar_alloc(np, sizeof(Scope));
    u->iface->np = np;
    u->iface->unit = u;
    u->impl = ar_alloc(np, sizeof(Scope));
    u->impl->np = np;
    u->impl->unit = u;
    u->impl->parent = u->iface;
    if (np_eq(name, "system"))
    {
        u->mode = MODE_DELPHI;
        u->shortstrings = 0;
        np->sysunit = u;
    }
    else if (np->sysunit != NULL)
    {
        /* every unit uses System */
        vec_push(np, &u->uses, np->sysunit);
        u->nifaceuses = u->uses.n;
    }

    lex_open(&u->lx, np, u, u->path, u->text, u->size);
    i_parser(p, np, u);
    p_expect(p, KW_UNIT);
    {
        Pos np2 = TOK.pos;
        const char *uname = p_ident(p);
        while (TOK.k == TK_DOT)
        {
            p_next(p);
            uname = ar_printf(np, "%s.%s", uname, p_ident(p));
        }
        if (!np_eq(uname, name))
            np_error(np, np2, "the file of unit '%s' holds unit '%s'", name, uname);
        else
            u->name = uname;
    }
    p_expect(p, TK_SEMI);
    p_expect(p, KW_INTERFACE);
    p->scope = u->iface;
    if (TOK.k == KW_USES)
        i_uses(p, 1);
    i_declarations(p, 1);
    if (TOK.k != KW_IMPLEMENTATION)
        p_expect(p, KW_IMPLEMENTATION);
    u->state = U_READY;
    return u;
}

/*---------------------------------------------------------------------------*/

void np_parse_implementation(NPascal *np, Unit *u)
{
    P pp, *p = &pp;
    int i;
    i_parser(p, np, u);
    p_expect(p, KW_IMPLEMENTATION);
    p->scope = u->impl;
    if (TOK.k == KW_USES)
        i_uses(p, 0);
    i_declarations(p, 0);
    p_rtti_thunks(p);
    if (TOK.k == KW_INITIALIZATION || TOK.k == KW_BEGIN)
    {
        Node *b = node_new(p, S_BLOCK, TOK.pos);
        Vec list = {0};
        p_next(p);
        while (TOK.k != KW_END && TOK.k != KW_FINALIZATION && TOK.k != TK_EOF)
        {
            Node *s = p_statement(p);
            if (s != NULL)
                vec_push(np, &list, s);
            if (!p_accept(p, TK_SEMI))
                break;
        }
        b->args = (Node **)list.p;
        b->nargs = list.n;
        u->init = b;
    }
    if (TOK.k == KW_FINALIZATION)
    {
        Node *b = node_new(p, S_BLOCK, TOK.pos);
        Vec list = {0};
        p_next(p);
        while (TOK.k != KW_END && TOK.k != TK_EOF)
        {
            Node *s = p_statement(p);
            if (s != NULL)
                vec_push(np, &list, s);
            if (!p_accept(p, TK_SEMI))
                break;
        }
        b->args = (Node **)list.p;
        b->nargs = list.n;
        u->fini = b;
    }
    p_expect(p, KW_END);
    p_expect(p, TK_DOT);
    for (i = 0; i < u->procs.n; i++)
    {
        Proc *pr = u->procs.p[i];
        if (!pr->defined && !pr->external && !pr->isabstract)
            np_error(np, pr->pos, "'%s' is declared but never written", pr->sym->name);
    }
    i_unit_names(np, u);
    u->state = U_DONE;
}

/*---------------------------------------------------------------------------*/

void np_parse_program(NPascal *np, Unit *u)
{
    P pp, *p = &pp;
    int i;
    lex_open(&u->lx, np, u, u->path, u->text, u->size);
    i_parser(p, np, u);
    u->iface = ar_alloc(np, sizeof(Scope));
    u->iface->np = np;
    u->iface->unit = u;
    u->impl = u->iface;
    p->scope = u->iface;
    if (TOK.k == KW_PROGRAM)
    {
        p_next(p);
        u->name = p_ident(p);
        u->key = np_lower(np, u->name);
        /* program Name(input, output); */
        if (p_accept(p, TK_LPAREN))
        {
            do
                (void)p_ident(p);
            while (p_accept(p, TK_COMMA));
            p_expect(p, TK_RPAREN);
        }
        p_expect(p, TK_SEMI);
    }
    else if (TOK.k == KW_UNIT)
    {
        np_error(np, TOK.pos, "a program expected; this is a unit");
        return;
    }
    u->cname = ar_printf(np, "%s", i_cname(np, u->name));
    if (TOK.k == KW_USES)
        i_uses(p, 1);
    u->state = U_READY;
    i_block(p, 1);
    p_expect(p, TK_DOT);
    for (i = 0; i < u->procs.n; i++)
    {
        Proc *pr = u->procs.p[i];
        if (!pr->defined && !pr->external && !pr->isabstract)
            np_error(np, pr->pos, "'%s' is declared but never written", pr->sym->name);
    }
    i_unit_names(np, u);
    u->state = U_DONE;
}

/*---------------------------------------------------------------------------*/
/* Run-time type information: published properties' readers and writers */

/* A type's name as this unit sees it (for a cast), or NULL */
static const char *i_rtti_tname(P *p, Type *t)
{
    Sym *s;
    if (t == NULL || t->tsym == NULL)
        return NULL;
    s = p_lookup(p, t->tsym->key, NULL);
    if (s == NULL || s->k != SK_TYPE || s->ty != t)
        return NULL;
    return t->tsym->name;
}

/*
 * The published properties of the unit's classes (or the program's): a hidden routine that
 * reads each and one that writes it, with the signatures TypInfo calls them by (GetOrdProp's
 * function (O: Pointer): Int64, SetStrProp's procedure (O: Pointer; const V: AnsiString) ...).
 * Written as Pascal and read here, at the end of the declarations; the tables are emit.c's.
 */
void p_rtti_thunks(P *p)
{
    NPascal *np = p->np;
    Unit *u = p->u;
    Buf b = {0};
    Vec props = {0}, gets = {0}, sets = {0}, stores = {0};
    int i, saved[3];
    for (i = 0; i < u->types.n; i++)
    {
        Type *t = u->types.p[i];
        const char *cn;
        Sym *s;
        if (t->k != T_CLASS || t->members == NULL || t->isinst || t->ofgen != NULL || t->isgenparam)
            continue;
        if ((cn = i_rtti_tname(p, t)) == NULL)
            continue;
        for (s = t->members->first; s != NULL; s = s->next)
        {
            Prop *pr = s->prop;
            Type *pt = s->ty;
            const char *tn = i_rtti_tname(p, pt);
            int no = ++np->rttithunks;
            const char *g = NULL, *w = NULL;
            if (s->k != SK_PROPERTY || s->visibility != 3 || pr == NULL || pr->nparams > 0 || s->classvar || pt == NULL)
                continue;
            /* (one an ancestor's that this class publishes again has them already; write-only: none) */
            if (pr->rget != NULL || pr->rset != NULL || pr->read == NULL)
                continue;
            switch (pt->k)
            {
            case T_INT:
                g = pt->size == 8 && pt->isunsigned ? "Int64(%s(O).%s)" : "%s(O).%s";
                w = pt->size == 8 && pt->isunsigned ? "%s(O).%s := QWord(V)" : "%s(O).%s := V";
                buf_printf(&b, "function NPRttiG%d(O: Pointer): Int64; begin NPRttiG%d := ", no, no);
                break;
            case T_ENUM:
            case T_BOOL:
            case T_CHAR:
            case T_WCHAR:
                g = "Ord(%s(O).%s)";
                w = pt->k == T_BOOL ? "%s(O).%s := V <> 0" : pt->k == T_CHAR ? "%s(O).%s := Chr(V)" : NULL;
                buf_printf(&b, "function NPRttiG%d(O: Pointer): Int64; begin NPRttiG%d := ", no, no);
                break;
            case T_SET:
                if (tn == NULL)
                    continue;
                /* (a set's first 64 elements as an Int64's bits, element I bit I: on a big-endian CPU byte by byte) */
                buf_printf(&b, "function NPRttiG%d(O: Pointer): Int64; var S: %s; R: Int64; B: array[0..7] of Byte; I: Integer; "
                           "begin S := %s(O).%s; R := 0; {$IFDEF ENDIAN_BIG} Move(S, B, 8); for I := 7 downto 0 do "
                           "R := (R shl 8) or B[I]; {$ELSE} Move(S, R, 8); {$ENDIF} NPRttiG%d := R; end;\n",
                           no, tn, cn, s->name, no);
                break;
            case T_REAL:
                g = "%s(O).%s";
                w = "%s(O).%s := V";
                buf_printf(&b, "function NPRttiG%d(O: Pointer): Double; begin NPRttiG%d := ", no, no);
                break;
            case T_STR:
            case T_SSTR:
                g = "%s(O).%s";
                w = "%s(O).%s := V";
                buf_printf(&b, "function NPRttiG%d(O: Pointer): AnsiString; begin NPRttiG%d := ", no, no);
                break;
            case T_CLASS:
            case T_CLASSREF:
            case T_PTR:
                g = "Pointer(%s(O).%s)";
                buf_printf(&b, "function NPRttiG%d(O: Pointer): Pointer; begin NPRttiG%d := ", no, no);
                break;
            case T_PROC:
                if (!pt->ofobject || tn == NULL)
                    continue;
                buf_printf(&b, "function NPRttiG%d(O: Pointer): TMethod; var M: %s; R: TMethod; begin M := %s(O).%s; Move(M, R, SizeOf(R)); NPRttiG%d := R; end;\n",
                           no, tn, cn, s->name, no);
                break;
            case T_INTF:
                if (pt->isref)
                    continue;
                g = "%s(O).%s";
                buf_printf(&b, "function NPRttiG%d(O: Pointer): IInterface; begin NPRttiG%d := ", no, no);
                break;
            case T_RECORD:
                /* a Variant (the Variants unit's) */
                if (tn == NULL || (!np_eq(tn, "Variant") && !np_eq(tn, "OleVariant")))
                    continue;
                g = "%s(O).%s";
                w = "%s(O).%s := V";
                buf_printf(&b, "function NPRttiG%d(O: Pointer): %s; begin NPRttiG%d := ", no, tn, no);
                break;
            default:
                continue;
            }
            if (g != NULL)
            {
                buf_printf(&b, g, cn, s->name);
                buf_add(&b, "; end;\n");
            }
            vec_push(np, &props, s);
            vec_push(np, &gets, ar_printf(np, "nprttig%d", no));
            /* stored's method, which gets the property's index when it has one */
            if (pr->storedby != NULL)
            {
                buf_printf(&b, "function NPRttiT%d(O: Pointer): Int64; begin NPRttiT%d := Ord(%s(O).%s", no, no, cn, pr->storedby->name);
                if (pr->hasindex)
                    buf_printf(&b, "(%lld)", (long long)pr->index);
                buf_add(&b, "); end;\n");
            }
            vec_push(np, &stores, pr->storedby != NULL ? ar_printf(np, "nprttit%d", no) : NULL);
            /* the writer */
            if (pr->write == NULL)
            {
                vec_push(np, &sets, NULL);
                continue;
            }
            switch (pt->k)
            {
            case T_INT:
            case T_REAL:
            case T_STR:
            case T_SSTR:
                buf_printf(&b, "procedure NPRttiS%d(O: Pointer; %sV: %s); begin ", no, pt->k == T_STR || pt->k == T_SSTR ? "const " : "",
                           pt->k == T_INT ? "Int64" : pt->k == T_REAL ? "Double" : "AnsiString");
                buf_printf(&b, w, cn, s->name);
                buf_add(&b, "; end;\n");
                break;
            case T_ENUM:
            case T_WCHAR:
                if (tn == NULL)
                {
                    vec_push(np, &sets, NULL);
                    continue;
                }
                buf_printf(&b, "procedure NPRttiS%d(O: Pointer; V: Int64); begin %s(O).%s := %s(V); end;\n", no, cn, s->name, tn);
                break;
            case T_BOOL:
            case T_CHAR:
                buf_printf(&b, "procedure NPRttiS%d(O: Pointer; V: Int64); begin ", no);
                buf_printf(&b, w, cn, s->name);
                buf_add(&b, "; end;\n");
                break;
            case T_SET:
                buf_printf(&b, "procedure NPRttiS%d(O: Pointer; V: Int64); var S: %s; B: array[0..7] of Byte; I: Integer; "
                           "begin FillChar(S, SizeOf(S), 0); {$IFDEF ENDIAN_BIG} for I := 0 to 7 do begin B[I] := Byte(V); "
                           "V := V shr 8; end; Move(B, S, 8); {$ELSE} Move(V, S, 8); {$ENDIF} %s(O).%s := S; end;\n",
                           no, tn, cn, s->name);
                break;
            case T_CLASS:
            case T_CLASSREF:
                if (tn == NULL)
                {
                    vec_push(np, &sets, NULL);
                    continue;
                }
                buf_printf(&b, "procedure NPRttiS%d(O: Pointer; V: Pointer); begin %s(O).%s := %s(V); end;\n", no, cn, s->name, tn);
                break;
            case T_PTR:
                buf_printf(&b, "procedure NPRttiS%d(O: Pointer; V: Pointer); begin %s(O).%s := V; end;\n", no, cn, s->name);
                break;
            case T_PROC:
                buf_printf(&b, "procedure NPRttiS%d(O: Pointer; const V: TMethod); var M: %s; begin Move(V, M, SizeOf(M)); %s(O).%s := M; end;\n",
                           no, tn, cn, s->name);
                break;
            case T_RECORD:
                buf_printf(&b, "procedure NPRttiS%d(O: Pointer; const V: %s); begin ", no, tn);
                buf_printf(&b, w, cn, s->name);
                buf_add(&b, "; end;\n");
                break;
            default:
                vec_push(np, &sets, NULL);
                continue;
            }
            vec_push(np, &sets, ar_printf(np, "nprttis%d", no));
        }
    }
    if (props.n == 0)
        return;
    /* read with the unit's own switches off: no range checks in them */
    saved[0] = u->rangecheck;
    saved[1] = u->completebool;
    saved[2] = u->iocheck;
    u->rangecheck = 0;
    u->completebool = 0;
    u->iocheck = 0;
    {
        P q = *p;
        Lexer lx;
        Lexer *keep = p->lx;
        char *text = ar_strdup(np, b.p);
        lex_open(&lx, np, u, ar_printf(np, "%s (published properties)", u->path != NULL ? u->path : u->name), text, strlen(text));
        q.lx = &lx;
        i_declarations(&q, 0);
        if (q.lx->tok.k != TK_EOF)
            np_error(np, q.lx->tok.pos, "the published properties' hidden routines: %s unexpected", tok_name(q.lx->tok.k));
        *p = q;
        p->lx = keep;
    }
    u->rangecheck = saved[0];
    u->completebool = saved[1];
    u->iocheck = saved[2];
    for (i = 0; i < props.n; i++)
    {
        Sym *s = props.p[i];
        const char *g = gets.p[i], *w = sets.p[i], *st = stores.p[i];
        s->prop->rget = g != NULL ? p_lookup(p, g, NULL) : NULL;
        s->prop->rset = w != NULL ? p_lookup(p, w, NULL) : NULL;
        s->prop->rstored = st != NULL ? p_lookup(p, st, NULL) : NULL;
    }
    buf_free(&b);
}


/*---------------------------------------------------------------------------*/
/* The Rtti unit's extended information: the hidden routines that reach a type's members */

/* The bit of a member's visibility in {$RTTI}'s sets (private 1, protected 2, public 4, published 8) */
static int i_visbit(int vis)
{
    return vis == 1 ? 1 : vis == 2 ? 2 : vis == 3 ? 8 : 4;
}

static int i_rttivis(Type *t, int section)
{
    static const int defaults[3] = {12, 12, 15};
    return t->rttivisset ? t->rttivis[section] : defaults[section];
}

/* A name the hidden routines can write t by (a cast's: T(P^)), declaring one in types when it
 * has none (String[20], ^Integer, array of string ...); NULL when it cannot be written */
static const char *i_rtti_xname(P *p, Type *t, Buf *types, int depth)
{
    NPascal *np = p->np;
    const char *n, *b;
    if (t == NULL || depth > 8)
        return NULL;
    if ((n = i_rtti_tname(p, t)) != NULL && !(t->k == T_STR && np_eq(n, "string")))
        return n;
    if (t->isinst || t->ofgen != NULL || t->isgenparam)
        return NULL;
    switch (t->k)
    {
    case T_STR:
        return "AnsiString";
    case T_SSTR:
        n = ar_printf(np, "NPRttiT%d", ++np->rttithunks);
        buf_printf(types, "  %s = String[%d];\n", n, t->sslen);
        return n;
    case T_PTR:
        if (t->base == NULL)
            return "Pointer";
        /* fall through */
    case T_DYN:
    case T_SET:
    case T_CLASSREF:
        if ((b = i_rtti_xname(p, t->base, types, depth + 1)) == NULL)
            return NULL;
        n = ar_printf(np, "NPRttiT%d", ++np->rttithunks);
        buf_printf(types, "  %s = %s%s;\n", n, t->k == T_PTR ? "^" : t->k == T_DYN ? "array of " : t->k == T_SET ? "set of " : "class of ", b);
        return n;
    case T_ARRAY:
        if ((b = i_rtti_xname(p, t->base, types, depth + 1)) == NULL || t->index == NULL || type_integer(t->index) == 0)
            return NULL;
        n = ar_printf(np, "NPRttiT%d", ++np->rttithunks);
        buf_printf(types, "  %s = array[%lld..%lld] of %s;\n", n, (long long)t->lo, (long long)t->hi, b);
        return n;
    default:
        return NULL;
    }
}

/* The members of t its {$RTTI} shows, in their order: methods (k SK_PROC), properties, fields */
static void i_rtti_members(Type *t, SKind k, int section, Vec *out, NPascal *np)
{
    Sym *s;
    int i, j, mask = i_rttivis(t, section);
    if (t->members == NULL)
        return;
    for (s = t->members->first; s != NULL; s = s->next)
    {
        Sym *o;
        if (s->k != k)
            continue;
        for (o = s; o != NULL; o = k == SK_PROC ? o->overload : NULL)
        {
            if (o->k != k || (mask & i_visbit(o->visibility)) == 0)
                continue;
            if (k == SK_PROC && (o->proc == NULL || o->proc->ofclass != t || o->proc->isoperator || o->proc->ofgen != NULL))
                continue;
            if (k == SK_FIELD && o->classvar)
                continue;
            for (j = 0; j < out->n && out->p[j] != o; j++)
                ;
            if (j == out->n)
                vec_push(np, out, o);
        }
    }
    /* by their place in the text */
    for (i = 1; i < out->n; i++)
    {
        for (j = i; j > 0; j--)
        {
            Sym *a = out->p[j - 1], *b = out->p[j];
            if (a->pos.line < b->pos.line || (a->pos.line == b->pos.line && a->pos.col <= b->pos.col))
                break;
            out->p[j - 1] = b;
            out->p[j] = a;
        }
    }
}

/* The arguments of a call from the list A: T(A^[i]^) each, from first; 0 when one cannot be written */
static int i_rtti_args(P *p, Buf *b, Param *params, int nparams, int first, Buf *types)
{
    int i;
    for (i = 0; i < nparams; i++)
    {
        Type *t = params[i].ty;
        const char *n;
        if (i > 0)
            buf_add(b, ", ");
        if (t == NULL || t->k == T_UNTYPED)
        {
            buf_printf(b, "PByte(A^[%d])^", first + i);
            continue;
        }
        if (t->k == T_OPEN || (n = i_rtti_xname(p, t, types, 0)) == NULL)
            return 0;
        buf_printf(b, "%s(A^[%d]^)", n, first + i);
    }
    return 1;
}

/* The routines that make a list's attributes: function: TObject (TFooAttribute.Create(args)) */
static void i_rtti_attrs(P *p, Attr *a, Buf *code, Vec *names)
{
    NPascal *np = p->np;
    for (; a != NULL; a = a->next)
    {
        const char *cn;
        int no;
        if (a->make != NULL || (cn = i_rtti_tname(p, a->cls)) == NULL)
            continue;
        no = ++np->rttithunks;
        buf_printf(code, "function NPRttiA%d: TObject; begin NPRttiA%d := %s.Create%s; end;\n", no, no, cn, a->args);
        vec_push(np, names, &a->make);
        vec_push(np, names, ar_printf(np, "nprttia%d", no));
    }
}

static void i_rtti_param_attrs(P *p, Param *params, int n, Buf *code, Vec *names)
{
    int i;
    for (i = 0; i < n; i++)
        i_rtti_attrs(p, params[i].attrs, code, names);
}

/* The hidden routines of one type of the unit: each method's call, each property's reader and
 * writer, a managed value's release and reference (names kept in x, found when read) */
static void i_rtti_ext_type(P *p, Type *t, Buf *types, Buf *code, Vec *names)
{
    NPascal *np = p->np;
    RttiX *x = ar_alloc(np, sizeof(RttiX));
    const char *tn = i_rtti_tname(p, t), *kn = NULL, *obj;
    int isrec = t->k == T_RECORD, i;
    t->rx = x;
    i_rtti_attrs(p, t->attrs, code, names);
    /* a managed record's or array's: its release, its reference (a copy dropped without its release) */
    if (t->managed && (t->k == T_RECORD || t->k == T_ARRAY) && tn != NULL)
    {
        int no = ++np->rttithunks;
        buf_printf(code, "procedure NPRttiZ%d(P: Pointer); var E: %s; begin %s(P^) := E; end;\n", no, tn, tn);
        buf_printf(code, "procedure NPRttiR%d(P: Pointer); var Q: ^%s; begin GetMem(Q, SizeOf(%s)); FillChar(Q^, SizeOf(%s), 0); Q^ := %s(P^); FreeMem(Q); end;\n",
                   no, tn, tn, tn, tn);
        vec_push(np, names, &x->fini);
        vec_push(np, names, ar_printf(np, "nprttiz%d", no));
        vec_push(np, names, &x->ref);
        vec_push(np, names, ar_printf(np, "nprttir%d", no));
    }
    if (t->k != T_CLASS && t->k != T_RECORD)
        return;
    if (isrec && t->members == NULL)
    {
        for (i = 0; i < t->nfields; i++)
        {
            vec_push(np, &x->fields, t->fields[i]);
            i_rtti_attrs(p, t->fields[i]->attrs, code, names);
        }
        return;
    }
    if (isrec)
    {
        int mask = i_rttivis(t, 2);
        for (i = 0; i < t->nfields; i++)
        {
            if (mask & i_visbit(t->fields[i]->visibility))
                vec_push(np, &x->fields, t->fields[i]);
        }
    }
    else
        i_rtti_members(t, SK_FIELD, 2, &x->fields, np);
    i_rtti_members(t, SK_PROC, 0, &x->meths, np);
    i_rtti_members(t, SK_PROPERTY, 1, &x->props, np);
    for (i = 0; i < x->fields.n; i++)
        i_rtti_attrs(p, ((Sym *)x->fields.p[i])->attrs, code, names);
    for (i = 0; i < x->meths.n; i++)
    {
        Sym *s = x->meths.p[i];
        i_rtti_attrs(p, s->attrs, code, names);
        i_rtti_param_attrs(p, s->proc->params, s->proc->nparams, code, names);
    }
    for (i = 0; i < x->props.n; i++)
    {
        Sym *s = x->props.p[i];
        i_rtti_attrs(p, s->attrs, code, names);
        if (s->prop != NULL)
            i_rtti_param_attrs(p, s->prop->params, s->prop->nparams, code, names);
    }
    if (tn == NULL)
        return;
    if (!isrec)
    {
        kn = ar_printf(np, "NPRttiK%d", ++np->rttithunks);
        buf_printf(types, "  %s = class of %s;\n", kn, tn);
    }
    obj = isrec ? ar_printf(np, "%s(I^)", tn) : ar_printf(np, "%s(I)", tn);
    /* (their slots first: the names list keeps their addresses) */
    for (i = 0; i < x->meths.n; i++)
        vec_push(np, &x->minv, NULL);
    for (i = 0; i < x->props.n; i++)
    {
        vec_push(np, &x->pget, NULL);
        vec_push(np, &x->pset, NULL);
    }
    /* the methods' calls: procedure (I: the object, the class or the record's address; A: the
       arguments' addresses; R: the result's) */
    for (i = 0; i < x->meths.n; i++)
    {
        Sym *s = x->meths.p[i];
        Proc *pr = s->proc;
        Buf call = {0}, args = {0};
        const char *rn = NULL;
        int no = ++np->rttithunks;
        if (pr->result != NULL && (rn = i_rtti_xname(p, pr->result, types, 0)) == NULL)
            continue;
        if (!i_rtti_args(p, &args, pr->params, pr->nparams, 0, types))
        {
            buf_free(&args);
            continue;
        }
        if (pr->isctor && !isrec)
            buf_printf(&call, "TObject(R^) := %s(I).%s(%s)", kn, s->name, args.p != NULL ? args.p : "");
        else if (pr->isrecctor)
            buf_printf(&call, "%s(R^) := %s.%s(%s)", tn, tn, s->name, args.p != NULL ? args.p : "");
        else
        {
            const char *self = pr->isclassmethod ? (isrec || pr->isstaticclass ? tn : ar_printf(np, "%s(I)", kn)) : obj;
            if (rn != NULL)
                buf_printf(&call, "%s(R^) := ", rn);
            buf_printf(&call, "%s.%s(%s)", self, s->name, args.p != NULL ? args.p : "");
        }
        buf_printf(code, "procedure NPRttiI%d(I: Pointer; A: PNPRttiArgs; R: Pointer); begin %s; end;\n", no, call.p);
        vec_push(np, names, &x->minv.p[i]);
        vec_push(np, names, ar_printf(np, "nprttii%d", no));
        buf_free(&call);
        buf_free(&args);
    }
    /* the properties' readers (I, A: the index arguments, R) and writers (I, A, V: the value's address) */
    for (i = 0; i < x->props.n; i++)
    {
        Sym *s = x->props.p[i];
        Prop *pr = s->prop;
        Buf args = {0};
        const char *vn = i_rtti_xname(p, s->ty, types, 0), *o = s->classvar ? (isrec ? tn : ar_printf(np, "%s(I)", kn)) : obj;
        int no = ++np->rttithunks;
        if (vn == NULL || pr == NULL || !i_rtti_args(p, &args, pr->params, pr->nparams, 0, types))
        {
            buf_free(&args);
            continue;
        }
        if (pr->read != NULL)
        {
            buf_printf(code, "procedure NPRttiG%d(I: Pointer; A: PNPRttiArgs; R: Pointer); begin %s(R^) := %s.%s%s%s%s; end;\n", no, vn, o, s->name,
                       pr->nparams > 0 ? "[" : "", args.p != NULL ? args.p : "", pr->nparams > 0 ? "]" : "");
            vec_push(np, names, &x->pget.p[i]);
            vec_push(np, names, ar_printf(np, "nprttig%d", no));
        }
        if (pr->write != NULL)
        {
            buf_printf(code, "procedure NPRttiS%d(I: Pointer; A: PNPRttiArgs; V: Pointer); begin %s.%s%s%s%s := %s(V^); end;\n", no, o, s->name,
                       pr->nparams > 0 ? "[" : "", args.p != NULL ? args.p : "", pr->nparams > 0 ? "]" : "", vn);
            vec_push(np, names, &x->pset.p[i]);
            vec_push(np, names, ar_printf(np, "nprttis%d", no));
        }
        buf_free(&args);
    }
}

/* One unit's (or the program's) types: their hidden routines, read in the unit's scope */
static void i_rtti_ext_unit(NPascal *np, Unit *u)
{
    P pp, *p = &pp;
    Buf types = {0}, code = {0}, all = {0};
    Vec names = {0};
    int i, saved[3];
    memset(p, 0, sizeof(*p));
    p->np = np;
    p->u = u;
    p->scope = u->impl != NULL ? u->impl : u->iface;
    if (p->scope == NULL)
        return;
    for (i = 0; i < u->types.n; i++)
    {
        Type *t = u->types.p[i];
        if (t->rx != NULL || t->isinst || t->ofgen != NULL || t->isgenparam || t->tsym == NULL || t->tsym->owner != NULL)
            continue;
        if (t->k != T_CLASS && t->k != T_RECORD && !(t->managed && t->k == T_ARRAY) && t->attrs == NULL)
            continue;
        if (t->k == T_RECORD && t->helperfor != NULL)
            continue;
        i_rtti_ext_type(p, t, &types, &code, &names);
        vec_push(np, &np->rttixtypes, t);
    }
    if (code.p == NULL)
    {
        buf_free(&types);
        return;
    }
    if (types.p != NULL)
        buf_printf(&all, "type\n%s", types.p);
    buf_add(&all, code.p);
    saved[0] = u->rangecheck;
    saved[1] = u->completebool;
    saved[2] = u->iocheck;
    u->rangecheck = 0;
    u->completebool = 0;
    u->iocheck = 0;
    {
        Lexer lx;
        char *text = ar_strdup(np, all.p);
        lex_open(&lx, np, u, ar_printf(np, "%s (extended run-time type information)", u->path != NULL ? u->path : u->name), text, strlen(text));
        p->lx = &lx;
        i_declarations(p, 0);
        if (p->lx->tok.k != TK_EOF)
            np_error(np, p->lx->tok.pos, "the extended run-time type information's hidden routines: %s unexpected", tok_name(p->lx->tok.k));
    }
    u->rangecheck = saved[0];
    u->completebool = saved[1];
    u->iocheck = saved[2];
    /* each hidden routine where its type's tables want it */
    for (i = 0; i + 1 < names.n; i += 2)
    {
        Sym *s = p_lookup(p, names.p[i + 1], NULL);
        *(Proc **)names.p[i] = s != NULL && s->k == SK_PROC ? s->proc : NULL;
    }
    buf_free(&types);
    buf_free(&code);
    buf_free(&all);
}

void np_rtti_ext(NPascal *np)
{
    int i;
    for (i = 0; i < np->units.n; i++)
        i_rtti_ext_unit(np, np->units.p[i]);
    if (np->program != NULL)
        i_rtti_ext_unit(np, np->program);
}

/*---------------------------------------------------------------------------*/
/* Anonymous methods */

Node *p_anon(P *p)
{
    Pos pos = TOK.pos;
    int isfunc = TOK.k == KW_FUNCTION;
    Proc *pr = ar_alloc(p->np, sizeof(Proc)), *q;
    Sym *s = ar_alloc(p->np, sizeof(Sym));
    Node *n;
    int nloops = p->loops.n, nhandlers = p->nhandlers;
    Scope *block = p->block;
    p_next(p);
    p_routine_params(p, &pr->params, &pr->nparams, &pr->result, isfunc);
    if (isfunc && pr->result == NULL)
    {
        np_error(p->np, pos, "the function needs a result type");
        pr->result = p->np->t_int32;
    }
    pr->isfunc = isfunc;
    pr->parent = p->proc;
    pr->level = p->proc != NULL ? p->proc->level + 1 : 0;
    pr->pos = pos;
    pr->vslot = -1;
    pr->cname = p->proc != NULL ? ar_printf(p->np, "%s__anon%d", p->proc->cname, ++p->np->nanon) : ar_printf(p->np, "%s__np_anon%d", p->u->cname, ++p->np->nanon);
    s->k = SK_PROC;
    s->name = "anonymous method";
    s->key = "anonymous method";
    s->unit = p->u;
    s->proc = pr;
    s->cname = pr->cname;
    s->pos = pos;
    pr->sym = s;
    /* the routines around keep their variables for it: their frames on the heap */
    for (q = p->proc; q != NULL; q = q->parent)
    {
        q->hasframe = 1;
        q->heapframe = 1;
    }
    if (p->proc != NULL)
        vec_push(p->np, &p->proc->nested, pr);
    else
        vec_push(p->np, &p->u->procs, pr);
    /* its own loops and handlers: Break and raise; are about its body */
    p->loops.n = 0;
    p->nhandlers = 0;
    p->anon = 1;
    i_proc_body(p, pr, pos);
    p->anon = 0;
    p->loops.n = nloops;
    p->nhandlers = nhandlers;
    p->block = block;
    n = node_new(p, E_CLOSURE, pos);
    n->sym = s;
    n->ty = p_ref_type(p, pr->params, pr->nparams, pr->result);
    return n;
}
