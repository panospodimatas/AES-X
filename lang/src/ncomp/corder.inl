/*
 * AES-X
 * gxBasic and gxPascal: what one expression does, from left to right on every C compiler
 *
 * Included by gxbasic/order.c and gxpascal/order.c, which name i_QUIET, the functions of the run time that do nothing
 * but give a value, and what is a constant (i_constant).
 *
 * C leaves the order of a call's arguments to the compiler: Clang takes them from the left, GCC
 * from the right.  In S = F() & G() F is called first.  So where one argument calls something that may
 * change what another gives, the arguments get names first, one after the other:
 *
 *     gx_cat(F(), G())    ({ __auto_type _q1 = F(); gx_cat(_q1, G()); })
 *
 * and an element that takes a value, a(F()) = G(), gets it after G() on both.  It works on the C
 * that emit.c wrote: the names of the calls say what they may do, and most (sums, strings, conversions) do nothing
 * but give a value; a statement without two such calls stays as it is.
 */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

enum
{
    i_READS = 1, /* its value may be another one later: a variable, a call */
    i_DOES = 2   /* it calls what may change something */
};

/* What stands before a '(' and is no function; types, and what has one value */
static const char *const i_WORDS[] = {
    "GxArray", "GxObj", "GxStr", "GxVar", "NULL", "case", "char", "const", "do", "double", "else", "float", "for", "goto", "gxbool", "if",
    "int", "int16_t", "int32_t", "int64_t", "intptr_t", "return", "sizeof", "struct", "switch", "uint16_t", "uint32_t", "uint64_t",
    "uint8_t", "unsigned", "void", "volatile", "while"};

static int i_cmp(const void *a, const void *b)
{
    return strcmp(a, *(const char *const *)b);
}

static int i_among(const char *const *list, size_t n, const char *p, size_t len)
{
    char name[32];
    if (len >= sizeof(name))
        return 0;
    memcpy(name, p, len);
    name[len] = '\0';
    return bsearch(name, list, n, sizeof(*list), i_cmp) != NULL;
}

#define i_IN(list, p, len) i_among(list, sizeof(list) / sizeof(*list), p, len)

/*---------------------------------------------------------------------------*/

static int i_ident(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* After a string or a character that starts at p; end when it does not end */
static const char *i_quoted(const char *p, const char *end)
{
    char q = *p++;
    while (p < end && *p != q)
        p += *p == '\\' && p + 1 < end ? 2 : 1;
    return p < end ? p + 1 : p;
}

/* After a comment that starts at p */
static const char *i_comment(const char *p, const char *end)
{
    p += 2;
    while (p < end && !(*p == '*' && p + 1 < end && p[1] == '/'))
        ++p;
    return p < end ? p + 2 : p;
}

#define i_AT_COMMENT(p, end) (*(p) == '/' && (p) + 1 < (end) && (p)[1] == '*')

/* The end of what p starts, before stop on its own level (0 none) or a bracket that closes more than it opened */
static const char *i_upto(const char *p, const char *end, char stop)
{
    int depth = 0;
    while (p < end)
    {
        char c = *p;
        if (c == '"' || c == '\'')
        {
            p = i_quoted(p, end);
            continue;
        }
        if (i_AT_COMMENT(p, end))
        {
            p = i_comment(p, end);
            continue;
        }
        if (depth == 0 && stop != '\0' && c == stop)
            break;
        if (c == '(' || c == '[' || c == '{')
            ++depth;
        else if ((c == ')' || c == ']' || c == '}') && --depth < 0)
            break;
        ++p;
    }
    return p;
}

/*---------------------------------------------------------------------------*/

static int i_order(Buf *out, const char *p, const char *end, int *names);

typedef struct _i_arg_t i_Arg;
struct _i_arg_t
{
    Buf c;
    int is;
};

/* A call's arguments, from after its '(' to its ')': written after what out has from chain on (the function) */
static int i_args(Buf *out, size_t chain, const char *p, const char *end, int *names)
{
    i_Arg small[8], *a = small;
    int n = 0, cap = 8, i, is = 0, reads = 0, does = 0, last = -1;
    for (;;)
    {
        const char *e = i_upto(p, end, ',');
        if (n == cap)
        {
            i_Arg *more = malloc(sizeof(i_Arg) * (size_t)cap * 2);
            memcpy(more, a, sizeof(i_Arg) * (size_t)n);
            if (a != small)
                free(a);
            a = more;
            cap *= 2;
        }
        while (p < e && *p == ' ')
            ++p;
        memset(&a[n], 0, sizeof(i_Arg));
        a[n].is = i_order(&a[n].c, p, e, names);
        is |= a[n].is;
        reads += (a[n].is & i_READS) != 0;
        does += (a[n].is & i_DOES) != 0;
        if (a[n].is & i_READS)
            last = n;
        ++n;
        if (e >= end)
            break;
        p = e + 1;
    }
    if (does > 0 && reads > 1)
    {
        char *func = malloc(out->len - chain + 1);
        int first = *names + 1;
        memcpy(func, out->p + chain, out->len - chain);
        func[out->len - chain] = '\0';
        out->len = chain;
        out->p[chain] = '\0';
        buf_add(out, "({ ");
        for (i = 0; i < last; ++i)
        {
            if (a[i].is & i_READS)
                buf_printf(out, "__auto_type _q%d = %s; ", ++*names, a[i].c.p);
        }
        buf_add(out, func);
        free(func);
        buf_add(out, "(");
        for (i = 0; i < n; ++i)
        {
            if (i > 0)
                buf_add(out, ", ");
            if (i < last && (a[i].is & i_READS))
                buf_printf(out, "_q%d", first++);
            else if (a[i].c.p != NULL)
                buf_add(out, a[i].c.p);
        }
        buf_add(out, "); })");
    }
    else
    {
        buf_add(out, "(");
        for (i = 0; i < n; ++i)
        {
            if (i > 0)
                buf_add(out, ", ");
            if (a[i].c.p != NULL)
                buf_add(out, a[i].c.p);
        }
        buf_add(out, ")");
    }
    for (i = 0; i < n; ++i)
        buf_free(&a[i].c);
    if (a != small)
        free(a);
    return is;
}

/*---------------------------------------------------------------------------*/

/* p to end, in order, after what out has; what it is */
static int i_order(Buf *out, const char *p, const char *end, int *names)
{
    size_t chain = out->len; /* where the expression that a '(' may call starts */
    int is = 0, after = 0;   /* after: what comes next goes on with it */
    while (p < end)
    {
        char c = *p;
        const char *e;
        if (c == '"' || c == '\'')
        {
            e = i_quoted(p, end);
            buf_addn(out, p, (size_t)(e - p));
            p = e;
            after = 0;
        }
        else if (i_AT_COMMENT(p, end))
        {
            e = i_comment(p, end);
            buf_addn(out, p, (size_t)(e - p));
            p = e;
        }
        else if (isdigit((unsigned char)c))
        {
            for (e = p; e < end && (i_ident(*e) || *e == '.' || ((*e == '-' || *e == '+') && strchr("eEpP", e[-1]) != NULL)); ++e)
                ;
            buf_addn(out, p, (size_t)(e - p));
            p = e;
            after = 0;
        }
        else if (i_ident(c))
        {
            int member = after && out->len > chain && (out->p[out->len - 1] == '.' || out->p[out->len - 1] == '>');
            size_t len;
            for (e = p; e < end && i_ident(*e); ++e)
                ;
            len = (size_t)(e - p);
            if (!member)
                chain = out->len;
            if (!member && i_IN(i_WORDS, p, len))
            {
                buf_addn(out, p, len);
                after = 0;
            }
            else if (e < end && *e == '(')
            {
                const char *close = i_upto(e + 1, end, '\0');
                if (close >= end)
                {
                    /* it goes on in another line: as it is */
                    buf_addn(out, p, (size_t)(end - p));
                    return is | i_READS | i_DOES;
                }
                int does = member || !i_IN(i_QUIET, p, len) ? i_DOES : 0;
                buf_addn(out, p, len);
                is |= i_args(out, chain, e + 1, close, names) | i_READS | does;
                e = close + 1;
                after = 1;
            }
            else
            {
                /* &name is where it is, always the same */
                int place = !member && chain > 0 && out->p[chain - 1] == '&' && (chain < 2 || out->p[chain - 2] != '&') &&
                            (e == end || strchr("-.[", *e) == NULL);
                buf_addn(out, p, len);
                if (!place && (member || !i_constant(p, len)))
                    is |= i_READS;
                after = 1;
            }
            p = e;
        }
        else if (c == '(' || c == '[' || c == '{')
        {
            Buf b;
            memset(&b, 0, sizeof(b));
            e = i_upto(p + 1, end, '\0');
            if (!after)
                chain = out->len;
            is |= i_order(&b, p + 1, e, names);
            buf_addn(out, p, 1);
            if (b.p != NULL)
                buf_add(out, b.p);
            buf_free(&b);
            if (e < end)
                buf_addn(out, e, 1);
            p = e < end ? e + 1 : e;
            after = c != '{';
        }
        else
        {
            /* . and -> go on with it, a - does not */
            if (c == '-' && p + 1 < end && p[1] == '>')
            {
                buf_add(out, "->");
                p += 2;
            }
            else
            {
                buf_addn(out, p++, 1);
                after = after && c == '.';
            }
        }
    }
    return is;
}

/*---------------------------------------------------------------------------*/

/* The '=' of "place = value;" that is all of text; NULL there is none, or more: if (x) y = z; int32_t y = z; */
static const char *i_assigns(const char *text, const char *end)
{
    const char *p = text, *at = NULL;
    while (p < end && *p == ' ')
        ++p;
    text = p;
    if (i_ident(*p))
    {
        const char *e = p;
        while (e < end && i_ident(*e))
            ++e;
        if (i_IN(i_WORDS, p, (size_t)(e - p)) || (e + 1 < end && *e == ' ' && (i_ident(e[1]) || e[1] == '*')))
            return NULL;
    }
    while (p < end)
    {
        if (*p == '"' || *p == '\'')
            p = i_quoted(p, end);
        else if (*p == '(' || *p == '[' || *p == '{')
        {
            p = i_upto(p + 1, end, '\0');
            p += p < end;
        }
        else if (at == NULL && (*p == ':' || *p == ',' || *p == '?'))
            return NULL;
        else if (*p == ';')
            return p + 1 == end ? at : NULL;
        else if (*p == '=' && at == NULL)
        {
            if (p[1] == '=' || p == text || strchr("<>!+-*/|&^%", p[-1]) != NULL)
                return NULL;
            at = p++;
        }
        else
            ++p;
    }
    return NULL;
}

static void i_statement(Buf *out, const char *text, int *names)
{
    const char *end = text + strlen(text), *eq = i_assigns(text, end);
    Buf to, value;
    size_t from = 0;
    int is, does;
    if (eq == NULL || memchr(text, '(', (size_t)(eq - text)) == NULL)
    {
        i_order(out, text, end, names);
        return;
    }
    memset(&to, 0, sizeof(to));
    memset(&value, 0, sizeof(value));
    is = i_order(&to, text, eq, names);
    does = i_order(&value, eq + 1, end - 1, names);
    while (*text == ' ')
    {
        buf_addn(out, text++, 1);
        ++from;
    }
    if (((is | does) & i_DOES) && (does & i_READS))
        buf_printf(out, "{ __auto_type _q%d =%s; %s= _q%d; }", *names + 1, value.p, to.p + from, *names + 1), ++*names;
    else
        buf_printf(out, "%s=%s;", to.p + from, value.p);
    buf_free(&to);
    buf_free(&value);
}
