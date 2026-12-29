/*
 * AES-X
 * gxrt: XPath 1.0 for DOMDocument's selectNodes and selectSingleNode (A13 V6)
 *
 * The expression becomes a tree, which is worked out node by node. What both need comes from one arena, given back at
 * the end; a fault jumps out (i_fail). Of XPath 1.0 there is all but the namespace axis, id() and variables.
 */

#include "gxxml.inl"
#include "gxrt.inl"
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    /* operators */
    X_OR = 1,
    X_AND,
    X_EQ,
    X_NE,
    X_LT,
    X_LE,
    X_GT,
    X_GE,
    X_ADD,
    X_SUB,
    X_MUL,
    X_DIV,
    X_MOD,
    X_NEG,
    X_UNION,
    /* what stands alone */
    X_NUM,
    X_STR,
    X_CALL,   /* s the function, a its arguments, linked by next */
    X_FILTER, /* a filtered by preds */
    X_PATH,   /* a: where it starts (NULL: the node itself; abs: the root), steps linked by next in b */
    X_STEP
};

enum
{
    A_CHILD,
    A_DESCENDANT,
    A_PARENT,
    A_ANCESTOR,
    A_FOLLOWINGSIB,
    A_PRECEDINGSIB,
    A_FOLLOWING,
    A_PRECEDING,
    A_ATTRIBUTE,
    A_SELF,
    A_DESCENDANTSELF,
    A_ANCESTORSELF
};

static const char *const i_AXES[] = {"child",     "descendant", "parent",    "ancestor", "following-sibling",  "preceding-sibling",
                                     "following", "preceding",  "attribute", "self",     "descendant-or-self", "ancestor-or-self"};

enum
{
    T_NAME, /* s, "*" any; ns its namespace, NULL: any */
    T_NODE,
    T_TEXT,
    T_COMMENT,
    T_PI /* s: its target, NULL any */
};

typedef struct i_expr_s i_Expr;
struct i_expr_s
{
    int op;
    int abs;
    int axis;
    int test;
    double num;
    const char *s;
    const char *ns;
    i_Expr *a;
    i_Expr *b;
    i_Expr *next;
    i_Expr *preds;
};

typedef struct i_mem_s
{
    struct i_mem_s *next;
    double data[1];
} i_Mem;

typedef struct
{
    jmp_buf jb;
    i_Mem *mem;
    size_t left;
    char *at;
    const char *expr;
    const char *p;
    const char *namespaces;
    int depth;
    int numbered;
    i_Node *ctx;
    char *err;
    size_t errsize;
} i_Xp;

enum
{
    V_NODES,
    V_NUM,
    V_STR,
    V_BOOL
};

typedef struct
{
    int k;
    double num; /* V_BOOL's too */
    const char *s;
    i_Node **v;
    int32_t n;
    int32_t cap;
} i_Val;

typedef struct
{
    i_Node *n;
    int32_t pos;
    int32_t size;
} i_Ctx;

/*---------------------------------------------------------------------------*/

static GX_NORETURN void i_fail(i_Xp *x, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(x->err, x->errsize, fmt, ap);
    va_end(ap);
    longjmp(x->jb, 1);
}

static void *i_get(i_Xp *x, size_t size)
{
    void *r;
    size = (size + 7) & ~(size_t)7;
    if (size > x->left)
    {
        size_t room = size > 4000 ? size : 4000;
        i_Mem *m = malloc(offsetof(i_Mem, data) + room);
        if (m == NULL)
            i_fail(x, "out of memory");
        m->next = x->mem;
        x->mem = m;
        if (room - size < x->left)
            return memset(m->data, 0, size); /* (what is left of the old one is more) */
        x->at = (char *)m->data;
        x->left = room;
    }
    r = x->at;
    x->at += size;
    x->left -= size;
    return memset(r, 0, size);
}

static const char *i_copy(i_Xp *x, const char *s, size_t n)
{
    char *r = i_get(x, n + 1);
    memcpy(r, s, n);
    return r;
}

/*---------------------------------------------------------------------------*/
/* The expression as a tree */

static i_Expr *i_or(i_Xp *x);

static i_Expr *i_new(i_Xp *x, int op, i_Expr *a, i_Expr *b)
{
    i_Expr *e = i_get(x, sizeof(*e));
    e->op = op;
    e->a = a;
    e->b = b;
    return e;
}

static void i_space(i_Xp *x)
{
    while (*x->p == ' ' || *x->p == '\t' || *x->p == '\r' || *x->p == '\n')
        ++x->p;
}

static int i_letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (unsigned char)c >= 0x80;
}

/* A name without ':' at p: its length */
static size_t i_ncname(const char *p)
{
    size_t n = 0;
    if (!i_letter(p[0]))
        return 0;
    while (i_letter(p[n]) || (p[n] >= '0' && p[n] <= '9') || p[n] == '-' || p[n] == '.')
        ++n;
    return n;
}

/* c comes next: passed over */
static int i_is(i_Xp *x, const char *c)
{
    size_t n = strlen(c);
    i_space(x);
    if (strncmp(x->p, c, n) != 0)
        return 0;
    x->p += n;
    return 1;
}

/* The word comes next, whole */
static int i_word(i_Xp *x, const char *w)
{
    i_space(x);
    if (i_ncname(x->p) != strlen(w) || strncmp(x->p, w, strlen(w)) != 0)
        return 0;
    x->p += strlen(w);
    return 1;
}

static void i_want(i_Xp *x, const char *c)
{
    if (!i_is(x, c))
        i_fail(x, "'%s' expected at: %.60s", c, *x->p != '\0' ? x->p : "(the end)");
}

/* The namespace of a prefix: SelectionNamespaces' xmlns:p='...' */
static const char *i_prefix(i_Xp *x, const char *p, size_t n)
{
    const char *s = x->namespaces;
    if (n == 3 && memcmp(p, "xml", 3) == 0)
        return "http://www.w3.org/XML/1998/namespace";
    while (s != NULL && (s = strstr(s, "xmlns:")) != NULL)
    {
        const char *name = s + 6, *q = name + strcspn(name, " \t\r\n="), *end;
        size_t len = (size_t)(q - name);
        q += strspn(q, " \t\r\n=");
        if (*q != '"' && *q != '\'')
            break;
        end = strchr(q + 1, *q);
        if (end == NULL)
            break;
        if (len == n && memcmp(name, p, n) == 0)
            return i_copy(x, q + 1, (size_t)(end - q - 1));
        s = end + 1;
    }
    i_fail(x, "Reference to undeclared namespace prefix: '%.*s' (setProperty \"SelectionNamespaces\" declares them)", (int)n, p);
}

static i_Expr *i_preds(i_Xp *x)
{
    i_Expr *first = NULL, **to = &first;
    while (i_is(x, "["))
    {
        *to = i_new(x, 0, i_or(x), NULL);
        to = &(*to)->next;
        i_want(x, "]");
    }
    return first;
}

static i_Expr *i_step(i_Xp *x)
{
    i_Expr *e = i_new(x, X_STEP, NULL, NULL);
    size_t n;
    e->axis = A_CHILD;
    i_space(x);
    if (x->p[0] == '.' && x->p[1] == '.')
    {
        x->p += 2;
        e->axis = A_PARENT;
        e->test = T_NODE;
        return e;
    }
    if (x->p[0] == '.')
    {
        ++x->p;
        e->axis = A_SELF;
        e->test = T_NODE;
        return e;
    }
    if (i_is(x, "@"))
        e->axis = A_ATTRIBUTE;
    else if ((n = i_ncname(x->p)) > 0)
    {
        const char *q = x->p + n;
        while (*q == ' ')
            ++q;
        if (q[0] == ':' && q[1] == ':')
        {
            int i;
            for (i = 0; i < 12 && (strlen(i_AXES[i]) != n || memcmp(i_AXES[i], x->p, n) != 0); ++i)
                ;
            if (i == 12)
                i_fail(x, "No axis is called '%.*s'", (int)n, x->p);
            e->axis = i;
            x->p = q + 2;
        }
    }
    i_space(x);
    if (*x->p == '*')
    {
        ++x->p;
        e->s = "*";
    }
    else
    {
        const char *q;
        n = i_ncname(x->p);
        if (n == 0)
            i_fail(x, "A name or a test expected at: %.60s", *x->p != '\0' ? x->p : "(the end)");
        q = x->p + n;
        if (*q == ':' && (q[1] == '*' || i_ncname(q + 1) > 0))
        {
            size_t m = q[1] == '*' ? 1 : i_ncname(q + 1);
            e->ns = i_prefix(x, x->p, n);
            e->s = i_copy(x, q + 1, m);
            x->p = q + 1 + m;
        }
        else
        {
            const char *name = x->p;
            x->p = q;
            if (i_is(x, "("))
            {
                if (n == 4 && memcmp(name, "node", 4) == 0)
                    e->test = T_NODE;
                else if (n == 4 && memcmp(name, "text", 4) == 0)
                    e->test = T_TEXT;
                else if (n == 7 && memcmp(name, "comment", 7) == 0)
                    e->test = T_COMMENT;
                else if (n == 22 && memcmp(name, "processing-instruction", 22) == 0)
                {
                    e->test = T_PI;
                    i_space(x);
                    if (*x->p == '"' || *x->p == '\'')
                    {
                        const char *end = strchr(x->p + 1, *x->p);
                        if (end == NULL)
                            i_fail(x, "A string has no end");
                        e->s = i_copy(x, x->p + 1, (size_t)(end - x->p - 1));
                        x->p = end + 1;
                    }
                }
                else
                    i_fail(x, "'%.*s()' is no test of nodes", (int)n, name);
                i_want(x, ")");
            }
            else
            {
                e->s = i_copy(x, name, n);
                e->ns = "";
            }
        }
    }
    e->preds = i_preds(x);
    return e;
}

/* Steps from where p is, each to the last one's next */
static i_Expr *i_steps(i_Xp *x, int deep)
{
    i_Expr *first = NULL, **to = &first;
    for (;;)
    {
        if (deep)
        {
            *to = i_new(x, X_STEP, NULL, NULL);
            (*to)->axis = A_DESCENDANTSELF;
            (*to)->test = T_NODE;
            to = &(*to)->next;
        }
        *to = i_step(x);
        to = &(*to)->next;
        if (i_is(x, "//"))
            deep = 1;
        else if (i_is(x, "/"))
            deep = 0;
        else
            return first;
    }
}

/* Is there a step at p, or does the path end there */
static int i_stephere(i_Xp *x)
{
    i_space(x);
    return i_letter(*x->p) || *x->p == '*' || *x->p == '@' || *x->p == '.';
}

static i_Expr *i_primary(i_Xp *x)
{
    size_t n;
    i_space(x);
    if (*x->p == '(')
    {
        i_Expr *e;
        ++x->p;
        e = i_or(x);
        i_want(x, ")");
        return e;
    }
    if (*x->p == '"' || *x->p == '\'')
    {
        const char *end = strchr(x->p + 1, *x->p);
        i_Expr *e = i_new(x, X_STR, NULL, NULL);
        if (end == NULL)
            i_fail(x, "A string has no end");
        e->s = i_copy(x, x->p + 1, (size_t)(end - x->p - 1));
        x->p = end + 1;
        return e;
    }
    if ((*x->p >= '0' && *x->p <= '9') || (*x->p == '.' && x->p[1] >= '0' && x->p[1] <= '9'))
    {
        i_Expr *e = i_new(x, X_NUM, NULL, NULL);
        size_t len = strspn(x->p, "0123456789");
        if (x->p[len] == '.')
            len += 1 + strspn(x->p + len + 1, "0123456789");
        e->num = strtod(i_copy(x, x->p, len), NULL);
        x->p += len;
        return e;
    }
    if (*x->p == '$')
        i_fail(x, "There are no variables here: %.40s", x->p);
    n = i_ncname(x->p);
    if (n > 0)
    {
        const char *q = x->p + n;
        while (*q == ' ')
            ++q;
        if (*q == '(' && !(n == 4 && (memcmp(x->p, "node", 4) == 0 || memcmp(x->p, "text", 4) == 0)) &&
            !(n == 7 && memcmp(x->p, "comment", 7) == 0) && !(n == 22 && memcmp(x->p, "processing-instruction", 22) == 0))
        {
            i_Expr *e = i_new(x, X_CALL, NULL, NULL), **to = &e->a;
            e->s = i_copy(x, x->p, n);
            x->p = q + 1;
            if (!i_is(x, ")"))
            {
                do
                {
                    *to = i_new(x, 0, i_or(x), NULL);
                    to = &(*to)->next;
                } while (i_is(x, ","));
                i_want(x, ")");
            }
            return e;
        }
    }
    return NULL;
}

static i_Expr *i_path(i_Xp *x)
{
    i_Expr *e = i_primary(x), *p;
    if (e != NULL)
    {
        i_Expr *preds = i_preds(x);
        if (preds != NULL)
        {
            e = i_new(x, X_FILTER, e, NULL);
            e->preds = preds;
        }
        if (i_is(x, "//"))
            return i_new(x, X_PATH, e, i_steps(x, 1));
        if (i_is(x, "/"))
            return i_new(x, X_PATH, e, i_steps(x, 0));
        return e;
    }
    p = i_new(x, X_PATH, NULL, NULL);
    if (i_is(x, "//"))
    {
        p->abs = 1;
        p->b = i_steps(x, 1);
    }
    else if (i_is(x, "/"))
    {
        p->abs = 1;
        if (i_stephere(x))
            p->b = i_steps(x, 0);
    }
    else
        p->b = i_steps(x, 0);
    return p;
}

static i_Expr *i_union(i_Xp *x)
{
    i_Expr *e = i_path(x);
    while (i_is(x, "|"))
        e = i_new(x, X_UNION, e, i_path(x));
    return e;
}

static i_Expr *i_unary(i_Xp *x)
{
    int neg = 0;
    i_Expr *e;
    while (i_is(x, "-"))
        neg = !neg;
    e = i_union(x);
    return neg ? i_new(x, X_NEG, e, NULL) : e;
}

static i_Expr *i_mul(i_Xp *x)
{
    i_Expr *e = i_unary(x);
    for (;;)
    {
        int op = i_is(x, "*") ? X_MUL : i_word(x, "div") ? X_DIV : i_word(x, "mod") ? X_MOD : 0;
        if (op == 0)
            return e;
        e = i_new(x, op, e, i_unary(x));
    }
}

static i_Expr *i_add(i_Xp *x)
{
    i_Expr *e = i_mul(x);
    for (;;)
    {
        int op = i_is(x, "+") ? X_ADD : i_is(x, "-") ? X_SUB : 0;
        if (op == 0)
            return e;
        e = i_new(x, op, e, i_mul(x));
    }
}

static i_Expr *i_rel(i_Xp *x)
{
    i_Expr *e = i_add(x);
    for (;;)
    {
        int op = i_is(x, "<=") ? X_LE : i_is(x, ">=") ? X_GE : i_is(x, "<") ? X_LT : i_is(x, ">") ? X_GT : 0;
        if (op == 0)
            return e;
        e = i_new(x, op, e, i_add(x));
    }
}

static i_Expr *i_equal(i_Xp *x)
{
    i_Expr *e = i_rel(x);
    for (;;)
    {
        int op = i_is(x, "!=") ? X_NE : i_is(x, "=") ? X_EQ : 0;
        if (op == 0)
            return e;
        e = i_new(x, op, e, i_rel(x));
    }
}

static i_Expr *i_and(i_Xp *x)
{
    i_Expr *e = i_equal(x);
    while (i_word(x, "and"))
        e = i_new(x, X_AND, e, i_equal(x));
    return e;
}

static i_Expr *i_or(i_Xp *x)
{
    i_Expr *e;
    if (++x->depth > 100)
        i_fail(x, "The expression goes too deep");
    e = i_and(x);
    while (i_word(x, "or"))
        e = i_new(x, X_OR, e, i_and(x));
    --x->depth;
    return e;
}

/*---------------------------------------------------------------------------*/
/* Values */

static void i_push(i_Xp *x, i_Val *v, i_Node *n)
{
    if (v->n == v->cap)
    {
        int32_t cap = v->cap > 0 ? v->cap * 2 : 8;
        i_Node **p = i_get(x, sizeof(*p) * (size_t)cap);
        if (v->n > 0)
            memcpy(p, v->v, sizeof(*p) * (size_t)v->n);
        v->v = p;
        v->cap = cap;
    }
    v->v[v->n++] = n;
}

static i_Node *i_root(i_Node *n)
{
    while (n->up != NULL)
        n = n->up;
    return n;
}

/* Every node of the tree gets its number, once in an expression */
static void i_number(i_Xp *x)
{
    i_Node *root, *n;
    uint32_t k = 0;
    if (x->numbered)
        return;
    x->numbered = 1;
    root = i_root(x->ctx);
    for (n = root; n != NULL; n = i_xml_walk(root, n))
    {
        i_Node *a;
        n->order = ++k;
        for (a = n->attr; a != NULL; a = a->next)
            a->order = ++k;
    }
}

static int i_byorder(const void *a, const void *b)
{
    uint32_t x = (*(i_Node *const *)a)->order, y = (*(i_Node *const *)b)->order;
    return x < y ? -1 : x > y;
}

/* In the document's order, each node once */
static void i_sort(i_Xp *x, i_Val *v)
{
    int32_t i, n = 0;
    int sorted = 1;
    if (v->n < 2)
        return;
    i_number(x);
    for (i = 1; i < v->n && sorted; ++i)
        sorted = v->v[i - 1]->order < v->v[i]->order;
    if (sorted)
        return;
    qsort(v->v, (size_t)v->n, sizeof(*v->v), i_byorder);
    for (i = 0; i < v->n; ++i)
        if (n == 0 || v->v[n - 1] != v->v[i])
            v->v[n++] = v->v[i];
    v->n = n;
}

/*---------------------------------------------------------------------------*/

/* A node's string: an element's is all the text in it */
static const char *i_nodestr(i_Xp *x, i_Node *n)
{
    i_Node *t;
    size_t len = 0;
    char *r;
    if (n->type != i_ELEMENT && n->type != i_DOCUMENT && n->type != i_FRAGMENT)
        return n->value != NULL ? n->value : "";
    if (n->first == NULL)
        return "";
    if (n->first == n->last && (n->first->type == i_TEXT || n->first->type == i_CDATA))
        return n->first->value;
    for (t = n; t != NULL; t = i_xml_walk(n, t))
        if (t->type == i_TEXT || t->type == i_CDATA)
            len += (size_t)t->len;
    r = i_get(x, len + 1);
    len = 0;
    for (t = n; t != NULL; t = i_xml_walk(n, t))
    {
        if (t->type == i_TEXT || t->type == i_CDATA)
        {
            memcpy(r + len, t->value, (size_t)t->len);
            len += (size_t)t->len;
        }
    }
    return r;
}

static const char *i_numstr(i_Xp *x, double d)
{
    char t[400], *p;
    if (isnan(d))
        return "NaN";
    if (isinf(d))
        return d > 0 ? "Infinity" : "-Infinity";
    if (d == 0)
        return "0";
    if (d == floor(d))
        snprintf(t, sizeof(t), "%.0f", d);
    else
    {
        /* As many digits as tell it from its neighbours, never an exponent */
        int e = (int)floor(log10(fabs(d))), digits = 14;
        do
        {
            snprintf(t, sizeof(t), "%.*f", e < digits ? digits - e : 0, d);
            for (p = t; *p != '\0'; ++p)
                if (*p == ',')
                    *p = '.';
        } while (strtod(t, NULL) != d && ++digits < 17);
        p = t + strlen(t);
        while (p > t && p[-1] == '0')
            --p;
        *p = '\0';
        if (p > t && p[-1] == '.')
            p[-1] = '\0';
    }
    return i_copy(x, t, strlen(t));
}

/* XPath's numbers: blanks, a '-', digits and a point; else NaN */
static double i_strnum(i_Xp *x, const char *s)
{
    const char *p;
    size_t n;
    s += strspn(s, " \t\r\n");
    p = s + (*s == '-');
    n = strspn(p, "0123456789");
    p += n;
    if (*p == '.')
    {
        size_t m = strspn(p + 1, "0123456789");
        p += 1 + m;
        n += m;
    }
    if (n == 0 || p[strspn(p, " \t\r\n")] != '\0')
        return NAN;
    return strtod(i_copy(x, s, (size_t)(p - s)), NULL);
}

static const char *i_tostr(i_Xp *x, const i_Val *v)
{
    switch (v->k)
    {
    case V_NODES:
        return v->n > 0 ? i_nodestr(x, v->v[0]) : "";
    case V_NUM:
        return i_numstr(x, v->num);
    case V_BOOL:
        return v->num != 0 ? "true" : "false";
    default:
        return v->s;
    }
}

static double i_tonum(i_Xp *x, const i_Val *v)
{
    return v->k == V_NUM || v->k == V_BOOL ? v->num : i_strnum(x, i_tostr(x, v));
}

static int i_tobool(const i_Val *v)
{
    switch (v->k)
    {
    case V_NODES:
        return v->n > 0;
    case V_STR:
        return v->s[0] != '\0';
    default:
        return v->num != 0 && !isnan(v->num);
    }
}

static i_Val i_vnum(double d)
{
    i_Val v = {0};
    v.k = V_NUM;
    v.num = d;
    return v;
}

static i_Val i_vbool(int b)
{
    i_Val v = {0};
    v.k = V_BOOL;
    v.num = b != 0;
    return v;
}

static i_Val i_vstr(const char *s)
{
    i_Val v = {0};
    v.k = V_STR;
    v.s = s;
    return v;
}

/*---------------------------------------------------------------------------*/
/* Working it out */

static i_Val i_eval(i_Xp *x, const i_Expr *e, const i_Ctx *c);

static int i_passes(const i_Expr *s, const i_Node *n)
{
    if (n->type == i_PI && strcmp(n->name, "xml") == 0)
        return 0; /* (the declaration is no node here) */
    switch (s->test)
    {
    case T_NODE:
        return n->type != i_DOCTYPE;
    case T_TEXT:
        return n->type == i_TEXT || n->type == i_CDATA;
    case T_COMMENT:
        return n->type == i_COMMENT;
    case T_PI:
        return n->type == i_PI && (s->s == NULL || strcmp(s->s, n->name) == 0);
    default:
        if (n->type != (s->axis == A_ATTRIBUTE ? i_ATTRIBUTE : i_ELEMENT))
            return 0;
        if (s->ns != NULL && strcmp(s->ns, n->ns) != 0)
            return 0;
        return strcmp(s->s, "*") == 0 || strcmp(s->s, i_xml_base(n->name)) == 0;
    }
}

/* The nodes of preds left: each looks at a node's place in what the one before left */
static void i_filter(i_Xp *x, const i_Expr *preds, i_Val *v)
{
    for (; preds != NULL; preds = preds->next)
    {
        int32_t i, n = 0;
        for (i = 0; i < v->n; ++i)
        {
            i_Ctx c;
            i_Val r;
            c.n = v->v[i];
            c.pos = i + 1;
            c.size = v->n;
            r = i_eval(x, preds->a, &c);
            if (r.k == V_NUM ? r.num == c.pos : i_tobool(&r))
                v->v[n++] = v->v[i];
        }
        v->n = n;
    }
}

static void i_take(i_Xp *x, const i_Expr *s, i_Val *v, i_Node *n)
{
    if (i_passes(s, n))
        i_push(x, v, n);
}

/* The nodes before n in the document that are not around it, the nearest first */
static void i_before(i_Xp *x, const i_Expr *s, i_Val *v, i_Node *n)
{
    for (; n != NULL; n = n->up)
    {
        i_Node *p;
        for (p = n->prev; p != NULL; p = p->prev)
        {
            i_Node *q = p;
            while (q->last != NULL)
                q = q->last;
            for (;;)
            {
                i_take(x, s, v, q);
                if (q == p)
                    break;
                if (q->prev != NULL)
                {
                    q = q->prev;
                    while (q->last != NULL)
                        q = q->last;
                }
                else
                    q = q->up;
            }
        }
    }
}

static void i_axis(i_Xp *x, const i_Expr *s, i_Node *n, i_Val *v)
{
    i_Node *p;
    int isattr = n->type == i_ATTRIBUTE;
    switch (s->axis)
    {
    case A_CHILD:
        for (p = n->first; p != NULL; p = p->next)
            i_take(x, s, v, p);
        break;
    case A_DESCENDANTSELF:
        i_take(x, s, v, n);
        /* fall through */
    case A_DESCENDANT:
        for (p = isattr ? NULL : i_xml_walk(n, n); p != NULL; p = i_xml_walk(n, p))
            i_take(x, s, v, p);
        break;
    case A_PARENT:
        if (n->up != NULL)
            i_take(x, s, v, n->up);
        break;
    case A_SELF:
        i_take(x, s, v, n);
        break;
    case A_ANCESTORSELF:
        i_take(x, s, v, n);
        /* fall through */
    case A_ANCESTOR:
        for (p = n->up; p != NULL; p = p->up)
            i_take(x, s, v, p);
        break;
    case A_FOLLOWINGSIB:
        for (p = isattr ? NULL : n->next; p != NULL; p = p->next)
            i_take(x, s, v, p);
        break;
    case A_PRECEDINGSIB:
        for (p = isattr ? NULL : n->prev; p != NULL; p = p->prev)
            i_take(x, s, v, p);
        break;
    case A_FOLLOWING:
        if (isattr)
        {
            n = n->up;
            for (p = i_xml_walk(n, n); p != NULL; p = i_xml_walk(n, p))
                i_take(x, s, v, p);
        }
        for (; n != NULL; n = n->up)
        {
            for (p = n->next; p != NULL; p = p->next)
            {
                i_Node *q;
                for (q = p; q != NULL; q = i_xml_walk(p, q))
                    i_take(x, s, v, q);
            }
        }
        break;
    case A_PRECEDING:
        i_before(x, s, v, isattr ? n->up : n);
        break;
    case A_ATTRIBUTE:
        for (p = n->attr; p != NULL; p = p->next)
            if (!i_xml_isns(p->name))
                i_take(x, s, v, p);
        break;
    }
}

static i_Val i_walkpath(i_Xp *x, const i_Expr *e, const i_Ctx *c)
{
    i_Val now = {0};
    const i_Expr *s;
    if (e->a != NULL)
    {
        now = i_eval(x, e->a, c);
        if (now.k != V_NODES)
            i_fail(x, "Before a '/' goes what gives nodes");
    }
    else
        i_push(x, &now, e->abs ? i_root(c->n) : c->n);
    for (s = e->b; s != NULL; s = s->next)
    {
        i_Val to = {0};
        int32_t i, k;
        int back = s->axis == A_ANCESTOR || s->axis == A_ANCESTORSELF || s->axis == A_PRECEDING || s->axis == A_PRECEDINGSIB;
        for (i = 0; i < now.n; ++i)
        {
            i_Val part = {0};
            if (s->preds == NULL && !back)
            {
                i_axis(x, s, now.v[i], &to);
                continue;
            }
            i_axis(x, s, now.v[i], &part);
            i_filter(x, s->preds, &part);
            for (k = 0; k < part.n; ++k)
                i_push(x, &to, part.v[back ? part.n - 1 - k : k]);
        }
        if (now.n > 1)
            i_sort(x, &to);
        now = to;
    }
    return now;
}

/*---------------------------------------------------------------------------*/

static int i_numcmp(int op, double a, double b)
{
    switch (op)
    {
    case X_EQ:
        return a == b;
    case X_NE:
        return a != b;
    case X_LT:
        return a < b;
    case X_LE:
        return a <= b;
    case X_GT:
        return a > b;
    default:
        return a >= b;
    }
}

/* Two values that are no nodes */
static int i_cmp2(i_Xp *x, int op, const i_Val *a, const i_Val *b)
{
    if (op == X_EQ || op == X_NE)
    {
        if (a->k == V_BOOL || b->k == V_BOOL)
            return (i_tobool(a) == i_tobool(b)) == (op == X_EQ);
        if (a->k == V_STR && b->k == V_STR)
            return (strcmp(a->s, b->s) == 0) == (op == X_EQ);
    }
    return i_numcmp(op, i_tonum(x, a), i_tonum(x, b));
}

/* Nodes compare by any of them for which it holds */
static int i_compare(i_Xp *x, int op, const i_Val *a, const i_Val *b)
{
    int32_t i, k;
    if (a->k == V_NODES && b->k == V_NODES)
    {
        for (i = 0; i < a->n; ++i)
        {
            i_Val s = i_vstr(i_nodestr(x, a->v[i]));
            for (k = 0; k < b->n; ++k)
            {
                i_Val t = i_vstr(i_nodestr(x, b->v[k]));
                if (i_cmp2(x, op, &s, &t))
                    return 1;
            }
        }
        return 0;
    }
    if (a->k == V_NODES || b->k == V_NODES)
    {
        const i_Val *n = a->k == V_NODES ? a : b, *o = a->k == V_NODES ? b : a;
        if (o->k == V_BOOL)
        {
            i_Val t = i_vbool(i_tobool(n));
            return n == a ? i_cmp2(x, op, &t, o) : i_cmp2(x, op, o, &t);
        }
        for (i = 0; i < n->n; ++i)
        {
            i_Val t = i_vstr(i_nodestr(x, n->v[i]));
            if (n == a ? i_cmp2(x, op, &t, o) : i_cmp2(x, op, o, &t))
                return 1;
        }
        return 0;
    }
    return i_cmp2(x, op, a, b);
}

/*---------------------------------------------------------------------------*/

static int32_t i_chars(const char *s)
{
    return i_nchars(s, (int32_t)strlen(s));
}

/* Characters from a up to b (from 0) */
static const char *i_part(i_Xp *x, const char *s, double a, double b)
{
    const char *from = NULL, *p = s;
    double k = 0;
    for (; *p != '\0' && k < b; k += 1)
    {
        uint32_t c;
        if (from == NULL && k >= a)
            from = p;
        p += i_decode(p, &c);
    }
    return from != NULL ? i_copy(x, from, (size_t)(p - from)) : "";
}

static i_Val i_call(i_Xp *x, const i_Expr *e, const i_Ctx *c)
{
    static const struct
    {
        const char *name;
        int min;
        int max;
    } fns[] = {{"last", 0, 0},          {"position", 0, 0},         {"count", 1, 1},           {"local-name", 0, 1},      {"namespace-uri", 0, 1},
               {"name", 0, 1},          {"string", 0, 1},           {"concat", 2, 999},        {"starts-with", 2, 2},     {"contains", 2, 2},
               {"substring-before", 2, 2}, {"substring-after", 2, 2}, {"substring", 2, 3},     {"string-length", 0, 1},   {"normalize-space", 0, 1},
               {"translate", 3, 3},     {"boolean", 1, 1},          {"not", 1, 1},             {"true", 0, 0},            {"false", 0, 0},
               {"number", 0, 1},        {"sum", 1, 1},              {"floor", 1, 1},           {"ceiling", 1, 1},         {"round", 1, 1},
               {"lang", 1, 1},          {NULL, 0, 0}};
    const i_Expr *a;
    i_Val v[3] = {{0}};
    const char *s, *t;
    int f, n = 0;
    for (f = 0; fns[f].name != NULL && strcmp(fns[f].name, e->s) != 0; ++f)
        ;
    if (fns[f].name == NULL)
        i_fail(x, "Unknown method: %s()", e->s);
    for (a = e->a; a != NULL; a = a->next)
        ++n;
    if (n < fns[f].min || n > fns[f].max)
        i_fail(x, "%s() takes %d%s argument%s", e->s, fns[f].min, fns[f].max > fns[f].min ? " or more" : "", fns[f].min == 1 ? "" : "s");
    if (f == 7)
    {
        size_t len = 0, k;
        const char **parts = i_get(x, sizeof(*parts) * (size_t)n);
        char *r;
        n = 0;
        for (a = e->a; a != NULL; a = a->next)
        {
            i_Val p = i_eval(x, a->a, c);
            parts[n] = i_tostr(x, &p);
            len += strlen(parts[n++]);
        }
        r = i_get(x, len + 1);
        len = 0;
        for (f = 0; f < n; ++f)
        {
            k = strlen(parts[f]);
            memcpy(r + len, parts[f], k);
            len += k;
        }
        return i_vstr(r);
    }
    n = 0;
    for (a = e->a; a != NULL; a = a->next)
        v[n++] = i_eval(x, a->a, c);
    if (n == 0)
    {
        /* (without an argument: the node itself) */
        i_push(x, &v[0], c->n);
    }
    if (f == 2 || f == 21 || (f >= 3 && f <= 5))
    {
        if (v[0].k != V_NODES)
            i_fail(x, "%s() takes nodes", e->s);
    }
    switch (f)
    {
    case 0:
        return i_vnum(c->size);
    case 1:
        return i_vnum(c->pos);
    case 2:
        return i_vnum(v[0].n);
    case 3:
    case 4:
    case 5:
    {
        const i_Node *nd = v[0].n > 0 ? v[0].v[0] : NULL;
        if (nd == NULL || (nd->type != i_ELEMENT && nd->type != i_ATTRIBUTE && nd->type != i_PI))
            return i_vstr("");
        return i_vstr(f == 3 ? i_xml_base(nd->name) : f == 4 ? nd->ns : nd->name);
    }
    case 6:
        return i_vstr(i_tostr(x, &v[0]));
    case 8:
        s = i_tostr(x, &v[0]);
        t = i_tostr(x, &v[1]);
        return i_vbool(strncmp(s, t, strlen(t)) == 0);
    case 9:
        return i_vbool(strstr(i_tostr(x, &v[0]), i_tostr(x, &v[1])) != NULL);
    case 10:
        s = i_tostr(x, &v[0]);
        t = strstr(s, i_tostr(x, &v[1]));
        return i_vstr(t != NULL ? i_copy(x, s, (size_t)(t - s)) : "");
    case 11:
    {
        const char *w = i_tostr(x, &v[1]);
        t = strstr(i_tostr(x, &v[0]), w);
        return i_vstr(t != NULL ? t + strlen(w) : "");
    }
    case 12:
    {
        double from = floor(i_tonum(x, &v[1]) + 0.5), to = INFINITY;
        if (n == 3)
            to = from + floor(i_tonum(x, &v[2]) + 0.5);
        return i_vstr(isnan(from) || isnan(to) ? "" : i_part(x, i_tostr(x, &v[0]), from - 1, to - 1));
    }
    case 13:
        return i_vnum(i_chars(i_tostr(x, &v[0])));
    case 14:
    {
        char *r, *p;
        s = i_tostr(x, &v[0]);
        p = r = i_get(x, strlen(s) + 1);
        while (*(s += strspn(s, " \t\r\n")) != '\0')
        {
            size_t k = strcspn(s, " \t\r\n");
            if (p > r)
                *p++ = ' ';
            memcpy(p, s, k);
            p += k;
            s += k;
        }
        return i_vstr(r);
    }
    case 15:
    {
        const char *from = i_tostr(x, &v[1]), *to = i_tostr(x, &v[2]);
        char *r, *p;
        s = i_tostr(x, &v[0]);
        p = r = i_get(x, strlen(s) * 4 + 1);
        while (*s != '\0')
        {
            const char *g = from, *h = to;
            uint32_t ch, k, w = 0;
            int len = i_decode(s, &ch);
            while (*g != '\0')
            {
                g += i_decode(g, &k);
                if (*h != '\0')
                    h += i_decode(h, &w);
                else
                    w = 0;
                if (k == ch)
                {
                    ch = w; /* 0: it goes */
                    break;
                }
            }
            if (ch != 0)
                p += i_encode(ch, p);
            s += len;
        }
        return i_vstr(r);
    }
    case 16:
        return i_vbool(i_tobool(&v[0]));
    case 17:
        return i_vbool(!i_tobool(&v[0]));
    case 18:
        return i_vbool(1);
    case 19:
        return i_vbool(0);
    case 20:
        return i_vnum(i_tonum(x, &v[0]));
    case 21:
    {
        double d = 0;
        int32_t i;
        for (i = 0; i < v[0].n; ++i)
            d += i_strnum(x, i_nodestr(x, v[0].v[i]));
        return i_vnum(d);
    }
    case 22:
        return i_vnum(floor(i_tonum(x, &v[0])));
    case 23:
        return i_vnum(ceil(i_tonum(x, &v[0])));
    case 24:
        return i_vnum(floor(i_tonum(x, &v[0]) + 0.5));
    default:
    {
        const i_Node *nd, *at;
        size_t k;
        s = i_tostr(x, &v[0]);
        k = strlen(s);
        for (nd = c->n; nd != NULL; nd = nd->up)
        {
            for (at = nd->attr; at != NULL; at = at->next)
            {
                if (strcmp(at->name, "xml:lang") == 0)
                {
                    char head[40];
                    snprintf(head, sizeof(head), "%.*s", (int)k, at->value);
                    return i_vbool(gx_ieq(head, s) && (at->value[k] == '\0' || at->value[k] == '-'));
                }
            }
        }
        return i_vbool(0);
    }
    }
}

/*---------------------------------------------------------------------------*/

static i_Val i_eval(i_Xp *x, const i_Expr *e, const i_Ctx *c)
{
    i_Val a, b;
    double p, q;
    switch (e->op)
    {
    case X_NUM:
        return i_vnum(e->num);
    case X_STR:
        return i_vstr(e->s);
    case X_CALL:
        return i_call(x, e, c);
    case X_PATH:
        return i_walkpath(x, e, c);
    case X_FILTER:
        a = i_eval(x, e->a, c);
        if (a.k != V_NODES)
            i_fail(x, "A '[' goes after what gives nodes");
        i_filter(x, e->preds, &a);
        return a;
    case X_OR:
        a = i_eval(x, e->a, c);
        if (i_tobool(&a))
            return i_vbool(1);
        b = i_eval(x, e->b, c);
        return i_vbool(i_tobool(&b));
    case X_AND:
        a = i_eval(x, e->a, c);
        if (!i_tobool(&a))
            return i_vbool(0);
        b = i_eval(x, e->b, c);
        return i_vbool(i_tobool(&b));
    case X_NEG:
        a = i_eval(x, e->a, c);
        return i_vnum(-i_tonum(x, &a));
    default:
        break;
    }
    a = i_eval(x, e->a, c);
    b = i_eval(x, e->b, c);
    if (e->op == X_UNION)
    {
        int32_t i;
        if (a.k != V_NODES || b.k != V_NODES)
            i_fail(x, "A '|' goes between what gives nodes");
        for (i = 0; i < b.n; ++i)
            i_push(x, &a, b.v[i]);
        i_sort(x, &a);
        return a;
    }
    if (e->op >= X_EQ && e->op <= X_GE)
        return i_vbool(i_compare(x, e->op, &a, &b));
    p = i_tonum(x, &a);
    q = i_tonum(x, &b);
    switch (e->op)
    {
    case X_ADD:
        return i_vnum(p + q);
    case X_SUB:
        return i_vnum(p - q);
    case X_MUL:
        return i_vnum(p * q);
    case X_DIV:
        return i_vnum(p / q);
    default:
        return i_vnum(fmod(p, q));
    }
}

/*---------------------------------------------------------------------------*/

int i_xpath(i_Node *ctx, const char *expr, const char *namespaces, i_Node ***out, int32_t *count, char *err, size_t errsize)
{
    i_Xp *x = calloc(1, sizeof(*x)); /* (not on the stack: longjmp) */
    int ok = 0;
    *out = NULL;
    *count = 0;
    if (x == NULL)
        gx_err(7);
    x->err = err;
    x->errsize = errsize;
    x->expr = x->p = expr;
    x->namespaces = namespaces;
    x->ctx = ctx;
    if (setjmp(x->jb) == 0)
    {
        i_Expr *e = i_or(x);
        i_Ctx c;
        i_Val v;
        i_space(x);
        if (*x->p != '\0')
            i_fail(x, "The expression ends before: %.60s", x->p);
        c.n = ctx;
        c.pos = c.size = 1;
        v = i_eval(x, e, &c);
        if (v.k != V_NODES)
            i_fail(x, "Expression must evaluate to a node-set: %.100s", expr);
        if (v.n > 0)
        {
            *out = malloc(sizeof(**out) * (size_t)v.n);
            if (*out == NULL)
                i_fail(x, "out of memory");
            memcpy(*out, v.v, sizeof(**out) * (size_t)v.n);
        }
        *count = v.n;
        ok = 1;
    }
    while (x->mem != NULL)
    {
        i_Mem *m = x->mem;
        x->mem = m->next;
        free(m);
    }
    free(x);
    return ok;
}
