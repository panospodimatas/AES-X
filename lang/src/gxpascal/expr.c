/*
 * AES-X
 * gxPascal: expressions, calls, built-in routines, conversions, constants
 */

#include "parse.inl"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

/* Integer in this unit's mode */
static Type *i_integer(P *p)
{
    return MODE_OLD(p_mode(p)) ? p->np->t_int16 : p->np->t_int32;
}

/*---------------------------------------------------------------------------*/

/* The type of an integer constant: Integer when it fits, else LongInt, Int64 */
static Type *i_int_const_type(P *p, int64_t v)
{
    Type *it = i_integer(p);
    if (v >= it->lo && v <= it->hi)
        return it;
    if (v >= INT32_MIN && v <= INT32_MAX)
        return p->np->t_int32;
    return p->np->t_int64;
}

/*---------------------------------------------------------------------------*/

Node *p_const_node(P *p, Type *ty, Pos pos)
{
    Node *n = node_new(p, E_CONST, pos);
    n->ty = ty;
    return n;
}

/*---------------------------------------------------------------------------*/

static Node *i_int_node(P *p, int64_t v, Type *ty, Pos pos)
{
    Node *n = p_const_node(p, ty != NULL ? ty : i_int_const_type(p, v), pos);
    n->v.k = V_INT;
    n->v.i = v;
    return n;
}

/*---------------------------------------------------------------------------*/

static Node *i_real_node(P *p, double v, Pos pos)
{
    Node *n = p_const_node(p, p->np->t_real, pos);
    n->v.k = V_REAL;
    n->v.r = v;
    return n;
}

/*---------------------------------------------------------------------------*/

static Type *i_strlit_type(P *p)
{
    return p->u->shortstrings ? p->np->t_sstr : p->np->t_str;
}

/*---------------------------------------------------------------------------*/

static Node *i_str_node(P *p, const char *s, int len, Pos pos)
{
    Node *n;
    /* one character: a Char, which strings take too */
    if (len == 1)
        return i_int_node(p, (unsigned char)s[0], p->np->t_char, pos);
    n = p_const_node(p, i_strlit_type(p), pos);
    n->v.k = V_STR;
    n->v.s = ar_strndup(p->np, s, (size_t)len);
    n->v.slen = len;
    return n;
}

/*---------------------------------------------------------------------------*/

static Type *i_proc_type(P *p, Proc *pr)
{
    Type *t = type_new(p->np, T_PROC);
    t->params = pr->params;
    t->nparams = pr->nparams;
    t->result = pr->result;
    t->size = p->np->t_ptr->size;
    /* a method as a value: code and object */
    t->ofobject = pr->ofclass != NULL && !pr->isclassmethod;
    if (t->ofobject)
        t->size *= 2;
    return t;
}

/*---------------------------------------------------------------------------*/

static Type *i_classref(P *p, Type *cls)
{
    Type *t = type_new(p->np, T_CLASSREF);
    t->base = cls;
    t->size = p->np->t_ptr->size;
    return t;
}

/*---------------------------------------------------------------------------*/

int type_same(Type *a, Type *b)
{
    int i;
    if (a == b)
        return 1;
    if (a == NULL || b == NULL)
        return 0;
    if (a->k != b->k)
        return 0;
    switch (a->k)
    {
    case T_INT:
        return a->lo == b->lo && a->hi == b->hi && a->base == NULL && b->base == NULL;
    case T_STR:
        return a->cp == b->cp;
    case T_BOOL:
    case T_CHAR:
    case T_WCHAR:
    case T_TEXT:
    case T_NIL:
        return a->base == NULL && b->base == NULL ? 1 : (type_host(a) == type_host(b) && a->lo == b->lo && a->hi == b->hi);
    case T_REAL:
        return a->isreal32 == b->isreal32;
    case T_SSTR:
        return a->sslen == b->sslen;
    case T_PTR:
    {
        /* p = ^p2; p2 = ^p: pointers that lead round in a circle are the same */
        static int depth;
        int same;
        if (a->base == NULL || b->base == NULL)
            return a->base == b->base;
        if (depth > 32)
            return 1;
        depth++;
        same = type_same(a->base, b->base);
        depth--;
        return same;
    }
    case T_DYN:
    case T_OPEN:
        return type_same(a->base, b->base);
    case T_SET:
        return a->base == NULL || b->base == NULL || type_host(a->base) == type_host(b->base);
    case T_PROC:
        if (a->nparams != b->nparams || a->ofobject != b->ofobject)
            return 0;
        if ((a->result == NULL) != (b->result == NULL) || (a->result != NULL && !type_same(a->result, b->result)))
            return 0;
        for (i = 0; i < a->nparams; i++)
        {
            if (a->params[i].mode != b->params[i].mode || !type_same(a->params[i].ty, b->params[i].ty))
                return 0;
        }
        return 1;
    case T_FILE:
        return a->base == NULL ? b->base == NULL : type_same(a->base, b->base);
    case T_CLASSREF:
        return a->base == b->base;
    case T_INTF:
        /* references to routines of the same parameters and result */
        if (!a->isref || !b->isref || a->nparams != b->nparams)
            return 0;
        if ((a->result == NULL) != (b->result == NULL) || (a->result != NULL && !type_same(a->result, b->result)))
            return 0;
        for (i = 0; i < a->nparams; i++)
        {
            if (a->params[i].mode != b->params[i].mode || !type_same(a->params[i].ty, b->params[i].ty))
                return 0;
        }
        return 1;
    default:
        /* records, arrays, classes, objects: only the same type */
        return 0;
    }
}

/*---------------------------------------------------------------------------*/

/* "reference to" a routine of these parameters and result: an interface whose method (after IInterface's) is Invoke */
Type *p_ref_type(P *p, Param *params, int nparams, Type *result)
{
    NPascal *np = p->np;
    Type *t = type_new(np, T_INTF), *par = np->t_iinterface;
    Proc *inv = ar_alloc(np, sizeof(Proc));
    Sym *s = ar_alloc(np, sizeof(Sym));
    int i;
    t->isref = 1;
    t->parent = par;
    t->size = np->t_ptr->size * 2;
    t->managed = 1;
    t->unit = p->u;
    t->params = params;
    t->nparams = nparams;
    t->result = result;
    t->members = ar_alloc(np, sizeof(Scope));
    t->members->unit = p->u;
    if (par != NULL)
    {
        for (i = 0; i < par->vmethods.n; i++)
            vec_push(np, &t->vmethods, par->vmethods.p[i]);
    }
    inv->params = params;
    inv->nparams = nparams;
    inv->result = result;
    inv->isfunc = result != NULL;
    inv->ofclass = t;
    inv->isvirtual = 1;
    inv->vslot = t->vmethods.n;
    inv->ininterface = 1;
    inv->cname = ar_printf(np, "np_invoke%d", t->id);
    vec_push(np, &t->vmethods, inv);
    s->k = SK_PROC;
    s->name = "Invoke";
    s->key = "invoke";
    s->unit = p->u;
    s->proc = inv;
    s->cname = inv->cname;
    inv->sym = s;
    t->members->first = s;
    return t;
}

/*---------------------------------------------------------------------------*/

/* A routine of the reference's parameters and result */
static int i_ref_fits(const Type *ref, const Proc *pr)
{
    int i;
    if (pr == NULL || pr->nparams != ref->nparams || (pr->result == NULL) != (ref->result == NULL))
        return 0;
    if (pr->result != NULL && !type_same(pr->result, ref->result))
        return 0;
    for (i = 0; i < pr->nparams; i++)
    {
        if (pr->params[i].mode != ref->params[i].mode || !type_same(pr->params[i].ty, ref->params[i].ty))
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/* A routine or a method as a value for a "reference to" ref: its closure, or NULL */
static Node *i_ref_closure(P *p, Node *e, Type *ref)
{
    Sym *s = NULL;
    Node *obj = NULL, *n;
    if (e->k == E_PROCREF)
        s = e->sym, obj = e->a;
    else if (e->k == E_CALL && e->noparens && e->sym != NULL && e->sym->proc != NULL && e->nargs == 0)
        s = e->sym, obj = e->a;
    if (s == NULL || s->proc == NULL || !i_ref_fits(ref, s->proc))
        return NULL;
    if (s->proc->ofclass != NULL && (s->proc->ofclass->k != T_CLASS || s->proc->isclassmethod || obj == NULL))
        return NULL;
    if (s->proc->ofclass == NULL && s->proc->level > 0)
        return NULL;
    n = node_new(p, E_CLOSURE, e->pos);
    n->sym = s;
    n->a = obj;
    n->ty = ref;
    return n;
}

/*---------------------------------------------------------------------------*/

static Node *i_method_call(P *p, Node *obj, Sym *msym, Pos pos, int nodispatch);

/* A reference's call: Invoke, its arguments read (or none) */
static Node *i_ref_call(P *p, Node *e, int args, Pos pos)
{
    Sym *inv = class_find(e->ty, "invoke");
    Node *n;
    if (args)
        return i_method_call(p, e, inv, pos, 0);
    n = node_new(p, E_CALL, pos);
    n->sym = inv;
    n->a = e;
    n->ty = inv->proc->result != NULL ? inv->proc->result : p->np->t_void;
    return n;
}

/*---------------------------------------------------------------------------*/

Type *p_int_common(P *p, Type *a, Type *b)
{
    NPascal *np = p->np;
    int64_t lo = a->lo < b->lo ? a->lo : b->lo;
    int64_t hi = a->hi > b->hi ? a->hi : b->hi;
    int u64 = (a->size == 8 && a->isunsigned) || (b->size == 8 && b->isunsigned);
    if (a->size == 8 || b->size == 8)
        return u64 && lo >= 0 ? np->t_uint64 : np->t_int64;
    if (MODE_OLD(p_mode(p)))
    {
        if (lo >= -32768 && hi <= 32767)
            return np->t_int16;
        if (lo >= 0 && hi <= 65535)
            return np->t_uint16;
        if (lo >= INT32_MIN && hi <= INT32_MAX)
            return np->t_int32;
        return np->t_int64;
    }
    if (lo >= INT32_MIN && hi <= INT32_MAX)
        return np->t_int32;
    if (lo >= 0)
        return np->t_uint32;
    return np->t_int64;
}

/*---------------------------------------------------------------------------*/

/*
 * and, or, xor of two integers: Delphi's and Free Pascal's type, not widened as arithmetic is
 * -- a UInt64 or an Int64 wins, then a LongWord; else the smallest that holds both (ShortInt
 * and Byte: SmallInt; two Bytes: a Byte). A constant counts as what holds its value.
 */
static Type *i_logic_type(P *p, Type *a, Type *b, Node *x, Node *y)
{
    NPascal *np = p->np;
    int sa, sb;
    /* (Turbo Pascal's and the Atari Pascals' modes: widened as before) */
    if (x->k == E_CONST || y->k == E_CONST || a->size < 1 || b->size < 1 || (MODE_OLD(p_mode(p)) && !p->u->fpcdialect))
        return p_int_common(p, a, b);
    if ((a->size == 8 && a->isunsigned) || (b->size == 8 && b->isunsigned))
        return np->t_uint64;
    if (a->size == 8 || b->size == 8)
        return np->t_int64;
    if ((a->size == 4 && a->isunsigned) || (b->size == 4 && b->isunsigned))
        return np->t_uint32;
    if (a->isunsigned && b->isunsigned)
        return a->size >= b->size ? (a->size == 1 ? np->t_uint8 : np->t_uint16) : (b->size == 1 ? np->t_uint8 : np->t_uint16);
    /* a signed one: an unsigned one's needs a size more */
    sa = a->isunsigned ? a->size * 2 : a->size;
    sb = b->isunsigned ? b->size * 2 : b->size;
    if (sb > sa)
        sa = sb;
    return sa == 1 ? np->t_int8 : sa == 2 ? np->t_int16 : np->t_int32;
}

/*---------------------------------------------------------------------------*/

static int i_strlike(const Type *t)
{
    return t != NULL && (t->k == T_STR || t->k == T_SSTR || t->k == T_CHAR || t->k == T_WCHAR);
}

/*---------------------------------------------------------------------------*/

static int i_pchar(const Type *t)
{
    return t != NULL && t->k == T_PTR && t->base != NULL && t->base->k == T_CHAR;
}

/*---------------------------------------------------------------------------*/

static int i_pwchar(const Type *t)
{
    return t != NULL && t->k == T_PTR && t->base != NULL && t->base->k == T_WCHAR;
}

/* An array of Char or WideChar, its text up to its #0 */
static int i_charr(const Type *t)
{
    return t != NULL && t->k == T_ARRAY && t->base != NULL && (t->base->k == T_CHAR || t->base->k == T_WCHAR);
}

/* A constant string of one character that a WideChar holds: its number, or -1 */
static int64_t i_onewide(const Node *e)
{
    int i = 0;
    uint32_t c;
    if (e->k != E_CONST || e->v.k != V_STR || e->v.slen < 2)
        return -1;
    c = np_u8next(e->v.s, e->v.slen, &i);
    return i == e->v.slen && c < 0x10000 ? (int64_t)c : -1;
}

/*---------------------------------------------------------------------------*/

/* May e go where a to is wanted (assignment, value parameter)? */
static Node **i_match_args(P *p, Node **args, int nargs, Param *params, int nparams, int report, int *score, Pos pos, const char *name);

/* A record with members (methods, operators ...) */
static int i_advrec(const Type *t)
{
    return t != NULL && t->k == T_RECORD && t->members != NULL;
}

/*---------------------------------------------------------------------------*/

/* Whether an operator on a and b may be a record's or a global operator's (Free Pascal's
   operator + (A, B: TVec) R: TVec): a record, or with global operators, a structured type */
static int i_opable(const Type *t)
{
    return t != NULL && (t->k == T_RECORD || t->k == T_OBJECT || t->k == T_CLASS || t->k == T_ARRAY || t->k == T_DYN || t->k == T_INTF);
}

static int i_ops(P *p, const Type *a, const Type *b)
{
    return i_advrec(a) || i_advrec(b) || (p->np->globalops && (i_opable(a) || i_opable(b)));
}

/*---------------------------------------------------------------------------*/

/*
 * A record's class operator (key "operator <name>") of the operands' types that
 * takes args: its call (a static method), or NULL. result: the type the result
 * must be (Implicit, Explicit), or NULL.
 */
static Node *i_op_call(P *p, const char *name, Node **args, int nargs, Type *result, Pos pos)
{
    const char *key = ar_printf(p->np, "operator %s", np_lower(p->np, name));
    Sym *best = NULL;
    int bestscore = -1, i;
    Type *seen[3] = {NULL, NULL, NULL};
    Node *n;
    /* the operands' records' operators, then Free Pascal's global ones (i = -1) */
    for (i = 0; i <= nargs + (result != NULL ? 1 : 0) && i <= 3; i++)
    {
        int global = i == nargs + (result != NULL ? 1 : 0) || i == 3;
        Type *t = global ? NULL : i < nargs ? args[i]->ty : result;
        Sym *s, *first;
        if (global)
        {
            if (!p->np->globalops)
                continue;
            first = p_lookup(p, key, NULL);
        }
        else
        {
            if (!i_advrec(t) || t == seen[0] || t == seen[1])
                continue;
            seen[i] = t;
            first = scope_find(t->members, key);
        }
        for (s = first; s != NULL; s = s->overload)
        {
            int score;
            if (s->k != SK_PROC || s->proc->nparams != nargs)
                continue;
            if (result != NULL && !type_same(s->proc->result, result))
                continue;
            (void)i_match_args(p, args, nargs, s->proc->params, s->proc->nparams, 0, &score, pos, s->name);
            if (score > bestscore)
            {
                best = s;
                bestscore = score;
            }
        }
    }
    if (best == NULL || bestscore < 0)
        return NULL;
    n = node_new(p, E_CALL, pos);
    n->sym = best;
    n->args = i_match_args(p, args, nargs, best->proc->params, best->proc->nparams, 1, &bestscore, pos, best->name);
    n->nargs = best->proc->nparams;
    n->ty = best->proc->result;
    return n;
}

/*---------------------------------------------------------------------------*/

/* Free Pascal's operator Enumerator of c's type: its call, or NULL */
Node *p_enumerator(P *p, Node *c, Pos pos)
{
    return p->np->globalops ? i_op_call(p, "Enumerator", &c, 1, NULL, pos) : NULL;
}

/*---------------------------------------------------------------------------*/

/* A record's Implicit (or, explicit, also its Explicit) operator from e's type to to: its call, or NULL */
static Node *i_conv_op(P *p, Node *e, Type *to, int explicit)
{
    static int within;
    Node *n = NULL;
    /* (a conversion operator's own argument is not converted by another one) */
    if (within || to == NULL || e->ty == NULL || type_same(e->ty, to) || !i_ops(p, to, e->ty))
        return NULL;
    within = 1;
    if (explicit)
        n = i_op_call(p, "Explicit", &e, 1, to, e->pos);
    if (n == NULL)
        n = i_op_call(p, "Implicit", &e, 1, to, e->pos);
    within = 0;
    return n;
}

/*---------------------------------------------------------------------------*/

/* System's TGUID */
static int i_isguid(P *p, const Type *t)
{
    return t != NULL && t->k == T_RECORD && t->nfields == 4 && t->unit == p->np->sysunit && t->tsym != NULL && np_eq(t->tsym->name, "TGUID");
}

/* '{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}' as a TGUID constant, or NULL */
static Node *i_guid_node(P *p, Type *t, const char *g, Pos pos)
{
    static const int at[16] = {1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 29, 31, 33, 35};
    unsigned v[16];
    Node *n, *d4;
    int i;
    if (g == NULL || strlen(g) != 38 || g[0] != '{' || g[37] != '}' || g[9] != '-' || g[14] != '-' || g[19] != '-' || g[24] != '-')
        return NULL;
    for (i = 0; i < 16; i++)
    {
        const char *hex = "0123456789abcdef";
        const char *h = strchr(hex, tolower((unsigned char)g[at[i]])), *l = strchr(hex, tolower((unsigned char)g[at[i] + 1]));
        if (h == NULL || l == NULL)
            return NULL;
        v[i] = (unsigned)((h - hex) << 4 | (l - hex));
    }
    n = node_new(p, E_AGG, pos);
    n->ty = t;
    n->nargs = 4;
    n->args = ar_alloc(p->np, sizeof(Node *) * 4);
    n->args[0] = i_int_node(p, (int64_t)v[0] << 24 | v[1] << 16 | v[2] << 8 | v[3], t->fields[0]->ty, pos);
    n->args[1] = i_int_node(p, v[4] << 8 | v[5], t->fields[1]->ty, pos);
    n->args[2] = i_int_node(p, v[6] << 8 | v[7], t->fields[2]->ty, pos);
    d4 = n->args[3] = node_new(p, E_AGG, pos);
    d4->ty = t->fields[3]->ty;
    d4->nargs = 8;
    d4->args = ar_alloc(p->np, sizeof(Node *) * 8);
    for (i = 0; i < 8; i++)
        d4->args[i] = i_int_node(p, v[8 + i], d4->ty->base, pos);
    return n;
}

/*---------------------------------------------------------------------------*/

int p_assignable(P *p, Type *to, Node *e)
{
    Type *from = e->ty;
    if (to == NULL || from == NULL)
        return 1;
    if (type_same(to, from))
        return 1;
    /* a routine or method for a "reference to" */
    if (to->k == T_INTF && to->isref && i_ref_closure(p, e, to) != NULL)
        return 1;
    /* an interface's name where a TGUID is wanted */
    if (i_isguid(p, to) && e->k == E_CONST && ((e->v.k == V_CLASS && e->v.cls->k == T_INTF && e->v.cls->guid != NULL) || (e->v.k == V_STR && e->v.slen == 38)))
        return 1;
    /* a record's Implicit operator */
    if (i_ops(p, to, from) && i_conv_op(p, e, to, 0) != NULL)
        return 1;
    switch (to->k)
    {
    case T_INT:
        return from->k == T_INT;
    case T_BOOL:
        return from->k == T_BOOL;
    case T_CHAR:
    case T_WCHAR:
        return from->k == T_CHAR || from->k == T_WCHAR || (to->k == T_WCHAR && i_onewide(e) >= 0);
    case T_ENUM:
        return from->k == T_ENUM && type_host(from) == type_host(to);
    case T_REAL:
        return from->k == T_REAL || from->k == T_INT;
    case T_STR:
    case T_SSTR:
        return i_strlike(from) || i_pchar(from) || i_pwchar(from) || (i_charr(from) && e->lvalue);
    case T_ARRAY:
        /* an array of the same bounds and element (Free Pascal: a row of a two-dimensional array) */
        if (from->k == T_ARRAY)
            return from->lo == to->lo && from->hi == to->hi && type_same(from->base, to->base);
        /* a string into an array of Char (Free Pascal): its characters, then #0s */
        return i_charr(to) && (i_strlike(from) || i_pchar(from) || i_pwchar(from));
    case T_CLASS:
        return from->k == T_NIL || (from->k == T_CLASS && class_descends(from, to));
    case T_CLASSREF:
        return from->k == T_NIL || (from->k == T_CLASSREF && class_descends(from->base, to->base));
    case T_INTF:
        /* nil, the interface or one descended from it, an object of a class that implements it */
        return from->k == T_NIL || (from->k == T_INTF && class_descends(from, to)) || (from->k == T_CLASS && class_implements(from, to));
    case T_OBJECT:
        /* Turbo Pascal: a descendant's value goes into an ancestor's variable */
        return from->k == T_OBJECT && class_descends(from, to);
    case T_PTR:
        if (from->k == T_NIL)
            return 1;
        if (from->k == T_PTR && (to->base == NULL || from->base == NULL))
            return 1;
        if (to->base == NULL && (from->k == T_CLASS || from->k == T_CLASSREF || from->k == T_INTF))
            return 1;
        /* Turbo Pascal: a pointer to a descendant object is a pointer to its ancestor */
        if (from->k == T_PTR && to->base->k == T_OBJECT && from->base->k == T_OBJECT && class_descends(from->base, to->base))
            return 1;
        if ((i_pchar(to) || i_pwchar(to)) && e->k == E_CONST && (e->v.k == V_STR || from->k == T_CHAR))
            return 1;
        /* a zero-based array of Char is a PChar (Free Pascal, Delphi) */
        if ((i_pchar(to) || i_pwchar(to)) && i_charr(from) && from->base->k == to->base->k && from->lo == 0 && e->lvalue)
            return 1;
        /* an open array is a pointer to its first element (Free Pascal) */
        if (from->k == T_OPEN && to->base != NULL && from->base != NULL && type_same(to->base, from->base))
            return 1;
        if (to->base == NULL && (from->k == T_PROC || e->k == E_PROCREF))
            return 1;
        /* Turbo Pascal's @Proc is an untyped pointer: any pointer type takes it (ObjectGEM's
           ForEach(@SendXAccExit), a PIterationProc) */
        if (MODE_OLD(p_mode(p)) && e->k == E_PROCREF && e->a == NULL)
            return 1;
        if (from->k == T_PTR)
            return type_same(to->base, from->base);
        return 0;
    case T_PROC:
        if (to->ofobject && e->k == E_CALL && e->noparens && e->a != NULL && e->sym != NULL)
        {
            /* obj.Method as a value */
            Type *mt = i_proc_type(p, e->sym->proc);
            return type_same(to, mt);
        }
        return from->k == T_NIL || (from->k == T_PROC && type_same(to, from)) || (from->k == T_PTR && from->base == NULL && !to->ofobject);
    case T_DYN:
    {
        /* [a, b, c]: a new array of these */
        Node *list = e->k == E_SETCONS ? e : (e->k == E_CONST && e->v.k == V_SET && e->a != NULL) ? e->a : NULL;
        if (list != NULL)
        {
            int i;
            for (i = 0; i < list->nargs; i++)
            {
                if (list->args[i]->k == E_RANGE || !p_assignable(p, to->base, list->args[i]))
                    return 0;
            }
            return 1;
        }
        /* [] */
        if (from->k == T_SET && from->base == NULL)
            return 1;
        return from->k == T_NIL || (from->k == T_DYN && type_same(to->base, from->base));
    }
    case T_SET:
        /* sets of the same host type; sets of integers whatever their integer type (set of Byte, [cmCut, cmCopy]) */
        return from->k == T_SET && (from->base == NULL || to->base == NULL || type_host(from->base) == type_host(to->base) ||
                                    (type_host(from->base)->k == T_INT && type_host(to->base)->k == T_INT));
    case T_OPEN:
    {
        /* [a, b, c]: each element must fit; array of const takes anything */
        Node *list = e->k == E_SETCONS ? e : (e->k == E_CONST && e->v.k == V_SET && e->a != NULL) ? e->a : NULL;
        if (list != NULL)
        {
            int i;
            if (to->base == p->np->t_varrec)
                return 1;
            for (i = 0; i < list->nargs; i++)
            {
                if (list->args[i]->k == E_RANGE || !p_assignable(p, to->base, list->args[i]))
                    return 0;
            }
            return 1;
        }
        return (from->k == T_ARRAY || from->k == T_DYN || from->k == T_OPEN) && type_same(to->base, from->base);
    }
    case T_UNTYPED:
        return 1;
    default:
        return 0;
    }
}

/*---------------------------------------------------------------------------*/

/* Copy(open), the open array's elements as a new dynamic array of type to */
static Node *i_newarray(P *p, Node *open, Type *to, Pos pos)
{
    Node *c = node_new(p, E_BUILTIN, pos);
    c->op = B_COPY;
    c->nargs = 1;
    c->args = ar_alloc(p->np, sizeof(Node *));
    c->args[0] = open;
    c->ty = to;
    return c;
}

static Node *i_conv_node(P *p, Node *e, Type *to)
{
    Node *c = node_new(p, E_CONV, e->pos);
    c->a = e;
    c->ty = to;
    return c;
}

/*---------------------------------------------------------------------------*/

Node *p_convert(P *p, Node *e, Type *to, const char *what)
{
    Type *from = e->ty;
    if (to == NULL || from == NULL || e == NULL)
        return e;
    /* a record's Implicit operator */
    if (i_ops(p, to, from) && !type_same(to, from))
    {
        Node *c = i_conv_op(p, e, to, 0);
        if (c != NULL)
            return c;
    }
    /* "reference to": the same kind of reference as it is; a routine or method as one */
    if (to->k == T_INTF && to->isref)
    {
        Node *c;
        if (from->k == T_INTF && from->isref && type_same(to, from))
            return e;
        if ((c = i_ref_closure(p, e, to)) != NULL)
            return c;
    }
    /* a function's reference where its value is wanted: called */
    if (from->k == T_INTF && from->isref && from->nparams == 0 && from->result != NULL && !(to->k == T_INTF && to->isref) && to->k != T_NIL)
    {
        Node fake = {0};
        fake.k = E_VAR;
        fake.ty = from->result;
        if (p_assignable(p, to, &fake))
            return p_convert(p, i_ref_call(p, e, 0, e->pos), to, what);
    }
    if (e->k == E_CALL && e->field == 99 && to->k != T_PROC)
    {
        np_error(p->np, e->pos, "'%s' needs arguments", e->sym->name);
        return e;
    }
    /* a routine as a value, written without @; a method with its object */
    if (to->k == T_PROC && e->k == E_CALL && e->noparens && e->sym != NULL && e->field != 99 && type_same(to, from) && !type_same(to, i_proc_type(p, e->sym->proc)))
        return e; /* a function whose result is such a routine: called (Decide := DecideWhat) */
    if (to->k == T_PROC && e->k == E_CALL && e->noparens && e->sym != NULL)
    {
        Node *r = node_new(p, E_PROCREF, e->pos);
        r->sym = e->sym;
        r->a = e->a;
        r->nodispatch = e->nodispatch;
        r->ty = i_proc_type(p, e->sym->proc);
        e = r;
        from = r->ty;
    }
    if (e->k == E_PROCREF && to->k == T_PROC && !type_same(to, e->ty))
    {
        np_error(p->np, e->pos, "'%s' does not have the parameters %s needs", e->sym->name, what);
        return e;
    }
    if (!p_assignable(p, to, e))
    {
        np_error(p->np, e->pos, "%s needs %s, not %s", what, type_name(p->np, to), type_name(p->np, from));
        return e;
    }
    /* a string in another code page (AnsiString(CP), UTF8String): a constant's bytes converted
       now, the others when the program runs (from the bytes' own code page); RawByteString takes
       a string as it is */
    if (to->k == T_STR && to->cp != 65535 && (from->k == T_STR ? type_cp(from) != type_cp(to) : type_cp(to) != 65001) && p_assignable(p, to, e))
    {
        if (e->k == E_CONST && (e->v.k == V_STR || from->k == T_CHAR))
        {
            /* (a constant's bytes: a string's in its type's code page, a character's UTF-8 first) */
            Node *c = p_const_node(p, to, e->pos);
            const char *b;
            int bl, fcp, n;
            if (from->k == T_STR)
            {
                b = e->v.s;
                bl = e->v.slen;
                fcp = type_cp(from) == 65535 ? 65001 : type_cp(from);
            }
            else
            {
                Node *s = p_convert(p, e, p->np->t_str, what);
                b = s->v.s;
                bl = s->v.slen;
                fcp = 65001;
            }
            c->v.k = V_STR;
            c->v.s = np_cpconv(p->np, b, bl, fcp, type_cp(to), &n);
            c->v.slen = n;
            return c;
        }
        {
            /* (anything else a string first: its conversion does not come back here) */
            Node *s = from->k == T_STR ? e : p_convert(p, e, p->np->t_str, what);
            Node *c = node_new(p, E_CONV, e->pos);
            c->a = s;
            c->ty = to;
            c->op = 70;
            return c;
        }
    }
    if (i_isguid(p, to) && e->k == E_CONST && (e->v.k == V_CLASS || e->v.k == V_STR))
    {
        Node *g = i_guid_node(p, to, e->v.k == V_CLASS ? e->v.cls->guid : ar_strndup(p->np, e->v.s, (size_t)e->v.slen), e->pos);
        if (g != NULL)
            return g;
        np_error(p->np, e->pos, "a GUID is written '{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}'");
        return e;
    }
    /* constants: folded to the wanted type */
    if (e->k == E_CONST)
    {
        if (to->k == T_REAL && e->v.k == V_INT)
        {
            Node *r = i_real_node(p, (double)e->v.i, e->pos);
            r->ty = to;
            return r;
        }
        if (to->k == T_WCHAR && e->v.k == V_STR)
        {
            Node *c = p_const_node(p, to, e->pos);
            c->v.k = V_INT;
            c->v.i = i_onewide(e);
            return c;
        }
        if (type_ordinal(to) && e->v.k == V_INT)
        {
            /* Turbo Pascal and the Atari's Pascals: $E0000000 is a LongInt's bits (ObjectGEM's flags) */
            if (MODE_OLD(p_mode(p)) && p_mode(p) != MODE_FPC && to->k == T_INT && to->size == 4 && !to->isunsigned &&
                e->v.i > 0x7FFFFFFFLL && e->v.i <= 0xFFFFFFFFLL)
            {
                Node *c = p_const_node(p, to, e->pos);
                c->v = e->v;
                c->v.i = (int64_t)(int32_t)(uint32_t)e->v.i;
                return c;
            }
            if (e->wraps && to->k == T_INT && to->size == 4 && (e->v.i < to->lo || e->v.i > to->hi))
            {
                /* I := 1 shl 31 (Free Pascal only warns) */
                Node *c = p_const_node(p, to, e->pos);
                c->v = e->v;
                c->v.i = to->isunsigned ? (int64_t)(uint32_t)e->v.i : (int64_t)(int32_t)(uint32_t)e->v.i;
                return c;
            }
            if ((e->v.i < to->lo || e->v.i > to->hi) && !(to->size == 8 && to->isunsigned))
                np_error(p->np, e->pos, "the value %lld is outside %s (%lld..%lld)", (long long)e->v.i, type_name(p->np, to), (long long)to->lo, (long long)to->hi);
            return e;
        }
        if ((to->k == T_STR || to->k == T_SSTR) && (e->v.k == V_STR || from->k == T_CHAR))
        {
            Node *s = p_const_node(p, to, e->pos);
            s->v.k = V_STR;
            if (e->v.k == V_STR)
            {
                s->v.s = e->v.s;
                s->v.slen = e->v.slen;
            }
            else
            {
                char c = (char)e->v.i;
                s->v.s = ar_strndup(p->np, &c, 1);
                s->v.slen = 1;
            }
            if (to->k == T_SSTR && s->v.slen > to->sslen)
                s->v.slen = to->sslen;
            return s;
        }
        if ((i_pchar(to) || i_pwchar(to)) && (e->v.k == V_STR || from->k == T_CHAR))
        {
            Node *s = p_const_node(p, to, e->pos);
            s->v.k = V_STR;
            if (e->v.k == V_STR)
            {
                s->v.s = e->v.s;
                s->v.slen = e->v.slen;
            }
            else
            {
                char c = (char)e->v.i;
                s->v.s = ar_strndup(p->np, &c, 1);
                s->v.slen = 1;
            }
            return s;
        }
    }
    if (type_same(to, from))
        return e;
    /* an array of the same shape: its bytes as the type */
    if (to->k == T_ARRAY && from->k == T_ARRAY)
        return i_conv_node(p, e, to);
    /* Pure Pascal's @Proc as a pointer goes to the system (an AES USERBLK's ub_code, Psignal's
       handler), which calls it with C's arguments on the stack: only the parameters Pure
       Pascal passes on the stack are C's (ObjectGEM's DrawStatic(dummy1, dummy2: pointer;
       parm: PARMBLKPtr)); emit.c's np_cb_ takes those */
    if (to->k == T_PTR && e->k == E_PROCREF && e->a == NULL && e->field != 2 && p_mode(p) == MODE_PUREPASCAL)
        e->cthunk = 1;
    /* @Proc as a typed pointer (Turbo Pascal's untyped @): a conversion C sees */
    if (to->k == T_PTR && to->base != NULL && e->k == E_PROCREF && e->a == NULL)
        return i_conv_node(p, e, to);
    /* a string into a zero-based array of Char: a constant as a PChar first */
    if (to->k == T_ARRAY && to->base != NULL && to->base->k == T_CHAR && from->k != T_ARRAY)
    {
        if (e->k == E_CONST && (e->v.k == V_STR || from->k == T_CHAR))
            e = p_convert(p, e, p->np->t_pchar, what);
        else if (i_pwchar(from))
            e = p_convert(p, e, p->np->t_str, what);
        return i_conv_node(p, e, to);
    }
    /* ... of WideChar: as a string, which becomes UTF-16 */
    if (i_charr(to) && from->k != T_ARRAY)
        return i_conv_node(p, p_convert(p, e, p->np->t_str, what), to);
    switch (to->k)
    {
    case T_DYN:
        if (from->k == T_SET || e->k == E_SETCONS)
        {
            Node *list = e->k == E_SETCONS ? e : (e->k == E_CONST && e->v.k == V_SET && e->a != NULL) ? e->a : NULL;
            Node *c;
            Type *open;
            if (list == NULL || list->nargs == 0)
            {
                c = node_new(p, E_CONST, e->pos);
                c->ty = p->np->t_nil;
                c->v.k = V_NIL;
                return c;
            }
            open = type_new(p->np, T_OPEN);
            open->base = to->base;
            return i_newarray(p, p_convert(p, e, open, what), to, e->pos);
        }
        return e;
    case T_OPEN:
    {
        Node *list = e->k == E_SETCONS ? e : (e->k == E_CONST && e->v.k == V_SET && e->a != NULL) ? e->a : NULL;
        if (list != NULL)
        {
            /* [a, b, c] as an open array: its elements as the parameter's */
            Node *r = node_new(p, E_ARRCONS, e->pos);
            int i;
            r->ty = to;
            r->nargs = list->nargs;
            r->args = ar_alloc(p->np, sizeof(Node *) * (size_t)(list->nargs ? list->nargs : 1));
            for (i = 0; i < list->nargs; i++)
                r->args[i] = to->base == p->np->t_varrec ? list->args[i] : p_convert(p, list->args[i], to->base, "the element");
            return r;
        }
        return e;
    }
    case T_CLASS:
    case T_CLASSREF:
    case T_OBJECT:
    case T_INTF:
        /* a class's name stays a constant (a typed constant's table of classes) */
        if (to->k == T_CLASSREF && e->k == E_CONST && e->v.k == V_CLASS)
        {
            Node *c = node_new(p, E_CONST, e->pos);
            *c = *e;
            c->ty = to;
            return c;
        }
        /* to an ancestor: C needs the cast; an object to an interface: its class's table for it */
        if (from->k != T_NIL)
            return i_conv_node(p, e, to);
        return e;
    case T_PTR:
        if (from->k == T_PTR && to->base != NULL && from->base != NULL && to->base != from->base)
            return i_conv_node(p, e, to);
        if (from->k == T_ARRAY)
            return i_conv_node(p, e, to); /* array of Char as PChar: its first element's address */
        if (to->base == NULL && (from->k == T_CLASS || from->k == T_CLASSREF || from->k == T_INTF))
            return i_conv_node(p, e, to);
        return e;
    case T_REAL:
        if (from->k == T_INT || (from->k == T_REAL && from->isreal32 != to->isreal32))
            return i_conv_node(p, e, to);
        return e;
    case T_STR:
    case T_SSTR:
        if (from->k != to->k || from->k == T_CHAR || from->k == T_WCHAR || i_pchar(from) || i_pwchar(from) || from->k == T_ARRAY)
            return i_conv_node(p, e, to);
        return e;
    case T_SET:
        if (from->base == NULL)
        {
            /* [] to a set type: just the type */
            Node *c = i_conv_node(p, e, to);
            return c;
        }
        return e;
    default:
        return e;
    }
}

/*---------------------------------------------------------------------------*/

void p_check_lvalue(P *p, Node *e, const char *what)
{
    if (!e->lvalue)
        np_error(p->np, e->pos, "%s needs a variable on the left", what);
}

/*---------------------------------------------------------------------------*/
/* Folding */

static int i_set_has(const Val *v, int64_t i)
{
    return i >= 0 && i < 256 && (v->set[i >> 3] & (1 << (i & 7)));
}

static Node *i_fold_binop(P *p, int op, Node *a, Node *b, Type *ty, Pos pos)
{
    Node *n;
    if (a->k != E_CONST || b->k != E_CONST)
        return NULL;
    if (a->v.k == V_INT && b->v.k == V_INT && ty->k != T_REAL && ty->k != T_STR && ty->k != T_SSTR)
    {
        int64_t x = a->v.i, y = b->v.i, r = 0;
        switch (op)
        {
        case TK_PLUS:
            r = (int64_t)((uint64_t)x + (uint64_t)y);
            break;
        case TK_MINUS:
            r = (int64_t)((uint64_t)x - (uint64_t)y);
            break;
        case TK_STAR:
            r = (int64_t)((uint64_t)x * (uint64_t)y);
            break;
        case KW_DIV:
            if (y == 0)
            {
                np_error(p->np, pos, "division by zero");
                return NULL;
            }
            r = x / y;
            break;
        case KW_MOD:
            if (y == 0)
            {
                np_error(p->np, pos, "division by zero");
                return NULL;
            }
            r = x % y;
            break;
        case KW_AND:
            r = ty->k == T_BOOL ? (x && y) : (x & y);
            break;
        case KW_OR:
            r = ty->k == T_BOOL ? (x || y) : (x | y);
            break;
        case KW_XOR:
            r = ty->k == T_BOOL ? ((x != 0) != (y != 0)) : (x ^ y);
            break;
        case KW_SHL:
            r = (int64_t)((uint64_t)x << (y & 63));
            break;
        case KW_SHR:
            r = a->ty->size == 8 ? (int64_t)((uint64_t)x >> (y & 63)) : (int64_t)(((uint64_t)x & 0xFFFFFFFFu) >> (y & 31));
            break;
        case TK_EQ:
            r = x == y;
            break;
        case TK_NE:
            r = x != y;
            break;
        case TK_LT:
            r = x < y;
            break;
        case TK_GT:
            r = x > y;
            break;
        case TK_LE:
            r = x <= y;
            break;
        case TK_GE:
            r = x >= y;
            break;
        default:
            return NULL;
        }
        /* Constants are worked out wide, as Turbo Pascal (LongInt), Delphi and Free Pascal
         * (Int64) do: 128*1024*128 is 16777216 even where Integer is 16-bit */
        if (ty->k == T_INT && (op == TK_PLUS || op == TK_MINUS || op == TK_STAR) && (r < ty->lo || r > ty->hi) &&
            !(ty->size == 8 && ty->isunsigned))
            return i_int_node(p, r, NULL, pos);
        n = i_int_node(p, r, ty, pos);
        if (ty->k == T_INT)
        {
            /* Integer arithmetic wraps in its type, as the program would */
            if (ty->size == 2)
                n->v.i = ty->isunsigned ? (int64_t)(uint16_t)r : (int64_t)(int16_t)r;
            else if (ty->size == 4)
                n->v.i = ty->isunsigned ? (int64_t)(uint32_t)r : (int64_t)(int32_t)r;
            else if (ty->size == 1)
                n->v.i = ty->isunsigned ? (int64_t)(uint8_t)r : (int64_t)(int8_t)r;
            if (ty == p->np->t_int16 || ty == p->np->t_int32)
                n->ty = ty;
        }
        return n;
    }
    if ((a->v.k == V_INT || a->v.k == V_REAL) && (b->v.k == V_INT || b->v.k == V_REAL) && a->ty->k != T_CHAR && b->ty->k != T_CHAR)
    {
        double x = a->v.k == V_REAL ? a->v.r : (double)a->v.i;
        double y = b->v.k == V_REAL ? b->v.r : (double)b->v.i;
        switch (op)
        {
        case TK_PLUS:
            return i_real_node(p, x + y, pos);
        case TK_MINUS:
            return i_real_node(p, x - y, pos);
        case TK_STAR:
            return i_real_node(p, x * y, pos);
        case TK_SLASH:
            return i_real_node(p, x / y, pos);
        case TK_EQ:
            return i_int_node(p, x == y, p->np->t_bool, pos);
        case TK_NE:
            return i_int_node(p, x != y, p->np->t_bool, pos);
        case TK_LT:
            return i_int_node(p, x < y, p->np->t_bool, pos);
        case TK_GT:
            return i_int_node(p, x > y, p->np->t_bool, pos);
        case TK_LE:
            return i_int_node(p, x <= y, p->np->t_bool, pos);
        case TK_GE:
            return i_int_node(p, x >= y, p->np->t_bool, pos);
        default:
            return NULL;
        }
    }
    /* strings and characters */
    if ((a->v.k == V_STR || a->ty->k == T_CHAR) && (b->v.k == V_STR || b->ty->k == T_CHAR))
    {
        char ca = (char)a->v.i, cb = (char)b->v.i;
        const char *sa = a->v.k == V_STR ? a->v.s : &ca;
        const char *sb = b->v.k == V_STR ? b->v.s : &cb;
        int la = a->v.k == V_STR ? a->v.slen : 1;
        int lb = b->v.k == V_STR ? b->v.slen : 1;
        int c, m = la < lb ? la : lb;
        if (op == TK_PLUS)
        {
            char *s = ar_alloc(p->np, (size_t)(la + lb + 1));
            memcpy(s, sa, (size_t)la);
            memcpy(s + la, sb, (size_t)lb);
            n = p_const_node(p, ty, pos);
            n->v.k = V_STR;
            n->v.s = s;
            n->v.slen = la + lb;
            return n;
        }
        c = memcmp(sa, sb, (size_t)m);
        if (c == 0)
            c = la < lb ? -1 : la > lb ? 1 : 0;
        switch (op)
        {
        case TK_EQ:
            return i_int_node(p, c == 0, p->np->t_bool, pos);
        case TK_NE:
            return i_int_node(p, c != 0, p->np->t_bool, pos);
        case TK_LT:
            return i_int_node(p, c < 0, p->np->t_bool, pos);
        case TK_GT:
            return i_int_node(p, c > 0, p->np->t_bool, pos);
        case TK_LE:
            return i_int_node(p, c <= 0, p->np->t_bool, pos);
        case TK_GE:
            return i_int_node(p, c >= 0, p->np->t_bool, pos);
        default:
            return NULL;
        }
    }
    if (a->v.k == V_SET && b->v.k == V_SET)
    {
        int i, r = 1;
        n = p_const_node(p, ty, pos);
        n->v.k = V_SET;
        for (i = 0; i < 32; i++)
        {
            switch (op)
            {
            case TK_PLUS:
                n->v.set[i] = a->v.set[i] | b->v.set[i];
                break;
            case TK_MINUS:
                n->v.set[i] = a->v.set[i] & ~b->v.set[i];
                break;
            case TK_STAR:
                n->v.set[i] = a->v.set[i] & b->v.set[i];
                break;
            case TK_EQ:
                r &= a->v.set[i] == b->v.set[i];
                break;
            case TK_NE:
                r &= a->v.set[i] == b->v.set[i];
                break;
            case TK_LE:
                r &= (a->v.set[i] & ~b->v.set[i]) == 0;
                break;
            case TK_GE:
                r &= (b->v.set[i] & ~a->v.set[i]) == 0;
                break;
            default:
                return NULL;
            }
        }
        if (op == TK_EQ || op == TK_LE || op == TK_GE)
            return i_int_node(p, r, p->np->t_bool, pos);
        if (op == TK_NE)
            return i_int_node(p, !r, p->np->t_bool, pos);
        return n;
    }
    if (op == KW_IN && a->v.k == V_INT && b->v.k == V_SET)
        return i_int_node(p, i_set_has(&b->v, a->v.i), p->np->t_bool, pos);
    return NULL;
}

/*---------------------------------------------------------------------------*/

static Node *i_binop(P *p, int op, Node *a, Node *b, Pos pos)
{
    Type *ta = a->ty, *tb = b->ty, *ty = NULL, *opty = NULL;
    Node *n, *f;
    int cmp = op == TK_EQ || op == TK_NE || op == TK_LT || op == TK_GT || op == TK_LE || op == TK_GE;
    if (ta == NULL || tb == NULL)
        return a;
    /* a record's class operator, or a global one */
    if (i_ops(p, ta, tb))
    {
        const char *name = NULL;
        Node *args[2];
        switch (op)
        {
        case TK_PLUS: name = "Add"; break;
        case TK_MINUS: name = "Subtract"; break;
        case TK_STAR: name = "Multiply"; break;
        case TK_SLASH: name = "Divide"; break;
        case KW_DIV: name = "IntDivide"; break;
        case KW_MOD: name = "Modulus"; break;
        case TK_EQ: name = "Equal"; break;
        case TK_NE: name = "NotEqual"; break;
        case TK_LT: name = "LessThan"; break;
        case TK_LE: name = "LessThanOrEqual"; break;
        case TK_GT: name = "GreaterThan"; break;
        case TK_GE: name = "GreaterThanOrEqual"; break;
        case KW_AND: name = "LogicalAnd"; break;
        case KW_OR: name = "LogicalOr"; break;
        case KW_XOR: name = "LogicalXor"; break;
        case KW_SHL: name = "LeftShift"; break;
        case KW_SHR: name = "RightShift"; break;
        case KW_IN: name = "In"; break;
        default: break;
        }
        args[0] = a;
        args[1] = b;
        if (name != NULL && (n = i_op_call(p, name, args, 2, NULL, pos)) != NULL)
            return n;
        /* a <> b without an operator of its own: not (a = b), as Free Pascal */
        if (op == TK_NE && (f = i_op_call(p, "Equal", args, 2, NULL, pos)) != NULL && f->ty == p->np->t_bool)
        {
            n = node_new(p, E_UNOP, pos);
            n->op = KW_NOT;
            n->a = f;
            n->ty = f->ty;
            return n;
        }
        if ((op == KW_AND || op == KW_OR || op == KW_XOR) && (n = i_op_call(p, op == KW_AND ? "BitwiseAnd" : op == KW_OR ? "BitwiseOr" : "BitwiseXor", args, 2, NULL, pos)) != NULL)
            return n;
        if (name != NULL && (i_advrec(ta) || i_advrec(tb)))
        {
            np_error(p->np, pos, "no operator %s takes %s and %s", name, type_name(p->np, ta), type_name(p->np, tb));
            return a;
        }
    }
    if (op == KW_IS)
    {
        if (ta->k != T_CLASS)
            np_error(p->np, a->pos, "'is' needs an object of a class on its left");
        if (tb->k != T_CLASSREF)
            np_error(p->np, b->pos, "'is' needs a class on its right");
        n = node_new(p, E_BINOP, pos);
        n->op = op;
        n->a = a;
        n->b = b;
        n->ty = p->np->t_bool;
        n->opty = ta;
        return n;
    }
    /* a PWideChar, or an array of characters beside a string (S + FindData.cFileName): as a string */
    if (cmp && ta->k == T_WCHAR && i_onewide(b) >= 0)
    {
        b = p_convert(p, b, ta, "the comparison");
        tb = b->ty;
    }
    else if (cmp && tb->k == T_WCHAR && i_onewide(a) >= 0)
    {
        a = p_convert(p, a, tb, "the comparison");
        ta = a->ty;
    }
    if (cmp && (i_pchar(ta) || i_pwchar(ta)) && i_charr(tb) && b->lvalue && tb->base == ta->base)
    {
        b = p_convert(p, b, ta, "the comparison"); /* a PChar and an array of Char: where it begins */
        tb = b->ty;
    }
    else if (cmp && (i_pchar(tb) || i_pwchar(tb)) && i_charr(ta) && a->lvalue && ta->base == tb->base)
    {
        a = p_convert(p, a, tb, "the comparison");
        ta = a->ty;
    }
    if (op == TK_PLUS || cmp)
    {
        int sa = i_strlike(ta) || i_pchar(ta), sb = i_strlike(tb) || i_pchar(tb);
        int wa = (i_pwchar(ta) && (sb || i_pwchar(tb) || i_charr(tb)) && !(cmp && i_pwchar(tb))) || (i_charr(ta) && a->lvalue && (i_pwchar(tb) || sb));
        int wb = (i_pwchar(tb) && (sa || i_pwchar(ta) || i_charr(ta)) && !(cmp && i_pwchar(ta))) || (i_charr(tb) && b->lvalue && (i_pwchar(ta) || sa));
        if (wa)
        {
            a = p_convert(p, a, p->np->t_str, "the string operation");
            ta = a->ty;
        }
        if (wb)
        {
            b = p_convert(p, b, p->np->t_str, "the string operation");
            tb = b->ty;
        }
    }
    if (op == KW_IN)
    {
        if (tb->k != T_SET)
            np_error(p->np, b->pos, "'in' needs a set on its right");
        else if (!type_ordinal(ta))
            np_error(p->np, a->pos, "'in' needs an ordinal on its left");
        ty = p->np->t_bool;
        opty = ta;
    }
    else if (op == TK_PLUS && ((ta->k == T_DYN && (tb->k == T_DYN || tb->k == T_SET || b->k == E_SETCONS)) || ((ta->k == T_SET || a->k == E_SETCONS) && tb->k == T_DYN)))
    {
        /* two dynamic arrays, one after the other (Delphi) */
        ty = ta->k == T_DYN ? ta : tb;
        a = p_convert(p, a, ty, "the array");
        b = p_convert(p, b, ty, "the array");
        n = node_new(p, E_BUILTIN, pos);
        n->op = B_CONCAT;
        n->nargs = 2;
        n->args = ar_alloc(p->np, sizeof(Node *) * 2);
        n->args[0] = a;
        n->args[1] = b;
        n->ty = ty;
        return n;
    }
    else if (ta->k == T_SET || tb->k == T_SET)
    {
        if (ta->k != T_SET || tb->k != T_SET)
            np_error(p->np, pos, "a set and %s cannot be combined", type_name(p->np, ta->k == T_SET ? tb : ta));
        else if (ta->base != NULL && tb->base != NULL && type_host(ta->base) != type_host(tb->base) &&
                 !(type_host(ta->base)->k == T_INT && type_host(tb->base)->k == T_INT))
            np_error(p->np, pos, "the two sets hold different types");
        if (op != TK_PLUS && op != TK_MINUS && op != TK_STAR && op != TK_EQ && op != TK_NE && op != TK_LE && op != TK_GE)
            np_error(p->np, pos, "sets take + - * = <> <= >= and in");
        opty = ta->base != NULL ? ta : tb;
        ty = cmp ? p->np->t_bool : opty;
    }
    else if ((op == TK_PLUS || cmp) && (i_strlike(ta) || i_pchar(ta)) && (i_strlike(tb) || i_pchar(tb)) &&
             !(cmp && i_pchar(ta) && i_pchar(tb)) && /* two PChars: their addresses */
             (ta->k == T_STR || ta->k == T_SSTR || tb->k == T_STR || tb->k == T_SSTR || op == TK_PLUS || i_pchar(ta) || i_pchar(tb) || (ta->k != tb->k && !(ta->k == T_STR || tb->k == T_STR))))
    {
        /* strings: + joins them; Char + Char is a string too */
        if (cmp && (ta->k == T_CHAR || ta->k == T_WCHAR) && (tb->k == T_CHAR || tb->k == T_WCHAR))
        {
            ty = p->np->t_bool;
            opty = p->np->t_uint16;
        }
        else
        {
            Type *st = (ta->k == T_STR || tb->k == T_STR || i_pchar(ta) || i_pchar(tb)) ? p->np->t_str : (ta->k == T_SSTR || tb->k == T_SSTR) ? p->np->t_sstr : i_strlit_type(p);
            if (a->k == E_CONST && b->k == E_CONST)
                st = (ta->k == T_STR || tb->k == T_STR) ? p->np->t_str : i_strlit_type(p);
            opty = st;
            ty = cmp ? p->np->t_bool : st;
            if (!(a->k == E_CONST && b->k == E_CONST))
            {
                a = p_convert(p, a, st, "the string operation");
                b = p_convert(p, b, st, "the string operation");
            }
        }
    }
    else if (op == TK_SLASH)
    {
        if ((ta->k != T_INT && ta->k != T_REAL) || (tb->k != T_INT && tb->k != T_REAL))
            np_error(p->np, pos, "'/' needs numbers");
        ty = p->np->t_real;
        opty = ty;
        if (ta->k == T_INT && a->k != E_CONST)
            a = i_conv_node(p, a, ty);
        if (tb->k == T_INT && b->k != E_CONST)
            b = i_conv_node(p, b, ty);
    }
    else if (op == TK_PLUS || op == TK_MINUS || op == TK_STAR || cmp)
    {
        if ((ta->k == T_REAL || tb->k == T_REAL) && (ta->k == T_INT || ta->k == T_REAL) && (tb->k == T_INT || tb->k == T_REAL))
        {
            opty = (ta->k == T_REAL && !ta->isreal32) || (tb->k == T_REAL && !tb->isreal32) || ta->k == T_INT || tb->k == T_INT ? p->np->t_real : p->np->t_single;
            ty = cmp ? p->np->t_bool : opty;
        }
        else if (ta->k == T_INT && tb->k == T_INT)
        {
            opty = p_int_common(p, ta, tb);
            ty = cmp ? p->np->t_bool : opty;
        }
        else if (cmp && type_ordinal(ta) && type_ordinal(tb) && type_host(ta)->k == type_host(tb)->k && (ta->k != T_ENUM || type_host(ta) == type_host(tb)))
        {
            ty = p->np->t_bool;
            opty = type_host(ta);
        }
        else if (cmp && (op == TK_EQ || op == TK_NE) && (ta->k == T_INTF || tb->k == T_INTF) && (ta->k == T_INTF || ta->k == T_NIL) && (tb->k == T_INTF || tb->k == T_NIL))
        {
            /* interfaces: the same object */
            ty = p->np->t_bool;
            opty = ta->k == T_INTF ? ta : tb;
        }
        else if (cmp && (op == TK_EQ || op == TK_NE) && (ta->k == T_PROC || tb->k == T_PROC) && ((ta->k == T_PROC && ta->ofobject) || (tb->k == T_PROC && tb->ofobject)))
        {
            /* a method pointer, with nil or another: their code and object */
            ty = p->np->t_bool;
            opty = ta->k == T_PROC ? ta : tb;
        }
        else if (cmp && (op == TK_EQ || op == TK_NE) &&
                 ((ta->k == T_PTR || ta->k == T_NIL || ta->k == T_PROC || ta->k == T_DYN || ta->k == T_CLASS || ta->k == T_CLASSREF || ta->k == T_INTF) &&
                  (tb->k == T_PTR || tb->k == T_NIL || tb->k == T_PROC || tb->k == T_DYN || tb->k == T_CLASS || tb->k == T_CLASSREF)))
        {
            ty = p->np->t_bool;
            opty = p->np->t_ptr;
        }
        else if (cmp && ta->k == T_PTR && tb->k == T_PTR)
        {
            /* pointers in order: addresses (Free Pascal, Turbo Pascal's offsets) */
            ty = p->np->t_bool;
            opty = p->np->t_ptr;
        }
        else if ((op == TK_PLUS || op == TK_MINUS) && ta->k == T_PTR && tb->k == T_INT &&
                 (i_pchar(ta) || i_pwchar(ta) || p_mode(p) == MODE_FPC || p->u->fpcdialect || (ta->base != NULL && ta->base == p->np->t_uint8)))
        {
            /* PChar + n; Free Pascal's pointer arithmetic (a typed pointer moves by its elements,
             * Pointer by bytes), and PByte's */
            ty = ta;
            opty = ta;
        }
        else if (op == TK_PLUS && ta->k == T_INT && tb->k == T_PTR && (i_pchar(tb) || i_pwchar(tb) || p_mode(p) == MODE_FPC || p->u->fpcdialect || (tb->base != NULL && tb->base == p->np->t_uint8)))
        {
            ty = tb;
            opty = tb;
        }
        else if (op == TK_MINUS && ta->k == T_PTR && tb->k == T_PTR)
        {
            ty = p->np->t_nint;
            opty = ta;
        }
        else if (cmp && ta->k == T_ARRAY && ta->base != NULL && ta->base->k == T_CHAR &&
                 ((tb->k == T_ARRAY && tb->base != NULL && tb->base->k == T_CHAR && type_count(ta) == type_count(tb)) ||
                  (b->k == E_CONST && b->v.k == V_STR && b->v.slen == type_count(ta) && ta->lo == 0)))
        {
            /* packed arrays of Char, as ISO Pascal's strings: their characters in order (ObjectGEM's
               cookie IDs) */
            ty = p->np->t_bool;
            opty = ta;
            b = p_convert(p, b, ta, "the comparison");
        }
        else
        {
            np_error(p->np, pos, "%s and %s cannot be combined with %s", type_name(p->np, ta), type_name(p->np, tb), tok_name((Tok)op));
            ty = cmp ? p->np->t_bool : ta;
            opty = ta;
        }
    }
    else if (op == KW_DIV || op == KW_MOD || op == KW_SHL || op == KW_SHR)
    {
        if (ta->k != T_INT || tb->k != T_INT)
            np_error(p->np, pos, "%s needs integers", tok_name((Tok)op));
        ty = op == KW_SHL || op == KW_SHR ? (ta->k == T_INT ? p_int_common(p, ta, ta) : ta) : (ta->k == T_INT && tb->k == T_INT ? p_int_common(p, ta, tb) : ta);
        /* Free Pascal's mode: constants shifted in 64 bits (1 shl 19), not in a 16-bit Integer */
        if ((op == KW_SHL || op == KW_SHR) && p_mode(p) == MODE_FPC && a->k == E_CONST && b->k == E_CONST && ta->k == T_INT && ta->size < 8)
            ty = p->np->t_int64;
        /* the other modes: when 32 bits don't hold the result (1 shl 40, 1 shl 31) */
        else if (op == KW_SHL && !MODE_OLD(p_mode(p)) && a->k == E_CONST && b->k == E_CONST && ta->k == T_INT && ta->size < 8)
        {
            int64_t r = (int64_t)((uint64_t)a->v.i << (b->v.i & 63));
            if (r < INT32_MIN || r > (ty->isunsigned ? (int64_t)UINT32_MAX : INT32_MAX))
                ty = p->np->t_int64;
        }
        opty = ty;
    }
    else if (op == KW_AND || op == KW_OR || op == KW_XOR)
    {
        if (ta->k == T_BOOL && tb->k == T_BOOL)
            ty = p->np->t_bool;
        else if (ta->k == T_INT && tb->k == T_INT)
            ty = i_logic_type(p, ta, tb, a, b);
        else
        {
            np_error(p->np, pos, "%s needs two Booleans or two integers", tok_name((Tok)op));
            ty = ta;
        }
        opty = ty;
    }
    else
    {
        np_error(p->np, pos, "unexpected operator");
        ty = ta;
        opty = ta;
    }
    f = i_fold_binop(p, op, a, b, ty, pos);
    if (f != NULL)
    {
        f->wraps = op == KW_SHL && ty->size == 8 && ta->size < 8;
        return f;
    }
    n = node_new(p, E_BINOP, pos);
    n->op = op;
    n->a = a;
    n->b = b;
    n->ty = ty;
    n->opty = opty;
    /* {$B+}: Boolean and, or evaluate both sides */
    if ((op == KW_AND || op == KW_OR) && ty->k == T_BOOL)
        n->down = p->u->completebool;
    return n;
}

/*---------------------------------------------------------------------------*/

static Node *i_cond(P *p);
static Node *i_factor(P *p);

static Node *i_setcons(P *p)
{
    Pos pos = TOK.pos;
    Node *n = node_new(p, E_SETCONS, pos);
    Vec els = {0};
    Type *el = NULL;
    int allconst = 1, i, setlike = 1;
    p_expect(p, TK_LBRACK);
    if (TOK.k != TK_RBRACK)
    {
        do
        {
            Node *a = p_expr(p);
            /* elements no set holds: [a, b, c] for an open array parameter (array of const) */
            if (!type_ordinal(a->ty))
                setlike = 0;
            else if (el == NULL)
                el = a->ty;
            else if (type_host(el)->k != type_host(a->ty)->k)
                setlike = 0;
            if (a->k == E_CONST && a->v.k == V_INT && (a->v.i < 0 || a->v.i > 255))
                setlike = 0;
            if (p_accept(p, TK_DOTDOT))
            {
                Node *r = node_new(p, E_RANGE, a->pos);
                r->a = a;
                r->b = p_expr(p);
                r->ty = a->ty;
                allconst &= a->k == E_CONST && r->b->k == E_CONST;
                a = r;
            }
            else
                allconst &= a->k == E_CONST;
            vec_push(p->np, &els, a);
        } while (p_accept(p, TK_COMMA));
    }
    p_expect(p, TK_RBRACK);
    n->ty = type_new(p->np, T_SET);
    n->ty->size = 32;
    n->ty->cname = "NPSet";
    n->ty->base = el != NULL ? type_host(el) : NULL;
    n->args = (Node **)els.p;
    n->nargs = els.n;
    if (!setlike)
    {
        n->ty = p->np->t_arrcons;
        return n;
    }
    if (allconst)
    {
        Node *c = p_const_node(p, n->ty, pos);
        c->a = n; /* the elements, in order, for an open array */
        c->v.k = V_SET;
        for (i = 0; i < els.n; i++)
        {
            Node *a = els.p[i];
            int64_t lo = a->k == E_RANGE ? a->a->v.i : a->v.i;
            int64_t hi = a->k == E_RANGE ? a->b->v.i : a->v.i;
            int64_t j;
            if (lo < 0 || hi > 255)
            {
                np_error(p->np, a->pos, "a set holds elements 0 to 255 only");
                continue;
            }
            for (j = lo; j <= hi; j++)
                c->v.set[j >> 3] |= (uint8_t)(1 << (j & 7));
        }
        return c;
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* How far a number's type is from a parameter's of its kind, for overloads that fit alike (IntToStr of a Word:
 * Integer's, not Int64's): 0 the same; a type that holds every value the nearer the smaller it is, of its own sign
 * before the other's; then those that don't hold them all */
static int i_distance(const Type *param, const Type *arg)
{
    int ps = 0, as = 0, holds;
    if (param->k != arg->k || (param->k != T_INT && param->k != T_REAL))
        return 0;
    while ((1 << ps) < param->size)
        ps++;
    while ((1 << as) < arg->size)
        as++;
    holds = param->isunsigned == arg->isunsigned ? ps >= as : arg->isunsigned && ps > as;
    return (ps > as ? ps - as : as - ps) * 2 + (param->isunsigned != arg->isunsigned) + (holds ? 0 : 16);
}

/* Arguments of a call to a routine with these parameters; checks and converts them.  SCORE: how well they fit, -1
 * not at all; i_distance counts only between overloads that fit alike otherwise */
static Node **i_match_args(P *p, Node **args, int nargs, Param *params, int nparams, int report, int *score, Pos pos, const char *name)
{
    Node **out;
    int i;
    int s = 0, far = 0;
    int nreq = 0;
    for (i = 0; i < nparams; i++)
    {
        if (params[i].def == NULL)
            nreq = i + 1;
    }
    if (nargs < nreq || nargs > nparams)
    {
        if (report)
            np_error(p->np, pos, "'%s' takes %d argument%s, not %d", name, nparams, nparams == 1 ? "" : "s", nargs);
        *score = -1;
        return NULL;
    }
    out = ar_alloc(p->np, sizeof(Node *) * (size_t)(nparams ? nparams : 1));
    for (i = 0; i < nparams; i++)
    {
        Param *pa = &params[i];
        Node *a = i < nargs ? args[i] : pa->def;
        if (i >= nargs)
        {
            /* a default value fits, but says nothing for this overload: one without it comes before */
            far++;
            out[i] = report ? p_convert(p, a, pa->ty, ar_printf(p->np, "the argument for '%s'", pa->name)) : a;
            continue;
        }
        /* the Atari's Pascals: LongInt(P) for a var LongInt (ObjectGEM's GetCookie('MagX', LongInt(pmagx))):
           the pointer's bytes, their first four */
        if ((pa->mode == PM_VAR || pa->mode == PM_OUT) && a->k == E_CONV && a->op == 1 && a->lvalue && a->a != NULL &&
            a->a->ty != NULL && a->a->ty->k == T_PTR && pa->ty->k == T_INT && pa->ty->size == 4 && a->ty->size == 8)
        {
            Node *v = node_new(p, E_CONV, a->pos);
            v->a = a->a;
            v->ty = pa->ty;
            v->op = 1;
            v->lvalue = 1;
            a = v;
        }
        if (pa->mode == PM_VAR || pa->mode == PM_OUT)
        {
            if (!a->lvalue || p_bitpart(a))
            {
                if (report)
                    np_error(p->np, a->pos, "the argument for var parameter '%s' must be a variable%s", pa->name, p_bitpart(a) ? ", not a bitpacked element" : "");
                *score = -1;
                return NULL;
            }
            if (pa->ty->k == T_UNTYPED)
                s += 1;
            else if (pa->ty->k == T_OPEN ? p_assignable(p, pa->ty, a) : type_same(pa->ty, a->ty) || (pa->ty->k == T_SSTR && a->ty->k == T_SSTR) ||
                                                                              (pa->ty->k == T_STR && pa->ty->cp == 65535 && a->ty->k == T_STR) ||
                                                                              (type_ordinal(pa->ty) && type_ordinal(a->ty) && type_host(pa->ty) == type_host(a->ty) && pa->ty->size == a->ty->size))
                s += 3;
            /* a typed pointer's variable for a var Pointer (Free Pascal: CreateDIBSection's bits) */
            else if (pa->ty->k == T_PTR && pa->ty->base == NULL && a->ty->k == T_PTR)
                s += 1;
            else
            {
                if (report)
                    np_error(p->np, a->pos, "the argument for var parameter '%s' must be %s, not %s", pa->name, type_name(p->np, pa->ty), type_name(p->np, a->ty));
                *score = -1;
                return NULL;
            }
            out[i] = a;
            continue;
        }
        if (pa->ty->k == T_UNTYPED)
        {
            s += 1;
            out[i] = a;
            continue;
        }
        if (a->k == E_CALL && a->noparens && pa->ty->k == T_PROC)
        {
            /* a routine or method as a value: better where its parameters (and its object) are the
               procedure type's, as with an overload for "of object" and one for a routine */
            Sym *o;
            int fits = 0;
            for (o = a->sym; o != NULL && !fits; o = o->overload)
                if (o->proc != NULL && type_same(pa->ty, i_proc_type(p, o->proc)))
                    fits = 1;
            s += fits ? 3 : 1;
        }
        else if (!p_assignable(p, pa->ty, a))
        {
            if (report)
                np_error(p->np, a->pos, "the argument for '%s' must be %s, not %s", pa->name, type_name(p->np, pa->ty), type_name(p->np, a->ty));
            *score = -1;
            return NULL;
        }
        else if (type_same(pa->ty, a->ty))
            s += 3;
        else if (pa->ty->k == a->ty->k)
        {
            s += 2;
            far += i_distance(pa->ty, a->ty);
        }
        else if (pa->ty->k == T_OPEN && pa->ty->base != NULL && pa->ty->base != p->np->t_varrec)
        {
            /* [',', ';'] for array of Char before array of string: as its elements fit the element type */
            Node *list = a->k == E_SETCONS ? a : (a->k == E_CONST && a->v.k == V_SET && a->a != NULL) ? a->a : NULL;
            int k, worst = 3;
            for (k = 0; list != NULL && k < list->nargs; k++)
            {
                Type *et = list->args[k]->ty;
                int es = type_same(pa->ty->base, et) ? 3 : type_host(pa->ty->base)->k == type_host(et)->k ? 2 : 1;
                if (es < worst)
                    worst = es;
            }
            s += list != NULL && list->nargs > 0 ? worst : 1;
        }
        else
        {
            /* nil: an untyped pointer before a typed one, an object or an interface (Free Pascal) */
            s += a->ty->k == T_NIL && pa->ty->k == T_PTR && pa->ty->base == NULL ? 2 : 1;
            if (i_pwchar(pa->ty) && a->k == E_CONST)
                far += 8; /* a constant string: a PChar's before a PWideChar's */
        }
        out[i] = report ? p_convert(p, a, pa->ty, ar_printf(p->np, "the argument for '%s'", pa->name)) : a;
    }
    *score = s * 1024 + (far < 1023 ? 1023 - far : 0);
    return out;
}

/*---------------------------------------------------------------------------*/

static Node **i_parse_args(P *p, int *nargs)
{
    Vec args = {0};
    if (p_accept(p, TK_LPAREN))
    {
        if (TOK.k != TK_RPAREN)
        {
            do
                vec_push(p->np, &args, p_expr(p));
            while (p_accept(p, TK_COMMA));
        }
        p_expect(p, TK_RPAREN);
    }
    *nargs = args.n;
    return (Node **)args.p;
}

/*---------------------------------------------------------------------------*/

/* The type an argument gives a generic's parameter: a constant's its natural one (an integer's
 * Integer or Int64, a real's Double, a string's string), [a, b]'s an open array of its first's */
Type *p_arg_type(P *p, Node *e)
{
    if (e == NULL)
        return NULL;
    if (e->k == E_SETCONS || (e->k == E_CONST && e->v.k == V_SET && e->a != NULL))
    {
        Node *list = e->k == E_SETCONS ? e : e->a;
        Type *t;
        if (list->nargs == 0)
            return NULL;
        t = type_new(p->np, T_OPEN);
        t->base = p_arg_type(p, list->args[0]);
        return t->base != NULL ? t : NULL;
    }
    if (e->k == E_CONST)
    {
        if (e->v.k == V_INT && e->ty != NULL && type_integer(e->ty))
            return e->v.i >= INT32_MIN && e->v.i <= INT32_MAX ? p->np->t_int32 : p->np->t_int64;
        if (e->v.k == V_REAL)
            return p->np->t_real;
        if (e->v.k == V_STR && (e->ty == NULL || e->ty->k != T_CHAR))
            return p->np->t_str;
    }
    return e->ty;
}

/*---------------------------------------------------------------------------*/

static Node *i_call_with(P *p, Sym *proc, Node *procvar, Node **args, int nargs, int parens, Pos pos);
static Node *i_method_call_args(P *p, Node *obj, Sym *msym, Node **args, int nargs, int parens, Pos pos, int nodispatch);
static Node *i_self(P *p, Pos pos, int report);

/* IsManagedType's answer: strings, interfaces, dynamic arrays, records (objects) and arrays holding them */
static int i_ismanaged(const Type *t)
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
        return i_ismanaged(t->base);
    case T_RECORD:
        if (t->mop[0] != NULL || t->mop[1] != NULL || t->mop[2] != NULL || t->mop[3] != NULL)
            return 1;
        for (i = 0; i < t->nfields; i++)
        {
            if (i_ismanaged(t->fields[i]->ty))
                return 1;
        }
        return 0;
    case T_OBJECT:
        for (i = 0; i < t->allfields.n; i++)
        {
            if (i_ismanaged(((Sym *)t->allfields.p[i])->ty))
                return 1;
        }
        return 0;
    default:
        return 0;
    }
}

/* Free Pascal's TValue.specialize From<Integer>: the word before a generic method's name */
static void i_skip_specialize(P *p)
{
    if (TOK.k == TK_ID && np_eq(TOK.text, "specialize") && lex_peek(p->lx)->k == TK_ID)
        p_next(p);
}

/* name<...> after a class's or record's member name: one of its generic methods (an overload of
 * the name that is not generic does not hide it: GetAttribute<T> beside GetAttribute(C)) */
static int i_generic_member(P *p, Type *t, const char *name)
{
    int n;
    if (TOK.k != TK_LT)
        return 0;
    for (n = 1; n <= 6; n++)
    {
        Sym *gs = class_find(t, ar_printf(p->np, "%s`%d", np_lower(p->np, name), n));
        if (gs != NULL && gs->gen != NULL)
            return 1;
    }
    return 0;
}

/* A generic routine's instances' call, its arguments read: a method's through obj or Self */
static Node *i_generic_args_call(P *p, Node *obj, Sym *gs, Node **args, int nargs, int parens, Pos pos)
{
    Proc *pr = gs->proc;
    if (pr->ofclass == NULL || (pr->isclassmethod && pr->ofclass->k == T_RECORD && obj == NULL))
        return i_call_with(p, gs, NULL, args, nargs, parens, pos);
    if (obj == NULL && (obj = i_self(p, pos, 0)) == NULL)
    {
        np_error(p->np, pos, "'%s' needs an object", gs->name);
        return i_int_node(p, 0, pr->result, pos);
    }
    return i_method_call_args(p, obj, gs, args, nargs, parens, pos, 0);
}

Node *p_args_call(P *p, Sym *proc, Node *procvar, Pos pos)
{
    int nargs, parens = TOK.k == TK_LPAREN;
    Node **args = i_parse_args(p, &nargs);
    return i_call_with(p, proc, procvar, args, nargs, parens, pos);
}

/*---------------------------------------------------------------------------*/

/* Whether two overloads take the same types here, though not in Free Pascal and Delphi (string and
 * UnicodeString, one type in gxPascal): a call that fits both is the first's */
static int i_same_params(const Proc *a, const Proc *b)
{
    int i;
    if (a->nparams != b->nparams)
        return 0;
    for (i = 0; i < a->nparams; i++)
    {
        if (a->params[i].mode != b->params[i].mode || a->params[i].ty == NULL || b->params[i].ty == NULL || !type_same(a->params[i].ty, b->params[i].ty))
            return 0;
    }
    return 1;
}

/* A call of proc (its overloads; a generic routine of its name, its types inferred) or of a
 * procedure variable, its arguments read */
static Node *i_call_with(P *p, Sym *proc, Node *procvar, Node **args, int nargs, int parens, Pos pos)
{
    Node *n = node_new(p, E_CALL, pos);
    if (procvar != NULL)
    {
        Type *t = procvar->ty;
        int score;
        n->a = procvar;
        n->args = i_match_args(p, args, nargs, t->params, t->nparams, 1, &score, pos, "the procedure variable");
        n->nargs = t->nparams;
        n->ty = t->result != NULL ? t->result : p->np->t_void;
        if (n->args == NULL)
            n->nargs = 0;
        return n;
    }
    {
        /* overloads: the best match */
        Sym *best = NULL, *s;
        int bestscore = -1, ties = 0, score;
        for (s = proc; s != NULL; s = s->overload)
        {
            (void)i_match_args(p, args, nargs, s->proc->params, s->proc->nparams, 0, &score, pos, s->name);
            if (score > bestscore)
            {
                best = s;
                bestscore = score;
                ties = 0;
            }
            else if (score == bestscore && score >= 0 && !i_same_params(best->proc, s->proc))
                ties++;
        }
        if ((best == NULL || bestscore < 0) && proc->proc->ofclass == NULL && p_generic_kind(p, proc->key) == 2)
        {
            /* Max(a, b) with a generic Max<T> among its overloads */
            Sym *gs = p_generic_infer(p, proc->key, NULL, args, nargs, pos, 0);
            if (gs != NULL)
                return i_generic_args_call(p, NULL, gs, args, nargs, parens, pos);
        }
        if (best == NULL || bestscore < 0)
        {
            if (proc->overload == NULL)
                (void)i_match_args(p, args, nargs, proc->proc->params, proc->proc->nparams, 1, &score, pos, proc->name);
            else
                np_error(p->np, pos, "no '%s' takes these arguments", proc->name);
            n->ty = proc->proc->result != NULL ? proc->proc->result : p->np->t_void;
            n->sym = proc;
            return n;
        }
        if (ties > 0)
            np_error(p->np, pos, "the call to '%s' fits more than one of its overloads", proc->name);
        n->sym = best;
        n->args = i_match_args(p, args, nargs, best->proc->params, best->proc->nparams, 1, &score, pos, best->name);
        n->nargs = best->proc->nparams;
        n->ty = best->proc->result != NULL ? best->proc->result : p->np->t_void;
        n->noparens = !parens;
        if (n->args == NULL)
            n->nargs = 0;
        return n;
    }
}

/*---------------------------------------------------------------------------*/

Node *p_call_or_value(P *p, Node *e, int statement)
{
    (void)statement;
    return e;
}

/*---------------------------------------------------------------------------*/
/* Classes and objects: members, methods, properties */

static Node *i_var_node(P *p, Sym *s, Pos pos);

/* Self of the method being parsed (also from a routine nested in it), or NULL */
static Node *i_self(P *p, Pos pos, int report)
{
    Proc *pr = p->proc;
    while (pr != NULL && pr->ofclass == NULL)
        pr = pr->parent;
    if (pr == NULL || pr->selfsym == NULL)
    {
        if (report)
            np_error(p->np, pos, "only a method has Self");
        return NULL;
    }
    return i_var_node(p, pr->selfsym, pos);
}

/*---------------------------------------------------------------------------*/

static Node *i_withref(P *p, int withno, Pos pos)
{
    Node *w = node_new(p, E_WITHREF, pos);
    Node *wn = withno < p->withs.n ? p->withs.p[withno] : NULL;
    w->withno = withno;
    w->lvalue = 1;
    w->ty = wn != NULL ? wn->a->ty : NULL;
    return w;
}

/*---------------------------------------------------------------------------*/

static Node *i_classconst(P *p, Type *cls, Pos pos)
{
    Node *n = p_const_node(p, i_classref(p, cls), pos);
    n->v.k = V_CLASS;
    n->v.cls = cls;
    return n;
}

/*---------------------------------------------------------------------------*/

/* A call of method msym (and its overloads) through obj: an object, or a class for constructors and class methods */
static Node *i_method_call_args(P *p, Node *obj, Sym *msym, Node **args, int nargs, int parens, Pos pos, int nodispatch);

Node *p_method_call(P *p, Node *obj, Sym *m, Pos pos)
{
    return i_method_call(p, obj, m, pos, 0);
}

Node *p_method_call_args(P *p, Node *obj, Sym *m, Node **args, int nargs, int parens, Pos pos)
{
    return i_method_call_args(p, obj, m, args, nargs, parens, pos, 0);
}

Node *p_self_node(P *p, Pos pos)
{
    return i_self(p, pos, 0);
}

/* Whether a method of msym's name needs no arguments: one of its class, or, as long as they are
   declared overload, of an ancestor (Query.ApplyUpdates where the class has ApplyUpdates(MaxErrors)) */
static int i_has_bare(Sym *msym)
{
    Sym *o = msym;
    while (o != NULL && o->k == SK_PROC)
    {
        Type *cls = o->proc->ofclass;
        int over = 0;
        const char *key = o->key;
        for (; o != NULL; o = o->overload)
        {
            int i, nreq = 0;
            if (o->k != SK_PROC)
                continue;
            over |= o->proc->isoverload;
            for (i = 0; i < o->proc->nparams; i++)
            {
                if (o->proc->params[i].def == NULL)
                    nreq = i + 1;
            }
            if (nreq == 0)
                return 1;
        }
        o = over && cls != NULL && cls->parent != NULL ? class_find(cls->parent, key) : NULL;
    }
    return 0;
}

static Node *i_method_call(P *p, Node *obj, Sym *msym, Pos pos, int nodispatch)
{
    Node *n = node_new(p, E_CALL, pos);
    int nargs, parens = TOK.k == TK_LPAREN;
    Node **args;
    if (!parens && msym->k == SK_PROC && !msym->proc->isctor)
    {
        /* obj.Method without arguments it needs: the method as a value (an event's); an overload
           that needs none is called ('42'.ToInteger beside the class's ToInteger(S)) */
        if (!i_has_bare(msym))
        {
            n->sym = msym;
            n->a = obj;
            n->noparens = 1;
            n->nodispatch = nodispatch;
            n->field = 99;
            n->ty = i_proc_type(p, msym->proc);
            return n;
        }
    }
    args = i_parse_args(p, &nargs);
    return i_method_call_args(p, obj, msym, args, nargs, parens, pos, nodispatch);
}

/* Does one of the overloads need no object? */
static int i_class_overload(const Sym *m)
{
    for (; m != NULL; m = m->overload)
    {
        if (m->k == SK_PROC && m->proc->isclassmethod)
            return 1;
    }
    return 0;
}

static Node *i_method_call_args(P *p, Node *obj, Sym *msym, Node **args, int nargs, int parens, Pos pos, int nodispatch)
{
    Node *n = node_new(p, E_CALL, pos);
    Sym *best = NULL, *s;
    int bestscore = -1, ties = 0, score;
    Proc *pr;
    Type *ot = obj->ty;
    {
        Sym *chain = msym;
        while (chain != NULL)
        {
            /* (TThread.Synchronize(nil, P): of a class, its class methods, not the object's of the name) */
            int classes = ot != NULL && ot->k == T_CLASSREF && i_class_overload(chain);
            for (s = chain; s != NULL; s = s->overload)
            {
                if (s->k != SK_PROC || (classes && !s->proc->isclassmethod && !s->proc->isctor))
                    continue;
                (void)i_match_args(p, args, nargs, s->proc->params, s->proc->nparams, 0, &score, pos, s->name);
                if (score > bestscore)
                {
                    best = s;
                    bestscore = score;
                    ties = 0;
                }
                else if (score == bestscore && score >= 0 && !i_same_params(best->proc, s->proc))
                    ties++;
            }
            if (best != NULL && bestscore >= 0)
                break;
            /* none fits: an ancestor's methods of the name (overload across the classes) */
            if (chain->k != SK_PROC || chain->proc->ofclass == NULL || chain->proc->ofclass->parent == NULL)
                break;
            chain = class_find(chain->proc->ofclass->parent, chain->key);
        }
    }
    if (best == NULL || bestscore < 0)
    {
        if (msym->overload == NULL)
            (void)i_match_args(p, args, nargs, msym->proc->params, msym->proc->nparams, 1, &score, pos, msym->name);
        else
            np_error(p->np, pos, "no '%s' takes these arguments", msym->name);
        n->ty = msym->proc->result != NULL ? msym->proc->result : p->np->t_void;
        n->sym = msym;
        n->a = obj;
        return n;
    }
    if (ties > 0)
        np_error(p->np, pos, "the call to '%s' fits more than one of its overloads", msym->name);
    pr = best->proc;
    n->sym = best;
    n->args = i_match_args(p, args, nargs, pr->params, pr->nparams, 1, &score, pos, best->name);
    n->nargs = n->args != NULL ? pr->nparams : 0;
    n->noparens = !parens;
    n->nodispatch = nodispatch;
    if (pr->isclassmethod && pr->ofclass != NULL && pr->ofclass->k == T_RECORD)
        n->a = NULL;
    else if (pr->isclassmethod)
    {
        if (ot->k == T_CLASSREF)
            n->a = obj;
        else
        {
            /* a class method through an object: its class */
            Node *c = node_new(p, E_SELFCLASS, obj->pos);
            c->a = obj;
            c->ty = i_classref(p, ot);
            n->a = c;
        }
    }
    else if (ot->k == T_CLASSREF)
    {
        n->a = obj;
        if (pr->isctor)
            n->isctorcall = 1;
        else
            np_error(p->np, pos, "'%s' needs an object, not a class", best->name);
    }
    else
        n->a = obj;
    if (pr->isctor)
    {
        if (ot->k == T_CLASSREF)
            n->ty = obj->k == E_CONST && obj->v.k == V_CLASS ? obj->v.cls : ot->base;
        else if (ot->k == T_OBJECT)
            n->ty = p->np->t_bool; /* Turbo Pascal: did it succeed (Fail) */
        else
            n->ty = ot;
    }
    else
        n->ty = pr->result != NULL ? pr->result : p->np->t_void;
    return n;
}

/*---------------------------------------------------------------------------*/

/* The class's default array property (Items[I]), or NULL */
static Sym *i_default_prop(Type *t)
{
    for (; t != NULL; t = t->parent)
    {
        Sym *s;
        if (t->members == NULL)
            continue;
        for (s = t->members->first; s != NULL; s = s->next)
        {
            if (s->k == SK_PROPERTY && s->prop->isdefault)
                return s;
        }
    }
    return NULL;
}

/* A class's default array property: its helper's first */
static Sym *i_class_default(P *p, Type *t)
{
    Type *h = p_helper_for(p, t);
    Sym *s = h != NULL ? i_default_prop(h) : NULL;
    return s != NULL ? s : i_default_prop(t);
}

/*---------------------------------------------------------------------------*/

static Node *i_prop_node(P *p, Node *obj, Sym *m, Pos pos, int brackets)
{
    Node *n = node_new(p, E_PROP, pos);
    n->a = obj;
    n->sym = m;
    n->ty = m->ty;
    n->lvalue = 1;
    if (m->prop->nparams > 0)
    {
        Vec args = {0};
        if (!brackets)
            p_expect(p, TK_LBRACK);
        do
            vec_push(p->np, &args, p_expr(p));
        while (p_accept(p, TK_COMMA));
        p_expect(p, TK_RBRACK);
        n->args = (Node **)args.p;
        n->nargs = args.n;
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* obj's member m: a field, a method's call, a property */
static Node *i_typecast(P *p, Type *t, Pos pos);
static Node *i_name(P *p, Sym *s, Pos pos, int withno, int statement);

static Node *i_member_access(P *p, Node *obj, Sym *m, Pos pos)
{
    Node *n;
    if (m->k == SK_FIELD && (obj == NULL || obj->ty == NULL || m->ty == NULL))
        return i_int_node(p, 0, NULL, pos);     /* (its declaration's error is told already) */
    switch (m->k)
    {
    case SK_FIELD:
        if (obj->ty->k == T_CLASSREF)
        {
            np_error(p->np, pos, "the field '%s' needs an object, not a class", m->name);
            return i_int_node(p, 0, NULL, pos);
        }
        n = node_new(p, E_FIELD, pos);
        n->a = obj;
        n->sym = m;
        n->ty = m->ty;
        n->lvalue = obj->ty->k == T_CLASS ? 1 : obj->lvalue;
        return n;
    case SK_PROC:
        return i_method_call(p, obj, m, pos, 0);
    case SK_PROPERTY:
        return i_prop_node(p, obj, m, pos, 0);
    case SK_VAR:
        return i_var_node(p, m, pos);
    case SK_CONST:
        n = p_const_node(p, m->ty, pos);
        n->v = m->v;
        return n;
    case SK_TYPE:
        /* TOuter.TInner: a nested class as a value (TOuter.TInner.Create), or a cast */
        if (m->ty != NULL && TOK.k == TK_LPAREN)
            return i_typecast(p, m->ty, pos);
        if (m->ty != NULL && (type_isclasslike(m->ty) || m->ty->k == T_INTF))
            return i_classconst(p, m->ty, pos);
        /* TOuter.TColor.Red, TOuter.TRec.Create(1) */
        return i_name(p, m, pos, -1, 0);
    default:
        np_error(p->np, pos, "'%s' cannot be used here", m->name);
        return i_int_node(p, 0, NULL, pos);
    }
}

/*---------------------------------------------------------------------------*/

/* The index arguments of a property, the index specifier, then the value: for the getter or setter */
static Node **i_prop_args(P *p, Node *n, Node *value, int *count)
{
    Prop *pp = n->sym->prop;
    int k = n->nargs + (pp->hasindex ? 1 : 0) + (value != NULL ? 1 : 0), i, j = 0;
    Node **a = ar_alloc(p->np, sizeof(Node *) * (size_t)(k ? k : 1));
    for (i = 0; i < n->nargs; i++)
        a[j++] = n->args[i];
    if (pp->hasindex)
        a[j++] = i_int_node(p, pp->index, NULL, n->pos);
    if (value != NULL)
        a[j++] = value;
    *count = k;
    return a;
}

/*---------------------------------------------------------------------------*/

/* the field f, or one within it (read FPoint.X) */
static Node *i_prop_sub(P *p, Node *f, Sym **sub)
{
    for (; sub != NULL && *sub != NULL; sub++)
    {
        Node *g = node_new(p, E_FIELD, f->pos);
        g->a = f;
        g->sym = *sub;
        g->ty = (*sub)->ty;
        g->lvalue = f->lvalue;
        f = g;
    }
    return f;
}

/*---------------------------------------------------------------------------*/

Node *p_prop_read(P *p, Node *n)
{
    Prop *pp = n->sym->prop;
    Sym *r = pp->read;
    if (r == NULL)
    {
        np_error(p->np, n->pos, "the property '%s' cannot be read", n->sym->name);
        return i_int_node(p, 0, NULL, n->pos);
    }
    if (r->k == SK_FIELD)
    {
        Node *f = node_new(p, E_FIELD, n->pos);
        f->a = n->a;
        f->sym = r;
        f->ty = r->ty;
        f->lvalue = n->a->ty->k == T_CLASS ? 1 : n->a->lvalue;
        return i_prop_sub(p, f, pp->rsub);
    }
    {
        Node *c = node_new(p, E_CALL, n->pos);
        int k, score;
        Node **a = i_prop_args(p, n, NULL, &k);
        c->a = n->a;
        c->sym = r;
        c->args = i_match_args(p, a, k, r->proc->params, r->proc->nparams, 1, &score, n->pos, r->name);
        c->nargs = c->args != NULL ? r->proc->nparams : 0;
        c->ty = r->proc->result != NULL ? r->proc->result : n->ty;
        if (r->proc->isclassmethod && n->a->ty->k != T_CLASSREF)
        {
            Node *sc = node_new(p, E_SELFCLASS, n->pos);
            sc->a = n->a;
            sc->ty = i_classref(p, n->a->ty);
            c->a = sc;
        }
        return c;
    }
}

/*---------------------------------------------------------------------------*/

Node *p_prop_write(P *p, Node *n, Node *rhs, Pos pos)
{
    Prop *pp = n->sym->prop;
    Sym *w = pp->write;
    Node *s;
    if (w == NULL)
    {
        np_error(p->np, pos, "the property '%s' cannot be written", n->sym->name);
        return node_new(p, S_EMPTY, pos);
    }
    if (w->k == SK_FIELD)
    {
        Node *f = node_new(p, E_FIELD, n->pos);
        f->a = n->a;
        f->sym = w;
        f->ty = w->ty;
        f->lvalue = 1;
        f = i_prop_sub(p, f, pp->wsub);
        s = node_new(p, S_ASSIGN, pos);
        s->a = f;
        s->b = p_convert(p, rhs, f->ty, "the property");
        return s;
    }
    {
        Node *c = node_new(p, E_CALL, n->pos);
        int k, score;
        Node **a = i_prop_args(p, n, rhs, &k);
        c->a = n->a;
        c->sym = w;
        c->args = i_match_args(p, a, k, w->proc->params, w->proc->nparams, 1, &score, n->pos, w->name);
        c->nargs = c->args != NULL ? w->proc->nparams : 0;
        c->ty = p->np->t_void;
        s = node_new(p, S_CALL, pos);
        s->a = c;
        return s;
    }
}

/*---------------------------------------------------------------------------*/

/* Self as the ancestor: the ancestor's class in a class method */
static Type *i_selftype(P *p, Node *self, Type *parent)
{
    if (self != NULL && self->ty != NULL && self->ty->k == T_CLASSREF)
        return i_classref(p, parent);
    return parent;
}

/* inherited [Name[(args)]]: the ancestor's method, on Self, not through the table */
Node *p_inherited(P *p, Pos pos, int statement)
{
    Proc *m = p->proc;
    Type *parent;
    Sym *s;
    Node *self;
    (void)statement;
    p_next(p);
    while (m != NULL && m->ofclass == NULL)
        m = m->parent;
    if (m == NULL)
    {
        np_error(p->np, pos, "inherited only in a method");
        if (TOK.k == TK_ID)
            p_next(p);
        return i_int_node(p, 0, NULL, pos);
    }
    parent = m->ofclass->parent;
    /* in a class helper's method: the helped class's */
    if (m->ofclass->helperfor != NULL)
        parent = m->ofclass->helperfor->k == T_CLASS ? m->ofclass->helperfor : NULL;
    self = i_self(p, pos, 1);
    if (TOK.k == TK_ID)
    {
        Pos np2 = TOK.pos;
        const char *name = p_ident(p);
        /* an ancestor's helper's member first */
        s = parent != NULL && m->ofclass->helperfor == NULL ? p_helper_member(p, parent, np_lower(p->np, name)) : NULL;
        if (s == NULL)
            s = parent != NULL ? class_find(parent, np_lower(p->np, name)) : NULL;
        if (s == NULL)
        {
            np_error(p->np, np2, "no ancestor has '%s'", name);
            return i_int_node(p, 0, NULL, pos);
        }
        if (s->k == SK_PROC)
        {
            Node *c = i_method_call(p, p_convert(p, self, i_selftype(p, self, parent), "Self"), s, pos, 1);
            return c;
        }
        return i_member_access(p, p_convert(p, self, i_selftype(p, self, parent), "Self"), s, pos);
    }
    /* inherited; : the same method of the ancestor, with the same arguments; in a message method the one for
       the same message, whatever its name, DefaultHandler when no ancestor has one */
    s = parent != NULL ? class_find(parent, m->ismsg ? "defaulthandler" : m->sym->key) : NULL;
    if (m->ismsg)
    {
        Type *t;
        Sym *f, *o;
        int found = 0;
        for (t = parent; t != NULL && !found; t = t->parent)
        {
            for (f = t->members != NULL ? t->members->first : NULL; f != NULL && !found; f = f->next)
            {
                for (o = f; o != NULL && !found; o = o->overload)
                {
                    if (o->k == SK_PROC && o->proc != NULL && o->proc->ofclass == t && o->proc->ismsg == m->ismsg &&
                        (m->ismsg == 1 ? o->proc->msgid == m->msgid : strcmp(o->proc->msgstr, m->msgstr) == 0))
                    {
                        Node *c = node_new(p, E_CALL, pos);
                        c->a = p_convert(p, self, i_selftype(p, self, parent), "Self");
                        c->sym = o;
                        c->args = ar_alloc(p->np, sizeof(Node *));
                        c->args[0] = i_var_node(p, m->psyms[0], pos);
                        /* (the parameter's record may be another one: the same message) */
                        if (o->proc->params[0].ty->k != T_UNTYPED && !type_same(o->proc->params[0].ty, c->args[0]->ty))
                        {
                            Node *v = node_new(p, E_CONV, pos);
                            v->a = c->args[0];
                            v->ty = o->proc->params[0].ty;
                            v->op = 1;
                            v->lvalue = 1;
                            c->args[0] = v;
                        }
                        c->nargs = 1;
                        c->nodispatch = 1;
                        c->ty = p->np->t_void;
                        return c;
                    }
                }
            }
        }
    }
    if (s == NULL || s->k != SK_PROC)
        return node_new(p, S_EMPTY, pos);
    {
        Node *c = node_new(p, E_CALL, pos);
        int i, score;
        Node **args = ar_alloc(p->np, sizeof(Node *) * (size_t)(m->nparams ? m->nparams : 1));
        Sym *t;
        for (i = 0; i < m->nparams; i++)
            args[i] = i_var_node(p, m->psyms[i], pos);
        for (t = s; t != NULL; t = t->overload)
        {
            (void)i_match_args(p, args, m->nparams, t->proc->params, t->proc->nparams, 0, &score, pos, t->name);
            if (score >= 0)
                break;
        }
        if (t == NULL)
            return node_new(p, S_EMPTY, pos);
        c->a = p_convert(p, self, i_selftype(p, self, parent), "Self");
        c->sym = t;
        c->args = i_match_args(p, args, m->nparams, t->proc->params, t->proc->nparams, 1, &score, pos, t->name);
        c->nargs = c->args != NULL ? t->proc->nparams : 0;
        c->nodispatch = !m->ismsg; /* (DefaultHandler: the object's own) */
        c->ty = t->proc->isctor ? (parent->k == T_OBJECT ? p->np->t_bool : parent) : (t->proc->result != NULL ? t->proc->result : p->np->t_void);
        return c;
    }
}

/*---------------------------------------------------------------------------*/

static Node *i_var_node(P *p, Sym *s, Pos pos)
{
    Node *n = node_new(p, E_VAR, pos);
    n->sym = s;
    n->ty = s->ty;
    n->lvalue = !(s->k == SK_PARAM && s->pmode == PM_CONST);
    return n;
}

/*---------------------------------------------------------------------------*/

/* T(x): a value cast */
static Node *i_typecast(P *p, Type *t, Pos pos)
{
    Node *e, *n;
    p_expect(p, TK_LPAREN);
    e = p_expr(p);
    p_expect(p, TK_RPAREN);
    if (i_ops(p, t, e->ty) && !type_same(t, e->ty))
    {
        Node *c = i_conv_op(p, e, t, 1);
        if (c != NULL)
            return c;
    }
    if (type_ordinal(t) && type_ordinal(e->ty))
    {
        if (e->k == E_CONST)
        {
            Node *c = i_int_node(p, e->v.i, t, pos);
            /* the value as the type holds it */
            if (t->k == T_INT && t->size < 8)
            {
                int bits = t->size * 8;
                uint64_t m = ((uint64_t)1 << bits) - 1;
                uint64_t v = (uint64_t)e->v.i & m;
                c->v.i = !t->isunsigned && (v >> (bits - 1)) ? (int64_t)(v | ~m) : (int64_t)v;
            }
            return c;
        }
    }
    else if (t->k == T_REAL && (e->ty->k == T_INT || e->ty->k == T_REAL))
        ;
    else if ((t->k == T_CLASS || t->k == T_CLASSREF || t->k == T_PTR) &&
             (e->ty->k == T_CLASS || e->ty->k == T_CLASSREF || e->ty->k == T_PTR || e->ty->k == T_NIL || e->ty->k == T_INT))
        ; /* TFoo(x): unchecked, as Delphi */
    else if ((t->k == T_PTR || t->k == T_PROC || t->k == T_DYN) && (e->ty->k == T_PTR || e->ty->k == T_NIL || e->ty->k == T_INT || e->ty->k == T_PROC || e->ty->k == T_DYN || e->k == E_PROCREF))
        ;
    else if ((t->k == T_PTR || t->k == T_INT) && e->ty->k == T_INTF)
        ; /* Pointer(I): the interface kept in a list, not counted */
    else if (t->k == T_INTF && (e->ty->k == T_PTR || e->ty->k == T_NIL))
        ; /* IFoo(P): it back */
    else if (t->k == T_INT && (e->ty->k == T_PTR || e->ty->k == T_NIL || e->ty->k == T_PROC || e->ty->k == T_CLASS || e->ty->k == T_CLASSREF))
        ;
    else if ((t->k == T_STR || t->k == T_SSTR) && (i_strlike(e->ty) || i_pchar(e->ty) || i_pwchar(e->ty) || (i_charr(e->ty) && e->lvalue)))
        return p_convert(p, e, t, "the cast");
    else if ((i_pchar(t) || i_pwchar(t)) && i_charr(e->ty) && e->ty->lo == 0 && e->ty->base->k == t->base->k && e->lvalue)
        return p_convert(p, e, t, "the cast");
    else if (i_pwchar(t) && e->k == E_CONST && (e->v.k == V_STR || e->ty->k == T_CHAR))
        return p_convert(p, e, t, "the cast");
    else if (i_pwchar(t) && (e->ty->k == T_STR || e->ty->k == T_SSTR))
    {
        /* PWideChar(S): S's text as UTF-16, held to the routine's end (S itself is UTF-8) */
        n = node_new(p, E_CONV, pos);
        n->a = p_convert(p, e, p->np->t_str, "the cast");
        n->ty = t;
        n->op = 1;
        return n;
    }
    else if (t->k == T_PTR && t->base == NULL && e->ty->k == T_STR && !e->lvalue)
        ; /* Pointer(S), S a const parameter or a function's result: where its characters are */
    else if (i_pchar(t) && (e->ty->k == T_STR || e->ty->k == T_SSTR || (e->k == E_CONST && e->v.k == V_STR)))
        ;
    else if (e->ty->k == T_UNTYPED)
        ; /* an untyped var parameter seen as a type */
    else if (t->k == T_STR && e->ty->k == T_PTR)
        ; /* string(P), P a Pointer: the string there (Pointer(S) back, a TVarRec's VAnsiString) */
    else if ((e->ty->k == T_FILE || e->ty->k == T_TEXT) && t->k == T_RECORD && e->lvalue)
        ; /* FileRec(F), TextRec(T): the file variable's own record (nprt.h's NPFile, NPText) */
    else if ((t->size != e->ty->size && t->size != 0 && e->ty->size != 0) || !e->lvalue)
    {
        /* a variable seen as another type of its size (WordRec(W).Hi); records' sizes are C's to know */
        np_error(p->np, pos, "%s cannot be cast to %s", type_name(p->np, e->ty), type_name(p->np, t));
        return e;
    }
    /* The Atari's Pascals (Pure, ST, Personal): a pointer was a LongInt, and their programs do
       address arithmetic as LongInts (Pointer(LongInt(P) + 8), Inc(LongInt(P))): such a cast keeps
       all of a 64-bit address here, and as a variable it is the pointer's bytes */
    if ((p_mode(p) == MODE_PUREPASCAL || MODE_ST(p_mode(p))) && t->k == T_INT && t->size == 4 &&
        (e->ty->k == T_PTR || e->ty->k == T_NIL || e->ty->k == T_PROC || e->ty->k == T_CLASS))
        t = t->isunsigned ? p->np->t_uint64 : p->np->t_int64;
    n = node_new(p, E_CONV, pos);
    n->a = e;
    n->ty = t;
    n->op = 1; /* explicit */
    /* a cast of a variable to a type of the same size is a variable too */
    n->lvalue = (e->lvalue && (t->size == e->ty->size || t->size == 0 || e->ty->size == 0) && !(type_ordinal(t) && type_ordinal(e->ty) == 0 && e->ty->k == T_REAL)) || e->ty->k == T_UNTYPED;
    /* PChar(S) of a string is np_s2pchar's result, not S's bytes: no variable (PByte(PChar(S)) took its address) */
    if (i_pchar(t) && (e->ty->k == T_STR || e->ty->k == T_SSTR))
        n->lvalue = 0;
    /* Pointer(I) := P (a reference that does not count): only assigned to, no variable in place */
    if (e->ty->k == T_INTF && t->k != T_INTF)
        n->lvalue = t->k == T_PTR && e->lvalue;
    if (t->k == T_INTF && (e->ty->k == T_PTR || e->ty->k == T_NIL))
        n->lvalue = 0;
    return n;
}

/*---------------------------------------------------------------------------*/

/* After a name: the routine's call, a field of a with, a constant, ... */
/* TRec.Create(...) makes one; TRec.Method a class method; TRec.X a constant or class var; for a plain type its
 * helper's (string.Join, Integer.Parse): rt the record or the helper, at its '.' */
static Node *i_type_member(P *p, Type *rt, const char *tname)
{
    Node *n;
    const char *mname;
    Sym *m;
    Pos mpos;
    p_next(p);
    i_skip_specialize(p);
    mpos = TOK.pos;
    mname = p_ident(p);
    /* a record's helper's first (TGUID.NewGuid) */
    m = rt->helperfor == NULL ? p_helper_member(p, rt, np_lower(p->np, mname)) : NULL;
    if (m != NULL)
        rt = p_helper_for(p, rt);
    else
        m = class_find(rt, np_lower(p->np, mname));
    if ((m == NULL || m->k == SK_PROC) && TOK.k == TK_LT && i_generic_member(p, rt, mname))
    {
        /* TRec.From<Integer>(...): a generic class method's instance */
        return p_generic_member_call(p, p_const_node(p, rt, mpos), rt, mname, mpos);
    }
    if (m == NULL)
    {
        np_error(p->np, mpos, "the record %s has no member '%s'", tname, mname);
        return i_int_node(p, 0, NULL, mpos);
    }
    if (m->k == SK_PROC)
    {
        Node *dummy = p_const_node(p, rt, mpos);
        if (m->proc->isrecctor)
        {
            n = i_method_call(p, dummy, m, mpos, 0);
            n->a = NULL;
            n->isctorcall = 1;
            n->ty = rt;
            return n;
        }
        /* of overloads, the class methods (TTimeSpan.Subtract(D1, D2), beside a record's own Subtract) */
        while (!m->proc->isclassmethod && m->overload != NULL)
            m = m->overload;
        if (!m->proc->isclassmethod)
        {
            np_error(p->np, mpos, "'%s' needs a record, not its type", mname);
            return i_int_node(p, 0, NULL, mpos);
        }
        return i_method_call(p, dummy, m, mpos, 0);
    }
    if (m->k == SK_CONST || (m->k == SK_VAR && m->classvar))
        return i_member_access(p, NULL, m, mpos);
    /* a nested type's: THashSHA2.TSHA2Version.SHA256 */
    if (m->k == SK_TYPE)
        return i_name(p, m, mpos, -1, 0);
    /* a class property (TTimeSpan.Zero): its class method's value */
    if (m->k == SK_PROPERTY)
        return i_prop_node(p, p_const_node(p, rt, mpos), m, mpos, 0);
    np_error(p->np, mpos, "'%s' needs a record, not its type", mname);
    return i_int_node(p, 0, NULL, mpos);
}

/* TBytes.Create(1, 2, 3): a new dynamic array of these, at its '.' */
static Node *i_dyncreate(P *p, Type *t, Pos pos)
{
    Node *l = node_new(p, E_ARRCONS, pos);
    int i;
    p_next(p);
    p_next(p);
    l->args = i_parse_args(p, &l->nargs);
    l->ty = type_new(p->np, T_OPEN);
    l->ty->base = t->base;
    for (i = 0; i < l->nargs; i++)
        l->args[i] = p_convert(p, l->args[i], t->base, "the element");
    return i_newarray(p, l, t, pos);
}

static Node *i_name(P *p, Sym *s, Pos pos, int withno, int statement)
{
    Node *n;
    switch (s->k)
    {
    case SK_VAR:
    case SK_PARAM:
        return i_var_node(p, s, pos);
    case SK_PROPERTY:
        if (withno == -2)
        {
            Sym *acc = s->prop->read != NULL ? s->prop->read : s->prop->write;
            Node *self = i_self(p, pos, 0);
            /* a class property in a static method (a record's: no Self): by its type */
            if (self == NULL && acc != NULL && acc->k == SK_PROC && acc->proc->isclassmethod)
                self = p_const_node(p, acc->proc->ofclass, pos);
            if (self == NULL && !(acc != NULL && acc->k == SK_VAR))
                self = i_self(p, pos, 1);
            if (self == NULL && !(acc != NULL && acc->k == SK_VAR))
                return i_int_node(p, 0, NULL, pos);
            return i_prop_node(p, self, s, pos, 0);
        }
        if (withno >= 0)
            return i_prop_node(p, i_withref(p, withno, pos), s, pos, 0);
        np_error(p->np, pos, "the property '%s' needs an object", s->name);
        return i_int_node(p, 0, NULL, pos);
    case SK_FIELD:
    {
        Node *w;
        if (withno == -2)
            return i_member_access(p, i_self(p, pos, 1), s, pos);
        w = i_withref(p, withno, pos);
        if (w->ty != NULL && type_isclasslike(w->ty))
            return i_member_access(p, w, s, pos);
        n = node_new(p, E_FIELD, pos);
        n->a = w;
        n->sym = s;
        n->ty = s->ty;
        n->lvalue = 1;
        return n;
    }
    case SK_CONST:
        n = p_const_node(p, s->ty, pos);
        n->v = s->v;
        return n;
    case SK_TYPE:
        if (TOK.k == TK_LPAREN)
            return i_typecast(p, s->ty, pos);
        if (TOK.k == TK_DOT && s->ty != NULL && !i_advrec(s->ty) && !type_isclasslike(s->ty) && s->ty->k != T_INTF &&
            s->ty->k != T_CLASSREF && p_helper_for(p, s->ty) != NULL)
            /* Integer.Parse, Char.IsDigit: the type's helper's class members */
            return i_type_member(p, p_helper_for(p, s->ty), s->name);
        if (i_advrec(s->ty) && TOK.k == TK_DOT)
            return i_type_member(p, s->ty, s->name);
        if (s->ty != NULL && s->ty->k == T_DYN && TOK.k == TK_DOT && lex_peek(p->lx)->k == TK_ID && np_eq(lex_peek(p->lx)->text, "create"))
            return i_dyncreate(p, s->ty, pos);
        if (TOK.k == TK_DOT && s->ty != NULL && s->ty->k == T_ENUM && s->ty->values != NULL &&
            lex_peek(p->lx)->k == TK_ID)
        {
            /* TStringSplitOptions.ExcludeEmpty: an enumeration's value by its type's name (Delphi's) */
            const char *vname = lex_peek(p->lx)->text;
            int i;
            for (i = 0; i < s->ty->nvalues; i++)
                if (np_eq(s->ty->values[i]->name, vname))
                {
                    Sym *v = s->ty->values[i];
                    p_next(p);
                    p_next(p);
                    n = p_const_node(p, v->ty, pos);
                    n->v = v->v;
                    return n;
                }
        }
        /* a class's name as a value: its class table (TFoo.Create, x is TFoo); an object's, for TObj.Init */
        if (s->ty == NULL)
        {
            np_error(p->np, pos, "the type '%s' cannot be used here", s->name);
            return i_int_node(p, 0, NULL, pos);
        }
        if (type_isclasslike(s->ty) || s->ty->k == T_INTF)
            return i_classconst(p, s->ty, pos);
        np_error(p->np, pos, "the type '%s' is not a value", s->name);
        return i_int_node(p, 0, NULL, pos);
    case SK_PROC:
    {
        Proc *pr = s->proc;
        int nreq = 0, i;
        if (p_mode(p) == MODE_FPC && TOK.k != TK_LPAREN && pr->result != NULL)
        {
            /* Free Pascal's mode: the function's own name, without (, is its result
             * (If SetVideoMode then ...; Str(I, IntToStr)) */
            Proc *q;
            for (q = p->proc; q != NULL; q = q->parent)
            {
                if (q->sym == s || (q->sym != NULL && strcmp(q->sym->key, s->key) == 0 && q->sym->unit == s->unit && q->ofclass == pr->ofclass))
                    break;
            }
            if (q != NULL && q->resultvar != NULL)
                return i_var_node(p, q->resultvar, pos);
        }
        if (pr->ofclass != NULL)
        {
            /* a method by its name: on Self, or on the object of a with */
            Node *obj = withno == -2 ? i_self(p, pos, 0) : withno >= 0 ? i_withref(p, withno, pos) : NULL;
            if (obj == NULL && withno == -2 && pr->isclassmethod && pr->ofclass->k == T_CLASS && p->proc != NULL && p->proc->ofclass != NULL &&
                p->proc->ofclass->helperfor != NULL && p->proc->ofclass->helperfor->k == T_CLASS)
                /* in a class helper's class method: the helped class's */
                return i_method_call(p, i_classconst(p, p->proc->ofclass->helperfor, pos), s, pos, 0);
            if (obj == NULL && withno == -2 && pr->isclassmethod)
                /* a static class method's sibling (a record's or a helper's, no Self): by its type */
                return i_method_call(p, p_const_node(p, pr->ofclass, pos), s, pos, 0);
            if (obj == NULL)
            {
                if (withno == -2)
                    (void)i_self(p, pos, 1);
                else
                    np_error(p->np, pos, "the method '%s' needs an object", s->name);
                return i_int_node(p, 0, NULL, pos);
            }
            return i_method_call(p, obj, s, pos, 0);
        }
        for (i = 0; i < pr->nparams; i++)
        {
            if (pr->params[i].def == NULL)
                nreq = i + 1;
        }
        if (TOK.k != TK_LPAREN && nreq > 0 && s->overload == NULL)
        {
            /* a routine as a value (for a procedural variable or parameter) */
            n = node_new(p, E_PROCREF, pos);
            n->sym = s;
            n->ty = i_proc_type(p, pr);
            if (statement)
                np_error(p->np, pos, "'%s' needs arguments", s->name);
            return n;
        }
        return p_args_call(p, s, NULL, pos);
    }
    case SK_BUILTIN:
        return p_builtin(p, s, pos, statement);
    case SK_LABEL:
        np_error(p->np, pos, "'%s' is a label", s->name);
        return i_int_node(p, 0, NULL, pos);
    case SK_UNIT:
    {
        const char *name;
        Sym *t;
        p_expect(p, TK_DOT);
        pos = TOK.pos;
        name = p_ident(p);
        t = scope_find(s->ofunit->iface != NULL ? s->ofunit->iface : p->np->sysscope, np_lower(p->np, name));
        if (t == NULL && s->ofunit == p->u && p->u->impl != NULL)
            t = scope_find(p->u->impl, np_lower(p->np, name));
        if (t == NULL && (s->ofunit->issystem || s->ofunit == p->np->sysunit))
        {
            Mode m = p_mode(p);
            t = scope_find(MODE_OLD(m) ? p->np->sysold : p->np->sysdelphi, np_lower(p->np, name));
            if (t == NULL)
                t = scope_find(p->np->sysscope, np_lower(p->np, name));
        }
        /* a unit that re-exports ({$REEXPORT ON}): the units its interface uses (Gem.vr_trnfm, vdi's) */
        if (t == NULL && s->ofunit->reexport)
        {
            int j;
            for (j = s->ofunit->nifaceuses - 1; t == NULL && j >= 0; j--)
            {
                Unit *w = s->ofunit->uses.p[j];
                if (w->iface != NULL)
                    t = scope_find(w->iface, np_lower(p->np, name));
            }
        }
        if (t == NULL)
        {
            np_error(p->np, pos, "the unit '%s' has no '%s'", s->name, name);
            return i_int_node(p, 0, NULL, pos);
        }
        return i_name(p, t, pos, -1, statement);
    }
    }
    return i_int_node(p, 0, NULL, pos);
}

/*---------------------------------------------------------------------------*/

static Node *i_selectors(P *p, Node *e)
{
    for (;;)
    {
        Pos pos = TOK.pos;
        /* a property followed by more: its value */
        if (e->k == E_PROP && (TOK.k == TK_DOT || TOK.k == TK_CARET || TOK.k == TK_LBRACK || TOK.k == TK_LPAREN))
            e = p_prop_read(p, e);
        if (TOK.k == TK_DOT)
        {
            const char *name;
            Type *t = e->ty;
            int i;
            p_next(p);
            i_skip_specialize(p);
            name = p_ident(p);
            /* a helper's member first, as Delphi's */
            {
                Sym *m = t != NULL ? p_helper_member(p, t, np_lower(p->np, name)) : NULL;
                if (m == NULL && t != NULL && t->k == T_CLASSREF && t->base != NULL && t->base->k == T_CLASS)
                {
                    /* TFoo.Make: a class method, constant or class property of TFoo's helper */
                    m = p_helper_member(p, t->base, np_lower(p->np, name));
                    while (m != NULL && m->k == SK_PROC && !m->proc->isclassmethod)
                        m = m->overload;
                    if (m != NULL && m->k == SK_FIELD)
                        m = NULL;
                    if (m != NULL && m->k == SK_PROPERTY && !(m->prop->read != NULL && m->prop->read->k == SK_PROC && m->prop->read->proc->isclassmethod))
                        m = NULL;
                }
                if (m != NULL)
                {
                    e = i_member_access(p, e, m, pos);
                    continue;
                }
            }
            /* p.field for a pointer to a record or object: Delphi's shorthand for p^.field */
            if (t != NULL && t->k == T_PTR && t->base != NULL && (t->base->k == T_RECORD || t->base->k == T_OBJECT))
            {
                Node *d = node_new(p, E_DEREF, pos);
                d->a = e;
                d->ty = t->base;
                d->lvalue = 1;
                e = d;
                t = d->ty;
            }
            if (t != NULL && (type_isclasslike(t) || t->k == T_CLASSREF || t->k == T_INTF))
            {
                Type *ct = t->k == T_CLASSREF ? t->base : t;
                Sym *m = class_find(ct, np_lower(p->np, name));
                if ((m == NULL || m->k == SK_PROC) && TOK.k == TK_LT && i_generic_member(p, ct, name))
                {
                    /* TArray.Sort<Integer>(...): a generic method's instance */
                    e = p_generic_member_call(p, e, ct, name, pos);
                    continue;
                }
                if (m == NULL && TOK.k == TK_LPAREN)
                {
                    /* TArray.Sort(A): a generic method, its types inferred */
                    int nargs, n, found = 0;
                    Node **args;
                    Sym *gs;
                    for (n = 1; n <= 6 && !found; n++)
                    {
                        Sym *gs = class_find(ct, ar_printf(p->np, "%s`%d", np_lower(p->np, name), n));
                        found = gs != NULL && gs->gen != NULL;
                    }
                    if (found)
                    {
                        args = i_parse_args(p, &nargs);
                        gs = p_generic_infer(p, np_lower(p->np, name), ct, args, nargs, pos, 1);
                        e = gs != NULL ? i_generic_args_call(p, e, gs, args, nargs, 1, pos) : i_int_node(p, 0, NULL, pos);
                        continue;
                    }
                }
                if (m == NULL)
                {
                    np_error(p->np, pos, "the %s '%s' has no member '%s'", ct->k == T_OBJECT ? "object" : "class", type_name(p->np, ct), name);
                    return i_int_node(p, 0, NULL, pos);
                }
                if (t->k == T_CLASSREF && m->k == SK_PROC && p->inaddr && TOK.k != TK_LPAREN && TOK.k != TK_DOT)
                {
                    /* @TObj.Method: the method's code (Objects' stream registrations: Load, Store) */
                    e = node_new(p, E_PROCREF, pos);
                    e->sym = m;
                    e->ty = p->np->t_ptr;
                    continue;
                }
                if (t->k == T_CLASSREF && m->k == SK_PROC && !m->proc->isclassmethod && !(m->proc->isctor && ct->k == T_CLASS))
                {
                    /* TAncestor.Method in a descendant's method: Self's, not through the table (Turbo Pascal's inherited) */
                    Node *self = i_self(p, pos, 0);
                    if ((self == NULL || !class_descends(self->ty, ct)) && i_class_overload(m))
                    {
                        e = i_member_access(p, e, m, pos);
                        continue;
                    }
                    if (self == NULL || !class_descends(self->ty, ct))
                    {
                        np_error(p->np, pos, "'%s' needs an object, not a class", name);
                        return i_int_node(p, 0, NULL, pos);
                    }
                    e = i_method_call(p, p_convert(p, self, ct, "Self"), m, pos, 1);
                    continue;
                }
                e = i_member_access(p, e, m, pos);
                continue;
            }
            if (t == NULL || t->k != T_RECORD)
            {
                np_error(p->np, pos, "'.%s' needs a record", name);
                continue;
            }
            if (i_advrec(t))
            {
                /* fields, methods, properties, constants */
                Sym *m = class_find(t, np_lower(p->np, name));
                if ((m == NULL || m->k == SK_PROC) && TOK.k == TK_LT && i_generic_member(p, t, name))
                {
                    /* R.AsType<Integer>: a generic method's instance */
                    e = p_generic_member_call(p, e, t, name, pos);
                    continue;
                }
                if (m == NULL)
                {
                    np_error(p->np, pos, "the record has no member '%s'", name);
                    return i_int_node(p, 0, NULL, pos);
                }
                e = i_member_access(p, e, m, pos);
                continue;
            }
            for (i = 0; i < t->nfields; i++)
            {
                if (np_eq(t->fields[i]->name, name))
                    break;
            }
            if (i == t->nfields)
            {
                np_error(p->np, pos, "the record has no field '%s'", name);
                continue;
            }
            {
                Node *f = node_new(p, E_FIELD, pos);
                f->a = e;
                f->sym = t->fields[i];
                f->ty = f->sym->ty;
                f->lvalue = e->lvalue;
                e = f;
            }
        }
        else if (TOK.k == TK_LBRACK && e->ty != NULL && (e->ty->k == T_CLASS || e->ty->k == T_RECORD) && i_class_default(p, e->ty) != NULL)
        {
            /* obj[i]: the class's default array property */
            p_next(p);
            e = i_prop_node(p, e, i_class_default(p, e->ty), pos, 1);
        }
        else if (TOK.k == TK_LBRACK)
        {
            p_next(p);
            do
            {
                Node *ix = p_expr(p);
                Type *t = e->ty;
                Node *n;
                if (t == NULL)
                    continue;
                if (t->k == T_ARRAY)
                {
                    n = node_new(p, E_INDEX, ix->pos);
                    n->a = e;
                    n->b = p_convert(p, ix, t->index, "the index");
                    n->ty = t->base;
                    n->lvalue = e->lvalue;
                    n->down = p->u->rangecheck && ix->k != E_CONST; /* {$R+} */
                    if (ix->k == E_CONST && ix->v.k == V_INT && (ix->v.i < t->lo || ix->v.i > t->hi))
                        np_error(p->np, ix->pos, "the index %lld is outside %lld..%lld", (long long)ix->v.i, (long long)t->lo, (long long)t->hi);
                }
                else if (t->k == T_DYN || t->k == T_OPEN)
                {
                    n = node_new(p, E_INDEX, ix->pos);
                    n->a = e;
                    n->b = p_convert(p, ix, p->np->t_nint, "the index");
                    n->ty = t->base;
                    n->lvalue = 1;
                    n->down = p->u->rangecheck && t->k == T_DYN; /* {$R+} */
                }
                else if (t->k == T_STR || t->k == T_SSTR)
                {
                    n = node_new(p, E_STRCHAR, ix->pos);
                    n->a = e;
                    n->b = p_convert(p, ix, p->np->t_int32, "the index");
                    n->ty = p->np->t_char;
                    n->lvalue = e->lvalue;
                }
                else if (t->k == T_PTR && t->base != NULL)
                {
                    /* p[i] of a pointer: Delphi's {$POINTERMATH} for PChar and every typed pointer */
                    n = node_new(p, E_INDEX, ix->pos);
                    n->a = e;
                    n->b = p_convert(p, ix, p->np->t_nint, "the index");
                    n->ty = t->base;
                    n->lvalue = 1;
                }
                else
                {
                    np_error(p->np, ix->pos, "%s cannot be indexed", type_name(p->np, t));
                    continue;
                }
                e = n;
            } while (p_accept(p, TK_COMMA));
            p_expect(p, TK_RBRACK);
        }
        else if (TOK.k == TK_CARET)
        {
            Node *d;
            p_next(p);
            if (e->k == E_FIELD && e->a != NULL && e->a->ty == p->np->t_varrec && e->sym != NULL && e->ty != NULL)
            {
                /* TVarRec's values are in place here, behind pointers in Free Pascal: V.VInt64^ is V.VInt64 */
                const char *f = e->sym->key;
                if (strcmp(f, "vint64") == 0 || strcmp(f, "vqword") == 0 || strcmp(f, "vextended") == 0 || strcmp(f, "vcurrency") == 0)
                    continue;
                if (strcmp(f, "vstring") == 0 || strcmp(f, "vvariant") == 0)
                {
                    Type *vt = NULL;
                    if (f[1] == 's')
                        vt = p->np->t_sstr;
                    else
                    {
                        Sym *vs = p_lookup(p, "variant", NULL);
                        if (vs == NULL)
                            vs = p_autouse(p, "variant");
                        if (vs != NULL && vs->k == SK_TYPE)
                            vt = vs->ty;
                    }
                    if (vt != NULL)
                    {
                        Type *pt = type_new(p->np, T_PTR);
                        pt->base = vt;
                        pt->size = p->np->t_ptr->size;
                        pt->unit = p->u;
                        d = node_new(p, E_DEREF, pos);
                        d->a = i_conv_node(p, e, pt);
                        d->ty = vt;
                        d->lvalue = 1;
                        e = d;
                        continue;
                    }
                }
            }
            if (e->ty == NULL || e->ty->k != T_PTR)
            {
                np_error(p->np, pos, "'^' needs a pointer");
                continue;
            }
            d = node_new(p, E_DEREF, pos);
            d->a = e;
            /* an untyped Pointer's P^ is untyped: for untyped var parameters (Move(P^, ...)) and Ofs */
            d->ty = e->ty->base != NULL ? e->ty->base : p->np->t_untyped;
            d->lvalue = 1;
            e = d;
        }
        else if (TOK.k == TK_LPAREN && e->ty != NULL && e->ty->k == T_PROC && e->k != E_CALL)
            e = p_args_call(p, NULL, e, pos);
        else if (TOK.k == TK_LPAREN && e->ty != NULL && e->ty->k == T_INTF && e->ty->isref)
            e = i_ref_call(p, e, 1, pos);
        else
            return e;
    }
}

/*---------------------------------------------------------------------------*/

Node *p_designator(P *p, int statement)
{
    Pos pos = TOK.pos;
    Node *e;
    /* Free Pascal's specialize TList<Integer>.Create, specialize Max<Integer>(...) */
    if (TOK.k == TK_ID && np_eq(TOK.text, "specialize") && lex_peek(p->lx)->k == TK_ID)
    {
        p_next(p);
        pos = TOK.pos;
    }
    p_dotted(p);
    if (TOK.k == TK_ID && lex_peek(p->lx)->k == TK_LT && p_generic_kind(p, TOK.key) == 2)
    {
        /* Max<Integer>(...) */
        e = p_generic_call(p);
    }
    else if (TOK.k == TK_ID && lex_peek(p->lx)->k == TK_LPAREN && p_lookup(p, TOK.key, NULL) == NULL && p_generic_kind(p, TOK.key) == 2)
    {
        /* Max(1, 2): a generic routine's types inferred from the arguments */
        const char *key = TOK.key;
        int nargs;
        Node **args;
        Sym *gs;
        p_next(p);
        args = i_parse_args(p, &nargs);
        gs = p_generic_infer(p, key, NULL, args, nargs, pos, 1);
        e = gs != NULL ? i_call_with(p, gs, NULL, args, nargs, 1, pos) : i_int_node(p, 0, NULL, pos);
    }
    else if (TOK.k == TK_ID && lex_peek(p->lx)->k == TK_LT && p_generic_named(p, TOK.key))
    {
        /* TList<Integer>.Create, TPair<K, V>.Create(...) */
        Type *t = p_generic_use(p);
        if (t->tsym != NULL)
            e = i_name(p, t->tsym, pos, -1, statement);
        else
            e = i_int_node(p, 0, NULL, pos);
    }
    else if (TOK.k == TK_ID)
    {
        int withno;
        Sym *s = p_lookup(p, TOK.key, &withno);
        const char *name = TOK.text;
        if (s == NULL && (s = p_autouse(p, TOK.key)) != NULL)
            withno = -1;
        if (s == NULL)
        {
            np_error(p->np, pos, "unknown name '%s'", name);
            p_next(p);
            /* the rest of the designator, for the errors after it */
            e = i_int_node(p, 0, NULL, pos);
            if (TOK.k == TK_LPAREN)
            {
                int nargs;
                (void)i_parse_args(p, &nargs);
            }
            return e;
        }
        p_next(p);
        e = i_name(p, s, pos, withno, statement);
    }
    else if (TOK.k == KW_STRING && lex_peek(p->lx)->k == TK_DOT && p_helper_for(p, p->np->t_str) != NULL)
    {
        /* string.Join(...), string.Empty: the string helper's class members */
        p_next(p);
        e = i_type_member(p, p_helper_for(p, p->np->t_str), "string");
    }
    else if (TOK.k == KW_STRING)
    {
        /* string(x) */
        Type *t = p_string_type(p);
        e = i_typecast(p, t, pos);
    }
    else if (TOK.k == KW_INHERITED)
        e = p_inherited(p, pos, statement);
    else if (TOK.k == TK_LPAREN)
    {
        p_next(p);
        e = p_expr(p);
        p_expect(p, TK_RPAREN);
    }
    else
    {
        np_error(p->np, pos, "a name expected, not %s", tok_name(TOK.k));
        p_next(p);
        return i_int_node(p, 0, NULL, pos);
    }
    if (statement && e->k == E_CALL && e->sym == NULL && e->a == NULL)
        return e;
    return i_selectors(p, e);
}

/*---------------------------------------------------------------------------*/

/* 5.ToString, 2.5.IsNan: a number's helper */
static Node *i_literal_member(P *p, Node *n)
{
    if (TOK.k != TK_DOT || lex_peek(p->lx)->k != TK_ID || p_helper_for(p, n->ty) == NULL)
        return n;
    n = i_selectors(p, n);
    return n->k == E_PROP ? p_prop_read(p, n) : n;
}

/*---------------------------------------------------------------------------*/

static Node *i_factor(P *p)
{
    Pos pos = TOK.pos;
    Node *n;
    switch ((int)TOK.k)
    {
    case KW_PROCEDURE:
    case KW_FUNCTION:
        /* an anonymous method */
        return p_anon(p);
    case KW_IF:
        return i_cond(p);
    case TK_INT:
    {
        int64_t v = TOK.ival;
        int ubig = TOK.ubig;
        p_next(p);
        /* 10000000000000000000: a QWord */
        return i_literal_member(p, i_int_node(p, v, ubig ? p->np->t_uint64 : NULL, pos));
    }
    case TK_REAL:
    {
        double v = TOK.rval;
        p_next(p);
        return i_literal_member(p, i_real_node(p, v, pos));
    }
    case TK_STR:
    {
        int one = TOK.slen == 1;
        n = i_str_node(p, TOK.str, TOK.slen, pos);
        p_next(p);
        /* 'x'.IsLetter: a character's helper, for what a string's has not */
        if (one && TOK.k == TK_DOT && lex_peek(p->lx)->k == TK_ID && p_helper_member(p, p->np->t_char, lex_peek(p->lx)->key) != NULL &&
            p_helper_member(p, p->np->t_str, lex_peek(p->lx)->key) == NULL)
            return i_literal_member(p, p_convert(p, n, p->np->t_char, "a character"));
        if (TOK.k == TK_DOT && p_helper_for(p, p->np->t_str) != NULL)
        {
            /* 'a,b'.Split([',']), 'x'.Length: a string's helper (a one-character literal a string too) */
            n = i_selectors(p, p_convert(p, n, p->np->t_str, "a string"));
            if (n->k == E_PROP)
                n = p_prop_read(p, n);
        }
        return n;
    }
    case KW_NIL:
        p_next(p);
        n = p_const_node(p, p->np->t_nil, pos);
        n->v.k = V_NIL;
        return n;
    case TK_CARET:
    {
        /* Turbo Pascal's ^Y: the control character (Ctrl+Y, #25) */
        char c = 0;
        p_next(p);
        if (TOK.k == TK_ID && TOK.text[0] != 0 && TOK.text[1] == 0)
            c = (char)(((TOK.text[0] >= 'a' && TOK.text[0] <= 'z') ? TOK.text[0] - 32 : TOK.text[0]) ^ 0x40);
        else
            np_error(p->np, pos, "a control character (^A ... ^Z) expected");
        p_next(p);
        return i_int_node(p, (unsigned char)c, p->np->t_char, pos);
    }
    case TK_LBRACK:
        return i_setcons(p);
    case KW_NOT:
    {
        Node *a;
        p_next(p);
        a = i_factor(p);
        if (a->ty != NULL && i_ops(p, a->ty, NULL))
        {
            /* a record's (a Variant's) LogicalNot or BitwiseNot */
            Node *r = i_op_call(p, "LogicalNot", &a, 1, NULL, pos);
            if (r == NULL)
                r = i_op_call(p, "BitwiseNot", &a, 1, NULL, pos);
            if (r != NULL)
                return r;
        }
        if (a->ty == NULL || (a->ty->k != T_BOOL && a->ty->k != T_INT))
        {
            np_error(p->np, pos, "'not' needs a Boolean or an integer");
            return a;
        }
        if (a->k == E_CONST && a->v.k == V_INT)
        {
            if (a->ty->k == T_BOOL)
                return i_int_node(p, !a->v.i, a->ty, pos);
            n = i_int_node(p, ~a->v.i, a->ty, pos);
            if (a->ty->isunsigned && a->ty->size < 8)
                n->v.i &= (int64_t)((((uint64_t)1) << (a->ty->size * 8)) - 1);
            return n;
        }
        n = node_new(p, E_UNOP, pos);
        n->op = KW_NOT;
        n->a = a;
        n->ty = a->ty;
        return n;
    }
    case TK_MINUS:
    case TK_PLUS:
    {
        int op = TOK.k;
        Node *a;
        p_next(p);
        a = i_factor(p);
        if (i_ops(p, a->ty, NULL))
        {
            /* a record's Negative or Positive */
            Node *r = i_op_call(p, op == TK_MINUS ? "Negative" : "Positive", &a, 1, NULL, pos);
            if (r != NULL)
                return r;
            if (i_advrec(a->ty))
            {
                np_error(p->np, pos, "the record %s has no operator %s", type_name(p->np, a->ty), op == TK_MINUS ? "Negative" : "Positive");
                return a;
            }
        }
        if (a->ty == NULL || (a->ty->k != T_INT && a->ty->k != T_REAL))
        {
            np_error(p->np, pos, "a sign needs a number");
            return a;
        }
        if (op == TK_PLUS)
            return a;
        if (a->k == E_CONST)
        {
            if (a->v.k == V_INT)
                return i_int_node(p, -a->v.i, a->ty->isunsigned ? NULL : (a->ty->size <= i_integer(p)->size ? i_int_const_type(p, -a->v.i) : a->ty), pos);
            if (a->v.k == V_REAL)
                return i_real_node(p, -a->v.r, pos);
        }
        n = node_new(p, E_UNOP, pos);
        n->op = TK_MINUS;
        n->a = a;
        n->ty = a->ty->k == T_INT ? p_int_common(p, a->ty, i_integer(p)) : a->ty;
        return n;
    }
    case TK_AT:
    {
        Node *a;
        int was = p->inaddr, twice = 0;
        p_next(p);
        if (TOK.k == TK_AT)
        {
            /* Delphi's @@P: the procedure variable's own address */
            twice = 1;
            p_next(p);
        }
        p->inaddr = 1;
        a = p_designator(p, 0);
        p->inaddr = was;
        if (!twice && a->ty != NULL && a->ty->k == T_PROC && !a->ty->ofobject && a->lvalue && a->k != E_PROCREF &&
            p_mode(p) == MODE_DELPHI && !p->u->fpcdialect)
        {
            /* Delphi's @P of a procedure variable: the routine it holds, as a Pointer */
            n = node_new(p, E_CONV, pos);
            n->a = a;
            n->ty = p->np->t_ptr;
            return n;
        }
        if (a->k == E_CALL && a->noparens && a->sym != NULL)
        {
            /* @Routine; @Obj.Method: a method pointer, with its object */
            n = node_new(p, E_PROCREF, pos);
            n->sym = a->sym;
            n->a = a->a;
            n->nodispatch = a->nodispatch;
            n->ty = i_proc_type(p, a->sym->proc);
            a = n;
        }
        if (a->k == E_PROCREF)
        {
            if (a->a == NULL && a->sym != NULL && a->sym->proc != NULL && a->sym->proc->level > 0 && p_mode(p) == MODE_FPC)
            {
                /* Free Pascal's @Nested as a plain pointer (Objects' ForEach, FirstThat): the code
                 * and the frame it needs, nprt's NPLocal, called by np_call_local */
                a->field = 2;
                a->ty = p->np->t_ptr;
            }
            return a;
        }
        if (p_bitpart(a))
            np_error(p->np, pos, "'@' needs a variable, not a bitpacked element");
        if (!a->lvalue && !(a->k == E_VAR && a->sym->k == SK_PARAM))
        {
            /* a parameter's part (Free Pascal: @S[0] of a const parameter) */
            Node *r = a;
            while ((r->k == E_INDEX || r->k == E_FIELD || r->k == E_STRCHAR) && r->a != NULL)
                r = r->a;
            if (!(r->k == E_VAR && r->sym != NULL && r->sym->k == SK_PARAM))
                np_error(p->np, pos, "'@' needs a variable");
        }
        n = node_new(p, E_ADDR, pos);
        n->a = a;
        n->ty = p->np->t_ptr;
        return n;
    }
    default:
    {
        Node *d = p_designator(p, 0);
        if (d->k == E_PROP)
            d = p_prop_read(p, d);
        return d;
    }
    }
}

/*---------------------------------------------------------------------------*/

static Node *i_term(P *p)
{
    Node *a = i_factor(p);
    for (;;)
    {
        int op = TOK.k;
        Pos pos = TOK.pos;
        if (op != TK_STAR && op != TK_SLASH && op != KW_DIV && op != KW_MOD && op != KW_AND && op != KW_SHL && op != KW_SHR && op != KW_AS)
            return a;
        p_next(p);
        if (op == KW_AS)
        {
            /* x as TFoo: checked when the program runs */
            Node *b = i_factor(p);
            Node *c = node_new(p, E_CONV, pos);
            if (a->ty == NULL || (a->ty->k != T_CLASS && a->ty->k != T_INTF))
                np_error(p->np, a->pos, "'as' needs an object of a class on its left");
            if (b->ty == NULL || b->ty->k != T_CLASSREF)
            {
                np_error(p->np, b->pos, "'as' needs a class on its right");
                continue;
            }
            c->a = a;
            c->b = b;
            c->op = 2;
            c->ty = b->ty->base;
            a = c;
            continue;
        }
        a = i_binop(p, op, a, i_factor(p), pos);
    }
}

/*---------------------------------------------------------------------------*/

static Node *i_simple(P *p)
{
    Node *a = i_term(p);
    for (;;)
    {
        int op = TOK.k;
        Pos pos = TOK.pos;
        if (op != TK_PLUS && op != TK_MINUS && op != KW_OR && op != KW_XOR)
            return a;
        p_next(p);
        a = i_binop(p, op, a, i_term(p), pos);
    }
}

/*---------------------------------------------------------------------------*/

/* not a, a Boolean */
static Node *i_not(P *p, Node *a, Pos pos)
{
    Node *n;
    if (a->k == E_CONST && a->v.k == V_INT)
        return i_int_node(p, !a->v.i, a->ty, pos);
    n = node_new(p, E_UNOP, pos);
    n->op = KW_NOT;
    n->a = a;
    n->ty = a->ty;
    return n;
}

/*---------------------------------------------------------------------------*/

static int i_textlike(const Type *t)
{
    return type_isstring(t) || t->k == T_CHAR || t->k == T_WCHAR;
}

/* The type of "if c then a else b" */
static Type *i_cond_type(P *p, Node *a, Node *b)
{
    Type *ta = a->ty, *tb = b->ty, *t;
    if (ta->k == T_INT && tb->k == T_INT)
        return type_same(ta, tb) && a->k != E_CONST ? ta : p_int_common(p, ta, tb);
    if (type_same(ta, tb))
        return ta;
    if ((ta->k == T_INT || ta->k == T_REAL) && (tb->k == T_INT || tb->k == T_REAL))
        return ta->k == T_REAL && (tb->k == T_INT || ta->size >= tb->size) ? ta : tb;
    if (i_textlike(ta) && i_textlike(tb))
        return p->np->t_str;
    if (ta->k == T_NIL)
        return tb;
    if (tb->k == T_NIL)
        return ta;
    if (ta->k == T_CLASS && tb->k == T_CLASS)
    {
        /* the class both descend from */
        for (t = ta; t != NULL; t = t->parent)
        {
            Type *u;
            for (u = tb; u != NULL; u = u->parent)
            {
                if (type_same(t, u))
                    return t;
            }
        }
    }
    if (p_assignable(p, ta, b))
        return ta;
    if (p_assignable(p, tb, a))
        return tb;
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* Delphi 13's conditional expression: if c then a else b; only the one wanted is worked out */
static Node *i_cond(P *p)
{
    Pos pos = TOK.pos;
    Node *c, *a, *b, *n;
    Type *t;
    p_next(p);
    c = p_convert(p, p_expr(p), p->np->t_bool, "the condition");
    p_expect(p, KW_THEN);
    a = p_expr(p);
    p_expect(p, KW_ELSE);
    b = p_expr(p);
    if (a->ty == NULL || b->ty == NULL)
        return a;
    t = i_cond_type(p, a, b);
    if (t == NULL || t->k == T_NIL)
    {
        np_error(p->np, pos, "the two values of this 'if' have no type in common: %s and %s", type_name(p->np, a->ty), type_name(p->np, b->ty));
        return a;
    }
    a = p_convert(p, a, t, "the value after 'then'");
    b = p_convert(p, b, t, "the value after 'else'");
    if (c->k == E_CONST && c->v.k == V_INT)
        return c->v.i ? a : b;
    n = node_new(p, E_COND, pos);
    n->nargs = 1;
    n->args = ar_alloc(p->np, sizeof(Node *));
    n->args[0] = c;
    n->a = a;
    n->b = b;
    n->ty = t;
    return n;
}

/*---------------------------------------------------------------------------*/

Node *p_expr(P *p)
{
    Node *a = i_simple(p);
    for (;;)
    {
        int op = TOK.k;
        Pos pos = TOK.pos;
        if (op != TK_EQ && op != TK_NE && op != TK_LT && op != TK_GT && op != TK_LE && op != TK_GE && op != KW_IN && op != KW_IS &&
            !(op == KW_NOT && lex_peek(p->lx)->k == KW_IN))
            return a;
        p_next(p);
        if (op == KW_NOT || (op == KW_IS && TOK.k == KW_NOT))
        {
            /* Delphi 13's "x not in s" and "x is not TClass" */
            p_next(p);
            a = i_not(p, i_binop(p, op == KW_NOT ? KW_IN : KW_IS, a, i_simple(p), pos), pos);
            continue;
        }
        a = i_binop(p, op, a, i_simple(p), pos);
    }
}

/*---------------------------------------------------------------------------*/

Node *p_constexpr(P *p)
{
    return p_expr(p);
}

/*---------------------------------------------------------------------------*/

int64_t p_constint(P *p, Type **ty)
{
    Pos pos = TOK.pos;
    Node *e = p_expr(p);
    if (ty != NULL)
        *ty = e->ty;
    if (e->k != E_CONST || e->v.k != V_INT)
    {
        np_error(p->np, pos, "a constant integer expected");
        return 0;
    }
    return e->v.i;
}

/*---------------------------------------------------------------------------*/

/* A typed constant's value: (1, 2, 3), (x: 1; y: 2), 'abc' for an array of Char, [..] */
Node *p_typedconst(P *p, Type *ty)
{
    Pos pos = TOK.pos;
    if (i_isguid(p, ty) && TOK.k == TK_STR)
    {
        /* IID: TGUID = '{...}' */
        Node *s = p_expr(p), *g = s->k == E_CONST && s->v.k == V_STR ? i_guid_node(p, ty, ar_strndup(p->np, s->v.s, (size_t)s->v.slen), pos) : NULL;
        if (g != NULL)
            return g;
        np_error(p->np, pos, "a GUID is written '{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}'");
        return s;
    }
    if (ty->k == T_ARRAY)
    {
        Node *n = node_new(p, E_AGG, pos);
        Vec els = {0};
        int64_t count = type_count(ty), i;
        if (ty->base->k == T_CHAR && TOK.k == TK_STR)
        {
            /* array[0..n] of Char = 'text' */
            Node *s = p_expr(p);
            const char *bytes = s->v.k == V_STR ? s->v.s : "";
            int len = s->v.k == V_STR ? s->v.slen : 1;
            char one = (char)s->v.i;
            if (s->v.k != V_STR)
                bytes = &one;
            if (len != count)
                np_error(p->np, pos, "the array holds %lld characters, the string %d", (long long)count, len);
            for (i = 0; i < count; i++)
                vec_push(p->np, &els, i_int_node(p, i < len ? (unsigned char)bytes[i] : 0, p->np->t_char, pos));
        }
        else
        {
            p_expect(p, TK_LPAREN);
            for (i = 0; i < count; i++)
            {
                vec_push(p->np, &els, p_typedconst(p, ty->base));
                if (i + 1 < count)
                {
                    if (!p_accept(p, TK_COMMA))
                    {
                        np_error(p->np, TOK.pos, "the array has %lld elements", (long long)count);
                        break;
                    }
                }
            }
            p_expect(p, TK_RPAREN);
        }
        n->args = (Node **)els.p;
        n->nargs = els.n;
        n->ty = ty;
        return n;
    }
    if (ty->k == T_RECORD || (ty->k == T_OBJECT && !ty->hasvmt))
    {
        /* a record's fields; an object without virtual methods, Turbo Pascal's TPoint = (X: 16; Y: 6), all of its own and its parents' */
        Node *n = node_new(p, E_AGG, pos);
        Sym **fl = ty->k == T_OBJECT ? (Sym **)ty->allfields.p : ty->fields;
        int nf = ty->k == T_OBJECT ? ty->allfields.n : ty->nfields;
        int i;
        n->ty = ty;
        n->nargs = nf;
        n->args = ar_alloc(p->np, sizeof(Node *) * (size_t)(nf ? nf : 1));
        p_expect(p, TK_LPAREN);
        while (TOK.k == TK_ID)
        {
            Pos fp = TOK.pos;
            const char *name = p_ident(p);
            for (i = 0; i < nf; i++)
            {
                if (np_eq(fl[i]->name, name))
                    break;
            }
            p_expect(p, TK_COLON);
            if (i == nf)
            {
                np_error(p->np, fp, "the record has no field '%s'", name);
                (void)p_expr(p);
            }
            else
                n->args[i] = p_typedconst(p, fl[i]->ty);
            if (!p_accept(p, TK_SEMI))
                break;
        }
        p_expect(p, TK_RPAREN);
        return n;
    }
    {
        Node *e = p_expr(p);
        if (e->k == E_ADDR && e->a->k == E_VAR && e->a->sym->owner == NULL)
            return p_convert(p, e, ty, "the constant");
        if (e->k == E_PROCREF)
            return p_convert(p, e, ty, "the constant");
        /* TypeOf(TObj) and Ofs(TypeOf(TObj)^): a VMT's address, known when linking */
        if (e->k == E_BUILTIN && (e->op == B_TYPEOF || (e->op == B_OFS && e->field == 1 && e->a->k == E_BUILTIN && e->a->op == B_TYPEOF)))
            return p_convert(p, e, ty, "the constant");
        /* Pointer(-1): an address made of a number (Free Pascal's xbios unit's KT_NOCHANGE) */
        if (e->k == E_CONV && e->ty != NULL && e->ty->k == T_PTR && e->a != NULL && e->a->k == E_CONST && e->a->v.k == V_INT)
        {
            /* a constant of the pointer type, the number its value (emit.c's i_const casts it) */
            Node *c = p_const_node(p, ty->k == T_PTR || ty->k == T_PROC ? ty : e->ty, e->pos);
            c->v = e->a->v;
            return c;
        }
        if (e->k != E_CONST)
            np_error(p->np, e->pos, "the value must be known when compiling");
        return p_convert(p, e, ty, "the constant");
    }
}

/*---------------------------------------------------------------------------*/
/* Built-in routines */

static Node *i_bnode(P *p, int b, Pos pos, Type *ty)
{
    Node *n = node_new(p, E_BUILTIN, pos);
    n->op = b;
    n->ty = ty;
    n->down = p->u->iocheck; /* {$I+} where it is written */
    return n;
}

/*---------------------------------------------------------------------------*/

/* A type or an expression, for SizeOf, High, Low */
static Node *i_type_or_expr(P *p, Type **ty)
{
    *ty = NULL;
    if (TOK.k == TK_ID)
    {
        Sym *s = p_lookup(p, TOK.key, NULL);
        if (s != NULL && s->k == SK_TYPE && lex_peek(p->lx)->k != TK_LPAREN)
        {
            p_next(p);
            *ty = s->ty;
            return NULL;
        }
    }
    else if (TOK.k == KW_STRING && lex_peek(p->lx)->k != TK_LPAREN)
    {
        *ty = p_string_type(p);
        return NULL;
    }
    {
        Node *e = p_expr(p);
        *ty = e->ty;
        return e;
    }
}

/*---------------------------------------------------------------------------*/

static int i_is_file(const Type *t)
{
    return t != NULL && (t->k == T_TEXT || t->k == T_FILE);
}

/*---------------------------------------------------------------------------*/

int p_bitpart(const Node *n)
{
    if (n == NULL)
        return 0;
    if (n->k == E_INDEX && n->a != NULL && n->a->ty != NULL && n->a->ty->k == T_ARRAY && n->a->ty->ebits > 0)
        return 1;
    return n->k == E_FIELD && n->sym != NULL && n->sym->bitw > 0;
}

static void i_need_var(P *p, Node *e, const char *what)
{
    if (!e->lvalue)
        np_error(p->np, e->pos, "%s needs a variable", what);
    else if (p_bitpart(e))
        np_error(p->np, e->pos, "%s needs a variable, not a bitpacked element (it has no address)", what);
}

/*---------------------------------------------------------------------------*/

static Node *i_write(P *p, int b, Pos pos)
{
    Node *n = i_bnode(p, b, pos, p->np->t_void);
    Vec args = {0};
    int first = 1;
    if (p_accept(p, TK_LPAREN))
    {
        if (b == B_WRITESTR)
        {
            /* WriteStr(S, ...): S first, then what Write takes */
            n->b = p_expr(p);
            i_need_var(p, n->b, "WriteStr");
            if (n->b->ty == NULL || (n->b->ty->k != T_STR && n->b->ty->k != T_SSTR))
                np_error(p->np, n->b->pos, "WriteStr needs a string variable first");
            first = 0;
            if (!p_accept(p, TK_COMMA))
            {
                p_expect(p, TK_RPAREN);
                return n;
            }
        }
        else if (b == B_READSTR)
        {
            /* ReadStr(S, ...): S first, then what Read takes */
            n->b = p_expr(p);
            if (n->b->ty == NULL || (n->b->ty->k != T_STR && n->b->ty->k != T_SSTR && n->b->ty->k != T_CHAR))
                np_error(p->np, n->b->pos, "ReadStr needs a string first");
            else if (n->b->ty->k != T_STR)
                n->b = p_convert(p, n->b, p->np->t_str, "ReadStr's string");
            first = 0;
            if (!p_accept(p, TK_COMMA))
            {
                p_expect(p, TK_RPAREN);
                return n;
            }
        }
        if (TOK.k != TK_RPAREN)
        {
            do
            {
                Node *a = p_expr(p);
                Type *t;
                /* a function's reference: its value */
                if (a->ty != NULL && a->ty->k == T_INTF && a->ty->isref && a->ty->nparams == 0 && a->ty->result != NULL && a->k != E_CALL)
                    a = i_ref_call(p, a, 0, a->pos);
                t = a->ty;
                if (first && i_is_file(t))
                {
                    n->a = a;
                    first = 0;
                    continue;
                }
                first = 0;
                if (b == B_WRITE || b == B_WRITELN || b == B_WRITESTR)
                {
                    if (p_accept(p, TK_COLON))
                    {
                        a->c = p_convert(p, p_expr(p), p->np->t_int32, "the width");
                        if (p_accept(p, TK_COLON))
                            a->d = p_convert(p, p_expr(p), p->np->t_int32, "the decimals");
                    }
                    if (!(n->a != NULL && n->a->ty->k == T_FILE) && (i_pwchar(t) || t->k == T_WCHAR || (i_charr(t) && t->base->k == T_WCHAR && a->lvalue)))
                    {
                        a = p_convert(p, a, p->np->t_str, "Write");
                        t = a->ty;
                    }
                    if (n->a != NULL && n->a->ty->k == T_FILE)
                    {
                        if (n->a->ty->base == NULL || !p_assignable(p, n->a->ty->base, a))
                            np_error(p->np, a->pos, "the file holds %s", type_name(p->np, n->a->ty->base));
                        else
                            a = p_convert(p, a, n->a->ty->base, "the record");
                    }
                    else if (i_advrec(t) && p_assignable(p, p->np->t_str, a))
                    {
                        /* a Variant: as its string */
                        a = p_convert(p, a, p->np->t_str, "Write");
                        t = a->ty;
                    }
                    else if (!type_ordinal(t) && t->k != T_REAL && t->k != T_STR && t->k != T_SSTR && !i_pchar(t) &&
                             !(t->k == T_ARRAY && t->base->k == T_CHAR))
                        np_error(p->np, a->pos, "Write cannot write %s", type_name(p->np, t));
                }
                else
                {
                    i_need_var(p, a, "Read");
                    if (n->a != NULL && n->a->ty->k == T_FILE)
                        ;
                    else if (!(type_ordinal(t) && t->k != T_ENUM && t->k != T_BOOL) && t->k != T_REAL && t->k != T_STR && t->k != T_SSTR)
                        np_error(p->np, a->pos, "Read cannot read %s", type_name(p->np, t));
                }
                vec_push(p->np, &args, a);
            } while (p_accept(p, TK_COMMA));
        }
        p_expect(p, TK_RPAREN);
    }
    if (n->a != NULL && n->a->ty->k == T_FILE && (b == B_WRITELN || b == B_READLN))
        np_error(p->np, pos, "%s is for text files", b == B_WRITELN ? "WriteLn" : "ReadLn");
    n->args = (Node **)args.p;
    n->nargs = args.n;
    return n;
}

/*---------------------------------------------------------------------------*/

Node *p_builtin(P *p, Sym *sym, Pos pos, int statement)
{
    NPascal *np = p->np;
    int b = sym->builtin;
    Node *n, **a;
    int na, i;
    Type *t;
    (void)statement;
    switch (b)
    {
    case B_WRITE:
    case B_WRITELN:
    case B_WRITESTR:
    case B_READSTR:
    case B_READ:
    case B_READLN:
        return i_write(p, b, pos);
    case B_DEFAULT:
    {
        /* Default(T): T's zero value (nil, 0, '', a record of zeros) */
        Type *dt;
        p_expect(p, TK_LPAREN);
        dt = p_type(p);
        p_expect(p, TK_RPAREN);
        if (type_ordinal(dt))
            return i_int_node(p, 0, dt, pos);
        n = i_bnode(p, B_DEFAULT, pos, dt);
        n->opty = dt;
        return n;
    }
    case B_BITSIZEOF:
    {
        /* BitSizeOf(T or X): SizeOf's times 8, a bitpacked element's or field's own bits */
        Node *e, *sz;
        p_expect(p, TK_LPAREN);
        e = i_type_or_expr(p, &t);
        p_expect(p, TK_RPAREN);
        if (t == NULL)
            return i_int_node(p, 0, NULL, pos);
        if (e != NULL && p_bitpart(e))
            return i_int_node(p, e->k == E_FIELD ? e->sym->bitw : e->a->ty->ebits, i_integer(p), pos);
        if (type_ordinal(t) || t->k == T_REAL || t->k == T_PTR || t->k == T_SSTR || t->k == T_SET || t->k == T_STR || t->k == T_DYN || t->k == T_PROC ||
            t->k == T_CLASS || t->k == T_CLASSREF)
            return i_int_node(p, (int64_t)t->size * 8, i_integer(p), pos);
        sz = i_bnode(p, B_SIZEOF, pos, i_integer(p));
        sz->a = e;
        sz->opty = t;
        sz->field = 1;
        return i_binop(p, TK_STAR, sz, i_int_node(p, 8, i_integer(p), pos), pos);
    }
    case B_ISMANAGED:
    {
        /* IsManagedType(T or a value): does it hold references (strings, interfaces, dynamic
           arrays, records with management operators), a constant */
        Node *e;
        p_expect(p, TK_LPAREN);
        e = i_type_or_expr(p, &t);
        p_expect(p, TK_RPAREN);
        (void)e;
        return i_int_node(p, i_ismanaged(t), p->np->t_bool, pos);
    }
    case B_TYPEINFO:
    {
        /* TypeInfo(T): T's run-time type information (emit.c), a Pointer */
        Node *e;
        p_expect(p, TK_LPAREN);
        e = i_type_or_expr(p, &t);
        p_expect(p, TK_RPAREN);
        (void)e;
        n = i_bnode(p, B_TYPEINFO, pos, p->np->t_ptr);
        n->opty = t != NULL ? t : p->np->t_ptr;
        return n;
    }
    case B_NAMEOF:
    {
        /* Delphi 13's NameOf(A.B.C): 'C', what it names must exist */
        const char *name = "";
        Token *nx;
        p_expect(p, TK_LPAREN);
        nx = lex_peek(p->lx);
        if (TOK.k != TK_ID)
            np_error(p->np, TOK.pos, "NameOf needs a name");
        else if (nx->k != TK_DOT && nx->k != TK_RPAREN)
            np_error(p->np, TOK.pos, "NameOf takes a name only");
        else if (p_lookup(p, TOK.key, NULL) == NULL)
            np_error(p->np, TOK.pos, "unknown name '%s'", TOK.text);
        while (TOK.k == TK_ID)
        {
            name = ar_strdup(p->np, TOK.text);
            p_next(p);
            if (TOK.k != TK_DOT)
                break;
            p_next(p);
        }
        p_expect(p, TK_RPAREN);
        return i_str_node(p, name, (int)strlen(name), pos);
    }
    case B_SIZEOF:
    case B_HIGH:
    case B_LOW:
    {
        Node *e;
        p_expect(p, TK_LPAREN);
        e = i_type_or_expr(p, &t);
        p_expect(p, TK_RPAREN);
        if (t == NULL)
            return i_int_node(p, 0, NULL, pos);
        if (b == B_SIZEOF)
        {
            if (type_ordinal(t) || t->k == T_REAL || t->k == T_PTR || t->k == T_SSTR || t->k == T_SET || t->k == T_STR || t->k == T_DYN || t->k == T_PROC || t->k == T_CLASS || t->k == T_CLASSREF)
                return i_int_node(p, t->size, i_integer(p), pos);
            if (t->k == T_OPEN)
            {
                n = i_bnode(p, B_SIZEOF, pos, p->np->t_int32);
                n->a = e;
                return n;
            }
            /* (Free Pascal's mode: a SizeInt, not its 16-bit Integer -- a big array's size) */
            n = i_bnode(p, B_SIZEOF, pos, p_mode(p) == MODE_FPC ? p->np->t_int64 : i_integer(p));
            n->a = e;
            n->opty = t; /* the type, for C's sizeof */
            n->field = 1;
            return n;
        }
        if (type_ordinal(t))
        {
            /* High(QWord): all 64 bits (its hi kept at Int64's for comparisons) */
            n = i_int_node(p, b == B_HIGH ? (t->size == 8 && t->isunsigned ? -1 : t->hi) : t->lo, t, pos);
            return n;
        }
        if (t->k == T_ARRAY)
            return i_int_node(p, b == B_HIGH ? t->hi : t->lo, t->index, pos);
        if (t->k == T_SSTR)
            return i_int_node(p, b == B_HIGH ? t->sslen : 0, p->np->t_uint8, pos);
        if ((t->k == T_DYN || t->k == T_OPEN || t->k == T_STR) && e != NULL)
        {
            if (b == B_LOW)
                return i_int_node(p, t->k == T_STR ? 1 : 0, NULL, pos);
            n = i_bnode(p, B_HIGH, pos, t->k == T_STR ? p->np->t_int32 : p->np->t_nint);
            n->a = e;
            return n;
        }
        np_error(np, pos, "%s does not take %s", sym->name, type_name(np, t));
        return i_int_node(p, 0, NULL, pos);
    }
    case B_TYPEOF:
    {
        /* TypeOf(TObj) or TypeOf(obj): the VMT of an object type with virtual methods */
        Node *e;
        p_expect(p, TK_LPAREN);
        e = i_type_or_expr(p, &t);
        p_expect(p, TK_RPAREN);
        n = i_bnode(p, B_TYPEOF, pos, np->t_ptr);
        if (t == NULL || t->k != T_OBJECT || !t->hasvmt)
        {
            np_error(np, pos, "TypeOf needs an object type with virtual methods");
            return p_const_node(p, np->t_nil, pos);
        }
        n->a = e;
        n->opty = t;
        return n;
    }
    case B_GETFRAME:
    {
        /* get_frame, get_caller_frame(...), get_pc_addr: Free Pascal's frame intrinsics; a nested
         * routine's address carries its frame here (E_ADDR), so these are nil */
        if (p_accept(p, TK_LPAREN))
        {
            if (TOK.k != TK_RPAREN)
            {
                do
                    (void)p_expr(p);
                while (p_accept(p, TK_COMMA));
            }
            p_expect(p, TK_RPAREN);
        }
        n = p_const_node(p, np->t_nil, pos);
        n->v.k = V_NIL;
        return n;
    }
    case B_PI:
        if (p_accept(p, TK_LPAREN))
            p_expect(p, TK_RPAREN);
        return i_real_node(p, 3.14159265358979323846, pos);
    case B_PARAMCOUNT:
    case B_IORESULT:
    case B_RANDOMIZE:
        if (p_accept(p, TK_LPAREN))
            p_expect(p, TK_RPAREN);
        return i_bnode(p, b, pos, b == B_RANDOMIZE ? np->t_void : i_integer(p));
    case B_EXIT:
    {
        n = i_bnode(p, B_EXIT, pos, np->t_void);
        if (p_accept(p, TK_LPAREN))
        {
            if (TOK.k != TK_RPAREN)
            {
                Node *v = p_expr(p);
                if (p->proc == NULL || p->proc->result == NULL)
                    np_error(np, v->pos, "Exit with a value only in a function");
                else
                {
                    Node *r;
                    Node **args = ar_alloc(np, sizeof(Node *));
                    r = p_convert(p, v, p->proc->result, "the result");
                    args[0] = r;
                    n->args = args;
                    n->nargs = 1;
                }
            }
            p_expect(p, TK_RPAREN);
        }
        return n;
    }
    case B_BREAK:
    case B_CONTINUE:
        if (p_accept(p, TK_LPAREN))
            p_expect(p, TK_RPAREN);
        return i_bnode(p, b, pos, np->t_void);
    case B_NEW:
    case B_DISPOSE:
    {
        /* New(P), New(P, Init(...)), New(PType[, Init(...)]) as a function; Dispose(P[, Done]) */
        Node *ptr = NULL;
        Type *pt = NULL;
        n = i_bnode(p, b, pos, np->t_void);
        p_expect(p, TK_LPAREN);
        if (b == B_NEW && TOK.k == TK_ID)
        {
            Sym *s;
            Tok nx;
            p_dotted(p);
            s = p_lookup(p, TOK.key, NULL);
            nx = lex_peek(p->lx)->k;
            if (s != NULL && s->k == SK_UNIT && nx == TK_DOT)
            {
                /* New(Dialogs.PCheckBoxes, Init(...)): a type of a unit by its name */
                Sym *ts;
                p_next(p);
                p_next(p);
                ts = TOK.k == TK_ID ? scope_find(s->ofunit->iface, TOK.key) : NULL;
                if (ts != NULL && ts->k == SK_TYPE)
                {
                    p_next(p);
                    pt = ts->ty;
                    n->ty = pt;
                }
                else
                {
                    np_error(np, TOK.pos, "the unit '%s' has no type '%s'", s->ofunit->name, TOK.text);
                    p_next(p);
                }
            }
            else if (s != NULL && s->k == SK_TYPE && nx != TK_LPAREN && nx != TK_DOT)
            {
                p_next(p);
                pt = s->ty;
                n->ty = pt;
            }
        }
        if (pt == NULL)
        {
            ptr = p_expr(p);
            pt = ptr->ty;
            if (b == B_NEW)
                i_need_var(p, ptr, "New");
            n->args = ar_alloc(np, sizeof(Node *));
            n->args[0] = ptr;
            n->nargs = 1;
        }
        n->opty = pt;
        if (pt == NULL || pt->k != T_PTR || pt->base == NULL)
            np_error(np, pos, "%s needs a typed pointer", sym->name);
        else if (p_accept(p, TK_COMMA))
        {
            Type *ot = pt->base;
            Pos cp = TOK.pos;
            const char *name = p_ident(p);
            Sym *m = ot->k == T_OBJECT ? class_find(ot, np_lower(np, name)) : NULL;
            if (m == NULL || m->k != SK_PROC || !(b == B_NEW ? m->proc->isctor : m->proc->isdtor))
                np_error(np, cp, "'%s' is not a %s of the object", name, b == B_NEW ? "constructor" : "destructor");
            else
            {
                Node *obj = node_new(p, E_DEREF, cp);
                obj->a = ptr;
                obj->ty = ot;
                obj->lvalue = 1;
                n->c = i_method_call(p, obj, m, cp, 0);
            }
        }
        p_expect(p, TK_RPAREN);
        return n;
    }
    case B_STR:
    {
        /* Str(x:w:d, s) */
        Node *x, *s;
        n = i_bnode(p, B_STR, pos, np->t_void);
        p_expect(p, TK_LPAREN);
        x = p_expr(p);
        if (p_accept(p, TK_COLON))
        {
            x->c = p_convert(p, p_expr(p), np->t_int32, "the width");
            if (p_accept(p, TK_COLON))
                x->d = p_convert(p, p_expr(p), np->t_int32, "the decimals");
        }
        p_expect(p, TK_COMMA);
        s = p_expr(p);
        p_expect(p, TK_RPAREN);
        if (x->ty->k != T_INT && x->ty->k != T_REAL)
            np_error(np, x->pos, "Str writes a number");
        i_need_var(p, s, "Str");
        if (!type_isstring(s->ty))
            np_error(np, s->pos, "Str writes into a string");
        n->args = ar_alloc(np, sizeof(Node *) * 2);
        n->args[0] = x;
        n->args[1] = s;
        n->nargs = 2;
        return n;
    }
    default:
        break;
    }

    /* the rest: arguments in parentheses, checked per routine */
    a = i_parse_args(p, &na);
    n = i_bnode(p, b, pos, np->t_void);
    n->args = a;
    n->nargs = na;
#define NEED(lo, hi)                                                                                                  \
    do                                                                                                                \
    {                                                                                                                 \
        if (na < (lo) || na > (hi))                                                                                   \
        {                                                                                                             \
            if ((lo) == (hi))                                                                                         \
                np_error(np, pos, "%s takes %d argument%s", sym->name, (lo), (lo) == 1 ? "" : "s");                   \
            else                                                                                                      \
                np_error(np, pos, "%s takes %d to %d arguments", sym->name, (lo), (hi));                              \
            n->nargs = 0;                                                                                             \
            n->ty = np->t_int32;                                                                                      \
            return n;                                                                                                 \
        }                                                                                                             \
    } while (0)
    switch (b)
    {
    case B_LENGTH:
        NEED(1, 1);
        t = a[0]->ty;
        if (a[0]->k == E_CONST && (a[0]->v.k == V_STR || t->k == T_CHAR))
            return i_int_node(p, t->k == T_CHAR ? 1 : a[0]->v.slen, i_integer(p), pos);
        if (t->k == T_ARRAY)
            return i_int_node(p, type_count(t), i_integer(p), pos);
        if (t->k != T_STR && t->k != T_SSTR && t->k != T_DYN && t->k != T_OPEN && !i_pchar(t) && !i_pwchar(t))
            np_error(np, pos, "Length needs a string or an array");
        n->ty = (t->k == T_DYN || t->k == T_OPEN) ? (MODE_OLD(p_mode(p)) ? np->t_int32 : np->t_nint) : (t->k == T_SSTR ? np->t_uint8 : i_integer(p));
        if (t->k == T_STR && !MODE_OLD(p_mode(p)))
            n->ty = np->t_int32;
        return n;
    case B_PACK:
    case B_UNPACK:
    {
        /* Pack(A, I, Z), Unpack(Z, A, I): A's elements from I, as many as Z has, the same type */
        Node *ua, *z, *ix;
        NEED(3, 3);
        ua = b == B_PACK ? a[0] : a[1];
        z = b == B_PACK ? a[2] : a[0];
        ix = b == B_PACK ? a[1] : a[2];
        if (ua->ty->k != T_ARRAY || z->ty->k != T_ARRAY ||
            !(type_same(ua->ty->base, z->ty->base) || (type_ordinal(ua->ty->base) && type_ordinal(z->ty->base) && ua->ty->base->k == z->ty->base->k &&
                                                       ua->ty->base->lo == z->ty->base->lo && ua->ty->base->hi == z->ty->base->hi)))
        {
            np_error(np, pos, "%s needs two arrays of the same elements", sym->name);
            return n;
        }
        i_need_var(p, b == B_PACK ? z : ua, sym->name);
        if (ua->ty->index != NULL)
            ix = p_convert(p, ix, ua->ty->index, sym->name);
        if (ix->k == E_CONST && (ix->v.i < ua->ty->lo || ix->v.i + type_count(z->ty) - 1 > ua->ty->hi))
            np_error(np, pos, "%s: the unpacked array has no %lld elements from %lld", sym->name, (long long)type_count(z->ty), (long long)ix->v.i);
        if (b == B_PACK)
            a[1] = ix;
        else
            a[2] = ix;
        n->ty = np->t_void;
        return n;
    }
    case B_INITIALIZE:
    case B_FINALIZE:
        NEED(1, 2);
        i_need_var(p, a[0], sym->name);
        if (na > 1)
            a[1] = p_convert(p, a[1], np->t_int64, sym->name);
        n->ty = np->t_void;
        return n;
    case B_INITARRAY:
    case B_FINIARRAY:
        NEED(3, 3);
        if (a[1]->k != E_BUILTIN || a[1]->op != B_TYPEINFO || a[1]->opty == NULL)
            np_error(np, pos, "%s needs TypeInfo(T) here", sym->name);
        else
            n->opty = a[1]->opty;
        a[0] = p_convert(p, a[0], np->t_ptr, sym->name);
        a[2] = p_convert(p, a[2], np->t_int64, sym->name);
        n->ty = np->t_void;
        return n;
    case B_SETLENGTH:
        NEED(2, 16);
        i_need_var(p, a[0], "SetLength");
        if (a[0]->ty->k != T_STR && a[0]->ty->k != T_SSTR && a[0]->ty->k != T_DYN)
            np_error(np, pos, "SetLength needs a string or a dynamic array");
        a[1] = p_convert(p, a[1], np->t_nint, "the length");
        {
            /* SetLength(A, 3, 4): a length for each dimension */
            int i;
            for (i = 2, t = a[0]->ty; i < na; i++)
            {
                if (t->k != T_DYN || t->base->k != T_DYN)
                {
                    np_error(np, pos, "SetLength has more lengths than the array has dimensions");
                    break;
                }
                t = t->base;
                a[i] = p_convert(p, a[i], np->t_nint, "the length");
            }
        }
        return n;
    case B_COPY:
        NEED(1, 3);
        t = a[0]->ty;
        if (t->k == T_OPEN && na == 1)
        {
            n->ty = type_new(np, T_DYN);
            n->ty->base = t->base;
            n->ty->size = np->t_ptr->size;
            n->ty->managed = 1;
            return n;
        }
        if (t->k == T_DYN)
        {
            /* Copy(A[, From[, Count]]): a new array, its elements referenced */
            int i;
            for (i = 1; i < na; i++)
                a[i] = p_convert(p, a[i], np->t_int64, "Copy");
            n->ty = t;
            return n;
        }
        if (na < 2)
            np_error(np, pos, "Copy of a string takes 2 or 3 arguments");
        if (!i_strlike(t) && !i_pchar(t) && !i_pwchar(t))
            np_error(np, pos, "Copy needs a string");
        n->ty = t->k == T_STR ? t : t->k == T_SSTR ? np->t_sstr : i_strlit_type(p); /* (a string's own type: its code page) */
        if (i_pchar(t) || i_pwchar(t))
            n->ty = np->t_str;
        a[0] = p_convert(p, a[0], n->ty, "Copy");
        a[1] = p_convert(p, a[1], np->t_int32, "the start");
        if (na == 3)
            a[2] = p_convert(p, a[2], np->t_int32, "the count");
        return n;
    case B_POS:
        NEED(2, 3);
        {
            Type *st = (a[1]->ty->k == T_SSTR && a[0]->ty->k != T_STR) ? np->t_sstr : np->t_str;
            if (!i_strlike(a[0]->ty) || !i_strlike(a[1]->ty))
                np_error(np, pos, "Pos needs strings");
            a[0] = p_convert(p, a[0], st, "Pos");
            a[1] = p_convert(p, a[1], st, "Pos");
            if (na == 3)
                a[2] = p_convert(p, a[2], np->t_int32, "the start");
            n->ty = i_integer(p);
            n->opty = st;
        }
        return n;
    case B_DELETE:
        NEED(3, 3);
        i_need_var(p, a[0], "Delete");
        if (a[0]->ty->k == T_DYN)
        {
            a[1] = p_convert(p, a[1], np->t_int64, "the start");
            a[2] = p_convert(p, a[2], np->t_int64, "the count");
            return n;
        }
        if (!type_isstring(a[0]->ty))
            np_error(np, pos, "Delete needs a string variable");
        a[1] = p_convert(p, a[1], np->t_int32, "the start");
        a[2] = p_convert(p, a[2], np->t_int32, "the count");
        return n;
    case B_INSERT:
        NEED(3, 3);
        i_need_var(p, a[1], "Insert");
        if (a[1]->ty->k == T_DYN)
        {
            /* an element, or an array's elements, before the place */
            t = a[1]->ty;
            if (!p_assignable(p, t, a[0]) || (t->base->k == T_DYN && p_assignable(p, t->base, a[0])))
            {
                Node *one = node_new(p, E_ARRCONS, pos);
                one->ty = type_new(np, T_OPEN);
                one->ty->base = t->base;
                one->nargs = 1;
                one->args = ar_alloc(np, sizeof(Node *));
                one->args[0] = p_convert(p, a[0], t->base, "Insert");
                a[0] = i_newarray(p, one, t, pos);
            }
            else
                a[0] = p_convert(p, a[0], t, "Insert");
            a[2] = p_convert(p, a[2], np->t_int64, "the place");
            return n;
        }
        if (!type_isstring(a[1]->ty))
            np_error(np, pos, "Insert needs a string variable");
        a[0] = p_convert(p, a[0], a[1]->ty->k == T_STR ? np->t_str : np->t_sstr, "Insert");
        a[2] = p_convert(p, a[2], np->t_int32, "the place");
        return n;
    case B_CONCAT:
    {
        Node *e;
        if (na < 1)
        {
            np_error(np, pos, "Concat needs strings");
            return i_str_node(p, "", 0, pos);
        }
        e = a[0];
        for (i = 1; i < na; i++)
            e = i_binop(p, TK_PLUS, e, a[i], pos);
        if (na == 1 && i_strlike(e->ty))
            e = p_convert(p, e, i_strlit_type(p), "Concat");
        return e;
    }
    case B_CHR:
        NEED(1, 1);
        if (a[0]->ty->k != T_INT)
            np_error(np, pos, "Chr needs an integer");
        if (a[0]->k == E_CONST)
            return i_int_node(p, a[0]->v.i & 255, np->t_char, pos);
        n->ty = np->t_char;
        return n;
    case B_ORD:
        NEED(1, 1);
        if (!type_ordinal(a[0]->ty) && a[0]->ty->k != T_PTR)
            np_error(np, pos, "Ord needs an ordinal");
        n->ty = a[0]->ty->size == 8 ? np->t_int64 : (a[0]->ty->k == T_INT && a[0]->ty->isunsigned && a[0]->ty->size == 4 ? np->t_uint32 : i_integer(p));
        if (MODE_OLD(p_mode(p)) && a[0]->ty->size >= 4)
            n->ty = np->t_int32;
        if (a[0]->k == E_CONST && a[0]->v.k == V_INT)
            return i_int_node(p, a[0]->v.i, n->ty, pos);
        return n;
    case B_SUCC:
    case B_PRED:
        NEED(1, 1);
        if (!type_ordinal(a[0]->ty))
            np_error(np, pos, "%s needs an ordinal", sym->name);
        if (a[0]->k == E_CONST)
            return i_int_node(p, a[0]->v.i + (b == B_SUCC ? 1 : -1), a[0]->ty, pos);
        n->ty = a[0]->ty;
        /* {$R+}: an enumeration's or subrange's past its ends, run-time error 201 */
        n->field = p->u->rangecheck && n->ty->size < 8 && n->ty->k != T_BOOL;
        return n;
    case B_INC:
    case B_DEC:
        NEED(1, 2);
        i_need_var(p, a[0], sym->name);
        if (!type_ordinal(a[0]->ty) && !(a[0]->ty->k == T_PTR && a[0]->ty->base != NULL))
            np_error(np, pos, "%s needs an ordinal variable or a typed pointer", sym->name);
        if (na == 2)
            a[1] = p_convert(p, a[1], a[1]->ty->size == 8 ? np->t_int64 : np->t_nint, "the step");
        return n;
    case B_ABS:
    case B_SQR:
        NEED(1, 1);
        t = a[0]->ty;
        if (t->k != T_INT && t->k != T_REAL)
            np_error(np, pos, "%s needs a number", sym->name);
        if (a[0]->k == E_CONST)
        {
            if (a[0]->v.k == V_INT)
                return i_int_node(p, b == B_ABS ? (a[0]->v.i < 0 ? -a[0]->v.i : a[0]->v.i) : a[0]->v.i * a[0]->v.i, NULL, pos);
            if (a[0]->v.k == V_REAL)
                return i_real_node(p, b == B_ABS ? fabs(a[0]->v.r) : a[0]->v.r * a[0]->v.r, pos);
        }
        n->ty = t->k == T_INT ? p_int_common(p, t, i_integer(p)) : t;
        return n;
    case B_SQRT:
    case B_SIN:
    case B_COS:
    case B_ARCTAN:
    case B_EXP:
    case B_LN:
    case B_FRAC:
    case B_INT:
        NEED(1, 1);
        if (a[0]->ty->k != T_INT && a[0]->ty->k != T_REAL)
            np_error(np, pos, "%s needs a number", sym->name);
        a[0] = p_convert(p, a[0], np->t_real, sym->name);
        if (a[0]->k == E_CONST && a[0]->v.k == V_REAL)
        {
            double x = a[0]->v.r, r = 0;
            switch (b)
            {
            case B_SQRT:
                r = sqrt(x);
                break;
            case B_SIN:
                r = sin(x);
                break;
            case B_COS:
                r = cos(x);
                break;
            case B_ARCTAN:
                r = atan(x);
                break;
            case B_EXP:
                r = exp(x);
                break;
            case B_LN:
                r = log(x);
                break;
            case B_FRAC:
                r = x - trunc(x);
                break;
            default:
                r = trunc(x);
                break;
            }
            return i_real_node(p, r, pos);
        }
        n->ty = np->t_real;
        return n;
    case B_TRUNC:
    case B_ROUND:
        NEED(1, 1);
        if (a[0]->ty->k != T_INT && a[0]->ty->k != T_REAL)
            np_error(np, pos, "%s needs a number", sym->name);
        a[0] = p_convert(p, a[0], np->t_real, sym->name);
        n->ty = MODE_OLD(p_mode(p)) ? np->t_int32 : np->t_int64;
        if (a[0]->k == E_CONST && a[0]->v.k == V_REAL)
        {
            double x = a[0]->v.r;
            /* Round: half to even, as Delphi */
            double r = b == B_TRUNC ? trunc(x) : nearbyint(x);
            return i_int_node(p, (int64_t)r, n->ty, pos);
        }
        return n;
    case B_ODD:
        NEED(1, 1);
        if (a[0]->ty->k != T_INT)
            np_error(np, pos, "Odd needs an integer");
        if (a[0]->k == E_CONST)
            return i_int_node(p, (a[0]->v.i & 1) != 0, np->t_bool, pos);
        n->ty = np->t_bool;
        return n;
    case B_HALT:
        NEED(0, 1);
        if (na == 1)
            a[0] = p_convert(p, a[0], np->t_int32, "the exit code");
        return n;
    case B_NPCLASSNAME:
        NEED(1, 1);
        n->ty = np->t_str;
        return n;
    case B_NPCLASSOF:
    case B_NPCLASSPARENT:
        NEED(1, 1);
        n->ty = i_classref(p, np->t_tobject);
        return n;
    case B_NPCLASSINFO:
        NEED(1, 1);
        n->ty = np->t_ptr;
        return n;
    case B_NPINHERITS:
        NEED(2, 2);
        n->ty = np->t_bool;
        return n;
    case B_SUPPORTS:
        NEED(2, 3);
        /* Supports(obj, IFoo[, out I]): does its class implement IFoo */
        if (a[0]->ty->k != T_CLASS && a[0]->ty->k != T_INTF)
            np_error(np, a[0]->pos, "Supports needs an object or an interface");
        if (i_isguid(p, a[1]->ty))
        {
            /* Supports(Obj, IID[, I]): the interface by its GUID */
            if (na == 3)
                i_need_var(p, a[2], "Supports");
            n->ty = np->t_bool;
            return n;
        }
        if (a[1]->k != E_CONST || a[1]->v.k != V_CLASS || a[1]->v.cls->k != T_INTF)
            np_error(np, a[1]->pos, "Supports needs an interface's name or a TGUID");
        if (na == 3)
        {
            i_need_var(p, a[2], "Supports");
            if (a[2]->ty->k != T_INTF)
                np_error(np, a[2]->pos, "Supports gives the interface in an interface variable");
        }
        n->ty = np->t_bool;
        return n;
    case B_FAIL:
        NEED(0, 0);
        {
            Proc *m = p->proc;
            if (m == NULL || !m->isctor || m->ofclass == NULL || m->ofclass->k != T_OBJECT)
                np_error(np, pos, "Fail only in an object's constructor");
        }
        return n;
    case B_GETMEM:
        NEED(1, 2);
        if (na == 1)
        {
            /* P := GetMem(Size) */
            a[0] = p_convert(p, a[0], np->t_nint, "the size");
            n->ty = np->t_ptr;
            return n;
        }
        i_need_var(p, a[0], "GetMem");
        if (a[0]->ty->k != T_PTR)
            np_error(np, pos, "GetMem needs a pointer variable");
        a[1] = p_convert(p, a[1], np->t_nint, "the size");
        return n;
    case B_SAR8:
    case B_SAR16:
    case B_SAR32:
    case B_SAR64:
        /* a shift to the right that keeps the sign, by 1 or so many bits */
        NEED(1, 2);
        n->ty = b == B_SAR8 ? np->t_int8 : b == B_SAR16 ? np->t_int16 : b == B_SAR32 ? np->t_int32 : np->t_int64;
        a[0] = p_convert(p, a[0], n->ty, "the number");
        if (na == 2)
            a[1] = p_convert(p, a[1], np->t_int32, "the number of bits");
        return n;
    case B_FREEMEM:
        NEED(1, 2);
        if (a[0]->ty->k != T_PTR)
            np_error(np, pos, "FreeMem needs a pointer");
        return n;
    case B_ASSIGNED:
        NEED(1, 1);
        if (a[0]->ty->k != T_PTR && a[0]->ty->k != T_PROC && a[0]->ty->k != T_DYN && a[0]->ty->k != T_CLASS && a[0]->ty->k != T_CLASSREF && a[0]->ty->k != T_INTF && a[0]->k != E_PROCREF)
            np_error(np, pos, "Assigned needs a pointer");
        n->ty = np->t_bool;
        return n;
    case B_ASSIGN:
        NEED(2, 2);
        if (!i_is_file(a[0]->ty))
            np_error(np, pos, "Assign needs a file");
        /* Free Pascal's Assign(F, PChar), and @Name of an array of Char */
        if (a[1]->ty->k == T_PTR && (a[1]->ty->base == NULL || a[1]->ty->base->k == T_CHAR || a[1]->ty->base->k == T_ARRAY))
            a[1] = i_conv_node(p, a[1], np->t_pchar);
        a[1] = p_convert(p, a[1], np->t_str, "the file name");
        return n;
    case B_RESET:
    case B_REWRITE:
        NEED(1, 2);
        if (!i_is_file(a[0]->ty))
            np_error(np, pos, "%s needs a file", sym->name);
        /* ST Pascal Plus's and Personal Pascal's Reset(F, Name): Assign, then open it */
        if (na == 2 && MODE_ST(p_mode(p)) &&
            (a[1]->ty->k == T_SSTR || a[1]->ty->k == T_STR || a[1]->ty->k == T_CHAR ||
             (a[1]->ty->k == T_ARRAY && a[1]->ty->base != NULL && a[1]->ty->base->k == T_CHAR)))
        {
            a[1] = p_convert(p, a[1], np->t_str, "the file name");
            n->namedopen = 1;
        }
        else if (na == 2)
            a[1] = p_convert(p, a[1], np->t_int32, "the record size");
        return n;
    case B_SETTEXTBUF:
        /* SetTextBuf(F, Buf[, Size]): the C library's buffers do; nothing to do */
        NEED(2, 3);
        if (a[0]->ty == NULL || a[0]->ty->k != T_TEXT)
            np_error(np, pos, "SetTextBuf needs a text file");
        return n;
    case B_FLUSH:
        /* Flush(F): a text file's buffer written out (Flush alone: Output's) */
        NEED(0, 1);
        if (na == 1 && (a[0]->ty == NULL || a[0]->ty->k != T_TEXT))
            np_error(np, pos, "Flush needs a text file");
        return n;
    case B_APPEND:
    case B_CLOSE:
    case B_ERASE:
        NEED(1, 1);
        if (!i_is_file(a[0]->ty))
            np_error(np, pos, "%s needs a file", sym->name);
        return n;
    case B_RENAME:
        NEED(2, 2);
        if (!i_is_file(a[0]->ty))
            np_error(np, pos, "Rename needs a file");
        a[1] = p_convert(p, a[1], np->t_str, "the new name");
        return n;
    case B_EOF:
    case B_EOLN:
        NEED(0, 1);
        if (na == 1 && !i_is_file(a[0]->ty))
            np_error(np, pos, "%s needs a file", sym->name);
        n->ty = np->t_bool;
        return n;
    case B_SEEK:
        NEED(2, 2);
        if (a[0]->ty->k != T_FILE)
            np_error(np, pos, "Seek needs a typed or untyped file");
        a[1] = p_convert(p, a[1], np->t_int64, "the position");
        return n;
    case B_FILEPOS:
    case B_FILESIZE:
        NEED(1, 1);
        if (a[0]->ty->k != T_FILE)
            np_error(np, pos, "%s needs a typed or untyped file", sym->name);
        n->ty = MODE_OLD(p_mode(p)) ? np->t_int32 : np->t_int64;
        return n;
    case B_BLOCKREAD:
    case B_BLOCKWRITE:
        NEED(3, 4);
        if (a[0]->ty->k != T_FILE || a[0]->ty->base != NULL)
            np_error(np, pos, "%s needs an untyped file", sym->name);
        if (b == B_BLOCKREAD)
            i_need_var(p, a[1], sym->name);
        a[2] = p_convert(p, a[2], np->t_int32, "the count");
        if (na == 4)
        {
            i_need_var(p, a[3], sym->name);
            if (a[3]->ty->k != T_INT)
                np_error(np, pos, "%s's last argument must be an integer variable", sym->name);
        }
        return n;
    case B_STR:
        np_error(np, pos, "internal: Str");
        return n;
    case B_VAL:
        /* Val(S, V, Code); Free Pascal's Val(S, V): a bad number, run-time error 106 */
        NEED(2, 3);
        a[0] = p_convert(p, a[0], np->t_str, "Val");
        i_need_var(p, a[1], "Val");
        if (na == 3)
            i_need_var(p, a[2], "Val");
        if (a[1]->ty->k != T_INT && a[1]->ty->k != T_REAL)
            np_error(np, pos, "Val reads into a number");
        if (na == 3 && a[2]->ty->k != T_INT)
            np_error(np, pos, "Val's code must be an integer variable");
        return n;
    case B_UPCASE:
        NEED(1, 1);
        if (a[0]->ty->k == T_CHAR)
        {
            if (a[0]->k == E_CONST)
                return i_int_node(p, a[0]->v.i >= 'a' && a[0]->v.i <= 'z' ? a[0]->v.i - 32 : a[0]->v.i, np->t_char, pos);
            n->ty = np->t_char;
            return n;
        }
        /* UpCase of a string: Free Pascal's */
        a[0] = p_convert(p, a[0], np->t_str, "UpCase");
        n->ty = np->t_str;
        n->op = B_UPPERCASE;
        return n;
    case B_DEFCOMPARE:
    case B_DEFEQUALS:
        /* any type, both the same (what the generics' default comparer and equality use) */
        NEED(2, 2);
        a[1] = p_convert(p, a[1], a[0]->ty, "the second value");
        n->opty = a[0]->ty;
        n->ty = b == B_DEFEQUALS ? np->t_bool : np->t_int32;
        return n;
    case B_DEFHASH:
        NEED(1, 1);
        n->opty = a[0]->ty;
        n->ty = np->t_int32;
        return n;
    case B_LOWERCASE:
    case B_UPPERCASE:
        NEED(1, 1);
        if (a[0]->ty->k == T_CHAR && b == B_LOWERCASE)
        {
            n->ty = np->t_char;
            return n;
        }
        a[0] = p_convert(p, a[0], np->t_str, sym->name);
        n->ty = np->t_str;
        return n;
    case B_RANDOM:
        NEED(0, 1);
        if (na == 1)
        {
            a[0] = p_convert(p, a[0], a[0]->ty->size == 8 ? np->t_int64 : np->t_int32, "the range");
            n->ty = a[0]->ty->size == 8 ? np->t_int64 : i_integer(p);
            if (MODE_OLD(p_mode(p)) && a[0]->ty->size >= 4)
                n->ty = np->t_int32;
        }
        else
            n->ty = np->t_real;
        return n;
    case B_PARAMSTR:
        NEED(1, 1);
        a[0] = p_convert(p, a[0], np->t_int32, "the number");
        n->ty = i_strlit_type(p);
        return n;
    case B_FILLCHAR:
        NEED(3, 3);
        i_need_var(p, a[0], "FillChar");
        a[1] = p_convert(p, a[1], np->t_nint, "the count");
        if (a[2]->ty->k != T_INT && a[2]->ty->k != T_CHAR && a[2]->ty->k != T_BOOL)
            np_error(np, pos, "FillChar's value must be a byte or a Char");
        return n;
    case B_REALLOCMEM:
        /* ReAllocMem(P, Size): P's block resized (nil: a new one; 0: freed, P nil) */
        NEED(2, 2);
        i_need_var(p, a[0], "ReAllocMem");
        if (a[0]->ty->k != T_PTR)
            np_error(np, pos, "ReAllocMem needs a pointer variable");
        a[1] = p_convert(p, a[1], np->t_nint, "the size");
        n->ty = np->t_void;
        return n;
    case B_ASSERT:
        /* Assert(Condition[, Message]): run-time error 227 when it is false */
        NEED(1, 2);
        a[0] = p_convert(p, a[0], np->t_bool, "the assertion");
        if (na == 2)
            a[1] = p_convert(p, a[1], np->t_str, "the message");
        n->ty = np->t_void;
        return n;
    case B_FILLWORD:
    case B_FILLDWORD:
        NEED(3, 3);
        i_need_var(p, a[0], sym->name);
        a[1] = p_convert(p, a[1], np->t_nint, "the count");
        if (a[2]->ty->k != T_INT && a[2]->ty->k != T_CHAR && a[2]->ty->k != T_BOOL)
            np_error(np, pos, "%s's value must be a number", sym->name);
        return n;
    case B_MOVE:
        NEED(3, 3);
        i_need_var(p, a[1], "Move");
        a[2] = p_convert(p, a[2], np->t_nint, "the count");
        return n;
    case B_INCLUDE:
    case B_EXCLUDE:
        NEED(2, 2);
        i_need_var(p, a[0], sym->name);
        if (a[0]->ty->k != T_SET)
            np_error(np, pos, "%s needs a set variable", sym->name);
        else if (a[0]->ty->base != NULL)
            a[1] = p_convert(p, a[1], a[0]->ty->base, "the element");
        return n;
    case B_SHL:
    case B_SHR:
        NEED(2, 2);
        return i_binop(p, b == B_SHL ? KW_SHL : KW_SHR, a[0], a[1], pos);
    case B_LO:
    case B_HI:
        NEED(1, 1);
        if (a[0]->ty->k != T_INT)
            np_error(np, pos, "%s needs an integer", sym->name);
        /* Free Pascal's modes: half of the integer (a QWord's low or high DWord); else a byte */
        n->ty = np->t_uint8;
        if ((p->u->fpcdialect || p_mode(p) == MODE_FPC) && a[0]->ty->size >= 4)
            n->ty = a[0]->ty->size == 8 ? np->t_uint32 : np->t_uint16;
        if (a[0]->k == E_CONST)
        {
            int bits = n->ty->size * 8;
            uint64_t v = (uint64_t)a[0]->v.i, mask = bits == 32 ? 0xFFFFFFFFu : ((uint64_t)1 << bits) - 1;
            return i_int_node(p, (int64_t)(b == B_LO ? (v & mask) : ((v >> bits) & mask)), n->ty, pos);
        }
        return n;
    case B_SWAP:
        NEED(1, 1);
        if (a[0]->ty->k != T_INT)
            np_error(np, pos, "Swap needs an integer");
        n->ty = a[0]->ty;
        return n;
    case B_STRINGOFCHAR:
        NEED(2, 2);
        a[0] = p_convert(p, a[0], np->t_char, "StringOfChar");
        a[1] = p_convert(p, a[1], np->t_int32, "the count");
        n->ty = i_strlit_type(p);
        return n;
    case B_ADDR:
        NEED(1, 1);
        n = node_new(p, E_ADDR, pos);
        n->a = a[0];
        n->ty = np->t_ptr;
        return n;
    case B_OFS:
        /* Ofs(x): x's address as a number; Ofs(p^) is p itself (Objects' VmtLink: Ofs(TypeOf(T)^)) */
        NEED(1, 1);
        if (a[0]->k == E_DEREF)
        {
            n->a = a[0]->a;
            n->field = 1;
            n->ty = np->t_ptr;
        }
        else
        {
            if (!a[0]->lvalue)
                np_error(np, pos, "Ofs needs a variable");
            n->ty = np->t_nuint;
        }
        return n;
    case B_SEG:
        /* no segments: 0 */
        NEED(1, 1);
        return i_int_node(p, 0, np->t_uint16, pos);
    case B_PTR:
    case B_PAGE:
    case B_GET:
    case B_PUT:
        np_error(np, pos, "%s is not available", sym->name);
        return n;
    default:
        np_error(np, pos, "internal: built-in %d", b);
        return n;
    }
#undef NEED
}

/*---------------------------------------------------------------------------*/
/* Nodes the parser builds itself */

Node *p_var_node(P *p, Sym *s, Pos pos)
{
    return i_var_node(p, s, pos);
}

/*---------------------------------------------------------------------------*/

Node *p_int_node(P *p, int64_t v, Type *ty, Pos pos)
{
    return i_int_node(p, v, ty, pos);
}

/*---------------------------------------------------------------------------*/

Node *p_binop(P *p, int op, Node *a, Node *b, Pos pos)
{
    return i_binop(p, op, a, b, pos);
}

/*---------------------------------------------------------------------------*/

/* e[ix] of an array, a dynamic or open array, or a string */
Node *p_index(P *p, Node *e, Node *ix)
{
    Type *t = e->ty;
    Node *n;
    if (t->k == T_STR || t->k == T_SSTR)
    {
        n = node_new(p, E_STRCHAR, ix->pos);
        n->a = e;
        n->b = p_convert(p, ix, p->np->t_int32, "the index");
        n->ty = p->np->t_char;
        n->lvalue = e->lvalue;
        return n;
    }
    n = node_new(p, E_INDEX, ix->pos);
    n->a = e;
    n->b = p_convert(p, ix, t->k == T_ARRAY ? t->index : p->np->t_nint, "the index");
    n->ty = t->base;
    n->lvalue = t->k == T_ARRAY ? e->lvalue : 1;
    return n;
}

/*---------------------------------------------------------------------------*/

/* Length(e) of a string or a dynamic or open array */
Node *p_length(P *p, Node *e, Pos pos)
{
    NPascal *np = p->np;
    Type *t = e->ty;
    Node *n = node_new(p, E_BUILTIN, pos);
    n->op = B_LENGTH;
    n->args = ar_alloc(np, sizeof(Node *));
    n->args[0] = e;
    n->nargs = 1;
    n->ty = (t->k == T_DYN || t->k == T_OPEN) ? (MODE_OLD(p_mode(p)) ? np->t_int32 : np->t_nint) : (t->k == T_SSTR ? np->t_uint8 : i_integer(p));
    if (t->k == T_STR && !MODE_OLD(p_mode(p)))
        n->ty = np->t_int32;
    return n;
}

/*---------------------------------------------------------------------------*/

Node *p_member(P *p, Node *obj, const char *name, Pos pos)
{
    Type *t = obj->ty;
    Sym *m;
    Node *n;
    if (t == NULL)
        return NULL;
    /* a helper's first (GetEnumerator from a helper) */
    m = p_helper_member(p, t, np_lower(p->np, name));
    if (m == NULL && !(type_isclasslike(t) || t->k == T_INTF || i_advrec(t)))
        return NULL;
    if (m == NULL)
        m = class_find(t, np_lower(p->np, name));
    if (m == NULL || (m->k != SK_PROC && m->k != SK_PROPERTY && m->k != SK_FIELD))
        return NULL;
    n = i_member_access(p, obj, m, pos);
    if (n->k == E_PROP)
        n = p_prop_read(p, n);
    return n;
}

/*---------------------------------------------------------------------------*/

/* A reference's value as a statement: called */
Node *p_ref_statement(P *p, Node *e)
{
    if (e != NULL && e->ty != NULL && e->ty->k == T_INTF && e->ty->isref && e->k != E_CALL)
        return i_ref_call(p, e, 0, e->pos);
    /* Driver.InitDriver; a procedure variable, called as a statement without () */
    if (e != NULL && e->ty != NULL && e->ty->k == T_PROC && e->k != E_CALL && e->k != E_PROCREF && TOK.k != TK_ASSIGN && TOK.k != TK_LPAREN)
        return p_args_call(p, NULL, e, e->pos);
    return e;
}

/*---------------------------------------------------------------------------*/

/* Free Pascal's x += y (and -= *= /=): x := x + y, with x's designator used twice,
   so one that calls something is refused rather than called twice */

static int i_has_call(const Node *e)
{
    int i;
    if (e == NULL)
        return 0;
    if (e->k == E_CALL || e->k == E_BUILTIN)
        return 1;
    if (i_has_call(e->a) || i_has_call(e->b) || i_has_call(e->c) || i_has_call(e->d))
        return 1;
    for (i = 0; i < e->nargs; i++)
    {
        if (i_has_call(e->args[i]))
            return 1;
    }
    return 0;
}

Node *p_op_assign(P *p, Node *e, int tok, Pos pos)
{
    int op = tok == TK_PLUSEQ ? TK_PLUS : tok == TK_MINUSEQ ? TK_MINUS : tok == TK_STAREQ ? TK_STAR : TK_SLASH;
    Node *rhs, *cur, *n;
    p_next(p);
    rhs = p_expr(p);
    if (i_has_call(e))
    {
        np_error(p->np, pos, "%s needs a left side that calls nothing; write x := x %c y", tok_name((Tok)tok), "+-*/"[tok - TK_PLUSEQ]);
        return node_new(p, S_EMPTY, pos);
    }
    /* as in Free Pascal, a property is no variable here */
    if (e->k == E_PROP)
    {
        np_error(p->np, pos, "%s cannot change the property '%s'; write P := P %c y", tok_name((Tok)tok), e->sym->name, "+-*/"[tok - TK_PLUSEQ]);
        return node_new(p, S_EMPTY, pos);
    }
    p_check_lvalue(p, e, "the assignment");
    cur = i_binop(p, op, e, rhs, pos);
    n = node_new(p, S_ASSIGN, pos);
    n->a = e;
    n->b = p_convert(p, cur, e->ty, "the assignment");
    return n;
}
