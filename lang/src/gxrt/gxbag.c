/*
 * AES-X
 * gxrt: PropertyBag (A13 V7), what a UserControl's ReadProperties and WriteProperties get: ReadProperty,
 * WriteProperty, Contents
 *
 * As text it is a line for each, Name=Value: a number, True or False, #a date#, "a text" ("" a quote in it); that is
 * what a form's file has of its user controls (Props), and Contents gives as bytes. An object can be put in and taken
 * out again, but has no text.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    GxObj base;
    char **name;
    GxVar *v;
    int32_t n;
} i_Bag;

/*---------------------------------------------------------------------------*/

static int32_t i_find(const i_Bag *b, const char *name)
{
    int32_t i;
    for (i = 0; i < b->n; ++i)
        if (gx_ieq(b->name[i], name))
            return i;
    return -1;
}

/*---------------------------------------------------------------------------*/

static void i_drop(i_Bag *b, int32_t at)
{
    free(b->name[at]);
    gx_vfree(&b->v[at]);
    b->n--;
    memmove(&b->name[at], &b->name[at + 1], sizeof(char *) * (size_t)(b->n - at));
    memmove(&b->v[at], &b->v[at + 1], sizeof(GxVar) * (size_t)(b->n - at));
}

/*---------------------------------------------------------------------------*/

static void i_clear(i_Bag *b)
{
    while (b->n > 0)
        i_drop(b, b->n - 1);
    free(b->name);
    free(b->v);
    b->name = NULL;
    b->v = NULL;
}

/*---------------------------------------------------------------------------*/

static void i_put(i_Bag *b, const char *name, size_t len, GxVar v)
{
    char *s = i_alloc(len + 1);
    int32_t at;
    memcpy(s, name, len);
    s[len] = '\0';
    at = i_find(b, s);
    if (at >= 0)
    {
        free(s);
        gx_vset(&b->v[at], v);
        return;
    }
    b->name = realloc(b->name, sizeof(char *) * (size_t)(b->n + 1));
    b->v = realloc(b->v, sizeof(GxVar) * (size_t)(b->n + 1));
    if (b->name == NULL || b->v == NULL)
        gx_err(7);
    b->name[b->n] = s;
    memset(&b->v[b->n], 0, sizeof(GxVar));
    b->n++;
    gx_vset(&b->v[b->n - 1], v);
}

/*---------------------------------------------------------------------------*/

static int i_word(const char *p, const char *word, size_t n)
{
    size_t i;
    for (i = 0; i < n && (p[i] | 0x20) == word[i]; ++i)
        ;
    return i == n;
}

/*---------------------------------------------------------------------------*/

/* A value's text, to e (not in it) */
static GxVar i_value(const char *p, const char *e)
{
    GxVar v;
    GxStr s;
    size_t n;
    memset(&v, 0, sizeof(v));
    while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r'))
        --e;
    n = (size_t)(e - p);
    if (n >= 2 && *p == '"')
    {
        char *t = i_alloc(n + 1);
        size_t k = 0;
        for (++p; p < e; ++p)
        {
            if (*p == '"' && (p + 1 >= e || p[1] != '"'))
                break;
            if (*p == '"')
                ++p;
            t[k++] = *p;
        }
        s = gx_snew(t, (int32_t)k);
        free(t);
        v = gx_vfroms(s);
        gx_sfree(&s);
        return v;
    }
    if (n == 4 && i_word(p, "true", 4))
        return gx_vfromb(GX_B(1));
    if (n == 5 && i_word(p, "false", 5))
        return gx_vfromb(GX_B(0));
    if (n > 2 && *p == '#' && e[-1] == '#')
    {
        s = gx_snew(p + 1, (int32_t)n - 2);
        if (gx_isdate(s))
        {
            v = gx_vfromd(gx_s2date(s), GXV_DATE);
            gx_sfree(&s);
            return v;
        }
        gx_sfree(&s);
    }
    else if (n > 0 && n < 64)
    {
        char t[64], *end;
        memcpy(t, p, n);
        t[n] = '\0';
        if (n > 2 && *t == '&' && (t[1] == 'H' || t[1] == 'h'))
        {
            unsigned long long h = strtoull(t + 2, &end, 16);
            if (*end == '&')
                ++end;
            if (*end == '\0')
                return gx_vfromi((int32_t)(uint32_t)h, GXV_LONG);
        }
        else if ((*t >= '0' && *t <= '9') || *t == '-' || *t == '.')
        {
            double d = strtod(t, &end);
            if (*end == '\0' && end != t)
            {
                if (strpbrk(t, ".eE") == NULL && d >= -2147483648.0 && d <= 2147483647.0)
                    return gx_vfromi((int32_t)d, d >= -32768 && d <= 32767 ? GXV_INTEGER : GXV_LONG);
                return gx_vfromd(d, GXV_DOUBLE);
            }
        }
    }
    s = gx_snew(p, (int32_t)n);
    v = gx_vfroms(s);
    gx_sfree(&s);
    return v;
}

/*---------------------------------------------------------------------------*/

void gx_bag_read(GxObj *bag, const char *text, int32_t len)
{
    i_Bag *b = (i_Bag *)bag;
    const char *p = text, *e = text + len;
    while (p < e)
    {
        const char *name, *eq, *v;
        int quoted;
        GxVar x;
        while (p < e && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))
            ++p;
        name = p;
        while (p < e && *p != '=' && *p != '\n')
            ++p;
        if (p >= e || *p != '=')
            continue; /* (no property) */
        eq = p++;
        while (eq > name && eq[-1] == ' ')
            --eq;
        while (p < e && *p == ' ')
            ++p;
        v = p;
        for (quoted = 0; p < e && (quoted || *p != '\n'); ++p)
            if (*p == '"' && (*v == '"'))
                quoted = !quoted;
        x = i_value(v, p);
        i_put(b, name, (size_t)(eq - name), x);
        gx_vfree(&x);
    }
}

/*---------------------------------------------------------------------------*/

int32_t gx_bag_count(GxObj *bag)
{
    return ((i_Bag *)bag)->n;
}

/*---------------------------------------------------------------------------*/

const char *gx_bag_at(GxObj *bag, int32_t i, GxVar *v)
{
    *v = ((i_Bag *)bag)->v[i];
    return ((i_Bag *)bag)->name[i];
}

/*---------------------------------------------------------------------------*/

typedef struct
{
    char *s;
    size_t n, cap;
} i_Out;

static void i_add(i_Out *o, const char *s, size_t n)
{
    if (o->n + n > o->cap)
    {
        o->cap = (o->n + n) * 2 + 64;
        o->s = realloc(o->s, o->cap);
        if (o->s == NULL)
            gx_err(7);
    }
    memcpy(o->s + o->n, s, n);
    o->n += n;
}

/*---------------------------------------------------------------------------*/

static GxVar i_contents(const i_Bag *b)
{
    i_Out o = {NULL, 0, 0};
    GxVar r;
    int32_t i;
    for (i = 0; i < b->n; ++i)
        if (b->v[i].vt == GXV_OBJECT || (b->v[i].vt & GXV_ARRAY) != 0)
            gx_errtext(13, "a PropertyBag's Contents: an object or an array in it has no text");
    for (i = 0; i < b->n; ++i)
    {
        const GxVar v = b->v[i];
        char t[64];
        i_add(&o, b->name[i], strlen(b->name[i]));
        i_add(&o, "=", 1);
        if (v.vt == GXV_BOOLEAN)
            i_add(&o, gx_v2b(v) ? "True" : "False", gx_v2b(v) ? 4 : 5);
        else if (v.vt == GXV_INTEGER || v.vt == GXV_LONG || v.vt == GXV_BYTE)
        {
            snprintf(t, sizeof(t), "%lld", (long long)gx_v2ll(v));
            i_add(&o, t, strlen(t));
        }
        else if (v.vt == GXV_SINGLE || v.vt == GXV_DOUBLE)
        {
            snprintf(t, sizeof(t), "%.17g", gx_v2d(v));
            if (strpbrk(t, ".eEn") == NULL)
                strcat(t, ".0");
            i_add(&o, t, strlen(t));
        }
        else if (v.vt == GXV_DATE)
        {
            GxStr f = gx_snew("yyyy-mm-dd hh:nn:ss", 19), s = gx_format_v(v, f);
            i_add(&o, "#", 1);
            i_add(&o, gx_cstr(s), strlen(gx_cstr(s)));
            i_add(&o, "#", 1);
            gx_sfree(&s);
            gx_sfree(&f);
        }
        else if (v.vt != GXV_EMPTY && v.vt != GXV_NULL)
        {
            GxStr s = gx_v2s(v);
            const char *p = s != NULL ? gx_cstr(s) : "";
            i_add(&o, "\"", 1);
            for (; *p != '\0'; ++p)
                i_add(&o, *p == '"' ? "\"\"" : p, *p == '"' ? 2 : 1);
            i_add(&o, "\"", 1);
            gx_sfree(&s);
        }
        i_add(&o, "\r\n", 2);
    }
    r = gx_vbytes(o.s, (int32_t)o.n);
    free(o.s);
    return r;
}

/*---------------------------------------------------------------------------*/

static int i_same(GxVar a, GxVar b)
{
    if (a.vt == GXV_OBJECT || b.vt == GXV_OBJECT)
        return a.vt == b.vt && a.u.o == b.u.o;
    if ((a.vt & GXV_ARRAY) != 0 || (b.vt & GXV_ARRAY) != 0 || a.vt == GXV_NULL || b.vt == GXV_NULL)
        return 0;
    if ((a.vt == GXV_STRING) != (b.vt == GXV_STRING))
        return 0;
    return gx_vcmp(GXOP_EQ, a, b, 0) != 0;
}

/*---------------------------------------------------------------------------*/

static int i_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Bag *b = (i_Bag *)o;
    if (gx_ieq(name, "ReadProperty") && (kind & (GX_GET | GX_METHOD)) && (nargs == 1 || nargs == 2))
    {
        GxStr s = gx_v2s(args[0]);
        int32_t at = i_find(b, gx_cstr(s));
        if (at < 0 && (nargs == 1 || args[1].vt == GXV_ERROR))
        {
            char t[160];
            snprintf(t, sizeof(t), "Data value named '%s' not found", gx_cstr(s));
            gx_sfree(&s);
            gx_errtext(327, t);
        }
        gx_sfree(&s);
        gx_vset(result, at >= 0 ? b->v[at] : args[1]);
        return 1;
    }
    if (gx_ieq(name, "WriteProperty") && (kind & GX_METHOD) && (nargs == 2 || nargs == 3))
    {
        /* (a value that is the default is left out) */
        GxStr s = gx_v2s(args[0]);
        int32_t at = i_find(b, gx_cstr(s));
        if (nargs == 3 && args[2].vt != GXV_ERROR && i_same(args[1], args[2]))
        {
            if (at >= 0)
                i_drop(b, at);
        }
        else
            i_put(b, gx_cstr(s), strlen(gx_cstr(s)), args[1]);
        gx_sfree(&s);
        return 1;
    }
    if (gx_ieq(name, "Contents") && (kind & GX_GET) && nargs == 0)
    {
        *result = i_contents(b);
        return 1;
    }
    if (gx_ieq(name, "Contents") && (kind & GX_LET) && nargs == 1)
    {
        const GxVar v = args[0];
        if (v.vt != (GXV_ARRAY | GXV_BYTE))
            gx_err(13);
        i_clear(b);
        if (v.u.a != NULL && v.u.a->ndims == 1 && v.u.a->dim[0].count > 0)
            gx_bag_read(o, (const char *)v.u.a->data, (int32_t)v.u.a->dim[0].count);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static void i_fields(GxObj *o)
{
    i_clear((i_Bag *)o);
}

/*---------------------------------------------------------------------------*/

const GxClass gx_propertybag_class = {"PropertyBag", sizeof(i_Bag), NULL, NULL, i_fields, i_invoke, NULL};
