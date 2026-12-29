/*
 * AES-X
 * gxrt: JSON (A13 V6): JSON.Parse(text) and JSON.Stringify(value [, indent])
 *
 * An object is a Dictionary, its keys in the text's order; an array is a Collection; a number a Long, a LongLong or
 * a Double; true, false and null Boolean and Null. Stringify takes those and arrays, Dates (ISO 8601: a String in
 * JSON) and Empty (null). A fault in the text is error 5, its description says where.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    i_DEPTH = 500
};

/* What Parse reads: p moves on; why is the first fault, at p */
typedef struct
{
    const char *start;
    const char *p;
    const char *end;
    const char *why;
    int depth;
} i_In;

/*---------------------------------------------------------------------------*/

static int i_fault(i_In *in, const char *why)
{
    if (in->why == NULL)
        in->why = why;
    return 0;
}

static void i_blanks(i_In *in)
{
    while (in->p < in->end && (*in->p == ' ' || *in->p == '\t' || *in->p == '\r' || *in->p == '\n'))
        ++in->p;
}

/* c comes next, after blanks: passed over */
static int i_next(i_In *in, char c)
{
    i_blanks(in);
    if (in->p >= in->end || *in->p != c)
        return 0;
    ++in->p;
    return 1;
}

/*---------------------------------------------------------------------------*/

static int i_hex4(i_In *in, uint32_t *cp)
{
    int i;
    *cp = 0;
    for (i = 0; i < 4; ++i, ++in->p)
    {
        char c = in->p < in->end ? *in->p : '\0';
        int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (v < 0)
            return i_fault(in, "\\u takes four hexadecimal digits");
        *cp = *cp * 16 + (uint32_t)v;
    }
    return 1;
}

/* A string: in->p at its '"' */
static int i_text(i_In *in, GxStr *s)
{
    const char *e = in->p + 1;
    char *b;
    int32_t n = 0;
    while (e < in->end && *e != '"')
        e += *e == '\\' && e + 1 < in->end ? 2 : 1;
    if (e >= in->end)
        return i_fault(in, "this string has no end");
    b = i_alloc((size_t)(e - in->p) + 4);
    ++in->p;
    while (in->p < e)
    {
        char c = *in->p;
        if ((unsigned char)c < 0x20)
        {
            free(b);
            return i_fault(in, "a control character in a string is written \\n, \\t or \\u...");
        }
        ++in->p;
        if (c == '\\')
        {
            uint32_t cp;
            c = *in->p++;
            switch (c)
            {
            case '"':
            case '\\':
            case '/':
                break;
            case 'b':
                c = '\b';
                break;
            case 'f':
                c = '\f';
                break;
            case 'n':
                c = '\n';
                break;
            case 'r':
                c = '\r';
                break;
            case 't':
                c = '\t';
                break;
            case 'u':
                if (!i_hex4(in, &cp))
                {
                    free(b);
                    return 0;
                }
                if (cp >= 0xD800 && cp <= 0xDBFF && e - in->p >= 6 && in->p[0] == '\\' && in->p[1] == 'u')
                {
                    const char *at = in->p;
                    uint32_t low;
                    in->p += 2;
                    if (!i_hex4(in, &low))
                    {
                        free(b);
                        return 0;
                    }
                    if (low >= 0xDC00 && low <= 0xDFFF)
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                    else
                        in->p = at;
                }
                n += i_encode(cp, b + n);
                continue;
            default:
                in->p -= 2;
                free(b);
                return i_fault(in, "an unknown \\ in a string");
            }
        }
        b[n++] = c;
    }
    in->p = e + 1;
    *s = n > 0 ? gx_snew(b, n) : NULL;
    free(b);
    return 1;
}

/*---------------------------------------------------------------------------*/

static int i_number(i_In *in, GxVar *v)
{
    const char *s = in->p, *p = s;
    char t[64], *b = t;
    int whole = 1;
    size_t n;
#define i_DIGIT(p) ((p) < in->end && *(p) >= '0' && *(p) <= '9')
    if (*p == '-')
        ++p;
    if (!i_DIGIT(p))
        return i_fault(in, *s == '-' ? "a digit goes after this '-'" : "a value goes here");
    if (*p == '0' && i_DIGIT(p + 1))
        return i_fault(in, "a number does not start with 0");
    while (i_DIGIT(p))
        ++p;
    if (p < in->end && *p == '.')
    {
        whole = 0;
        ++p;
        if (!i_DIGIT(p))
        {
            in->p = p;
            return i_fault(in, "a digit goes after the point");
        }
        while (i_DIGIT(p))
            ++p;
    }
    if (p < in->end && (*p == 'e' || *p == 'E'))
    {
        whole = 0;
        ++p;
        if (p < in->end && (*p == '+' || *p == '-'))
            ++p;
        if (!i_DIGIT(p))
        {
            in->p = p;
            return i_fault(in, "a digit goes in the exponent");
        }
        while (i_DIGIT(p))
            ++p;
    }
#undef i_DIGIT
    n = (size_t)(p - s);
    if (whole && n <= (*s == '-' ? 20u : 19u))
    {
        int64_t x = 0;
        int neg = *s == '-', over = 0;
        for (p = s + neg; p < s + n; ++p)
            over |= __builtin_mul_overflow(x, (int64_t)10, &x) || __builtin_sub_overflow(x, (int64_t)(*p - '0'), &x);
        if (!over && (neg || x != INT64_MIN))
        {
            if (!neg)
                x = -x;
            *v = gx_vfromi(x, x >= INT32_MIN && x <= INT32_MAX ? GXV_LONG : GXV_LONGLONG);
            in->p = s + n;
            return 1;
        }
    }
    if (n >= sizeof(t))
        b = i_alloc(n + 1);
    memcpy(b, s, n);
    b[n] = '\0';
    *v = gx_vfromd(strtod(b, NULL), GXV_DOUBLE);
    if (b != t)
        free(b);
    if (!isfinite(v->u.d))
        return i_fault(in, "a number greater than a Double holds");
    in->p = s + n;
    return 1;
}

/*---------------------------------------------------------------------------*/

static int i_word(i_In *in, const char *word)
{
    size_t n = strlen(word);
    if ((size_t)(in->end - in->p) < n || memcmp(in->p, word, n) != 0)
        return 0;
    in->p += n;
    return 1;
}

/* A value goes into v, an Empty one that its owner has already (so that an error's way out frees it); 0: a fault */
static int i_value(i_In *in, GxVar *v)
{
    char c;
    i_blanks(in);
    c = in->p < in->end ? *in->p : '\0';
    if (c == '{' || c == '[')
    {
        const GxClass *cls = c == '{' ? &gx_dictionary_class : &gx_collection_class;
        char close = c == '{' ? '}' : ']';
        if (++in->depth > i_DEPTH)
            return i_fault(in, "too many objects and arrays in each other");
        ++in->p;
        v->vt = GXV_OBJECT;
        v->u.o = gx_onew(cls);
        if (i_next(in, close))
        {
            --in->depth;
            return 1;
        }
        do
        {
            GxVar a[2] = {{0}}, none = {0};
            int ok = 1;
            if (c == '{')
            {
                i_blanks(in);
                if (in->p >= in->end || *in->p != '"')
                    return i_fault(in, "a name in \"\" goes here");
                a[0].vt = GXV_STRING;
                if (!i_text(in, &a[0].u.s))
                    return 0;
                if (!i_next(in, ':'))
                {
                    gx_vfree(&a[0]);
                    return i_fault(in, "a ':' goes here");
                }
            }
            ok = i_value(in, &a[1]);
            if (ok && c == '{')
                cls->invoke(v->u.o, "Item", a[1].vt == GXV_OBJECT ? GX_SET : GX_LET, 2, a, &none);
            else if (ok)
                cls->invoke(v->u.o, "Add", GX_METHOD, 1, &a[1], &none);
            gx_vfree(&a[0]);
            gx_vfree(&a[1]);
            if (!ok)
                return 0;
        } while (i_next(in, ','));
        if (!i_next(in, close))
            return i_fault(in, c == '{' ? "a ',' or a '}' goes here" : "a ',' or a ']' goes here");
        --in->depth;
        return 1;
    }
    if (c == '"')
    {
        GxStr s = NULL;
        if (!i_text(in, &s))
            return 0;
        *v = gx_vfroms(s);
        gx_sfree(&s);
        return 1;
    }
    if (i_word(in, "true"))
        *v = gx_vfromb(-1);
    else if (i_word(in, "false"))
        *v = gx_vfromb(0);
    else if (i_word(in, "null"))
        *v = gx_vnull();
    else if (c == '\0' && in->p >= in->end)
        return i_fault(in, "a value goes here, and the text ends");
    else
        return i_number(in, v);
    return 1;
}

/*---------------------------------------------------------------------------*/

static GxVar i_parse(GxStr s)
{
    i_In in = {0};
    GxVar v = {0};
    in.start = in.p = gx_cstr(s);
    in.end = in.start + (s != NULL ? s->len : 0);
    if (in.end - in.p >= 3 && memcmp(in.p, "\xEF\xBB\xBF", 3) == 0)
        in.p += 3;
    if (i_value(&in, &v))
    {
        i_blanks(&in);
        if (in.p < in.end)
            i_fault(&in, "nothing goes after the value");
    }
    if (in.why != NULL)
    {
        char text[200];
        int line = 1;
        const char *q, *from = in.start;
        for (q = in.start; q < in.p; ++q)
        {
            if (*q == '\n')
            {
                ++line;
                from = q + 1;
            }
        }
        snprintf(text, sizeof(text), "JSON, line %d, column %d: %s", line, (int)i_nchars(from, (int32_t)(in.p - from)) + 1, in.why);
        gx_vfree(&v);
        gx_errtext(5, text);
    }
    return v;
}

/*---------------------------------------------------------------------------*/

/* What Stringify writes */
typedef struct
{
    char *b;
    size_t n;
    size_t cap;
    const char *indent; /* NULL: all in one line */
    int depth;
    int deep; /* too deep, once */
} i_Out;

static void i_put(i_Out *o, const char *s, size_t n)
{
    if (o->n + n + 1 > o->cap)
    {
        size_t cap = (o->n + n + 1) * 2;
        char *b = cap < INT32_MAX ? realloc(o->b, cap) : NULL;
        if (b == NULL)
        {
            free(o->b);
            gx_err(7);
        }
        o->b = b;
        o->cap = cap;
    }
    memcpy(o->b + o->n, s, n);
    o->n += n;
}

static void i_puts(i_Out *o, const char *s)
{
    i_put(o, s, strlen(s));
}

static void i_newline(i_Out *o)
{
    int i;
    if (o->indent == NULL)
        return;
    i_puts(o, "\n");
    for (i = 0; i < o->depth; ++i)
        i_puts(o, o->indent);
}

static void i_quote(i_Out *o, GxStr s)
{
    const char *p = gx_cstr(s), *e = p + (s != NULL ? s->len : 0), *from = p;
    i_puts(o, "\"");
    for (; p < e; ++p)
    {
        unsigned char c = (unsigned char)*p;
        char t[8];
        if (c >= 0x20 && c != '"' && c != '\\')
            continue;
        i_put(o, from, (size_t)(p - from));
        from = p + 1;
        if (c == '"' || c == '\\')
            snprintf(t, sizeof(t), "\\%c", c);
        else if (c == '\n' || c == '\r' || c == '\t' || c == '\b' || c == '\f')
            snprintf(t, sizeof(t), "\\%c", c == '\n' ? 'n' : c == '\r' ? 'r' : c == '\t' ? 't' : c == '\b' ? 'b' : 'f');
        else
            snprintf(t, sizeof(t), "\\u%04x", c);
        i_puts(o, t);
    }
    i_put(o, from, (size_t)(p - from));
    i_puts(o, "\"");
}

/* The fewest digits that give the number back */
static void i_real(i_Out *o, double d, int single)
{
    char t[40], *p;
    int digits = single ? 6 : 15, most = single ? 9 : 17;
    do
        snprintf(t, sizeof(t), "%.*g", digits, d);
    while ((single ? (double)strtof(t, NULL) != d : strtod(t, NULL) != d) && digits++ < most);
    for (p = t; *p != '\0'; ++p)
        if (*p == ',')
            *p = '.';
    i_puts(o, t);
}

/*---------------------------------------------------------------------------*/

/* 0: a value JSON has no way to write (the caller raises, after its own clean-up) */
static int i_write(i_Out *o, GxVar v);

static int i_list(i_Out *o, GxArray *a, GxArray *keys)
{
    int64_t i, n = a != NULL ? gx_acount(a) : 0;
    int ok = 1;
    if (++o->depth > i_DEPTH)
    {
        o->deep = 1;
        return 0;
    }
    i_puts(o, keys != NULL ? "{" : "[");
    for (i = 0; ok && i < n; ++i)
    {
        GxVar x;
        if (i > 0)
            i_puts(o, ",");
        i_newline(o);
        if (keys != NULL)
        {
            GxVar k = gx_velem(keys, i);
            if (k.vt == GXV_OBJECT || k.vt == GXV_NULL)
                ok = 0;
            else
            {
                GxStr s = gx_v2s(k);
                i_quote(o, s);
                i_puts(o, o->indent != NULL ? ": " : ":");
                gx_sfree(&s);
            }
            gx_vfree(&k);
        }
        x = gx_velem(a, i);
        ok = ok && i_write(o, x);
        gx_vfree(&x);
    }
    --o->depth;
    if (n > 0)
        i_newline(o);
    i_puts(o, keys != NULL ? "}" : "]");
    return ok;
}

/* An array of several dimensions: arrays in arrays, the first index outside */
static int i_dims(i_Out *o, GxArray *a, int dim, int64_t at, int64_t step)
{
    int64_t i;
    int ok = 1;
    if (dim == a->ndims)
    {
        GxVar x = gx_velem(a, at);
        ok = i_write(o, x);
        gx_vfree(&x);
        return ok;
    }
    ++o->depth;
    i_puts(o, "[");
    for (i = 0; ok && i < a->dim[dim].count; ++i)
    {
        if (i > 0)
            i_puts(o, ",");
        i_newline(o);
        ok = i_dims(o, a, dim + 1, at + i * step, step * a->dim[dim].count);
    }
    --o->depth;
    if (a->dim[dim].count > 0)
        i_newline(o);
    i_puts(o, "]");
    return ok;
}

/*---------------------------------------------------------------------------*/

static int i_write(i_Out *o, GxVar v)
{
    char t[40];
    if (v.vt & GXV_ARRAY)
        return v.u.a != NULL && v.u.a->ndims > 1 ? i_dims(o, v.u.a, 0, 0, 1) : i_list(o, v.u.a, NULL);
    if (GXV_ISDEC(v.vt) || v.vt == GXV_CURRENCY)
    {
        GxVar d = gx_vdec(v);
        GxStr s = i_decstr(d);
        i_puts(o, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    switch (v.vt)
    {
    case GXV_EMPTY:
    case GXV_NULL:
        i_puts(o, "null");
        return 1;
    case GXV_BOOLEAN:
        i_puts(o, v.u.i != 0 ? "true" : "false");
        return 1;
    case GXV_BYTE:
    case GXV_INTEGER:
    case GXV_LONG:
    case GXV_LONGLONG:
        snprintf(t, sizeof(t), "%lld", (long long)v.u.i);
        i_puts(o, t);
        return 1;
    case GXV_SINGLE:
    case GXV_DOUBLE:
        if (!isfinite(v.u.d))
            return 0;
        i_real(o, v.u.d, v.vt == GXV_SINGLE);
        return 1;
    case GXV_DATE:
        snprintf(t, sizeof(t), "\"%04d-%02d-%02dT%02d:%02d:%02d\"", gx_year(v.u.d), gx_month(v.u.d), gx_day(v.u.d), gx_hour(v.u.d),
                 gx_minute(v.u.d), gx_second(v.u.d));
        i_puts(o, t);
        return 1;
    case GXV_STRING:
        i_quote(o, v.u.s);
        return 1;
    case GXV_OBJECT:
    {
        GxObj *x = v.u.o;
        int ok = 0;
        if (x == NULL)
        {
            i_puts(o, "null");
            return 1;
        }
        if (x->cls == &gx_dictionary_class)
        {
            GxVar keys = {0}, items = {0};
            x->cls->invoke(x, "Keys", GX_METHOD, 0, NULL, &keys);
            x->cls->invoke(x, "Items", GX_METHOD, 0, NULL, &items);
            ok = i_list(o, items.u.a, keys.u.a);
            gx_vfree(&keys);
            gx_vfree(&items);
        }
        else if (x->cls == &gx_collection_class)
        {
            GxArray *a = gx_oitems(x);
            GxVar items = {0};
            ok = i_list(o, a, NULL);
            items.vt = GXV_ARRAY | GXV_VARIANT;
            items.u.a = a;
            gx_vfree(&items);
        }
        return ok;
    }
    default:
        return 0;
    }
}

/*---------------------------------------------------------------------------*/

static int i_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    (void)o;
    if (gx_ieq(name, "Parse") && (kind & GX_METHOD) && nargs == 1)
    {
        GxStr s = gx_v2s(args[0]);
        i_Hold h;
        GxVar text = {0};
        text.vt = GXV_STRING;
        text.u.s = s;
        i_hold(&h, text);
        *result = i_parse(s);
        i_unhold(&h);
        return 1;
    }
    if (gx_ieq(name, "Stringify") && (kind & GX_METHOD) && (nargs == 1 || nargs == 2))
    {
        i_Out out = {0};
        GxStr indent = NULL;
        int ok;
        if (nargs == 2 && !gx_ismissing(args[1]) && args[1].vt != GXV_EMPTY)
        {
            if (args[1].vt == GXV_STRING)
                indent = gx_sref(args[1].u.s);
            else
            {
                int64_t n = gx_v2ll(args[1]);
                if (n < 0 || n > 40)
                    gx_err(5);
                indent = gx_space((int32_t)n);
            }
        }
        out.indent = indent != NULL && indent->len > 0 ? gx_cstr(indent) : NULL;
        ok = i_write(&out, args[0]);
        gx_sfree(&indent);
        if (!ok)
        {
            free(out.b);
            if (out.deep)
                gx_errtext(5, "JSON: too many objects in each other (does one hold itself?)");
            gx_errtext(13, "JSON takes values, arrays, Dictionary and Collection");
        }
        result->vt = GXV_STRING;
        result->u.s = gx_snew(out.b, (int32_t)out.n);
        free(out.b);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

const GxClass gx_json_class = {"JSON", sizeof(GxObj), NULL, NULL, NULL, i_invoke, NULL};

/* The name JSON alone: one object for all (what a program does with it, it does not change) */
GxObj *gx_json(void)
{
    static GxObj o = {1, 0, &gx_json_class, NULL};
    o.ref = 1 << 30; /* never the last */
    return &o;
}
