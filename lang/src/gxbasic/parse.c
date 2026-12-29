/*
 * AES-X
 * gxBasic: the syntax tree of a module
 */

#include "gxbasic.inl"
#include <string.h>

typedef struct _parser_t Parser;
struct _parser_t
{
    NBasic *nb;
    Module *mod;
    Tok *toks;
    int pos;
    int errline; /* one error a line */
    int inline_if; /* in a one-line If: Else ends a statement */
};

/* What ends a block */
enum
{
    i_STOP_ENDPROC = 1,
    i_STOP_ENDIF = 2,
    i_STOP_ELSE = 4,
    i_STOP_NEXT = 8,
    i_STOP_LOOP = 16,
    i_STOP_WEND = 32,
    i_STOP_CASE = 64,
    i_STOP_EOF = 128,
    i_STOP_ENDWITH = 256
};

/* A Next made from the comma in "Next i, j" */
#define i_CHAINED_NEXT 'N'

static Expr *i_expr(Parser *ps);
static Expr *i_concat(Parser *ps);
static void i_statement(Parser *ps, Vec *body);
static int i_block(Parser *ps, Vec *body, int stops);

/*---------------------------------------------------------------------------*/

static Tok *i_peek(Parser *ps)
{
    return &ps->toks[ps->pos];
}

/*---------------------------------------------------------------------------*/

static Tok *i_peek2(Parser *ps)
{
    return ps->toks[ps->pos].kind == TK_EOF ? &ps->toks[ps->pos] : &ps->toks[ps->pos + 1];
}

/*---------------------------------------------------------------------------*/

static Tok *i_next(Parser *ps)
{
    Tok *t = &ps->toks[ps->pos];
    if (t->kind != TK_EOF)
        ps->pos++;
    return t;
}

/*---------------------------------------------------------------------------*/

static int i_is(Parser *ps, int kind)
{
    return ps->toks[ps->pos].kind == kind;
}

/*---------------------------------------------------------------------------*/

static int i_accept(Parser *ps, int kind)
{
    if (i_is(ps, kind))
    {
        i_next(ps);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static void i_err(Parser *ps, const Tok *t, const char *fmt, const char *arg)
{
    if (t->line == ps->errline)
        return;
    ps->errline = t->line;
    gx_error(ps->nb, ps->mod, t->line, t->col, fmt, arg);
}

/*---------------------------------------------------------------------------*/

static int i_expect(Parser *ps, int kind)
{
    if (i_accept(ps, kind))
        return 1;
    i_err(ps, i_peek(ps), "expected %s", gx_kwname(kind));
    return 0;
}

/*---------------------------------------------------------------------------*/

/* A contextual word (Explicit, Base, Preserve...) */
static int i_word(Parser *ps, const char *word)
{
    Tok *t = i_peek(ps);
    return t->kind == TK_ID && t->suffix == 0 && gx_eq(t->text, word);
}

/*---------------------------------------------------------------------------*/

static int i_at_end(Parser *ps)
{
    Tok *t = i_peek(ps);
    return t->kind == TK_EOL || t->kind == TK_COLON || t->kind == TK_EOF || (t->kind == KW_ELSE && ps->inline_if > 0) ||
           (t->kind == KW_NEXT && t->suffix == i_CHAINED_NEXT);
}

/*---------------------------------------------------------------------------*/

static void i_skip_line(Parser *ps)
{
    while (!i_is(ps, TK_EOL) && !i_is(ps, TK_EOF))
        i_next(ps);
}

/*---------------------------------------------------------------------------*/

static void i_end_statement(Parser *ps)
{
    if (!i_at_end(ps))
    {
        i_err(ps, i_peek(ps), "expected the end of the statement", NULL);
        i_skip_line(ps);
    }
}

/*---------------------------------------------------------------------------*/

static Expr *i_node(Parser *ps, int kind, const Tok *t)
{
    Expr *e = ar_alloc(ps->nb, sizeof(Expr));
    e->kind = kind;
    e->line = t->line;
    e->col = t->col;
    return e;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_stmt(Parser *ps, int kind, const Tok *t)
{
    Stmt *s = ar_alloc(ps->nb, sizeof(Stmt));
    s->kind = kind;
    s->line = t->line;
    s->col = t->col;
    return s;
}

/*---------------------------------------------------------------------------*/

static uint8_t i_suffix_type(char suffix)
{
    switch (suffix)
    {
    case '%':
        return TY_INTEGER;
    case '&':
        return TY_LONG;
    case '^':
        return TY_LONGLONG;
    case '!':
        return TY_SINGLE;
    case '#':
        return TY_DOUBLE;
    case '@':
        return TY_CURRENCY;
    case '$':
        return TY_STRING;
    default:
        return TY_VARIANT;
    }
}

/*---------------------------------------------------------------------------*/

/* The type a name has without As: its suffix's, else DefInt's ... by its first letter */
static uint8_t i_name_type(Parser *ps, const Tok *t)
{
    if (t->suffix == 0 && t->text != NULL)
    {
        char c = t->text[0];
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        if (c >= 'A' && c <= 'Z' && ps->mod->deftype[c - 'A'] != 0)
            return ps->mod->deftype[c - 'A'];
    }
    return i_suffix_type(t->suffix);
}

/*---------------------------------------------------------------------------*/

/* Library.Type (VB.Form, Scripting.Dictionary): the type's own name; t: the first, taken */
static Tok *i_libname(Parser *ps, Tok *t)
{
    if (t->kind == TK_ID && gx_eq(t->text, "ADODB") && i_is(ps, TK_DOT))
        i_err(ps, t, "ADO is not part of gxBasic: its databases are DAO's (Database, Recordset, OpenDatabase)", NULL);
    while (t->kind == TK_ID && i_is(ps, TK_DOT) && (i_peek2(ps)->kind == TK_ID || i_peek2(ps)->kind >= KW_AND))
    {
        i_next(ps);
        t = i_next(ps);
        if (t->kind != TK_ID)
        {
            t->text = gx_kwname(t->kind);
            t->kind = TK_ID;
        }
    }
    return t;
}

/*---------------------------------------------------------------------------*/

/* After As */
static int i_type(Parser *ps, Ty *ty)
{
    Tok *t = i_next(ps);
    ty->arr = 0;
    switch (t->kind)
    {
    case KW_BYTE:
        ty->k = TY_BYTE;
        break;
    case KW_INTEGER:
        ty->k = TY_INTEGER;
        break;
    case KW_LONG:
        ty->k = TY_LONG;
        break;
    case KW_LONGLONG:
        ty->k = TY_LONGLONG;
        break;
    case KW_SINGLE:
        ty->k = TY_SINGLE;
        break;
    case KW_DOUBLE:
        ty->k = TY_DOUBLE;
        break;
    case KW_CURRENCY:
        ty->k = TY_CURRENCY;
        break;
    case KW_DATE:
        ty->k = TY_DATE;
        break;
    case KW_STRING:
        ty->k = TY_STRING;
        if (i_accept(ps, TK_STAR))
        {
            /* String * n: n characters, n a number or a constant */
            Tok *n = i_next(ps);
            if (n->kind == TK_INT && n->i > 0 && n->i <= 65526)
                ty->fixlen = (int32_t)n->i;
            else if (n->kind == TK_ID && n->suffix == 0)
                ty->fixname = n->text;
            else
                i_err(ps, n, "String * takes a length from 1 to 65526", NULL);
        }
        break;
    case KW_BOOLEAN:
        ty->k = TY_BOOLEAN;
        break;
    case KW_VARIANT:
        ty->k = TY_VARIANT;
        break;
    case KW_OBJECT:
        ty->k = TY_OBJECT;
        break;
    case TK_ID:
        if (t->suffix != 0)
            i_err(ps, t, "expected a type", NULL);
        if (gx_eq(t->text, "LongPtr"))
        {
            /* VBA's: a LongLong here, a pointer's size for a DLL */
            ty->k = TY_LONGLONG;
            ty->ptr = 1;
            break;
        }
        if (gx_eq(t->text, "Any"))
        {
            /* A Declare's: the procedure checks */
            ty->k = TY_LONGLONG;
            ty->any = 1;
            break;
        }
        t = i_libname(ps, t);
        ty->k = TY_UDT;
        ty->tname = t->text;
        break;
    case KW_NEW:
    {
        /* As New C: made when first used */
        Tok *n = i_libname(ps, i_next(ps));
        if (n->kind != TK_ID)
        {
            i_err(ps, n, "expected a class after New", NULL);
            ty->k = TY_VARIANT;
            return 0;
        }
        ty->k = TY_UDT;
        ty->tname = n->text;
        return 2;
    }
    default:
        i_err(ps, t, "expected a type", NULL);
        ty->k = TY_VARIANT;
        return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static void i_args(Parser *ps, Vec *args, int close)
{
    if (close != 0 && i_is(ps, close))
        return;
    for (;;)
    {
        if (i_is(ps, TK_COMMA) || (close != 0 && i_is(ps, close)) || (close == 0 && i_at_end(ps)))
        {
            vec_push(ps->nb, args, i_node(ps, EX_MISSING, i_peek(ps)));
        }
        else if (i_peek(ps)->kind == TK_ID && i_peek2(ps)->kind == TK_COLONEQ)
        {
            /* name:=value */
            Tok *n = i_next(ps);
            Expr *e = i_node(ps, EX_NAMED, n);
            i_next(ps);
            e->s = n->text;
            e->a = i_expr(ps);
            vec_push(ps->nb, args, e);
        }
        else if (i_is(ps, KW_BYVAL))
        {
            /* ByVal a: to a Declare, the value where it takes an address */
            Expr *e = i_node(ps, EX_BYVAL, i_next(ps));
            e->a = i_expr(ps);
            vec_push(ps->nb, args, e);
        }
        else
        {
            /* EOF(#1), Input$(5, #1) */
            i_accept(ps, TK_HASH);
            vec_push(ps->nb, args, i_expr(ps));
        }
        if (!i_accept(ps, TK_COMMA))
            break;
    }
}

/*---------------------------------------------------------------------------*/

static int i_bangname(const Tok *t)
{
    return (t->kind == TK_ID || t->kind >= KW_AND) && !t->space;
}

/* !name after e: e("name") */
static Expr *i_bang(Parser *ps, Expr *e)
{
    Tok *t = i_next(ps), *m = i_next(ps);
    Expr *call = i_node(ps, EX_CALL, t), *s = i_node(ps, EX_STR, m);
    s->s = m->text != NULL ? m->text : gx_kwname(m->kind);
    s->slen = (int)strlen(s->s);
    call->a = e;
    vec_push(ps->nb, &call->args, s);
    return call;
}

/*---------------------------------------------------------------------------*/

/* A name, its arguments and members: a(1).b(2) */
static Expr *i_postfix(Parser *ps, Expr *e)
{
    for (;;)
    {
        Tok *t = i_peek(ps);
        if (t->kind == TK_LPAREN)
        {
            Expr *call = i_node(ps, EX_CALL, t);
            i_next(ps);
            call->a = e;
            i_args(ps, &call->args, TK_RPAREN);
            i_expect(ps, TK_RPAREN);
            e = call;
        }
        else if (t->kind == TK_DOT && !t->space)
        {
            Tok *m;
            Expr *mem = i_node(ps, EX_MEMBER, t);
            i_next(ps);
            /* "x." with the end of the line after it (being typed) leaves the end to the statement */
            m = i_peek(ps);
            if (m->kind != TK_ID && m->kind < KW_AND)
            {
                i_err(ps, m, "expected a name after '.'", NULL);
                return e;
            }
            i_next(ps);
            mem->a = e;
            mem->s = m->text != NULL ? m->text : gx_kwname(m->kind);
            mem->suffix = m->suffix;
            e = mem;
        }
        else if (t->kind == TK_BANG && !t->space && i_bangname(i_peek2(ps)))
        {
            /* d!name: d("name") */
            e = i_bang(ps, e);
        }
        else
        {
            return e;
        }
    }
}

/*---------------------------------------------------------------------------*/

static Expr *i_primary(Parser *ps)
{
    Tok *t = i_peek(ps);
    Expr *e;
    switch (t->kind)
    {
    case TK_INT:
    case TK_FLOAT:
        e = i_node(ps, t->kind == TK_INT ? EX_INT : EX_FLOAT, t);
        e->ty = t->ty;
        e->i = t->i;
        e->d = t->d;
        i_next(ps);
        return e;
    case TK_STR:
        e = i_node(ps, EX_STR, t);
        e->s = t->text;
        e->slen = t->len;
        i_next(ps);
        return e;
    case KW_TRUE:
    case KW_FALSE:
        e = i_node(ps, EX_BOOL, t);
        e->i = t->kind == KW_TRUE ? -1 : 0;
        i_next(ps);
        return e;
    case TK_LPAREN:
        e = i_node(ps, EX_PAREN, t);
        i_next(ps);
        e->a = i_expr(ps);
        i_expect(ps, TK_RPAREN);
        return i_postfix(ps, e);
    case TK_ID:
        if (t->suffix == 0 && gx_eq(t->text, "AddressOf") && i_peek2(ps)->kind == TK_ID)
        {
            /* AddressOf Proc: a function a DLL can call */
            Tok *n;
            e = i_node(ps, EX_ADDROF, t);
            i_next(ps);
            n = i_next(ps);
            /* Module.Proc */
            if (i_is(ps, TK_DOT) && i_peek2(ps)->kind == TK_ID)
            {
                i_next(ps);
                n = i_next(ps);
            }
            e->s = n->text;
            return e;
        }
        if (t->suffix == 0 && gx_eq(t->text, "TypeOf"))
        {
            Tok *n;
            /* TypeOf x Is C */
            e = i_node(ps, EX_TYPEOF, t);
            i_next(ps);
            e->a = i_concat(ps);
            i_expect(ps, KW_IS);
            n = i_libname(ps, i_next(ps));
            if (n->kind != TK_ID && n->kind != KW_OBJECT)
                i_err(ps, n, "expected a class after TypeOf ... Is", NULL);
            e->s = n->text != NULL ? n->text : "Object";
            return e;
        }
        e = i_node(ps, EX_NAME, t);
        e->s = t->text;
        e->suffix = t->suffix;
        i_next(ps);
        return i_postfix(ps, e);
    case KW_STRING:
    case KW_DATE:
        /* String(n, c), Date */
        e = i_node(ps, EX_NAME, t);
        e->s = t->kind == KW_STRING ? "String" : "Date";
        i_next(ps);
        return i_postfix(ps, e);
    case KW_NOTHING:
        i_next(ps);
        return i_node(ps, EX_NOTHING, t);
    case KW_ME:
        e = i_node(ps, EX_NAME, t);
        e->s = "Me";
        i_next(ps);
        return i_postfix(ps, e);
    case KW_NEW:
    {
        Tok *n;
        i_next(ps);
        n = i_libname(ps, i_next(ps));
        e = i_node(ps, EX_NEW, t);
        if (n->kind != TK_ID)
            i_err(ps, n, "expected a class after New", NULL);
        e->s = n->text != NULL ? n->text : "?";
        return e;
    }
    case TK_DOT:
    {
        /* .x: a member of what With names */
        Tok *m;
        Expr *mem = i_node(ps, EX_MEMBER, t);
        i_next(ps);
        m = i_peek(ps);
        if (m->kind != TK_ID && m->kind < KW_AND)
        {
            i_err(ps, m, "expected a name after '.'", NULL);
            return i_node(ps, EX_INT, t);
        }
        i_next(ps);
        mem->a = i_node(ps, EX_WITHREF, t);
        mem->s = m->text != NULL ? m->text : gx_kwname(m->kind);
        mem->suffix = m->suffix;
        return i_postfix(ps, mem);
    }
    case TK_BANG:
        /* !name: what With names, its Item("name") */
        if (!i_bangname(i_peek2(ps)))
        {
            i_next(ps);
            i_err(ps, i_peek(ps), "expected a name after '!'", NULL);
            return i_node(ps, EX_INT, t);
        }
        return i_postfix(ps, i_bang(ps, i_node(ps, EX_WITHREF, t)));
    case TK_DATE:
        e = i_node(ps, EX_FLOAT, t);
        e->ty = TY_DATE;
        e->d = t->d;
        i_next(ps);
        return e;
    default:
        i_err(ps, t, "expected an expression, not %s", gx_kwname(t->kind));
        return i_node(ps, EX_INT, t);
    }
}

/*---------------------------------------------------------------------------*/

static Expr *i_binary(Parser *ps, const Tok *t, int op, Expr *a, Expr *b)
{
    Expr *e = i_node(ps, EX_BINARY, t);
    e->op = op;
    e->a = a;
    e->b = b;
    return e;
}

/*---------------------------------------------------------------------------*/

static Expr *i_unary(Parser *ps, const Tok *t, int op, Expr *a)
{
    Expr *e = i_node(ps, EX_UNARY, t);
    e->op = op;
    e->a = a;
    return e;
}

/*---------------------------------------------------------------------------*/

/* What may follow ^: a number with its sign */
static Expr *i_pow_operand(Parser *ps)
{
    Tok *t = i_peek(ps);
    if (t->kind == TK_MINUS || t->kind == TK_PLUS)
    {
        i_next(ps);
        return t->kind == TK_MINUS ? i_unary(ps, t, TK_MINUS, i_pow_operand(ps)) : i_pow_operand(ps);
    }
    return i_primary(ps);
}

/*---------------------------------------------------------------------------*/

static Expr *i_pow(Parser *ps)
{
    Expr *e = i_primary(ps);
    while (i_is(ps, TK_CARET))
    {
        Tok *t = i_next(ps);
        e = i_binary(ps, t, TK_CARET, e, i_pow_operand(ps));
    }
    return e;
}

/*---------------------------------------------------------------------------*/

static Expr *i_neg(Parser *ps)
{
    Tok *t = i_peek(ps);
    if (t->kind == TK_MINUS)
    {
        i_next(ps);
        return i_unary(ps, t, TK_MINUS, i_neg(ps));
    }
    if (t->kind == TK_PLUS)
    {
        i_next(ps);
        return i_neg(ps);
    }
    return i_pow(ps);
}

/*---------------------------------------------------------------------------*/

static Expr *i_mul(Parser *ps)
{
    Expr *e = i_neg(ps);
    while (i_is(ps, TK_STAR) || i_is(ps, TK_SLASH))
    {
        Tok *t = i_next(ps);
        e = i_binary(ps, t, t->kind, e, i_neg(ps));
    }
    return e;
}

/*---------------------------------------------------------------------------*/

static Expr *i_idiv(Parser *ps)
{
    Expr *e = i_mul(ps);
    while (i_is(ps, TK_BSLASH))
    {
        Tok *t = i_next(ps);
        e = i_binary(ps, t, TK_BSLASH, e, i_mul(ps));
    }
    return e;
}

/*---------------------------------------------------------------------------*/

static Expr *i_mod(Parser *ps)
{
    Expr *e = i_idiv(ps);
    while (i_is(ps, KW_MOD))
    {
        Tok *t = i_next(ps);
        e = i_binary(ps, t, KW_MOD, e, i_idiv(ps));
    }
    return e;
}

/*---------------------------------------------------------------------------*/

static Expr *i_add(Parser *ps)
{
    Expr *e = i_mod(ps);
    while (i_is(ps, TK_PLUS) || i_is(ps, TK_MINUS))
    {
        Tok *t = i_next(ps);
        e = i_binary(ps, t, t->kind, e, i_mod(ps));
    }
    return e;
}

/*---------------------------------------------------------------------------*/

static Expr *i_concat(Parser *ps)
{
    Expr *e = i_add(ps);
    while (i_is(ps, TK_AMP))
    {
        Tok *t = i_next(ps);
        e = i_binary(ps, t, TK_AMP, e, i_add(ps));
    }
    return e;
}

/*---------------------------------------------------------------------------*/

static Expr *i_cmp(Parser *ps)
{
    Expr *e = i_concat(ps);
    for (;;)
    {
        Tok *t = i_peek(ps);
        if (t->kind == TK_EQ || t->kind == TK_NE || t->kind == TK_LT || t->kind == TK_GT || t->kind == TK_LE || t->kind == TK_GE)
        {
            i_next(ps);
            e = i_binary(ps, t, t->kind, e, i_concat(ps));
        }
        else if (t->kind == KW_IS)
        {
            i_next(ps);
            e = i_binary(ps, t, KW_IS, e, i_concat(ps));
        }
        else if (t->kind == KW_LIKE)
        {
            i_next(ps);
            e = i_binary(ps, t, KW_LIKE, e, i_concat(ps));
        }
        else
        {
            return e;
        }
    }
}

/*---------------------------------------------------------------------------*/

static Expr *i_not(Parser *ps)
{
    Tok *t = i_peek(ps);
    if (t->kind == KW_NOT)
    {
        i_next(ps);
        return i_unary(ps, t, KW_NOT, i_not(ps));
    }
    return i_cmp(ps);
}

/*---------------------------------------------------------------------------*/

static Expr *i_logic(Parser *ps, int level)
{
    static const int ops[] = {KW_IMP, KW_EQV, KW_XOR, KW_OR, KW_AND};
    Expr *e = level == 4 ? i_not(ps) : i_logic(ps, level + 1);
    while (i_is(ps, ops[level]))
    {
        Tok *t = i_next(ps);
        e = i_binary(ps, t, ops[level], e, level == 4 ? i_not(ps) : i_logic(ps, level + 1));
    }
    return e;
}

/*---------------------------------------------------------------------------*/

static Expr *i_expr(Parser *ps)
{
    return i_logic(ps, 0);
}

/*---------------------------------------------------------------------------*/

/* name[suffix][(bounds)] [As type] */
static Decl *i_declarator(Parser *ps, int allow_bounds)
{
    Tok *t = i_peek(ps);
    Decl *d;
    if (t->kind != TK_ID)
    {
        i_err(ps, t, "expected a name, not %s", gx_kwname(t->kind));
        return NULL;
    }
    i_next(ps);
    d = ar_alloc(ps->nb, sizeof(Decl));
    d->name = t->text;
    d->suffix = t->suffix;
    d->line = t->line;
    d->col = t->col;
    d->ndims = -1;
    d->ty.k = i_name_type(ps, t);
    if (allow_bounds && i_accept(ps, TK_LPAREN))
    {
        d->ndims = 0;
        if (!i_is(ps, TK_RPAREN))
        {
            Bound b[60];
            int n = 0;
            do
            {
                Expr *e = i_expr(ps);
                if (n == 60)
                {
                    i_err(ps, t, "too many dimensions", NULL);
                    break;
                }
                b[n].lo = NULL;
                b[n].hi = e;
                if (i_accept(ps, KW_TO))
                {
                    b[n].lo = e;
                    b[n].hi = i_expr(ps);
                }
                n++;
            } while (i_accept(ps, TK_COMMA));
            d->ndims = n;
            d->bounds = ar_alloc(ps->nb, sizeof(Bound) * (size_t)n);
            memcpy(d->bounds, b, sizeof(Bound) * (size_t)n);
        }
        i_expect(ps, TK_RPAREN);
    }

    if (i_accept(ps, KW_AS))
    {
        if (t->suffix != 0)
            i_err(ps, t, "a type character and As together", NULL);
        d->has_as = 1;
        if (i_type(ps, &d->ty) == 2)
            d->isnew = 1;
    }
    d->ty.arr = (uint8_t)(d->ndims >= 0);
    return d;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_dim(Parser *ps, const Tok *t, int storage)
{
    Stmt *s = i_stmt(ps, ST_DIM, t);
    s->flag = storage;
    do
    {
        Decl *d;
        int we = 0;
        if (i_word(ps, "WithEvents"))
        {
            i_next(ps);
            we = 1;
        }
        d = i_declarator(ps, 1);
        if (d == NULL)
            break;
        d->withevents = we;
        vec_push(ps->nb, &s->decls, d);
    } while (i_accept(ps, TK_COMMA));
    return s;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_const(Parser *ps, const Tok *t, int storage)
{
    Stmt *s = i_stmt(ps, ST_CONST, t);
    s->flag = storage;
    do
    {
        Decl *d = i_declarator(ps, 0);
        if (d == NULL)
            break;
        if (i_expect(ps, TK_EQ))
            d->init = i_expr(ps);
        vec_push(ps->nb, &s->decls, d);
    } while (i_accept(ps, TK_COMMA));
    return s;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_redim(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_REDIM, t);
    if (i_word(ps, "Preserve") || i_is(ps, KW_PRESERVE))
    {
        i_next(ps);
        s->flag = 1;
    }
    do
    {
        Decl *d;
        Expr *target = NULL;
        /* x.a(...) or .a(...) in a With: the member up to its last name */
        if (i_is(ps, TK_DOT) || (i_is(ps, TK_ID) && i_peek2(ps)->kind == TK_DOT))
        {
            Tok *n = i_peek(ps);
            if (n->kind == TK_DOT)
                target = i_node(ps, EX_WITHREF, n);
            else
            {
                target = i_node(ps, EX_NAME, n);
                target->s = n->text;
                target->suffix = n->suffix;
                i_next(ps);
            }
            while (i_is(ps, TK_DOT) && (i_peek2(ps)->kind == TK_ID || i_peek2(ps)->kind >= KW_AND) && ps->toks[ps->pos + 2].kind == TK_DOT)
            {
                Tok *d0 = i_next(ps), *m = i_next(ps);
                Expr *mem = i_node(ps, EX_MEMBER, d0);
                mem->a = target;
                mem->s = m->text != NULL ? m->text : gx_kwname(m->kind);
                target = mem;
            }
            if (!i_expect(ps, TK_DOT))
                break;
            if (i_peek(ps)->kind >= KW_AND)
            {
                i_peek(ps)->text = gx_kwname(i_peek(ps)->kind);
                i_peek(ps)->kind = TK_ID;
            }
        }
        d = i_declarator(ps, 1);
        if (d == NULL)
            break;
        if (target != NULL)
        {
            Expr *mem = i_node(ps, EX_MEMBER, t);
            mem->line = d->line;
            mem->col = d->col;
            mem->a = target;
            mem->s = d->name;
            d->target = mem;
        }
        if (d->ndims <= 0)
            i_err(ps, t, "ReDim needs the bounds", NULL);
        vec_push(ps->nb, &s->decls, d);
    } while (i_accept(ps, TK_COMMA));
    return s;
}

/*---------------------------------------------------------------------------*/

static const char *i_label_text(Parser *ps, const Tok *t)
{
    if (t->kind == TK_INT)
        return ar_printf(ps->nb, "%lld", (long long)t->i);
    return t->text;
}

/*---------------------------------------------------------------------------*/

/* After Then on the same line: statements up to Else or the end of the line */
static void i_inline(Parser *ps, Vec *body)
{
    for (;;)
    {
        Tok *t = i_peek(ps);
        if (t->kind == TK_INT)
        {
            Stmt *s = i_stmt(ps, ST_GOTO, t);
            s->label = i_label_text(ps, t);
            i_next(ps);
            vec_push(ps->nb, body, s);
        }
        else if (t->kind != TK_EOL && t->kind != KW_ELSE && t->kind != TK_EOF)
        {
            i_statement(ps, body);
        }
        if (!i_accept(ps, TK_COLON))
            break;
    }
}

/*---------------------------------------------------------------------------*/

static int i_end_is(Parser *ps, int kind)
{
    return i_is(ps, KW_END) && i_peek2(ps)->kind == kind;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_if(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_IF, t);
    s->a = i_expr(ps);
    i_expect(ps, KW_THEN);
    if (!i_is(ps, TK_EOL) && !i_is(ps, TK_EOF))
    {
        /* One line */
        ps->inline_if++;
        i_inline(ps, &s->body);
        if (i_accept(ps, KW_ELSE))
            i_inline(ps, &s->els);
        ps->inline_if--;
        s->endline = s->line;
        return s;
    }

    {
        Stmt *cur = s;
        for (;;)
        {
            int stop = i_block(ps, &cur->body, i_STOP_ELSE | i_STOP_ENDIF);
            Tok *e = i_peek(ps);
            if (stop == i_STOP_ELSE && e->kind == KW_ELSEIF)
            {
                Stmt *ei = i_stmt(ps, ST_IF, e);
                i_next(ps);
                ei->elseif = 1;
                ei->a = i_expr(ps);
                i_expect(ps, KW_THEN);
                vec_push(ps->nb, &cur->els, ei);
                cur = ei;
                continue;
            }
            if (stop == i_STOP_ELSE)
            {
                i_next(ps);
                stop = i_block(ps, &cur->els, i_STOP_ENDIF);
            }
            if (stop == i_STOP_ENDIF)
            {
                s->endline = i_peek(ps)->line;
                i_next(ps);
                i_next(ps);
            }
            else
            {
                i_err(ps, t, "If without End If", NULL);
            }
            break;
        }
    }
    return s;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_select(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_SELECT, t);
    if (!i_word(ps, "Case") && !i_is(ps, KW_CASE))
        i_err(ps, i_peek(ps), "expected Case", NULL);
    i_next(ps);
    s->a = i_expr(ps);
    i_end_statement(ps);
    while (i_is(ps, TK_EOL) || i_is(ps, TK_COLON))
        i_next(ps);

    for (;;)
    {
        Tok *c = i_peek(ps);
        Case *cs;
        int stop;
        if (i_end_is(ps, KW_SELECT))
        {
            s->endline = c->line;
            i_next(ps);
            i_next(ps);
            break;
        }
        if (c->kind != KW_CASE)
        {
            i_err(ps, c, "expected Case or End Select", NULL);
            break;
        }
        i_next(ps);
        cs = ar_alloc(ps->nb, sizeof(Case));
        cs->line = c->line;
        if (i_accept(ps, KW_ELSE))
        {
            cs->is_else = 1;
        }
        else
        {
            do
            {
                CaseItem *it = ar_alloc(ps->nb, sizeof(CaseItem));
                if (i_accept(ps, KW_IS))
                {
                    Tok *op = i_next(ps);
                    if (op->kind < TK_EQ || op->kind > TK_GE)
                        i_err(ps, op, "expected a comparison after Is", NULL);
                    it->kind = 2;
                    it->op = op->kind;
                    it->a = i_expr(ps);
                }
                else
                {
                    it->a = i_expr(ps);
                    if (i_accept(ps, KW_TO))
                    {
                        it->kind = 1;
                        it->b = i_expr(ps);
                    }
                }
                vec_push(ps->nb, &cs->items, it);
            } while (i_accept(ps, TK_COMMA));
        }
        vec_push(ps->nb, &s->cases, cs);
        stop = i_block(ps, &cs->body, i_STOP_CASE);
        if (stop != i_STOP_CASE)
        {
            i_err(ps, t, "Select Case without End Select", NULL);
            break;
        }
    }
    return s;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_for(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_FOR, t);
    Tok *v = i_peek(ps);
    if (v->kind == KW_EACH)
    {
        /* For Each x In a */
        i_next(ps);
        v = i_peek(ps);
        s->kind = ST_FOREACH;
        if (v->kind != TK_ID)
        {
            i_err(ps, v, "expected the element's name", NULL);
            i_skip_line(ps);
            return s;
        }
        s->a = i_node(ps, EX_NAME, v);
        s->a->s = v->text;
        s->a->suffix = v->suffix;
        i_next(ps);
        i_expect(ps, KW_IN);
        s->b = i_expr(ps);
        if (i_block(ps, &s->body, i_STOP_NEXT) != i_STOP_NEXT)
        {
            i_err(ps, t, "For without Next", NULL);
            return s;
        }
        s->endline = i_peek(ps)->line;
        i_next(ps);
        if (i_is(ps, TK_ID))
        {
            Tok *n = i_next(ps);
            if (!gx_eq(n->text, v->text))
                i_err(ps, n, "Next %s does not match its For", n->text);
        }
        return s;
    }
    if (v->kind != TK_ID)
    {
        i_err(ps, v, "expected the counter's name", NULL);
        i_skip_line(ps);
        return s;
    }
    s->a = i_node(ps, EX_NAME, v);
    s->a->s = v->text;
    s->a->suffix = v->suffix;
    i_next(ps);
    i_expect(ps, TK_EQ);
    s->b = i_expr(ps);
    i_expect(ps, KW_TO);
    s->c = i_expr(ps);
    if (i_accept(ps, KW_STEP))
        s->d = i_expr(ps);

    if (i_block(ps, &s->body, i_STOP_NEXT) != i_STOP_NEXT)
    {
        i_err(ps, t, "For without Next", NULL);
        return s;
    }
    s->endline = i_peek(ps)->line;
    i_next(ps);
    if (i_is(ps, TK_ID))
    {
        Tok *n = i_next(ps);
        if (!gx_eq(n->text, v->text))
            i_err(ps, n, "Next %s does not match its For", n->text);
        if (i_is(ps, TK_COMMA))
        {
            /* Next i, j: the comma closes the For outside */
            Tok *c = i_peek(ps);
            c->kind = KW_NEXT;
            c->suffix = i_CHAINED_NEXT;
        }
    }
    return s;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_do(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_DO, t);
    if (i_accept(ps, KW_WHILE))
        s->flag = DO_WHILE, s->a = i_expr(ps);
    else if (i_accept(ps, KW_UNTIL))
        s->flag = DO_UNTIL, s->a = i_expr(ps);
    if (i_block(ps, &s->body, i_STOP_LOOP) != i_STOP_LOOP)
    {
        i_err(ps, t, "Do without Loop", NULL);
        return s;
    }
    s->endline = i_peek(ps)->line;
    i_next(ps);
    if (i_is(ps, KW_WHILE) || i_is(ps, KW_UNTIL))
    {
        Tok *w = i_next(ps);
        if (s->flag != DO_NONE)
            i_err(ps, w, "a condition at both ends of a Do loop", NULL);
        s->flag = w->kind == KW_WHILE ? DO_LOOP_WHILE : DO_LOOP_UNTIL;
        s->a = i_expr(ps);
    }
    return s;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_while(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_DO, t);
    s->flag = DO_WHILE;
    s->a = i_expr(ps);
    if (i_block(ps, &s->body, i_STOP_WEND) != i_STOP_WEND)
    {
        i_err(ps, t, "While without Wend", NULL);
        return s;
    }
    s->endline = i_peek(ps)->line;
    i_next(ps);
    return s;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_print(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_PRINT, t);
    while (!i_at_end(ps))
    {
        PItem *it = ar_alloc(ps->nb, sizeof(PItem));
        Tok *p = i_peek(ps);
        if (p->kind == TK_SEMI || p->kind == TK_COMMA)
        {
            it->kind = 3;
        }
        else if (p->kind == TK_ID && p->suffix == 0 && (gx_eq(p->text, "Spc") || gx_eq(p->text, "Tab")) && i_peek2(ps)->kind == TK_LPAREN)
        {
            it->kind = gx_eq(p->text, "Spc") ? 1 : 2;
            i_next(ps);
            i_next(ps);
            it->e = i_expr(ps);
            i_expect(ps, TK_RPAREN);
        }
        else
        {
            it->e = i_expr(ps);
        }
        if (i_is(ps, TK_SEMI) || i_is(ps, TK_COMMA))
            it->sep = i_next(ps)->kind;
        vec_push(ps->nb, &s->items, it);
        if (it->sep == 0 && !i_at_end(ps))
        {
            /* Debug.Print a b is a; b */
            continue;
        }
    }
    return s;
}

/*---------------------------------------------------------------------------*/

static Expr *i_int_node(Parser *ps, const Tok *t, int64_t value)
{
    Expr *e = i_node(ps, EX_INT, t);
    e->ty = TY_INTEGER;
    e->i = value;
    return e;
}

/*---------------------------------------------------------------------------*/

/* A graphics method's point: [Step] (x, y), as three arguments (Step 0 or 1, x, y) */
static void i_gpoint(Parser *ps, Vec *args)
{
    Tok *t = i_peek(ps);
    vec_push(ps->nb, args, i_int_node(ps, t, i_accept(ps, KW_STEP) ? 1 : 0));
    i_expect(ps, TK_LPAREN);
    vec_push(ps->nb, args, i_expr(ps));
    i_expect(ps, TK_COMMA);
    vec_push(ps->nb, args, i_expr(ps));
    i_expect(ps, TK_RPAREN);
}

/*---------------------------------------------------------------------------*/

/* An argument after a comma, or missing: Circle (x, y), r, , 0, 3.14 */
static void i_gopt(Parser *ps, Vec *args, int *more)
{
    if (*more && i_accept(ps, TK_COMMA))
    {
        if (i_is(ps, TK_COMMA) || i_at_end(ps))
            vec_push(ps->nb, args, i_node(ps, EX_MISSING, i_peek(ps)));
        else
            vec_push(ps->nb, args, i_expr(ps));
        return;
    }
    *more = 0;
    vec_push(ps->nb, args, i_node(ps, EX_MISSING, i_peek(ps)));
}

/*---------------------------------------------------------------------------*/

/*
 * VB6's graphics methods, whose arguments are not a call's, and obj.Print:
 *   obj.PSet [Step] (x, y) [, color]
 *   obj.Line [[Step] (x1, y1)] - [Step] (x2, y2) [, color] [, B | BF]
 *   obj.Circle [Step] (x, y), radius [, color [, start [, end [, aspect]]]]
 *   obj.Scale (x1, y1)-(x2, y2)
 *   obj.Print items
 * In a With the object is the With's, and in a form's code it may be left out: the form.
 * The first four become a call of obj's method with the arguments laid out
 * (each point as Step 0/1, x, y; what is left out missing; B 1, BF 2). NULL
 * when the line is none of them.
 */
static int i_graphic(Parser *ps, int at)    /* the method of that name at a token: 1 PSet ... 5 Scale, 0 none of them */
{
    const Tok *m = &ps->toks[at];
    int n, w, depth = 0;
    if (m->kind == KW_PRINT)
        return 4;
    if (m->kind != TK_ID || m->suffix != 0)
        return 0;
    n = ps->toks[at + 1].kind;
    w = gx_eq(m->text, "PSet") ? 1 : gx_eq(m->text, "Line") ? 2 : gx_eq(m->text, "Circle") ? 3 : gx_eq(m->text, "Scale") ? 5 : 0;
    if (w == 0 || !(n == TK_LPAREN || (n == KW_STEP && w != 5) || (w == 2 && n == TK_MINUS)))
        return 0;
    if (w == 5)
    {
        /* (x1, y1)-(x2, y2), not a call of a program's own Scale */
        for (at++; ps->toks[at].kind != TK_EOL && ps->toks[at].kind != TK_EOF; ++at)
        {
            depth += ps->toks[at].kind == TK_LPAREN ? 1 : ps->toks[at].kind == TK_RPAREN ? -1 : 0;
            if (depth == 0)
                break;
        }
        if (ps->toks[at].kind != TK_RPAREN || ps->toks[at + 1].kind != TK_MINUS)
            return 0;
    }
    return w;
}

/* A form's own, without an object: the point after it says it is not a call of a program's own Line or Circle */
static int i_bare(Parser *ps)
{
    int w = ps->mod->is_form ? i_graphic(ps, ps->pos) : 0, at = ps->pos + 1, depth = 0, comma = 0;
    if (w == 0 || w == 4 || ps->toks[at].kind != TK_LPAREN)
        return w;
    for (; ps->toks[at].kind != TK_EOL && ps->toks[at].kind != TK_EOF; ++at)
    {
        depth += ps->toks[at].kind == TK_LPAREN ? 1 : ps->toks[at].kind == TK_RPAREN ? -1 : 0;
        comma |= depth == 1 && ps->toks[at].kind == TK_COMMA;
        if (depth == 0)
            break;
    }
    if (!comma || ps->toks[at].kind == TK_EOL || ps->toks[at].kind == TK_EOF || ps->toks[at + 1].kind == TK_EQ)
        return 0;
    return w != 2 || ps->toks[at + 1].kind == TK_MINUS ? w : 0;
}

static Stmt *i_graphics(Parser *ps, const Tok *t)
{
    int p = ps->pos, depth = 0, dot = -1, which = i_bare(ps);
    if (which != 0)
        dot = p - 1;                        /* (no dot: what is before the name is the statement's start) */
    else
    for (;; ++p)
    {
        Tok *k = &ps->toks[p];
        if (k->kind == TK_EOL || k->kind == TK_COLON || k->kind == TK_EOF)
            break;
        if (k->kind == TK_LPAREN)
            depth++;
        else if (k->kind == TK_RPAREN)
            depth--;
        else if (depth == 0 && k->kind == TK_DOT && (!k->space || p == ps->pos))
        {
            int w = i_graphic(ps, p + 1);
            if (w != 0)
            {
                dot = p;
                which = w;
                break;
            }
        }
        else if (depth == 0 && k->kind != TK_ID && k->kind != KW_ME && !(p > ps->pos && ps->toks[p - 1].kind == TK_DOT))
        {
            /* not a name: an assignment, a call's arguments ... */
            break;
        }
        if (depth < 0)
            break;
    }
    if (which == 0)
        return NULL;

    {
        Tok saved = dot >= ps->pos ? ps->toks[dot] : *t;
        Tok *m = &ps->toks[dot + 1];
        Expr *obj, *mem, *call;
        Stmt *s;
        int more = 1;
        /* The object: what is before ".Method" (the dot hidden as an end of line) */
        if (dot <= ps->pos)
        {
            /* the With's object, or the form */
            obj = i_node(ps, dot == ps->pos ? EX_WITHREF : EX_NAME, t);
            if (dot < ps->pos)
                obj->s = "Me";
            ps->pos = dot;
        }
        else
        {
            ps->toks[dot].kind = TK_EOL;
            obj = i_primary(ps);
            ps->toks[dot] = saved;
        }
        if (ps->pos != dot)
        {
            i_err(ps, i_peek(ps), "expected '.' and a graphics method", NULL);
            i_skip_line(ps);
            return i_stmt(ps, ST_CALL, t);
        }
        ps->pos = dot + 2;
        if (which == 4)
        {
            s = i_print(ps, t);
            s->d = obj;
            return s;
        }
        mem = i_node(ps, EX_MEMBER, &saved);
        mem->a = obj;
        mem->s = m->text;
        call = i_node(ps, EX_CALL, m);
        call->a = mem;
        if (which == 5)
        {
            /* its two corners: four numbers */
            int k;
            for (k = 0; k < 2; ++k)
            {
                if (k == 1)
                    i_expect(ps, TK_MINUS);
                i_expect(ps, TK_LPAREN);
                vec_push(ps->nb, &call->args, i_expr(ps));
                i_expect(ps, TK_COMMA);
                vec_push(ps->nb, &call->args, i_expr(ps));
                i_expect(ps, TK_RPAREN);
            }
            s = i_stmt(ps, ST_CALL, t);
            s->a = call;
            return s;
        }
        if (which == 2 && i_is(ps, TK_MINUS))
        {
            /* Line -(x2, y2): from CurrentX, CurrentY */
            vec_push(ps->nb, &call->args, i_int_node(ps, m, 0));
            vec_push(ps->nb, &call->args, i_node(ps, EX_MISSING, m));
            vec_push(ps->nb, &call->args, i_node(ps, EX_MISSING, m));
        }
        else
        {
            i_gpoint(ps, &call->args);
        }
        if (which == 2)
        {
            Tok *b;
            i_expect(ps, TK_MINUS);
            i_gpoint(ps, &call->args);
            /* [, color] [, B | BF] */
            if (i_accept(ps, TK_COMMA))
            {
                if (i_is(ps, TK_COMMA) || i_at_end(ps) || (i_peek(ps)->kind == TK_ID && (gx_eq(i_peek(ps)->text, "B") || gx_eq(i_peek(ps)->text, "BF"))))
                    vec_push(ps->nb, &call->args, i_node(ps, EX_MISSING, i_peek(ps)));
                else
                    vec_push(ps->nb, &call->args, i_expr(ps));
                i_accept(ps, TK_COMMA);
            }
            else
            {
                vec_push(ps->nb, &call->args, i_node(ps, EX_MISSING, i_peek(ps)));
            }
            b = i_peek(ps);
            if (b->kind == TK_ID && b->suffix == 0 && (gx_eq(b->text, "B") || gx_eq(b->text, "BF")))
            {
                vec_push(ps->nb, &call->args, i_int_node(ps, b, gx_eq(b->text, "BF") ? 2 : 1));
                i_next(ps);
            }
            else
            {
                vec_push(ps->nb, &call->args, i_int_node(ps, b, 0));
            }
        }
        else if (which == 1)
        {
            i_gopt(ps, &call->args, &more);
        }
        else
        {
            /* Circle: the radius, then color, start, end, aspect */
            int k;
            i_expect(ps, TK_COMMA);
            vec_push(ps->nb, &call->args, i_expr(ps));
            for (k = 0; k < 4; ++k)
                i_gopt(ps, &call->args, &more);
        }
        s = i_stmt(ps, ST_CALL, t);
        s->a = call;
        return s;
    }
}

/*---------------------------------------------------------------------------*/

/* At a "(" straight after a name whose ")" has a member straight after it: opt(1).Move x, y -- an index, not the
 * statement's first argument */
static int i_index_then_member(const Parser *ps)
{
    const Tok *t = &ps->toks[ps->pos];
    int depth = 0;
    if (t->kind != TK_LPAREN || t->space)
        return 0;
    for (; t->kind != TK_EOF && t->kind != TK_EOL; ++t)
    {
        if (t->kind == TK_LPAREN)
            depth++;
        else if (t->kind == TK_RPAREN && --depth == 0)
            return (t[1].kind == TK_DOT || t[1].kind == TK_BANG) && !t[1].space;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* A line that starts with a name: an assignment or a call */
static Stmt *i_assign_or_call(Parser *ps, const Tok *t, int explicit_call)
{
    int start = ps->pos;
    Expr *e = i_primary(ps);
    Stmt *s;
    if (!explicit_call && i_is(ps, TK_EQ))
    {
        s = i_stmt(ps, ST_ASSIGN, t);
        i_next(ps);
        s->a = e;
        s->b = i_expr(ps);
        return s;
    }

    s = i_stmt(ps, ST_CALL, t);
    s->flag = explicit_call;
    if (i_at_end(ps) || explicit_call)
    {
        /* Foo(x) without Call passes x as an expression, as VB6 does */
        if (!explicit_call && e->kind == EX_CALL && e->args.n == 1 && ((Expr *)e->args.p[0])->kind != EX_MISSING)
        {
            Expr *p = i_node(ps, EX_PAREN, t);
            p->a = e->args.p[0];
            e->args.p[0] = p;
        }
        s->a = e;
        return s;
    }

    /* Foo a, b: again, the name alone, then the arguments */
    ps->pos = start;
    {
        Tok *n = i_next(ps);
        Expr *callee = i_node(ps, EX_NAME, n);
        Expr *call;
        callee->s = n->text != NULL ? n->text : gx_kwname(n->kind);
        callee->suffix = n->suffix;
        if (n->kind == TK_DOT)
        {
            /* .Method a, b in a With */
            Tok *m = i_peek(ps)->kind == TK_ID || i_peek(ps)->kind >= KW_AND ? i_next(ps) : n;
            callee->kind = EX_MEMBER;
            callee->a = i_node(ps, EX_WITHREF, n);
            callee->s = m->text != NULL ? m->text : gx_kwname(m->kind);
            callee->suffix = m->suffix;
        }
        else if (n->kind == TK_BANG)
        {
            /* !name.Method a, b in a With */
            ps->pos = start;
            callee = i_bang(ps, i_node(ps, EX_WITHREF, n));
        }
        else if (n->kind == KW_ME)
        {
            callee->s = "Me";
        }
        for (;;)
        {
            Tok *d, *m;
            Expr *mem;
            if (i_index_then_member(ps))
            {
                Expr *at = i_node(ps, EX_CALL, i_next(ps));
                at->a = callee;
                i_args(ps, &at->args, TK_RPAREN);
                i_expect(ps, TK_RPAREN);
                callee = at;
            }
            if (i_is(ps, TK_BANG) && !i_peek(ps)->space && i_bangname(i_peek2(ps)))
            {
                callee = i_bang(ps, callee);
                continue;
            }
            if (!i_is(ps, TK_DOT) || i_peek(ps)->space || (i_peek2(ps)->kind != TK_ID && i_peek2(ps)->kind < KW_AND))
                break;
            d = i_next(ps), m = i_next(ps);
            mem = i_node(ps, EX_MEMBER, d);
            mem->a = callee;
            mem->s = m->text != NULL ? m->text : gx_kwname(m->kind);
            mem->suffix = m->suffix;
            callee = mem;
        }
        call = i_node(ps, EX_CALL, n);
        call->a = callee;
        i_args(ps, &call->args, 0);
        s->a = call;
    }
    return s;
}

/*---------------------------------------------------------------------------*/

/* A file number: [#]n */
static Expr *i_filenum(Parser *ps)
{
    i_accept(ps, TK_HASH);
    return i_expr(ps);
}

/*---------------------------------------------------------------------------*/

/* After On: Error GoTo label | GoTo 0 | Resume Next */
static Stmt *i_onerror(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_ONERROR, t);
    i_next(ps);
    if (i_accept(ps, KW_GOTO))
    {
        Tok *l = i_next(ps);
        if (l->kind == TK_INT && l->i == 0)
        {
            s->flag = OE_ZERO;
        }
        else if (l->kind == TK_MINUS && i_is(ps, TK_INT) && i_peek(ps)->i == 1)
        {
            i_next(ps);
            s->flag = OE_MINUS1;
        }
        else if (l->kind == TK_ID || l->kind == TK_INT)
        {
            s->flag = OE_GOTO;
            s->label = i_label_text(ps, l);
        }
        else
        {
            i_err(ps, l, "expected a label or 0 after On Error GoTo", NULL);
        }
    }
    else if (i_accept(ps, KW_RESUME))
    {
        if (!i_accept(ps, KW_NEXT))
            i_err(ps, i_peek(ps), "expected Next after On Error Resume", NULL);
        s->flag = OE_NEXT;
    }
    else
    {
        i_err(ps, i_peek(ps), "expected GoTo or Resume Next after On Error", NULL);
    }
    return s;
}

/*---------------------------------------------------------------------------*/

/* (A13 V5) After On: x GoTo label, label ... | x GoSub label, label ... */
static Stmt *i_ongoto(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_ONGOTO, t);
    s->a = i_expr(ps);
    if (i_accept(ps, KW_GOSUB))
        s->flag = 1;
    else if (!i_accept(ps, KW_GOTO))
    {
        i_err(ps, i_peek(ps), "expected GoTo or GoSub after On and its expression", NULL);
        return s;
    }
    do
    {
        Tok *l = i_next(ps);
        Stmt *g = i_stmt(ps, ST_GOTO, l);
        if (l->kind != TK_ID && l->kind != TK_INT)
        {
            i_err(ps, l, "expected a label", NULL);
            return s;
        }
        g->label = i_label_text(ps, l);
        vec_push(ps->nb, &s->items, g);
    } while (i_accept(ps, TK_COMMA));
    return s;
}

/*---------------------------------------------------------------------------*/

static Stmt *i_resume(Parser *ps, const Tok *t)
{
    Stmt *s = i_stmt(ps, ST_RESUME, t);
    if (i_accept(ps, KW_NEXT))
    {
        s->flag = OE_NEXT;
    }
    else if (i_is(ps, TK_ID) || (i_is(ps, TK_INT) && i_peek(ps)->i != 0))
    {
        s->flag = OE_GOTO;
        s->label = i_label_text(ps, i_next(ps));
    }
    else
    {
        i_accept(ps, TK_INT);
        s->flag = OE_RESUME;
    }
    return s;
}

/*---------------------------------------------------------------------------*/

/* Open path For mode [Access ...] [Lock ...] As [#]n [Len = n] */
static Stmt *i_open(Parser *ps, const Tok *t)
{
    static const struct
    {
        const char *word;
        int mode;
    } modes[] = {{"Input", 1}, {"Output", 2}, {"Random", 4}, {"Append", 8}, {"Binary", 32}, {NULL, 0}};
    Stmt *s = i_stmt(ps, ST_OPEN, t);
    Tok *m;
    int i;
    s->a = i_expr(ps);
    if (!i_expect(ps, KW_FOR))
        return s;
    m = i_next(ps);
    for (i = 0; modes[i].word != NULL; ++i)
    {
        if (m->kind == TK_ID && m->suffix == 0 && gx_eq(m->text, modes[i].word))
            s->flag = modes[i].mode;
    }
    if (s->flag == 0)
        i_err(ps, m, "expected Input, Output, Append, Binary or Random", NULL);
    /* Access and Lock: one program, nothing to share with */
    while (!i_is(ps, KW_AS) && !i_at_end(ps))
        i_next(ps);
    i_expect(ps, KW_AS);
    s->b = i_filenum(ps);
    if (i_word(ps, "Len"))
    {
        i_next(ps);
        i_expect(ps, TK_EQ);
        s->c = i_expr(ps);
    }
    return s;
}

/*---------------------------------------------------------------------------*/

/* Write #n, a, b and Input #n, a, b: the expressions after the comma */
static void i_file_items(Parser *ps, Stmt *s, int need)
{
    if (!i_accept(ps, TK_COMMA))
    {
        if (need)
            i_err(ps, i_peek(ps), "expected ','", NULL);
        return;
    }
    while (!i_at_end(ps))
    {
        vec_push(ps->nb, &s->items, i_expr(ps));
        if (!i_accept(ps, TK_COMMA) && !i_accept(ps, TK_SEMI))
            break;
    }
}

/*---------------------------------------------------------------------------*/

/* Get #n, [pos], var and Put */
static Stmt *i_getput(Parser *ps, const Tok *t, int kind)
{
    Stmt *s = i_stmt(ps, kind, t);
    s->a = i_filenum(ps);
    i_expect(ps, TK_COMMA);
    if (!i_is(ps, TK_COMMA))
        s->b = i_expr(ps);
    i_expect(ps, TK_COMMA);
    s->c = i_expr(ps);
    return s;
}

/*---------------------------------------------------------------------------*/

/* Statements whose word is a name too: Open, Close, Write #, Input #, Line Input #, Get #, Put #, Seek #, Name,
 * (A13 V5) Width #, Lock, Unlock, LSet, RSet */
static Stmt *i_file_statement(Parser *ps, const Tok *t)
{
    int k2 = i_peek2(ps)->kind;
    Stmt *s;
    if (t->suffix != 0 || k2 == TK_EQ || k2 == TK_DOT)
        return NULL;
    if (gx_eq(t->text, "Open"))
    {
        i_next(ps);
        return i_open(ps, t);
    }
    if (gx_eq(t->text, "Close"))
    {
        i_next(ps);
        s = i_stmt(ps, ST_CLOSE, t);
        while (!i_at_end(ps))
        {
            vec_push(ps->nb, &s->items, i_filenum(ps));
            if (!i_accept(ps, TK_COMMA))
                break;
        }
        return s;
    }
    if (gx_eq(t->text, "Line") && i_peek2(ps)->kind == TK_ID && gx_eq(i_peek2(ps)->text, "Input"))
    {
        ps->pos += 2;
        s = i_stmt(ps, ST_LINEINPUT, t);
        if (!i_is(ps, TK_HASH))
        {
            i_err(ps, i_peek(ps), "Line Input reads files: Line Input #n, variable", NULL);
            return s;
        }
        s->a = i_filenum(ps);
        i_expect(ps, TK_COMMA);
        s->b = i_expr(ps);
        return s;
    }
    if (gx_eq(t->text, "Name") && !i_at_end(ps) && k2 != TK_LPAREN)
    {
        i_next(ps);
        s = i_stmt(ps, ST_NAME, t);
        s->a = i_expr(ps);
        i_expect(ps, KW_AS);
        s->b = i_expr(ps);
        return s;
    }
    if ((gx_eq(t->text, "LSet") || gx_eq(t->text, "RSet")) && (k2 == TK_ID || k2 == KW_ME))
    {
        i_next(ps);
        s = i_stmt(ps, ST_LSET, t);
        s->flag = gx_eq(t->text, "RSet");
        s->a = i_primary(ps);
        if (i_expect(ps, TK_EQ))
            s->b = i_expr(ps);
        return s;
    }
    if ((gx_eq(t->text, "Lock") || gx_eq(t->text, "Unlock")) && (k2 == TK_HASH || k2 == TK_INT || k2 == TK_ID))
    {
        /* Lock #n | #n, record | #n, first To last | #n, To last */
        i_next(ps);
        s = i_stmt(ps, ST_LOCK, t);
        s->flag = gx_eq(t->text, "Unlock");
        s->a = i_filenum(ps);
        if (i_accept(ps, TK_COMMA))
        {
            if (!i_is(ps, KW_TO))
                s->b = i_expr(ps);
            if (i_accept(ps, KW_TO))
                s->c = i_expr(ps);
        }
        return s;
    }
    if (k2 != TK_HASH)
        return NULL;
    if (gx_eq(t->text, "Width"))
    {
        i_next(ps);
        s = i_stmt(ps, ST_WIDTH, t);
        s->a = i_filenum(ps);
        i_expect(ps, TK_COMMA);
        s->b = i_expr(ps);
        return s;
    }
    if (gx_eq(t->text, "Write") || gx_eq(t->text, "Input"))
    {
        i_next(ps);
        s = i_stmt(ps, gx_eq(t->text, "Write") ? ST_WRITE : ST_INPUT, t);
        s->a = i_filenum(ps);
        i_file_items(ps, s, s->kind == ST_INPUT);
        return s;
    }
    if (gx_eq(t->text, "Get") || gx_eq(t->text, "Put"))
    {
        i_next(ps);
        return i_getput(ps, t, gx_eq(t->text, "Get") ? ST_GET : ST_PUT);
    }
    if (gx_eq(t->text, "Seek"))
    {
        i_next(ps);
        s = i_stmt(ps, ST_SEEK, t);
        s->a = i_filenum(ps);
        i_expect(ps, TK_COMMA);
        s->b = i_expr(ps);
        return s;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static void i_statement(Parser *ps, Vec *body)
{
    Tok *t = i_peek(ps);
    Stmt *s = NULL;
    int line_start = ps->pos == 0 || ps->toks[ps->pos - 1].kind == TK_EOL;

    /* Labels and line numbers */
    if (line_start && (t->kind == TK_INT || (t->kind == TK_ID && t->suffix == 0 && i_peek2(ps)->kind == TK_COLON)))
    {
        s = i_stmt(ps, ST_LABEL, t);
        s->label = i_label_text(ps, t);
        i_next(ps);
        if (t->kind == TK_ID)
            i_next(ps);
        vec_push(ps->nb, body, s);
        if (i_at_end(ps))
            return;
        t = i_peek(ps);
    }

    switch (t->kind)
    {
    case KW_DIM:
        i_next(ps);
        s = i_dim(ps, t, SC_DIM);
        break;
    case KW_STATIC:
        i_next(ps);
        s = i_dim(ps, t, SC_STATIC);
        break;
    case KW_CONST:
        i_next(ps);
        s = i_const(ps, t, SC_DIM);
        break;
    case KW_REDIM:
        i_next(ps);
        s = i_redim(ps, t);
        break;
    case KW_ERASE:
        i_next(ps);
        s = i_stmt(ps, ST_ERASE, t);
        i_args(ps, &s->items, 0);
        break;
    case KW_IF:
        i_next(ps);
        s = i_if(ps, t);
        break;
    case KW_SELECT:
        i_next(ps);
        s = i_select(ps, t);
        break;
    case KW_FOR:
        i_next(ps);
        s = i_for(ps, t);
        break;
    case KW_DO:
        i_next(ps);
        s = i_do(ps, t);
        break;
    case KW_WHILE:
        i_next(ps);
        s = i_while(ps, t);
        break;
    case KW_EXIT:
    {
        Tok *k;
        i_next(ps);
        k = i_next(ps);
        s = i_stmt(ps, ST_EXIT, t);
        s->flag = k->kind;
        if (k->kind != KW_SUB && k->kind != KW_FUNCTION && k->kind != KW_FOR && k->kind != KW_DO && k->kind != KW_PROPERTY)
            i_err(ps, k, "expected Sub, Function, For or Do after Exit", NULL);
        break;
    }
    case KW_GOTO:
    {
        Tok *l;
        i_next(ps);
        l = i_next(ps);
        s = i_stmt(ps, ST_GOTO, t);
        if (l->kind != TK_ID && l->kind != TK_INT)
            i_err(ps, l, "expected a label", NULL);
        else
            s->label = i_label_text(ps, l);
        break;
    }
    case KW_END:
        if (i_peek2(ps)->kind == TK_EOL || i_peek2(ps)->kind == TK_COLON || i_peek2(ps)->kind == TK_EOF ||
            (i_peek2(ps)->kind == KW_ELSE && ps->inline_if > 0))
        {
            i_next(ps);
            s = i_stmt(ps, ST_END, t);
        }
        else
        {
            i_err(ps, t, "End %s without its start", gx_kwname(i_peek2(ps)->kind));
            i_skip_line(ps);
        }
        break;
    case KW_STOP:
        i_next(ps);
        s = i_stmt(ps, ST_STOP, t);
        break;
    case KW_CALL:
        i_next(ps);
        s = i_assign_or_call(ps, t, 1);
        break;
    case KW_LET:
        i_next(ps);
        s = i_assign_or_call(ps, t, 0);
        if (s->kind != ST_ASSIGN)
            i_err(ps, t, "expected '=' after Let", NULL);
        break;
    case KW_GOSUB:
    {
        Tok *l;
        i_next(ps);
        l = i_next(ps);
        s = i_stmt(ps, ST_GOSUB, t);
        if (l->kind != TK_ID && l->kind != TK_INT)
            i_err(ps, l, "expected a label", NULL);
        else
            s->label = i_label_text(ps, l);
        break;
    }
    case KW_RETURN:
        i_next(ps);
        s = i_stmt(ps, ST_RETURN, t);
        break;
    case KW_ON:
        if (i_peek2(ps)->kind == TK_ID && gx_eq(i_peek2(ps)->text, "Error"))
        {
            i_next(ps);
            s = i_onerror(ps, t);
            break;
        }
        i_next(ps);
        s = i_ongoto(ps, t);
        break;
    case KW_RESUME:
        i_next(ps);
        s = i_resume(ps, t);
        break;
    case KW_SET:
    {
        Expr *lhs;
        i_next(ps);
        s = i_stmt(ps, ST_SET, t);
        lhs = i_primary(ps);
        s->a = lhs;
        if (i_expect(ps, TK_EQ))
            s->b = i_expr(ps);
        break;
    }
    case KW_ME:
        if ((s = i_graphics(ps, t)) == NULL)
            s = i_assign_or_call(ps, t, 0);
        break;
    case KW_WITH:
        i_next(ps);
        s = i_stmt(ps, ST_WITH, t);
        s->a = i_expr(ps);
        if (i_block(ps, &s->body, i_STOP_ENDWITH) != i_STOP_ENDWITH)
        {
            i_err(ps, t, "With without End With", NULL);
            return;
        }
        s->endline = i_peek(ps)->line;
        i_next(ps);
        i_next(ps);
        break;
    case TK_DOT:
        if ((s = i_graphics(ps, t)) == NULL)
            s = i_assign_or_call(ps, t, 0);
        break;
    case TK_BANG:
        s = i_assign_or_call(ps, t, 0);
        break;
    case KW_PRINT:
        if (i_peek2(ps)->kind == TK_HASH)
        {
            Expr *ch;
            ps->pos += 2;
            ch = i_expr(ps);
            if (!i_at_end(ps))
                i_expect(ps, TK_COMMA);
            s = i_print(ps, t);
            s->c = ch;
            break;
        }
        if (ps->mod->is_form)
        {
            s = i_graphics(ps, t);          /* the form's */
            break;
        }
        i_err(ps, t, "Print needs an object: Debug.Print, or Print # for a file", NULL);
        i_skip_line(ps);
        return;
    case TK_ID:
        if ((s = i_file_statement(ps, t)) != NULL)
            break;
        if (t->suffix == 0 && gx_eq(t->text, "Attribute") && i_peek2(ps)->kind == TK_ID)
        {
            /* Attribute Name.VB_UserMemId = 0 ...: what the VB6 editor keeps */
            i_skip_line(ps);
            return;
        }
        if (t->suffix == 0 && gx_eq(t->text, "Debug") && i_peek2(ps)->kind == TK_DOT && ps->toks[ps->pos + 2].kind == KW_PRINT)
        {
            ps->pos += 3;
            s = i_print(ps, t);
        }
        else if (t->suffix == 0 && gx_eq(t->text, "Debug") && i_peek2(ps)->kind == TK_DOT && ps->toks[ps->pos + 2].kind == TK_ID &&
                 gx_eq(ps->toks[ps->pos + 2].text, "Assert"))
        {
            /* Debug.Assert c: Stop when c is False */
            ps->pos += 3;
            s = i_stmt(ps, ST_STOP, t);
            s->a = i_expr(ps);
        }
        else if (t->suffix == 0 && gx_eq(t->text, "RaiseEvent") && i_peek2(ps)->kind == TK_ID)
        {
            Tok *n;
            i_next(ps);
            n = i_next(ps);
            s = i_stmt(ps, ST_RAISE, t);
            s->label = n->text;
            if (i_accept(ps, TK_LPAREN))
            {
                i_args(ps, &s->items, TK_RPAREN);
                i_expect(ps, TK_RPAREN);
            }
        }
        else if (t->suffix == 0 && gx_eq(t->text, "Randomize"))
        {
            i_next(ps);
            s = i_stmt(ps, ST_RANDOMIZE, t);
            if (!i_at_end(ps))
                s->a = i_expr(ps);
        }
        else if ((s = i_graphics(ps, t)) == NULL)
        {
            s = i_assign_or_call(ps, t, 0);
        }
        break;
    case KW_STRING:
    case KW_DATE:                           /* (A13 V5) Date = d */
        s = i_assign_or_call(ps, t, 0);
        break;
    case KW_ELSE:
    case KW_ELSEIF:
    case KW_NEXT:
    case KW_LOOP:
    case KW_WEND:
    case KW_CASE:
        i_err(ps, t, "%s without its start", gx_kwname(t->kind));
        i_skip_line(ps);
        return;
    default:
        i_err(ps, t, "expected a statement, not %s", gx_kwname(t->kind));
        i_skip_line(ps);
        return;
    }

    if (s != NULL)
        vec_push(ps->nb, body, s);
    i_end_statement(ps);
}

/*---------------------------------------------------------------------------*/

static int i_stop_at(Parser *ps, int stops)
{
    Tok *t = i_peek(ps);
    int k2 = i_peek2(ps)->kind;
    if (t->kind == TK_EOF)
        return i_STOP_EOF;
    if (t->kind == KW_END && (k2 == KW_SUB || k2 == KW_FUNCTION || k2 == KW_PROPERTY))
        return i_STOP_ENDPROC;
    if ((stops & i_STOP_ENDIF) && t->kind == KW_END && k2 == KW_IF)
        return i_STOP_ENDIF;
    if ((stops & i_STOP_ENDWITH) && t->kind == KW_END && k2 == KW_WITH)
        return i_STOP_ENDWITH;
    if ((stops & i_STOP_ELSE) && (t->kind == KW_ELSE || t->kind == KW_ELSEIF))
        return i_STOP_ELSE;
    if ((stops & i_STOP_NEXT) && t->kind == KW_NEXT)
        return i_STOP_NEXT;
    if ((stops & i_STOP_LOOP) && t->kind == KW_LOOP)
        return i_STOP_LOOP;
    if ((stops & i_STOP_WEND) && t->kind == KW_WEND)
        return i_STOP_WEND;
    if ((stops & i_STOP_CASE) && (t->kind == KW_CASE || (t->kind == KW_END && k2 == KW_SELECT)))
        return i_STOP_CASE;
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_block(Parser *ps, Vec *body, int stops)
{
    for (;;)
    {
        int stop;
        while (i_is(ps, TK_EOL) || i_is(ps, TK_COLON))
            i_next(ps);
        stop = i_stop_at(ps, stops);
        if (stop != 0)
            return stop;
        i_statement(ps, body);
    }
}

/*---------------------------------------------------------------------------*/

static Param *i_param(Parser *ps)
{
    Param *p = ar_alloc(ps->nb, sizeof(Param));
    Tok *t;
    if (i_accept(ps, KW_OPTIONAL))
        p->optional = 1;
    if (i_accept(ps, KW_BYVAL))
        p->byval = 1;
    else
        i_accept(ps, KW_BYREF);
    if (i_accept(ps, KW_PARAMARRAY))
        p->paramarray = 1;
    t = i_peek(ps);
    if (t->kind != TK_ID)
    {
        i_err(ps, t, "expected a parameter's name", NULL);
        return NULL;
    }
    i_next(ps);
    p->name = t->text;
    p->suffix = t->suffix;
    p->line = t->line;
    p->col = t->col;
    p->ty.k = i_name_type(ps, t);
    if (i_accept(ps, TK_LPAREN))
    {
        i_expect(ps, TK_RPAREN);
        p->ty.arr = 1;
    }
    if (i_accept(ps, KW_AS))
    {
        uint8_t arr = p->ty.arr;
        i_type(ps, &p->ty);
        p->ty.arr = arr;
    }
    if (i_accept(ps, TK_EQ))
        p->def = i_expr(ps);
    if (p->def != NULL && !p->optional)
        i_err(ps, t, "a default value needs Optional", NULL);
    if (p->paramarray && (!p->ty.arr || p->ty.k != TY_VARIANT || p->byval || p->optional))
        i_err(ps, t, "a ParamArray is ByRef name() As Variant", NULL);
    return p;
}

/*---------------------------------------------------------------------------*/

/*
 * Declare [PtrSafe] Sub|Function name Lib "dll" [Alias "entry"] [CDecl] [(params)] [As type]:
 * a procedure without a body, its parameters as VB6 sends them to a DLL
 */
static void i_declare(Parser *ps, const Tok *t, int is_private)
{
    Proc *p = ar_alloc(ps->nb, sizeof(Proc));
    Tok *k, *n;
    p->is_private = is_private;
    p->mod = ps->mod;
    if (i_word(ps, "PtrSafe"))
        i_next(ps);
    k = i_next(ps);
    if (k->kind != KW_SUB && k->kind != KW_FUNCTION)
    {
        i_err(ps, k, "expected Sub or Function after Declare", NULL);
        i_skip_line(ps);
        return;
    }
    n = i_next(ps);
    if (n->kind != TK_ID)
    {
        i_err(ps, n, "expected the procedure's name", NULL);
        i_skip_line(ps);
        return;
    }
    p->is_func = k->kind == KW_FUNCTION;
    p->name = n->text;
    p->suffix = n->suffix;
    p->line = p->endline = n->line;
    p->col = n->col;
    p->ret.k = p->is_func ? i_name_type(ps, n) : TY_NONE;
    if (!i_word(ps, "Lib") || i_peek2(ps)->kind != TK_STR)
    {
        i_err(ps, i_peek(ps), "expected Lib \"library\"", NULL);
        i_skip_line(ps);
        return;
    }
    i_next(ps);
    k = i_next(ps);
    p->lib = ar_strndup(ps->nb, k->text, (size_t)k->len);
    if (i_word(ps, "Alias"))
    {
        i_next(ps);
        k = i_next(ps);
        if (k->kind != TK_STR)
        {
            i_err(ps, k, "expected Alias \"entry point\"", NULL);
            i_skip_line(ps);
            return;
        }
        p->alias = ar_strndup(ps->nb, k->text, (size_t)k->len);
    }
    if (i_word(ps, "CDecl"))
    {
        i_next(ps);
        p->cdecl = 1;
    }
    if (i_accept(ps, TK_LPAREN))
    {
        if (!i_is(ps, TK_RPAREN))
        {
            do
            {
                Param *pm = i_param(ps);
                if (pm == NULL)
                    break;
                /* VB6 sends a ByVal String as a pointer to its bytes, and copies them back */
                if (pm->ty.k == TY_STRING && !pm->ty.arr)
                {
                    if (!pm->byval)
                        i_err(ps, t, "a Declare takes a String ByVal (its bytes go to the DLL and come back)", NULL);
                    pm->byval = 0;
                    pm->ansi = 1;
                }
                vec_push(ps->nb, &p->params, pm);
            } while (i_accept(ps, TK_COMMA));
        }
        i_expect(ps, TK_RPAREN);
    }
    if (p->is_func && i_accept(ps, KW_AS))
        i_type(ps, &p->ret);
    i_end_statement(ps);
    vec_push(ps->nb, &ps->mod->procs, p);
}

/*---------------------------------------------------------------------------*/

static void i_proc(Parser *ps, const Tok *t, int is_private, int is_static, int prop)
{
    Proc *p = ar_alloc(ps->nb, sizeof(Proc));
    Tok *n;
    int stop;
    p->is_func = t->kind == KW_FUNCTION || prop == 1;
    p->prop = prop;
    p->is_private = is_private;
    p->is_static = is_static;
    p->mod = ps->mod;
    n = i_next(ps);
    if (n->kind != TK_ID)
    {
        i_err(ps, n, "expected the procedure's name", NULL);
        i_skip_line(ps);
        return;
    }
    p->name = n->text;
    p->suffix = n->suffix;
    p->line = n->line;
    p->col = n->col;
    p->ret.k = p->is_func ? i_name_type(ps, n) : TY_NONE;
    if (!p->is_func && n->suffix != 0)
        i_err(ps, n, "a Sub has no type", NULL);
    if (i_accept(ps, TK_LPAREN))
    {
        if (!i_is(ps, TK_RPAREN))
        {
            do
            {
                Param *pm = i_param(ps);
                if (pm == NULL)
                    break;
                vec_push(ps->nb, &p->params, pm);
            } while (i_accept(ps, TK_COMMA));
        }
        i_expect(ps, TK_RPAREN);
    }
    if (p->is_func && i_accept(ps, KW_AS))
    {
        i_type(ps, &p->ret);
        if (i_accept(ps, TK_LPAREN))
        {
            i_expect(ps, TK_RPAREN);
            p->ret.arr = 1;
        }
    }
    i_end_statement(ps);

    stop = i_block(ps, &p->body, 0);
    if (stop == i_STOP_ENDPROC)
    {
        Tok *e = i_peek2(ps);
        p->endline = e->line;
        if (e->kind != t->kind)
            i_err(ps, e, "expected End %s", gx_kwname(t->kind));
        i_next(ps);
        i_next(ps);
    }
    else
    {
        i_err(ps, t, "%s without its End", gx_kwname(t->kind));
    }
    vec_push(ps->nb, &ps->mod->procs, p);
}

/*---------------------------------------------------------------------------*/

static void i_enum(Parser *ps, const Tok *t, int is_private)
{
    EnumDef *en = ar_alloc(ps->nb, sizeof(EnumDef));
    Tok *n = i_next(ps);
    if (n->kind != TK_ID)
    {
        i_err(ps, n, "expected the Enum's name", NULL);
        i_skip_line(ps);
        return;
    }
    en->name = n->text;
    en->line = n->line;
    en->col = n->col;
    en->is_private = is_private;
    for (;;)
    {
        Tok *m;
        Decl *d;
        while (i_is(ps, TK_EOL) || i_is(ps, TK_COLON))
            i_next(ps);
        if (i_end_is(ps, KW_ENUM))
        {
            i_next(ps);
            i_next(ps);
            break;
        }
        m = i_next(ps);
        if (m->kind != TK_ID)
        {
            i_err(ps, m, "expected an Enum member or End Enum", NULL);
            if (m->kind == TK_EOF || m->kind == KW_END)
                break;
            i_skip_line(ps);
            continue;
        }
        d = ar_alloc(ps->nb, sizeof(Decl));
        d->name = m->text;
        d->line = m->line;
        d->col = m->col;
        d->ndims = -1;
        d->ty.k = TY_LONG;
        if (i_accept(ps, TK_EQ))
            d->init = i_expr(ps);
        vec_push(ps->nb, &en->members, d);
        i_end_statement(ps);
    }
    (void)t;
    vec_push(ps->nb, &ps->mod->enums, en);
}

/*---------------------------------------------------------------------------*/

/* Type Name ... End Type */
static void i_typedef(Parser *ps, int is_private)
{
    Udt *u = ar_alloc(ps->nb, sizeof(Udt));
    Tok *n = i_next(ps);
    if (n->kind != TK_ID || n->suffix != 0)
    {
        i_err(ps, n, "expected the Type's name", NULL);
        i_skip_line(ps);
        return;
    }
    u->name = n->text;
    u->line = n->line;
    u->col = n->col;
    u->is_private = is_private;
    u->mod = ps->mod;
    i_end_statement(ps);
    for (;;)
    {
        Tok *m;
        Decl *d;
        while (i_is(ps, TK_EOL) || i_is(ps, TK_COLON))
            i_next(ps);
        if (i_end_is(ps, KW_TYPE))
        {
            i_next(ps);
            i_next(ps);
            break;
        }
        m = i_peek(ps);
        /* A keyword as a member's name: Step As Byte */
        if (m->kind >= KW_AND && m->kind != KW_END && (i_peek2(ps)->kind == KW_AS || i_peek2(ps)->kind == TK_LPAREN))
        {
            m->text = gx_kwname(m->kind);
            m->len = (int)strlen(m->text);
            m->kind = TK_ID;
        }
        if (m->kind != TK_ID)
        {
            i_err(ps, m, "expected a member or End Type", NULL);
            if (m->kind == TK_EOF || m->kind == KW_END || m->kind == KW_SUB || m->kind == KW_FUNCTION)
                break;
            i_skip_line(ps);
            continue;
        }
        d = i_declarator(ps, 1);
        if (d == NULL)
        {
            i_skip_line(ps);
            continue;
        }
        if (!d->has_as && d->suffix == 0)
            i_err(ps, m, "the member '%s' needs a type (As)", d->name);
        vec_push(ps->nb, &u->members, d);
        i_end_statement(ps);
    }
    if (u->members.n == 0)
        i_err(ps, n, "the Type %s has no members", u->name);
    vec_push(ps->nb, &ps->mod->types, u);
}

/*---------------------------------------------------------------------------*/

static void i_option(Parser *ps, const Tok *t)
{
    if (i_word(ps, "Explicit"))
    {
        i_next(ps);
        ps->mod->option_explicit = 1;
    }
    else if (i_word(ps, "Base"))
    {
        Tok *n;
        i_next(ps);
        n = i_next(ps);
        if (n->kind != TK_INT || (n->i != 0 && n->i != 1))
            i_err(ps, n, "Option Base is 0 or 1", NULL);
        else
            ps->mod->option_base = (int)n->i;
    }
    else if (i_word(ps, "Compare"))
    {
        i_next(ps);
        if (i_word(ps, "Text"))
            ps->mod->compare_text = 1;
        else if (!i_word(ps, "Binary"))
            i_err(ps, i_peek(ps), "Option Compare is Binary or Text", NULL);
        i_next(ps);
    }
    else if (i_is(ps, KW_PRIVATE))
    {
        i_next(ps);
        i_next(ps);
    }
    else
    {
        i_err(ps, t, "unknown Option", NULL);
        i_skip_line(ps);
    }
}

/*---------------------------------------------------------------------------*/

/* DefInt A-Z, I-N ...: the type of names without one, by their first letter */
static int i_deftype(Parser *ps, const Tok *t)
{
    static const struct
    {
        const char *word;
        uint8_t k;
    } defs[] = {{"DefBool", TY_BOOLEAN}, {"DefByte", TY_BYTE}, {"DefInt", TY_INTEGER}, {"DefLng", TY_LONG}, {"DefLngLng", TY_LONGLONG},
                {"DefLngPtr", TY_LONGLONG}, {"DefCur", TY_CURRENCY}, {"DefSng", TY_SINGLE}, {"DefDbl", TY_DOUBLE}, {"DefDate", TY_DATE},
                {"DefStr", TY_STRING}, {"DefObj", TY_OBJECT}, {"DefVar", TY_VARIANT}, {NULL, 0}};
    int i;
    if (t->kind != TK_ID || t->suffix != 0)
        return 0;
    for (i = 0; defs[i].word != NULL; ++i)
    {
        if (gx_eq(t->text, defs[i].word))
            break;
    }
    if (defs[i].word == NULL || i_peek2(ps)->kind != TK_ID)
        return 0;
    i_next(ps);
    do
    {
        Tok *a = i_next(ps), *b = a;
        int c;
        if (i_accept(ps, TK_MINUS))
            b = i_next(ps);
        if (a->kind != TK_ID || b->kind != TK_ID || a->len != 1 || b->len != 1 || (a->text[0] | 0x20) < 'a' || (a->text[0] | 0x20) > 'z' ||
            (b->text[0] | 0x20) < (a->text[0] | 0x20) || (b->text[0] | 0x20) > 'z')
        {
            i_err(ps, a, "%s takes letters: A-Z, I-N", defs[i].word);
            i_skip_line(ps);
            return 1;
        }
        for (c = a->text[0] | 0x20; c <= (b->text[0] | 0x20); ++c)
            ps->mod->deftype[c - 'a'] = defs[i].k;
    } while (i_accept(ps, TK_COMMA));
    i_end_statement(ps);
    return 1;
}

/*---------------------------------------------------------------------------*/

void gx_parse(NBasic *nb, Module *mod)
{
    Parser ps;
    memset(&ps, 0, sizeof(ps));
    ps.nb = nb;
    ps.mod = mod;
    ps.toks = mod->toks;

    for (;;)
    {
        Tok *t;
        int is_private = -1, is_static = 0;
        while (i_is(&ps, TK_EOL) || i_is(&ps, TK_COLON))
            i_next(&ps);
        t = i_peek(&ps);
        if (t->kind == TK_EOF)
            break;

        if (t->kind == TK_ID && t->suffix == 0 && gx_eq(t->text, "VERSION"))
        {
            i_skip_line(&ps);
            continue;
        }
        if (t->kind == TK_ID && t->suffix == 0 && gx_eq(t->text, "BEGIN"))
        {
            /* VB6's Begin ... End of a class or a form (nested): properties of the file */
            int depth = 0;
            for (;;)
            {
                Tok *b = i_peek(&ps);
                if (b->kind == TK_EOF)
                    break;
                if (b->kind == TK_ID && b->suffix == 0 && gx_eq(b->text, "Begin"))
                    depth++;
                else if (b->kind == KW_END && (i_peek2(&ps)->kind == TK_EOL || i_peek2(&ps)->kind == TK_EOF))
                    depth--;
                i_skip_line(&ps);
                i_next(&ps);
                if (depth <= 0)
                    break;
            }
            continue;
        }
        if (t->kind == TK_ID && t->suffix == 0 && gx_eq(t->text, "Attribute"))
        {
            i_next(&ps);
            if (i_word(&ps, "VB_Name") && i_peek2(&ps)->kind == TK_EQ && ps.toks[ps.pos + 2].kind == TK_STR)
                mod->name = ps.toks[ps.pos + 2].text;
            i_skip_line(&ps);
            continue;
        }

        if (i_deftype(&ps, t))
            continue;

        if (t->kind == KW_OPTION)
        {
            i_next(&ps);
            i_option(&ps, t);
            i_end_statement(&ps);
            continue;
        }

        if (t->kind == KW_PUBLIC || t->kind == KW_GLOBAL || t->kind == KW_FRIEND)
            is_private = 0, i_next(&ps);
        else if (t->kind == KW_PRIVATE)
            is_private = 1, i_next(&ps);
        if (i_is(&ps, KW_STATIC) && (i_peek2(&ps)->kind == KW_SUB || i_peek2(&ps)->kind == KW_FUNCTION || i_peek2(&ps)->kind == KW_PROPERTY))
            is_static = 1, i_next(&ps);

        t = i_peek(&ps);
        switch (t->kind)
        {
        case KW_SUB:
        case KW_FUNCTION:
            i_next(&ps);
            i_proc(&ps, t, is_private == 1, is_static, 0);
            break;
        case KW_PROPERTY:
        {
            Tok *k = i_peek2(&ps);
            int prop = k->kind == KW_SET ? 3 : (k->kind == TK_ID && gx_eq(k->text, "Get") ? 1 : (k->kind == KW_LET ? 2 : 0));
            if (prop == 0)
            {
                i_err(&ps, k, "expected Get, Let or Set after Property", NULL);
                i_skip_line(&ps);
                break;
            }
            ps.pos += 2;
            i_proc(&ps, t, is_private == 1, is_static, prop);
            break;
        }
        case KW_CONST:
            i_next(&ps);
            vec_push(nb, &mod->decls, i_const(&ps, t, is_private == 0 ? SC_PUBLIC : SC_PRIVATE));
            i_end_statement(&ps);
            break;
        case KW_ENUM:
            i_next(&ps);
            i_enum(&ps, t, is_private == 1);
            break;
        case KW_TYPE:
            i_next(&ps);
            i_typedef(&ps, is_private == 1);
            break;
        case TK_ID:
            if (t->suffix == 0 && gx_eq(t->text, "Event") && i_peek2(&ps)->kind == TK_ID)
            {
                /* Event Name(params): a Sub without a body */
                Proc *e = ar_alloc(nb, sizeof(Proc));
                Tok *n;
                i_next(&ps);
                n = i_next(&ps);
                e->name = n->text;
                e->line = n->line;
                e->col = n->col;
                e->mod = mod;
                e->ret.k = TY_NONE;
                if (i_accept(&ps, TK_LPAREN))
                {
                    if (!i_is(&ps, TK_RPAREN))
                    {
                        do
                        {
                            Param *pm = i_param(&ps);
                            if (pm == NULL)
                                break;
                            vec_push(nb, &e->params, pm);
                        } while (i_accept(&ps, TK_COMMA));
                    }
                    i_expect(&ps, TK_RPAREN);
                }
                vec_push(nb, &mod->events, e);
                i_end_statement(&ps);
                break;
            }
            if (t->suffix == 0 && gx_eq(t->text, "Implements") && i_peek2(&ps)->kind == TK_ID)
            {
                i_next(&ps);
                vec_push(nb, &mod->implements, i_next(&ps));
                i_end_statement(&ps);
                break;
            }
            if (is_private >= 0)
            {
                vec_push(nb, &mod->decls, i_dim(&ps, t, is_private == 0 ? SC_PUBLIC : SC_PRIVATE));
                i_end_statement(&ps);
                break;
            }
            i_err(&ps, t, "expected a declaration or a procedure, not %s", gx_kwname(t->kind));
            i_skip_line(&ps);
            break;
        case KW_DECLARE:
            i_next(&ps);
            i_declare(&ps, t, is_private == 1);
            break;
        case KW_DIM:
            i_next(&ps);
            vec_push(nb, &mod->decls, i_dim(&ps, t, is_private == 0 ? SC_PUBLIC : SC_PRIVATE));
            i_end_statement(&ps);
            break;
        default:
            i_err(&ps, t, "expected a declaration or a procedure, not %s", gx_kwname(t->kind));
            i_skip_line(&ps);
            break;
        }
    }
}
