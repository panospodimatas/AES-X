/*
 * AES-X
 * gxPascal: C from the typed trees
 *
 * Every unit becomes <Unit>.h (its types, variables and routines) and <Unit>.c;
 * the program becomes <Program>.c, and npmain.c starts it all. Strings are
 * borrowed in expressions: what a call or an operation makes new goes into a
 * temporary of the routine (_tN), released when the routine ends. ShortStrings
 * are byte pointers; new ones are made in buffers of the routine (_tN[256]).
 * A routine that has nested routines keeps its locals in a frame (_f), which
 * the nested ones reach through _up.
 */

#include "np.inl"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct _emitter_t E;
struct _emitter_t
{
    NPascal *np;
    Unit *u;
    Proc *proc;     /* the routine being written, NULL in an init part or the program's body */
    Buf *types;     /* where type definitions go: the header, or the .c */
    Buf lits;       /* string literals */
    int nlits;
    Vec temps;      /* Type * of the current routine's temporaries */
    int indent;
    Mode mode;
    int iocheck;
    Vec jumps;      /* Jump *: the loops and try blocks around, for Exit, Break, Continue */
    int ntries;
    int volparams;      /* i_params: the values volatile (a routine with a try: what it gives them inside it) */
    Vec dfinis;     /* Type * of the dynamic arrays whose finalizer this unit has */
    Vec dops;       /* Type * of the dynamic arrays that are elements of others, whose operations this unit has */
    Buf pre;        /* what the routine being written needs before it: closures' Invoke and table */
    Vec thunks;     /* Proc *: those whose closure this unit has */
    Vec cbs;        /* Proc *: those whose np_cb_ (Pure Pascal's routine as a C callback) this unit has */
    Buf cbcode;     /* the np_cb_ routines */
    Buf rttidecl;   /* the run-time type information this unit names (nprtti.c holds it) */
    Vec rttiseen;   /* their numbers */
    Buf rttifix;    /* (TOS) nprtti.c's pointers stored when the program starts: np_rtti_fix's */
};

/* What leaving a block needs: a loop (kind 0), a try's body (1 except, 2 finally), a handler (3) */
typedef struct _jump_t Jump;
struct _jump_t
{
    int kind;
    int loop;
    int no;
    Node *fin;
};

static char *ex(E *e, Node *n);

static void st(E *e, Buf *b, Node *n);

static const char *ctype(E *e, Type *t);

static const char *i_rtti(E *e, Type *t);

static Out *i_out(NPascal *np, const char *name);

/*---------------------------------------------------------------------------*/

static char *i_fmt(E *e, const char *fmt, ...)
{
    char tmp[2048];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < (int)sizeof(tmp))
        return ar_strndup(e->np, tmp, (size_t)n);
    else
    {
        char *p = ar_alloc(e->np, (size_t)n + 1);
        va_start(ap, fmt);
        vsnprintf(p, (size_t)n + 1, fmt, ap);
        va_end(ap);
        return p;
    }
}

/*---------------------------------------------------------------------------*/

static void i_ind(E *e, Buf *b)
{
    int i;
    for (i = 0; i < e->indent; i++)
        buf_add(b, "    ");
}

/*---------------------------------------------------------------------------*/

static void i_line(E *e, Buf *b, Pos pos)
{
    const char *f;
    if (pos.file == NULL || pos.line <= 0)
        return;
    buf_printf(b, "#line %d \"", pos.line);
    for (f = pos.file; *f; f++)
    {
        if (*f == '\\' || *f == '"')
            buf_addn(b, "\\", 1);
        buf_addn(b, f, 1);
    }
    buf_add(b, "\"\n");
    (void)e;
}

/*---------------------------------------------------------------------------*/

static const char *i_cname_of(E *e, const char *name)
{
    static const char *const kw[] = {"auto", "break", "char", "continue", "default", "double", "enum", "extern", "float", "int", "long", "register",
        "return", "short", "signed", "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned", "void", "volatile", "inline", "restrict",
        "main", "errno", "stdin", "stdout", "stderr", "NULL", "EOF", "bool", "true", "false", "asm", "_Bool", "unix", "linux", "a", NULL};
    int i;
    for (i = 0; kw[i] != NULL; i++)
    {
        if (strcmp(kw[i], name) == 0)
            return i_fmt(e, "%s_", name);
    }
    if (name[0] == '_')
        return i_fmt(e, "%s_", name);
    return name;
}

/*---------------------------------------------------------------------------*/
/* Types */

/* A record's fields, an object's (its ancestors' first) */
static Sym **i_vfields(const Type *t, int *n)
{
    if (t->k == T_OBJECT)
    {
        *n = t->allfields.n;
        return (Sym **)t->allfields.p;
    }
    *n = t->nfields;
    return t->fields;
}

static int i_managed(const Type *t)
{
    int i;
    if (t == NULL)
        return 0;
    switch (t->k)
    {
    case T_STR:
    case T_DYN:
    case T_INTF:
        return 1;
    case T_ARRAY:
        return i_managed(t->base);
    case T_RECORD:
    case T_OBJECT:
    {
        int nf;
        Sym **fl = i_vfields(t, &nf);
        if (t->mop[0] != NULL || t->mop[1] != NULL || t->mop[2] != NULL || t->mop[3] != NULL)
            return 1;
        for (i = 0; i < nf; i++)
        {
            if (i_managed(fl[i]->ty))
                return 1;
        }
        return 0;
    }
    default:
        return 0;
    }
}

/* A record, an array or an object (a value) that holds references */
static int i_valmanaged(const Type *t)
{
    return t != NULL && (t->k == T_RECORD || t->k == T_ARRAY || t->k == T_OBJECT) && i_managed(t);
}

/* Does a value of t need a start of its own (a record's Initialize operator, in it somewhere)? */
static int i_hasinit(const Type *t)
{
    int i;
    if (t == NULL)
        return 0;
    if (t->k == T_ARRAY)
        return i_hasinit(t->base);
    if (t->k != T_RECORD && t->k != T_OBJECT)
        return 0;
    if (t->mop[0] != NULL)
        return 1;
    {
        int nf;
        Sym **fl = i_vfields(t, &nf);
        for (i = 0; i < nf; i++)
            if (i_hasinit(fl[i]->ty))
            return 1;
    }
    return 0;
}

/* Does t hold a record with management operators (so its copy goes field by field, as Free Pascal's)? */
static int i_hasmops(const Type *t)
{
    int i;
    if (t == NULL)
        return 0;
    if (t->k == T_ARRAY)
        return i_hasmops(t->base);
    if (t->k != T_RECORD && t->k != T_OBJECT)
        return 0;
    if (t->mop[0] != NULL || t->mop[1] != NULL || t->mop[2] != NULL || t->mop[3] != NULL)
        return 1;
    {
        int nf;
        Sym **fl = i_vfields(t, &nf);
        for (i = 0; i < nf; i++)
            if (i_hasmops(fl[i]->ty))
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_pchar(const Type *t)
{
    return t != NULL && t->k == T_PTR && t->base != NULL && t->base->k == T_CHAR;
}

static int i_pwchar(const Type *t)
{
    return t != NULL && t->k == T_PTR && t->base != NULL && t->base->k == T_WCHAR;
}

/*---------------------------------------------------------------------------*/

/* A declaration of name with type t: "int32_t x", "uint8_t s[256]" */
static char *i_decl(E *e, Type *t, const char *name)
{
    if (t->k == T_SSTR)
        return i_fmt(e, "uint8_t %s[%d]", name, t->sslen + 1);
    return i_fmt(e, "%s %s", ctype(e, t), name);
}

/*---------------------------------------------------------------------------*/

static void i_record_members(E *e, Buf *b, Type *t, int64_t parent, int depth)
{
    int i, j;
    Vec arms = {0};
    for (i = 0; i < t->nfields; i++)
    {
        Sym *f = t->fields[i];
        if (f->typedconst == parent)
        {
            int k;
            for (k = 0; k < depth; k++)
                buf_add(b, "    ");
            if (t->bitpacked && f->bitw > 0)
            {
                int sg, bits = type_bits(f->ty, &sg);
                buf_printf(b, "    %s %s : %d;\n", sg ? "int64_t" : "uint64_t", i_cname_of(e, f->name), bits);
            }
            else
                buf_printf(b, "    %s;\n", i_decl(e, f->ty, i_cname_of(e, f->name)));
        }
        else if (f->typedconst >= 1000)
        {
            /* the arm of this part the field is in, directly or in a variant part of the arm's
               own (TEvent's evKeyDown: (case Integer of 0: (KeyCode: Word); ...)) */
            int64_t c = f->typedconst;
            while (c >= 1000 && c / 1000 - 1 != parent)
                c = c / 1000 - 1;
            if (c >= 1000)
            {
                int dup = 0;
                for (j = 0; j < arms.n; j++)
                    dup |= *(int64_t *)arms.p[j] == c;
                if (!dup)
                {
                    int64_t *arm = ar_alloc(e->np, sizeof(*arm));
                    *arm = c;
                    vec_push(e->np, &arms, arm);
                }
            }
        }
    }
    if (arms.n > 0)
    {
        int k;
        for (k = 0; k < depth; k++)
            buf_add(b, "    ");
        buf_add(b, "    union {\n");
        for (j = 0; j < arms.n; j++)
        {
            int64_t code = *(int64_t *)arms.p[j];
            for (k = 0; k < depth; k++)
                buf_add(b, "    ");
            buf_add(b, "        struct {\n");
            {
                /* an arm with no fields ("0: ()") has a byte, as C has no empty struct; the others
                   only their fields, so the record is C's union of them (a C header's) */
                size_t before = b->len;
                i_record_members(e, b, t, code, depth + 2);
                if (b->len == before)
                {
                    for (k = 0; k < depth; k++)
                        buf_add(b, "    ");
                    buf_printf(b, "            char np_arm%lld_;\n", (long long)code);
                }
            }
            for (k = 0; k < depth; k++)
                buf_add(b, "    ");
            /* a packed record's variant parts packed too */
            buf_add(b, t->bitpacked ? "        } __attribute__((packed, gcc_struct));\n" : t->packed ? "        } __attribute__((packed));\n" : "        };\n");
        }
        for (k = 0; k < depth; k++)
            buf_add(b, "    ");
        buf_add(b, t->bitpacked ? "    } __attribute__((packed, gcc_struct));\n" : t->packed ? "    } __attribute__((packed));\n" : "    };\n");
    }
}

/*---------------------------------------------------------------------------*/

/* d := s for a record holding management operators: its Copy operator, else field by field
 * (strings, interfaces, dynamic arrays referenced, records and arrays by their own copy, the
 * rest as bytes) -- no Finalize or AddRef operators, as Free Pascal's fpc_copy */
static const char *i_elops(E *e, Type *el);
static const char *i_fieldname(E *e, Sym *f);

static void i_copy_one(E *e, Buf *b, Type *ft, const char *d, const char *s)
{
    if (ft->k == T_STR)
        buf_printf(b, "    { GxStr np_t = %s; (void)gx_sref(np_t); gx_sfree(&%s); %s = np_t; }\n", s, d, d);
    else if (ft->k == T_INTF)
        buf_printf(b, "    { NPIntf np_t = %s; np_iaddref(np_t); np_ifree(&%s); %s = np_t; }\n", s, d, d);
    else if (ft->k == T_DYN)
        buf_printf(b, "    np_dassign((void **)&%s, %s, sizeof(*%s), %s);\n", d, s, d, i_elops(e, ft->base));
    else if (i_valmanaged(ft))
        buf_printf(b, "    %s__copy(&%s, &%s);\n", ctype(e, ft), d, s);
    else
        buf_printf(b, "    memcpy(&%s, &%s, sizeof(%s));\n", d, s, d);
}

static void i_copy_fields(E *e, Buf *b, Type *t)
{
    const char *c = t->cname;
    int i, nvf;
    Sym **vf = i_vfields(t, &nvf);
    buf_printf(b, "static NP_UNUSED void %s__copy(%s *d, const %s *s)\n{\n", c, c, c);
    if (t->k == T_RECORD && t->mop[3] != NULL)
        buf_printf(b, "    %s((%s *)s, d);\n", t->mop[3]->cname, c);
    else if (t->k == T_RECORD || t->k == T_OBJECT)
    {
        buf_add(b, "    if (d == s)\n        return;\n");
        for (i = 0; i < nvf; i++)
        {
            const char *fn = i_fieldname(e, vf[i]);
            i_copy_one(e, b, vf[i]->ty, i_fmt(e, "d->%s", fn), i_fmt(e, "s->%s", fn));
        }
    }
    else
    {
        buf_printf(b, "    int64_t i;\n    for (i = 0; i < %lld; i++)\n    {\n", (long long)type_count(t));
        i_copy_one(e, b, t->base, "d->a[i]", "s->a[i]");
        buf_add(b, "    }\n");
    }
    buf_add(b, "}\n\n");
}

/* A bitpacked array's element n (E_INDEX): its array's bytes, its bit's place */
static char *ex(E *e, Node *n);
static char *i_addr(E *e, Node *n);
static const char *i_temp(E *e, Type *t);

/* Pointer(S): a value, not a variable's bytes */
static char *i_init(E *e, Node *n, Type *t);

static int i_strptr(const Node *n)
{
    return n->k == E_CONV && n->ty->k == T_PTR && n->a->ty->k == T_STR;
}

static int i_isbit(const Node *n)
{
    return n != NULL && n->k == E_INDEX && n->a != NULL && n->a->ty != NULL && n->a->ty->k == T_ARRAY && n->a->ty->ebits > 0;
}

static void i_bitplace(E *e, Node *n, const char **base, const char **bit)
{
    Type *at = n->a->ty;
    if (n->a->lvalue || n->a->k == E_VAR || n->a->k == E_FIELD || n->a->k == E_INDEX || n->a->k == E_DEREF || n->a->k == E_WITHREF)
        *base = i_fmt(e, "(void *)%s", i_addr(e, n->a));
    else
    {
        const char *tn = i_temp(e, at);
        *base = i_fmt(e, "(%s = %s, (void *)&%s)", tn, ex(e, n->a), tn);
    }
    *bit = i_fmt(e, "(((int64_t)(%s) - (%lld)) * %d)", ex(e, n->b), (long long)at->lo, at->ebits);
}

static char *i_bitget(E *e, Node *n)
{
    Type *at = n->a->ty;
    const char *base, *bit;
    i_bitplace(e, n, &base, &bit);
    return i_fmt(e, "((%s)%s(%s, %s, %d))", ctype(e, n->ty), at->esigned ? "np_bp_gets" : "np_bp_get", base, bit, at->ebits);
}

/* fini, ref and copy of a managed record or array */
static void i_managed_ops(E *e, Type *t)
{
    Buf *b = e->types;
    const char *c = t->cname;
    int i, nvf;
    Sym **vf = i_vfields(t, &nvf);
    /* what its arrays of arrays need: written before the functions that use it */
    for (i = 0; i < nvf; i++)
    {
        if (vf[i]->ty->k == T_DYN)
            (void)i_elops(e, vf[i]->ty->base);
    }
    if (t->k == T_ARRAY && t->base->k == T_DYN)
        (void)i_elops(e, t->base->base);
    /* its management operators: declared first (Copy's source by its address too) */
    if (t->k == T_RECORD || t->k == T_OBJECT)
    {
        for (i = 0; i < 4; i++)
        {
            if (t->mop[i] != NULL)
                buf_printf(b, i == 3 ? "void %s(%s *, %s *);\n" : "void %s(%s *);\n", t->mop[i]->cname, c, c);
        }
    }
    /* a record's Initialize operator after its fields' start (Free Pascal's order) */
    if (i_hasinit(t))
    {
        buf_printf(b, "static NP_UNUSED void %s__init(%s *p)\n{\n", c, c);
        if (t->k == T_RECORD || t->k == T_OBJECT)
        {
            for (i = 0; i < nvf; i++)
            {
                Sym *f = vf[i];
                if (i_hasinit(f->ty))
                    buf_printf(b, "    %s__init(&p->%s);\n", ctype(e, f->ty), i_fieldname(e, f));
            }
            if (t->mop[0] != NULL)
                buf_printf(b, "    %s(p);\n", t->mop[0]->cname);
        }
        else
            buf_printf(b, "    int64_t i;\n    for (i = 0; i < %lld; i++)\n        %s__init(&p->a[i]);\n", (long long)type_count(t), ctype(e, t->base));
        buf_add(b, "}\n\n");
        buf_printf(b, "static void %s__elinit(void *p) { %s__init((%s *)p); }\n", c, c, c);
    }
    buf_printf(b, "static NP_UNUSED void %s__fini(%s *p)\n{\n", c, c);
    /* a record's Finalize operator before its fields' release */
    if (t->k == T_RECORD && t->mop[1] != NULL)
        buf_printf(b, "    %s(p);\n", t->mop[1]->cname);
    if (t->k == T_RECORD || t->k == T_OBJECT)
    {
        for (i = 0; i < nvf; i++)
        {
            Sym *f = vf[i];
            Type *ft = f->ty;
            const char *fn = i_fieldname(e, f);
            if (ft->k == T_STR)
                buf_printf(b, "    gx_sfree(&p->%s);\n", fn);
            else if (ft->k == T_INTF)
                buf_printf(b, "    np_ifree(&p->%s);\n", fn);
            else if (ft->k == T_DYN)
                buf_printf(b, "    np_dfree((void **)&p->%s, sizeof(*p->%s), %s);\n", fn, fn, i_elops(e, ft->base));
            else if (i_managed(ft))
                buf_printf(b, "    %s__fini(&p->%s);\n", ctype(e, ft), fn);
        }
    }
    else
    {
        Type *el = t->base;
        buf_printf(b, "    int64_t i;\n    for (i = 0; i < %lld; i++)\n", (long long)type_count(t));
        if (el->k == T_STR)
            buf_add(b, "        gx_sfree(&p->a[i]);\n");
        else if (el->k == T_INTF)
            buf_add(b, "        np_ifree(&p->a[i]);\n");
        else if (el->k == T_DYN)
            buf_printf(b, "        np_dfree((void **)&p->a[i], sizeof(*p->a[i]), %s);\n", i_elops(e, el->base));
        else
            buf_printf(b, "        %s__fini(&p->a[i]);\n", ctype(e, el));
    }
    buf_add(b, "}\n\n");
    buf_printf(b, "static NP_UNUSED void %s__ref(%s *p)\n{\n", c, c);
    if (t->k == T_RECORD || t->k == T_OBJECT)
    {
        for (i = 0; i < nvf; i++)
        {
            Sym *f = vf[i];
            Type *ft = f->ty;
            const char *fn = i_fieldname(e, f);
            if (ft->k == T_STR)
                buf_printf(b, "    (void)gx_sref(p->%s);\n", fn);
            else if (ft->k == T_INTF)
                buf_printf(b, "    np_iaddref(p->%s);\n", fn);
            else if (ft->k == T_DYN)
                buf_printf(b, "    (void)np_dref(p->%s);\n", fn);
            else if (i_managed(ft))
                buf_printf(b, "    %s__ref(&p->%s);\n", ctype(e, ft), fn);
        }
    }
    else
    {
        Type *el = t->base;
        buf_printf(b, "    int64_t i;\n    for (i = 0; i < %lld; i++)\n", (long long)type_count(t));
        if (el->k == T_STR)
            buf_add(b, "        (void)gx_sref(p->a[i]);\n");
        else if (el->k == T_INTF)
            buf_add(b, "        np_iaddref(p->a[i]);\n");
        else if (el->k == T_DYN)
            buf_add(b, "        (void)np_dref(p->a[i]);\n");
        else
            buf_printf(b, "        %s__ref(&p->a[i]);\n", ctype(e, el));
    }
    /* a record's AddRef operator after its fields' references */
    if (t->k == T_RECORD && t->mop[2] != NULL)
        buf_printf(b, "    %s(p);\n", t->mop[2]->cname);
    buf_add(b, "}\n\n");
    if (!i_hasmops(t))
        buf_printf(b, "static NP_UNUSED void %s__copy(%s *d, const %s *s)\n{\n    %s t = *s;\n    %s__ref(&t);\n    %s__fini(d);\n    *d = t;\n}\n\n", c, c, c, c, c, c);
    else
        i_copy_fields(e, b, t);
    /* for dynamic arrays of them */
    buf_printf(b, "static void %s__elfini(void *p) { %s__fini((%s *)p); }\n", c, c, c);
    buf_printf(b, "static void %s__elref(void *p) { %s__ref((%s *)p); }\n", c, c, c);
    buf_printf(b, "static NP_UNUSED const NPElOps %s__elops = {%s__elfini, %s__elref, %s};\n\n", c, c, c,
               i_hasinit(t) ? i_fmt(e, "%s__elinit", c) : "NULL");
}

/*---------------------------------------------------------------------------*/

/* The element operations of a dynamic array of t (NULL when t holds nothing managed) */
static const char *i_elops(E *e, Type *el)
{
    if (el->k == T_STR)
        return "&np_ops_s";
    if (el->k == T_INTF)
        return "&np_ops_i";
    if (el->k == T_DYN)
    {
        /* an array of arrays: each element released and referenced as an array */
        const char *q1, *q2;
        int i, id = el->id;
        for (i = 0; i < e->dops.n; i++)
        {
            if (e->dops.p[i] == el)
                return i_fmt(e, "&np_dops_%d", id);
        }
        vec_push(e->np, &e->dops, el);
        q1 = ctype(e, el);
        q2 = i_elops(e, el->base);
        buf_printf(e->types, "#ifndef NP_DO_%d\n#define NP_DO_%d\n", id, id);
        buf_printf(e->types, "static NP_UNUSED void np_dfin_%d(void *p) { np_dfree((void **)p, sizeof(**(__typeof__(%s) *)p), %s); }\n", id, q1, q2);
        buf_printf(e->types, "static NP_UNUSED void np_dadd_%d(void *p) { (void)np_dref(*(void **)p); }\n", id);
        buf_printf(e->types, "static NP_UNUSED const NPElOps np_dops_%d = {np_dfin_%d, np_dadd_%d, NULL};\n#endif\n", id, id, id);
        return i_fmt(e, "&np_dops_%d", id);
    }
    if (i_managed(el))
        return i_fmt(e, "&%s__elops", ctype(e, el));
    return "NULL";
}

/*---------------------------------------------------------------------------*/

/* A field's C name (an ancestor's private field of the same name has another) */
static const char *i_fieldname(E *e, Sym *f)
{
    return f->cname != NULL ? f->cname : i_cname_of(e, f->name);
}

/*---------------------------------------------------------------------------*/

static const char *i_classname(E *e, Type *t)
{
    /* a nested class's: its outer type's name in it */
    if (t->cname == NULL && t->tsym != NULL && t->tsym->cname != NULL && t->tsym->ty == t)
        t->cname = t->tsym->cname;
    if (t->cname == NULL)
    {
        if (t->tsym != NULL && t->unit != NULL && t->tsym->owner == NULL)
            t->cname = i_fmt(e, "%s__%s", t->unit->cname, t->tsym->name);
        else
            t->cname = i_fmt(e, "np_T%d", t->id);
    }
    return t->cname;
}

/*---------------------------------------------------------------------------*/

/* The class table's name: TFoo__class, an object's TObj__vmt */
static const char *i_tablename(E *e, Type *t)
{
    return i_fmt(e, "%s__%s", i_classname(e, t), t->k == T_OBJECT ? "vmt" : "class");
}

/*---------------------------------------------------------------------------*/

/* A class's or object's struct, defined once (its table declared beside it) */
static void i_proto(E *e, Buf *b, Proc *pr);

/* An instance's (a generic's) definition: in every unit that uses it, once (its guard) */
static void i_guard_open(E *e, Buf *b, Type *t, const char *what)
{
    if (t->isinst)
        buf_printf(b, "#ifndef NP_G%s_%s\n#define NP_G%s_%s\n", what, t->cname, what, t->cname);
}

static void i_guard_close(Buf *b, Type *t)
{
    if (t->isinst)
        buf_add(b, "#endif\n");
}

/*---------------------------------------------------------------------------*/

/* An instance's methods: their prototypes, for the units that call them (the program defines them) */
static void i_inst_protos(E *e, Type *t)
{
    Buf b = {0};
    Sym *s, *o;
    if (!t->isinst || t->members == NULL)
        return;
    for (s = t->members->first; s != NULL; s = s->next)
    {
        for (o = s; o != NULL; o = o->overload)
        {
            if (o->k == SK_PROC && o->proc != NULL && o->proc->ofclass == t && o->proc->defined && !o->proc->isabstract)
                i_proto(e, &b, o->proc);
        }
    }
    if (b.p != NULL)
    {
        i_guard_open(e, e->types, t, "P");
        buf_add(e->types, b.p);
        i_guard_close(e->types, t);
    }
    buf_free(&b);
}

/*---------------------------------------------------------------------------*/

static const char *i_classdef(E *e, Type *t)
{
    const char *c = i_classname(e, t);
    Buf def = {0};
    int i;
    if (t->emitted)
        return c;
    t->emitted = 1;
    i_guard_open(e, e->types, t, "T");
    buf_printf(e->types, "typedef struct %s_s %s;\n", c, c);
    i_guard_close(e->types, t);
    if (t->parent != NULL)
        (void)i_classdef(e, t->parent);
    for (i = 0; i < t->allfields.n; i++)
        (void)ctype(e, ((Sym *)t->allfields.p[i])->ty);
    buf_printf(&def, "struct %s_s\n{\n", c);
    if (t->k == T_CLASS)
        buf_add(&def, "    const NPClass *_class;\n");
    for (i = 0; i < t->allfields.n; i++)
    {
        Sym *f = t->allfields.p[i];
        if (t->k == T_OBJECT && t->hasvmt && i == t->vmtafter)
            buf_add(&def, "    const NPClass *_vmt;\n");
        buf_printf(&def, "    %s;\n", i_decl(e, f->ty, i_fieldname(e, f)));
    }
    if (t->k == T_OBJECT && t->hasvmt && t->vmtafter >= t->allfields.n)
        buf_add(&def, "    const NPClass *_vmt;\n");
    if (t->k == T_OBJECT && !t->hasvmt && t->allfields.n == 0)
        buf_add(&def, "    char np_empty_;\n");
    buf_add(&def, "};\n");
    buf_printf(&def, "extern const NPClass %s;\n\n", i_tablename(e, t));
    i_guard_open(e, e->types, t, "D");
    buf_add(e->types, def.p);
    if (t->k == T_OBJECT && i_managed(t))
        i_managed_ops(e, t);
    i_guard_close(e->types, t);
    buf_free(&def);
    i_inst_protos(e, t);
    return c;
}

/*---------------------------------------------------------------------------*/

static char *i_params(E *e, Proc *pr, int named);

static const char *i_rettype(E *e, Proc *pr);

static void i_intfinfo(E *e, Type *t);

/* A method pointer type's function: its code takes the object first */
static const char *i_methodptr_fn(E *e, Type *t)
{
    Buf ps = {0};
    const char *rt;
    int i;
    if (t->cname == NULL)
        t->cname = i_fmt(e, "np_M%d", t->id);
    if (t->emitted)
        return i_fmt(e, "%s_fn", t->cname);
    t->emitted = 1;
    rt = t->result == NULL || t->result->k == T_SSTR ? "void" : ctype(e, t->result);
    buf_add(&ps, "void *");
    if (t->result != NULL && t->result->k == T_SSTR)
        buf_add(&ps, ", uint8_t *");
    for (i = 0; i < t->nparams; i++)
    {
        Param *pa = &t->params[i];
        Type *pt = pa->ty;
        buf_add(&ps, ", ");
        if (pt->k == T_OPEN)
            buf_printf(&ps, "%s, intptr_t", ctype(e, pt));
        else if (pt->k == T_UNTYPED)
            buf_add(&ps, "void *");
        else if (pt->k == T_SSTR)
            buf_add(&ps, pa->mode == PM_VAR || pa->mode == PM_OUT ? "uint8_t *" : "const uint8_t *");
        else if (pa->mode == PM_VAR || pa->mode == PM_OUT)
            buf_printf(&ps, "%s *", ctype(e, pt));
        else
            buf_add(&ps, ctype(e, pt));
    }
    buf_printf(e->types, "typedef %s (*%s_fn)(%s);\n", rt, t->cname, ps.p);
    buf_free(&ps);
    return i_fmt(e, "%s_fn", t->cname);
}

/*---------------------------------------------------------------------------*/

static const char *ctype(E *e, Type *t)
{
    if (t == NULL)
        return "void";
    switch (t->k)
    {
    case T_VOID:
        return "void";
    case T_INT:
    case T_BOOL:
    case T_CHAR:
    case T_WCHAR:
    case T_ENUM:
    case T_REAL:
        return t->cname != NULL ? t->cname : "int32_t";
    case T_STR:
        return "GxStr";
    case T_SSTR:
        return "uint8_t *";
    case T_NIL:
        return "void *";
    case T_PTR:
        if (t->base == NULL)
            return "void *";
        if (t->base->k == T_SSTR)
            return "uint8_t *";
        if (t->base->k == T_RECORD)
        {
            (void)ctype(e, t->base);
            return i_fmt(e, "struct %s_s *", t->base->cname);
        }
        /* p = ^p2; p2 = ^p has no C type: pointers in a circle are void * there */
        {
            const Type *b = t->base;
            int i;
            for (i = 0; i < 64 && b != NULL && b->k == T_PTR; i++, b = b->base)
            {
                if (b == t)
                    return "void *";
            }
        }
        return i_fmt(e, "%s *", ctype(e, t->base));
    case T_DYN:
    case T_OPEN:
        if (t->base->k == T_SSTR)
            return i_fmt(e, "uint8_t (*)[%d]", t->base->sslen + 1);
        if (t->base->k == T_DYN && t->base->base->k == T_SSTR)
            return i_fmt(e, "__typeof__(%s) *", ctype(e, t->base));
        return i_fmt(e, "%s *", ctype(e, t->base));
    case T_SET:
        return "NPSet";
    case T_TEXT:
        return "NPText";
    case T_FILE:
        return "NPFile";
    case T_UNTYPED:
        return "void";
    case T_CLASSREF:
        return "const NPClass *";
    case T_INTF:
        i_intfinfo(e, t);
        return "NPIntf";
    case T_CLASS:
        (void)i_classdef(e, t);
        return i_fmt(e, "struct %s_s *", t->cname);
    case T_OBJECT:
        return i_classdef(e, t);
    case T_PROC:
        if (t->ofobject)
        {
            (void)i_methodptr_fn(e, t);
            return "NPMethod";
        }
        break;
    case T_RECORD:
    case T_ARRAY:
        break;
    }
    if (t->cname != NULL && t->emitted)
        return t->cname;
    if (t->cname == NULL && t->tsym != NULL && t->tsym->cname != NULL && t->tsym->ty == t && (t->k == T_CLASS || t->k == T_OBJECT || t->k == T_INTF))
        t->cname = t->tsym->cname;
    if (t->cname == NULL)
    {
        if (t->tsym != NULL && t->unit != NULL && t->tsym->owner == NULL)
            t->cname = i_fmt(e, "%s__%s", t->unit->cname, t->tsym->name);
        else
            t->cname = i_fmt(e, "np_T%d", t->id);
    }
    if (t->emitted)
        return t->cname;
    t->emitted = 1;
    {
        /* define it: what it needs first */
        Buf def = {0};
        int i;
        if (t->k == T_RECORD)
        {
            i_guard_open(e, e->types, t, "T");
            buf_printf(e->types, "typedef struct %s_s %s;\n", t->cname, t->cname);
            i_guard_close(e->types, t);
            for (i = 0; i < t->nfields; i++)
                (void)ctype(e, t->fields[i]->ty);
            /* {$PACKRECORDS n}: C's own word for it */
            if (t->packrec > 0 && !t->packed)
                buf_printf(&def, "#pragma pack(push, %d)\n", t->packrec);
            buf_printf(&def, "struct %s_s\n{\n", t->cname);
            i_record_members(e, &def, t, 0, 0);
            if (t->nfields == 0)
                buf_add(&def, "    char np_empty_;\n");
            buf_add(&def, t->bitpacked ? "} __attribute__((packed, gcc_struct));\n\n" : t->packed ? "} __attribute__((packed));\n\n" : "};\n\n");
            if (t->packrec > 0 && !t->packed)
                buf_add(&def, "#pragma pack(pop)\n");
        }
        else if (t->k == T_ARRAY && t->ebits > 0)
        {
            (void)ctype(e, t->base);
            buf_printf(&def, "typedef struct %s_s\n{\n    uint8_t a[%d];\n} %s;\n\n", t->cname, t->size > 0 ? t->size : 1, t->cname);
        }
        else if (t->k == T_ARRAY)
        {
            const char *el = ctype(e, t->base);
            if (t->base->k == T_SSTR)
                buf_printf(&def, "typedef struct %s_s\n{\n    uint8_t a[%lld][%d];\n} %s;\n\n", t->cname, (long long)type_count(t), t->base->sslen + 1, t->cname);
            else
                buf_printf(&def, "typedef struct %s_s\n{\n    %s a[%lld];\n} %s;\n\n", t->cname, el, (long long)type_count(t), t->cname);
        }
        else
        {
            /* a procedural type: a pointer to a function */
            Buf ps = {0};
            const char *rt = t->result == NULL ? "void" : t->result->k == T_SSTR ? "void" : ctype(e, t->result);
            if (t->result != NULL && t->result->k == T_SSTR)
                buf_add(&ps, "uint8_t *");
            for (i = 0; i < t->nparams; i++)
            {
                Param *pa = &t->params[i];
                Type *pt = pa->ty;
                if (ps.len)
                    buf_add(&ps, ", ");
                if (pt->k == T_OPEN)
                    buf_printf(&ps, "%s, intptr_t", ctype(e, pt));
                else if (pt->k == T_UNTYPED)
                    buf_add(&ps, "void *");
                else if (pt->k == T_SSTR)
                    buf_add(&ps, pa->mode == PM_VAR || pa->mode == PM_OUT ? "uint8_t *" : "const uint8_t *");
                else if (pa->mode == PM_VAR || pa->mode == PM_OUT)
                    buf_printf(&ps, "%s *", ctype(e, pt));
                else
                    buf_add(&ps, ctype(e, pt));
            }
            buf_printf(&def, "typedef %s (*%s)(%s);\n\n", rt, t->cname, ps.len ? ps.p : "void");
            buf_free(&ps);
        }
        i_guard_open(e, e->types, t, "D");
        buf_add(e->types, def.p);
        buf_free(&def);
        if (i_valmanaged(t))
            i_managed_ops(e, t);
        i_guard_close(e->types, t);
        if (t->k == T_RECORD)
            i_inst_protos(e, t);
    }
    return t->cname;
}

/*---------------------------------------------------------------------------*/
/* Temporaries */

static const char *i_temp(E *e, Type *t)
{
    vec_push(e->np, &e->temps, t);
    return i_fmt(e, "_t%d", e->temps.n);
}

/*---------------------------------------------------------------------------*/

static void i_temp_decls(E *e, Buf *b, int vol)
{
    const char *v = vol ? "volatile " : "";
    int i;
    for (i = 0; i < e->temps.n; i++)
    {
        Type *t = e->temps.p[i];
        if (t->k == T_SSTR)
            buf_printf(b, "    uint8_t %s_t%d[256];\n", v, i + 1);
        else if (t->k == T_INTF || (t->k == T_PROC && t->ofobject))
            buf_printf(b, "    %s %s_t%d = {0};\n", ctype(e, t), v, i + 1);
        else if (t->k == T_RECORD || t->k == T_ARRAY)
            buf_printf(b, "    %s %s_t%d;\n    memset((void *)&_t%d, 0, sizeof(_t%d));\n", ctype(e, t), v, i + 1, i + 1, i + 1);
        else
            buf_printf(b, "    %s %s_t%d = 0;\n", ctype(e, t), v, i + 1);
    }
}

/*---------------------------------------------------------------------------*/

static void i_temp_finis(E *e, Buf *b)
{
    int i;
    for (i = 0; i < e->temps.n; i++)
    {
        Type *t = e->temps.p[i];
        if (t->k == T_STR)
            buf_printf(b, "    gx_sfree(&_t%d);\n", i + 1);
        else if (t->k == T_INTF)
            buf_printf(b, "    np_ifree(&_t%d);\n", i + 1);
        else if (t->k == T_DYN)
            buf_printf(b, "    np_dfree((void **)&_t%d, sizeof(*_t%d), %s);\n", i + 1, i + 1, i_elops(e, t->base));
        else if (i_valmanaged(t))
            buf_printf(b, "    %s__fini(&_t%d);\n", ctype(e, t), i + 1);
    }
}

/*---------------------------------------------------------------------------*/

/* Does the expression give a reference of its own (a call, a join), to be released? */
static int i_owned(const Node *n)
{
    Type *t = n->ty;
    if (t == NULL || !(t->k == T_STR || t->k == T_DYN || t->k == T_INTF || (i_valmanaged(t))))
        return 0;
    switch (n->k)
    {
    case E_CALL:
    case E_CLOSURE:
        return 1;
    case E_BINOP:
        return t->k == T_STR;
    case E_CONV:
        if (n->op == 70)
            return 1; /* a string in another code page: a new one */
        /* (string(P^) of an untyped P^ is the string there, not a new one: TValue.AsType<string>'s -- A11) */
        return t->k == T_STR && n->a->ty != NULL && n->a->ty->k != T_STR && n->a->ty->k != T_UNTYPED &&
               !(n->op == 1 && (n->a->ty->k == T_STR ||
                                /* (string(P), P a Pointer: the string at P, still P's) */
                                (n->a->ty->k == T_PTR && !i_pchar(n->a->ty) && !i_pwchar(n->a->ty))));
    case E_BUILTIN:
        return t->k == T_STR || (t->k == T_DYN && (n->op == B_COPY || n->op == B_CONCAT));
    default:
        return 0;
    }
}

/*---------------------------------------------------------------------------*/

/* A class constructor or destructor called */
static void i_class_start(E *e, Buf *b, const Proc *pr)
{
    if (type_isclasslike(pr->ofclass))
        buf_printf(b, "    %s(&%s);\n", pr->cname, i_tablename(e, pr->ofclass));
    else
        buf_printf(b, "    %s();\n", pr->cname);
}

/*---------------------------------------------------------------------------*/

/* An owned value, held by a temporary: borrowed from here on */
static char *i_hold(E *e, Type *t, const char *v)
{
    const char *tn = i_temp(e, t);
    if (t->k == T_STR)
        return i_fmt(e, "np_tmp(&%s, %s)", tn, v);
    if (t->k == T_INTF)
        return i_fmt(e, "np_itmp(&%s, %s)", tn, v);
    if (t->k == T_DYN)
        return i_fmt(e, "(np_dfree((void **)&%s, sizeof(*%s), %s), %s = %s, %s)", tn, tn, i_elops(e, t->base), tn, v, tn);
    return i_fmt(e, "(%s__fini(&%s), %s = %s, %s)", ctype(e, t), tn, tn, v, tn);
}

/*---------------------------------------------------------------------------*/
/* Constants */

/* UTF-8 as C's UTF-16 literal: each unit by its number, in a piece of its own */
static char *i_wstring(E *e, const char *s, int len)
{
    Buf b = {0};
    char *r;
    int i = 0;
    buf_add(&b, "((uint16_t *)u\"\"");
    while (i < len)
    {
        uint32_t c = np_u8next(s, len, &i);
        if (c >= 32 && c < 127 && c != '"' && c != '\\' && c != '?')
            buf_printf(&b, " u\"%c\"", (int)c);
        else if (c >= 0x10000)
            buf_printf(&b, " u\"\\x%x\" u\"\\x%x\"", 0xD800 | ((c - 0x10000) >> 10), 0xDC00 | ((c - 0x10000) & 0x3FF));
        else
            buf_printf(&b, " u\"\\x%x\"", c);
    }
    buf_add(&b, ")");
    r = ar_strdup(e->np, b.p);
    buf_free(&b);
    return r;
}

static void i_cbytes(Buf *b, const char *s, int len)
{
    int i;
    buf_add(b, "\"");
    for (i = 0; i < len; i++)
    {
        unsigned char c = (unsigned char)s[i];
        if (c == '"' || c == '\\')
            buf_printf(b, "\\%c", c);
        else if (c >= 32 && c < 127 && c != '?')
            buf_addn(b, (const char *)&c, 1);
        else
            buf_printf(b, "\\%03o", c);
    }
    buf_add(b, "\"");
}

/*---------------------------------------------------------------------------*/

static char *i_cstring(E *e, const char *s, int len)
{
    Buf b = {0};
    char *r;
    i_cbytes(&b, s, len);
    r = ar_strdup(e->np, b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

static char *i_strlit(E *e, const char *s, int len);

/* An AnsiString literal of a code page (its bytes already in it; 0 the system's, UTF-8) */
static char *i_strlitcp(E *e, const char *s, int len, int cp)
{
    int i, nch = 0;
    if (cp == 65001 || cp == 65535)
        cp = 0;
    if (cp == 0 || len == 0)
        return i_strlit(e, s, len);
    for (i = 0; i < len; i++)
    {
        if (((unsigned char)s[i] & 0xC0) != 0x80)
            nch++;
    }
    e->nlits++;
    buf_printf(&e->lits, "NP_LIT(np_L%d, ", e->nlits);
    i_cbytes(&e->lits, s, len);
    buf_printf(&e->lits, ", %d, %d, %d);\n", len, nch, cp);
    return i_fmt(e, "(&np_L%d.h)", e->nlits);
}

/* An AnsiString literal: a static gxstr_t */
static char *i_strlit(E *e, const char *s, int len)
{
    int i, nch = 0;
    if (len == 0)
        return "((GxStr)NULL)";
    for (i = 0; i < len; i++)
    {
        if (((unsigned char)s[i] & 0xC0) != 0x80)
            nch++;
    }
    e->nlits++;
    buf_printf(&e->lits, "NP_LIT(np_L%d, ", e->nlits);
    i_cbytes(&e->lits, s, len);
    buf_printf(&e->lits, ", %d, %d, 0);\n", len, nch);
    return i_fmt(e, "(&np_L%d.h)", e->nlits);
}

/*---------------------------------------------------------------------------*/

static char *i_intlit(E *e, int64_t v, const Type *t)
{
    if (t != NULL && t->size == 8 && t->isunsigned)
        return i_fmt(e, "UINT64_C(%llu)", (unsigned long long)v);
    if (v == INT64_MIN)
        return "INT64_MIN";
    if (v > INT32_MAX || v < INT32_MIN)
        return i_fmt(e, "INT64_C(%lld)", (long long)v);
    if (v < 0)
        return i_fmt(e, "(%lld)", (long long)v);
    return i_fmt(e, "%lld", (long long)v);
}

/*---------------------------------------------------------------------------*/

static char *i_reallit(E *e, double v)
{
    char tmp[64];
    if (v != v)
        return "NAN";
    if (v > 1.7976931348623157e308)
        return "INFINITY";
    if (v < -1.7976931348623157e308)
        return "(-INFINITY)";
    snprintf(tmp, sizeof(tmp), "%.17g", v);
    if (strchr(tmp, '.') == NULL && strchr(tmp, 'e') == NULL && strchr(tmp, 'n') == NULL)
        strcat(tmp, ".0");
    if (v < 0)
        return i_fmt(e, "(%s)", tmp);
    return ar_strdup(e->np, tmp);
}

/*---------------------------------------------------------------------------*/

static char *i_setlit(E *e, const uint8_t *set)
{
    Buf b = {0};
    char *r;
    int i;
    buf_add(&b, "((NPSet){{");
    for (i = 0; i < 32; i++)
        buf_printf(&b, "%s%u", i ? "," : "", set[i]);
    buf_add(&b, "}})");
    r = ar_strdup(e->np, b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

static char *i_const(E *e, Node *n)
{
    Type *t = n->ty;
    switch (n->v.k)
    {
    case V_INT:
        if (t != NULL && (t->k == T_STR))
        {
            char c = (char)n->v.i;
            return i_strlit(e, &c, 1);
        }
        if (t != NULL && t->k == T_SSTR)
        {
            const char *tn = i_temp(e, t);
            return i_fmt(e, "(np_ss_char(%s, 255, %lld), %s)", tn, (long long)n->v.i, tn);
        }
        if (t != NULL && t->k == T_REAL)
            return i_reallit(e, (double)n->v.i);
        /* Pointer(1): an address made of a number (ObjectGEM's SIG_IGN) */
        if (t != NULL && (t->k == T_PTR || t->k == T_PROC))
            return i_fmt(e, "((%s)(intptr_t)%lld)", ctype(e, t), (long long)n->v.i);
        return i_intlit(e, n->v.i, t);
    case V_REAL:
        return i_reallit(e, n->v.r);
    case V_STR:
        if (t != NULL && t->k == T_SSTR)
        {
            const char *tn = i_temp(e, e->np->t_sstr);
            return i_fmt(e, "(np_ss_lit(%s, 255, %s, %d), %s)", tn, i_cstring(e, n->v.s, n->v.slen), n->v.slen, tn);
        }
        if (t != NULL && i_pwchar(t))
            return i_wstring(e, n->v.s, n->v.slen);
        if (t != NULL && i_pchar(t))
            return i_fmt(e, "((uint8_t *)%s)", i_cstring(e, n->v.s, n->v.slen));
        return i_strlitcp(e, n->v.s, n->v.slen, t != NULL && t->k == T_STR ? t->cp : 0);
    case V_SET:
        return i_setlit(e, n->v.set);
    case V_NIL:
        return "NULL";
    case V_CLASS:
        (void)i_classdef(e, n->v.cls);
        return i_fmt(e, "(&%s)", i_tablename(e, n->v.cls));
    default:
        return "0";
    }
}

/*---------------------------------------------------------------------------*/
/* Variables */

/* The frame that holds owner's locals, as seen from the current routine */
static char *i_frame(E *e, Proc *owner)
{
    Proc *q;
    char *path;
    if (e->proc == owner)
        return "(&_f)";
    path = "_up";
    for (q = e->proc != NULL ? e->proc->parent : NULL; q != NULL && q != owner; q = q->parent)
        path = i_fmt(e, "%s->_up", path);
    return path;
}

/*---------------------------------------------------------------------------*/

static int i_byref(const Sym *s);

int type_same(Type *a, Type *b); /* expr.c's */

/* A variable's place: without the * of var parameters */
static char *i_varplace(E *e, Sym *s)
{
    Proc *owner = s->owner;
    if (s->absolute && s->absvar != NULL)
    {
        /* over a var parameter (CurDir: DirStr absolute Rec): the bytes the parameter points at */
        const char *at = i_byref(s->absvar) ? i_fmt(e, "((void *)%s)", i_varplace(e, s->absvar)) : i_fmt(e, "&%s", i_varplace(e, s->absvar));
        if (s->ty->k == T_SSTR)
            return i_fmt(e, "((uint8_t *)%s)", at);
        return i_fmt(e, "(*(%s *)%s)", ctype(e, s->ty), at);
    }
    if (s->isextern && s->extof != NULL && !type_same(s->ty, s->extof->ty))
    {
        /* another unit's public variable under a type of its own (Free Pascal's gem unit's Gem_pb, an
           AES_block over aes's global array): its bytes seen as this type */
        return i_fmt(e, "(*(%s *)&%s)", ctype(e, s->ty), s->extof->cname);
    }
    if (s->absolute && s->absvar == NULL)
    {
        /* an Atari system variable (absolute $4BA): nprt's page of them */
        if (s->ty->k == T_SSTR)
            return i_fmt(e, "((uint8_t *)np_lowmem(%lld))", (long long)s->absaddr);
        return i_fmt(e, "(*(%s *)np_lowmem(%lld))", ctype(e, s->ty), (long long)s->absaddr);
    }
    if (owner == NULL || s->typedconst || (s->init != NULL && s->k == SK_VAR))
        return (char *)(s->cname != NULL ? s->cname : s->name);
    if (owner == e->proc)
        return owner->hasframe ? i_fmt(e, "_f.%s", s->cname) : (char *)s->cname;
    return i_fmt(e, "%s->%s", i_frame(e, owner), s->cname);
}

/*---------------------------------------------------------------------------*/

static int i_byref(const Sym *s)
{
    if (s->k != SK_PARAM)
        return 0;
    if (s->ty->k == T_SSTR || s->ty->k == T_OPEN)
        return 0;
    return s->pmode == PM_VAR || s->pmode == PM_OUT || s->ty->k == T_UNTYPED;
}

/*---------------------------------------------------------------------------*/

static char *i_var(E *e, Sym *s)
{
    char *p = i_varplace(e, s);
    if (s->ty->k == T_UNTYPED)
        return p;
    if (i_byref(s))
        return i_fmt(e, "(*%s)", p);
    return p;
}

/*---------------------------------------------------------------------------*/
/* Expressions */

/* A ShortString value's pointer; with the most it holds */
static int i_ssmax(const Type *t)
{
    return t != NULL && t->k == T_SSTR ? t->sslen : 255;
}

/*---------------------------------------------------------------------------*/

/* An expression as a borrowed value (owned ones go into temporaries) */
static char *exb(E *e, Node *n)
{
    char *v = ex(e, n);
    if (i_owned(n))
        return i_hold(e, n->ty, v);
    return v;
}

/*---------------------------------------------------------------------------*/

/* An lvalue's address */
static char *i_addr(E *e, Node *n)
{
    if (n->ty != NULL && n->ty->k == T_SSTR)
        return ex(e, n);
    if (n->k == E_VAR && n->sym->ty->k == T_UNTYPED)
        return ex(e, n);
    if ((n->k == E_CONV && n->op == 1 && n->ty->k == T_STR && n->a->ty->k == T_PTR) || (n->k == E_CONV && n->op == 1 && i_strptr(n) && n->a->lvalue))
        np_error(e->np, n->pos, "a string seen as a pointer, or a pointer as a string, can be read and assigned to, but not changed in place: use a string variable");
    if (n->k == E_CONV && n->op == 1 && n->ty->k == T_PTR && n->a->ty->k == T_INTF)
        np_error(e->np, n->pos, "an interface seen as a pointer can be read and assigned to, but not changed in place");
    if (n->k == E_STRCHAR && n->a->ty->k == T_STR)
    {
        const char *q1 = ex(e, n->a), *q2 = ex(e, n->b);
        return i_fmt(e, "np_saddr(&%s, %s)", q1, q2);
    }
    /* an untyped pointer's P^: its address is P (C cannot dereference a void *) */
    if (n->k == E_DEREF && n->ty != NULL && n->ty->k == T_UNTYPED)
        return i_fmt(e, "((void *)%s)", ex(e, n->a));
    return i_fmt(e, "(&%s)", ex(e, n));
}

/* Whether C can take n's address: a variable, an element, a field (a const parameter's too) */
static int i_addressable(const Node *n)
{
    return n->lvalue || n->k == E_VAR || n->k == E_FIELD || n->k == E_INDEX || n->k == E_DEREF || n->k == E_STRCHAR || n->k == E_WITHREF;
}

/*---------------------------------------------------------------------------*/

/* An open array argument: "pointer, high" */
/* An element of array of const: a TVarRec saying what it holds */
static char *i_varrec(E *e, Node *a)
{
    Type *t = a->ty;
    switch (t->k)
    {
    case T_INT:
        if (t->size == 8 || (t->size == 4 && t->isunsigned))
            return i_fmt(e, "np_vr_i64((int64_t)(%s))", ex(e, a));
        return i_fmt(e, "np_vr_int((int32_t)(%s))", ex(e, a));
    case T_ENUM:
        return i_fmt(e, "np_vr_int((int32_t)(%s))", ex(e, a));
    case T_BOOL:
        return i_fmt(e, "np_vr_bool((uint8_t)(%s))", ex(e, a));
    case T_CHAR:
        return i_fmt(e, "np_vr_char((uint8_t)(%s))", ex(e, a));
    case T_WCHAR:
        return i_fmt(e, "np_vr_wchar((uint16_t)(%s))", ex(e, a));
    case T_REAL:
        return i_fmt(e, "np_vr_ext((double)(%s))", ex(e, a));
    case T_STR:
        return i_fmt(e, "np_vr_str(%s)", exb(e, a));
    case T_SSTR:
        return i_fmt(e, "np_vr_ss(%s)", ex(e, a));
    case T_CLASS:
        return i_fmt(e, "np_vr_obj((void *)(%s))", exb(e, a));
    case T_CLASSREF:
        return i_fmt(e, "np_vr_cls(%s)", ex(e, a));
    case T_INTF:
        return i_fmt(e, "np_vr_intf((%s).obj)", exb(e, a));
    case T_RECORD:
        /* a Variant (vtVariant): where it is */
        if (i_addressable(a))
            return i_fmt(e, "np_vr_var((void *)&%s)", ex(e, a));
        {
            const char *tn = i_temp(e, t);
            const char *v = ex(e, a);
            if (!i_owned(a))
                return i_fmt(e, "np_vr_var((%s = %s, (void *)&%s))", tn, v, tn);
            return i_fmt(e, "np_vr_var((%s__fini(&%s), %s = %s, (void *)&%s))", ctype(e, t), tn, tn, v, tn);
        }
    default:
        if (i_pchar(t))
            return i_fmt(e, "np_vr_pchar(%s)", ex(e, a));
        if (i_pwchar(t))
            return i_fmt(e, "np_vr_pchar(np_s2pchar(%s))", i_hold(e, e->np->t_str, i_fmt(e, "np_pwchar2s(%s)", ex(e, a))));
        return i_fmt(e, "np_vr_ptr((void *)(%s))", ex(e, a));
    }
}

/*---------------------------------------------------------------------------*/

static char *i_openarg(E *e, Node *a)
{
    Type *t = a->ty;
    if (a->k == E_ARRCONS)
    {
        /* [a, b, c]: a compound literal, which lives as long as the block */
        Type *bt = t->base;
        Buf b = {0};
        char *r;
        int i, isvr = bt == e->np->t_varrec;
        if (a->nargs == 0)
            return "NULL, -1";
        buf_printf(&b, "(%s[]){", ctype(e, bt));
        for (i = 0; i < a->nargs; i++)
            buf_printf(&b, "%s%s", i ? ", " : "", isvr ? i_varrec(e, a->args[i]) : exb(e, a->args[i]));
        buf_printf(&b, "}, %d", a->nargs - 1);
        r = ar_strdup(e->np, b.p);
        buf_free(&b);
        return r;
    }
    if (t->k == T_ARRAY)
        return i_fmt(e, "%s.a, %lld", ex(e, a), (long long)(type_count(t) - 1));
    if (t->k == T_DYN)
    {
        char *v = exb(e, a);
        return i_fmt(e, "%s, np_dlen(%s) - 1", v, v);
    }
    if (t->k == T_OPEN && a->k == E_VAR)
        return i_fmt(e, "%s, %s__high", i_varplace(e, a->sym), i_varplace(e, a->sym));
    return i_fmt(e, "%s, 0", ex(e, a));
}

/*---------------------------------------------------------------------------*/

/* sizeof of an array's element */
static const char *i_elsize(E *e, Type *el)
{
    return el->k == T_SSTR ? i_fmt(e, "%d", el->sslen + 1) : i_fmt(e, "sizeof(%s)", ctype(e, el));
}

static char *i_args(E *e, Param *params, int nparams, Node **args, int nargs, const char *first)
{
    Buf b = {0};
    char *r;
    int i;
    if (first != NULL)
        buf_add(&b, first);
    for (i = 0; i < nparams && i < nargs; i++)
    {
        Param *pa = &params[i];
        Node *a = args[i];
        char *v;
        if (b.len)
            buf_add(&b, ", ");
        if (a == NULL)
        {
            buf_add(&b, "0");
            continue;
        }
        if (pa->ty->k == T_OPEN)
            v = i_openarg(e, a);
        else if (pa->ty->k == T_UNTYPED)
        {
            if (a->k == E_VAR && a->sym->ty->k == T_UNTYPED)
                v = ex(e, a); /* an untyped parameter passed on: its pointer */
            else if (a->k == E_STRCHAR && a->a->ty->k == T_STR)
            {
                /* S[I] of an AnsiString: its bytes there (S of its own first, when they may change) */
                if (pa->mode == PM_VAR || pa->mode == PM_OUT)
                {
                    const char *q1 = ex(e, a->a), *q2 = ex(e, a->b);
                    v = i_fmt(e, "(void *)np_saddr(&%s, %s)", q1, q2);
                }
                else
                {
                    const char *q1 = exb(e, a->a), *q2 = ex(e, a->b);
                    v = i_fmt(e, "(void *)(np_s2pchar(%s) + (%s) - 1)", q1, q2);
                }
            }
            else if (a->lvalue)
                v = i_fmt(e, "(void *)%s", i_addr(e, a));
            else
            {
                Type *t = a->ty;
                const char *tn = i_temp(e, t);
                v = i_fmt(e, "(void *)(%s = %s, &%s)", tn, exb(e, a), tn);
            }
        }
        else if (pa->mode == PM_VAR || pa->mode == PM_OUT)
            v = i_fmt(e, pa->ty->k == T_PTR && !type_same(pa->ty, a->ty) ? "(void *)%s" : "%s", i_addr(e, a));
        else if (pa->byref && a->lvalue && type_same(pa->ty, a->ty))
            v = i_addr(e, a);
        else if (pa->byref)
        {
            /* an external routine's constref: a value's, in a temporary */
            const char *tn = i_temp(e, pa->ty);
            v = i_fmt(e, "(%s = %s, &%s)", tn, ex(e, a), tn);
        }
        else if (pa->ty->k == T_PROC && pa->ty->ofobject && a->ty->k == T_NIL)
            v = "((NPMethod){0})";
        else if (pa->ty->k == T_INTF && a->ty->k == T_NIL && pa->mode != PM_VAR && pa->mode != PM_OUT)
            v = "((NPIntf){0})";
        else if (pa->ty->k == T_PROC && pa->ty->ofobject)
            v = ex(e, a);
        else if (pa->ty->k == T_PROC && a->k == E_PROCREF)
        {
            const char *q1 = ctype(e, pa->ty), *q2 = ex(e, a);
            v = i_fmt(e, "(%s)%s", q1, q2);
        }
        else
            v = exb(e, a);
        buf_add(&b, v);
    }
    r = ar_strdup(e->np, b.p != NULL ? b.p : "");
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* "first, rest" without a lone comma */
static char *i_join(E *e, const char *first, const char *rest)
{
    if (rest == NULL || rest[0] == '\0')
        return (char *)first;
    return i_fmt(e, "%s, %s", first, rest);
}

/*---------------------------------------------------------------------------*/

/* A method's call: Self (or the class) first; through the table when virtual */
static char *i_method_callc(E *e, Node *n)
{
    Proc *pr = n->sym->proc;
    Type *cls = pr->ofclass;
    Node *obj = n->a;
    int isrec = cls->k == T_RECORD;
    int isobj = cls->k == T_OBJECT || isrec;
    const char *cn = isrec ? (cls->helperfor != NULL ? "void" : ctype(e, cls)) : i_classname(e, cls);
    const char *selft = isobj ? i_fmt(e, "%s *", cn) : ctype(e, cls);
    const char *fnt = i_fmt(e, "%s (*)(%s)", i_rettype(e, pr), i_params(e, pr, 0));
    const char *res = NULL;
    const char *args, *call;
    int virt = pr->vslot >= 0 && !n->nodispatch;
    const char *table = isobj ? "_vmt" : "_class";
    if (pr->result != NULL && pr->result->k == T_SSTR)
        res = i_temp(e, e->np->t_sstr);
    args = i_args(e, pr->params, pr->nparams, n->args, n->nargs, NULL);
    if (res != NULL)
        args = i_join(e, res, args);
    if (cls->helperfor != NULL && !pr->isclassmethod && (cls->helperfor->k == T_CLASS || cls->helperfor->k == T_INTF))
    {
        /* a class helper's method: the object itself */
        call = i_fmt(e, "%s(%s)", pr->cname, i_join(e, i_fmt(e, "(%s)(%s)", ctype(e, cls->helperfor), exb(e, obj)), args));
    }
    else if (isrec && pr->isclassmethod)
    {
        /* a record's class method or operator: no Self */
        call = i_fmt(e, "%s(%s)", pr->cname, args);
    }
    else if (isrec && pr->isrecctor && n->isctorcall)
    {
        /* TRec.Create(...): the function that makes one */
        call = i_fmt(e, "%s_new(%s)", pr->cname, args);
    }
    else if (isrec)
    {
        /* Self: the record's address; one that is no variable (a function's result) in a temporary first */
        const char *self;
        if (obj->lvalue || obj->k == E_VAR || obj->k == E_FIELD || obj->k == E_INDEX || obj->k == E_DEREF || obj->k == E_WITHREF)
            self = i_addr(e, obj);
        else if (i_owned(obj))
        {
            /* (a managed one the temporary owns: its last one released first, as i_hold does) */
            const char *t = i_temp(e, obj->ty);
            const char *q2 = ex(e, obj);
            /* a helper's Self of a string (S.Trim.ToUpper), an interface or a dynamic array: their own release */
            if (obj->ty->k == T_STR)
                self = i_fmt(e, "(gx_sfree(&%s), %s = %s, &%s)", t, t, q2, t);
            else if (obj->ty->k == T_INTF)
                self = i_fmt(e, "(np_ifree(&%s), %s = %s, &%s)", t, t, q2, t);
            else if (obj->ty->k == T_DYN)
                self = i_fmt(e, "(np_dfree((void **)&%s, sizeof(*%s), %s), %s = %s, &%s)", t, t, i_elops(e, obj->ty->base), t, q2, t);
            else
                self = i_fmt(e, "(%s__fini(&%s), %s = %s, &%s)", ctype(e, obj->ty), t, t, q2, t);
        }
        else
        {
            const char *t = i_temp(e, obj->ty);
            self = i_fmt(e, "(%s = %s, &%s)", t, ex(e, obj), t);
        }
        call = i_fmt(e, "%s(%s)", pr->cname, i_join(e, self, args));
    }
    else if (cls->k == T_INTF)
    {
        /* through the interface: its table's slot, its object first */
        call = i_fmt(e, "({ NPIntf np_i = %s; ((%s)np_i.t[%d])(%s); })", exb(e, obj), fnt, pr->vslot, i_join(e, "np_i.obj", args));
    }
    else if (pr->isclassmethod)
    {
        const char *c = ex(e, obj);
        if (virt)
            call = i_fmt(e, "({ const NPClass *np_c = %s; ((%s)np_c->vm[%d])(%s); })", c, fnt, pr->vslot, i_join(e, "np_c", args));
        else
            call = i_fmt(e, "%s(%s)", pr->cname, i_join(e, c, args));
    }
    else if (pr->isctor && isobj)
    {
        /* Turbo Pascal: the constructor sets the object's table (its static type's), unless inherited */
        Type *st = obj->ty;
        const char *vmt = !n->nodispatch && st->k == T_OBJECT && st->hasvmt ? i_fmt(e, "(&%s)", i_tablename(e, st)) : "NULL";
        call = i_fmt(e, "%s(%s)", pr->cname, i_join(e, i_fmt(e, "(%s)%s, %s", selft, i_addr(e, obj), vmt), args));
    }
    else if (pr->isctor && n->isctorcall)
    {
        const char *c = ex(e, obj);
        if (pr->vslot >= 0 && !(obj->k == E_CONST && obj->v.k == V_CLASS))
            call = i_fmt(e, "({ const NPClass *np_c = %s; ((%s)np_c->vm[%d])(%s); })", c, fnt, pr->vslot, i_join(e, "np_c, NULL", args));
        else
            call = i_fmt(e, "%s(%s)", pr->cname, i_join(e, i_fmt(e, "%s, NULL", c), args));
        return i_fmt(e, "((%s)%s)", ctype(e, n->ty), call);
    }
    else if (pr->isctor && virt)
        /* a virtual constructor called for the object itself, from another of its constructors: the descendant's */
        call = i_fmt(e, "({ %s np_o = (%s)(%s); ((%s)np_o->_class->vm[%d])(%s); })", selft, selft, exb(e, obj), fnt, pr->vslot, i_join(e, "NULL, np_o", args));
    else if (pr->isctor)
        call = i_fmt(e, "%s(%s)", pr->cname, i_join(e, i_fmt(e, "NULL, (%s)(%s)", selft, exb(e, obj)), args));
    else
    {
        const char *self = isobj ? i_fmt(e, "(%s)%s", selft, i_addr(e, obj)) : i_fmt(e, "(%s)(%s)", selft, exb(e, obj));
        if (pr->isdtor && !isobj)
            args = i_join(e, n->nodispatch ? "0" : "1", args);
        if (virt)
            call = i_fmt(e, "({ %s np_o = %s; ((%s)np_o->%s->vm[%d])(%s); })", selft, self, fnt, table, pr->vslot, i_join(e, "np_o", args));
        else
            call = i_fmt(e, "%s(%s)", pr->cname, i_join(e, self, args));
    }
    if (res != NULL)
        return i_fmt(e, "(%s, %s)", call, res);
    return (char *)call;
}

/*---------------------------------------------------------------------------*/

static char *i_call(E *e, Node *n)
{
    if (n->sym != NULL && n->sym->proc != NULL && n->sym->proc->isinst && (n->sym->proc->ofclass == NULL || n->sym->proc->ofgen != NULL))
    {
        /* a generic routine's instance: the program defines it, this unit says what it is (once) */
        Proc *pr = n->sym->proc;
        int i, known = 0;
        for (i = 0; i < e->thunks.n; i++)
            known |= e->thunks.p[i] == pr;
        if (!known)
        {
            Buf b = {0};
            vec_push(e->np, &e->thunks, pr);
            i_proto(e, &b, pr);
            buf_printf(e->types, "#ifndef NP_GR_%s\n#define NP_GR_%s\n%s#endif\n", pr->cname, pr->cname, b.p);
            buf_free(&b);
        }
    }
    if (n->sym != NULL && n->sym->proc != NULL && n->sym->proc->ofclass != NULL)
        return i_method_callc(e, n);
    if (n->a != NULL && n->a->ty->k == T_PROC && n->a->ty->ofobject)
    {
        /* through a method pointer: its code, its object first */
        Type *t = n->a->ty;
        const char *fn = i_methodptr_fn(e, t);
        const char *args = i_args(e, t->params, t->nparams, n->args, n->nargs, NULL);
        if (t->result != NULL && t->result->k == T_SSTR)
        {
            const char *tn = i_temp(e, e->np->t_sstr);
            return i_fmt(e, "({ NPMethod np_m = %s; ((%s)np_m.code)(%s); %s; })", ex(e, n->a), fn, i_join(e, i_fmt(e, "np_m.data, %s", tn), args), tn);
        }
        return i_fmt(e, "({ NPMethod np_m = %s; ((%s)np_m.code)(%s); })", ex(e, n->a), fn, i_join(e, "np_m.data", args));
    }
    if (n->a != NULL)
    {
        /* through a procedural variable */
        Type *t = n->a->ty;
        if (t->result != NULL && t->result->k == T_SSTR)
        {
            const char *tn = i_temp(e, e->np->t_sstr);
            return i_fmt(e, "((%s)(%s), %s)", ex(e, n->a), i_args(e, t->params, t->nparams, n->args, n->nargs, tn), tn);
        }
        return i_fmt(e, "(%s)(%s)", ex(e, n->a), i_args(e, t->params, t->nparams, n->args, n->nargs, NULL));
    }
    if (n->sym == NULL || n->sym->proc == NULL)
        return "0";
    {
        Proc *pr = n->sym->proc;
        const char *first = NULL;
        if (pr->level > 0)
            first = i_frame(e, pr->parent);
        if (pr->result != NULL && pr->result->k == T_SSTR)
        {
            const char *tn = i_temp(e, e->np->t_sstr);
            const char *f = first != NULL ? i_fmt(e, "%s, %s", first, tn) : tn;
            return i_fmt(e, "(%s(%s), %s)", pr->cname, i_args(e, pr->params, pr->nparams, n->args, n->nargs, f), tn);
        }
        return i_fmt(e, "%s(%s)", pr->cname, i_args(e, pr->params, pr->nparams, n->args, n->nargs, first));
    }
}

/* The bytes of the variable A (its address AT) seen as the type CT.  A packed record's field may be at an odd
   address, which *(T *)&field does not say to the C compiler (a 68000 stops there): a packed struct's member does */
static char *i_seen(E *e, const Node *a, const char *ct, const char *at)
{
    for (;; a = a->a)
    {
        if (a->k == E_FIELD && a->a != NULL && a->a->ty != NULL && a->a->ty->packed)
            return i_fmt(e, "(((struct __attribute__((packed)) { %s np_v; } *)%s)->np_v)", ct, at);
        if (a->a == NULL || !(a->k == E_FIELD || a->k == E_CONV || (a->k == E_INDEX && a->a->ty != NULL && a->a->ty->k == T_ARRAY)))
            return i_fmt(e, "(*(%s *)%s)", ct, at);
    }
}

/*---------------------------------------------------------------------------*/

static char *i_conv(E *e, Node *n)
{
    if (n->op == 70)
        return i_fmt(e, "np_sincp(%s, %d)", exb(e, n->a), n->ty->cp); /* AnsiString(CP): the bytes in its code page */
    Type *to = n->ty, *from = n->a->ty;
    Node *a = n->a;
    if (n->op == 3)
    {
        /* {$R+}: the value checked against the type's range */
        {
            const char *q1 = ctype(e, to), *q2 = ex(e, a);
            return i_fmt(e, "((%s)np_rc((int64_t)(%s), %s, %s))", q1, q2, i_intlit(e, to->lo, NULL), i_intlit(e, to->hi, NULL));
        }
    }
    if (from->k == T_UNTYPED)
    {
        /* an untyped var parameter seen as a type, or an untyped pointer's P^ (LongInt(Buffer^)):
           the bytes it points at */
        const char *at = a->k == E_DEREF ? ex(e, a->a) : ex(e, a);
        if (to->k == T_SSTR)
            return i_fmt(e, "((uint8_t *)%s)", at);
        return i_fmt(e, "(*(%s *)%s)", ctype(e, to), at);
    }
    if (n->op == 1 && n->lvalue && a->lvalue && !i_strptr(a) && (to->k == T_PTR || to->k == T_CLASS) && (from->k == T_PTR || from->k == T_CLASS || from->k == T_INT) && to->size == from->size)
    {
        /* PChar(P) as a variable (Inc(PChar(P), 2), a var argument): the same bytes seen as the type */
        {
            const char *q1 = ctype(e, to), *q2 = i_addr(e, a);
            return i_seen(e, a, q1, q2);
        }
    }
    if (n->op == 1 && n->lvalue && a->lvalue && to->k == T_PTR && from->k == T_DYN)
    {
        /* Pointer(D) of a dynamic array, and PChar(Pointer(D)), which takes its address */
        const char *q1 = ctype(e, to), *q2 = i_addr(e, a);
        return i_seen(e, a, q1, q2);
    }
    if (n->op == 1 && n->lvalue && a->lvalue && ((to->k == T_PTR && from->k == T_PROC && !from->ofobject) || (to->k == T_PROC && !to->ofobject && from->k == T_PTR)))
    {
        /* Pointer(F) := GetProcAddress(...): the procedure variable's own bytes, not what it calls */
        const char *q1 = ctype(e, to), *q2 = i_addr(e, a);
        return i_seen(e, a, q1, q2);
    }
    if (n->op == 1 && n->lvalue && a->lvalue && to->k == T_INT && (from->k == T_PTR || from->k == T_CLASS || from->k == T_INT || from->k == T_ENUM || from->k == T_BOOL || from->k == T_CHAR))
    {
        /* LongInt(P), Word(X) as a variable (Inc(LongInt(P)), a var argument, an assignment's left):
           the variable's bytes seen as the type */
        {
            const char *q1 = ctype(e, to), *q2 = i_addr(e, a);
            return i_seen(e, a, q1, q2);
        }
    }
    if (n->op == 2 && to->k == T_INTF)
        return i_fmt(e, "np_getintf_x((void *)%s, &%s__info)", from->k == T_INTF ? i_fmt(e, "(%s).obj", exb(e, a)) : i_fmt(e, "(%s)", exb(e, a)), i_classname(e, to));
    if (n->op == 2)
    {
        const char *q1 = ctype(e, to), *q2 = exb(e, a), *q3 = ex(e, n->b);
        return i_fmt(e, "((%s)np_as((void *)(%s), %s))", q1, q2, q3);
    }
    if (to->k == T_INTF && (from->k == T_PTR || from->k == T_NIL))
        return i_fmt(e, "np_ptr2i(%s)", ex(e, a));
    if (from->k == T_INTF && (to->k == T_PTR || to->k == T_INT))
        return i_fmt(e, "((%s)%snp_i2ptr(%s))", ctype(e, to), to->k == T_INT ? "(intptr_t)" : "", exb(e, a));
    if (to->k == T_INTF)
    {
        /* an object as an interface: its class's table for it; an interface as its ancestor: the same */
        if (from->k == T_INTF)
            return ex(e, a);
        return i_fmt(e, "np_getintf((void *)(%s), &%s__info)", exb(e, a), i_classname(e, to));
    }
    if (type_ordinal(to) && (from->k == T_CLASS || from->k == T_CLASSREF))
    {
        const char *q1 = ctype(e, to), *q2 = exb(e, a);
        return i_fmt(e, "((%s)(intptr_t)(%s))", q1, q2);
    }
    switch (to->k)
    {
    case T_CLASS:
        if (type_ordinal(from))
        {
            const char *q1 = ctype(e, to), *q2 = ex(e, a);
            return i_fmt(e, "((%s)(intptr_t)(%s))", q1, q2);
        }
        {
            const char *q1 = ctype(e, to), *q2 = exb(e, a);
            return i_fmt(e, "((%s)(%s))", q1, q2);
        }
    case T_CLASSREF:
        if (type_ordinal(from))
            return i_fmt(e, "((const NPClass *)(intptr_t)(%s))", ex(e, a));
        return i_fmt(e, "((const NPClass *)(%s))", ex(e, a));
    case T_OBJECT:
        /* a descendant's value as its ancestor's: the first part of its bytes */
        if (a->lvalue)
        {
            const char *q1 = ctype(e, to), *q2 = i_addr(e, a);
            return i_seen(e, a, q1, q2);
        }
        {
            const char *q1 = ctype(e, from), *q2 = ex(e, a), *q3 = ctype(e, to);
            return i_fmt(e, "({ %s np_v = %s; *(%s *)&np_v; })", q1, q2, q3);
        }
    case T_PTR:
        if (from->k == T_ARRAY)
        {
            const char *q1 = ctype(e, to), *q2 = ex(e, a);
            return i_fmt(e, "((%s)(%s).a)", q1, q2);
        }
        if (from->k == T_OPEN)
        {
            const char *q1 = ctype(e, to), *q2 = ex(e, a);
            return i_fmt(e, "((%s)(%s))", q1, q2);
        }
        if (a->k == E_PROCREF && a->a == NULL && a->field != 2)
        {
            const char *q1 = ctype(e, to), *q2 = ex(e, a);
            return i_fmt(e, "((%s)(void *)(%s))", q1, q2);
        }
        if (from->k == T_PTR || from->k == T_CLASS || from->k == T_CLASSREF)
        {
            if (i_pchar(to) && from->k == T_PTR && from->base != NULL && from->base->k != T_CHAR)
                break;
            if (from->k == T_PTR || n->op != 1)
            {
                const char *q1 = ctype(e, to), *q2 = ex(e, a);
                return i_fmt(e, "((%s)(%s))", q1, q2);
            }
        }
        break;
    case T_REAL:
        return i_fmt(e, "((%s)(%s))", to->cname, ex(e, a));
    case T_STR:
        if (from->k == T_WCHAR)
            return i_fmt(e, "np_wchar2s((uint16_t)(%s))", ex(e, a));
        if (i_pwchar(from))
            return i_fmt(e, "np_pwchar2s(%s)", ex(e, a));
        if (from->k == T_ARRAY && from->base->k == T_WCHAR)
            return i_fmt(e, "np_wcarr2s(%s.a, %lld)", ex(e, a), (long long)type_count(from));
        if (from->k == T_CHAR)
            return i_fmt(e, "np_char2s((uint8_t)(%s))", ex(e, a));
        if (from->k == T_SSTR)
            return i_fmt(e, "np_ss2s(%s)", ex(e, a));
        if (i_pchar(from))
            return i_fmt(e, "np_pchar2s(%s)", ex(e, a));
        if (from->k == T_PTR)
            return i_fmt(e, "np_ptr2s(%s)", ex(e, a)); /* Pointer(S) back to S */
        if (from->k == T_ARRAY)
            return i_fmt(e, "np_carr2s(%s.a, %lld)", ex(e, a), (long long)type_count(from));
        return ex(e, a);
    case T_SSTR:
    {
        const char *tn;
        if (from->k == T_SSTR)
            return ex(e, a);
        tn = i_temp(e, e->np->t_sstr);
        if (from->k == T_WCHAR || i_pwchar(from) || (from->k == T_ARRAY && from->base->k == T_WCHAR))
        {
            const char *v = from->k == T_WCHAR ? i_fmt(e, "np_wchar2s((uint16_t)(%s))", ex(e, a)) : from->k == T_PTR ? i_fmt(e, "np_pwchar2s(%s)", ex(e, a))
                                               : i_fmt(e, "np_wcarr2s(%s.a, %lld)", ex(e, a), (long long)type_count(from));
            return i_fmt(e, "(np_s2ss(%s, 255, %s), %s)", tn, i_hold(e, e->np->t_str, v), tn);
        }
        if (from->k == T_CHAR)
            return i_fmt(e, "(np_ss_char(%s, 255, (uint8_t)(%s)), %s)", tn, ex(e, a), tn);
        if (from->k == T_STR)
            return i_fmt(e, "(np_s2ss(%s, 255, %s), %s)", tn, exb(e, a), tn);
        if (i_pchar(from))
            return i_fmt(e, "(np_s2ss(%s, 255, %s), %s)", tn, i_hold(e, e->np->t_str, i_fmt(e, "np_pchar2s(%s)", ex(e, a))), tn);
        if (from->k == T_ARRAY)
            return i_fmt(e, "(np_s2ss(%s, 255, %s), %s)", tn, i_hold(e, e->np->t_str, i_fmt(e, "np_carr2s(%s.a, %lld)", ex(e, a), (long long)type_count(from))), tn);
        return ex(e, a);
    }
    case T_ARRAY:
        /* a string into a zero-based array of Char (Free Pascal): its characters, then #0s */
        if (to->base != NULL && to->base->k == T_CHAR && from->k != T_ARRAY)
        {
            const char *fn = from->k == T_SSTR ? "np_chars_ss" : from->k == T_STR ? "np_chars_pc" : (from->k == T_CHAR || from->k == T_WCHAR) ? "np_chars_ch" : "np_chars_pc";
            const char *arg = from->k == T_STR ? i_fmt(e, "np_s2pchar(%s)", exb(e, a)) : (from->k == T_CHAR || from->k == T_WCHAR) ? i_fmt(e, "(uint8_t)(%s)", ex(e, a)) : i_fmt(e, "(const uint8_t *)(%s)", ex(e, a));
            return i_fmt(e, "({ %s np_v; %s(np_v.a, %lld, %s); np_v; })", ctype(e, to), fn, (long long)type_count(to), arg);
        }
        if (to->base != NULL && to->base->k == T_WCHAR && from->k == T_STR)
            return i_fmt(e, "({ %s np_v; np_wchars(np_v.a, %lld, %s); np_v; })", ctype(e, to), (long long)type_count(to), exb(e, a));
        /* an array of the same shape (another type's): the same bytes */
        if (from->k == T_ARRAY)
        {
            if (a->lvalue)
            {
                const char *q1 = ctype(e, to), *q2 = i_addr(e, a);
                return i_seen(e, a, q1, q2);
            }
            {
                const char *q1 = ctype(e, from), *q2 = ex(e, a), *q3 = ctype(e, to);
                return i_fmt(e, "({ %s np_s = %s; *(%s *)&np_s; })", q1, q2, q3);
            }
        }
        break;
    default:
        break;
    }
    if (n->op != 1)
        return ex(e, a);
    /* explicit casts */
    if (i_pwchar(to) && from->k == T_STR)
        return i_fmt(e, "np_wptr(%s)", i_hold(e, e->np->t_str, i_fmt(e, "np_s2w(%s)", exb(e, a))));
    if (i_pchar(to) && (from->k == T_STR))
        return i_fmt(e, "np_s2pchar(%s)", exb(e, a));
    if (to->k == T_PTR && from->k == T_STR)
        return i_fmt(e, "((%s)np_s2ptr(%s))", ctype(e, to), exb(e, a)); /* its characters, nil for '' */
    if (i_pchar(to) && from->k == T_SSTR)
        return i_fmt(e, "((uint8_t *)(%s) + 1)", ex(e, a));
    if ((type_ordinal(to) || to->k == T_PTR || to->k == T_PROC || to->k == T_DYN) &&
        (type_ordinal(from) || from->k == T_PTR || from->k == T_NIL || from->k == T_PROC || from->k == T_DYN || a->k == E_PROCREF))
    {
        if ((to->k == T_PTR || to->k == T_PROC || to->k == T_DYN) && type_ordinal(from))
        {
            const char *q1 = ctype(e, to), *q2 = ex(e, a);
            return i_fmt(e, "((%s)(intptr_t)(%s))", q1, q2);
        }
        if (type_ordinal(to) && (from->k == T_PTR || from->k == T_PROC || from->k == T_DYN || from->k == T_NIL))
        {
            const char *q1 = ctype(e, to), *q2 = ex(e, a);
            return i_fmt(e, "((%s)(intptr_t)(%s))", q1, q2);
        }
        {
            const char *q1 = ctype(e, to), *q2 = ex(e, a);
            return i_fmt(e, "((%s)(%s))", q1, q2);
        }
    }
    /* the same bytes seen as another type */
    if (a->lvalue)
    {
        const char *q1 = ctype(e, to), *q2 = i_addr(e, a);
        return i_seen(e, a, q1, q2);
    }
    {
        const char *q1 = ctype(e, to), *q2 = ex(e, a);
        return i_fmt(e, "((%s)(%s))", q1, q2);
    }
}

/*---------------------------------------------------------------------------*/

static const char *i_cop(int op)
{
    switch (op)
    {
    case TK_PLUS:
        return "+";
    case TK_MINUS:
        return "-";
    case TK_STAR:
        return "*";
    case TK_SLASH:
        return "/";
    case KW_DIV:
        return "/";
    case KW_MOD:
        return "%";
    case TK_EQ:
        return "==";
    case TK_NE:
        return "!=";
    case TK_LT:
        return "<";
    case TK_GT:
        return ">";
    case TK_LE:
        return "<=";
    case TK_GE:
        return ">=";
    case KW_AND:
        return "&";
    case KW_OR:
        return "|";
    case KW_XOR:
        return "^";
    default:
        return "?";
    }
}

/*---------------------------------------------------------------------------*/

static const char *i_ucname(const Type *t)
{
    switch (t->size)
    {
    case 1:
        return "uint8_t";
    case 2:
        return "uint16_t";
    case 4:
        return "uint32_t";
    default:
        return "uint64_t";
    }
}

/*---------------------------------------------------------------------------*/

static char *i_binop(E *e, Node *n)
{
    int op = n->op;
    Type *ot = n->opty != NULL ? n->opty : n->a->ty;
    int cmp = op == TK_EQ || op == TK_NE || op == TK_LT || op == TK_GT || op == TK_LE || op == TK_GE;
    char *a, *b;
    if (op == KW_IN)
    {
        const char *q1 = ex(e, n->a), *q2 = ex(e, n->b);
        return i_fmt(e, "np_set_in((int64_t)(%s), %s)", q1, q2);
    }
    if (op == KW_IS)
    {
        const char *q1 = exb(e, n->a), *q2 = ex(e, n->b);
        return i_fmt(e, "np_is((void *)(%s), %s)", q1, q2);
    }
    if (ot->k == T_INTF)
    {
        int anil = n->a->ty->k == T_NIL, bnil = n->b->ty->k == T_NIL;
        const char *c = op == TK_NE ? "!=" : "==";
        if (anil || bnil)
            return i_fmt(e, "((%s).obj %s NULL)", exb(e, anil ? n->b : n->a), c);
        {
            const char *q1 = exb(e, n->a), *q2 = exb(e, n->b);
            return i_fmt(e, "((%s).obj %s (%s).obj)", q1, c, q2);
        }
    }
    if (ot->k == T_PROC && ot->ofobject)
    {
        /* method pointers: the same code for the same object; nil has no code */
        int anil = n->a->ty->k == T_NIL, bnil = n->b->ty->k == T_NIL;
        const char *neg = op == TK_NE ? "!" : "";
        if (anil || bnil)
            return i_fmt(e, "(%s((%s).code == NULL))", neg, ex(e, anil ? n->b : n->a));
        {
            const char *q1 = ex(e, n->a), *q2 = ex(e, n->b);
            return i_fmt(e, "(%snp_meq(%s, %s))", neg, q1, q2);
        }
    }
    if (ot->k == T_SET)
    {
        a = ex(e, n->a);
        b = ex(e, n->b);
        switch (op)
        {
        case TK_PLUS:
            return i_fmt(e, "np_set_union(%s, %s)", a, b);
        case TK_MINUS:
            return i_fmt(e, "np_set_diff(%s, %s)", a, b);
        case TK_STAR:
            return i_fmt(e, "np_set_inter(%s, %s)", a, b);
        case TK_EQ:
            return i_fmt(e, "np_set_eq(%s, %s)", a, b);
        case TK_NE:
            return i_fmt(e, "(!np_set_eq(%s, %s))", a, b);
        case TK_LE:
            return i_fmt(e, "np_set_le(%s, %s)", a, b);
        case TK_GE:
            return i_fmt(e, "np_set_le(%s, %s)", b, a);
        default:
            return "0";
        }
    }
    if (ot->k == T_STR)
    {
        a = exb(e, n->a);
        b = exb(e, n->b);
        if (op == TK_PLUS)
            return i_fmt(e, "gx_cat(%s, %s)", a, b);
        return i_fmt(e, "(np_scmp(%s, %s) %s 0)", a, b, i_cop(op));
    }
    if (ot->k == T_ARRAY)
    {
        /* packed arrays of Char of one length: their bytes in order */
        a = ex(e, n->a);
        b = ex(e, n->b);
        return i_fmt(e, "(({ __typeof__(%s) np_a = %s; __typeof__(%s) np_b = %s; memcmp(&np_a, &np_b, sizeof(np_a)); }) %s 0)", a, a, b, b, i_cop(op));
    }
    if (ot->k == T_SSTR)
    {
        a = ex(e, n->a);
        b = ex(e, n->b);
        if (op == TK_PLUS)
        {
            const char *tn = i_temp(e, e->np->t_sstr);
            return i_fmt(e, "(np_ss_cat(%s, 255, %s, %s), %s)", tn, a, b, tn);
        }
        return i_fmt(e, "(np_ss_cmp(%s, %s) %s 0)", a, b, i_cop(op));
    }
    a = ex(e, n->a);
    b = ex(e, n->b);
    if (ot->k == T_REAL)
    {
        if (cmp)
            return i_fmt(e, "((double)(%s) %s (double)(%s))", a, i_cop(op), b);
        /* x / 0: EZeroDivide (0 / 0: EInvalidOp), as Delphi's and Free Pascal's */
        if (op == TK_SLASH)
            return i_fmt(e, "((%s)np_fdiv((double)(%s), (double)(%s)))", ot->cname, a, b);
        return i_fmt(e, "((%s)((%s)(%s) %s (%s)(%s)))", ot->cname, ot->cname, a, i_cop(op), ot->cname, b);
    }
    if (ot->k == T_PTR || ot->k == T_NIL || ot->k == T_PROC || ot->k == T_DYN)
    {
        if (cmp)
            return i_fmt(e, "((void *)(%s) %s (void *)(%s))", a, i_cop(op), b);
        if (op == TK_PLUS)
            return i_fmt(e, "((%s) + (%s))", a, b);
        if (op == TK_MINUS && n->b->ty->k == T_INT)
            return i_fmt(e, "((%s) - (%s))", a, b);
        if (op == TK_MINUS)
            return i_fmt(e, "((intptr_t)((%s) - (%s)))", a, b);
    }
    if (n->ty->k == T_BOOL && !cmp)
    {
        /* {$B+}: both sides, the left first */
        if ((op == KW_AND || op == KW_OR) && n->down)
            return i_fmt(e, "({ int np_bl = (%s) != 0; (np_bl %s ((%s) != 0)); })", a, op == KW_AND ? "&" : "|", b);
        if (op == KW_AND)
            return i_fmt(e, "(%s && %s)", a, b);
        if (op == KW_OR)
            return i_fmt(e, "(%s || %s)", a, b);
        if (op == KW_XOR)
            return i_fmt(e, "((%s != 0) != (%s != 0))", a, b);
    }
    if (ot->k != T_INT)
    {
        /* Char, enumerations, Boolean compared by value */
        return i_fmt(e, "((int64_t)(%s) %s (int64_t)(%s))", a, i_cop(op), b);
    }
    {
        const char *c = ot->cname;
        if (op == KW_SHL)
            return i_fmt(e, "((%s)((%s)(%s) << ((%s) & %d)))", c, i_ucname(ot), a, b, ot->size * 8 - 1);
        if (op == KW_SHR)
            return i_fmt(e, "((%s)((%s)(%s) >> ((%s) & %d)))", c, i_ucname(ot), a, b, ot->size * 8 - 1);
        if (op == KW_DIV || op == KW_MOD)
            return i_fmt(e, "((%s)((%s)(%s) %s np_nz%s((%s)(%s))))", c, c, a, i_cop(op), ot->size == 8 ? "64" : "32", c, b);
        if (cmp)
            return i_fmt(e, "((%s)(%s) %s (%s)(%s))", c, a, i_cop(op), c, b);
        return i_fmt(e, "((%s)((%s)(%s) %s (%s)(%s)))", c, c, a, i_cop(op), c, b);
    }
}

/*---------------------------------------------------------------------------*/

static char *i_setcons(E *e, Node *n)
{
    char *s = "np_set0()";
    int i;
    for (i = 0; i < n->nargs; i++)
    {
        Node *a = n->args[i];
        if (a->k == E_RANGE)
        {
            const char *q1 = ex(e, a->a), *q2 = ex(e, a->b);
            s = i_fmt(e, "np_set_range(%s, (int64_t)(%s), (int64_t)(%s))", s, q1, q2);
        }
        else
            s = i_fmt(e, "np_set_add(%s, (int64_t)(%s))", s, ex(e, a));
    }
    return s;
}

/*---------------------------------------------------------------------------*/

/* Self, or Self^ */
static int i_is_self(const Node *n)
{
    while (n != NULL && (n->k == E_DEREF || n->k == E_CONV))
        n = n->a;
    return n != NULL && n->k == E_VAR && n->sym != NULL && n->sym->name != NULL && np_eq(n->sym->name, "Self");
}

/*---------------------------------------------------------------------------*/

static char *i_builtin(E *e, Node *n);

static char *i_params(E *e, Proc *pr, int named);

static const char *i_rettype(E *e, Proc *pr);

/*
 * A "reference to" value: a closure of a routine, a method (its object) or an
 * anonymous method (the frame of the routine that makes it, _fp). Its Invoke and
 * table, once in the unit, go before the routine being written (e->pre).
 */
static char *i_closure(E *e, Node *n)
{
    Proc *pr = n->sym->proc;
    const char *frame = "NULL", *obj = "NULL";
    int i, known = 0;
    for (i = 0; i < e->thunks.n; i++)
        known |= e->thunks.p[i] == pr;
    if (!known)
    {
        Proc tmp = *pr;
        Sym **ps = ar_alloc(e->np, sizeof(Sym *) * (size_t)(pr->nparams + 1));
        Buf args = {0}, call = {0};
        const char *plist, *rt;
        vec_push(e->np, &e->thunks, pr);
        for (i = 0; i < pr->nparams; i++)
        {
            Sym *s = ar_alloc(e->np, sizeof(Sym));
            s->cname = i_fmt(e, "a%d", i + 1);
            ps[i] = s;
            if (pr->params[i].ty->k == T_OPEN)
                buf_printf(&args, ", a%d, a%d__high", i + 1, i + 1);
            else if (pr->params[i].ty->k == T_SSTR && pr->params[i].mode == PM_VALUE)
                buf_printf(&args, ", a%d__in", i + 1);
            else
                buf_printf(&args, ", a%d", i + 1);
        }
        tmp.ofclass = NULL;
        tmp.level = 0;
        tmp.psyms = ps;
        tmp.isctor = tmp.isdtor = 0;
        plist = i_params(e, &tmp, 1);
        rt = i_rettype(e, &tmp);
        if (pr->ofclass != NULL)
        {
            /* a method: on the closure's object, through the class's table when virtual */
            const char *ct = ctype(e, pr->ofclass);
            const char *o = i_fmt(e, "((%s)((NPClosure *)np_self)->obj)", ct);
            if (pr->vslot >= 0)
                buf_printf(&call, "((%s (*)(%s))%s->_class->vm[%d])(%s%s)", i_rettype(e, pr), i_params(e, pr, 0), o, pr->vslot, o, args.p != NULL ? args.p : "");
            else
                buf_printf(&call, "%s(%s%s)", pr->cname, o, args.p != NULL ? args.p : "");
        }
        else if (pr->level > 0)
            buf_printf(&call, "%s((struct np_F_%s *)((NPClosure *)np_self)->frame%s)", pr->cname, pr->parent->cname, args.p != NULL ? args.p : "");
        else
            buf_printf(&call, "%s(%s)", pr->cname, args.p != NULL ? args.p + 2 : "");
        buf_printf(&e->pre, "static %s np_CI_%s(void *np_self%s%s)\n{\n    (void)np_self;\n    %s%s;\n}\n\n", rt, pr->cname, strcmp(plist, "void") == 0 ? "" : ", ", strcmp(plist, "void") == 0 ? "" : plist,
                   strcmp(rt, "void") == 0 ? "" : "return ", call.p);
        buf_printf(&e->pre, "static void *const np_CT_%s[3] = {(void *)np_cl_addref, (void *)np_cl_release, (void *)np_CI_%s};\n\n", pr->cname, pr->cname);
        buf_free(&args);
        buf_free(&call);
    }
    if (pr->ofclass != NULL && n->a != NULL)
        obj = i_fmt(e, "(void *)(%s)", exb(e, n->a));
    else if (pr->level > 0)
        frame = "(void *)_fp";
    return i_fmt(e, "np_cl_make(%s, np_CT_%s, %s)", frame, pr->cname, obj);
}

/*---------------------------------------------------------------------------*/

/*
 * Pure Pascal's routine handed to C (the AES, the kernel) as a pointer. Pure Pascal passes
 * the first three ordinal parameters in D0-D2 and the first two pointer and var parameters
 * in A0-A1, the rest on the stack, where a C caller puts its arguments; a routine written
 * for C's call (ObjectGEM's DrawStatic(dummy1, dummy2: pointer; parm: PARMBLKPtr)) takes
 * its arguments in those stack parameters. np_cb_<routine> takes them as C's arguments and
 * calls the routine with zeros for the register parameters. Routines with only register or
 * only stack parameters, or a parameter of another kind, are themselves.
 */
static const char *i_purecb(E *e, Proc *pr)
{
    Buf b = {0}, a = {0};
    int i, nint = 0, nptr = 0, nreg = 0, nstk = 0;
    const char *name, *rt;
    if (pr->level > 0 || pr->ofclass != NULL || pr->external || (pr->result != NULL && !type_ordinal(pr->result) && pr->result->k != T_PTR))
        return pr->cname;
    for (i = 0; i < pr->nparams; i++)
    {
        Param *pa = &pr->params[i];
        Type *t = pa->ty;
        int isptr;
        if (pa->mode == PM_VAR || pa->mode == PM_OUT)
            isptr = t->k != T_OPEN && t->k != T_SSTR;
        else if (t->k == T_PTR || t->k == T_PROC)
            isptr = 1;
        else if (type_ordinal(t))
            isptr = 0;
        else
            return pr->cname;
        if (isptr ? nptr++ < 2 : nint++ < 3)
            nreg++;
        else
            nstk++;
    }
    if (nreg == 0 || nstk == 0)
        return pr->cname;
    name = i_fmt(e, "np_cb_%s", pr->cname);
    for (i = 0; i < e->cbs.n; i++)
        if (e->cbs.p[i] == pr)
            return name;
    vec_push(e->np, &e->cbs, pr);
    rt = i_rettype(e, pr);
    nint = nptr = 0;
    for (i = 0; i < pr->nparams; i++)
    {
        Param *pa = &pr->params[i];
        Type *t = pa->ty;
        int byref = pa->mode == PM_VAR || pa->mode == PM_OUT;
        int isptr = byref || t->k == T_PTR || t->k == T_PROC;
        int reg = isptr ? nptr++ < 2 : nint++ < 3;
        if (a.len)
            buf_add(&a, ", ");
        if (reg)
            buf_add(&a, "0");
        else
        {
            if (b.len)
                buf_add(&b, ", ");
            buf_printf(&b, "%s%s a%d", ctype(e, t), byref ? " *" : "", i);
            buf_printf(&a, "a%d", i);
        }
    }
    buf_printf(&e->cbcode, "static NP_UNUSED %s %s(%s)\n{\n    %s%s(%s);\n}\n", rt, name, b.p, strcmp(rt, "void") == 0 ? "" : "return ", pr->cname,
               a.p != NULL ? a.p : "");
    buf_free(&a);
    buf_free(&b);
    return name;
}

/*---------------------------------------------------------------------------*/

static char *ex(E *e, Node *n)
{
    switch (n->k)
    {
    case E_CLOSURE:
        return i_closure(e, n);
    case E_CONST:
        return i_const(e, n);
    case E_VAR:
        return i_var(e, n->sym);
    case E_FIELD:
        if (n->a->ty != NULL && n->a->ty->k == T_CLASS)
            return i_fmt(e, "(%s)->%s", exb(e, n->a), i_fieldname(e, n->sym));
        if (i_owned(n->a) && i_valmanaged(n->a->ty))
        {
            /* F.Name, F a function: its record in a temporary, which is released */
            const char *t = i_temp(e, n->a->ty);
            const char *q = ex(e, n->a);
            return i_fmt(e, "(*(%s__fini(&%s), %s = %s, &%s)).%s", ctype(e, n->a->ty), t, t, q, t, i_fieldname(e, n->sym));
        }
        return i_fmt(e, "%s.%s", ex(e, n->a), i_fieldname(e, n->sym));
    case E_SELFCLASS:
        return i_fmt(e, "((%s)->_class)", exb(e, n->a));
    case E_INDEX:
    {
        Type *t = n->a->ty;
        char *a;
        if (i_isbit(n))
            return i_bitget(e, n);
        a = exb(e, n->a); /* (F[0], F a function: its array is released) */
        char *b = ex(e, n->b);
        if (t->k == T_ARRAY && n->down)
        {
            /* {$R+}: the index checked */
            const char *lo = i_intlit(e, t->lo, NULL);
            return i_fmt(e, "%s.a[np_rc((int64_t)(%s), %s, %s) - (%s)]", a, b, lo, i_intlit(e, t->hi, NULL), lo);
        }
        if (t->k == T_DYN && n->down)
            return i_fmt(e, "({ __typeof__(%s) np_ra = %s; &np_ra[np_rcd(np_ra, (int64_t)(%s))]; })[0]", a, a, b);
        if (t->k == T_ARRAY)
        {
            if (t->lo == 0)
                return i_fmt(e, "%s.a[%s]", a, b);
            return i_fmt(e, "%s.a[(int64_t)(%s) - (%s)]", a, b, i_intlit(e, t->lo, NULL));
        }
        if (t->k == T_DYN && t->base->k == T_SSTR)
            return i_fmt(e, "(%s)[%s]", a, b);
        return i_fmt(e, "(%s)[%s]", a, b);
    }
    case E_DEREF:
        if (n->ty != NULL && n->ty->k == T_SSTR)
            return ex(e, n->a);
        /* a pointer in a circle (p = ^p2; p2 = ^p) is void * in C: its target is a pointer */
        if (n->ty != NULL && n->ty->k == T_PTR && n->a->ty != NULL && n->a->ty->k == T_PTR && strcmp(ctype(e, n->a->ty), "void *") == 0)
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, n->a);
            return i_fmt(e, "(*(%s *)%s)", q1, q2);
        }
        return i_fmt(e, "(*%s)", ex(e, n->a));
    case E_ADDR:
        if (n->a->ty != NULL && n->a->ty->k == T_SSTR)
            return i_fmt(e, "((void *)%s)", ex(e, n->a));
        return i_fmt(e, "((void *)%s)", i_addr(e, n->a));
    case E_CALL:
        return i_call(e, n);
    case E_BUILTIN:
        return i_builtin(e, n);
    case E_UNOP:
        if (n->op == KW_NOT)
        {
            if (n->ty->k == T_BOOL)
                return i_fmt(e, "(!(%s))", ex(e, n->a));
            {
                const char *q1 = ctype(e, n->ty), *q2 = ex(e, n->a);
                return i_fmt(e, "((%s)~(%s))", q1, q2);
            }
        }
        if (n->ty->k == T_REAL)
            return i_fmt(e, "(-(%s))", ex(e, n->a));
        {
            const char *q1 = ctype(e, n->ty), *q2 = ctype(e, n->ty), *q3 = ex(e, n->a);
            return i_fmt(e, "((%s)(-(%s)(%s)))", q1, q2, q3);
        }
    case E_BINOP:
        return i_binop(e, n);
    case E_COND:
    {
        /* (an owned value is held by a temporary: both sides are borrowed) */
        const char *q1 = ex(e, n->args[0]), *q2 = exb(e, n->a), *q3 = exb(e, n->b);
        return i_fmt(e, "((%s) ? (%s) : (%s))", q1, q2, q3);
    }
    case E_CONV:
        return i_conv(e, n);
    case E_SETCONS:
        return i_setcons(e, n);
    case E_STRCHAR:
        if (n->a->ty->k == T_SSTR)
        {
            const char *q1 = ex(e, n->a), *q2 = ex(e, n->b);
            return i_fmt(e, "(%s)[%s]", q1, q2);
        }
        {
            const char *q1 = exb(e, n->a), *q2 = ex(e, n->b);
            return i_fmt(e, "np_schar(%s, %s)", q1, q2);
        }
    case E_WITHREF:
        if (n->ty != NULL && n->ty->k == T_CLASS)
            return i_fmt(e, "_w%d", n->withno);
        return i_fmt(e, "(*_w%d)", n->withno);
    case E_PROCREF:
        if (n->sym != NULL && n->sym->proc != NULL && n->a != NULL)
        {
            /* obj.Method as a value: its code (through the table when virtual) and the object */
            Proc *pr = n->sym->proc;
            Type *ot = n->a->ty;
            /* an object's or a record's method gets the variable's address, as Self is passed */
            const char *self = (ot->k == T_OBJECT || ot->k == T_RECORD) ? i_addr(e, n->a) : exb(e, n->a);
            const char *st = ot->k == T_OBJECT ? i_fmt(e, "%s *", i_classname(e, pr->ofclass)) : ctype(e, pr->ofclass);
            if (pr->vslot >= 0 && !n->nodispatch)
                return i_fmt(e, "({ %s np_o = (%s)(%s); (NPMethod){(void *)np_o->%s->vm[%d], (void *)np_o}; })", st, st, self, ot->k == T_OBJECT ? "_vmt" : "_class", pr->vslot);
            return i_fmt(e, "((NPMethod){(void *)%s, (void *)(%s)})", pr->cname, self);
        }
        if (n->field == 2 && n->sym != NULL && n->sym->proc != NULL)
        {
            /* (A11) through an adapter of np_call_local's own signature, void *(void *frame[, void *param]): WebAssembly
               traps a call through a pointer of another (a procedure's void, a function's Boolean) */
            Proc *pr = n->sym->proc;
            int one = pr->nparams > 0;
            int none = strcmp(i_rettype(e, pr), "void") == 0;
            buf_printf(&e->pre, "#ifndef NP_LT_%s\n#define NP_LT_%s\nstatic void *np_LT_%s(void *np_f%s)\n{\n    %s%s(np_f%s)%s;\n}\n#endif\n\n",
                       pr->cname, pr->cname, pr->cname, one ? ", void *np_p" : "", none ? "" : "return (void *)(uintptr_t)",
                       pr->cname, one ? ", np_p" : "", none ? ";\n    return NULL" : "");
            return i_fmt(e, "((void *)&(NPLocal){(void *)np_LT_%s, (void *)%s})", pr->cname, i_frame(e, pr->parent));
        }
        if (n->sym != NULL && n->sym->proc != NULL && n->cthunk)
            return (char *)i_purecb(e, n->sym->proc);
        if (n->sym != NULL && n->sym->proc != NULL)
            return (char *)n->sym->proc->cname;
        return "NULL";
    case E_AGG:
        /* (a TGUID made of an interface's name) */
        return i_fmt(e, "((%s)%s)", ctype(e, n->ty), i_init(e, n, n->ty));
    case E_RANGE:
    default:
        np_error(e->np, n->pos, "internal: expression %d", n->k);
        return "0";
    }
}

/*---------------------------------------------------------------------------*/
/* Assignment */

static void i_assign(E *e, Buf *b, Node *lhs, Node *rhs)
{
    Type *t = lhs->ty;
    i_ind(e, b);
    if (i_isbit(lhs))
    {
        /* a bitpacked array's element: its bits set */
        const char *base, *bit;
        i_bitplace(e, lhs, &base, &bit);
        buf_printf(b, "np_bp_set(%s, %s, %d, (uint64_t)(%s));\n", base, bit, lhs->a->ty->ebits, ex(e, rhs));
        return;
    }
    if (lhs->k == E_STRCHAR && lhs->a->ty->k == T_STR)
    {
        {
            const char *q1 = ex(e, lhs->a), *q2 = ex(e, lhs->b), *q3 = ex(e, rhs);
            buf_printf(b, "np_ssetchar(&%s, %s, (uint8_t)(%s));\n", q1, q2, q3);
        }
        return;
    }
    if (lhs->k == E_CONV && lhs->op == 1 && lhs->ty->k == T_PTR && lhs->a->ty->k == T_INTF)
    {
        /* Pointer(I) := P: the interface without counting (a child's reference to its parent) */
        const char *q1 = ex(e, lhs->a), *q2 = ex(e, rhs);
        buf_printf(b, "%s = np_ptr2i(%s);\n", q1, q2);
        return;
    }
    if (lhs->k == E_CONV && lhs->op == 1 && i_strptr(lhs))
    {
        /* Pointer(S) := P (nil, mostly): S's bytes, without counting */
        const char *q1 = ex(e, lhs->a), *q2 = ex(e, rhs);
        buf_printf(b, "%s = np_ptr2s(%s);\n", q1, q2);
        return;
    }
    switch (t->k)
    {
    case T_STR:
        if (lhs->k == E_CONV && lhs->op == 1 && lhs->a->ty->k == T_PTR)
        {
            /* string(P) := S: P holds the string from now on */
            const char *q1 = i_addr(e, lhs->a), *q2 = ex(e, rhs);
            buf_printf(b, "np_ptrsets((void **)%s, %s, %d);\n", q1, q2, i_owned(rhs) != 0);
            return;
        }
        if (i_owned(rhs))
        {
            const char *q1 = ex(e, rhs), *q2 = ex(e, lhs), *q3 = ex(e, lhs);
            buf_printf(b, "{ GxStr np_v = %s; GxStr np_o = %s; %s = np_v; gx_sfree(&np_o); }\n", q1, q2, q3);
        }
        else
        {
            const char *q1 = ex(e, lhs), *q2 = ex(e, rhs);
            buf_printf(b, "gx_sset(&%s, %s);\n", q1, q2);
        }
        return;
    case T_SSTR:
    {
        int max = i_ssmax(t);
        if (rhs->k == E_CONST && rhs->v.k == V_STR)
            buf_printf(b, "np_ss_lit(%s, %d, %s, %d);\n", ex(e, lhs), max, i_cstring(e, rhs->v.s, rhs->v.slen), rhs->v.slen);
        else if (rhs->ty->k == T_STR)
        {
            const char *q1 = ex(e, lhs), *q2 = exb(e, rhs);
            buf_printf(b, "np_s2ss(%s, %d, %s);\n", q1, max, q2);
        }
        else if (rhs->ty->k == T_CHAR || rhs->ty->k == T_WCHAR)
        {
            const char *q1 = ex(e, lhs), *q2 = ex(e, rhs);
            buf_printf(b, "np_ss_char(%s, %d, (uint8_t)(%s));\n", q1, max, q2);
        }
        else
        {
            const char *q1 = ex(e, lhs), *q2 = ex(e, rhs);
            buf_printf(b, "np_ss_set(%s, %d, %s);\n", q1, max, q2);
        }
        return;
    }
    case T_INTF:
        if (rhs->ty->k == T_NIL)
            buf_printf(b, "np_ifree(&%s);\n", ex(e, lhs));
        else if (i_owned(rhs))
        {
            const char *q1 = ex(e, rhs), *q2 = ex(e, lhs), *q3 = ex(e, lhs);
            buf_printf(b, "{ NPIntf np_v = %s; NPIntf np_o = %s; %s = np_v; np_ifree(&np_o); }\n", q1, q2, q3);
        }
        else
        {
            const char *q1 = ex(e, lhs), *q2 = ex(e, rhs);
            buf_printf(b, "np_iassign(&%s, %s);\n", q1, q2);
        }
        return;
    case T_DYN:
        if (rhs->ty->k == T_NIL)
        {
            const char *q1 = ex(e, lhs), *q2 = ex(e, lhs), *q3 = i_elops(e, t->base);
            buf_printf(b, "np_dfree((void **)&%s, sizeof(*%s), %s);\n", q1, q2, q3);
        }
        else if (i_owned(rhs))
        {
            /* a new array (Copy's): its reference moves into the variable */
            char *l = ex(e, lhs);
            {
                const char *q1 = ex(e, rhs), *q2 = i_elops(e, t->base);
                buf_printf(b, "{ void *np_v = %s; np_dfree((void **)&%s, sizeof(*%s), %s); %s = np_v; }\n", q1, l, l, q2, l);
            }
        }
        else
        {
            char *l = ex(e, lhs);
            {
                const char *q1 = exb(e, rhs), *q2 = i_elops(e, t->base);
                buf_printf(b, "np_dassign((void **)&%s, %s, sizeof(*%s), %s);\n", l, q1, l, q2);
            }
        }
        return;
    case T_RECORD:
    case T_ARRAY:
    case T_OBJECT:
        if (i_managed(t))
        {
            char *r = rhs->lvalue ? i_addr(e, rhs) : NULL;
            if (r == NULL)
            {
                const char *tn = i_temp(e, t);
                {
                    const char *q1 = ctype(e, t), *q2 = ex(e, rhs);
                    buf_printf(b, "%s__fini(&%s); %s = %s; ", q1, tn, tn, q2);
                }
                r = i_fmt(e, "(&%s)", tn);
                if (!i_owned(rhs))
                    buf_printf(b, "%s__ref(&%s); ", ctype(e, t), tn);
            }
            {
                const char *q1 = ctype(e, t), *q2 = i_addr(e, lhs);
                buf_printf(b, "%s__copy(%s, %s);\n", q1, q2, r);
            }
            return;
        }
        break;
    case T_PROC:
        if (t->ofobject)
        {
            /* a method pointer: nil is no code */
            if (rhs->ty->k == T_NIL)
                buf_printf(b, "%s = (NPMethod){0};\n", ex(e, lhs));
            else
            {
                const char *q1 = ex(e, lhs), *q2 = ex(e, rhs);
                buf_printf(b, "%s = %s;\n", q1, q2);
            }
            return;
        }
        if (rhs->k == E_PROCREF)
        {
            {
                const char *q1 = ex(e, lhs), *q2 = ctype(e, t), *q3 = ex(e, rhs);
                buf_printf(b, "%s = (%s)%s;\n", q1, q2, q3);
            }
            return;
        }
        break;
    default:
        break;
    }
    {
        const char *q1 = ex(e, lhs), *q2 = ex(e, rhs);
        buf_printf(b, "%s = %s;\n", q1, q2);
    }
}

/*---------------------------------------------------------------------------*/
/* Built-in routines */

static char *i_file(E *e, Node *f, int text)
{
    if (f == NULL)
        return text == 2 ? "(&np_input)" : "(&np_output)";
    return i_addr(e, f);
}

/*---------------------------------------------------------------------------*/

static char *i_io(E *e, Node *n, const char *call)
{
    if (n->down)
        return i_fmt(e, "(%s, np_iocheck())", call);
    return (char *)call;
}

/*---------------------------------------------------------------------------*/

/* How Write and Str give a real (npfile.c): Free Pascal's modes Free Pascal's way, a Single's
   digits fewer -- and a constant a Single holds exactly is one there (Write(0.5)) */
static int i_realstyle(E *e, Node *a, int style)
{
    if (e->u != NULL && e->u->fpcdialect)
    {
        if (a->k == E_CONST && a->v.k == V_REAL && (double)(float)a->v.r == a->v.r)
            return 3;
        return a->ty->size == 4 ? 3 : 2;
    }
    return style;
}

static char *i_write(E *e, Node *n)
{
    Buf b = {0};
    char *r;
    int i, ln = n->op == B_WRITELN || n->op == B_READLN;
    int rd = n->op == B_READ || n->op == B_READLN || n->op == B_READSTR;
    int style = MODE_OLD(e->mode) ? 1 : 0;
    char *f = n->op == B_WRITESTR ? "(&np_wst)" : n->op == B_READSTR ? "(&np_rst)" : i_file(e, n->a, rd ? 2 : 1);
    int typed = n->a != NULL && n->a->ty->k == T_FILE;
    buf_add(&b, "(");
    for (i = 0; i < n->nargs; i++)
    {
        Node *a = n->args[i];
        Type *t = a->ty;
        char *w = a->c != NULL ? ex(e, a->c) : "-1";
        char *d = a->d != NULL ? ex(e, a->d) : "-1";
        if (i > 0)
            buf_add(&b, ", ");
        if (typed)
        {
            if (rd)
                buf_printf(&b, "np_fread(%s, %s)", f, i_addr(e, a));
            else if (a->lvalue)
                buf_printf(&b, "np_fwrite(%s, %s)", f, i_addr(e, a));
            else
            {
                const char *tn = i_temp(e, t);
                buf_printf(&b, "(%s = %s, np_fwrite(%s, &%s))", tn, exb(e, a), f, tn);
            }
        }
        else if (rd)
        {
            if (t->k == T_INT)
            {
                const char *q1 = ex(e, a), *q2 = ctype(e, t);
                buf_printf(&b, "(%s = (%s)np_read_int(%s))", q1, q2, f);
            }
            else if (t->k == T_REAL)
            {
                const char *q1 = ex(e, a), *q2 = ctype(e, t);
                buf_printf(&b, "(%s = (%s)np_read_real(%s))", q1, q2, f);
            }
            else if (t->k == T_CHAR || t->k == T_WCHAR)
                buf_printf(&b, "(%s = np_read_char(%s))", ex(e, a), f);
            else if (t->k == T_STR)
                buf_printf(&b, "np_read_s(%s, &%s)", f, ex(e, a));
            else if (t->k == T_SSTR)
                buf_printf(&b, "np_read_ss(%s, %s, %d)", f, ex(e, a), i_ssmax(t));
            else
                buf_add(&b, "0");
        }
        else if (a->k == E_CONST && a->v.k == V_STR)
            buf_printf(&b, "np_write_carr(%s, (const uint8_t *)%s, %d, %s)", f, i_cstring(e, a->v.s, a->v.slen), a->v.slen, w);
        else if (t->k == T_INT)
        {
            if (t->size == 8 && t->isunsigned)
                buf_printf(&b, "np_write_uint(%s, (uint64_t)(%s), %s)", f, ex(e, a), w);
            else
                buf_printf(&b, "np_write_int(%s, (int64_t)(%s), %s)", f, ex(e, a), w);
        }
        else if (t->k == T_REAL)
            buf_printf(&b, "np_write_real(%s, (double)(%s), %s, %s, %d)", f, ex(e, a), w, d, i_realstyle(e, a, style));
        else if (t->k == T_CHAR || t->k == T_WCHAR)
            buf_printf(&b, "np_write_char(%s, (uint8_t)(%s), %s)", f, ex(e, a), w);
        else if (t->k == T_BOOL)
            buf_printf(&b, "np_write_bool(%s, (int)(%s), %s)", f, ex(e, a), w);
        else if (t->k == T_ENUM)
            buf_printf(&b, "np_write_enum(%s, %s, (int64_t)(%s), %s)", f, i_rtti(e, t), ex(e, a), w);
        else if (t->k == T_STR)
            buf_printf(&b, "np_write_s(%s, %s, %s)", f, exb(e, a), w);
        else if (t->k == T_SSTR)
            buf_printf(&b, "np_write_ss(%s, %s, %s)", f, ex(e, a), w);
        else if (i_pchar(t))
            buf_printf(&b, "np_write_pchar(%s, %s, %s)", f, ex(e, a), w);
        else if (t->k == T_ARRAY)
            buf_printf(&b, "np_write_carr(%s, %s.a, %lld, %s)", f, ex(e, a), (long long)type_count(t), w);
        else
            buf_add(&b, "0");
        if (n->down)
            buf_add(&b, ", np_iocheck()");
    }
    if (ln)
    {
        if (b.len > 1)
            buf_add(&b, ", ");
        buf_printf(&b, rd ? "np_readln(%s)" : "np_writeln(%s)", f);
        if (n->down)
            buf_add(&b, ", np_iocheck()");
    }
    if (b.len == 1)
        buf_add(&b, "0");
    buf_add(&b, ")");
    r = ar_strdup(e->np, b.p);
    buf_free(&b);
    if (n->op == B_READSTR)
        return i_fmt(e, "({ NPText np_rst; np_readstr_begin(&np_rst, %s); (void)%s; })", exb(e, n->b), r);
    if (n->op == B_WRITESTR)
    {
        /* WriteStr(S, ...): written to a text of its own, then S */
        Type *st = n->b->ty;
        if (st->k == T_SSTR)
            return i_fmt(e, "({ NPText np_wst; GxStr np_wsr; np_writestr_begin(&np_wst); (void)%s; np_wsr = np_writestr_end(&np_wst); np_s2ss(%s, %d, np_wsr); gx_sfree(&np_wsr); })",
                         r, ex(e, n->b), (int)st->sslen);
        return i_fmt(e, "({ NPText np_wst; GxStr np_wsr; np_writestr_begin(&np_wst); (void)%s; np_wsr = np_writestr_end(&np_wst); gx_sset(&%s, np_wsr); gx_sfree(&np_wsr); })",
                     r, ex(e, n->b));
    }
    return r;
}

/*---------------------------------------------------------------------------*/

static char *i_builtin(E *e, Node *n)
{
    Node **a = n->args;
    int na = n->nargs;
    Type *t0 = na > 0 && a[0] != NULL ? a[0]->ty : NULL;
    switch (n->op)
    {
    case B_WRITE:
    case B_WRITELN:
    case B_WRITESTR:
    case B_READSTR:
    case B_READ:
    case B_READLN:
        return i_write(e, n);
    case B_LENGTH:
        if (t0->k == T_STR)
            return i_fmt(e, "np_slen(%s)", exb(e, a[0]));
        if (t0->k == T_SSTR)
            return i_fmt(e, "((uint8_t)(%s)[0])", ex(e, a[0]));
        if (t0->k == T_DYN)
            return i_fmt(e, "np_dlen(%s)", exb(e, a[0]));
        if (t0->k == T_OPEN && a[0]->k == E_VAR)
            return i_fmt(e, "(%s__high + 1)", i_varplace(e, a[0]->sym));
        if (i_pchar(t0))
            return i_fmt(e, "((int32_t)strlen((const char *)%s))", ex(e, a[0]));
        if (i_pwchar(t0))
            return i_fmt(e, "((int32_t)np_wlen(%s))", ex(e, a[0]));
        return "0";
    case B_HIGH:
    {
        Node *x = n->a;
        if (x->ty->k == T_DYN)
            return i_fmt(e, "(np_dlen(%s) - 1)", exb(e, x));
        if (x->ty->k == T_OPEN && x->k == E_VAR)
            return i_fmt(e, "%s__high", i_varplace(e, x->sym));
        if (x->ty->k == T_STR)
            return i_fmt(e, "np_slen(%s)", exb(e, x));
        return "0";
    }
    case B_DEFCOMPARE:
    case B_DEFEQUALS:
    case B_DEFHASH:
    {
        /* strings by their text; ordinals, reals, pointers and objects by value; the rest by their bytes */
        Type *t = n->opty;
        const char *x = exb(e, n->args[0]);
        const char *ct = t->k == T_SSTR ? "uint8_t *" : ctype(e, t);
        int bytes = !(t->k == T_STR || type_ordinal(t) || t->k == T_REAL || t->k == T_PTR || t->k == T_CLASS || t->k == T_CLASSREF || t->k == T_NIL);
        if (n->op == B_DEFHASH)
        {
            if (t->k == T_STR)
                return i_fmt(e, "np_hash_str(%s)", x);
            return i_fmt(e, "({ %s np_x = %s; np_hash_bytes((const void *)&np_x, sizeof(np_x)); })", ct, x);
        }
        {
            const char *y = exb(e, n->args[1]);
            const char *cmp;
            if (t->k == T_STR)
                cmp = i_fmt(e, "np_scmp(%s, %s)", x, y);
            else if (bytes)
                cmp = i_fmt(e, "({ %s np_x = %s; %s np_y = %s; int np_c = memcmp((const void *)&np_x, (const void *)&np_y, sizeof(np_x)); np_c < 0 ? -1 : np_c > 0; })", ct, x, ct, y);
            else
                cmp = i_fmt(e, "({ %s np_x = %s; %s np_y = %s; np_x < np_y ? -1 : np_x > np_y; })", ct, x, ct, y);
            return n->op == B_DEFEQUALS ? i_fmt(e, "(%s == 0)", cmp) : (char *)cmp;
        }
    }
    case B_PACK:
    case B_UNPACK:
    {
        /* element by element: the unpacked array's from the index, the packed array's all */
        Node *ua = n->op == B_PACK ? a[0] : a[1], *z = n->op == B_PACK ? a[2] : a[0], *ix = n->op == B_PACK ? a[1] : a[2];
        Type *zt = z->ty, *at = ua->ty;
        const char *zp = i_fmt(e, "(%s *)%s", ctype(e, zt), i_addr(e, z)), *ap = i_fmt(e, "(%s *)%s", ctype(e, at), i_addr(e, ua));
        const char *zget, *zset, *aget, *aset;
        int64_t cnt = type_count(zt);
        if (zt->ebits > 0)
        {
            zget = i_fmt(e, "%s(np_z, np_k * %d, %d)", zt->esigned ? "np_bp_gets" : "np_bp_get", zt->ebits, zt->ebits);
            zset = i_fmt(e, "np_bp_set(np_z, np_k * %d, %d, (uint64_t)", zt->ebits, zt->ebits);
        }
        else
        {
            zget = "np_z->a[np_k]";
            zset = "np_z->a[np_k] = (";
        }
        if (at->ebits > 0)
        {
            aget = i_fmt(e, "%s(np_a, (np_s + np_k) * %d, %d)", at->esigned ? "np_bp_gets" : "np_bp_get", at->ebits, at->ebits);
            aset = i_fmt(e, "np_bp_set(np_a, (np_s + np_k) * %d, %d, (uint64_t)", at->ebits, at->ebits);
        }
        else
        {
            aget = "np_a->a[np_s + np_k]";
            aset = "np_a->a[np_s + np_k] = (";
        }
        {
            const char *q1 = ctype(e, zt), *q2 = ctype(e, at), *q3 = ex(e, ix);
            return i_fmt(e, "({ %s *np_z = %s; %s *np_a = %s; int64_t np_s = (int64_t)(%s) - (%lld), np_k; for (np_k = 0; np_k < %lld; np_k++) %s%s); })",
                         q1, zp, q2, ap, q3, (long long)at->lo, (long long)cnt, n->op == B_PACK ? zset : aset, n->op == B_PACK ? aget : zget);
        }
    }
    case B_INITIALIZE:
    case B_FINALIZE:
    case B_INITARRAY:
    case B_FINIARRAY:
    {
        /* each of Count values at the address: emptied and started, or released */
        int init = n->op == B_INITIALIZE || n->op == B_INITARRAY, arr = n->op == B_INITARRAY || n->op == B_FINIARRAY;
        Type *t = arr ? n->opty : a[0]->ty;
        const char *ct, *addr, *count, *step;
        if (!i_managed(t) && t->k != T_RECORD && t->k != T_ARRAY)
            return "((void)0)";
        if (!i_managed(t))
            return "((void)0)";
        ct = ctype(e, t);
        addr = arr ? i_fmt(e, "(%s *)(%s)", ct, ex(e, a[0])) : i_fmt(e, "(%s *)(%s)", ct, i_addr(e, a[0]));
        count = arr ? ex(e, a[2]) : na > 1 ? ex(e, a[1]) : "1";
        if (init)
            step = i_hasinit(t) ? i_fmt(e, "memset(&np_p[np_i], 0, sizeof(*np_p)); %s__init(&np_p[np_i]);", ct) : "memset(&np_p[np_i], 0, sizeof(*np_p));";
        else if (t->k == T_STR)
            step = "gx_sfree(&np_p[np_i]);";
        else if (t->k == T_INTF)
            step = "np_ifree(&np_p[np_i]);";
        else if (t->k == T_DYN)
            step = i_fmt(e, "np_dfree((void **)&np_p[np_i], sizeof(*np_p[np_i]), %s);", i_elops(e, t->base));
        else
            step = i_fmt(e, "%s__fini(&np_p[np_i]);", ct);
        return i_fmt(e, "({ %s *np_p = %s; int64_t np_i, np_n = (int64_t)(%s); for (np_i = 0; np_i < np_n; np_i++) { %s } })", ct, addr, count, step);
    }
    case B_DEFAULT:
    {
        Type *t = n->opty;
        if (t->k == T_REAL)
            return "0.0";
        if (t->k == T_STR)
            return "((GxStr)0)";
        if (t->k == T_RECORD || t->k == T_ARRAY || t->k == T_SET || t->k == T_OBJECT || t->k == T_INTF || (t->k == T_PROC && t->ofobject))
            return i_fmt(e, "((%s){0})", ctype(e, t));
        return i_fmt(e, "((%s)0)", ctype(e, t));
    }
    case B_TYPEOF:
        if (n->a == NULL)
        {
            (void)i_classdef(e, n->opty);
            return i_fmt(e, "((void *)&%s)", i_tablename(e, n->opty));
        }
        return i_fmt(e, "((void *)(%s)._vmt)", ex(e, n->a));
    case B_OFS:
        if (n->field == 1)
            return i_fmt(e, "((void *)(%s))", ex(e, n->a));
        return i_fmt(e, "((uintptr_t)(void *)%s)", i_addr(e, n->a));
    case B_SIZEOF:
        if (n->field == 1)
        {
            Type *t = n->opty;
            if (t->k == T_SSTR)
                return i_fmt(e, "%d", t->sslen + 1);
            /* SizeOf(Self) of an object with virtual methods: its real size, its VMT's (Turbo Pascal's) */
            if (t->k == T_OBJECT && t->hasvmt && n->a != NULL && i_is_self(n->a))
            {
                const char *q1 = ctype(e, n->ty), *q2 = ex(e, n->a);
                return i_fmt(e, "((%s)(%s)._vmt->size)", q1, q2);
            }
            {
                const char *q1 = ctype(e, n->ty), *q2 = ctype(e, t);
                return i_fmt(e, "((%s)sizeof(%s))", q1, q2);
            }
        }
        if (n->a != NULL && n->a->k == E_VAR && n->a->ty->k == T_OPEN)
            return i_fmt(e, "((int32_t)((%s__high + 1) * sizeof(*%s)))", i_varplace(e, n->a->sym), i_varplace(e, n->a->sym));
        return "0";
    case B_SETLENGTH:
        if (t0->k == T_STR)
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]);
            return i_fmt(e, "np_ssetlength(&%s, %s)", q1, q2);
        }
        if (t0->k == T_SSTR)
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]);
            return i_fmt(e, "np_ss_setlength(%s, %d, %s)", q1, i_ssmax(t0), q2);
        }
        if (t0->k == T_DYN && na > 2)
        {
            /* SetLength(A, 3, 4): A's length, then that of each of its arrays (the lengths read first) */
            Buf b = {0};
            Type *t = t0;
            char *r;
            int i;
            buf_add(&b, "({ ");
            for (i = 1; i < na; i++)
            {
                const char *q1 = ex(e, a[i]);
                buf_printf(&b, "int64_t np_n%d = %s; ", i, q1);
            }
            {
                const char *q1 = ex(e, a[0]);
                buf_printf(&b, "__typeof__(%s) *np_p1 = &%s; ", q1, q1);
            }
            for (i = 1; i < na; i++, t = t->base)
            {
                const char *q2 = i_elops(e, t->base);
                buf_printf(&b, "np_dsetlength((void **)np_p%d, np_n%d, sizeof(**np_p%d), %s); ", i, i, i, q2);
                if (i < na - 1)
                    buf_printf(&b, "for (int64_t np_i%d = 0; np_i%d < np_n%d; np_i%d++) { __typeof__(**np_p%d) *np_p%d = &(*np_p%d)[np_i%d]; ", i, i, i, i, i, i + 1, i, i);
            }
            for (i = 1; i < na - 1; i++)
                buf_add(&b, "} ");
            buf_add(&b, "(void)0; })");
            r = ar_strdup(e->np, b.p);
            buf_free(&b);
            return r;
        }
        if (t0->k == T_DYN)
        {
            char *v = ex(e, a[0]);
            {
                const char *q1 = ex(e, a[1]), *q2 = i_elops(e, t0->base);
                return i_fmt(e, "np_dsetlength((void **)&%s, %s, sizeof(*%s), %s)", v, q1, v, q2);
            }
        }
        return "0";
    case B_COPY:
        if (n->ty->k == T_DYN)
        {
            Type *el = n->ty->base;
            if (t0->k == T_OPEN)
            {
                /* an open array's elements, or [a, b, c]'s */
                const char *o1 = ctype(e, n->ty), *o2 = i_openarg(e, a[0]), *o3 = i_elsize(e, el), *o4 = i_elops(e, el);
                return i_fmt(e, "((%s)np_dmake(%s, %s, %s))", o1, o2, o3, o4);
            }
            const char *q1 = ctype(e, n->ty), *q2 = exb(e, a[0]), *q3 = na > 1 ? ex(e, a[1]) : "0",
                       *q4 = na > 2 ? ex(e, a[2]) : "INT64_MAX",
                       *q5 = el->k == T_SSTR ? i_fmt(e, "uint8_t[%d]", el->sslen + 1) : ctype(e, el), *q6 = i_elops(e, el);
            return i_fmt(e, "((%s)np_dcopy(%s, %s, %s, sizeof(%s), %s))", q1, q2, q3, q4, q5, q6);
        }
        if (n->ty->k == T_SSTR)
        {
            const char *tn = i_temp(e, e->np->t_sstr);
            {
                const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]), *q3 = na == 3 ? ex(e, a[2]) : "255";
                return i_fmt(e, "(np_ss_copy(%s, %s, %s, %s), %s)", tn, q1, q2, q3, tn);
            }
        }
        {
            const char *q1 = exb(e, a[0]), *q2 = ex(e, a[1]), *q3 = na == 3 ? ex(e, a[2]) : "INT32_MAX";
            return i_fmt(e, "np_scopy(%s, %s, %s)", q1, q2, q3);
        }
    case B_POS:
        if (n->opty != NULL && n->opty->k == T_SSTR)
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]), *q3 = ex(e, a[1]), *q4 = na == 3 ? ex(e, a[2]) : "1";
            return i_fmt(e, "((%s)np_ss_pos(%s, %s, %s))", q1, q2, q3, q4);
        }
        {
            const char *q1 = ctype(e, n->ty), *q2 = exb(e, a[0]), *q3 = exb(e, a[1]), *q4 = na == 3 ? ex(e, a[2]) : "1";
            return i_fmt(e, "((%s)np_spos(%s, %s, %s))", q1, q2, q3, q4);
        }
    case B_CONCAT:
        {
            const char *q1 = ctype(e, n->ty), *q2 = exb(e, a[0]), *q3 = exb(e, a[1]), *q4 = i_elsize(e, n->ty->base), *q5 = i_elops(e, n->ty->base);
            return i_fmt(e, "((%s)np_dconcat(%s, %s, %s, %s))", q1, q2, q3, q4, q5);
        }
    case B_DELETE:
        if (t0->k == T_DYN)
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]), *q3 = ex(e, a[2]), *q4 = i_elsize(e, t0->base), *q5 = i_elops(e, t0->base);
            return i_fmt(e, "np_ddelete((void **)&%s, %s, %s, %s, %s)", q1, q2, q3, q4, q5);
        }
        if (t0->k == T_SSTR)
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]), *q3 = ex(e, a[2]);
            return i_fmt(e, "np_ss_delete(%s, %s, %s)", q1, q2, q3);
        }
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]), *q3 = ex(e, a[2]);
            return i_fmt(e, "np_sdelete(&%s, %s, %s)", q1, q2, q3);
        }
    case B_INSERT:
        if (a[1]->ty->k == T_DYN)
        {
            Type *el = a[1]->ty->base;
            const char *q1 = exb(e, a[0]), *q2 = ex(e, a[1]), *q3 = ex(e, a[2]), *q4 = i_elsize(e, el), *q5 = i_elops(e, el);
            return i_fmt(e, "np_dinsert(%s, (void **)&%s, %s, %s, %s)", q1, q2, q3, q4, q5);
        }
        if (a[1]->ty->k == T_SSTR)
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]), *q3 = ex(e, a[2]);
            return i_fmt(e, "np_ss_insert(%s, %s, %d, %s)", q1, q2, i_ssmax(a[1]->ty), q3);
        }
        {
            const char *q1 = exb(e, a[0]), *q2 = ex(e, a[1]), *q3 = ex(e, a[2]);
            return i_fmt(e, "np_sinsert(%s, &%s, %s)", q1, q2, q3);
        }
    case B_CHR:
        return i_fmt(e, "((uint8_t)(%s))", ex(e, a[0]));
    case B_ORD:
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)(%s))", q1, q2);
        }
    case B_SUCC:
    case B_PRED:
        if (n->field)
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)np_rc((int64_t)(%s) %s 1, %s, %s))", q1, q2, n->op == B_SUCC ? "+" : "-",
                         i_intlit(e, n->ty->lo, NULL), i_intlit(e, n->ty->hi, NULL));
        }
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)((%s) %s 1))", q1, q2, n->op == B_SUCC ? "+" : "-");
        }
    case B_INC:
    case B_DEC:
    {
        char *v;
        const char *step = na == 2 ? ex(e, a[1]) : "1";
        const char *op = n->op == B_INC ? "+" : "-";
        if (i_isbit(a[0]))
        {
            const char *base, *bit;
            i_bitplace(e, a[0], &base, &bit);
            return i_fmt(e, "({ void *np_b = %s; int64_t np_k = %s; np_bp_set(np_b, np_k, %d, (uint64_t)((%s)%s(np_b, np_k, %d) %s (%s))); })", base, bit,
                         a[0]->a->ty->ebits, ctype(e, t0), a[0]->a->ty->esigned ? "np_bp_gets" : "np_bp_get", a[0]->a->ty->ebits, op, step);
        }
        v = ex(e, a[0]);
        if (t0->k == T_PTR)
            return i_fmt(e, "(%s %s= (%s))", v, op, step);
        return i_fmt(e, "(%s = (%s)((%s) %s (%s)))", v, ctype(e, t0), v, op, step);
    }
    case B_ABS:
        if (n->ty->k == T_REAL)
            return i_fmt(e, "fabs(%s)", ex(e, a[0]));
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)np_absi(%s))", q1, q2);
        }
    case B_SQR:
        if (n->ty->k == T_REAL)
            return i_fmt(e, "np_sqr(%s)", ex(e, a[0]));
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)np_sqri(%s))", q1, q2);
        }
    case B_SQRT:
        return i_fmt(e, "np_sqrt(%s)", ex(e, a[0]));
    case B_SIN:
        return i_fmt(e, "sin(%s)", ex(e, a[0]));
    case B_COS:
        return i_fmt(e, "cos(%s)", ex(e, a[0]));
    case B_ARCTAN:
        return i_fmt(e, "atan(%s)", ex(e, a[0]));
    case B_EXP:
        return i_fmt(e, "exp(%s)", ex(e, a[0]));
    case B_LN:
        return i_fmt(e, "np_ln(%s)", ex(e, a[0]));
    case B_FRAC:
        return i_fmt(e, "np_frac(%s)", ex(e, a[0]));
    case B_INT:
        return i_fmt(e, "trunc(%s)", ex(e, a[0]));
    case B_TRUNC:
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)np_trunc(%s))", q1, q2);
        }
    case B_ROUND:
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)np_round(%s))", q1, q2);
        }
    case B_ODD:
        return i_fmt(e, "(((%s) & 1) != 0)", ex(e, a[0]));
    case B_HALT:
        return i_fmt(e, "np_halt(%s)", na == 1 ? ex(e, a[0]) : "0");
    case B_NEW:
    {
        Type *pt = n->opty;
        Type *bt = pt->base;
        const char *ct = ctype(e, pt);
        char *v;
        if (n->c != NULL)
        {
            /* New(P, Init(...)): the memory, then the constructor (which sets the table) */
            Node *call = n->c;
            Proc *pr = call->sym->proc;
            const char *vmt = bt->hasvmt ? i_fmt(e, "(&%s)", i_tablename(e, bt)) : "NULL";
            const char *args = i_args(e, pr->params, pr->nparams, call->args, call->nargs, NULL);
            const char *init = i_fmt(e, "%s(%s)", pr->cname, i_join(e, i_fmt(e, "(%s *)np_p, %s", i_classname(e, pr->ofclass), vmt), args));
            if (na == 0)
                return i_fmt(e, "({ %s np_p = np_new(sizeof(*np_p)); (void)%s; np_p; })", ct, init);
            v = ex(e, a[0]);
            return i_fmt(e, "({ %s np_p = np_new(sizeof(*np_p)); %s = np_p; (void)%s; })", ct, v, init);
        }
        if (na == 0 && i_hasinit(bt))
            return i_fmt(e, "({ %s np_p = np_new(sizeof(*np_p)); %s__init(np_p); np_p; })", ct, ctype(e, bt));
        if (na == 0)
            return i_fmt(e, "((%s)np_new(sizeof(*(%s)0)))", ct, ct);
        v = ex(e, a[0]);
        if (bt->k == T_SSTR)
            return i_fmt(e, "(%s = (uint8_t *)np_new(%d))", v, bt->sslen + 1);
        if (i_hasinit(bt))
            return i_fmt(e, "(%s = np_new(sizeof(*%s)), %s__init(%s))", v, v, ctype(e, bt), v);
        return i_fmt(e, "(%s = np_new(sizeof(*%s)))", v, v);
    }
    case B_DISPOSE:
    {
        char *v = exb(e, a[0]);
        Type *bt = t0->base;
        if (n->c != NULL)
        {
            /* Dispose(P, Done): the destructor, then the memory */
            Node *call = n->c;
            Proc *pr = call->sym->proc;
            const char *args = i_args(e, pr->params, pr->nparams, call->args, call->nargs, NULL);
            const char *selft = i_fmt(e, "%s *", i_classname(e, pr->ofclass));
            const char *done;
            if (pr->vslot >= 0)
                done = i_fmt(e, "({ %s np_o = (%s)np_p; ((%s (*)(%s))np_o->_vmt->vm[%d])(%s); })", selft, selft, i_rettype(e, pr), i_params(e, pr, 0), pr->vslot, i_join(e, "np_o", args));
            else
                done = i_fmt(e, "%s(%s)", pr->cname, i_join(e, i_fmt(e, "(%s)np_p", selft), args));
            return i_fmt(e, "({ %s np_p = %s; %s; np_dispose(np_p); })", ctype(e, t0), v, done);
        }
        if (bt->k == T_STR)
            return i_fmt(e, "(gx_sfree(%s), np_dispose(%s))", v, v);
        if (i_valmanaged(bt))
            return i_fmt(e, "(%s__fini(%s), np_dispose(%s))", ctype(e, bt), v, v);
        return i_fmt(e, "np_dispose(%s)", v);
    }
    case B_SAR8:
    case B_SAR16:
    case B_SAR32:
    case B_SAR64:
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]), *q3 = n->nargs == 2 ? ex(e, a[1]) : "1";
            return i_fmt(e, "((%s)((%s)(%s) >> ((%s) & %d)))", q1, q1, q2, q3, n->ty->size * 8 - 1);
        }
    case B_GETMEM:
        if (n->nargs == 1)
            return i_fmt(e, "np_new((size_t)(%s))", ex(e, a[0]));
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]);
            return i_fmt(e, "(%s = np_new((size_t)(%s)))", q1, q2);
        }
    case B_FREEMEM:
        return i_fmt(e, "np_dispose(%s)", ex(e, a[0]));
    case B_SUPPORTS:
    if (a[1]->ty->k == T_RECORD)
    {
        const char *o = t0->k == T_INTF ? i_fmt(e, "(%s).obj", exb(e, a[0])) : i_fmt(e, "(%s)", exb(e, a[0]));
        const char *g = i_temp(e, a[1]->ty), *v = ex(e, a[1]);
        return i_fmt(e, "(%s = %s, np_getinterface((void *)%s, &%s, %s))", g, v, o, g, na == 3 ? i_addr(e, a[2]) : "NULL");
    }
    {
        const char *o = t0->k == T_INTF ? i_fmt(e, "(%s).obj", exb(e, a[0])) : i_fmt(e, "(%s)", exb(e, a[0]));
        return i_fmt(e, "np_supports((void *)%s, &%s__info, %s)", o, i_classname(e, a[1]->v.cls), na == 3 ? i_addr(e, a[2]) : "NULL");
    }
    case B_ASSIGNED:
        if (t0->k == T_INTF)
            return i_fmt(e, "((%s).obj != NULL)", exb(e, a[0]));
        if (t0->k == T_PROC && t0->ofobject)
            return i_fmt(e, "((%s).code != NULL)", ex(e, a[0]));
        return i_fmt(e, "((void *)(%s) != NULL)", ex(e, a[0]));
    case B_NPCLASSNAME:
        return i_fmt(e, "np_classname(%s)", ex(e, a[0]));
    case B_NPCLASSOF:
        return i_fmt(e, "((%s)->_class)", exb(e, a[0]));
    case B_NPCLASSPARENT:
        return i_fmt(e, "((%s)->parent)", ex(e, a[0]));
    case B_NPCLASSINFO:
        return i_fmt(e, "((void *)(%s)->rtti)", ex(e, a[0]));
    case B_TYPEINFO:
        return i_fmt(e, "((void *)%s)", i_rtti(e, n->opty));
    case B_NPINHERITS:
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]);
            return i_fmt(e, "np_inherits(%s, %s)", q1, q2);
        }
    case B_FAIL:
        return "({ np_ok = 0; goto np_exit; 0; })";
    case B_ASSIGN:
        if (t0->k == T_TEXT)
        {
            const char *q1 = i_addr(e, a[0]), *q2 = exb(e, a[1]);
            return i_fmt(e, "np_assign(%s, %s)", q1, q2);
        }
        {
            const char *q1 = i_addr(e, a[0]), *q2 = exb(e, a[1]);
            return i_fmt(e, "np_fassign(%s, %s)", q1, q2);
        }
    case B_RESET:
    case B_REWRITE:
    {
        const char *fn = n->op == B_RESET ? "reset" : "rewrite";
        /* ST Pascal's Reset(F, Name) (expr.c: down): the name assigned first */
        const char *as = n->namedopen ? i_fmt(e, t0->k == T_TEXT ? "np_assign(%s, %s), " : "np_fassign(%s, %s), ", i_addr(e, a[0]), exb(e, a[1])) : "";
        if (t0->k == T_TEXT)
            return i_io(e, n, i_fmt(e, "(%snp_%s(%s))", as, fn, i_addr(e, a[0])));
        {
            const char *rs = na == 2 && !n->namedopen ? ex(e, a[1]) : t0->base != NULL ? (t0->base->k == T_SSTR ? i_fmt(e, "%d", t0->base->sslen + 1) : i_fmt(e, "(int32_t)sizeof(%s)", ctype(e, t0->base))) : "128";
            return i_io(e, n, i_fmt(e, "(%snp_f%s(%s, %s))", as, fn, i_addr(e, a[0]), rs));
        }
    }
    case B_APPEND:
        return i_io(e, n, i_fmt(e, "np_append(%s)", i_addr(e, a[0])));
    case B_CLOSE:
        return i_io(e, n, i_fmt(e, t0->k == T_TEXT ? "np_close(%s)" : "np_fclose(%s)", i_addr(e, a[0])));
    case B_FLUSH:
        return i_io(e, n, i_fmt(e, "np_flush(%s)", na == 0 ? "&np_output" : i_addr(e, a[0])));
    case B_SETTEXTBUF:
        return "(void)0";
    case B_ERASE:
        return i_io(e, n, i_fmt(e, t0->k == T_TEXT ? "np_terase(%s)" : "np_ferase(%s)", i_addr(e, a[0])));
    case B_RENAME:
        {
            const char *q1 = i_addr(e, a[0]), *q2 = exb(e, a[1]);
            return i_io(e, n, i_fmt(e, t0->k == T_TEXT ? "np_trename(%s, %s)" : "np_frename(%s, %s)", q1, q2));
        }
    case B_EOF:
        if (na == 0)
            return "np_eof(&np_input)";
        return i_fmt(e, t0->k == T_TEXT ? "np_eof(%s)" : "np_feof(%s)", i_addr(e, a[0]));
    case B_EOLN:
        return i_fmt(e, "np_eoln(%s)", na == 0 ? "&np_input" : i_addr(e, a[0]));
    case B_IORESULT:
        return i_fmt(e, "((%s)np_ioresult())", ctype(e, n->ty));
    case B_SEEK:
        {
            const char *q1 = i_addr(e, a[0]), *q2 = ex(e, a[1]);
            return i_io(e, n, i_fmt(e, "np_fseek(%s, %s)", q1, q2));
        }
    case B_FILEPOS:
        {
            const char *q1 = ctype(e, n->ty), *q2 = i_addr(e, a[0]);
            return i_fmt(e, "((%s)np_fpos(%s))", q1, q2);
        }
    case B_FILESIZE:
        {
            const char *q1 = ctype(e, n->ty), *q2 = i_addr(e, a[0]);
            return i_fmt(e, "((%s)np_fsize(%s))", q1, q2);
        }
    case B_BLOCKREAD:
    case B_BLOCKWRITE:
    {
        const char *fn = n->op == B_BLOCKREAD ? "np_blockread" : "np_blockwrite";
        if (na == 4)
        {
            const char *q1 = i_addr(e, a[0]), *q2 = i_addr(e, a[1]), *q3 = ex(e, a[2]), *q4 = ex(e, a[3]);
            return i_io(e, n, i_fmt(e, "({ int32_t np_r; %s(%s, %s, %s, &np_r); %s = np_r; })", fn, q1, q2, q3, q4));
        }
        {
            const char *q1 = i_addr(e, a[0]), *q2 = i_addr(e, a[1]), *q3 = ex(e, a[2]);
            return i_io(e, n, i_fmt(e, "%s(%s, %s, %s, NULL)", fn, q1, q2, q3));
        }
    }
    case B_STR:
    {
        Node *x = a[0], *s = a[1];
        char *w = x->c != NULL ? ex(e, x->c) : "-1";
        char *d = x->d != NULL ? ex(e, x->d) : "-1";
        char *v;
        if (x->ty->k == T_REAL)
            v = i_fmt(e, "np_str_real((double)(%s), %s, %s, %d)", ex(e, x), w, d, i_realstyle(e, x, MODE_OLD(e->mode) ? 1 : 0));
        else if (x->ty->k == T_ENUM)
            v = i_fmt(e, "np_str_enum(%s, (int64_t)(%s), %s)", i_rtti(e, x->ty), ex(e, x), w);
        else if (x->ty->size == 8 && x->ty->isunsigned)
            v = i_fmt(e, "np_str_uint((uint64_t)(%s), %s)", ex(e, x), w);
        else
            v = i_fmt(e, "np_str_int((int64_t)(%s), %s)", ex(e, x), w);
        if (s->ty->k == T_SSTR)
        {
            const char *q1 = ex(e, s), *q2 = i_hold(e, e->np->t_str, v);
            return i_fmt(e, "np_s2ss(%s, %d, %s)", q1, i_ssmax(s->ty), q2);
        }
        {
            const char *q1 = ex(e, s), *q2 = ex(e, s);
            return i_fmt(e, "({ GxStr np_v = %s; GxStr np_o = %s; %s = np_v; gx_sfree(&np_o); })", v, q1, q2);
        }
    }
    case B_VAL:
    {
        /* (each part in order, not as C takes a call's arguments: the same temporaries whatever compiled gxpascal) */
        char *s = exb(e, a[0]);
        const char *v1 = ex(e, a[1]), *t1 = ctype(e, a[1]->ty);
        if (na == 2)
        {
            if (a[1]->ty->k == T_REAL)
                return i_fmt(e, "({ double np_v; int32_t np_c; np_val_real(%s, &np_v, &np_c); if (np_c != 0) np_runerror(106); %s = (%s)np_v; })", s,
                             v1, t1);
            return i_fmt(e, "({ int64_t np_v; int32_t np_c; np_val_int(%s, &np_v, &np_c); if (np_c != 0) np_runerror(106); %s = (%s)np_v; })", s,
                         v1, t1);
        }
        {
            const char *v2 = ex(e, a[2]), *t2 = ctype(e, a[2]->ty);
            if (a[1]->ty->k == T_REAL)
                return i_fmt(e, "({ double np_v; int32_t np_c; np_val_real(%s, &np_v, &np_c); %s = (%s)np_v; %s = (%s)np_c; })", s, v1, t1, v2, t2);
            return i_fmt(e, "({ int64_t np_v; int32_t np_c; np_val_int(%s, &np_v, &np_c); %s = (%s)np_v; %s = (%s)np_c; })", s, v1, t1, v2, t2);
        }
    }
    case B_UPCASE:
        return i_fmt(e, "np_upcase((uint8_t)(%s))", ex(e, a[0]));
    case B_UPPERCASE:
        return i_fmt(e, "np_supper(%s)", exb(e, a[0]));
    case B_LOWERCASE:
        if (n->ty->k == T_CHAR)
            return i_fmt(e, "np_lowcase((uint8_t)(%s))", ex(e, a[0]));
        return i_fmt(e, "np_slower(%s)", exb(e, a[0]));
    case B_RANDOM:
        if (e->u != NULL && e->u->fpcdialect)
        {
            /* Free Pascal's generator */
            if (na == 1)
            {
                const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
                return i_fmt(e, a[0]->ty->size == 8 ? "((%s)np_frandom64(%s))" : "((%s)np_frandom((int32_t)(%s)))", q1, q2);
            }
            return "np_frandom_real()";
        }
        if (na == 1)
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)np_random(%s))", q1, q2);
        }
        return "np_random_real()";
    case B_RANDOMIZE:
        return "np_randomize()";
    case B_PARAMCOUNT:
        return i_fmt(e, "((%s)np_paramcount())", ctype(e, n->ty));
    case B_PARAMSTR:
        if (n->ty->k == T_SSTR)
        {
            const char *tn = i_temp(e, e->np->t_sstr);
            return i_fmt(e, "(np_s2ss(%s, 255, %s), %s)", tn, i_hold(e, e->np->t_str, i_fmt(e, "np_paramstr(%s)", ex(e, a[0]))), tn);
        }
        return i_fmt(e, "np_paramstr(%s)", ex(e, a[0]));
    case B_FILLCHAR:
        {
            const char *q1 = i_addr(e, a[0]), *q2 = ex(e, a[2]), *q3 = ex(e, a[1]);
            return i_fmt(e, "memset((void *)%s, (int)(%s), (size_t)(%s))", q1, q2, q3);
        }
    case B_REALLOCMEM:
        {
            const char *q1 = i_addr(e, a[0]), *q2 = ex(e, a[1]);
            return i_fmt(e, "np_reallocmem((void **)%s, (intptr_t)(%s))", q1, q2);
        }
    case B_ASSERT:
        {
            const char *q1 = ex(e, a[0]), *q2 = n->nargs == 2 ? ex(e, a[1]) : "NULL";
            return i_fmt(e, "((%s) ? (void)0 : np_assert_failed(%s))", q1, q2);
        }
    case B_FILLWORD:
        {
            const char *q1 = i_addr(e, a[0]), *q2 = ex(e, a[1]), *q3 = ex(e, a[2]);
            return i_fmt(e, "np_fillword((void *)%s, (intptr_t)(%s), (uint16_t)(%s))", q1, q2, q3);
        }
    case B_FILLDWORD:
        {
            const char *q1 = i_addr(e, a[0]), *q2 = ex(e, a[1]), *q3 = ex(e, a[2]);
            return i_fmt(e, "np_filldword((void *)%s, (intptr_t)(%s), (uint32_t)(%s))", q1, q2, q3);
        }
    case B_MOVE:
        {
            const char *q1 = i_addr(e, a[1]), *q2, *q3;
            if (a[0]->k == E_STRCHAR && a[0]->a->ty->k == T_STR)
            {
                /* Move(S[1], ...) from a string: its bytes read, the string not made its own (a constant's
                   copy would be no one's) */
                const char *s1 = exb(e, a[0]->a), *s2 = ex(e, a[0]->b);
                q2 = i_fmt(e, "(np_s2pchar(%s) + (%s) - 1)", s1, s2);
            }
            else
                q2 = i_addressable(a[0]) ? i_addr(e, a[0]) : ex(e, a[0]);
            q3 = ex(e, a[2]);
            return i_fmt(e, "memmove((void *)%s, (const void *)%s, (size_t)(%s))", q1, q2, q3);
        }
    case B_INCLUDE:
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]);
            return i_fmt(e, "np_set_incl(&%s, (int64_t)(%s))", q1, q2);
        }
    case B_EXCLUDE:
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]);
            return i_fmt(e, "np_set_excl(&%s, (int64_t)(%s))", q1, q2);
        }
    case B_LO:
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)(uint64_t)(%s))", q1, q2);
        }
    case B_HI:
        {
            const char *q1 = ctype(e, n->ty), *q2 = ex(e, a[0]);
            return i_fmt(e, "((%s)((uint64_t)(%s) >> %d))", q1, q2, n->ty->size * 8);
        }
    case B_SWAP:
        if (t0->size == 2)
        {
            const char *q1 = ctype(e, t0), *q2 = ex(e, a[0]), *q3 = ex(e, a[0]);
            return i_fmt(e, "((%s)((((%s) & 0xFF) << 8) | (((%s) >> 8) & 0xFF)))", q1, q2, q3);
        }
        if (t0->size == 4)
        {
            const char *q1 = ctype(e, t0), *q2 = ex(e, a[0]), *q3 = ex(e, a[0]);
            return i_fmt(e, "((%s)((((uint32_t)(%s) & 0xFFFF) << 16) | (((uint32_t)(%s) >> 16) & 0xFFFF)))", q1, q2, q3);
        }
        if (t0->size == 8)
        {
            const char *q1 = ctype(e, t0), *q2 = ex(e, a[0]), *q3 = ex(e, a[0]);
            return i_fmt(e, "((%s)(((uint64_t)(%s) << 32) | ((uint64_t)(%s) >> 32)))", q1, q2, q3);
        }
        return ex(e, a[0]);
    case B_STRINGOFCHAR:
        if (n->ty->k == T_SSTR)
        {
            const char *tn = i_temp(e, e->np->t_sstr);
            {
                const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]);
                return i_fmt(e, "(np_ss_ofchar(%s, 255, (uint8_t)(%s), %s), %s)", tn, q1, q2, tn);
            }
        }
        {
            const char *q1 = ex(e, a[0]), *q2 = ex(e, a[1]);
            return i_fmt(e, "np_stringofchar((uint8_t)(%s), %s)", q1, q2);
        }
    default:
        np_error(e->np, n->pos, "internal: built-in %d not written", n->op);
        return "0";
    }
}

/*---------------------------------------------------------------------------*/
/* Statements */

static void i_block_list(E *e, Buf *b, Node *n)
{
    int i;
    if (n == NULL)
        return;
    if (n->k == S_BLOCK)
    {
        for (i = 0; i < n->nargs; i++)
            st(e, b, n->args[i]);
    }
    else
        st(e, b, n);
}

/*---------------------------------------------------------------------------*/

static void i_case_label(E *e, Buf *b, Node *l)
{
    if (l->k == E_RANGE)
        buf_printf(b, "case %s ... %s: ", i_intlit(e, l->a->v.i, NULL), i_intlit(e, l->b->v.i, NULL));
    else
        buf_printf(b, "case %s: ", i_intlit(e, l->v.i, NULL));
}

/*---------------------------------------------------------------------------*/

static void i_case(E *e, Buf *b, Node *n)
{
    int i, j;
    if (type_ordinal(n->a->ty))
    {
        i_ind(e, b);
        buf_printf(b, "switch ((int64_t)(%s))\n", ex(e, n->a));
        i_ind(e, b);
        buf_add(b, "{\n");
        for (i = 0; i < n->narms; i++)
        {
            CaseArm *arm = &n->arms[i];
            i_ind(e, b);
            for (j = 0; j < arm->nlabels; j++)
                i_case_label(e, b, arm->labels[j]);
            buf_add(b, "\n");
            e->indent++;
            i_block_list(e, b, arm->body);
            i_ind(e, b);
            buf_add(b, "break;\n");
            e->indent--;
        }
        i_ind(e, b);
        buf_add(b, "default:\n");
        e->indent++;
        i_block_list(e, b, n->elsepart);
        i_ind(e, b);
        buf_add(b, "break;\n");
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        return;
    }
    /* strings: one test after another */
    {
        Type *st0 = n->a->ty;
        const char *tn = i_temp(e, st0->k == T_SSTR ? e->np->t_sstr : e->np->t_str);
        i_ind(e, b);
        if (st0->k == T_SSTR)
            buf_printf(b, "np_ss_set(%s, 255, %s);\n", tn, ex(e, n->a));
        else
            buf_printf(b, "gx_sset(&%s, %s);\n", tn, exb(e, n->a));
        for (i = 0; i < n->narms; i++)
        {
            CaseArm *arm = &n->arms[i];
            i_ind(e, b);
            buf_add(b, i == 0 ? "if (" : "else if (");
            for (j = 0; j < arm->nlabels; j++)
            {
                Node *l = arm->labels[j];
                int r, nr = l->k == E_RANGE ? 2 : 1;
                if (j > 0)
                    buf_add(b, " || ");
                if (nr == 2)
                    buf_add(b, "(");
                /* a value: equal; a range: from its low bound to its high one */
                for (r = 0; r < nr; r++)
                {
                    Node *lc = nr == 1 ? l : r == 0 ? l->a : l->b;
                    const char *op = nr == 1 ? "==" : r == 0 ? ">=" : "<=";
                    char *lv;
                    if (lc->v.k == V_STR)
                        lv = i_cstring(e, lc->v.s, lc->v.slen);
                    else
                    {
                        char c = (char)lc->v.i;
                        lv = i_cstring(e, &c, 1);
                    }
                    if (r > 0)
                        buf_add(b, " && ");
                    if (st0->k == T_SSTR)
                        buf_printf(b, "np_ss_cmp(%s, (const uint8_t *)%s) %s 0", tn, i_fmt(e, "\"\\%03o\" %s", lc->v.k == V_STR ? lc->v.slen : 1, lv), op);
                    else
                        buf_printf(b, "np_scmp(%s, %s) %s 0", tn, lc->v.k == V_STR ? i_strlit(e, lc->v.s, lc->v.slen) : i_strlit(e, lv + 1, 1), op);
                }
                if (nr == 2)
                    buf_add(b, ")");
            }
            buf_add(b, ")\n");
            i_ind(e, b);
            buf_add(b, "{\n");
            e->indent++;
            i_block_list(e, b, arm->body);
            e->indent--;
            i_ind(e, b);
            buf_add(b, "}\n");
        }
        if (n->elsepart != NULL)
        {
            i_ind(e, b);
            buf_add(b, n->narms ? "else\n" : "\n");
            i_ind(e, b);
            buf_add(b, "{\n");
            e->indent++;
            i_block_list(e, b, n->elsepart);
            e->indent--;
            i_ind(e, b);
            buf_add(b, "}\n");
        }
    }
}

/*---------------------------------------------------------------------------*/
/* Leaving blocks: Exit, Break and Continue out of try blocks and handlers */

static void i_jpush(E *e, int kind, int loop, int no, Node *fin)
{
    Jump *j = ar_alloc(e->np, sizeof(Jump));
    j->kind = kind;
    j->loop = loop;
    j->no = no;
    j->fin = fin;
    vec_push(e->np, &e->jumps, j);
}

/*---------------------------------------------------------------------------*/

/* The code that leaves every block up to loop toloop (-1: all, for Exit) */
static void i_leave(E *e, Buf *b, int toloop)
{
    int i;
    for (i = e->jumps.n - 1; i >= 0; i--)
    {
        Jump *j = e->jumps.p[i];
        if (j->kind == 0)
        {
            if (toloop >= 0 && j->loop == toloop)
                return;
            continue;
        }
        i_ind(e, b);
        if (j->kind == 1)
            buf_printf(b, "np_untry(&np_h%d.f);\n", j->no);
        else if (j->kind == 2)
        {
            /* the finally part runs on the way out */
            int saved = e->jumps.n;
            buf_printf(b, "np_untry(&np_h%d.f);\n", j->no);
            e->jumps.n = i;
            i_block_list(e, b, j->fin);
            e->jumps.n = saved;
        }
        else
            buf_printf(b, "np_cleanup_pop(&np_he%d);\n", j->no), i_ind(e, b), buf_printf(b, "np_exc_free(np_e%d);\n", j->no);
    }
}

/*---------------------------------------------------------------------------*/

static void i_try(E *e, Buf *b, Node *n)
{
    int no = ++e->ntries;
    int h = n->withno;
    int i;
    i_ind(e, b);
    buf_add(b, "{\n");
    e->indent++;
    i_ind(e, b);
    buf_printf(b, "NPHandler np_h%d;\n", no);
    if (n->op == 1)
    {
        i_ind(e, b);
        buf_printf(b, "void *volatile np_x%d = NULL;\n", no);
    }
    i_ind(e, b);
    buf_printf(b, "if (np_try(&np_h%d) == 0)\n", no);
    i_ind(e, b);
    buf_add(b, "{\n");
    e->indent++;
    i_jpush(e, n->op == 1 ? 2 : 1, 0, no, n->c);
    i_block_list(e, b, n->b);
    e->jumps.n--;
    i_ind(e, b);
    buf_printf(b, "np_untry(&np_h%d.f);\n", no);
    e->indent--;
    i_ind(e, b);
    buf_add(b, "}\n");
    if (n->op == 1)
    {
        /* finally: on the way out, normal or not; then the exception goes on */
        i_ind(e, b);
        buf_printf(b, "else\n");
        i_ind(e, b);
        buf_printf(b, "    np_x%d = np_exc_take();\n", no);
        i_block_list(e, b, n->c);
        i_ind(e, b);
        buf_printf(b, "if (np_x%d != NULL)\n", no);
        i_ind(e, b);
        buf_printf(b, "    np_raise(np_x%d);\n", no);
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        return;
    }
    /* except: the handler that fits, the exception freed after it */
    i_ind(e, b);
    buf_add(b, "else\n");
    i_ind(e, b);
    buf_add(b, "{\n");
    e->indent++;
    i_ind(e, b);
    buf_printf(b, "void *np_e%d = np_exc_take();\n", h);
    i_ind(e, b);
    buf_printf(b, "NPFrame np_he%d;\n", h);
    i_ind(e, b);
    buf_printf(b, "NPSlot np_hs%d = {(void *)&np_e%d, np_exc_slot};\n", h, h);
    i_ind(e, b);
    buf_printf(b, "np_cleanup_push(&np_he%d, &np_hs%d, 1);\n", h, h);
    i_jpush(e, 3, 0, h, NULL);
    for (i = 0; i < n->nargs; i++)
    {
        Node *on = n->args[i];
        i_ind(e, b);
        buf_printf(b, "%sif (np_is(np_e%d, &%s))\n", i ? "else " : "", h, i_tablename(e, on->ty));
        (void)i_classdef(e, on->ty);
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        if (on->sym != NULL)
        {
            i_ind(e, b);
            buf_printf(b, "%s = (%s)np_e%d;\n", i_varplace(e, on->sym), ctype(e, on->ty), h);
            /* the handler need not use it */
            i_ind(e, b);
            buf_printf(b, "(void)%s;\n", i_varplace(e, on->sym));
        }
        i_block_list(e, b, on->a);
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
    }
    if (n->nargs > 0 && n->elsepart == NULL)
    {
        /* no handler fits: on to the next try */
        i_ind(e, b);
        buf_printf(b, "else\n");
        i_ind(e, b);
        buf_printf(b, "    ({ void *np_r = np_e%d; np_e%d = NULL; np_raise(np_r); });\n", h, h);
    }
    else if (n->elsepart != NULL)
    {
        if (n->nargs > 0)
        {
            i_ind(e, b);
            buf_add(b, "else\n");
        }
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        i_block_list(e, b, n->elsepart);
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
    }
    e->jumps.n--;
    i_ind(e, b);
    buf_printf(b, "np_cleanup_pop(&np_he%d);\n", h);
    i_ind(e, b);
    buf_printf(b, "np_exc_free(np_e%d);\n", h);
    e->indent--;
    i_ind(e, b);
    buf_add(b, "}\n");
    e->indent--;
    i_ind(e, b);
    buf_add(b, "}\n");
}

/*---------------------------------------------------------------------------*/

static void st(E *e, Buf *b, Node *n)
{
    if (n == NULL)
        return;
    if (n->k != S_BLOCK && n->k != S_EMPTY)
        i_line(e, b, n->pos);
    switch (n->k)
    {
    case S_EMPTY:
        return;
    case S_ASSIGN:
        i_assign(e, b, n->a, n->b);
        return;
    case S_CALL:
    {
        char *v = ex(e, n->a);
        i_ind(e, b);
        if (i_owned(n->a))
            buf_printf(b, "(void)%s;\n", i_hold(e, n->a->ty, v));
        else
            buf_printf(b, "(void)%s;\n", v);
        return;
    }
    case S_BLOCK:
    {
        int i;
        for (i = 0; i < n->nargs; i++)
            st(e, b, n->args[i]);
        return;
    }
    case S_IF:
        i_ind(e, b);
        buf_printf(b, "if (%s)\n", ex(e, n->a));
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        i_block_list(e, b, n->b);
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        if (n->c != NULL)
        {
            i_ind(e, b);
            buf_add(b, "else\n");
            i_ind(e, b);
            buf_add(b, "{\n");
            e->indent++;
            i_block_list(e, b, n->c);
            e->indent--;
            i_ind(e, b);
            buf_add(b, "}\n");
        }
        return;
    case S_WHILE:
        i_ind(e, b);
        buf_printf(b, "while (%s)\n", ex(e, n->a));
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        i_jpush(e, 0, n->loop, 0, NULL);
        i_block_list(e, b, n->b);
        e->jumps.n--;
        i_ind(e, b);
        buf_printf(b, "np_cont%d:;\n", n->loop);
        e->indent--;
        i_ind(e, b);
        buf_printf(b, "}\n");
        i_ind(e, b);
        buf_printf(b, "np_brk%d:;\n", n->loop);
        return;
    case S_REPEAT:
        i_ind(e, b);
        buf_add(b, "do\n");
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        i_jpush(e, 0, n->loop, 0, NULL);
        i_block_list(e, b, n->b);
        e->jumps.n--;
        i_ind(e, b);
        buf_printf(b, "np_cont%d:;\n", n->loop);
        e->indent--;
        i_ind(e, b);
        buf_printf(b, "} while (!(%s));\n", ex(e, n->a));
        i_ind(e, b);
        buf_printf(b, "np_brk%d:;\n", n->loop);
        return;
    case S_LOOP:
        i_ind(e, b);
        buf_add(b, "for (;;)\n");
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        i_jpush(e, 0, n->loop, 0, NULL);
        i_block_list(e, b, n->b);
        e->jumps.n--;
        i_ind(e, b);
        buf_printf(b, "np_cont%d:;\n", n->loop);
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        i_ind(e, b);
        buf_printf(b, "np_brk%d:;\n", n->loop);
        return;
    case S_FOR:
    {
        Type *t = n->a->ty;
        const char *ct = ctype(e, t);
        char *v = ex(e, n->a);
        i_ind(e, b);
        buf_printf(b, "{\n");
        e->indent++;
        i_ind(e, b);
        {
            const char *q1 = ex(e, n->b), *q2 = ex(e, n->c);
            buf_printf(b, "%s np_lo%d = %s, np_hi%d = %s;\n", ct, n->loop, q1, n->loop, q2);
        }
        i_ind(e, b);
        buf_printf(b, "if (np_lo%d %s np_hi%d)\n", n->loop, n->down ? ">=" : "<=", n->loop);
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        i_ind(e, b);
        buf_printf(b, "%s = np_lo%d;\n", v, n->loop);
        i_ind(e, b);
        buf_add(b, "for (;;)\n");
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        i_jpush(e, 0, n->loop, 0, NULL);
        i_block_list(e, b, n->d);
        e->jumps.n--;
        i_ind(e, b);
        buf_printf(b, "np_cont%d:;\n", n->loop);
        i_ind(e, b);
        buf_printf(b, "if (%s == np_hi%d)\n", v, n->loop);
        i_ind(e, b);
        buf_add(b, "    break;\n");
        i_ind(e, b);
        buf_printf(b, "%s = (%s)(%s %s 1);\n", v, ct, v, n->down ? "-" : "+");
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        i_ind(e, b);
        buf_printf(b, "np_brk%d:;\n", n->loop);
        return;
    }
    case S_CASE:
        i_case(e, b, n);
        return;
    case S_WITH:
    {
        int i;
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        for (i = 0; i < n->nargs; i++)
        {
            Node *w = n->args[i];
            i_ind(e, b);
            if (w->ty->k == T_CLASS)
            {
                const char *q1 = ctype(e, w->ty), *q2 = exb(e, w->a);
                buf_printf(b, "%s _w%d = %s;\n", q1, w->withno, q2);
            }
            else if (!w->a->lvalue)
            {
                /* a record value (a function's): a copy for the statement */
                {
                    const char *q1 = ctype(e, w->ty), *q2 = ex(e, w->a);
                    buf_printf(b, "%s _w%dv = %s;\n", q1, w->withno, q2);
                }
                i_ind(e, b);
                buf_printf(b, "%s *_w%d = &_w%dv;\n", ctype(e, w->ty), w->withno, w->withno);
            }
            else
            {
                const char *q1 = ctype(e, w->ty), *q2 = i_addr(e, w->a);
                buf_printf(b, "%s *_w%d = %s;\n", q1, w->withno, q2);
            }
        }
        i_block_list(e, b, n->b);
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        return;
    }
    case S_GOTO:
        if (n->sym != NULL)
        {
            i_ind(e, b);
            buf_printf(b, "goto %s;\n", n->sym->cname);
        }
        return;
    case S_LABEL:
        if (n->sym != NULL)
        {
            i_ind(e, b);
            buf_printf(b, "%s:;\n", n->sym->cname);
        }
        st(e, b, n->a);
        return;
    case S_EXIT:
        if (n->a != NULL && e->proc != NULL && e->proc->resultvar != NULL)
        {
            Node lhs;
            memset(&lhs, 0, sizeof(lhs));
            lhs.k = E_VAR;
            lhs.sym = e->proc->resultvar;
            lhs.ty = e->proc->result;
            lhs.lvalue = 1;
            lhs.temp = -1;
            i_assign(e, b, &lhs, n->a);
        }
        i_leave(e, b, -1);
        i_ind(e, b);
        buf_add(b, "goto np_exit;\n");
        return;
    case S_BREAK:
        i_leave(e, b, n->loop);
        i_ind(e, b);
        buf_printf(b, "goto np_brk%d;\n", n->loop);
        return;
    case S_CONTINUE:
        i_leave(e, b, n->loop);
        i_ind(e, b);
        buf_printf(b, "goto np_cont%d;\n", n->loop);
        return;
    case S_EXITIF:
        i_ind(e, b);
        buf_printf(b, "if (%s)\n", ex(e, n->a));
        i_ind(e, b);
        buf_add(b, "{\n");
        e->indent++;
        i_leave(e, b, n->loop);
        i_ind(e, b);
        buf_printf(b, "goto np_brk%d;\n", n->loop);
        e->indent--;
        i_ind(e, b);
        buf_add(b, "}\n");
        return;
    case S_TRY:
        i_try(e, b, n);
        return;
    case S_RAISE:
        i_ind(e, b);
        if (n->a != NULL)
        {
            const char *q1 = exb(e, n->a), *q2 = n->b != NULL ? ex(e, n->b) : "NULL";
            buf_printf(b, "np_raise_at((void *)(%s), (void *)(%s));\n", q1, q2);
        }
        else
            buf_printf(b, "({ void *np_r = np_e%d; np_e%d = NULL; np_raise(np_r); });\n", n->withno, n->withno);
        return;
    default:
        np_error(e->np, n->pos, "internal: statement %d", n->k);
        return;
    }
}

/*---------------------------------------------------------------------------*/
/* Routines */

static int i_needs_ref(const Sym *s)
{
    return s->k == SK_PARAM && s->pmode == PM_VALUE && (s->ty->k == T_STR || s->ty->k == T_DYN || s->ty->k == T_INTF || (i_valmanaged(s->ty)));
}

/*---------------------------------------------------------------------------*/

/* The C parameter list */
static char *i_params(E *e, Proc *pr, int named)
{
    Buf b = {0};
    char *r;
    int i;
    if (pr->ofclass != NULL)
    {
        /* Self first: an object's address, a class's object, a class method's class */
        Type *c = pr->ofclass->helperfor != NULL ? pr->ofclass->helperfor : pr->ofclass;
        const char *cn = c->k == T_CLASS || c->k == T_OBJECT || c->k == T_INTF ? i_classname(e, c) : ctype(e, c);
        const char *sc = c->k == T_CLASS || c->k == T_INTF ? (c->k == T_INTF && pr->ofclass->helperfor == NULL ? "void *" : ctype(e, c)) : i_fmt(e, "%s *", cn);
        if (pr->isclassmethod && pr->ofclass->k == T_RECORD)
            c = pr->ofclass;
        if (pr->isclassmethod && c->k == T_RECORD)
            ; /* a record's class method: no Self */
        else if (pr->isclassmethod)
            buf_printf(&b, "const NPClass *%s", named ? "Self" : "");
        else if (pr->isctor && c->k == T_CLASS)
            buf_printf(&b, "const NPClass *%s, %s%s", named ? "_cls" : "", sc, named ? "Self" : "");
        else if (pr->isctor)
            buf_printf(&b, "%s%s, const NPClass *%s", sc, named ? "Self" : "", named ? "_vmt" : "");
        else if (pr->isdtor && c->k == T_CLASS)
            buf_printf(&b, "%s%s, int %s", sc, named ? "Self" : "", named ? "_free" : "");
        else
            buf_printf(&b, "%s%s", sc, named ? "Self" : "");
    }
    if (pr->level > 0)
        buf_printf(&b, "%sstruct np_F_%s *%s", b.len ? ", " : "", pr->parent->cname, named ? "_up" : "");
    if (pr->result != NULL && pr->result->k == T_SSTR)
    {
        if (b.len)
            buf_add(&b, ", ");
        buf_printf(&b, "uint8_t *%s", named ? "Result" : "");
    }
    for (i = 0; i < pr->nparams; i++)
    {
        Param *pa = &pr->params[i];
        Type *t = pa->ty;
        /* (named 2: np_a0 ... -- an abstract method's, which has no parameters' symbols) */
        const char *nm = named == 2 ? i_fmt(e, "np_a%d", i) : named && pr->psyms != NULL ? pr->psyms[i]->cname : "";
        if (b.len)
            buf_add(&b, ", ");
        if (t->k == T_OPEN)
            buf_printf(&b, "%s %s, intptr_t %s%s", ctype(e, t), nm, nm, named && nm[0] != '\0' ? "__high" : "");
        else if (t->k == T_UNTYPED)
            buf_printf(&b, "void *%s", nm);
        else if (t->k == T_SSTR)
        {
            if (pa->mode == PM_VAR || pa->mode == PM_OUT)
                buf_printf(&b, "uint8_t *%s", nm);
            else if (pa->mode == PM_CONST)
                buf_printf(&b, "const uint8_t *%s", nm);
            else
                buf_printf(&b, "const uint8_t *%s%s", nm, named && nm[0] != '\0' ? "__in" : "");
        }
        else if (pa->mode == PM_VAR || pa->mode == PM_OUT || (pa->byref && pr->external))
            buf_printf(&b, "%s *%s", ctype(e, t), nm);
        else
            buf_printf(&b, "%s %s%s", ctype(e, t), e->volparams ? "volatile " : "", nm);
    }
    if (b.len == 0)
        buf_add(&b, "void");
    r = ar_strdup(e->np, b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

static const char *i_rettype(E *e, Proc *pr)
{
    if (pr->isctor && pr->ofclass != NULL)
        return pr->ofclass->k == T_CLASS ? ctype(e, pr->ofclass) : "int";
    if (pr->result == NULL || pr->result->k == T_SSTR)
        return "void";
    return ctype(e, pr->result);
}

/*---------------------------------------------------------------------------*/

/*
 * A record's constructor as a value: TRec.Create(...) is <cname>_new(...), which
 * makes a record of zeros, runs the constructor on it and gives it back
 */
static void i_recctor(E *e, Buf *b, Proc *pr, int body)
{
    Type *c = pr->ofclass;
    const char *rt = ctype(e, c);
    const char *ps;
    Buf args = {0};
    int i;
    pr->ofclass = NULL;
    ps = i_params(e, pr, 1);
    pr->ofclass = c;
    if (!body)
    {
        buf_printf(b, "%s %s_new(%s);\n", rt, pr->cname, ps);
        return;
    }
    buf_add(&args, "&np_r");
    for (i = 0; i < pr->nparams; i++)
    {
        const char *nm = pr->psyms[i]->cname;
        Type *t = pr->params[i].ty;
        if (t->k == T_OPEN)
            buf_printf(&args, ", %s, %s__high", nm, nm);
        else if (t->k == T_SSTR && pr->params[i].mode == PM_VALUE)
            buf_printf(&args, ", %s__in", nm);
        else
            buf_printf(&args, ", %s", nm);
    }
    buf_printf(b, "%s %s_new(%s)\n{\n    %s np_r;\n    memset((void *)&np_r, 0, sizeof(np_r));\n    %s(%s);\n    return np_r;\n}\n\n", rt, pr->cname, ps, rt, pr->cname, args.p);
    buf_free(&args);
}

/*---------------------------------------------------------------------------*/

/*
 * A TOS call by its number -- ST and Personal Pascal's GEMDOS(n), BIOS(n), XBIOS(n), Free Pascal's
 * syscall 1/13/14 n -- written here, inline: GemX's libtos's __gemdos, __bios or __xbios with the
 * function's number, then its arguments as longs in their order (six at most for GEMDOS, five
 * for BIOS and XBIOS). Arguments that are not ordinals or addresses, or too many: it answers
 * EINVFN (-32), the call TOS has not.
 */
static void i_trapcall(E *e, Buf *b, Proc *pr)
{
    static const char *const entry[] = {"", "__gemdos", "__bios", "__xbios"};
    int most = pr->trap == 1 ? 6 : 5, ok = pr->nparams <= most && pr->ofclass == NULL && pr->level == 0, i;
    Proc tmp = *pr;
    Sym **ps = ar_alloc(e->np, sizeof(Sym *) * (size_t)(pr->nparams + 1));
    Buf args = {0}, decl = {0};
    const char *rt, *plist;
    Type *r = pr->result;
    for (i = 0; i < pr->nparams; i++)
    {
        Sym *s = ar_alloc(e->np, sizeof(Sym));
        Param *pa = &pr->params[i];
        TKind k = pa->ty->k;
        s->cname = i_fmt(e, "a%d", i + 1);
        ps[i] = s;
        if (pa->mode == PM_VAR || pa->mode == PM_OUT || k == T_UNTYPED || k == T_INT || k == T_BOOL || k == T_CHAR || k == T_WCHAR || k == T_ENUM || k == T_PTR || k == T_NIL || k == T_CLASS || k == T_PROC)
            buf_printf(&args, ", (long)(intptr_t)a%d", i + 1);
        else
            ok = 0;
    }
    for (; i < most; i++)
        buf_add(&args, ", 0L");
    tmp.psyms = ps;
    plist = i_params(e, &tmp, 1);
    rt = i_rettype(e, &tmp);
    if (r != NULL && !(r->k == T_INT || r->k == T_BOOL || r->k == T_CHAR || r->k == T_WCHAR || r->k == T_ENUM || r->k == T_PTR || r->k == T_CLASS))
        ok = 0;
    buf_printf(&decl, "#ifndef NP_TRAP_%s\n#define NP_TRAP_%s\nstatic inline %s %s(%s)\n{\n", pr->cname, pr->cname, rt, pr->cname, plist);
    for (i = 0; i < pr->nparams && !ok; i++)
        buf_printf(&decl, "    (void)a%d;\n", i + 1);
    if (!ok)
        buf_printf(&decl, "    %s\n", r != NULL ? i_fmt(e, "return (%s)-32;", rt) : "");
    else
    {
        buf_printf(&decl, "    extern long %s(long%s);\n", entry[pr->trap], pr->trap == 1 ? ", long, long, long, long, long, long" : ", long, long, long, long, long");
        if (r == NULL)
            buf_printf(&decl, "    %s((long)%d%s);\n", entry[pr->trap], pr->trapno, args.p);
        else
            buf_printf(&decl, "    return (%s)(intptr_t)%s((long)%d%s);\n", rt, entry[pr->trap], pr->trapno, args.p);
    }
    buf_add(&decl, "}\n#endif\n");
    buf_add(b, decl.p);
    buf_free(&decl);
    buf_free(&args);
}

/*
 * Pure Pascal's object files, {$L file.o}: a resource made into an object by Pure's tools (a
 * 32-byte header, $4EFA then the size at 4, the bytes, then the symbol's name, its length first).
 * An external routine of that name is those bytes here: a writable array (the program takes its
 * address and the AES fixes it in place: ObjectGEM's InitResource(@ZeitResource, nil)). 1: done.
 */
static int i_linked(E *e, Buf *b, Proc *pr)
{
    Unit *u = e->u;
    const char *slash = NULL, *c;
    size_t nlen = strlen(pr->cname); /* an external routine's C name is its Pascal name */
    int i;
    for (c = u->path; *c != '\0'; c++)
        if (*c == '/' || *c == '\\')
            slash = c;
    for (i = 0; i < u->linkobjs.n; i++)
    {
        const char *f = u->linkobjs.p[i];
        int variant;
        /* beside the unit, then in the search folders (-I, -F), as written, in capitals, in small letters */
        for (variant = 0; variant < 3 * (1 + e->np->dirs.n + e->np->tpdirs.n); variant++)
        {
            char path[1024], name[512];
            size_t k, n = 0;
            int where = variant / 3, cs = variant % 3;
            FILE *fp;
            uint8_t *d;
            for (k = 0; f[k] != '\0' && k + 1 < sizeof(name); k++)
                name[k] = (char)(cs == 1 ? toupper((unsigned char)f[k]) : cs == 2 ? tolower((unsigned char)f[k]) : f[k]);
            name[k] = '\0';
            if (where == 0)
                snprintf(path, sizeof(path), "%.*s%s", slash != NULL ? (int)(slash - u->path + 1) : 0, u->path, name);
            else
            {
                const char *dir = where - 1 < e->np->dirs.n ? (const char *)e->np->dirs.p[where - 1] : (const char *)e->np->tpdirs.p[where - 1 - e->np->dirs.n];
                snprintf(path, sizeof(path), "%s/%s", dir, name);
            }
            fp = fopen(path, "rb");
            if (fp == NULL)
                continue;
            fseek(fp, 0, SEEK_END);
            n = (size_t)ftell(fp);
            fseek(fp, 0, SEEK_SET);
            d = malloc(n ? n : 1);
            if (d != NULL && fread(d, 1, n, fp) == n && n >= 32 && d[0] == 0x4E && d[1] == 0xFA)
            {
                size_t size = ((size_t)d[4] << 24) | ((size_t)d[5] << 16) | ((size_t)d[6] << 8) | d[7], at;
                for (at = 32 + size; size > 0 && at + 1 + nlen <= n; at++)
                {
                    size_t j;
                    if (d[at] != nlen)
                        continue;
                    for (j = 0; j < nlen && tolower(d[at + 1 + j]) == tolower((unsigned char)pr->cname[j]); j++)
                        ;
                    if (j == nlen && 32 + size <= n)
                    {
                        /* an Atari resource, for a 64-bit target: in its GEM's layout (rscconv.c) */
                        const uint8_t *bytes = d + 32;
                        uint8_t *conv = NULL;
                        size_t cn = 0;
                        int ptr64 = 0, q;
                        for (q = 0; q < e->np->defines.n; q++)
                            ptr64 |= strcmp((const char *)e->np->defines.p[q], "cpu64") == 0;
                        if (ptr64 && np_rsc_native(bytes, size, &conv, &cn))
                        {
                            bytes = conv;
                            size = cn;
                        }
                        buf_printf(b, "#ifndef NP_OBJ_%s\n#define NP_OBJ_%s\n/* %s's %s%s */\nstatic uint8_t %s[%u] __attribute__((aligned(16))) = {", pr->cname, pr->cname, f, pr->cname,
                                   conv != NULL ? ", a resource in the 64-bit layout" : "", pr->cname, (unsigned)size);
                        for (j = 0; j < size; j++)
                            buf_printf(b, "%s%u", j % 24 == 0 ? (j ? ",\n    " : "\n    ") : ", ", bytes[j]);
                        buf_add(b, "};\n#endif\n");
                        free(conv);
                        free(d);
                        fclose(fp);
                        return 1;
                    }
                }
            }
            free(d);
            fclose(fp);
            break;
        }
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* A library's name as a linker takes it: "user32.dll", 'libfoo.so.6', "libz.a", "winspool.drv" -> user32, foo, z, winspool */
static char *i_libname(E *e, const char *lib)
{
    const char *s = lib, *q;
    char *r, *d;
    for (q = lib; *q; q++)
        if (*q == '/' || *q == '\\')
            s = q + 1;
    if (strncmp(s, "lib", 3) == 0 && s[3] != '\0')
        s += 3;
    r = ar_strdup(e->np, s);
    for (d = r; *d; d++)
        if (strncmp(d, ".so", 3) == 0 || np_eq(d, ".dll") || np_eq(d, ".a") || np_eq(d, ".drv") || np_eq(d, ".dylib"))
        {
            *d = '\0';
            break;
        }
    return r;
}

/* Windows' libraries there is an import library for (the programs' toolchain's); another DLL is loaded at the first call */
static int i_winlib(const char *n)
{
    static const char *const libs[] = {
        "advapi32", "avicap32", "avifil32", "avrt", "bcrypt", "cabinet", "cfgmgr32", "comctl32", "comdlg32", "credui", "crypt32", "cryptui", "d2d1",
        "d3d11", "d3d12", "d3d9", "dbghelp", "dhcpcsvc", "dnsapi", "dsound", "dwmapi", "dwrite", "dxgi", "gdi32", "gdiplus", "glu32", "hid",
        "imagehlp", "imm32", "iphlpapi", "kernel32", "mf", "mfplat", "mpr", "msacm32", "msi", "msimg32", "msvfw32", "mswsock", "ncrypt", "netapi32",
        "normaliz", "ole32", "oleacc", "oleaut32", "oledlg", "opengl32", "pdh", "powrprof", "propsys", "psapi", "rasapi32", "rpcrt4", "secur32",
        "setupapi", "shcore", "shell32", "shlwapi", "tapi32", "urlmon", "user32", "userenv", "usp10", "uxtheme", "version", "wevtapi", "winhttp",
        "wininet", "winmm", "winscard", "winspool", "wintrust", "winusb", "wlanapi", "wldap32", "ws2_32", "wsock32", "wtsapi32",
    };
    size_t i;
    for (i = 0; i < sizeof(libs) / sizeof(libs[0]); i++)
        if (np_eq(libs[i], n))
            return 1;
    return 0;
}

/* The object asks the linker for the library: Windows' linker by a directive, ELF's by .deplibs */
static void i_linklib(E *e, Buf *b, const char *lib)
{
    char *n = i_libname(e, lib), *g, *d;
    static const char *const libc[] = {"c", "m", "pthread", "dl", "rt", "util", "gcc"};
    size_t i;
    int own = 0;
    for (d = n; *d; d++)
        if (*d == '"' || (unsigned char)*d <= ' ')
            return;
    g = ar_strdup(e->np, n);
    for (d = g; *d; d++)
        if (!isalnum((unsigned char)*d))
            *d = '_';
    for (i = 0; i < sizeof(libc) / sizeof(libc[0]); i++)
        own |= strcmp(libc[i], n) == 0;
    if (own)
        return;
    for (d = n; i_winlib(n) && *d; d++)
        *d = (char)tolower((unsigned char)*d);
    buf_printf(b, "#ifndef NP_LIB_%s\n#define NP_LIB_%s\n#if defined(_WIN32)\nNP_LINKLIB(\"%s\")\n#elif defined(__ELF__) && !defined(__m68k__)\n#pragma comment(lib, \"%s\")\n#endif\n#endif\n", g, g, n, n);
}

/* external 'lib' name 'x' (Windows' API, a shared library's): the unit's own C name for it, so that several
 * declarations of one routine and C's own headers do not meet, and the library's for the linker.  A DLL that
 * the linker has no import library for is loaded at the first call. */
static void i_extlibproto(E *e, Buf *b, Proc *pr)
{
    const char *cn = pr->extname != NULL ? pr->extname : pr->sym->name, *rt = i_rettype(e, pr);
    char *n = i_libname(e, pr->extlib);
    int known = i_winlib(n), i;
    if (!known || pr->extindex != 0)
    {
        buf_printf(b, "#if defined(_WIN32)\nstatic __attribute__((unused)) %s %s(%s)\n{\n    static %s (*np_x)(%s);\n    if (np_x == NULL)\n        *(void **)&np_x = np_extproc(%s, %s, %d);\n    %snp_x(",
                   rt, pr->cname, i_params(e, pr, 2), rt, i_params(e, pr, 0), i_cstring(e, pr->extlib, (int)strlen(pr->extlib)), i_cstring(e, cn, (int)strlen(cn)), pr->extindex,
                   strcmp(rt, "void") == 0 ? "" : "return ");
        for (i = 0; i < pr->nparams; i++)
            buf_printf(b, pr->params[i].ty->k == T_OPEN ? "%snp_a%d, np_a%d__high" : "%snp_a%d", i > 0 ? ", " : "", i, i);
        buf_add(b, ");\n}\n#else\n");
    }
    i_linklib(e, b, pr->extlib);
    buf_printf(b, "extern %s %s(%s) __asm__(NP_ULP %s);\n", rt, pr->cname, i_params(e, pr, 1), i_cstring(e, cn, (int)strlen(cn)));
    if (!known || pr->extindex != 0)
        buf_add(b, "#endif\n");
}

/*---------------------------------------------------------------------------*/

static void i_proto(E *e, Buf *b, Proc *pr)
{
    if (pr->trap != 0)
    {
        i_trapcall(e, b, pr);
        return;
    }
    if (pr->external && pr->extlib == NULL && pr->extname == NULL && e->u->linkobjs.n > 0 && i_linked(e, b, pr))
        return;
    if (pr->isrecctor)
        i_recctor(e, b, pr, 0);
    if (pr->external && pr->extlib == NULL)
    {
        buf_printf(b, "extern %s %s(%s);\n", i_rettype(e, pr), pr->cname, i_params(e, pr, 1));
        return;
    }
    if (pr->external)
    {
        i_extlibproto(e, b, pr);
        return;
    }
    buf_printf(b, "%s%s %s(%s);\n", pr->level > 0 ? "static " : "", i_rettype(e, pr), pr->cname, i_params(e, pr, 1));
}

/*---------------------------------------------------------------------------*/

static void i_procs_of(E *e, Vec *list, Vec *out)
{
    int i;
    for (i = 0; i < list->n; i++)
    {
        Proc *pr = list->p[i];
        vec_push(e->np, out, pr);
        i_procs_of(e, &pr->nested, out);
    }
}

/*---------------------------------------------------------------------------*/

/* The frame of a routine with nested routines: its parameters, locals, result */
static void i_frame_struct(E *e, Buf *b, Proc *pr)
{
    int i;
    buf_printf(b, "struct np_F_%s\n{\n", pr->cname);
    if (pr->heapframe)
        buf_add(b, "    NPHFrame _h;\n");
    if (pr->level > 0)
        buf_printf(b, "    struct np_F_%s *_up;\n", pr->parent->cname);
    if (pr->selfsym != NULL)
    {
        Type *c = pr->ofclass;
        if (c->helperfor != NULL)
            c = c->helperfor;
        if (pr->isclassmethod)
            buf_add(b, "    const NPClass *Self;\n");
        else if (c->k == T_OBJECT)
            buf_printf(b, "    %s *Self;\n", i_classname(e, c));
        else if (c->k != T_CLASS && c->k != T_INTF)
            buf_printf(b, "    %s *Self;\n", ctype(e, c));
        else
            buf_printf(b, "    %sSelf;\n", ctype(e, c));
    }
    for (i = 0; i < pr->nparams; i++)
    {
        Sym *s = pr->psyms[i];
        Type *t = s->ty;
        if (t->k == T_OPEN)
            buf_printf(b, "    %s %s;\n    intptr_t %s__high;\n", ctype(e, t), s->cname, s->cname);
        else if (t->k == T_UNTYPED)
            buf_printf(b, "    void *%s;\n", s->cname);
        else if (t->k == T_SSTR)
        {
            if (s->pmode == PM_VALUE)
                buf_printf(b, "    uint8_t %s[%d];\n", s->cname, t->sslen + 1);
            else
                buf_printf(b, "    uint8_t *%s;\n", s->cname);
        }
        else if (s->pmode == PM_VAR || s->pmode == PM_OUT)
            buf_printf(b, "    %s *%s;\n", ctype(e, t), s->cname);
        else
            buf_printf(b, "    %s;\n", i_decl(e, t, s->cname));
    }
    for (i = 0; i < pr->locals.n; i++)
    {
        Sym *s = pr->locals.p[i];
        if (s->typedconst || s->init != NULL || s->absolute || s->isextern)
            continue;
        buf_printf(b, "    %s;\n", i_decl(e, s->ty, s->cname));
    }
    if (pr->result != NULL && pr->result->k != T_SSTR)
        buf_printf(b, "    %s;\n", i_decl(e, pr->result, "Result"));
    if (pr->result != NULL && pr->result->k == T_SSTR)
        buf_add(b, "    uint8_t *Result;\n");
    buf_add(b, "    char np_pad_;\n};\n\n");
}

/*---------------------------------------------------------------------------*/

static void i_fini_place(E *e, Buf *b, Type *t, const char *place)
{
    if (t->k == T_STR)
        buf_printf(b, "    gx_sfree(&%s);\n", place);
    else if (t->k == T_INTF)
        buf_printf(b, "    np_ifree(&%s);\n", place);
    else if (t->k == T_DYN)
        buf_printf(b, "    np_dfree((void **)&%s, sizeof(*%s), %s);\n", place, place, i_elops(e, t->base));
    else if (i_valmanaged(t))
        buf_printf(b, "    %s__fini(&%s);\n", ctype(e, t), place);
}

/*---------------------------------------------------------------------------*/

/* Does the block hold a try (so the routine's locals must be volatile: setjmp)? */
static int i_has_try(Node *n)
{
    int i;
    if (n == NULL)
        return 0;
    if (n->k == S_TRY)
        return 1;
    /* Break and Continue point back at their loop */
    if (n->k < S_EMPTY || n->k == S_BREAK || n->k == S_CONTINUE || n->k == S_GOTO)
        return 0;
    if (i_has_try(n->a) || i_has_try(n->b) || i_has_try(n->c) || i_has_try(n->d) || i_has_try(n->elsepart))
        return 1;
    for (i = 0; i < n->nargs; i++)
    {
        if (n->args[i] != NULL && n->args[i]->k >= S_EMPTY && i_has_try(n->args[i]))
            return 1;
    }
    for (i = 0; i < n->narms; i++)
    {
        if (i_has_try(n->arms[i].body))
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* The function that releases a value of type t at a void * (for cleanup frames), or NULL */
static const char *i_slotfini(E *e, Type *t)
{
    int i;
    if (t->k == T_STR)
        return "np_fini_s";
    if (t->k == T_INTF)
        return "np_ifini";
    if (t->k == T_DYN)
    {
        const char *name = i_fmt(e, "np_dfini_%d", t->id);
        for (i = 0; i < e->dfinis.n; i++)
        {
            if (e->dfinis.p[i] == t)
                return name;
        }
        vec_push(e->np, &e->dfinis, t);
        {
            const char *q1 = ctype(e, t), *q2 = i_elops(e, t->base);
            buf_printf(&e->lits, "static NP_UNUSED void %s(void *p) { np_dfree((void **)p, sizeof(**(%s *)p), %s); }\n", name, q1, q2);
        }
        return name;
    }
    if (i_valmanaged(t))
        return i_fmt(e, "%s__elfini", ctype(e, t));
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* The cleanup frame of a routine: what it releases if an exception passes through */
static void i_slots(E *e, Buf *out, Vec *places, Vec *finis)
{
    int i;
    if (places->n == 0)
        return;
    buf_printf(out, "    NPSlot np_slots[%d] = {", places->n);
    for (i = 0; i < places->n; i++)
        buf_printf(out, "%s{(void *)&%s, %s}", i ? ", " : "", (char *)places->p[i], (char *)finis->p[i]);
    buf_printf(out, "};\n    NPFrame np_cf;\n    np_cleanup_push(&np_cf, np_slots, %d);\n", places->n);
}

/*---------------------------------------------------------------------------*/

static void i_slot_add(E *e, Vec *places, Vec *finis, Type *t, const char *place)
{
    const char *f = i_slotfini(e, t);
    if (f == NULL)
        return;
    vec_push(e->np, places, (void *)place);
    vec_push(e->np, finis, (void *)f);
}

/*---------------------------------------------------------------------------*/

static void i_routine(E *e, Buf *out, Proc *pr)
{
    Buf body = {0};
    Proc *saved = e->proc;
    Vec savedtemps = e->temps;
    Vec places = {0}, finis = {0};
    int i, vol, ntries = e->ntries;
    const char *v;
    const char *fp = pr->hasframe ? "_f." : "";
    Type *cls = pr->ofclass;
    int ctor = pr->isctor && cls != NULL, dtor = pr->isdtor && cls != NULL;
    if (pr->external || !pr->defined)
        return;
    e->proc = pr;
    memset(&e->temps, 0, sizeof(e->temps));
    e->jumps.n = 0;
    e->ntries = 0;
    e->indent = 1;
    i_block_list(e, &body, pr->body);
    e->indent = 0;
    /* setjmp: what the routine changes inside a try must be in memory when the exception comes.  "volatile" goes after
     * the type: before it, a pointer's (a class's) declaration would make volatile what it points at, not the pointer */
    vol = i_has_try(pr->body);
    v = vol ? "volatile " : "";

    /* closures this routine makes: their Invoke and tables first */
    if (e->pre.len > 0)
    {
        buf_add(out, e->pre.p);
        buf_free(&e->pre);
        memset(&e->pre, 0, sizeof(e->pre));
    }
    if (pr->heapframe)
    {
        /* the frame on the heap: what it holds released when its last closure goes */
        buf_printf(out, "static void np_FF_%s(void *np_p)\n{\n    struct np_F_%s *_fp = np_p;\n    (void)_fp;\n", pr->cname, pr->cname);
        for (i = 0; i < pr->nparams; i++)
        {
            Sym *s = pr->psyms[i];
            if (i_needs_ref(s))
                i_fini_place(e, out, s->ty, i_fmt(e, "_fp->%s", s->cname));
        }
        for (i = 0; i < pr->locals.n; i++)
        {
            Sym *s = pr->locals.p[i];
            if (s->typedconst || s->init != NULL || s->absolute || s->isextern)
                continue;
            i_fini_place(e, out, s->ty, i_fmt(e, "_fp->%s", s->cname));
        }
        if (pr->result != NULL && pr->result->k != T_SSTR)
            i_fini_place(e, out, pr->result, "_fp->Result");
        if (pr->level > 0)
            buf_add(out, "    np_hframe_release(_fp->_up);\n");
        buf_add(out, "}\n\n");
    }
    e->volparams = vol && !pr->hasframe;
    buf_printf(out, "%s%s %s(%s)\n{\n", pr->level > 0 ? "static " : "", i_rettype(e, pr), pr->cname, i_params(e, pr, 1));
    e->volparams = 0;
    if (ctor && cls->k == T_OBJECT)
        buf_add(out, "    int np_ok = 1;\n");
    if (ctor && cls->k == T_CLASS)
    {
        /* called on the class: the object is made here */
        buf_add(out, "    if (_cls != NULL)\n        Self = np_newobj(_cls);\n");
    }
    if (dtor && cls->k == T_CLASS)
    {
        /* the outermost destructor: BeforeDestruction (TObject's slot 2) first */
        buf_add(out, "    if (_free && Self != NULL)\n        ((void (*)(void *))((NPObj *)Self)->_class->vm[2])(Self);\n");
    }
    if (ctor && cls->k == T_OBJECT && cls->hasvmt)
        buf_add(out, "    if (_vmt != NULL)\n        Self->_vmt = _vmt;\n");
    if (pr->hasframe)
    {
        if (pr->heapframe)
        {
            buf_printf(out, "    struct np_F_%s *_fp = (struct np_F_%s *)np_hframe_new(sizeof(struct np_F_%s), np_FF_%s);\n#define _f (*_fp)\n", pr->cname, pr->cname, pr->cname, pr->cname);
            if (pr->level > 0)
                buf_add(out, "    _f._up = np_hframe_ref(_up);\n");
        }
        else
        {
            buf_printf(out, "    %sstruct np_F_%s _f;\n    memset((void *)&_f, 0, sizeof(_f));\n", v, pr->cname);
            if (pr->level > 0)
                buf_add(out, "    _f._up = _up;\n");
        }
        if (pr->selfsym != NULL)
            buf_add(out, "    _f.Self = Self;\n");
        for (i = 0; i < pr->nparams; i++)
        {
            Sym *s = pr->psyms[i];
            if (s->ty->k == T_OPEN)
                buf_printf(out, "    _f.%s = %s;\n    _f.%s__high = %s__high;\n", s->cname, s->cname, s->cname, s->cname);
            else if (s->ty->k == T_SSTR && s->pmode == PM_VALUE)
                buf_printf(out, "    np_ss_set((uint8_t *)_f.%s, %d, %s__in);\n", s->cname, s->ty->sslen, s->cname);
            else
                buf_printf(out, "    _f.%s = %s;\n", s->cname, s->cname);
        }
        if (pr->result != NULL && pr->result->k == T_SSTR)
            buf_add(out, "    _f.Result = Result;\n");
    }
    else
    {
        for (i = 0; i < pr->nparams; i++)
        {
            Sym *s = pr->psyms[i];
            if (s->ty->k == T_SSTR && s->pmode == PM_VALUE)
                buf_printf(out, "    %suint8_t %s[%d];\n    np_ss_set((uint8_t *)%s, %d, %s__in);\n", v, s->cname, s->ty->sslen + 1, s->cname, s->ty->sslen, s->cname);
        }
        for (i = 0; i < pr->locals.n; i++)
        {
            Sym *s = pr->locals.p[i];
            if (s->typedconst || s->init != NULL || s->absolute || s->isextern)
                continue;
            if (s->ty->k == T_SSTR)
                buf_printf(out, "    %suint8_t %s[%d] = {0};\n", v, s->cname, s->ty->sslen + 1);
            else if (s->ty->k == T_RECORD || s->ty->k == T_ARRAY || s->ty->k == T_SET || s->ty->k == T_TEXT || s->ty->k == T_FILE || s->ty->k == T_OBJECT || s->ty->k == T_INTF ||
                     (s->ty->k == T_PROC && s->ty->ofobject))
                buf_printf(out, "    %s;\n    memset((void *)&%s, 0, sizeof(%s));\n", i_decl(e, s->ty, i_fmt(e, "%s%s", v, s->cname)), s->cname, s->cname);
            else
                buf_printf(out, "    %s = 0;\n", i_decl(e, s->ty, i_fmt(e, "%s%s", v, s->cname)));
        }
        if (pr->result != NULL && pr->result->k != T_SSTR)
        {
            Type *rt = pr->result;
            if (rt->k == T_RECORD || rt->k == T_ARRAY || rt->k == T_SET || rt->k == T_OBJECT || rt->k == T_INTF || (rt->k == T_PROC && rt->ofobject))
                buf_printf(out, "    %s;\n    memset((void *)&Result, 0, sizeof(Result));\n", i_decl(e, rt, i_fmt(e, "%sResult", v)));
            else
                buf_printf(out, "    %s = 0;\n", i_decl(e, rt, i_fmt(e, "%sResult", v)));
        }
    }
    if (pr->result != NULL && pr->result->k == T_SSTR)
        buf_add(out, "    Result[0] = 0;\n");
    /* value parameters that hold references: the routine's own */
    for (i = 0; i < pr->nparams; i++)
    {
        Sym *s = pr->psyms[i];
        if (i_needs_ref(s))
        {
            const char *place = pr->hasframe ? i_fmt(e, "_f.%s", s->cname) : s->cname;
            if (s->ty->k == T_STR)
                buf_printf(out, "    (void)gx_sref(%s);\n", place);
            else if (s->ty->k == T_INTF)
                buf_printf(out, "    np_iaddref(%s);\n", place);
            else if (s->ty->k == T_DYN)
                buf_printf(out, "    (void)np_dref(%s);\n", place);
            else
                buf_printf(out, "    %s__ref(&%s);\n", ctype(e, s->ty), place);
        }
    }
    i_temp_decls(e, out, vol);
    /* if an exception passes: the constructor's object freed, the managed values released */
    if (ctor && cls->k == T_CLASS)
        buf_printf(out, "    NPSlot np_cs = {(void *)&%sSelf, np_ctor_cleanup};\n    NPFrame np_cc;\n    if (_cls != NULL)\n        np_cleanup_push(&np_cc, &np_cs, 1);\n", fp);
    for (i = 0; i < pr->nparams && !pr->heapframe; i++)
    {
        Sym *s = pr->psyms[i];
        if (i_needs_ref(s))
            i_slot_add(e, &places, &finis, s->ty, i_fmt(e, "%s%s", fp, s->cname));
    }
    for (i = 0; i < pr->locals.n && !pr->heapframe; i++)
    {
        Sym *s = pr->locals.p[i];
        if (s->typedconst || s->init != NULL || s->absolute || s->isextern)
            continue;
        i_slot_add(e, &places, &finis, s->ty, i_fmt(e, "%s%s", fp, s->cname));
    }
    if (pr->result != NULL && pr->result->k != T_SSTR && !pr->heapframe)
        i_slot_add(e, &places, &finis, pr->result, i_fmt(e, "%sResult", fp));
    if (pr->heapframe)
    {
        /* an exception leaving: the frame released (its closures may keep it) */
        vec_push(e->np, &places, (void *)"_fp");
        vec_push(e->np, &finis, (void *)"np_hframe_slot");
    }
    for (i = 0; i < e->temps.n; i++)
        i_slot_add(e, &places, &finis, e->temps.p[i], i_fmt(e, "_t%d", i + 1));
    i_slots(e, out, &places, &finis);
    /* out parameters of records with management operators: released, emptied and started again (Free Pascal's) */
    for (i = 0; i < pr->nparams; i++)
    {
        Sym *s = pr->psyms[i];
        if (s->pmode != PM_OUT || !i_hasmops(s->ty))
            continue;
        {
            const char *pl = i_fmt(e, "%s%s", pr->heapframe ? "_fp->" : fp, s->cname), *ct = ctype(e, s->ty);
            buf_printf(out, "    %s__fini(%s);\n    memset(%s, 0, sizeof(%s));\n", ct, pl, pl, ct);
            if (i_hasinit(s->ty))
                buf_printf(out, "    %s__init(%s);\n", ct, pl);
        }
    }
    /* locals whose records have Initialize operators: started */
    for (i = 0; i < pr->locals.n; i++)
    {
        Sym *s = pr->locals.p[i];
        if (s->typedconst || s->init != NULL || s->absolute || s->isextern || !i_hasinit(s->ty))
            continue;
        buf_printf(out, "    %s__init(&%s%s);\n", ctype(e, s->ty), pr->heapframe ? "_fp->" : fp, s->cname);
    }
    buf_add(out, body.p != NULL ? body.p : "");
    buf_add(out, "np_exit:;\n");
    if (places.n > 0)
        buf_add(out, "    np_cleanup_pop(&np_cf);\n");
    if (ctor && cls->k == T_CLASS)
        buf_add(out, "    if (_cls != NULL)\n        np_cleanup_pop(&np_cc);\n");
    i_temp_finis(e, out);
    for (i = 0; i < pr->nparams && !pr->heapframe; i++)
    {
        Sym *s = pr->psyms[i];
        if (i_needs_ref(s))
            i_fini_place(e, out, s->ty, pr->hasframe ? i_fmt(e, "_f.%s", s->cname) : s->cname);
    }
    for (i = 0; i < pr->locals.n && !pr->heapframe; i++)
    {
        Sym *s = pr->locals.p[i];
        if (s->typedconst || s->init != NULL || s->absolute || s->isextern)
            continue;
        i_fini_place(e, out, s->ty, pr->hasframe ? i_fmt(e, "_f.%s", s->cname) : s->cname);
    }
    if (dtor && cls->k == T_CLASS)
        buf_add(out, "    if (_free)\n        np_freeobj(Self);\n");
    if (ctor && cls->k == T_CLASS)
    {
        /* the outermost constructor: AfterConstruction (TObject's slot 1) last */
        const char *sf = pr->heapframe ? "_f.Self" : i_fmt(e, "%sSelf", fp);
        buf_printf(out, "    if (_cls != NULL)\n        ((void (*)(void *))((NPObj *)%s)->_class->vm[1])(%s);\n", sf, sf);
    }
    if (pr->heapframe)
    {
        /* the frame released (its closures may keep it): what the routine gives back taken out first */
        if (ctor && cls->k == T_CLASS)
            buf_printf(out, "    {\n        %s np_ret = _f.Self;\n        np_hframe_release(_fp);\n        return np_ret;\n    }\n", ctype(e, cls));
        else if (ctor)
            buf_add(out, "    np_hframe_release(_fp);\n    return np_ok;\n");
        else if (pr->result != NULL && pr->result->k != T_SSTR)
            buf_printf(out, "    {\n        %s;\n        memcpy((void *)&np_ret, (void *)&_f.Result, sizeof(np_ret));\n        memset((void *)&_f.Result, 0, sizeof(np_ret));\n        np_hframe_release(_fp);\n        return np_ret;\n    }\n", i_decl(e, pr->result, "np_ret"));
        else
            buf_add(out, "    np_hframe_release(_fp);\n");
        buf_add(out, "#undef _f\n");
    }
    else if (ctor && cls->k == T_CLASS)
        buf_printf(out, "    return %sSelf;\n", fp);
    else if (ctor)
        buf_add(out, "    return np_ok;\n");
    else if (pr->result != NULL && pr->result->k != T_SSTR)
        buf_printf(out, "    return %s;\n", pr->hasframe ? "_f.Result" : "Result");
    buf_add(out, "}\n\n");
    if (pr->isrecctor)
        i_recctor(e, out, pr, 1);
    buf_free(&body);
    e->proc = saved;
    e->temps = savedtemps;
    e->ntries = ntries;
    (void)ntries;
}

/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/* Initial values */

static char *i_init(E *e, Node *n, Type *t)
{
    Buf b = {0};
    char *r;
    int i;
    if (n == NULL)
        return "{0}";
    if (n->k == E_AGG)
    {
        if (t->k == T_ARRAY && t->ebits > 0)
        {
            /* a bitpacked array's constants: their bits in its bytes (a little-endian bit string) */
            uint8_t *bytes = calloc((size_t)(t->size > 0 ? t->size : 1), 1);
            for (i = 0; i < n->nargs; i++)
            {
                uint64_t v = n->args[i] != NULL && n->args[i]->k == E_CONST ? (uint64_t)n->args[i]->v.i : 0;
                int64_t bit = (int64_t)i * t->ebits;
                int k;
                for (k = 0; k < t->ebits; k++, bit++)
                {
                    if ((v >> k) & 1)
                        bytes[bit >> 3] |= (uint8_t)(1u << (bit & 7));
                }
            }
            buf_add(&b, "{{");
            for (i = 0; i < t->size; i++)
                buf_printf(&b, "%s%u", i ? ", " : "", (unsigned)bytes[i]);
            buf_add(&b, "}}");
            free(bytes);
        }
        else if (t->k == T_ARRAY)
        {
            buf_add(&b, "{{");
            for (i = 0; i < n->nargs; i++)
                buf_printf(&b, "%s%s", i ? ", " : "", i_init(e, n->args[i], t->base));
            buf_add(&b, "}}");
        }
        else
        {
            Sym **fl = t->k == T_OBJECT ? (Sym **)t->allfields.p : t->fields;
            buf_add(&b, "{");
            for (i = 0; i < n->nargs; i++)
            {
                if (n->args[i] == NULL)
                    continue;
                buf_printf(&b, "%s.%s = %s", b.len > 1 ? ", " : "", i_cname_of(e, fl[i]->name), i_init(e, n->args[i], fl[i]->ty));
            }
            buf_add(&b, "}");
        }
        r = ar_strdup(e->np, b.p);
        buf_free(&b);
        return r;
    }
    if (t->k == T_SSTR)
    {
        /* "\003abc" */
        const char *s = n->v.k == V_STR ? n->v.s : "";
        int len = n->v.k == V_STR ? n->v.slen : 0;
        char one;
        if (n->v.k == V_INT)
        {
            one = (char)n->v.i;
            s = &one;
            len = 1;
        }
        buf_printf(&b, "\"\\%03o\" ", len);
        i_cbytes(&b, s, len);
        r = ar_strdup(e->np, b.p);
        buf_free(&b);
        return r;
    }
    if (t->k == T_STR)
    {
        if (n->v.k == V_STR)
            return i_strlitcp(e, n->v.s, n->v.slen, t->cp);
        if (n->v.k == V_INT)
        {
            char c = (char)n->v.i;
            return i_strlit(e, &c, 1);
        }
        return "NULL";
    }
    if (n->k == E_ADDR)
        return i_fmt(e, "(void *)&%s", n->a->sym->cname);
    if (n->k == E_PROCREF)
        return i_fmt(e, "(%s)%s", ctype(e, t), n->sym->proc->cname);
    while (n->k == E_CONV && n->a != NULL && n->a->k == E_BUILTIN)
        n = n->a;
    if (n->k == E_BUILTIN && (n->op == B_TYPEOF || n->op == B_OFS))
        return ex(e, n); /* a VMT's address (Objects' VmtLink: Ofs(TypeOf(TObj)^)) */
    /* a Single's: the constant converted (1.0 / 3.0 as a Single) */
    if (n->k == E_CONV && n->a != NULL && n->a->k == E_CONST && t->k == T_REAL)
        n = n->a;
    if (n->k == E_CONST)
    {
        if (t->k == T_REAL && n->v.k == V_INT)
            return i_reallit(e, (double)n->v.i);
        if (i_pwchar(t) && n->v.k == V_STR)
            return i_wstring(e, n->v.s, n->v.slen);
        if (i_pchar(t) && n->v.k == V_STR)
            return i_fmt(e, "(uint8_t *)%s", i_cstring(e, n->v.s, n->v.slen));
        if (n->v.k == V_SET)
        {
            buf_add(&b, "{{");
            for (i = 0; i < 32; i++)
                buf_printf(&b, "%s%u", i ? "," : "", n->v.set[i]);
            buf_add(&b, "}}");
            r = ar_strdup(e->np, b.p);
            buf_free(&b);
            return r;
        }
        return i_const(e, n);
    }
    return "0";
}

/*---------------------------------------------------------------------------*/
/* An interface's info (name, parent), declared once beside the types */
static void i_intfinfo(E *e, Type *t)
{
    const char *c = i_classname(e, t);
    if (t->emitted)
        return;
    t->emitted = 1;
    if (t->parent != NULL)
        i_intfinfo(e, t->parent);
    buf_printf(e->types, "extern const NPIntfInfo %s__info;\n", c);
}

/*---------------------------------------------------------------------------*/

static void i_intf_closure(E *e, Vec *out, Type *it)
{
    int i;
    for (; it != NULL; it = it->parent)
    {
        for (i = 0; i < out->n; i++)
        {
            if (out->p[i] == it)
                break;
        }
        if (i == out->n)
            vec_push(e->np, out, it);
    }
}

/*---------------------------------------------------------------------------*/

/* An abstract method's place in a table: a function of its own signature that raises run-time error 211 (not
   np_abstract itself: WebAssembly traps a call through a pointer of another signature, A11); written once */
static const char *i_abstract(E *e, Buf *b, Proc *m)
{
    buf_printf(b, "#ifndef NP_ABS_%s\n#define NP_ABS_%s\nstatic %s %s__abstract(%s)\n{\n    np_abstract();\n}\n#endif\n",
               m->cname, m->cname, i_rettype(e, m), m->cname, i_params(e, m, 2));
    return i_fmt(e, "%s__abstract", m->cname);
}

/* A class's tables for every interface it (or an ancestor) implements, its own methods in them; the list's name, or NULL */
static const char *i_itables(E *e, Buf *b, Type *t)
{
    Vec all = {0};
    Type *c;
    int i, j;
    const char *cn = i_classname(e, t);
    for (c = t; c != NULL; c = c->parent)
    {
        for (i = 0; i < c->intfs.n; i++)
            i_intf_closure(e, &all, c->intfs.p[i]);
    }
    if (all.n == 0)
        return NULL;
    for (i = 0; i < all.n; i++)
    {
        Type *it = all.p[i];
        i_intfinfo(e, it);
        for (j = 0; j < it->vmethods.n; j++)
        {
            Proc *m = class_intf_method(t, it->vmethods.p[j]);
            if (m != NULL && m->isabstract)
                i_abstract(e, b, m);
        }
        buf_printf(b, "static void *const %s__I%d[%d] = {", cn, i, it->vmethods.n > 0 ? it->vmethods.n : 1);
        for (j = 0; j < it->vmethods.n; j++)
        {
            Proc *m = class_intf_method(t, it->vmethods.p[j]);
            buf_printf(b, "%s(void *)%s", j ? ", " : "", m == NULL ? "np_abstract" : m->isabstract ? i_fmt(e, "%s__abstract", m->cname) : m->cname);
        }
        if (it->vmethods.n == 0)
            buf_add(b, "NULL");
        buf_add(b, "};\n");
    }
    buf_printf(b, "static const NPIntfEntry %s__intfs[] = {", cn);
    for (i = 0; i < all.n; i++)
        buf_printf(b, "{&%s__info, %s__I%d}, ", i_classname(e, all.p[i]), cn, i);
    buf_add(b, "{NULL, NULL}};\n");
    return i_fmt(e, "%s__intfs", cn);
}

/*---------------------------------------------------------------------------*/

/* A class's table: its parent's, its name, its size, its virtual methods, what frees its fields */
/* A class's published methods and fields (TObject.MethodAddress, MethodName, FieldAddress):
   their names, a method's code, a field's place; NULL when it has none */
static const char *i_published(E *e, Buf *b, Type *t, const char *c)
{
    Sym *s, *o, **all;
    Buf rows = {0};
    const char *r;
    int n = 0;
    if (t->members == NULL)
        return NULL;
    /* in the order they are declared (the scope's list has the last one first): np_methodat's, a test class's tests */
    for (s = t->members->first; s != NULL; s = s->next)
        n += s->visibility == 3;
    all = ar_alloc(e->np, sizeof(Sym *) * (size_t)(n + 1));
    for (s = t->members->first, r = NULL; s != NULL; s = s->next)
    {
        if (s->visibility == 3)
            all[--n] = s;
    }
    for (; (s = all[n]) != NULL; n++)
    {
        if (s->k == SK_PROC)
        {
            for (o = s; o != NULL; o = o->overload)
            {
                if (o->k == SK_PROC && o->proc != NULL && o->proc->ofclass == t && !o->proc->isabstract)
                    buf_printf(&rows, "    {\"%s\", (void *)%s, 0},\n", o->name, o->proc->cname);
            }
        }
        else if (s->k == SK_FIELD)
            buf_printf(&rows, "    {\"%s\", NULL, (intptr_t)offsetof(%s, %s)},\n", s->name, c, i_fieldname(e, s));
    }
    if (rows.p == NULL)
        return NULL;
    buf_printf(b, "static const NPPublished %s__pub[] = {\n%s    {NULL, NULL, 0}\n};\n\n", c, rows.p);
    r = i_fmt(e, "%s__pub", c);
    buf_free(&rows);
    return r;
}

/* A class's message methods (TObject.Dispatch, DispatchStr), NULL when it has none */
static const char *i_messages(E *e, Buf *b, Type *t, const char *c)
{
    Sym *s, *o;
    Buf rows = {0};
    if (t->members == NULL)
        return NULL;
    for (s = t->members->first; s != NULL; s = s->next)
    {
        for (o = s; o != NULL && s->k == SK_PROC; o = o->overload)
        {
            if (o->k != SK_PROC || o->proc == NULL || o->proc->ofclass != t || o->proc->ismsg == 0)
                continue;
            if (o->proc->ismsg == 1)
                buf_printf(&rows, "    {%lldLL, NULL, ", (long long)o->proc->msgid);
            else
            {
                const char *q;
                buf_add(&rows, "    {0, \"");
                for (q = o->proc->msgstr; *q != 0; q++)
                    buf_printf(&rows, (*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == ' ' ? "%c" : "\\%03o", (unsigned char)*q);
                buf_add(&rows, "\", ");
            }
            /* a virtual one through the object's own table: a descendant may override it */
            if (o->proc->vslot >= 0)
                buf_printf(&rows, "NULL, %d},\n", o->proc->vslot);
            else
                buf_printf(&rows, "(void *)%s, -1},\n", o->proc->cname);
        }
    }
    if (rows.p == NULL)
        return NULL;
    buf_printf(b, "static const NPMessage %s__msg[] = {\n%s    {0, NULL, NULL, -1}\n};\n\n", c, rows.p);
    buf_free(&rows);
    return i_fmt(e, "%s__msg", c);
}

static void i_classtable(E *e, Buf *b, Type *t)
{
    const char *c = i_classdef(e, t);
    int i;
    if (t->k == T_OBJECT && i_managed(t))
        buf_printf(b, "static void %s__tfini(void *p) { %s__fini((%s *)p); }\n\n", c, c, c);
    else if (t->managed && t->k == T_CLASS)
    {
        Type *lv;
        buf_printf(b, "static void %s__fini(void *p)\n{\n    %s *o = p;\n", c, c);
        for (lv = t; lv != NULL; lv = lv->parent)
        for (i = lv->parent != NULL ? lv->parent->allfields.n : 0; i < lv->allfields.n; i++)
        {
            Sym *f = lv->allfields.p[i];
            Type *ft = f->ty;
            const char *fn = i_fieldname(e, f);
            if (ft->k == T_STR)
                buf_printf(b, "    gx_sfree(&o->%s);\n", fn);
            else if (ft->k == T_INTF)
                buf_printf(b, "    np_ifree(&o->%s);\n", fn);
            else if (ft->k == T_DYN)
                buf_printf(b, "    np_dfree((void **)&o->%s, sizeof(*o->%s), %s);\n", fn, fn, i_elops(e, ft->base));
            else if (i_valmanaged(ft))
                buf_printf(b, "    %s__fini(&o->%s);\n", ctype(e, ft), fn);
        }
        buf_add(b, "}\n\n");
    }
    {
        int any = 0;
        for (i = 0; i < t->allfields.n && t->k == T_CLASS; i++)
            any |= i_hasinit(((Sym *)t->allfields.p[i])->ty);
        if (any)
        {
            buf_printf(b, "static void %s__init(void *p)\n{\n    %s *o = p;\n", c, c);
            for (i = 0; i < t->allfields.n; i++)
            {
                Sym *f = t->allfields.p[i];
                if (i_hasinit(f->ty))
                    buf_printf(b, "    %s__init(&o->%s);\n", ctype(e, f->ty), i_fieldname(e, f));
            }
            buf_add(b, "}\n\n");
        }
    }
    for (i = 0; i < t->vmethods.n; i++)
    {
        Proc *m = t->vmethods.p[i];
        if (m->isabstract)
            i_abstract(e, b, m);
    }
    buf_printf(b, "static void *const %s__vm[%d] = {", c, t->vmethods.n > 0 ? t->vmethods.n : 1);
    for (i = 0; i < t->vmethods.n; i++)
    {
        Proc *m = t->vmethods.p[i];
        buf_printf(b, "%s(void *)%s", i ? ", " : "", m->isabstract ? i_fmt(e, "%s__abstract", m->cname) : m->cname);
    }
    if (t->vmethods.n == 0)
        buf_add(b, "NULL");
    buf_add(b, "};\n");
    {
        const char *intfs = t->k == T_CLASS ? i_itables(e, b, t) : NULL;
        const char *pub = t->k == T_CLASS ? i_published(e, b, t, c) : NULL;
        const char *msg = t->k == T_CLASS ? i_messages(e, b, t, c) : NULL;
        int any = 0;
        for (i = 0; i < t->allfields.n; i++)
            any |= i_hasinit(((Sym *)t->allfields.p[i])->ty);
        buf_printf(b, "const NPClass %s = {%s, \"%s\", sizeof(%s), %s__vm, %s, %s, %s, %s, %s, %s};\n\n", i_tablename(e, t),
                   t->parent != NULL ? i_fmt(e, "&%s", i_tablename(e, t->parent)) : "NULL",
                   t->tsym != NULL ? (t->tsym->rtname != NULL ? t->tsym->rtname : t->tsym->name) : "", c, c,
                   t->k == T_OBJECT ? (i_managed(t) ? i_fmt(e, "%s__tfini", c) : "NULL") : t->managed ? i_fmt(e, "%s__fini", c) : "NULL",
                   intfs != NULL ? intfs : "NULL", t->k == T_CLASS ? i_rtti(e, t) : "NULL",
                   pub != NULL ? pub : "NULL", any && t->k == T_CLASS ? i_fmt(e, "%s__init", c) : "NULL", msg != NULL ? msg : "NULL");
    }
}

/*---------------------------------------------------------------------------*/

/* An init part, the program's body, a fini part: temporaries in a cleanup frame, volatile when it has a try */
static void i_mainfn(E *e, Buf *code, const char *sig, Buf *body, Node *block)
{
    Vec places = {0}, finis = {0};
    int i, vol = i_has_try(block);
    buf_printf(code, "%s\n{\n", sig);
    i_temp_decls(e, code, vol);
    for (i = 0; i < e->temps.n; i++)
        i_slot_add(e, &places, &finis, e->temps.p[i], i_fmt(e, "_t%d", i + 1));
    i_slots(e, code, &places, &finis);
    buf_add(code, body->p != NULL ? body->p : "");
    buf_add(code, "np_exit:;\n");
    if (places.n > 0)
        buf_add(code, "    np_cleanup_pop(&np_cf);\n");
    i_temp_finis(e, code);
}

/*---------------------------------------------------------------------------*/
/* Units */

/*---------------------------------------------------------------------------*/
/* Run-time type information: TypeInfo(T), a class's ClassInfo; TypInfo reads it (rtl/typinfo.pas
   has the layout: Free Pascal's, packed). One file, nprtti.c, holds every type's, made last */

/* t's number among the types nprtti.c has */
static int i_rtti_id(NPascal *np, Type *t)
{
    if (t->rttiid == 0)
    {
        vec_push(np, &np->rttis, t);
        t->rttiid = np->rttis.n;
    }
    return t->rttiid;
}

/* t's run-time type information as a pointer, declared in this unit's C */
static const char *i_rtti(E *e, Type *t)
{
    int id = i_rtti_id(e->np, t), i;
    for (i = 0; i < e->rttiseen.n; i++)
    {
        if ((intptr_t)e->rttiseen.p[i] == id)
            break;
    }
    if (i == e->rttiseen.n)
    {
        vec_push(e->np, &e->rttiseen, (void *)(intptr_t)id);
        buf_printf(&e->rttidecl, "extern const unsigned char np_RTTI_%d[];\n", id);
    }
    return i_fmt(e, "((const void *)np_RTTI_%d)", id);
}

/* A packed C struct made field by field, and its initializer.  (A12) On Atari TOS a pointer at an odd place is one
   its loader cannot relocate (a TOS program's relocations are at even addresses): there each pointer is 0 in the
   initializer and stored when the program starts (fix: np_rtti_fix's lines; the 68020's moves are unaligned) */
typedef struct _rttibuild_t
{
    Buf fields, init;
    int n;
    Buf *fix;   /* (TOS) where the pointers' stores go, else NULL */
    int id;
} RB;

static void rb_field(RB *r, const char *ctype, const char *suffix, const char *value)
{
    buf_printf(&r->fields, "    %s f%d%s;\n", ctype, r->n++, suffix);
    buf_printf(&r->init, "%s%s", r->init.len ? ", " : "", value);
}

static void rb_int(RB *r, const char *ctype, int64_t v)
{
    char t[40];
    if (v == INT64_MIN)
        snprintf(t, sizeof(t), "(-9223372036854775807LL - 1)");
    else
        snprintf(t, sizeof(t), "%lldLL", (long long)v);
    rb_field(r, ctype, "", t);
}

static void rb_ptr(RB *r, const char *value)
{
    if (r->fix != NULL && value != NULL && strcmp(value, "0") != 0)
    {
        buf_printf(r->fix, "    np_RTTI_%d.f%d = %s;\n", r->id, r->n, value);
        value = NULL;
    }
    rb_field(r, "const void *", "", value != NULL ? value : "0");
}

/* (A12) the target is Atari TOS's: tos-m68k */
static int i_tos(NPascal *np)
{
    int i;
    for (i = 0; i < np->defines.n; i++)
    {
        if (np_eq(np->defines.p[i], "TOS"))
            return 1;
    }
    return 0;
}

static void rb_bytes(RB *r, const unsigned char *s, int len)
{
    Buf v = {0};
    char suf[24];
    int i;
    buf_add(&v, "{");
    for (i = 0; i < len; i++)
        buf_printf(&v, "%s%u", i ? "," : "", (unsigned)s[i]);
    buf_add(&v, "}");
    snprintf(suf, sizeof(suf), "[%d]", len > 0 ? len : 1);
    rb_field(r, "uint8_t", suf, len > 0 ? v.p : "{0}");
    buf_free(&v);
}

/* A ShortString: its length, its characters */
static void rb_ss(RB *r, const char *s)
{
    unsigned char b[256];
    size_t n = strlen(s);
    if (n > 255)
        n = 255;
    b[0] = (unsigned char)n;
    memcpy(b + 1, s, n);
    rb_bytes(r, b, (int)n + 1);
}

static void rb_zero(RB *r, int len)
{
    unsigned char z[64] = {0};
    rb_bytes(r, z, len < 64 ? len : 64);
}

/* Free Pascal's TTypeKind */
enum { TK_UNKNOWN, TK_INTEGER, TK_CHAR, TK_ENUM, TK_FLOAT, TK_SET, TK_METHOD, TK_SSTRING, TK_LSTRING, TK_ASTRING,
       TK_WSTRING, TK_VARIANT, TK_ARRAY, TK_RECORD, TK_INTERFACE, TK_CLASS, TK_OBJECT, TK_WCHAR, TK_BOOL, TK_INT64,
       TK_QWORD, TK_DYNARRAY, TK_INTFRAW, TK_PROCVAR, TK_USTRING, TK_UCHAR, TK_HELPER, TK_FILE, TK_CLASSREF, TK_POINTER };

static int i_rtti_kind(Type *t)
{
    switch (t->k)
    {
    case T_INT:
        return t->size == 8 ? (t->isunsigned ? TK_QWORD : TK_INT64) : TK_INTEGER;
    case T_CHAR:
        return TK_CHAR;
    case T_WCHAR:
        return TK_WCHAR;
    case T_ENUM:
        return TK_ENUM;
    case T_BOOL:
        return TK_BOOL;
    case T_REAL:
        return TK_FLOAT;
    case T_SET:
        return TK_SET;
    case T_SSTR:
        return TK_SSTRING;
    case T_STR:
        return TK_ASTRING;
    case T_ARRAY:
        return TK_ARRAY;
    case T_DYN:
        return TK_DYNARRAY;
    case T_RECORD:
        /* the Variants unit's Variant: Free Pascal's tkVariant */
        if (t->tsym != NULL && np_eq(t->tsym->name, "Variant") && t->tsym->unit != NULL && np_eq(t->tsym->unit->name, "Variants"))
            return TK_VARIANT;
        return t->helperfor != NULL ? TK_HELPER : TK_RECORD;
    case T_OBJECT:
        return TK_OBJECT;
    case T_CLASS:
        return TK_CLASS;
    case T_CLASSREF:
        return TK_CLASSREF;
    case T_PTR:
        return TK_POINTER;
    case T_INTF:
        return TK_INTERFACE;
    case T_PROC:
        return t->ofobject ? TK_METHOD : TK_PROCVAR;
    case T_FILE:
    case T_TEXT:
        return TK_FILE;
    default:
        return TK_UNKNOWN;
    }
}

/* Free Pascal's TOrdType: otSByte .. otUQWord by size and sign */
static int i_rtti_ordtype(Type *t)
{
    int s = t->size == 1 ? 0 : t->size == 2 ? 2 : t->size == 4 ? 4 : 6;
    /* an integer is unsigned when its top values need the sign bit (Byte, Word, Cardinal; 1..9 is signed) */
    int uns = t->k == T_INT ? (t->lo >= 0 && (t->size >= 8 ? t->isunsigned : t->hi > (int64_t)((1ULL << (t->size * 8 - 1)) - 1))) : 1;
    return s + uns;
}

/* The name TypeInfo gives: the type's own; Integer, string as the program's Pascal calls them */
static const char *i_rtti_name(NPascal *np, Type *t)
{
    int fpc = np->program != NULL && np->program->fpcdialect;
    if (t == np->t_int32)
        return fpc ? "LongInt" : "Integer";
    if (t->k == T_STR && (t->tsym == NULL || t == np->t_str))
        return fpc ? "AnsiString" : "string";
    if (t->k == T_REAL && (t == np->t_real || t->tsym == NULL || t->tsym->unit == NULL))
        return t->isreal32 ? "Single" : "Double";
    if (t->tsym != NULL && t->tsym->rtname != NULL)
        return t->tsym->rtname;
    if (t->tsym != NULL)
        return t->tsym->name;
    return "";
}

static const char *i_rtti_unitname(NPascal *np, Type *t)
{
    (void)np;
    if (t->tsym != NULL && t->tsym->unit != NULL && t->tsym->unit->name != NULL)
        return t->tsym->unit->name;
    if (t->unit != NULL && t->unit->name != NULL)
        return t->unit->name;
    return "System";
}

/* A pointer to t's PTypeInfo (Free Pascal's TypeInfoPtr, PPTypeInfo), for type data that names it */
static const char *i_rtti_ref(E *e, Type *t)
{
    if (t == NULL)
        return NULL;
    return i_fmt(e, "&np_RTTIREF_%d", i_rtti_id(e->np, t));
}

/* An enumeration's host (its subrange's): the one with the names */
static Type *i_rtti_enumhost(Type *t)
{
    while (t->base != NULL && t->base->k == T_ENUM && t->base != t)
        t = t->base;
    return t;
}

/* A record's size as C lays it out (TTypeData.RecSize), -1 when not sure (variant parts, objects,
   files): the C struct is the compiler's own, so its rules are C's -- natural alignment, none
   when packed */
static int64_t i_rtti_csize(NPascal *np, Type *t, int *align)
{
    int64_t ps = np->t_ptr->size;
    *align = 1;
    switch (t->k)
    {
    case T_INT:
    case T_ENUM:
    case T_BOOL:
    case T_CHAR:
    case T_WCHAR:
    case T_REAL:
        *align = t->size;
        return t->size;
    case T_PTR:
    case T_CLASS:
    case T_CLASSREF:
    case T_STR:
    case T_DYN:
    case T_NIL:
        *align = (int)ps;
        return ps;
    case T_PROC:
    case T_INTF:
        *align = (int)ps;
        return t->k == T_INTF || t->ofobject ? 2 * ps : ps;
    case T_SSTR:
        return t->sslen + 1;
    case T_SET:
        return 32; /* NPSet's */
    case T_ARRAY:
    {
        int64_t e = t->base != NULL ? i_rtti_csize(np, t->base, align) : -1;
        return e < 0 ? -1 : e * type_count(t);
    }
    case T_RECORD:
    {
        int64_t off = 0;
        int i, most = 1;
        if (t->bitpacked)
            return -1;
        for (i = 0; i < t->nfields; i++)
        {
            int a;
            int64_t s;
            if (t->fields[i]->typedconst != 0)
                return -1;
            s = i_rtti_csize(np, t->fields[i]->ty, &a);
            if (s < 0)
                return -1;
            if (t->packed)
                a = 1;
            off = (off + a - 1) / a * a + s;
            if (a > most)
                most = a;
        }
        *align = most;
        return t->nfields == 0 ? 0 : (off + most - 1) / most * most;
    }
    default:
        return -1;
    }
}

/* The published properties a class itself declares, in their order */
static void i_rtti_props(Type *t, Vec *out, NPascal *np)
{
    Sym *s;
    int i, j;
    if (t->members == NULL)
        return;
    for (s = t->members->first; s != NULL; s = s->next)
    {
        if (s->k == SK_PROPERTY && s->visibility == 3 && s->prop != NULL && s->prop->nparams == 0 && !s->classvar)
            vec_push(np, out, s);
    }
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

/* The published properties' names of t and its ancestors, the ancestors' first: a property a
   class publishes again (property IntProp default 1;) keeps its ancestor's place */
static void i_rtti_names(Type *t, Vec *names, NPascal *np)
{
    Vec v = {0};
    int i, j;
    if (t == NULL)
        return;
    i_rtti_names(t->parent, names, np);
    i_rtti_props(t, &v, np);
    for (i = 0; i < v.n; i++)
    {
        const char *k = ((Sym *)v.p[i])->key;
        for (j = 0; j < names->n && strcmp(names->p[j], k) != 0; j++)
            ;
        if (j == names->n)
            vec_push(np, names, (void *)k);
    }
}

static int i_rtti_propcount(Type *t, NPascal *np)
{
    Vec names = {0};
    i_rtti_names(t, &names, np);
    return names.n;
}

static int i_rtti_nameindex(Type *t, const char *key, NPascal *np)
{
    Vec names = {0};
    int j;
    i_rtti_names(t, &names, np);
    for (j = 0; j < names.n && strcmp(names.p[j], key) != 0; j++)
        ;
    return j;
}

/* One type's run-time type information: a packed struct named np_RTTI_<id> */
static void i_rtti_one(E *e, Buf *defs, Buf *ext, Type *t)
{
    NPascal *np = e->np;
    RB r = {{0}, {0}, 0};
    int kind = i_rtti_kind(t), id = t->rttiid;
    r.id = id;
    r.fix = i_tos(np) ? &e->rttifix : NULL;
    rb_int(&r, "uint8_t", kind);
    rb_ss(&r, i_rtti_name(np, t));
    switch (kind)
    {
    case TK_BOOL:
        if (t->winbool)
        {
            /* ByteBool .. QWordBool: signed, all of LongInt's (Int64's) range */
            rb_int(&r, "uint8_t", t->size == 1 ? 0 : t->size == 2 ? 2 : t->size == 4 ? 4 : 6);
            if (t->size == 8)
            {
                rb_int(&r, "int64_t", INT64_MIN);
                rb_int(&r, "int64_t", INT64_MAX);
            }
            else
            {
                rb_int(&r, "int32_t", INT32_MIN);
                rb_int(&r, "int32_t", INT32_MAX);
            }
            break;
        }
        if (t->size == 8)
        {
            /* Boolean64: Free Pascal's QWord range */
            rb_int(&r, "uint8_t", 7);
            rb_int(&r, "int64_t", 0);
            rb_int(&r, "int64_t", 1);
            break;
        }
        /* fall through */
    case TK_INTEGER:
    case TK_CHAR:
    case TK_WCHAR:
    case TK_ENUM:
        rb_int(&r, "uint8_t", i_rtti_ordtype(t));
        rb_int(&r, "int32_t", (int32_t)t->lo);
        rb_int(&r, "int32_t", (int32_t)(t->k == T_BOOL ? 1 : t->hi));
        if (kind == TK_ENUM)
        {
            Type *h = i_rtti_enumhost(t);
            int64_t v;
            int i;
            rb_ptr(&r, i_rtti_ref(e, h));
            /* the names, Low..High of the host (a gap: an empty name), then the unit's */
            for (v = h->lo; v <= h->hi; v++)
            {
                const char *nm = "";
                for (i = 0; i < h->nvalues; i++)
                {
                    if (h->values[i]->v.i == v)
                    {
                        nm = h->values[i]->name;
                        break;
                    }
                }
                rb_ss(&r, nm);
            }
            rb_ss(&r, i_rtti_unitname(np, h));
        }
        break;
    case TK_INT64:
    case TK_QWORD:
        rb_int(&r, "uint8_t", kind == TK_INT64 ? 6 : 7);
        rb_int(&r, "int64_t", t->lo);
        rb_int(&r, "int64_t", kind == TK_QWORD ? -1 : t->hi);
        break;
    case TK_SET:
        /* its OrdType by its size (Free Pascal's): otUByte, otUWord, otULong, else otUByte */
        rb_int(&r, "uint8_t", t->size == 2 ? 3 : t->size == 4 ? 5 : 1);
        rb_int(&r, "intptr_t", t->size);        /* (SetSize: a SizeInt, 4 bytes on a 32-bit CPU -- A11) */
        rb_ptr(&r, i_rtti_ref(e, t->base));
        break;
    case TK_FLOAT:
        rb_int(&r, "uint8_t", t->isreal32 ? 0 : 1);
        break;
    case TK_SSTRING:
        rb_int(&r, "uint8_t", t->sslen);
        break;
    case TK_ASTRING:
        rb_int(&r, "uint16_t", 0);
        break;
    case TK_CLASS:
    {
        Vec props = {0};
        int i;
        buf_printf(ext, "extern const NPClass %s;\n", i_tablename(e, t));
        rb_ptr(&r, i_fmt(e, "&%s", i_tablename(e, t)));
        rb_ptr(&r, t->parent != NULL ? i_rtti_ref(e, t->parent) : NULL);
        rb_int(&r, "int16_t", i_rtti_propcount(t, np));
        rb_ss(&r, i_rtti_unitname(np, t));
        /* the class's own published properties (Free Pascal's TPropData): their count, each one */
        i_rtti_props(t, &props, np);
        rb_int(&r, "uint16_t", props.n);
        for (i = 0; i < props.n; i++)
        {
            Sym *s = props.p[i];
            Prop *pr = s->prop;
            const char *g = NULL, *w = NULL, *st = NULL;
            if (pr->rget != NULL && pr->rget->proc != NULL)
            {
                g = pr->rget->proc->cname;
                buf_printf(ext, "void %s(void);\n", g);
            }
            if (pr->rset != NULL && pr->rset->proc != NULL)
            {
                w = pr->rset->proc->cname;
                buf_printf(ext, "void %s(void);\n", w);
            }
            if (pr->rstored != NULL && pr->rstored->proc != NULL)
            {
                st = pr->rstored->proc->cname;
                buf_printf(ext, "void %s(void);\n", st);
            }
            rb_ptr(&r, i_rtti_ref(e, s->ty));
            rb_ptr(&r, g != NULL ? i_fmt(e, "(const void *)%s", g) : NULL);
            rb_ptr(&r, w != NULL ? i_fmt(e, "(const void *)%s", w) : NULL);
            rb_ptr(&r, pr->notstored ? NULL : st != NULL ? i_fmt(e, "(const void *)%s", st) : "(const void *)1");
            rb_int(&r, "int32_t", pr->hasindex ? (int32_t)pr->index : (int32_t)0x80000000u);
            rb_int(&r, "int32_t", pr->hasdefault ? (int32_t)pr->defvalue : (int32_t)0x80000000u);
            rb_int(&r, "int16_t", i_rtti_nameindex(t, s->key, np));
            /* ptStatic readers and writers (bits 0-1, 2-3), ptConst or ptStatic stored (4-5), an index's bit 6 */
            rb_int(&r, "uint8_t", (g != NULL ? 1 : 0) | (w != NULL ? 4 : 0) | (st != NULL ? 0x10 : 0x30) | (pr->hasindex ? 0x40 : 0));
            rb_ss(&r, s->name);
        }
        break;
    }
    case TK_RECORD:
    {
        int a;
        int64_t sz = i_rtti_csize(np, t, &a);
        /* (Free Pascal's init table: the record's own type information here) */
        rb_ptr(&r, i_fmt(e, "&np_RTTI_%d", id));
        rb_int(&r, "int32_t", sz < 0 ? 0 : sz);
        rb_int(&r, "int32_t", 0);
        break;
    }
    case TK_DYNARRAY:
        rb_int(&r, "uintptr_t", t->base != NULL ? (t->base->k == T_SSTR ? t->base->sslen + 1 : t->base->size) : 0);
        rb_ptr(&r, i_rtti_ref(e, t->base));
        rb_int(&r, "int32_t", -1);
        rb_ptr(&r, t->base != NULL && t->base->managed ? i_rtti_ref(e, t->base) : NULL);
        rb_ss(&r, i_rtti_unitname(np, t));
        break;
    case TK_ARRAY:
    {
        /* array[A] of array[B] of T: one array of A * B Ts, its dimensions A and B */
        Type *el = t, *dims[255];
        int nd = 0, a, i;
        int64_t count = 1, sz;
        while (el->k == T_ARRAY && nd < 255)
        {
            dims[nd++] = el->index;
            count *= type_count(el);
            el = el->base;
        }
        sz = i_rtti_csize(np, t, &a);
        rb_int(&r, "intptr_t", sz < 0 ? 0 : sz);     /* (Size, ElCount: SizeInts) */
        rb_int(&r, "intptr_t", count);
        rb_ptr(&r, i_rtti_ref(e, el));
        rb_int(&r, "uint8_t", nd);
        for (i = 0; i < nd; i++)
            rb_ptr(&r, i_rtti_ref(e, dims[i]));
        break;
    }
    case TK_CLASSREF:
    case TK_POINTER:
        rb_ptr(&r, i_rtti_ref(e, t->base));
        break;
    case TK_HELPER:
    {
        /* the helper it descends from, the type it helps, its published properties' count */
        Vec props = {0};
        i_rtti_props(t, &props, np);
        rb_ptr(&r, t->parent != NULL ? i_rtti_ref(e, t->parent) : NULL);
        rb_ptr(&r, i_rtti_ref(e, t->helperfor));
        rb_int(&r, "int16_t", props.n);
        rb_ss(&r, i_rtti_unitname(np, t));
        break;
    }
    case TK_INTERFACE:
        rb_ptr(&r, t->parent != NULL ? i_rtti_ref(e, t->parent) : NULL);
        rb_zero(&r, 32);
        rb_zero(&r, 16);
        rb_ss(&r, i_rtti_unitname(np, t));
        break;
    case TK_METHOD:
    {
        /* Free Pascal's: kind, count, each parameter (flags, name, type's name), the result's */
        int i;
        rb_int(&r, "uint8_t", t->result != NULL ? 1 : 0);
        rb_int(&r, "uint8_t", t->nparams);
        for (i = 0; i < t->nparams; i++)
        {
            unsigned char fl[32] = {0};
            fl[0] = (unsigned char)(t->params[i].mode == PM_VAR ? 1 : t->params[i].mode == PM_CONST ? 2 : t->params[i].mode == PM_OUT ? 32 : 0);
            rb_bytes(&r, fl, 32);
            rb_ss(&r, t->params[i].name != NULL ? t->params[i].name : "");
            rb_ss(&r, i_rtti_name(np, t->params[i].ty));
        }
        if (t->result != NULL)
        {
            rb_ss(&r, i_rtti_name(np, t->result));
            rb_ptr(&r, i_rtti_ref(e, t->result));
        }
        break;
    }
    default:
        break;
    }
    buf_printf(defs, "struct __attribute__((packed)) np_rtti_%d\n{\n%s};\n%sstruct np_rtti_%d np_RTTI_%d = {%s};\n\n",
               id, r.fields.p != NULL ? r.fields.p : "", r.fix != NULL ? "" : "const ", id, id,
               r.init.p != NULL ? r.init.p : "");
    buf_free(&r.fields);
    buf_free(&r.init);
}

/*---------------------------------------------------------------------------*/
/* The Rtti unit's extended information: a type's fields, methods and properties, as lists of
   pointers (rtl/rtti.pas reads them: TNPXType, TNPXField ...) -- np_RTTIX_<id> */

/* Delphi's TMemberVisibility (mvPrivate, mvProtected, mvPublic, mvPublished) of a member's */
static int i_rttix_vis(const Sym *s)
{
    return s->visibility == 1 ? 0 : s->visibility == 2 ? 1 : s->visibility == 3 ? 3 : 2;
}

/* A list of attributes: each one's class's information and the routine that makes it; the count
 * and the list as two words ("0, 0" none) */
static const char *i_rttix_attrs(E *e, Buf *b, const char *name, Attr *list)
{
    Attr *a;
    int n = 0;
    for (a = list; a != NULL; a = a->next)
        n += a->make != NULL;
    if (n == 0)
        return "0, 0";
    buf_printf(b, "static const void *const %s[] = {", name);
    for (a = list; a != NULL; a = a->next)
    {
        if (a->make != NULL)
            buf_printf(b, "%s, (const void *)%s, ", i_rtti(e, a->cls), a->make->cname);
    }
    buf_add(b, "};\n");
    return i_fmt(e, "(const void *)%d, %s", n, name);
}

/* The two words of a list i_rttix_attrs wrote already */
static const char *i_rttix_attrs_ref(E *e, const char *name, Attr *list)
{
    Attr *a;
    int n = 0;
    for (a = list; a != NULL; a = a->next)
        n += a->make != NULL;
    return n == 0 ? "0, 0" : i_fmt(e, "(const void *)%d, %s", n, name);
}

/* Parameters: name, type, flags (TParamFlags: var 1, const 2, an open array 4, out 32), attributes */
static const char *i_rttix_params(E *e, Buf *b, const char *name, Param *params, int nparams)
{
    int i;
    if (nparams == 0)
        return "0";
    for (i = 0; i < nparams; i++)
        (void)i_rttix_attrs(e, b, i_fmt(e, "%s_a%d", name, i), params[i].attrs);
    buf_printf(b, "static const void *const %s[] = {\n", name);
    for (i = 0; i < nparams; i++)
    {
        Param *pa = &params[i];
        Type *t = pa->ty;
        int fl = pa->mode == PM_VAR ? 1 : pa->mode == PM_CONST ? 2 : pa->mode == PM_OUT ? 32 : 0;
        if (t != NULL && t->k == T_OPEN)
        {
            fl |= 4;
            t = t->base;
        }
        const char *at = i_rttix_attrs_ref(e, i_fmt(e, "%s_a%d", name, i), pa->attrs);
        buf_printf(b, "    \"%s\", %s, (const void *)%d, %s,\n", pa->name != NULL ? pa->name : "",
                   t != NULL && t->k != T_UNTYPED ? i_rtti(e, t) : "0", fl, at);
    }
    buf_add(b, "};\n");
    return name;
}

static void i_rttix(E *e, Buf *b, Type *t)
{
    RttiX *x = t->rx;
    int id, i;
    const char *c, *fields = "0", *meths = "0", *props = "0", *size;
    if (x == NULL || x->emitted)
        return;
    x->emitted = 1;
    (void)i_rtti(e, t);
    id = t->rttiid;
    c = ctype(e, t);
    size = t->k == T_CLASS ? i_fmt(e, "sizeof(struct %s_s)", t->cname) : i_fmt(e, "sizeof(%s)", c);
    /* fields: name, type, offset, visibility, attributes (count, list) */
    if (x->fields.n > 0)
    {
        fields = i_fmt(e, "np_RTTIXF_%d", id);
        for (i = 0; i < x->fields.n; i++)
            (void)i_rttix_attrs(e, b, i_fmt(e, "%s_a%d", fields, i), ((Sym *)x->fields.p[i])->attrs);
        buf_printf(b, "static const void *const %s[] = {\n", fields);
        for (i = 0; i < x->fields.n; i++)
        {
            Sym *f = x->fields.p[i];
            const char *off = t->k == T_CLASS ? i_fmt(e, "__builtin_offsetof(struct %s_s, %s)", t->cname, i_fieldname(e, f))
                              : f->bitw > 0 ? "-1" : i_fmt(e, "__builtin_offsetof(%s, %s)", c, i_fieldname(e, f));
            buf_printf(b, "    \"%s\", %s, (const void *)(intptr_t)%s, (const void *)%d, %s,\n", f->name, i_rtti(e, f->ty), off, i_rttix_vis(f),
                       i_rttix_attrs_ref(e, i_fmt(e, "%s_a%d", fields, i), f->attrs));
        }
        buf_add(b, "};\n");
    }
    /* methods: name, code, call, kind (TMethodKind), visibility, flags (static 1, virtual 2,
       abstract 4, a class method 8, a record's constructor 16), virtual slot, result type,
       parameters (count, list), attributes */
    if (x->meths.n > 0)
    {
        Buf m = {0};
        for (i = 0; i < x->meths.n; i++)
        {
            Sym *s = x->meths.p[i];
            Proc *pr = s->proc, *inv = i < x->minv.n ? x->minv.p[i] : NULL;
            int kind = pr->isctor || pr->isrecctor ? 2 : pr->isdtor ? 3 : pr->isclassmethod ? (pr->result != NULL ? 5 : 4) : (pr->result != NULL ? 1 : 0);
            int fl = (pr->isstaticclass || (t->k == T_RECORD && pr->isclassmethod) ? 1 : 0) | (pr->vslot >= 0 ? 2 : 0) | (pr->isabstract ? 4 : 0) |
                     (pr->isclassmethod ? 8 : 0) | (pr->isrecctor ? 16 : 0);
            const char *ps = i_rttix_params(e, b, i_fmt(e, "np_RTTIXA_%d_%d", id, i), pr->params, pr->nparams);
            const char *at = i_rttix_attrs(e, b, i_fmt(e, "np_RTTIXM_%d_a%d", id, i), s->attrs);
            buf_printf(&m, "    \"%s\", %s, %s, (const void *)%d, (const void *)%d, (const void *)%d, (const void *)(intptr_t)%d, %s, (const void *)%d, %s, %s,\n",
                       s->name, pr->defined && !pr->isabstract && !pr->external ? i_fmt(e, "(const void *)%s", pr->cname) : "0",
                       inv != NULL ? i_fmt(e, "(const void *)%s", inv->cname) : "0", kind, i_rttix_vis(s), fl, pr->vslot,
                       pr->result != NULL ? i_rtti(e, pr->result) : "0", pr->nparams, ps, at);
        }
        meths = i_fmt(e, "np_RTTIXM_%d", id);
        buf_printf(b, "static const void *const %s[] = {\n%s};\n", meths, m.p);
        buf_free(&m);
    }
    /* properties: name, type, reader, writer, visibility, flags (a class property 1, the default
       array property 2, an index 4), index, parameters (count, list), attributes */
    if (x->props.n > 0)
    {
        Buf m = {0};
        for (i = 0; i < x->props.n; i++)
        {
            Sym *s = x->props.p[i];
            Prop *pr = s->prop;
            Proc *g = i < x->pget.n ? x->pget.p[i] : NULL, *w = i < x->pset.n ? x->pset.p[i] : NULL;
            const char *ps = i_rttix_params(e, b, i_fmt(e, "np_RTTIXQ_%d_%d", id, i), pr->params, pr->nparams);
            const char *at = i_rttix_attrs(e, b, i_fmt(e, "np_RTTIXP_%d_a%d", id, i), s->attrs);
            buf_printf(&m, "    \"%s\", %s, %s, %s, (const void *)%d, (const void *)%d, (const void *)(intptr_t)%lld, (const void *)%d, %s, %s,\n",
                       s->name, i_rtti(e, s->ty), g != NULL ? i_fmt(e, "(const void *)%s", g->cname) : "0",
                       w != NULL ? i_fmt(e, "(const void *)%s", w->cname) : "0", i_rttix_vis(s),
                       (s->classvar ? 1 : 0) | (pr->isdefault ? 2 : 0) | (pr->hasindex ? 4 : 0), (long long)(pr->hasindex ? pr->index : 0), pr->nparams, ps, at);
        }
        props = i_fmt(e, "np_RTTIXP_%d", id);
        buf_printf(b, "static const void *const %s[] = {\n%s};\n", props, m.p);
        buf_free(&m);
    }
    /* the type: its information, a managed one's release and reference, size, members, attributes */
    {
        const char *at = i_rttix_attrs(e, b, i_fmt(e, "np_RTTIX_%d_a", id), t->attrs);
        buf_printf(b, "const void *const np_RTTIX_%d[] = {%s, %s, %s, (const void *)%s, (const void *)%d, %s, (const void *)%d, %s, (const void *)%d, %s, %s};\n\n",
                   id, i_rtti(e, t), x->fini != NULL ? i_fmt(e, "(const void *)%s", x->fini->cname) : "0",
                   x->ref != NULL ? i_fmt(e, "(const void *)%s", x->ref->cname) : "0", size, x->fields.n, fields, x->meths.n, meths, x->props.n, props, at);
    }
}

/*---------------------------------------------------------------------------*/

/* nprtti.c: every type's that a unit names, and the types theirs name in turn */
static void i_rtti_file(NPascal *np)
{
    E ee, *e = &ee;
    Buf defs = {0}, ext = {0};
    Out *o;
    int i;
    memset(e, 0, sizeof(*e));
    e->np = np;
    e->u = np->program;
    for (i = 0; i < np->rttis.n; i++)
        i_rtti_one(e, &defs, &ext, np->rttis.p[i]);
    o = i_out(np, "nprtti.c");
    buf_add(&o->text, "/* nprtti.c: run-time type information (TypeInfo, ClassInfo, published properties), by gxpascal */\n\n#include <nprt/nprt.h>\n\n");
    for (i = 1; i <= np->rttis.n; i++)
        buf_printf(&o->text, "extern %sstruct np_rtti_%d np_RTTI_%d;\nconst void *const np_RTTIREF_%d = &np_RTTI_%d;\n",
                   i_tos(np) ? "" : "const ", i, i, i, i);
    buf_add(&o->text, "\n");
    if (ext.p != NULL)
    {
        buf_add(&o->text, ext.p);
        buf_add(&o->text, "\n");
    }
    if (defs.p != NULL)
        buf_add(&o->text, defs.p);
    if (e->rttifix.p != NULL)       /* (TOS: the pointers, before the program's first statement) */
        buf_printf(&o->text, "__attribute__((constructor)) static void np_rtti_fix(void)\n{\n%s}\n\n", e->rttifix.p);
    buf_free(&e->rttifix);
    /* the types with extended information (the Rtti unit's list) */
    for (i = 0; i < np->rttixtypes.n; i++)
    {
        Type *t = np->rttixtypes.p[i];
        if (t->rx != NULL && t->rx->emitted)
            buf_printf(&o->text, "extern const void *const np_RTTIX_%d[];\n", t->rttiid);
    }
    buf_add(&o->text, "static const void *const np_rttix_list[] = {");
    for (i = 0; i < np->rttixtypes.n; i++)
    {
        Type *t = np->rttixtypes.p[i];
        if (t->rx != NULL && t->rx->emitted)
            buf_printf(&o->text, "np_RTTIX_%d, ", t->rttiid);
    }
    buf_add(&o->text, "0};\nconst void *const *np_rttix(void) { return np_rttix_list; }\n");
    buf_free(&defs);
    buf_free(&ext);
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

static void i_global_decl(E *e, Buf *b, Sym *s, int def)
{
    if (s->absolute)
        return;
    /* an external variable: another unit's (its header has it) or C's, declared only */
    if (s->isextern)
    {
        if (!def && s->extof == NULL)
            buf_printf(b, "extern %s;\n", i_decl(e, s->ty, s->cname));
        return;
    }
    {
        /* a threadvar: each thread's own */
        const char *tl = s->threadvar ? "_Thread_local " : "";
        if (!def)
        {
            buf_printf(b, "extern %s%s;\n", tl, i_decl(e, s->ty, s->cname));
            return;
        }
        if (s->init != NULL)
            buf_printf(b, "%s%s = %s;\n", tl, i_decl(e, s->ty, s->cname), i_init(e, s->init, s->ty));
        else
            buf_printf(b, "%s%s;\n", tl, i_decl(e, s->ty, s->cname));
    }
}

/*---------------------------------------------------------------------------*/

static void i_unit(NPascal *np, Unit *u)
{
    E ee, *e = &ee;
    Buf h = {0}, c = {0}, ctypes = {0}, frames = {0}, protos = {0}, globals = {0}, code = {0};
    Vec all = {0};
    int i, prog = u->isprogram;
    Out *ho = NULL, *co;
    memset(e, 0, sizeof(*e));
    e->np = np;
    e->u = u;
    e->mode = u->mode;
    /* external variables: another unit's public one of that name, now that all are known
       (Free Pascal's gem unit's VDI_pb is vdi's vdipb, in its implementation) */
    for (i = 0; i < u->vars.n; i++)
    {
        Sym *s = u->vars.p[i];
        int j;
        for (j = 0; s->isextern && s->extof == NULL && j < np->pubnames.n; j++)
        {
            if (strcmp((const char *)np->pubnames.p[j], s->extname) == 0)
            {
                s->extof = np->pubsyms.p[j];
                s->cname = s->extof->cname;
            }
        }
    }
    /* the generics' instances: defined (guarded) in every unit that uses them */
    for (i = 0; i < np->alltypes.n; i++)
    {
        Type *t = np->alltypes.p[i];
        if (t->isinst)
            t->emitted = 0;
    }

    /* the header: types, variables, routines the interface shows (for a program, everything goes in its .c) */
    e->types = prog ? &ctypes : &h;
    if (!prog)
    {
        buf_printf(&h, "/* %s.h: from %s by gxpascal */\n\n#ifndef NP_%s_H\n#define NP_%s_H\n\n#include <nprt/nprt.h>\n", u->cname, u->path, u->cname, u->cname);
        for (i = 0; i < u->nifaceuses; i++)
            buf_printf(&h, "#include \"%s.np.h\"\n", ((Unit *)u->uses.p[i])->cname);
        buf_add(&h, "\n");
    }
    for (i = 0; i < u->linklibs.n; i++)
        i_linklib(e, e->types, u->linklibs.p[i]);
    for (i = 0; i < u->types.n; i++)
        (void)ctype(e, u->types.p[i]);
    {
        Buf decls = {0};
        for (i = 0; i < u->vars.n; i++)
        {
            Sym *s = u->vars.p[i];
            if (!prog)
                i_global_decl(e, &decls, s, 0);
        }
        i_procs_of(e, &u->procs, &all);
        for (i = 0; i < all.n; i++)
        {
            Proc *pr = all.p[i];
            if (pr->level == 0 && !prog)
                i_proto(e, &decls, pr);
        }
        if (!prog)
        {
            buf_add(&h, "\n");
            if (decls.p != NULL)
                buf_add(&h, decls.p);
            buf_printf(&h, "void %s__init(void);\nvoid %s__fini(void);\n\n#endif\n", u->cname, u->cname);
        }
        buf_free(&decls);
    }

    /* the .c */
    e->types = &ctypes;
    for (i = 0; i < all.n; i++)
    {
        Proc *pr = all.p[i];
        if (pr->hasframe)
            buf_printf(&frames, "struct np_F_%s;\n", pr->cname);
    }
    for (i = 0; i < all.n; i++)
    {
        Proc *pr = all.p[i];
        if (pr->hasframe)
            i_frame_struct(e, &frames, pr);
    }
    for (i = 0; i < all.n; i++)
    {
        Proc *pr = all.p[i];
        if (pr->level > 0 || prog)
            i_proto(e, &protos, pr);
    }
    /* globals: every unit variable is defined here; locals' typed constants too */
    for (i = 0; i < u->vars.n; i++)
        i_global_decl(e, &globals, u->vars.p[i], 1);
    for (i = 0; i < all.n; i++)
    {
        Proc *pr = all.p[i];
        int j;
        for (j = 0; j < pr->locals.n; j++)
        {
            Sym *s = pr->locals.p[j];
            if (s->typedconst || s->init != NULL)
                buf_printf(&globals, "static %s = %s;\n", i_decl(e, s->ty, s->cname), i_init(e, s->init, s->ty));
        }
    }
    np_resources(e->np, u, &globals);
    for (i = 0; i < all.n; i++)
        i_routine(e, &code, all.p[i]);
    for (i = 0; i < u->types.n; i++)
    {
        Type *t = u->types.p[i];
        if (t->k == T_CLASS || t->k == T_OBJECT)
            i_classtable(e, &code, t);
        else if (t->k == T_INTF)
            buf_printf(&code, "const NPIntfInfo %s__info = {\"%s\", %s, %s};\n\n", i_classname(e, t), t->tsym != NULL ? t->tsym->name : "",
                       t->parent != NULL ? i_fmt(e, "&%s__info", i_classname(e, t->parent)) : "NULL", t->guid != NULL ? i_cstring(e, t->guid, (int)strlen(t->guid)) : "NULL");
    }
    /* the Rtti unit's tables of the unit's types */
    for (i = 0; i < u->types.n; i++)
        i_rttix(e, &code, u->types.p[i]);

    /* the init part, or the program's body; then the fini part, which also releases the globals */
    {
        Buf body = {0};
        e->proc = NULL;
        memset(&e->temps, 0, sizeof(e->temps));
        e->jumps.n = 0;
        e->ntries = 0;
        e->indent = 1;
        for (i = 0; i < u->vars.n; i++)
        {
            /* globals whose records have Initialize operators: started first */
            Sym *s = u->vars.p[i];
            if (s->absolute || s->isextern || s->init != NULL || s->typedconst || !i_hasinit(s->ty))
                continue;
            buf_printf(&body, "    %s__init(&%s);\n", ctype(e, s->ty), s->cname);
        }
        for (i = 0; i < u->classctors.n; i++)
            i_class_start(e, &body, u->classctors.p[i]);
        i_block_list(e, &body, u->init);
        e->indent = 0;
        if (e->pre.len > 0)
        {
            buf_add(&code, e->pre.p);
            buf_free(&e->pre);
            memset(&e->pre, 0, sizeof(e->pre));
        }
        i_mainfn(e, &code, i_fmt(e, "void %s__%s(void)", u->cname, prog ? "main" : "init"), &body, u->init);
        buf_add(&code, "}\n\n");
        buf_free(&body);

        memset(&e->temps, 0, sizeof(e->temps));
        memset(&body, 0, sizeof(body));
        e->jumps.n = 0;
        e->ntries = 0;
        e->indent = 1;
        i_block_list(e, &body, u->fini);
        for (i = u->classdtors.n - 1; i >= 0; i--)
            i_class_start(e, &body, u->classdtors.p[i]);
        e->indent = 0;
        i_mainfn(e, &code, i_fmt(e, "void %s__fini(void)", u->cname), &body, u->fini);
        for (i = 0; i < u->vars.n; i++)
        {
            Sym *s = u->vars.p[i];
            if (s->absolute || s->isextern)
                continue;
            if (s->init != NULL && (s->ty->k == T_STR))
            {
                /* a literal's reference releases nothing; a new value would */
                buf_printf(&code, "    gx_sfree(&%s);\n", s->cname);
                continue;
            }
            i_fini_place(e, &code, s->ty, s->cname);
        }
        buf_add(&code, "}\n\n");
        buf_free(&body);
    }

    buf_printf(&c, "/* %s.c: from %s by gxpascal */\n\n#include <nprt/nprt.h>\n", u->cname, u->path);
    if (prog && np->genunit != NULL)
    {
        /* the program defines the generics' instances: every unit's types in view */
        for (i = 0; i < np->units.n; i++)
        {
            if (np->units.p[i] != u)
                buf_printf(&c, "#include \"%s.np.h\"\n", ((Unit *)np->units.p[i])->cname);
        }
    }
    else
        for (i = 0; i < u->uses.n; i++)
            buf_printf(&c, "#include \"%s.np.h\"\n", ((Unit *)u->uses.p[i])->cname);
    if (!prog)
        buf_printf(&c, "#include \"%s.np.h\"\n", u->cname);
    buf_add(&c, "\n");
    if (prog)
        buf_printf(&c, "void %s__main(void);\nvoid %s__fini(void);\n\n", u->cname, u->cname);
    if (ctypes.p != NULL)
        buf_add(&c, ctypes.p);
    if (e->rttidecl.p != NULL)
    {
        buf_add(&c, e->rttidecl.p);
        buf_add(&c, "\n");
    }
    if (e->lits.p != NULL)
    {
        buf_add(&c, e->lits.p);
        buf_add(&c, "\n");
    }
    if (frames.p != NULL)
        buf_add(&c, frames.p);
    if (protos.p != NULL)
    {
        buf_add(&c, protos.p);
        buf_add(&c, "\n");
    }
    if (e->cbcode.p != NULL)
    {
        buf_add(&c, e->cbcode.p);
        buf_add(&c, "\n");
    }
    if (globals.p != NULL)
    {
        buf_add(&c, globals.p);
        buf_add(&c, "\n");
    }
    if (code.p != NULL)
        np_order(&c, code.p);

    if (!prog)
    {
        ho = i_out(np, ar_printf(np, "%s.np.h", u->cname));
        ho->text = h;
    }
    co = i_out(np, ar_printf(np, "%s.np.c", u->cname));
    co->text = c;
    buf_free(&ctypes);
    buf_free(&frames);
    buf_free(&protos);
    buf_free(&globals);
    buf_free(&code);
    buf_free(&e->lits);
    buf_free(&e->cbcode);
    buf_free(&e->rttidecl);
    (void)ho;
}

/*---------------------------------------------------------------------------*/

/* Initialisation order: a unit after the units it uses */
static void i_order(NPascal *np, Unit *u, Vec *out, int depth)
{
    int i;
    if (u->order != 0 || depth > 1000)
        return;
    u->order = -1;
    for (i = 0; i < u->uses.n; i++)
    {
        Unit *v = u->uses.p[i];
        if (v->order == 0)
            i_order(np, v, out, depth + 1);
    }
    u->order = out->n + 1;
    vec_push(np, out, u);
}

/*---------------------------------------------------------------------------*/

/* The order the units are written in: each after the units its interface uses, whose
 * types its header and code need. Interfaces cannot use each other in a circle, so this
 * order exists even where implementations do (Validate's uses MsgBox, which uses Dialogs,
 * whose interface uses Validate) */
static void i_emit_order(Unit *u, Vec *out, Vec *seen, NPascal *np)
{
    int i;
    for (i = 0; i < seen->n; i++)
    {
        if (seen->p[i] == u)
            return;
    }
    vec_push(np, seen, u);
    for (i = 0; i < u->nifaceuses && i < u->uses.n; i++)
        i_emit_order(u->uses.p[i], out, seen, np);
    vec_push(np, out, u);
}

/*---------------------------------------------------------------------------*/

void np_emit(NPascal *np)
{
    Vec order = {0}, eorder = {0}, seen = {0};
    Out *m;
    int i, gui = 0;
    i_order(np, np->program, &order, 0);
    for (i = 0; i < order.n; i++)
        i_emit_order(order.p[i], &eorder, &seen, np);
    for (i = 0; i < eorder.n; i++)
    {
        /* the program last: its .c has the generics' instances, from every unit */
        if (!((Unit *)eorder.p[i])->isprogram)
            i_unit(np, eorder.p[i]);
    }
    i_unit(np, np->program);
    i_rtti_file(np);
    m = i_out(np, "npmain.c");
    buf_add(&m->text, "/* npmain.c: the program's start, by gxpascal */\n\n#include <nprt/nprt.h>\n\n");
    for (i = 0; i < order.n; i++)
    {
        Unit *u = order.p[i];
        buf_printf(&m->text, "void %s__%s(void);\nvoid %s__fini(void);\n", u->cname, u->isprogram ? "main" : "init", u->cname);
    }
    buf_add(&m->text, "\nstatic void (*const np_finis_tab[])(void) = {\n");
    for (i = 0; i < order.n; i++)
        buf_printf(&m->text, "    %s__fini,\n", ((Unit *)order.p[i])->cname);
    buf_add(&m->text, "};\n\n");
    for (i = 0; i < order.n; i++)
        gui |= np_eq(((Unit *)order.p[i])->name, "Forms");
    if (gui)
    {
        /* a program with forms: its units and body run in NAppGUI's start (npgui) */
        buf_add(&m->text, "int npg_main(int argc, char **argv, void (*body)(void));\n\nstatic void np_body(void)\n{\n");
        for (i = 0; i < order.n; i++)
        {
            Unit *u = order.p[i];
            buf_printf(&m->text, "    %s__%s();\n    np_inited();\n", u->cname, u->isprogram ? "main" : "init");
        }
        buf_add(&m->text, "}\n\n");
    }
    /* Turbo Pascal's exit procedures: System's ExitProc, each one setting the one before it */
    buf_add(&m->text, "extern int32_t System__ExitCode;\nextern void *System__ErrorAddr;\nextern uint16_t System__ErrorCode;\n");
    buf_add(&m->text, "extern void *System__ExitProc;\n\nstatic void np_run_exitprocs(void)\n{\n    while (System__ExitProc != NULL)\n    {\n        void (*f)(void) = (void (*)(void))System__ExitProc;\n        System__ExitProc = NULL;\n        f();\n    }\n}\n\n");
    buf_add(&m->text, "int main(int argc, char **argv)\n{\n");
    /* an Atari Pascal's program: its pointers in 32 bits (New and GetMem below 4 GB; GemX links it
       low, not as PIE: builder.c, npascal_lowaddr) */
    if (np->program->mode == MODE_PUREPASCAL || MODE_ST(np->program->mode))
        buf_add(&m->text, "    np_lowheap();\n");
    buf_add(&m->text, "    np_init(argc, argv);\n    np_exitprocs(np_run_exitprocs);\n");
    /* Halt and run-time errors set System's ExitCode, ErrorAddr, ErrorCode */
    buf_add(&m->text, "    np_exitvars(&System__ExitCode, &System__ErrorAddr, &System__ErrorCode);\n");
    buf_printf(&m->text, "    np_finis(np_finis_tab, %d);\n", order.n);
    if (gui)
        buf_add(&m->text, "    npg_main(argc, argv, np_body);\n");
    else
    {
        for (i = 0; i < order.n; i++)
        {
            Unit *u = order.p[i];
            buf_printf(&m->text, "    %s__%s();\n    np_inited();\n", u->cname, u->isprogram ? "main" : "init");
        }
    }
    /* the program's end: its ExitCode */
    buf_add(&m->text, "    np_halt(System__ExitCode);\n    return 0;\n}\n");
}
