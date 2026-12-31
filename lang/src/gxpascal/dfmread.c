/*
 * AES-X
 * gxPascal: Delphi's form files (.dfm), text and binary, as a tree
 *
 * The text form: "object Name: TClass" (or inherited, inline), "Key = Value"
 * lines and the objects inside, then "end". Values are numbers, strings
 * ('...' pieces and #nnn characters, joined across lines by +), identifiers,
 * sets [a, b], lists ( ... ), binary data { hex } and collections
 * < item ... end >. Delphi 2009 and later write a character past #255 as its
 * UTF-16 code; earlier ones wrote the ANSI code page's bytes, which the
 * caller's decode makes UTF-8 (a file with no character past #255 and no
 * UTF-8 in it is taken to be ANSI).
 *
 * The binary form ("TPF0", after a resource header on disk) is TWriter's:
 * a component is its class and name as short strings, its properties (a
 * name, a value type byte, the value) up to an empty name, its components up
 * to a zero byte.
 */

#include "dfm.inl"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/*---------------------------------------------------------------------------*/

void dbuf_addn(DBuf *b, const char *s, size_t n)
{
    if (b->len + n + 1 > b->cap)
    {
        size_t cap = b->cap == 0 ? 256 : b->cap;
        while (b->len + n + 1 > cap)
            cap *= 2;
        b->p = realloc(b->p, cap);
        b->cap = cap;
    }
    memcpy(b->p + b->len, s, n);
    b->len += n;
    b->p[b->len] = '\0';
}

/*---------------------------------------------------------------------------*/

void dbuf_add(DBuf *b, const char *s)
{
    dbuf_addn(b, s, strlen(s));
}

/*---------------------------------------------------------------------------*/

void dbuf_printf(DBuf *b, const char *fmt, ...)
{
    char small[512];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(small, sizeof(small), fmt, ap);
    va_end(ap);
    if (n < 0)
        return;
    if ((size_t)n < sizeof(small))
    {
        dbuf_addn(b, small, (size_t)n);
    }
    else
    {
        char *big = malloc((size_t)n + 1);
        va_start(ap, fmt);
        vsnprintf(big, (size_t)n + 1, fmt, ap);
        va_end(ap);
        dbuf_addn(b, big, (size_t)n);
        free(big);
    }
}

/*---------------------------------------------------------------------------*/

void dbuf_free(DBuf *b)
{
    free(b->p);
    b->p = NULL;
    b->len = 0;
    b->cap = 0;
}

/*---------------------------------------------------------------------------*/

char *dbuf_take(DBuf *b)
{
    char *s = b->p != NULL ? b->p : dfm_strdup("");
    b->p = NULL;
    b->len = 0;
    b->cap = 0;
    return s;
}

/*---------------------------------------------------------------------------*/

char *dfm_strdup(const char *s)
{
    size_t n = strlen(s);
    char *d = malloc(n + 1);
    memcpy(d, s, n + 1);
    return d;
}

/*---------------------------------------------------------------------------*/

static char *i_strndup(const char *s, size_t n)
{
    char *d = malloc(n + 1);
    memcpy(d, s, n);
    d[n] = '\0';
    return d;
}

/*---------------------------------------------------------------------------*/

int dfm_eq(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; ++a, ++b)
    {
        char x = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char y = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

/* UTF-8 of a code point */
static void i_utf8(DBuf *b, uint32_t c)
{
    char u[4];
    if (c < 0x80)
    {
        u[0] = (char)c;
        dbuf_addn(b, u, 1);
    }
    else if (c < 0x800)
    {
        u[0] = (char)(0xC0 | (c >> 6));
        u[1] = (char)(0x80 | (c & 0x3F));
        dbuf_addn(b, u, 2);
    }
    else if (c < 0x10000)
    {
        u[0] = (char)(0xE0 | (c >> 12));
        u[1] = (char)(0x80 | ((c >> 6) & 0x3F));
        u[2] = (char)(0x80 | (c & 0x3F));
        dbuf_addn(b, u, 3);
    }
    else
    {
        u[0] = (char)(0xF0 | (c >> 18));
        u[1] = (char)(0x80 | ((c >> 12) & 0x3F));
        u[2] = (char)(0x80 | ((c >> 6) & 0x3F));
        u[3] = (char)(0x80 | (c & 0x3F));
        dbuf_addn(b, u, 4);
    }
}

/*---------------------------------------------------------------------------*/

static const uint16_t i_CP1252[32] = {0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
                                      0x2039, 0x0152, 0x8D, 0x017D, 0x8F, 0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
                                      0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178};

char *dfm_cp1252(const char *bytes, uint32_t size)
{
    DBuf b = {NULL, 0, 0};
    uint32_t i;
    for (i = 0; i < size; ++i)
    {
        unsigned char c = (unsigned char)bytes[i];
        i_utf8(&b, c >= 0x80 && c < 0xA0 ? i_CP1252[c - 0x80] : c);
    }
    return dbuf_take(&b);
}

/*---------------------------------------------------------------------------*/

/* UTF-16 code units (a surrogate pair as one) into UTF-8 */
static void i_utf16(DBuf *b, const uint32_t *u, int n)
{
    int i;
    for (i = 0; i < n; ++i)
    {
        uint32_t c = u[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000)
        {
            c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00);
            ++i;
        }
        i_utf8(b, c);
    }
}

/*---------------------------------------------------------------------------*/

static int i_valid_utf8(const unsigned char *s, uint32_t size, int *nonascii)
{
    uint32_t i = 0;
    *nonascii = 0;
    while (i < size)
    {
        unsigned char c = s[i];
        int n = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
        int k;
        if (n < 0 || i + (uint32_t)n >= size + (n == 0 ? 1u : 0u))
            return 0;
        if (n > 0)
            *nonascii = 1;
        for (k = 1; k <= n; ++k)
        {
            if (i + (uint32_t)k >= size || (s[i + k] & 0xC0) != 0x80)
                return 0;
        }
        i += (uint32_t)n + 1;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static DVal *i_val(dvk_t k)
{
    DVal *v = calloc(1, sizeof(DVal));
    v->k = k;
    return v;
}

/*---------------------------------------------------------------------------*/

static void i_val_free(DVal *v)
{
    int i;
    if (v == NULL)
        return;
    free(v->s);
    for (i = 0; i < v->nitems; ++i)
        i_val_free(v->items[i]);
    free(v->items);
    for (i = 0; i < v->ncoll; ++i)
        dfm_free(v->coll[i]);
    free(v->coll);
    free(v);
}

/*---------------------------------------------------------------------------*/

void dfm_free(DObj *o)
{
    int i;
    if (o == NULL)
        return;
    free(o->name);
    free(o->cls);
    for (i = 0; i < o->nprops; ++i)
    {
        free(o->props[i].name);
        i_val_free(o->props[i].v);
    }
    free(o->props);
    for (i = 0; i < o->nkids; ++i)
        dfm_free(o->kids[i]);
    free(o->kids);
    free(o);
}

/*---------------------------------------------------------------------------*/

static void i_add_item(DVal *v, DVal *item)
{
    v->items = realloc(v->items, sizeof(DVal *) * (size_t)(v->nitems + 1));
    v->items[v->nitems++] = item;
}

static void i_add_coll(DVal *v, DObj *item)
{
    v->coll = realloc(v->coll, sizeof(DObj *) * (size_t)(v->ncoll + 1));
    v->coll[v->ncoll++] = item;
}

static void i_add_prop(DObj *o, char *name, DVal *v)
{
    if (o->nprops == o->cprops)
    {
        o->cprops = o->cprops == 0 ? 8 : o->cprops * 2;
        o->props = realloc(o->props, sizeof(DProp) * (size_t)o->cprops);
    }
    o->props[o->nprops].name = name;
    o->props[o->nprops].v = v;
    o->nprops++;
}

static void i_add_kid(DObj *o, DObj *kid)
{
    if (o->nkids == o->ckids)
    {
        o->ckids = o->ckids == 0 ? 8 : o->ckids * 2;
        o->kids = realloc(o->kids, sizeof(DObj *) * (size_t)o->ckids);
    }
    o->kids[o->nkids++] = kid;
}

/*---------------------------------------------------------------------------*/

const DVal *dfm_prop(const DObj *o, const char *name)
{
    int i;
    for (i = 0; o != NULL && i < o->nprops; ++i)
    {
        if (dfm_eq(o->props[i].name, name))
            return o->props[i].v;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

const char *dfm_str(const DObj *o, const char *name)
{
    const DVal *v = dfm_prop(o, name);
    return v != NULL && (v->k == DV_STR || v->k == DV_IDENT) ? v->s : NULL;
}

/*---------------------------------------------------------------------------*/

int64_t dfm_int(const DObj *o, const char *name, int64_t def)
{
    const DVal *v = dfm_prop(o, name);
    if (v != NULL && v->k == DV_INT)
        return v->i;
    if (v != NULL && v->k == DV_FLOAT)
        return (int64_t)floor(v->f + 0.5);
    return def;
}

/*---------------------------------------------------------------------------*/

int dfm_bool(const DObj *o, const char *name, int def)
{
    const DVal *v = dfm_prop(o, name);
    if (v != NULL && v->k == DV_IDENT && dfm_eq(v->s, "True"))
        return 1;
    if (v != NULL && v->k == DV_IDENT && dfm_eq(v->s, "False"))
        return 0;
    return def;
}

/*---------------------------------------------------------------------------*/

int dfm_inset(const DObj *o, const char *name, const char *ident)
{
    const DVal *v = dfm_prop(o, name);
    int i;
    for (i = 0; v != NULL && v->k == DV_SET && i < v->nitems; ++i)
    {
        if (dfm_eq(v->items[i]->s, ident))
            return 1;
    }
    return 0;
}

/*===========================================================================*/
/* The text form */

typedef struct _tscan_t TScan;
struct _tscan_t
{
    const char *p;
    const char *end;
    int line;
    int unicode;
    FPtr_dfm_decode decode;
    char *error;
};

/*---------------------------------------------------------------------------*/

static void i_terror(TScan *s, const char *what)
{
    if (s->error == NULL)
    {
        char text[256];
        snprintf(text, sizeof(text), "line %d: %s", s->line, what);
        s->error = dfm_strdup(text);
    }
    s->p = s->end;
}

/*---------------------------------------------------------------------------*/

static void i_skip(TScan *s)
{
    while (s->p < s->end && (*s->p == ' ' || *s->p == '\t' || *s->p == '\r' || *s->p == '\n'))
    {
        if (*s->p == '\n')
            s->line++;
        s->p++;
    }
}

/*---------------------------------------------------------------------------*/

static int i_isid(char c, int first)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (!first && c >= '0' && c <= '9');
}

/*---------------------------------------------------------------------------*/

/* A name, dots inside (Font.Style); NULL for none */
static char *i_tname(TScan *s)
{
    const char *start;
    i_skip(s);
    if (s->p >= s->end || !i_isid(*s->p, 1))
        return NULL;
    start = s->p;
    while (s->p < s->end && (i_isid(*s->p, 0) || (*s->p == '.' && s->p + 1 < s->end && i_isid(s->p[1], 1))))
        s->p++;
    return i_strndup(start, (size_t)(s->p - start));
}

/*---------------------------------------------------------------------------*/

static int i_tword(TScan *s, const char *word)
{
    const char *at = s->p;
    int line = s->line;
    char *w = i_tname(s);
    int is = w != NULL && dfm_eq(w, word);
    free(w);
    if (!is)
    {
        s->p = at;
        s->line = line;
    }
    return is;
}

/*---------------------------------------------------------------------------*/

static int i_tchar(TScan *s, char c)
{
    i_skip(s);
    if (s->p < s->end && *s->p == c)
    {
        s->p++;
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* 'abc'#13#10'def' + ... : the string, UTF-8 */
static DVal *i_tstring(TScan *s)
{
    DBuf raw = {NULL, 0, 0};
    uint32_t units[2] = {0, 0};
    DVal *v = i_val(DV_STR);
    /* the pieces touch ('a'#13'b'); a + joins the next line's */
    i_skip(s);
    for (;;)
    {
        if (s->p < s->end && *s->p == '\'')
        {
            s->p++;
            for (;;)
            {
                if (s->p >= s->end || *s->p == '\n')
                {
                    i_terror(s, "a string with no end");
                    break;
                }
                if (*s->p == '\'')
                {
                    if (s->p + 1 < s->end && s->p[1] == '\'')
                    {
                        dbuf_addn(&raw, "'", 1);
                        s->p += 2;
                        continue;
                    }
                    s->p++;
                    break;
                }
                dbuf_addn(&raw, s->p, 1);
                s->p++;
            }
        }
        else if (s->p < s->end && *s->p == '#')
        {
            uint32_t c = 0;
            s->p++;
            if (s->p < s->end && *s->p == '$')
            {
                s->p++;
                while (s->p < s->end && ((*s->p >= '0' && *s->p <= '9') || (*s->p >= 'a' && *s->p <= 'f') || (*s->p >= 'A' && *s->p <= 'F')))
                {
                    c = c * 16 + (uint32_t)(*s->p <= '9' ? *s->p - '0' : (*s->p | 32) - 'a' + 10);
                    s->p++;
                }
            }
            else
            {
                while (s->p < s->end && *s->p >= '0' && *s->p <= '9')
                {
                    c = c * 10 + (uint32_t)(*s->p - '0');
                    s->p++;
                }
            }
            if (!s->unicode || c < 0x80)
            {
                char byte = (char)c;
                dbuf_addn(&raw, &byte, 1);
            }
            else if (c >= 0xD800 && c < 0xDC00)
            {
                units[0] = c;
            }
            else if (c >= 0xDC00 && c < 0xE000 && units[0] != 0)
            {
                units[1] = c;
                i_utf16(&raw, units, 2);
                units[0] = 0;
            }
            else
            {
                i_utf8(&raw, c);
            }
        }
        else
        {
            /* "+" (after spaces): the string goes on, in the next line */
            const char *at = s->p;
            int line = s->line;
            while (s->p < s->end && (*s->p == ' ' || *s->p == '\t'))
                s->p++;
            if (s->p < s->end && *s->p == '+')
            {
                s->p++;
                i_skip(s);
                continue;
            }
            s->p = at;
            s->line = line;
            break;
        }
    }
    if (s->unicode)
        v->s = dbuf_take(&raw);
    else
    {
        v->s = s->decode(raw.p != NULL ? raw.p : "", (uint32_t)raw.len);
        dbuf_free(&raw);
    }
    return v;
}

/*---------------------------------------------------------------------------*/

static DObj *i_tobject(TScan *s, int inherited, int isinline);

static DVal *i_tvalue(TScan *s)
{
    i_skip(s);
    if (s->p >= s->end)
    {
        i_terror(s, "a value expected");
        return i_val(DV_NIL);
    }
    if (*s->p == '\'' || *s->p == '#')
        return i_tstring(s);
    if (*s->p == '-' || *s->p == '$' || (*s->p >= '0' && *s->p <= '9'))
    {
        const char *start = s->p;
        int neg = 0, isfloat = 0;
        DVal *v;
        if (*s->p == '-')
        {
            neg = 1;
            s->p++;
        }
        if (s->p < s->end && *s->p == '$')
        {
            uint64_t n = 0;
            s->p++;
            while (s->p < s->end && ((*s->p >= '0' && *s->p <= '9') || (*s->p >= 'a' && *s->p <= 'f') || (*s->p >= 'A' && *s->p <= 'F')))
            {
                n = n * 16 + (uint64_t)(*s->p <= '9' ? *s->p - '0' : (*s->p | 32) - 'a' + 10);
                s->p++;
            }
            v = i_val(DV_INT);
            v->i = neg ? -(int64_t)n : (int64_t)n;
            return v;
        }
        while (s->p < s->end && ((*s->p >= '0' && *s->p <= '9') || *s->p == '.' || *s->p == 'e' || *s->p == 'E' ||
                                 ((*s->p == '+' || *s->p == '-') && (s->p[-1] == 'e' || s->p[-1] == 'E'))))
        {
            if (*s->p == '.' || *s->p == 'e' || *s->p == 'E')
                isfloat = 1;
            s->p++;
        }
        /* 1.5s (Single), 1.5d, 1.5c (Currency) */
        if (s->p < s->end && (*s->p == 's' || *s->p == 'd' || *s->p == 'c' || *s->p == 'S' || *s->p == 'D' || *s->p == 'C'))
            s->p++;
        {
            char *num = i_strndup(start, (size_t)(s->p - start));
            if (isfloat)
            {
                v = i_val(DV_FLOAT);
                v->f = strtod(num, NULL);
            }
            else
            {
                v = i_val(DV_INT);
                v->i = strtoll(num, NULL, 10);
            }
            free(num);
        }
        return v;
    }
    if (*s->p == '[')
    {
        DVal *v = i_val(DV_SET);
        s->p++;
        while (!i_tchar(s, ']'))
        {
            char *w = i_tname(s);
            DVal *item;
            if (w == NULL)
            {
                i_terror(s, "a set's element expected");
                break;
            }
            item = i_val(DV_IDENT);
            item->s = w;
            i_add_item(v, item);
            i_tchar(s, ',');
        }
        return v;
    }
    if (*s->p == '(')
    {
        DVal *v = i_val(DV_LIST);
        s->p++;
        while (!i_tchar(s, ')') && s->p < s->end)
            i_add_item(v, i_tvalue(s));
        return v;
    }
    if (*s->p == '{')
    {
        DVal *v = i_val(DV_BIN);
        DBuf b = {NULL, 0, 0};
        int hi = -1;
        s->p++;
        while (s->p < s->end && *s->p != '}')
        {
            char c = *s->p++;
            int d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
            if (c == '\n')
                s->line++;
            if (d < 0)
                continue;
            if (hi < 0)
                hi = d;
            else
            {
                char byte = (char)(hi * 16 + d);
                dbuf_addn(&b, &byte, 1);
                hi = -1;
            }
        }
        if (s->p < s->end)
            s->p++;
        v->n = (int)b.len;
        v->s = dbuf_take(&b);
        return v;
    }
    if (*s->p == '<')
    {
        DVal *v = i_val(DV_COLL);
        s->p++;
        while (!i_tchar(s, '>') && s->p < s->end)
        {
            DObj *item;
            if (!i_tword(s, "item"))
            {
                i_terror(s, "a collection's item expected");
                break;
            }
            /* item [order]: the order left out */
            if (i_tchar(s, '['))
            {
                while (s->p < s->end && *s->p != ']')
                    s->p++;
                i_tchar(s, ']');
            }
            item = calloc(1, sizeof(DObj));
            item->name = dfm_strdup("");
            item->cls = dfm_strdup("");
            while (!i_tword(s, "end") && s->p < s->end)
            {
                char *name = i_tname(s);
                if (name == NULL || !i_tchar(s, '='))
                {
                    free(name);
                    i_terror(s, "a property expected");
                    break;
                }
                i_add_prop(item, name, i_tvalue(s));
            }
            i_add_coll(v, item);
        }
        return v;
    }
    {
        char *w = i_tname(s);
        DVal *v;
        if (w == NULL)
        {
            i_terror(s, "a value expected");
            return i_val(DV_NIL);
        }
        v = i_val(dfm_eq(w, "nil") ? DV_NIL : DV_IDENT);
        v->s = w;
        return v;
    }
}

/*---------------------------------------------------------------------------*/

/* After object/inherited/inline: Name: TClass [index], its properties and objects, end */
static DObj *i_tobject(TScan *s, int inherited, int isinline)
{
    DObj *o = calloc(1, sizeof(DObj));
    char *first = i_tname(s);
    o->inherited = inherited;
    o->isinline = isinline;
    if (first == NULL)
    {
        i_terror(s, "a name expected");
        o->name = dfm_strdup("");
        o->cls = dfm_strdup("");
        return o;
    }
    if (i_tchar(s, ':'))
    {
        o->name = first;
        o->cls = i_tname(s);
        if (o->cls == NULL)
        {
            i_terror(s, "a class expected");
            o->cls = dfm_strdup("");
        }
    }
    else
    {
        o->name = dfm_strdup("");
        o->cls = first;
    }
    if (i_tchar(s, '['))
    {
        while (s->p < s->end && *s->p >= '0' && *s->p <= '9' && o->place < 100000)
            o->place = o->place * 10 + (*s->p++ - '0');
        o->place++;
        while (s->p < s->end && *s->p != ']')
            s->p++;
        i_tchar(s, ']');
    }
    while (s->p < s->end)
    {
        const char *at;
        int line;
        char *name;
        i_skip(s);
        at = s->p;
        line = s->line;
        name = i_tname(s);
        if (name == NULL)
        {
            i_terror(s, "a property or object expected");
            break;
        }
        if (dfm_eq(name, "end"))
        {
            free(name);
            return o;
        }
        if (dfm_eq(name, "object") || dfm_eq(name, "inherited") || dfm_eq(name, "inline"))
        {
            /* "inherited" as a property name has an = after it */
            if (!i_tchar(s, '='))
            {
                i_add_kid(o, i_tobject(s, dfm_eq(name, "inherited"), dfm_eq(name, "inline")));
                free(name);
                continue;
            }
            s->p = at;
            s->line = line;
            free(name);
            name = i_tname(s);
        }
        if (!i_tchar(s, '='))
        {
            free(name);
            i_terror(s, "'=' expected");
            break;
        }
        i_add_prop(o, name, i_tvalue(s));
    }
    if (s->error == NULL)
        i_terror(s, "'end' expected");
    return o;
}

/*---------------------------------------------------------------------------*/

static DObj *i_read_text(const char *data, uint32_t size, FPtr_dfm_decode decode, char **error)
{
    TScan s;
    DObj *o = NULL;
    int nonascii = 0;
    uint32_t i;
    memset(&s, 0, sizeof(s));
    s.p = data;
    s.end = data + size;
    s.line = 1;
    s.decode = decode;
    /* UTF-8 (a BOM, or valid UTF-8 past ASCII), or a character past #255: Delphi 2009's */
    if (size >= 3 && (unsigned char)data[0] == 0xEF && (unsigned char)data[1] == 0xBB && (unsigned char)data[2] == 0xBF)
    {
        s.p += 3;
        s.unicode = 1;
    }
    else if (i_valid_utf8((const unsigned char *)data, size, &nonascii) && nonascii)
    {
        s.unicode = 1;
    }
    for (i = 0; i + 1 < size && !s.unicode; ++i)
    {
        if (data[i] == '#' && data[i + 1] >= '0' && data[i + 1] <= '9' && atoi(data + i + 1) > 255)
            s.unicode = 1;
    }
    if (i_tword(&s, "object"))
        o = i_tobject(&s, 0, 0);
    else if (i_tword(&s, "inherited"))
        o = i_tobject(&s, 1, 0);
    else if (i_tword(&s, "inline"))
        o = i_tobject(&s, 0, 1);
    else
        i_terror(&s, "'object' expected");
    if (s.error != NULL)
    {
        dfm_free(o);
        *error = s.error;
        return NULL;
    }
    return o;
}

/*===========================================================================*/
/* The binary form */

typedef struct _bscan_t BScan;
struct _bscan_t
{
    const unsigned char *p;
    const unsigned char *end;
    FPtr_dfm_decode decode;
    int bad;
};

/*---------------------------------------------------------------------------*/

static int i_need(BScan *s, size_t n)
{
    if (s->bad || (size_t)(s->end - s->p) < n)
    {
        s->bad = 1;
        return 0;
    }
    return 1;
}

static unsigned i_byte(BScan *s)
{
    return i_need(s, 1) ? *s->p++ : 0;
}

static uint32_t i_u32(BScan *s)
{
    uint32_t n;
    if (!i_need(s, 4))
        return 0;
    n = (uint32_t)s->p[0] | ((uint32_t)s->p[1] << 8) | ((uint32_t)s->p[2] << 16) | ((uint32_t)s->p[3] << 24);
    s->p += 4;
    return n;
}

static uint64_t i_u64(BScan *s)
{
    uint64_t lo = i_u32(s);
    uint64_t hi = i_u32(s);
    return lo | (hi << 32);
}

/*---------------------------------------------------------------------------*/

/* A short string (its length in a byte), as it is */
static char *i_short(BScan *s)
{
    unsigned n = i_byte(s);
    char *r;
    if (!i_need(s, n))
        return dfm_strdup("");
    r = i_strndup((const char *)s->p, n);
    s->p += n;
    return r;
}

/*---------------------------------------------------------------------------*/

/* ANSI bytes: UTF-8 when they are, else the caller's code page */
static char *i_ansi(BScan *s, uint32_t n)
{
    int nonascii = 0;
    char *r;
    if (!i_need(s, n))
        return dfm_strdup("");
    if (i_valid_utf8(s->p, n, &nonascii))
        r = i_strndup((const char *)s->p, n);
    else
        r = s->decode((const char *)s->p, n);
    s->p += n;
    return r;
}

/*---------------------------------------------------------------------------*/

static void i_bprops(BScan *s, DObj *o);

/* TValueType: vaNull 0, vaList 1, vaInt8 2, vaInt16 3, vaInt32 4, vaExtended 5, vaString 6, vaIdent 7,
   vaFalse 8, vaTrue 9, vaBinary 10, vaSet 11, vaLString 12, vaNil 13, vaCollection 14, vaSingle 15,
   vaCurrency 16, vaDate 17, vaWString 18, vaInt64 19, vaUTF8String 20, vaDouble 21 */
static DVal *i_bvalue(BScan *s, unsigned type)
{
    DVal *v;
    switch (type)
    {
    case 1:
        v = i_val(DV_LIST);
        while (!s->bad && i_need(s, 1) && *s->p != 0)
            i_add_item(v, i_bvalue(s, i_byte(s)));
        i_byte(s);
        return v;
    case 2:
        v = i_val(DV_INT);
        v->i = (int8_t)i_byte(s);
        return v;
    case 3:
        v = i_val(DV_INT);
        {
            unsigned lo = i_byte(s), hi = i_byte(s);
            v->i = (int16_t)(lo | (hi << 8));
        }
        return v;
    case 4:
        v = i_val(DV_INT);
        v->i = (int32_t)i_u32(s);
        return v;
    case 19:
        v = i_val(DV_INT);
        v->i = (int64_t)i_u64(s);
        return v;
    case 5:
        v = i_val(DV_FLOAT);
        if (i_need(s, 10))
        {
            /* 80-bit extended: a 64-bit mantissa with its integer bit, a 15-bit exponent and the sign */
            uint64_t m = 0;
            int k, e = (int)(s->p[8] | ((s->p[9] & 0x7F) << 8));
            for (k = 7; k >= 0; --k)
                m = (m << 8) | s->p[k];
            v->f = (m == 0 && e == 0) ? 0.0 : ldexp((double)m, e - 16383 - 63);
            if (s->p[9] & 0x80)
                v->f = -v->f;
            s->p += 10;
        }
        return v;
    case 15:
        v = i_val(DV_FLOAT);
        {
            uint32_t u = i_u32(s);
            float f;
            memcpy(&f, &u, 4);
            v->f = f;
        }
        return v;
    case 16:
        v = i_val(DV_FLOAT);
        v->f = (double)(int64_t)i_u64(s) / 10000.0;
        return v;
    case 17:
    case 21:
        v = i_val(DV_FLOAT);
        {
            uint64_t u = i_u64(s);
            memcpy(&v->f, &u, 8);
        }
        return v;
    case 6:
        v = i_val(DV_STR);
        v->s = i_ansi(s, i_byte(s));
        return v;
    case 12:
        v = i_val(DV_STR);
        v->s = i_ansi(s, i_u32(s));
        return v;
    case 20:
        v = i_val(DV_STR);
        {
            uint32_t n = i_u32(s);
            v->s = i_need(s, n) ? i_strndup((const char *)s->p, n) : dfm_strdup("");
            if (!s->bad)
                s->p += n;
        }
        return v;
    case 18:
        v = i_val(DV_STR);
        {
            uint32_t n = i_u32(s), k;
            DBuf b = {NULL, 0, 0};
            uint32_t *u;
            if (n > (uint32_t)(s->end - s->p) / 2)
            {
                s->bad = 1;
                n = 0;
            }
            u = malloc(sizeof(uint32_t) * (n + 1));
            for (k = 0; k < n; ++k)
                u[k] = s->p[2 * k] | ((uint32_t)s->p[2 * k + 1] << 8);
            s->p += 2 * n;
            i_utf16(&b, u, (int)n);
            free(u);
            v->s = dbuf_take(&b);
        }
        return v;
    case 7:
        v = i_val(DV_IDENT);
        v->s = i_short(s);
        return v;
    case 8:
    case 9:
        v = i_val(DV_IDENT);
        v->s = dfm_strdup(type == 9 ? "True" : "False");
        return v;
    case 13:
        v = i_val(DV_NIL);
        v->s = dfm_strdup("nil");
        return v;
    case 10:
        v = i_val(DV_BIN);
        {
            uint32_t n = i_u32(s);
            v->s = i_need(s, n) ? i_strndup((const char *)s->p, n) : dfm_strdup("");
            v->n = s->bad ? 0 : (int)n;
            if (!s->bad)
                s->p += n;
        }
        return v;
    case 11:
        v = i_val(DV_SET);
        for (;;)
        {
            char *w = i_short(s);
            DVal *item;
            if (*w == '\0' || s->bad)
            {
                free(w);
                break;
            }
            item = i_val(DV_IDENT);
            item->s = w;
            i_add_item(v, item);
        }
        return v;
    case 14:
        v = i_val(DV_COLL);
        while (!s->bad && i_need(s, 1) && *s->p != 0)
        {
            DObj *item;
            unsigned t = i_byte(s);
            /* an item's order (an integer), then its properties as a list */
            if (t == 2 || t == 3 || t == 4)
            {
                i_val_free(i_bvalue(s, t));
                t = i_byte(s);
            }
            if (t != 1)
            {
                s->bad = 1;
                break;
            }
            item = calloc(1, sizeof(DObj));
            item->name = dfm_strdup("");
            item->cls = dfm_strdup("");
            i_bprops(s, item);
            i_add_coll(v, item);
        }
        i_byte(s);
        return v;
    default:
        s->bad = 1;
        return i_val(DV_NIL);
    }
}

/*---------------------------------------------------------------------------*/

/* Properties up to an empty name (its zero byte read) */
static void i_bprops(BScan *s, DObj *o)
{
    while (!s->bad && i_need(s, 1) && *s->p != 0)
    {
        char *name = i_short(s);
        i_add_prop(o, name, i_bvalue(s, i_byte(s)));
    }
    i_byte(s);
}

/*---------------------------------------------------------------------------*/

static DObj *i_bobject(BScan *s, int depth)
{
    DObj *o = calloc(1, sizeof(DObj));
    if (i_need(s, 1) && (*s->p & 0xF0) == 0xF0)
    {
        /* filer flags: ffInherited 1, ffChildPos 2 (a position follows), ffInline 4 */
        unsigned flags = i_byte(s) & 0x0F;
        o->inherited = (flags & 1) != 0;
        o->isinline = (flags & 4) != 0;
        if (flags & 2)
        {
            DVal *v = i_bvalue(s, i_byte(s));
            if (v != NULL && v->k == DV_INT && v->i >= 0 && v->i < 100000)
                o->place = (int)v->i + 1;
            i_val_free(v);
        }
    }
    o->cls = i_short(s);
    o->name = i_short(s);
    i_bprops(s, o);
    while (!s->bad && i_need(s, 1) && *s->p != 0 && depth < 64)
        i_add_kid(o, i_bobject(s, depth + 1));
    i_byte(s);
    return o;
}

/*---------------------------------------------------------------------------*/

DObj *dfm_read(const char *data, uint32_t size, FPtr_dfm_decode decode, char **error)
{
    uint32_t i;
    *error = NULL;
    if (decode == NULL)
        decode = dfm_cp1252;
    /* binary: TPF0, after a resource header (FF 0A 00 <name> ...) on disk */
    for (i = 0; i + 4 <= size && i < 128; ++i)
    {
        if (memcmp(data + i, "TPF0", 4) == 0 && (i == 0 || (unsigned char)data[0] == 0xFF))
        {
            BScan s;
            DObj *o;
            s.p = (const unsigned char *)data + i + 4;
            s.end = (const unsigned char *)data + size;
            s.decode = decode;
            s.bad = 0;
            o = i_bobject(&s, 0);
            if (s.bad)
            {
                dfm_free(o);
                *error = dfm_strdup("a binary form that cannot be read");
                return NULL;
            }
            return o;
        }
    }
    return i_read_text(data, size, decode, error);
}
