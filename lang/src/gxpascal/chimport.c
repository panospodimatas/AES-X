/*
 * AES Everywhere
 * gxPascal: a C header as a Pascal unit
 *
 * Clang's JSON is read as it comes: the translation unit's declarations one
 * by one, each kept when it is the header's (or in its folder) and dropped
 * otherwise, as <windows.h> alone is 300 MB of it. Where a declaration is
 * comes from its "loc": a "file" there (and in a range's) is written only
 * when it changes, so the file is followed through every node in order
 * ("includedFrom" aside). Types come as C's spelling ("int (*)(const char *)",
 * "struct point *", "char[16]"), parsed back into a tree.
 */

#include "chimport.h"
#include "dfm.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/*===========================================================================*/
/* JSON, as it comes */

typedef struct _jnode_t JNode;
struct _jnode_t
{
    char k; /* 'o' object, 'a' array, 's' string, 'n' number, 't' true, 'f' false, 'z' null */
    char *s;
    char **keys;
    JNode **items;
    int n;
    int cap;
};

typedef struct _jread_t JRead;
struct _jread_t
{
    FPtr_chimport_read read;
    void *ctx;
    char buf[65536];
    size_t pos;
    size_t len;
    int eof;
};

static int i_jpeek(JRead *r)
{
    if (r->pos >= r->len)
    {
        if (r->eof)
            return -1;
        r->len = r->read(r->ctx, r->buf, sizeof(r->buf));
        r->pos = 0;
        if (r->len == 0)
        {
            r->eof = 1;
            return -1;
        }
    }
    return (unsigned char)r->buf[r->pos];
}

static int i_jnext(JRead *r)
{
    int c = i_jpeek(r);
    if (c >= 0)
        r->pos++;
    return c;
}

static int i_jws(JRead *r)
{
    int c;
    while ((c = i_jpeek(r)) == ' ' || c == '\t' || c == '\r' || c == '\n')
        r->pos++;
    return c;
}

static void i_jfree(JNode *j)
{
    int i;
    if (j == NULL)
        return;
    free(j->s);
    for (i = 0; i < j->n; ++i)
    {
        if (j->keys != NULL)
            free(j->keys[i]);
        i_jfree(j->items[i]);
    }
    free(j->keys);
    free(j->items);
    free(j);
}

static void i_jadd(JNode *j, char *key, JNode *item)
{
    if (j->n == j->cap)
    {
        j->cap = j->cap == 0 ? 8 : j->cap * 2;
        j->items = realloc(j->items, sizeof(JNode *) * (size_t)j->cap);
        if (j->k == 'o')
            j->keys = realloc(j->keys, sizeof(char *) * (size_t)j->cap);
    }
    if (j->k == 'o')
        j->keys[j->n] = key;
    j->items[j->n++] = item;
}

/* A string after its '"' */
static char *i_jstring(JRead *r)
{
    DBuf b = {NULL, 0, 0};
    for (;;)
    {
        int c = i_jnext(r);
        if (c < 0 || c == '"')
            break;
        if (c == '\\')
        {
            int e = i_jnext(r);
            char ch;
            switch (e)
            {
            case 'n':
                ch = '\n';
                break;
            case 't':
                ch = '\t';
                break;
            case 'r':
                ch = '\r';
                break;
            case 'b':
                ch = '\b';
                break;
            case 'f':
                ch = '\f';
                break;
            case 'u':
            {
                unsigned u = 0;
                int k;
                char e8[4];
                for (k = 0; k < 4; ++k)
                {
                    int h = i_jnext(r);
                    u = u * 16 + (unsigned)(h <= '9' ? h - '0' : (h | 32) - 'a' + 10);
                }
                if (u < 0x80)
                {
                    ch = (char)u;
                    dbuf_addn(&b, &ch, 1);
                }
                else if (u < 0x800)
                {
                    e8[0] = (char)(0xC0 | (u >> 6));
                    e8[1] = (char)(0x80 | (u & 0x3F));
                    dbuf_addn(&b, e8, 2);
                }
                else
                {
                    e8[0] = (char)(0xE0 | (u >> 12));
                    e8[1] = (char)(0x80 | ((u >> 6) & 0x3F));
                    e8[2] = (char)(0x80 | (u & 0x3F));
                    dbuf_addn(&b, e8, 3);
                }
                continue;
            }
            default:
                ch = (char)e;
                break;
            }
            dbuf_addn(&b, &ch, 1);
        }
        else
        {
            char ch = (char)c;
            dbuf_addn(&b, &ch, 1);
        }
    }
    return dbuf_take(&b);
}

static JNode *i_jvalue(JRead *r)
{
    JNode *j = calloc(1, sizeof(JNode));
    int c = i_jws(r);
    if (c == '{')
    {
        j->k = 'o';
        r->pos++;
        for (;;)
        {
            char *key;
            c = i_jws(r);
            if (c == '}' || c < 0)
            {
                i_jnext(r);
                break;
            }
            if (c == ',')
            {
                r->pos++;
                continue;
            }
            if (c != '"')
            {
                i_jnext(r);
                continue;
            }
            r->pos++;
            key = i_jstring(r);
            if (i_jws(r) == ':')
                r->pos++;
            i_jadd(j, key, i_jvalue(r));
        }
    }
    else if (c == '[')
    {
        j->k = 'a';
        r->pos++;
        for (;;)
        {
            c = i_jws(r);
            if (c == ']' || c < 0)
            {
                i_jnext(r);
                break;
            }
            if (c == ',')
            {
                r->pos++;
                continue;
            }
            i_jadd(j, NULL, i_jvalue(r));
        }
    }
    else if (c == '"')
    {
        r->pos++;
        j->k = 's';
        j->s = i_jstring(r);
    }
    else if (c == 't' || c == 'f' || c == 'n')
    {
        j->k = c == 'n' ? 'z' : (char)c;
        while ((c = i_jpeek(r)) >= 'a' && c <= 'z')
            r->pos++;
    }
    else
    {
        DBuf b = {NULL, 0, 0};
        j->k = 'n';
        while ((c = i_jpeek(r)) == '-' || c == '+' || c == '.' || c == 'e' || c == 'E' || (c >= '0' && c <= '9'))
        {
            char ch = (char)c;
            dbuf_addn(&b, &ch, 1);
            r->pos++;
        }
        j->s = dbuf_take(&b);
    }
    return j;
}

static const JNode *i_jget(const JNode *j, const char *key)
{
    int i;
    for (i = 0; j != NULL && j->k == 'o' && i < j->n; ++i)
    {
        if (strcmp(j->keys[i], key) == 0)
            return j->items[i];
    }
    return NULL;
}

static const char *i_jstr(const JNode *j, const char *key)
{
    const JNode *v = i_jget(j, key);
    return v != NULL && (v->k == 's' || v->k == 'n') ? v->s : NULL;
}

static int i_jtrue(const JNode *j, const char *key)
{
    const JNode *v = i_jget(j, key);
    return v != NULL && v->k == 't';
}

/* type.qualType */
static const char *i_jtype(const JNode *j)
{
    return i_jstr(i_jget(j, "type"), "qualType");
}

/*===========================================================================*/

typedef struct _slist_t SList;
struct _slist_t
{
    char **p;
    int n;
    int cap;
};

static void i_add(SList *l, char *s)
{
    if (l->n == l->cap)
    {
        l->cap = l->cap == 0 ? 16 : l->cap * 2;
        l->p = realloc(l->p, sizeof(char *) * (size_t)l->cap);
    }
    l->p[l->n++] = s;
}

static void i_free(SList *l)
{
    int i;
    for (i = 0; i < l->n; ++i)
        free(l->p[i]);
    free(l->p);
    l->p = NULL;
    l->n = 0;
    l->cap = 0;
}

static int i_find(const SList *l, const char *s)
{
    int i;
    for (i = 0; i < l->n; ++i)
    {
        if (dfm_eq(l->p[i], s))
            return i;
    }
    return -1;
}

/* A declaration kept: the header's */
typedef struct _cdecl_t CDecl;
struct _cdecl_t
{
    JNode *j;
    char *name; /* a record's or an enum's given it by a typedef of it */
    int emitted;
};

struct _chimport_t
{
    char *header;
    char *dir; /* its folder, '/' and lower case */
    CDecl *decls;
    int ndecls;
    int cdecls;
    SList defnames;  /* #define constants: their names */
    SList defvalues; /* and their Pascal values */
    SList notes;
    SList used;     /* names the unit gives (case aside) */
    SList ptrs;     /* the pointer types it declares: "PFoo = ^Foo;" */
    SList ptrnames; /* their names */
    SList mapkeys;  /* C's names ("s:tag", "e:tag", "t:typedef") */
    SList mapnames; /* and the Pascal names the unit gave them */
    DBuf types;
    DBuf consts;
    DBuf routines;
    char *unit;
    int nskipped;  /* static or inline functions */
    int nmacros;   /* #defines that are not constants */
    int nunnamed;
};

/*---------------------------------------------------------------------------*/

static void i_note(CHImport *im, const char *fmt, ...)
{
    char text[600];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    if (i_find(&im->notes, text) < 0)
        i_add(&im->notes, dfm_strdup(text));
}

/*---------------------------------------------------------------------------*/

/* A path as compared: '/' and lower case */
static char *i_norm(const char *path)
{
    char *p = dfm_strdup(path), *c;
    for (c = p; *c != '\0'; ++c)
    {
        if (*c == '\\')
            *c = '/';
        else if (*c >= 'A' && *c <= 'Z')
            *c = (char)(*c + 32);
    }
    return p;
}

/*---------------------------------------------------------------------------*/

CHImport *chimport_create(const char *header)
{
    CHImport *im = calloc(1, sizeof(CHImport));
    char *slash;
    im->header = dfm_strdup(header);
    im->dir = i_norm(header);
    slash = strrchr(im->dir, '/');
    if (slash != NULL)
        slash[1] = '\0';
    else
        im->dir[0] = '\0';
    return im;
}

/*---------------------------------------------------------------------------*/

void chimport_destroy(CHImport **im)
{
    int i;
    if (im == NULL || *im == NULL)
        return;
    free((*im)->header);
    free((*im)->dir);
    for (i = 0; i < (*im)->ndecls; ++i)
    {
        i_jfree((*im)->decls[i].j);
        free((*im)->decls[i].name);
    }
    free((*im)->decls);
    i_free(&(*im)->defnames);
    i_free(&(*im)->defvalues);
    i_free(&(*im)->notes);
    i_free(&(*im)->used);
    i_free(&(*im)->ptrs);
    i_free(&(*im)->ptrnames);
    i_free(&(*im)->mapkeys);
    i_free(&(*im)->mapnames);
    dbuf_free(&(*im)->types);
    dbuf_free(&(*im)->consts);
    dbuf_free(&(*im)->routines);
    free((*im)->unit);
    free(*im);
    *im = NULL;
}

/*---------------------------------------------------------------------------*/

/* Clang's current file through a node, in order; *declfile: the file once its "loc" is read */
static void i_follow(const JNode *j, char **cur, int included, char **declfile)
{
    int i;
    if (j == NULL)
        return;
    if (j->k == 'o')
    {
        for (i = 0; i < j->n; ++i)
        {
            const char *key = j->keys[i];
            const JNode *v = j->items[i];
            if (strcmp(key, "file") == 0 && v->k == 's' && !included)
            {
                free(*cur);
                *cur = dfm_strdup(v->s);
            }
            else if (strcmp(key, "includedFrom") == 0)
                i_follow(v, cur, 1, NULL);
            else
                i_follow(v, cur, included, NULL);
            if (declfile != NULL && strcmp(key, "loc") == 0)
                *declfile = *cur != NULL ? dfm_strdup(*cur) : NULL;
        }
    }
    else if (j->k == 'a')
    {
        for (i = 0; i < j->n; ++i)
            i_follow(j->items[i], cur, included, NULL);
    }
}

/*---------------------------------------------------------------------------*/

void chimport_ast(CHImport *im, FPtr_chimport_read read, void *ctx)
{
    JRead *r = calloc(1, sizeof(JRead));
    char *cur = NULL;
    int c;
    r->read = read;
    r->ctx = ctx;
    /* The translation unit: its keys up to "inner", then its declarations one by one */
    if (i_jws(r) != '{')
    {
        i_note(im, "clang wrote no syntax tree (the header has errors?)");
        free(r);
        return;
    }
    r->pos++;
    for (;;)
    {
        char *key;
        c = i_jws(r);
        if (c < 0 || c == '}')
            break;
        if (c == ',')
        {
            r->pos++;
            continue;
        }
        if (c != '"')
        {
            r->pos++;
            continue;
        }
        r->pos++;
        key = i_jstring(r);
        if (i_jws(r) == ':')
            r->pos++;
        if (strcmp(key, "inner") == 0 && i_jws(r) == '[')
        {
            r->pos++;
            for (;;)
            {
                JNode *d;
                char *file = NULL;
                c = i_jws(r);
                if (c < 0 || c == ']')
                {
                    i_jnext(r);
                    break;
                }
                if (c == ',')
                {
                    r->pos++;
                    continue;
                }
                d = i_jvalue(r);
                i_follow(d, &cur, 0, &file);
                if (file != NULL && !i_jtrue(d, "isImplicit"))
                {
                    char *nf = i_norm(file);
                    if (strncmp(nf, im->dir, strlen(im->dir)) == 0)
                    {
                        if (im->ndecls == im->cdecls)
                        {
                            im->cdecls = im->cdecls == 0 ? 64 : im->cdecls * 2;
                            im->decls = realloc(im->decls, sizeof(CDecl) * (size_t)im->cdecls);
                        }
                        im->decls[im->ndecls].j = d;
                        im->decls[im->ndecls].name = NULL;
                        im->decls[im->ndecls].emitted = 0;
                        im->ndecls++;
                        d = NULL;
                    }
                    free(nf);
                }
                free(file);
                i_jfree(d);
            }
        }
        else
        {
            i_jfree(i_jvalue(r));
        }
        free(key);
    }
    free(cur);
    free(r);
}

/*===========================================================================*/
/* C's types, as clang spells them */

typedef struct _ctype_t CType;
struct _ctype_t
{
    char k;     /* 'b' base, 'p' pointer, 'a' array, 'f' function */
    char *name; /* 'b': "unsigned int", "struct point", "size_t" */
    int len;    /* 'a': its length, -1 for [] */
    CType *of;  /* 'p', 'a': what; 'f': what it returns */
    CType **params;
    int nparams;
    int variadic;
};

static void i_tfree(CType *t)
{
    int i;
    if (t == NULL)
        return;
    free(t->name);
    i_tfree(t->of);
    for (i = 0; i < t->nparams; ++i)
        i_tfree(t->params[i]);
    free(t->params);
    free(t);
}

static CType *i_tnew(char k, CType *of)
{
    CType *t = calloc(1, sizeof(CType));
    t->k = k;
    t->of = of;
    return t;
}

typedef struct _tscan_t TScan;
struct _tscan_t
{
    const char *p;
    const char *end;
};

static void i_tws(TScan *s)
{
    while (s->p < s->end && (*s->p == ' ' || *s->p == '\t'))
        s->p++;
}

static int i_tid(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

static CType *i_tparse(const char *p, const char *end);

/* The specifiers: words up to *, (, [ or the end; qualifiers left out, "struct x" kept together */
static CType *i_tspecs(TScan *s)
{
    DBuf b = {NULL, 0, 0};
    CType *t;
    for (;;)
    {
        const char *w;
        size_t n;
        i_tws(s);
        if (s->p >= s->end || !i_tid(*s->p))
            break;
        w = s->p;
        while (s->p < s->end && i_tid(*s->p))
            s->p++;
        n = (size_t)(s->p - w);
        if ((n == 5 && strncmp(w, "const", 5) == 0) || (n == 8 && strncmp(w, "volatile", 8) == 0) || (n == 8 && strncmp(w, "restrict", 8) == 0) ||
            (n == 10 && strncmp(w, "__restrict", 10) == 0) || (n == 8 && strncmp(w, "_Nonnull", 8) == 0) || (n == 9 && strncmp(w, "_Nullable", 9) == 0) ||
            (n == 6 && strncmp(w, "extern", 6) == 0))
            continue;
        if (b.len > 0)
            dbuf_add(&b, " ");
        dbuf_addn(&b, w, n);
        /* "struct point (unnamed at ...)": clang's name of an unnamed one, to its ')' */
        i_tws(s);
        if (s->p < s->end && *s->p == '(' && (s->end - s->p > 9) && (strncmp(s->p, "(unnamed", 8) == 0 || strncmp(s->p, "(anonymous", 10) == 0))
        {
            const char *e = s->p;
            int depth = 0;
            while (e < s->end)
            {
                if (*e == '(')
                    depth++;
                else if (*e == ')' && --depth == 0)
                    break;
                e++;
            }
            dbuf_addn(&b, " ", 1);
            dbuf_addn(&b, s->p, (size_t)(e + 1 - s->p));
            s->p = e < s->end ? e + 1 : e;
        }
    }
    t = i_tnew('b', NULL);
    t->name = dbuf_take(&b);
    return t;
}

/* The end of the bracket that starts at p ( or [ */
static const char *i_tclose(const char *p, const char *end)
{
    int depth = 0;
    for (; p < end; ++p)
    {
        if (*p == '(' || *p == '[')
            depth++;
        else if ((*p == ')' || *p == ']') && --depth == 0)
            return p;
    }
    return end;
}

/* An abstract declarator over t: * first, then [n] and (params) from the last, then a (group) inside */
static CType *i_tdecl(TScan *s, CType *t)
{
    const char *gs = NULL, *ge = NULL;
    const char *sfx[32];
    int nsfx = 0, i;
    for (;;)
    {
        i_tws(s);
        if (s->p < s->end && *s->p == '*')
        {
            s->p++;
            t = i_tnew('p', t);
            /* const after it */
            for (;;)
            {
                i_tws(s);
                if (s->end - s->p >= 5 && strncmp(s->p, "const", 5) == 0 && !i_tid(s->p[5]))
                    s->p += 5;
                else if (s->end - s->p >= 8 && (strncmp(s->p, "volatile", 8) == 0 || strncmp(s->p, "restrict", 8) == 0) && !i_tid(s->p[8]))
                    s->p += 8;
                else if (s->end - s->p >= 10 && strncmp(s->p, "__restrict", 10) == 0)
                    s->p += 10;
                else
                    break;
            }
            continue;
        }
        break;
    }
    i_tws(s);
    if (s->p < s->end && *s->p == '(')
    {
        const char *q = s->p + 1;
        while (q < s->end && *q == ' ')
            q++;
        if (q < s->end && (*q == '*' || *q == '(' || *q == '['))
        {
            gs = s->p + 1;
            ge = i_tclose(s->p, s->end);
            s->p = ge < s->end ? ge + 1 : ge;
        }
    }
    for (;;)
    {
        i_tws(s);
        if (s->p < s->end && (*s->p == '[' || *s->p == '(') && nsfx < 32)
        {
            sfx[nsfx++] = s->p;
            s->p = i_tclose(s->p, s->end);
            if (s->p < s->end)
                s->p++;
            continue;
        }
        break;
    }
    for (i = nsfx - 1; i >= 0; --i)
    {
        const char *b = sfx[i], *e = i_tclose(b, s->end);
        if (*b == '[')
        {
            CType *a = i_tnew('a', t);
            a->len = e > b + 1 ? atoi(b + 1) : -1;
            t = a;
        }
        else
        {
            /* (params): at the commas outside brackets */
            CType *f = i_tnew('f', t);
            const char *p = b + 1;
            while (p < e)
            {
                const char *q = p;
                int depth = 0;
                while (q < e && !(depth == 0 && *q == ','))
                {
                    if (*q == '(' || *q == '[')
                        depth++;
                    else if (*q == ')' || *q == ']')
                        depth--;
                    q++;
                }
                {
                    const char *a = p, *z = q;
                    while (a < z && *a == ' ')
                        a++;
                    while (z > a && z[-1] == ' ')
                        z--;
                    if (z - a == 3 && strncmp(a, "...", 3) == 0)
                        f->variadic = 1;
                    else if (!(z - a == 4 && strncmp(a, "void", 4) == 0) && z > a)
                    {
                        f->params = realloc(f->params, sizeof(CType *) * (size_t)(f->nparams + 1));
                        f->params[f->nparams++] = i_tparse(a, z);
                    }
                }
                p = q < e ? q + 1 : q;
            }
            t = f;
        }
    }
    if (gs != NULL)
    {
        TScan g;
        g.p = gs;
        g.end = ge;
        t = i_tdecl(&g, t);
    }
    return t;
}

static CType *i_tparse(const char *p, const char *end)
{
    TScan s;
    CType *t;
    s.p = p;
    s.end = end;
    t = i_tspecs(&s);
    return i_tdecl(&s, t);
}

/*===========================================================================*/
/* Pascal's names and types */

static const char *i_KEYWORDS[] = {"and", "array", "as", "asm", "begin", "case", "class", "const", "constructor", "destructor", "div", "do",
                                   "downto", "else", "end", "except", "exports", "file", "finalization", "finally", "for", "function", "goto",
                                   "if", "implementation", "in", "inherited", "initialization", "inline", "interface", "is", "label", "library",
                                   "mod", "nil", "not", "object", "of", "or", "out", "packed", "procedure", "program", "property", "raise",
                                   "record", "repeat", "resourcestring", "set", "shl", "shr", "string", "then", "threadvar", "to", "try",
                                   "type", "unit", "until", "uses", "var", "while", "with", "xor", "loop", "result", NULL};

/* A C name as a Pascal one: a keyword gets a _ */
static char *i_pname(const char *c)
{
    int i;
    for (i = 0; i_KEYWORDS[i] != NULL; ++i)
    {
        if (dfm_eq(i_KEYWORDS[i], c))
        {
            char *s = malloc(strlen(c) + 2);
            strcpy(s, c);
            strcat(s, "_");
            return s;
        }
    }
    return dfm_strdup(c);
}

/* A name the unit gives: a keyword's or one it gave already (case aside) gets a _ */
static char *i_give(CHImport *im, const char *c)
{
    char *s = i_pname(c);
    while (i_find(&im->used, s) >= 0)
    {
        char *t = malloc(strlen(s) + 2);
        strcpy(t, s);
        strcat(t, "_");
        free(s);
        s = t;
    }
    i_add(&im->used, dfm_strdup(s));
    return s;
}

/* C's name (kind 's' struct or union tag, 'e' enum tag, 't' typedef) and the Pascal one given it */
static void i_map(CHImport *im, char kind, const char *cname, const char *pname)
{
    char key[300];
    int i;
    snprintf(key, sizeof(key), "%c:%s", kind, cname);
    for (i = 0; i < im->mapkeys.n; ++i)
    {
        if (strcmp(im->mapkeys.p[i], key) == 0)
            return;
    }
    i_add(&im->mapkeys, dfm_strdup(key));
    i_add(&im->mapnames, dfm_strdup(pname));
}

static const char *i_mapped(const CHImport *im, char kind, const char *cname)
{
    char key[300];
    int i;
    snprintf(key, sizeof(key), "%c:%s", kind, cname);
    for (i = 0; i < im->mapkeys.n; ++i)
    {
        if (strcmp(im->mapkeys.p[i], key) == 0)
            return im->mapnames.p[i];
    }
    return NULL;
}

/* The declaration of a struct, union or enum by its tag, or of a typedef by its name; NULL */
static CDecl *i_decl(CHImport *im, const char *kind, const char *name)
{
    int i;
    for (i = 0; i < im->ndecls; ++i)
    {
        const char *k = i_jstr(im->decls[i].j, "kind"), *n = i_jstr(im->decls[i].j, "name");
        if (k != NULL && strcmp(k, kind) == 0 && n != NULL && strcmp(n, name) == 0)
        {
            /* a struct's definition before its forward declarations */
            if (strcmp(kind, "RecordDecl") == 0 && !i_jtrue(im->decls[i].j, "completeDefinition"))
            {
                int j;
                for (j = i + 1; j < im->ndecls; ++j)
                {
                    const char *k2 = i_jstr(im->decls[j].j, "kind"), *n2 = i_jstr(im->decls[j].j, "name");
                    if (k2 != NULL && strcmp(k2, kind) == 0 && n2 != NULL && strcmp(n2, name) == 0 && i_jtrue(im->decls[j].j, "completeDefinition"))
                        return &im->decls[j];
                }
            }
            return &im->decls[i];
        }
    }
    return NULL;
}

/* A struct's or union's definition by its tag, NULL when the header has none */
static CDecl *i_complete(CHImport *im, const char *tag)
{
    CDecl *d = i_decl(im, "RecordDecl", tag);
    return d != NULL && i_jtrue(d->j, "completeDefinition") ? d : NULL;
}

/* A struct the header names and never defines (sqlite3): an empty record, so pointers to it are typed */
static char *i_opaque(CHImport *im, const char *tag)
{
    char decl[400], *pn;
    if (i_mapped(im, 's', tag) != NULL)
        return dfm_strdup(i_mapped(im, 's', tag));
    pn = i_give(im, tag);
    i_map(im, 's', tag, pn);
    snprintf(decl, sizeof(decl), "  %s = record\n  end;\n", pn);
    dbuf_add(&im->types, decl);
    return pn;
}

static void i_typedef(CHImport *im, CDecl *d);

static void i_record(CHImport *im, CDecl *d, const char *name);

/* A record's or enum's declaration by its clang id */
static CDecl *i_decl_id(CHImport *im, const char *id)
{
    int i;
    for (i = 0; id != NULL && i < im->ndecls; ++i)
    {
        const char *d = i_jstr(im->decls[i].j, "id");
        if (d != NULL && strcmp(d, id) == 0)
            return &im->decls[i];
    }
    return NULL;
}

/* C's base types (words in any order, "int" left out where it may be) */
static const char *i_base(const char *name)
{
    static const char *TYPEDEFS[][2] = {{"size_t", "NativeUInt"}, {"ssize_t", "NativeInt"}, {"ptrdiff_t", "NativeInt"}, {"intptr_t", "NativeInt"}, {"uintptr_t", "NativeUInt"},
                                        {"int8_t", "ShortInt"}, {"uint8_t", "Byte"}, {"int16_t", "SmallInt"}, {"uint16_t", "Word"}, {"int32_t", "Integer"},
                                        {"uint32_t", "Cardinal"}, {"int64_t", "Int64"}, {"uint64_t", "UInt64"}, {"wchar_t", "WideChar"}, {"char16_t", "WideChar"},
                                        {"char32_t", "Cardinal"}, {"_Bool", "Boolean"}, {"bool", "Boolean"}, {"float", "Single"}, {"double", "Double"},
                                        {"long double", "Extended"}, {"void", NULL}};
    int i, longs = 0, sh = 0, uns = 0, sig = 0, ch = 0, other = 0;
    const char *p = name;
    for (i = 0; i < (int)(sizeof(TYPEDEFS) / sizeof(TYPEDEFS[0])); ++i)
    {
        if (strcmp(name, TYPEDEFS[i][0]) == 0)
            return TYPEDEFS[i][1] != NULL ? TYPEDEFS[i][1] : "";
    }
    while (*p != '\0')
    {
        const char *w = p;
        size_t n;
        while (*p != '\0' && *p != ' ')
            p++;
        n = (size_t)(p - w);
        if (n == 4 && strncmp(w, "long", 4) == 0)
            longs++;
        else if (n == 5 && strncmp(w, "short", 5) == 0)
            sh = 1;
        else if (n == 8 && strncmp(w, "unsigned", 8) == 0)
            uns = 1;
        else if (n == 6 && strncmp(w, "signed", 6) == 0)
            sig = 1;
        else if (n == 4 && strncmp(w, "char", 4) == 0)
            ch = 1;
        else if (!(n == 3 && strncmp(w, "int", 3) == 0))
            other = 1;
        while (*p == ' ')
            p++;
    }
    if (other)
        return NULL;
    if (ch)
        return uns ? "Byte" : sig ? "ShortInt" : "AnsiChar";
    if (sh)
        return uns ? "Word" : "SmallInt";
    if (longs >= 2)
        return uns ? "UInt64" : "Int64";
    if (longs == 1)
        return uns ? "LongWord" : "LongInt";
    return uns ? "Cardinal" : "Integer";
}

static char *i_ptype(CHImport *im, const CType *t, const char *owner, int param, int *ok);

/* PT for T: the unit declares "PT = ^T;" once */
static char *i_pointer(CHImport *im, const char *to)
{
    char name[300], decl[700];
    snprintf(name, sizeof(name), "P%s", to);
    if (i_find(&im->ptrnames, name) < 0)
    {
        i_add(&im->ptrnames, dfm_strdup(name));
        i_add(&im->used, dfm_strdup(name));
        snprintf(decl, sizeof(decl), "  %s = ^%s;\n", name, to);
        i_add(&im->ptrs, dfm_strdup(decl));
    }
    return dfm_strdup(name);
}

/* A function type's Pascal: "function(a: Integer; ...): Integer; cdecl" (*ok 0 when it has what Pascal cannot say) */
static char *i_proctype(CHImport *im, const CType *f, const char *owner, int *ok)
{
    DBuf b = {NULL, 0, 0};
    char *ret = f->of != NULL ? i_ptype(im, f->of, owner, 0, ok) : NULL;
    int i;
    int isproc = ret == NULL || *ret == '\0';
    dbuf_add(&b, isproc ? "procedure" : "function");
    if (f->nparams > 0)
    {
        dbuf_add(&b, "(");
        for (i = 0; i < f->nparams; ++i)
        {
            char *pt = i_ptype(im, f->params[i], owner, 1, ok);
            dbuf_printf(&b, "%sp%d: %s", i > 0 ? "; " : "", i + 1, pt);
            free(pt);
        }
        dbuf_add(&b, ")");
    }
    if (!isproc)
        dbuf_printf(&b, ": %s", ret);
    dbuf_add(&b, "; cdecl");
    if (f->variadic)
        *ok = 0;
    free(ret);
    return dbuf_take(&b);
}

/* A procedural type for a function pointer in place (a parameter's, a field's): <owner>_func */
static char *i_procname(CHImport *im, const CType *f, const char *owner, int *ok)
{
    char base[300], *name, *decl, *c;
    snprintf(base, sizeof(base), "%s_func", owner);
    for (c = base; *c != '\0'; ++c)
    {
        if (!i_tid(*c))
            *c = '_';
    }
    name = i_give(im, base);
    decl = i_proctype(im, f, owner, ok);
    /* before what uses it: the record being made is written after its fields' types */
    dbuf_printf(&im->types, "  %s = %s;\n", name, decl);
    free(decl);
    return name;
}

/*
 * A C type as Pascal: "" for void, NULL never; param: a parameter's (an array
 * is its pointer); *ok 0 when it has what gxPascal cannot say (told)
 */
static char *i_ptype(CHImport *im, const CType *t, const char *owner, int param, int *ok)
{
    char buf[400];
    switch (t->k)
    {
    case 'b':
    {
        const char *b = i_base(t->name);
        if (b != NULL)
        {
            if (strcmp(b, "Extended") == 0)
            {
                i_note(im, "%s: long double is 80 bits in C, a Double here", owner);
                *ok = 0;
            }
            return dfm_strdup(b);
        }
        if (strncmp(t->name, "struct ", 7) == 0 || strncmp(t->name, "union ", 6) == 0 || strncmp(t->name, "enum ", 5) == 0)
        {
            const char *tag = strchr(t->name, ' ') + 1;
            int isenum = strncmp(t->name, "enum ", 5) == 0;
            int unnamed = strstr(tag, "(unnamed") != NULL || strstr(tag, "(anonymous") != NULL;
            CDecl *d;
            if (unnamed)
            {
                i_note(im, "%s: an unnamed %s (left out)", owner, isenum ? "enum" : "struct");
                *ok = 0;
                return dfm_strdup("Pointer");
            }
            if (isenum)
                return dfm_strdup(i_mapped(im, 'e', tag) != NULL ? i_mapped(im, 'e', tag) : "Integer");
            d = i_complete(im, tag);
            if (d == NULL)
                return i_opaque(im, tag);
            /* written before what uses it */
            if (!d->emitted)
                i_record(im, d, tag);
            return dfm_strdup(i_mapped(im, 's', tag) != NULL ? i_mapped(im, 's', tag) : d->name);
        }
        /* a typedef: the header's (made now when it is not yet), or one of elsewhere's */
        {
            CDecl *td = i_decl(im, "TypedefDecl", t->name);
            if (td != NULL)
            {
                if (i_mapped(im, 't', t->name) == NULL && !td->emitted)
                    i_typedef(im, td);
                return dfm_strdup(i_mapped(im, 't', t->name) != NULL ? i_mapped(im, 't', t->name) : t->name);
            }
        }
        i_note(im, "%s: the type %s is not the header's", owner, t->name);
        *ok = 0;
        return dfm_strdup(t->name);
    }
    case 'p':
    {
        const CType *to = t->of;
        char *s, *r;
        if (to->k == 'b' && strcmp(to->name, "void") == 0)
            return dfm_strdup("Pointer");
        if (to->k == 'b' && strcmp(to->name, "char") == 0)
            return dfm_strdup("PAnsiChar");
        if (to->k == 'f')
            return i_procname(im, to, owner, ok);
        if (to->k == 'b' && i_base(to->name) == NULL && strncmp(to->name, "struct ", 7) != 0 && strncmp(to->name, "union ", 6) != 0 &&
            strncmp(to->name, "enum ", 5) != 0 && i_decl(im, "TypedefDecl", to->name) == NULL)
            /* a pointer to what is not the header's (FILE *): a Pointer */
            return dfm_strdup("Pointer");
        if (to->k == 'a')
        {
            int ok2 = 1;
            s = i_ptype(im, to->of, owner, 0, &ok2);
            r = i_pointer(im, s);
            free(s);
            return r;
        }
        s = i_ptype(im, to, owner, 0, ok);
        r = i_pointer(im, s);
        free(s);
        return r;
    }
    case 'a':
    {
        char *of = i_ptype(im, t->of, owner, 0, ok), *r;
        if (param)
        {
            r = i_pointer(im, of);
            free(of);
            return r;
        }
        if (t->len < 0)
        {
            i_note(im, "%s: an array of no length is one of one", owner);
            snprintf(buf, sizeof(buf), "array[0..0] of %s", of);
        }
        else
            snprintf(buf, sizeof(buf), "array[0..%d] of %s", t->len > 0 ? t->len - 1 : 0, of);
        free(of);
        return dfm_strdup(buf);
    }
    case 'f':
        return i_procname(im, t, owner, ok);
    default:
        *ok = 0;
        return dfm_strdup("Pointer");
    }
}

/*---------------------------------------------------------------------------*/

static char *i_ptype_of(CHImport *im, const char *qual, const char *owner, int param, int *ok)
{
    CType *t = i_tparse(qual, qual + strlen(qual));
    char *s = i_ptype(im, t, owner, param, ok);
    i_tfree(t);
    return s;
}

/*===========================================================================*/
/* The declarations */

static void i_record(CHImport *im, CDecl *d, const char *name);

/* A record's fields into b (depth: its indent) */
static void i_fields(CHImport *im, const JNode *rec, const char *owner, DBuf *b, int indent)
{
    const JNode *inner = i_jget(rec, "inner");
    SList names = {NULL, 0, 0};
    int i, nbits = 0, bitsn = 0, union_ = 0, alt = 0;
    const char *tag = i_jstr(rec, "tagUsed");
    union_ = tag != NULL && strcmp(tag, "union") == 0;
    if (union_)
        dbuf_printf(b, "%*scase Integer of\n", indent, "");
    for (i = 0; inner != NULL && i < inner->n; ++i)
    {
        const JNode *f = inner->items[i];
        const char *k = i_jstr(f, "kind"), *fname = i_jstr(f, "name"), *qual = i_jtype(f);
        char *pn, *pt;
        int ok = 1;
        char where[300];
        if (k == NULL || strcmp(k, "FieldDecl") != 0 || qual == NULL)
            continue;
        if (i_jtrue(f, "isBitfield"))
        {
            /* bit fields: their bits in Cardinals, one for each 32 */
            const JNode *w = i_jget(f, "inner");
            const char *bits = NULL;
            int j;
            for (j = 0; w != NULL && j < w->n && bits == NULL; ++j)
                bits = i_jstr(w->items[j], "value");
            nbits += bits != NULL ? atoi(bits) : 32;
            if (i + 1 < inner->n && i_jtrue(inner->items[i + 1], "isBitfield"))
                continue;
            {
                int words = (nbits + 31) / 32, w2;
                for (w2 = 0; w2 < words; ++w2)
                    dbuf_printf(b, "%*sbits%d: Cardinal;\n", indent + 2, "", ++bitsn);
                i_note(im, "%s: its bit fields are Cardinals bits1 ...: what each is, the C header says", owner);
            }
            nbits = 0;
            continue;
        }
        snprintf(where, sizeof(where), "%s.%s", owner, fname != NULL && *fname != '\0' ? fname : "?");
        if (fname == NULL || *fname == '\0')
        {
            /* an unnamed struct or union inside: a record type of its own, its field anon<n> */
            char sub[300];
            const JNode *owned = NULL;
            CDecl tmp;
            int j;
            snprintf(sub, sizeof(sub), "%s_anon%d", owner, ++im->nunnamed);
            for (j = i - 1; j >= 0 && owned == NULL; --j)
            {
                const char *kk = i_jstr(inner->items[j], "kind");
                if (kk != NULL && strcmp(kk, "RecordDecl") == 0 && (i_jstr(inner->items[j], "name") == NULL || *i_jstr(inner->items[j], "name") == '\0'))
                    owned = inner->items[j];
            }
            if (owned == NULL)
                continue;
            tmp.j = (JNode *)owned;
            tmp.name = NULL;
            tmp.emitted = 0;
            i_record(im, &tmp, sub);
            free(tmp.name);
            pn = dfm_strdup(sub + strlen(owner) + 1);
            pt = dfm_strdup(sub);
            i_note(im, "%s: its unnamed struct or union is the field %s", owner, pn);
        }
        else if (strstr(qual, "(unnamed") != NULL || strstr(qual, "(anonymous") != NULL)
        {
            /* union { ... } u: its type a record of its own, <owner>_<field> */
            char sub[300];
            const JNode *owned = NULL;
            CDecl tmp;
            int j;
            for (j = i - 1; j >= 0 && owned == NULL; --j)
            {
                const char *kk = i_jstr(inner->items[j], "kind");
                if (kk != NULL && strcmp(kk, "RecordDecl") == 0 && (i_jstr(inner->items[j], "name") == NULL || *i_jstr(inner->items[j], "name") == '\0'))
                    owned = inner->items[j];
            }
            if (owned == NULL)
                continue;
            snprintf(sub, sizeof(sub), "%s_%s", owner, fname);
            tmp.j = (JNode *)owned;
            tmp.name = NULL;
            tmp.emitted = 0;
            i_record(im, &tmp, sub);
            pt = dfm_strdup(tmp.name);
            free(tmp.name);
            pn = i_pname(fname);
        }
        else
        {
            pn = i_pname(fname);
            while (i_find(&names, pn) >= 0)
            {
                char *t = malloc(strlen(pn) + 2);
                strcpy(t, pn);
                strcat(t, "_");
                free(pn);
                pn = t;
            }
            pt = i_ptype_of(im, qual, where, 0, &ok);
        }
        i_add(&names, dfm_strdup(pn));
        if (union_)
            dbuf_printf(b, "%*s%d: (%s: %s);\n", indent + 2, "", alt++, pn, pt);
        else
            dbuf_printf(b, "%*s%s: %s;\n", indent + 2, "", pn, pt);
        free(pn);
        free(pt);
    }
    if (names.n == 0 && bitsn == 0)
    {
        /* an empty struct, or one whose fields came to nothing */
        if (union_)
            dbuf_printf(b, "%*s0: ();\n", indent + 2, "");
    }
    i_free(&names);
}

/*---------------------------------------------------------------------------*/

/* A struct or union as a record type (name: the typedef's of an unnamed one) */
static void i_record(CHImport *im, CDecl *d, const char *name)
{
    DBuf b = {NULL, 0, 0};
    if (d->emitted)
        return;
    d->emitted = 1;
    if (d->name == NULL)
        d->name = i_give(im, name);
    if (i_jstr(d->j, "name") != NULL && *i_jstr(d->j, "name") != '\0')
        i_map(im, 's', i_jstr(d->j, "name"), d->name);
    i_fields(im, d->j, d->name, &b, 2);
    dbuf_printf(&im->types, "  %s = record\n%s  end;\n", d->name, b.p != NULL ? b.p : "");
    dbuf_free(&b);
}

/*---------------------------------------------------------------------------*/

/* An enum: its type (Integer, as C's) and its constants */
static void i_enum(CHImport *im, CDecl *d, const char *name)
{
    const JNode *inner = i_jget(d->j, "inner");
    long long next = 0;
    int i;
    if (d->emitted)
        return;
    d->emitted = 1;
    if (name != NULL && *name != '\0')
    {
        if (d->name == NULL)
            d->name = i_give(im, name);
        if (i_jstr(d->j, "name") != NULL && *i_jstr(d->j, "name") != '\0')
            i_map(im, 'e', i_jstr(d->j, "name"), d->name);
        dbuf_printf(&im->types, "  %s = Integer;\n", d->name);
    }
    for (i = 0; inner != NULL && i < inner->n; ++i)
    {
        const JNode *c = inner->items[i];
        const char *k = i_jstr(c, "kind"), *cname = i_jstr(c, "name");
        const JNode *init = i_jget(c, "inner");
        char *pn;
        if (k == NULL || strcmp(k, "EnumConstantDecl") != 0 || cname == NULL)
            continue;
        if (init != NULL && init->n > 0)
        {
            /* its value: the ConstantExpr's (or a literal's) */
            const JNode *e = init->items[0];
            const char *v = i_jstr(e, "value");
            while (v == NULL && e != NULL && i_jget(e, "inner") != NULL && i_jget(e, "inner")->n > 0)
            {
                e = i_jget(e, "inner")->items[0];
                v = i_jstr(e, "value");
            }
            if (v != NULL)
                next = strtoll(v, NULL, 10);
        }
        pn = i_give(im, cname);
        dbuf_printf(&im->consts, "  %s = %lld;\n", pn, next);
        free(pn);
        next++;
    }
}

/*---------------------------------------------------------------------------*/

/* The record or enum a typedef names, when it was declared in it or unnamed: struct { ... } T */
static CDecl *i_tag_of(CHImport *im, const JNode *t)
{
    const JNode *o = i_jget(t, "ownedTagDecl");
    const char *k;
    CDecl *d;
    if (o == NULL)
        o = i_jget(t, "decl");
    if (o == NULL)
        return NULL;
    k = i_jstr(o, "kind");
    if (k == NULL || (strcmp(k, "RecordDecl") != 0 && strcmp(k, "EnumDecl") != 0))
        return NULL;
    d = i_decl_id(im, i_jstr(o, "id"));
    return d;
}

/* (a typedef's type nodes: RecordType's "decl", or ElaboratedType's "ownedTagDecl" and its inner RecordType's "decl") */
static CDecl *i_owned(CHImport *im, const JNode *td)
{
    const JNode *inner = i_jget(td, "inner");
    int i;
    for (i = 0; inner != NULL && i < inner->n; ++i)
    {
        CDecl *d = i_tag_of(im, inner->items[i]);
        if (d != NULL)
            return d;
        if (i_jget(inner->items[i], "inner") != NULL)
        {
            const JNode *in2 = i_jget(inner->items[i], "inner");
            int j;
            for (j = 0; j < in2->n; ++j)
            {
                d = i_tag_of(im, in2->items[j]);
                if (d != NULL)
                    return d;
            }
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static void i_typedef(CHImport *im, CDecl *d)
{
    const char *name = i_jstr(d->j, "name"), *qual = i_jtype(d->j);
    CDecl *owned = i_owned(im, d->j);
    char *pn, *pt;
    int ok = 1;
    if (d->emitted || name == NULL || qual == NULL)
        return;
    d->emitted = 1;
    if (owned != NULL)
    {
        const char *k = i_jstr(owned->j, "kind"), *tag = i_jstr(owned->j, "name");
        int unnamed = tag == NULL || *tag == '\0';
        if (strcmp(k, "RecordDecl") == 0 && !i_jtrue(owned->j, "completeDefinition"))
        {
            /* typedef struct T T of a struct defined later, or never (opaque): by its name */
            CDecl *c = unnamed ? NULL : i_complete(im, tag);
            if (c == NULL)
                owned = NULL;
            else
                owned = c;
        }
    }
    if (owned != NULL)
    {
        const char *k = i_jstr(owned->j, "kind"), *tag = i_jstr(owned->j, "name");
        int unnamed = tag == NULL || *tag == '\0';
        /* typedef struct { ... } T, typedef struct T { ... } T: the record is T */
        if (!owned->emitted && (unnamed || strcmp(tag, name) == 0))
        {
            if (strcmp(k, "EnumDecl") == 0)
                i_enum(im, owned, name);
            else
                i_record(im, owned, name);
            i_map(im, 't', name, owned->name);
            return;
        }
        if (!owned->emitted)
        {
            if (strcmp(k, "EnumDecl") == 0)
                i_enum(im, owned, tag);
            else
                i_record(im, owned, tag);
        }
    }
    {
        /* a function pointer: a procedural type of the typedef's name */
        CType *t = i_tparse(qual, qual + strlen(qual));
        if ((t->k == 'p' && t->of->k == 'f') || t->k == 'f')
        {
            const CType *f = t->k == 'f' ? t : t->of;
            char *s;
            pn = i_give(im, name);
            i_map(im, 't', name, pn);
            s = i_proctype(im, f, pn, &ok);
            if (ok)
                dbuf_printf(&im->types, "  %s = %s;\n", pn, s);
            else
                i_note(im, "%s: a function type gxPascal cannot say (left out)", name);
            free(s);
            free(pn);
            i_tfree(t);
            return;
        }
        i_tfree(t);
    }
    pt = i_ptype_of(im, qual, name, 0, &ok);
    if (dfm_eq(pt, name))
    {
        /* typedef struct point point: the record has the name */
        i_map(im, 't', name, pt);
        free(pt);
        return;
    }
    pn = i_give(im, name);
    i_map(im, 't', name, pn);
    if (ok)
        dbuf_printf(&im->types, "  %s = %s;\n", pn, pt);
    else
        i_note(im, "%s: left out", name);
    free(pn);
    free(pt);
}

/*---------------------------------------------------------------------------*/

static void i_function(CHImport *im, CDecl *d)
{
    const char *name = i_jstr(d->j, "name"), *qual = i_jtype(d->j), *storage = i_jstr(d->j, "storageClass");
    const JNode *inner = i_jget(d->j, "inner");
    DBuf b = {NULL, 0, 0};
    CType *t;
    char *pn, *ret = NULL;
    int i, np = 0, ok = 1, body = 0;
    SList pnames = {NULL, 0, 0};
    if (d->emitted || name == NULL || qual == NULL)
        return;
    d->emitted = 1;
    for (i = 0; inner != NULL && i < inner->n; ++i)
    {
        const char *k = i_jstr(inner->items[i], "kind");
        if (k != NULL && strcmp(k, "CompoundStmt") == 0)
            body = 1;
    }
    if ((storage != NULL && strcmp(storage, "static") == 0) || i_jtrue(d->j, "inline") || body)
    {
        im->nskipped++;
        return;
    }
    if (i_jtrue(d->j, "variadic"))
    {
        i_note(im, "%s: takes ... (C's varargs): left out", name);
        return;
    }
    t = i_tparse(qual, qual + strlen(qual));
    if (t->k != 'f')
    {
        i_tfree(t);
        return;
    }
    pn = i_give(im, name);
    ret = t->of != NULL ? i_ptype(im, t->of, name, 0, &ok) : dfm_strdup("");
    dbuf_add(&b, *ret == '\0' ? "procedure " : "function ");
    dbuf_add(&b, pn);
    for (i = 0; inner != NULL && i < inner->n; ++i)
    {
        const JNode *p = inner->items[i];
        const char *k = i_jstr(p, "kind"), *pname = i_jstr(p, "name"), *pq = i_jtype(p);
        char *ppn, *ppt, where[300];
        if (k == NULL || strcmp(k, "ParmVarDecl") != 0 || pq == NULL)
            continue;
        snprintf(where, sizeof(where), "%s_%s", name, pname != NULL ? pname : "p");
        if (pname != NULL && *pname != '\0')
            ppn = i_pname(pname);
        else
        {
            char gen[16];
            snprintf(gen, sizeof(gen), "p%d", np + 1);
            ppn = dfm_strdup(gen);
        }
        /* a parameter of the routine's name, or of another's */
        while (i_find(&pnames, ppn) >= 0 || dfm_eq(ppn, pn))
        {
            char *x = malloc(strlen(ppn) + 2);
            strcpy(x, ppn);
            strcat(x, "_");
            free(ppn);
            ppn = x;
        }
        i_add(&pnames, dfm_strdup(ppn));
        ppt = i_ptype_of(im, pq, where, 1, &ok);
        dbuf_printf(&b, "%s%s: %s", np == 0 ? "(" : "; ", ppn, ppt);
        np++;
        free(ppn);
        free(ppt);
    }
    if (np > 0)
        dbuf_add(&b, ")");
    if (*ret != '\0')
        dbuf_printf(&b, ": %s", ret);
    dbuf_add(&b, "; cdecl; external");
    if (strcmp(pn, name) != 0)
        dbuf_printf(&b, " name '%s'", name);
    dbuf_add(&b, ";\n");
    if (ok)
        dbuf_add(&im->routines, b.p);
    else
        i_note(im, "%s: left out", name);
    dbuf_free(&b);
    i_free(&pnames);
    free(ret);
    free(pn);
    i_tfree(t);
}

/*===========================================================================*/
/* #define NAME value: numbers, strings and their sums as constants */

/* A C constant expression as Pascal's, NULL when it is not one */
static char *i_cexpr(CHImport *im, const char *s)
{
    DBuf b = {NULL, 0, 0};
    int any = 0, isfloat = 0;
    while (*s != '\0')
    {
        if (*s == ' ' || *s == '\t')
        {
            s++;
            continue;
        }
        if (*s >= '0' && *s <= '9')
        {
            const char *n = s;
            char num[64];
            if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
            {
                s += 2;
                n = s;
                while ((*s >= '0' && *s <= '9') || (*s >= 'a' && *s <= 'f') || (*s >= 'A' && *s <= 'F'))
                    s++;
                dbuf_add(&b, "$");
                dbuf_addn(&b, n, (size_t)(s - n));
            }
            else
            {
                int f = 0;
                while ((*s >= '0' && *s <= '9') || *s == '.' || ((*s == 'e' || *s == 'E') && (s[1] == '-' || s[1] == '+' || (s[1] >= '0' && s[1] <= '9'))) ||
                       ((*s == '-' || *s == '+') && (s[-1] == 'e' || s[-1] == 'E')))
                {
                    if (*s == '.' || *s == 'e' || *s == 'E')
                        f = 1;
                    s++;
                }
                snprintf(num, sizeof(num), "%.*s", (int)(s - n), n);
                if (!f && num[0] == '0' && num[1] != '\0')
                    snprintf(num, sizeof(num), "%lld", strtoll(num, NULL, 8));
                if (f)
                    isfloat = 1;
                dbuf_add(&b, num);
            }
            /* suffixes: 10u, 1UL, 1.5f */
            while (*s == 'u' || *s == 'U' || *s == 'l' || *s == 'L' || ((*s == 'f' || *s == 'F') && isfloat))
                s++;
            any = 1;
            continue;
        }
        if (*s == '"')
        {
            /* a string: '...' with #nn for what is not printable */
            int open = 0;
            s++;
            while (*s != '\0' && *s != '"')
            {
                int c = (unsigned char)*s;
                if (c == '\\')
                {
                    s++;
                    c = *s == 'n' ? 10 : *s == 't' ? 9 : *s == 'r' ? 13 : *s == '0' ? 0 : (unsigned char)*s;
                }
                if (c < 32)
                {
                    if (open)
                        dbuf_add(&b, "'");
                    open = 0;
                    dbuf_printf(&b, "#%d", c);
                }
                else
                {
                    if (!open)
                        dbuf_add(&b, "'");
                    open = 1;
                    if (c == '\'')
                        dbuf_add(&b, "''");
                    else
                    {
                        char ch = (char)c;
                        dbuf_addn(&b, &ch, 1);
                    }
                }
                s++;
            }
            if (open)
                dbuf_add(&b, "'");
            if (*s == '"')
                s++;
            if (b.len == 0)
                dbuf_add(&b, "''");
            any = 1;
            continue;
        }
        if (*s == '\'')
        {
            int c = (unsigned char)s[1];
            if (c == '\\')
            {
                c = s[2] == 'n' ? 10 : s[2] == 't' ? 9 : s[2] == 'r' ? 13 : s[2] == '0' ? 0 : (unsigned char)s[2];
                s += 4;
            }
            else
                s += 3;
            dbuf_printf(&b, "%d", c);
            any = 1;
            continue;
        }
        if (s[0] == '<' && s[1] == '<')
        {
            dbuf_add(&b, " shl ");
            s += 2;
            continue;
        }
        if (s[0] == '>' && s[1] == '>')
        {
            dbuf_add(&b, " shr ");
            s += 2;
            continue;
        }
        if (*s == '|' || *s == '&' || *s == '^' || *s == '~' || *s == '%' || *s == '/')
        {
            const char *op = *s == '|' ? " or " : *s == '&' ? " and " : *s == '^' ? " xor " : *s == '~' ? "not " : *s == '%' ? " mod " : NULL;
            if (*s == '/')
                op = isfloat ? " / " : " div ";
            if (s[1] == *s && (*s == '|' || *s == '&'))
            {
                /* || && are not constants' */
                dbuf_free(&b);
                return NULL;
            }
            dbuf_add(&b, op);
            s++;
            continue;
        }
        if (*s == '+' || *s == '-' || *s == '*' || *s == '(' || *s == ')')
        {
            char ch = *s;
            dbuf_addn(&b, &ch, 1);
            s++;
            continue;
        }
        if (i_tid(*s) && !(*s >= '0' && *s <= '9'))
        {
            /* a constant the unit has already */
            const char *n = s;
            char word[128];
            int k;
            while (i_tid(*s))
                s++;
            snprintf(word, sizeof(word), "%.*s", (int)(s - n), n);
            k = i_find(&im->defnames, word);
            if (k < 0)
            {
                dbuf_free(&b);
                return NULL;
            }
            dbuf_add(&b, word);
            any = 1;
            continue;
        }
        dbuf_free(&b);
        return NULL;
    }
    if (!any)
    {
        dbuf_free(&b);
        return NULL;
    }
    return dbuf_take(&b);
}

/*---------------------------------------------------------------------------*/

void chimport_defines(CHImport *im, const char *text, uint32_t size)
{
    const char *p = text, *end = text + size;
    while (p < end)
    {
        const char *line = p, *e;
        DBuf l = {NULL, 0, 0};
        /* the line, with its \ continuations, comments out */
        for (;;)
        {
            e = p;
            while (e < end && *e != '\n')
                e++;
            if (e > p && (e[-1] == '\\' || (e[-1] == '\r' && e - 1 > p && e[-2] == '\\')))
            {
                const char *cut = e[-1] == '\r' ? e - 2 : e - 1;
                dbuf_addn(&l, p, (size_t)(cut - p));
                dbuf_add(&l, " ");
                p = e < end ? e + 1 : e;
                continue;
            }
            dbuf_addn(&l, p, (size_t)(e - p));
            p = e < end ? e + 1 : e;
            break;
        }
        (void)line;
        if (l.p != NULL)
        {
            char *s = l.p, *c;
            /* comments: // and the one-line kind of block */
            for (c = s; *c != '\0'; ++c)
            {
                if (c[0] == '/' && c[1] == '/')
                {
                    *c = '\0';
                    break;
                }
                if (c[0] == '/' && c[1] == '*')
                {
                    char *z = strstr(c + 2, "*/");
                    if (z == NULL)
                    {
                        *c = '\0';
                        break;
                    }
                    memset(c, ' ', (size_t)(z + 2 - c));
                }
            }
            while (*s == ' ' || *s == '\t')
                s++;
            if (*s == '#')
            {
                s++;
                while (*s == ' ' || *s == '\t')
                    s++;
                if (strncmp(s, "define", 6) == 0 && (s[6] == ' ' || s[6] == '\t'))
                {
                    char name[128], *v;
                    const char *n;
                    s += 6;
                    while (*s == ' ' || *s == '\t')
                        s++;
                    n = s;
                    while (i_tid(*s))
                        s++;
                    snprintf(name, sizeof(name), "%.*s", (int)(s - n), n);
                    if (*s == '(')
                    {
                        im->nmacros++;
                    }
                    else if (name[0] != '\0')
                    {
                        while (*s == ' ' || *s == '\t')
                            s++;
                        {
                            /* the value's end blanks */
                            char *z = s + strlen(s);
                            while (z > s && (z[-1] == ' ' || z[-1] == '\t' || z[-1] == '\r'))
                                *--z = '\0';
                        }
                        if (*s != '\0')
                        {
                            v = i_cexpr(im, s);
                            if (v != NULL && i_find(&im->defnames, name) < 0)
                            {
                                i_add(&im->defnames, dfm_strdup(name));
                                i_add(&im->defvalues, v);
                            }
                            else
                            {
                                free(v);
                                im->nmacros++;
                            }
                        }
                    }
                }
            }
        }
        dbuf_free(&l);
    }
}

/*===========================================================================*/

void chimport_run(CHImport *im, const char *unitname)
{
    DBuf u = {NULL, 0, 0};
    int i;
    const char *hname = im->header + strlen(im->header);
    while (hname > im->header && hname[-1] != '/' && hname[-1] != '\\')
        hname--;
    i_add(&im->used, dfm_strdup(unitname));

    /* #define constants first: names given before the declarations' */
    for (i = 0; i < im->defnames.n; ++i)
    {
        char *pn = i_give(im, im->defnames.p[i]);
        dbuf_printf(&im->consts, "  %s = %s;\n", pn, im->defvalues.p[i]);
        free(pn);
    }
    /* Records and enums a typedef names take its name: give them first */
    for (i = 0; i < im->ndecls; ++i)
    {
        const char *k = i_jstr(im->decls[i].j, "kind");
        if (k != NULL && strcmp(k, "TypedefDecl") == 0)
        {
            CDecl *o = i_owned(im, im->decls[i].j);
            const char *tag = o != NULL ? i_jstr(o->j, "name") : NULL;
            const char *name = i_jstr(im->decls[i].j, "name");
            if (o != NULL && strcmp(i_jstr(o->j, "kind"), "RecordDecl") == 0 && !i_jtrue(o->j, "completeDefinition"))
                o = NULL;
            if (o != NULL && o->name == NULL && name != NULL && (tag == NULL || *tag == '\0' || strcmp(tag, name) == 0))
            {
                o->name = i_give(im, name);
                i_map(im, 't', name, o->name);
            }
        }
    }
    for (i = 0; i < im->ndecls; ++i)
    {
        const char *k = i_jstr(im->decls[i].j, "kind"), *name = i_jstr(im->decls[i].j, "name");
        if (k != NULL && strcmp(k, "RecordDecl") == 0 && name != NULL && *name != '\0' && im->decls[i].name == NULL && i_jtrue(im->decls[i].j, "completeDefinition"))
            im->decls[i].name = i_give(im, name);
    }
    for (i = 0; i < im->ndecls; ++i)
    {
        CDecl *d = &im->decls[i];
        const char *k = i_jstr(d->j, "kind"), *name = i_jstr(d->j, "name");
        if (k == NULL)
            continue;
        if (strcmp(k, "RecordDecl") == 0)
        {
            if (i_jtrue(d->j, "completeDefinition") && name != NULL && *name != '\0')
                i_record(im, d, name);
        }
        else if (strcmp(k, "EnumDecl") == 0)
        {
            if (name != NULL && *name != '\0')
                i_enum(im, d, name);
            else if (d->name == NULL)
                i_enum(im, d, NULL);
        }
        else if (strcmp(k, "TypedefDecl") == 0)
            i_typedef(im, d);
        else if (strcmp(k, "FunctionDecl") == 0)
            i_function(im, d);
        else if (strcmp(k, "VarDecl") == 0)
            i_note(im, "%s: a variable: left out (gxPascal has no external variables)", name != NULL ? name : "?");
    }
    if (im->nskipped > 0)
        i_note(im, "%d static or inline functions left out (their code is the header's)", im->nskipped);
    if (im->nmacros > 0)
        i_note(im, "%d #defines that are not constants left out (macros, casts ...)", im->nmacros);

    dbuf_printf(&u, "unit %s;\n\n{ %s as Pascal (chimport): the C library's functions are cdecl externals;\n  the program links the library's C files or objects }\n\ninterface\n\n", unitname, hname);
    if (im->consts.len > 0)
        dbuf_printf(&u, "const\n%s\n", im->consts.p);
    if (im->ptrs.n > 0 || im->types.len > 0)
    {
        dbuf_add(&u, "type\n");
        for (i = 0; i < im->ptrs.n; ++i)
            dbuf_add(&u, im->ptrs.p[i]);
        if (im->types.len > 0)
            dbuf_add(&u, im->types.p);
        dbuf_add(&u, "\n");
    }
    if (im->routines.len > 0)
        dbuf_printf(&u, "%s\n", im->routines.p);
    dbuf_add(&u, "implementation\n\nend.\n");
    free(im->unit);
    im->unit = dbuf_take(&u);
}

/*---------------------------------------------------------------------------*/

const char *chimport_unit(const CHImport *im, uint32_t *size)
{
    if (size != NULL)
        *size = im->unit != NULL ? (uint32_t)strlen(im->unit) : 0;
    return im->unit;
}

/*---------------------------------------------------------------------------*/

uint32_t chimport_nnotes(const CHImport *im)
{
    return (uint32_t)im->notes.n;
}

/*---------------------------------------------------------------------------*/

const char *chimport_note(const CHImport *im, uint32_t index)
{
    return index < (uint32_t)im->notes.n ? im->notes.p[index] : NULL;
}
