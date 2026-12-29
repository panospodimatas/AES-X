/*
 * AES-X
 * gxrt: Dictionary (A13 V6), the Scripting Runtime's: Add, Exists, Item, Key, Keys, Items,
 * Remove, RemoveAll, Count, CompareMode; its order is the one the keys came in
 *
 * Keys are any values but arrays. Numbers are one key whatever their type (1, 1.0 and True's
 * -1 as Windows' has them), "1" is another; Empty is also 0's and ""'s. Tested against
 * Windows' own.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>

typedef struct
{
    GxVar key;
    GxVar item;
    uint32_t hash;
    int32_t next; /* in its bucket, -1 the last */
    int32_t used;
} i_Entry;

typedef struct
{
    GxObj base;
    i_Entry *e;       /* in order; the removed ones stay (used 0) until there are many */
    int32_t n;        /* entries, the removed too */
    int32_t cap;
    int32_t count;
    int32_t *bucket;  /* nbucket of them, a power of 2 */
    int32_t nbucket;
    int32_t compare;  /* 0 binary, else text */
} i_Dict;

/*---------------------------------------------------------------------------*/

static int i_isnum(GxVar v)
{
    switch (v.vt)
    {
    case GXV_INTEGER:
    case GXV_LONG:
    case GXV_SINGLE:
    case GXV_DOUBLE:
    case GXV_CURRENCY:
    case GXV_DATE:
    case GXV_BOOLEAN:
    case GXV_BYTE:
    case GXV_LONGLONG:
        return 1;
    default:
        return GXV_ISDEC(v.vt);
    }
}

/*---------------------------------------------------------------------------*/

static uint32_t i_hash(const i_Dict *d, GxVar v)
{
    uint32_t h = 2166136261u;
    if (i_isnum(v))
    {
        double x = gx_v2d(v);
        uint32_t w[2];
        if (x == 0)
            return 0;
        memcpy(w, &x, sizeof(w));
        h = (h ^ w[0]) * 16777619u;
        h = (h ^ w[1]) * 16777619u;
    }
    else if (v.vt == GXV_STRING && v.u.s != NULL && v.u.s->len > 0)
    {
        const char *p = v.u.s->s, *e = p + v.u.s->len;
        if (d->compare == 0)
        {
            for (; p < e; ++p)
                h = (h ^ (uint8_t)*p) * 16777619u;
        }
        else
        {
            while (p < e)
            {
                uint32_t c;
                p += i_decode(p, &c);
                h = (h ^ i_case(c, 0)) * 16777619u;
            }
        }
    }
    else if (v.vt == GXV_OBJECT && v.u.o != NULL)
        h = (h ^ (uint32_t)((uintptr_t)v.u.o >> 3)) * 16777619u;
    else
        return 0; /* Empty, "", Null, Nothing */
    return h ^ (h >> 15);
}

/*---------------------------------------------------------------------------*/

static int i_same(const i_Dict *d, GxVar a, GxVar b)
{
    int na = i_isnum(a), nb = i_isnum(b);
    if (a.vt == GXV_EMPTY && b.vt != GXV_EMPTY)
    {
        GxVar t = a;
        a = b;
        b = t;
        na = nb;
        nb = 0;
    }
    if (b.vt == GXV_EMPTY)
        return a.vt == GXV_EMPTY || (na && gx_v2d(a) == 0) || (a.vt == GXV_STRING && (a.u.s == NULL || a.u.s->len == 0));
    if (na || nb)
    {
        if (!na || !nb)
            return 0;
        /* (whole numbers beyond a Double's 53 bits) */
        if ((a.vt == GXV_LONGLONG || a.vt == GXV_LONG) && (b.vt == GXV_LONGLONG || b.vt == GXV_LONG))
            return a.u.i == b.u.i;
        return gx_v2d(a) == gx_v2d(b);
    }
    if (a.vt != b.vt)
        return 0;
    if (a.vt == GXV_STRING)
        return gx_scmp(a.u.s, b.u.s, d->compare) == 0;
    if (a.vt == GXV_OBJECT)
        return a.u.o == b.u.o;
    return a.vt == GXV_NULL || a.u.i == b.u.i;
}

/*---------------------------------------------------------------------------*/

static void i_checkkey(GxVar key)
{
    if ((key.vt & GXV_ARRAY) || gx_ismissing(key))
        gx_err(5);
}

/*---------------------------------------------------------------------------*/

static int32_t i_find(const i_Dict *d, GxVar key, uint32_t h)
{
    int32_t i;
    if (d->nbucket == 0)
        return -1;
    for (i = d->bucket[h & (uint32_t)(d->nbucket - 1)]; i >= 0; i = d->e[i].next)
    {
        if (d->e[i].hash == h && i_same(d, d->e[i].key, key))
            return i;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

/* The removed entries go, the buckets are made again for n entries and more */
static void i_rebuild(i_Dict *d)
{
    int32_t i, k = 0, want = 8;
    for (i = 0; i < d->n; ++i)
    {
        if (d->e[i].used)
        {
            if (k != i)
                d->e[k] = d->e[i];
            ++k;
        }
    }
    d->n = k;
    while (want < k * 2)
        want *= 2;
    if (want != d->nbucket)
    {
        int32_t *b = realloc(d->bucket, sizeof(int32_t) * (size_t)want);
        if (b == NULL)
        {
            if (d->nbucket == 0)
                gx_err(7);
        }
        else
        {
            d->bucket = b;
            d->nbucket = want;
        }
    }
    for (i = 0; i < d->nbucket; ++i)
        d->bucket[i] = -1;
    for (i = 0; i < k; ++i)
    {
        int32_t *b = &d->bucket[d->e[i].hash & (uint32_t)(d->nbucket - 1)];
        d->e[i].next = *b;
        *b = i;
    }
}

/*---------------------------------------------------------------------------*/

/* A new entry at the end: its position */
static int32_t i_append(i_Dict *d, GxVar key, uint32_t h)
{
    i_Entry *e;
    int32_t *b;
    if (d->n == d->cap)
    {
        if (d->count < d->n / 2)
            i_rebuild(d);
        else
        {
            int32_t cap = d->cap > 0 ? d->cap * 2 : 8;
            i_Entry *more = realloc(d->e, sizeof(i_Entry) * (size_t)cap);
            if (more == NULL)
                gx_err(7);
            d->e = more;
            d->cap = cap;
        }
    }
    if (d->nbucket < d->n + 1)
        i_rebuild(d);
    e = &d->e[d->n];
    memset(e, 0, sizeof(*e));
    gx_vset(&e->key, key);
    e->hash = h;
    e->used = 1;
    b = &d->bucket[h & (uint32_t)(d->nbucket - 1)];
    e->next = *b;
    *b = d->n;
    d->count++;
    return d->n++;
}

/*---------------------------------------------------------------------------*/

static void i_unlink(i_Dict *d, int32_t at)
{
    int32_t *p = &d->bucket[d->e[at].hash & (uint32_t)(d->nbucket - 1)];
    while (*p != at)
        p = &d->e[*p].next;
    *p = d->e[at].next;
}

/*---------------------------------------------------------------------------*/

GX_NORETURN static void i_notfound(void)
{
    gx_errtext(32811, "Element not found");
}

/*---------------------------------------------------------------------------*/

static void i_clear(i_Dict *d)
{
    /* (an object that goes may use the dictionary: it is empty by then) */
    i_Entry *e = d->e;
    int32_t i, n = d->n;
    d->e = NULL;
    d->n = d->cap = d->count = 0;
    for (i = 0; i < d->nbucket; ++i)
        d->bucket[i] = -1;
    for (i = 0; i < n; ++i)
    {
        if (e[i].used)
        {
            gx_vfree(&e[i].key);
            gx_vfree(&e[i].item);
        }
    }
    free(e);
}

/*---------------------------------------------------------------------------*/

static void i_fields(GxObj *o)
{
    i_Dict *d = (i_Dict *)o;
    i_clear(d);
    free(d->bucket);
    d->bucket = NULL;
    d->nbucket = 0;
}

/*---------------------------------------------------------------------------*/

/* Item(key) = v, made when it is not there */
static void i_let(i_Dict *d, GxVar key, GxVar v)
{
    GxVar now, old;
    uint32_t h;
    int32_t at;
    i_checkkey(key);
    h = i_hash(d, key);
    at = i_find(d, key, h);
    if (at < 0)
        at = i_append(d, key, h);
    memset(&now, 0, sizeof(now));
    gx_vset(&now, v);
    old = d->e[at].item;
    d->e[at].item = now;
    gx_vfree(&old);
}

/*---------------------------------------------------------------------------*/

/* The keys (what 0) or the items, as an array of Variants from 0 */
static GxArray *i_list(i_Dict *d, int what)
{
    GxVar *v = i_alloc(sizeof(GxVar) * (size_t)(d->count + 1));
    GxArray *a;
    int32_t i, k = 0;
    for (i = 0; i < d->n; ++i)
    {
        if (d->e[i].used)
            v[k++] = what == 0 ? d->e[i].key : d->e[i].item;
    }
    a = gx_varray(k, v);
    free(v);
    return a;
}

/*---------------------------------------------------------------------------*/

static int i_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Dict *d = (i_Dict *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0;
    if (gx_ieq(name, "Item"))
    {
        if (get && nargs == 1)
        {
            uint32_t h;
            int32_t at;
            i_checkkey(args[0]);
            h = i_hash(d, args[0]);
            at = i_find(d, args[0], h);
            if (at < 0)
                i_append(d, args[0], h); /* (as Windows': asked for, it is there, Empty) */
            else
                gx_vset(result, d->e[at].item);
            return 1;
        }
        if ((kind & (GX_LET | GX_SET)) && nargs == 2)
        {
            if ((kind & GX_LET) && args[1].vt == GXV_OBJECT)
                gx_err(450);
            i_let(d, args[0], args[1]);
            return 1;
        }
        return 0;
    }
    if (gx_ieq(name, "Exists") && get && nargs == 1)
    {
        i_checkkey(args[0]);
        *result = gx_vfromb(GX_B(i_find(d, args[0], i_hash(d, args[0])) >= 0));
        return 1;
    }
    if (gx_ieq(name, "Add") && (kind & GX_METHOD) && nargs == 2)
    {
        uint32_t h;
        int32_t at;
        i_checkkey(args[0]);
        h = i_hash(d, args[0]);
        if (i_find(d, args[0], h) >= 0)
            gx_err(457);
        at = i_append(d, args[0], h);
        gx_vset(&d->e[at].item, args[1]);
        return 1;
    }
    if (gx_ieq(name, "Count") && get && nargs == 0)
    {
        *result = gx_vfromi(d->count, GXV_LONG);
        return 1;
    }
    if ((gx_ieq(name, "Keys") || gx_ieq(name, "Items") || gx_ieq(name, "_NewEnum")) && get && nargs == 0)
    {
        result->vt = GXV_ARRAY | GXV_VARIANT;
        result->u.a = i_list(d, gx_ieq(name, "Items"));
        return 1;
    }
    if (gx_ieq(name, "Remove") && (kind & GX_METHOD) && nargs == 1)
    {
        GxVar k, v;
        int32_t at;
        i_checkkey(args[0]);
        at = i_find(d, args[0], i_hash(d, args[0]));
        if (at < 0)
            i_notfound();
        i_unlink(d, at);
        k = d->e[at].key;
        v = d->e[at].item;
        d->e[at].used = 0;
        d->count--;
        if (d->count == 0)
            d->n = 0;
        gx_vfree(&k);
        gx_vfree(&v);
        return 1;
    }
    if (gx_ieq(name, "RemoveAll") && (kind & GX_METHOD) && nargs == 0)
    {
        i_clear(d);
        return 1;
    }
    if (gx_ieq(name, "Key") && (kind & (GX_LET | GX_SET)) && nargs == 2)
    {
        /* Key(old) = new: the item and its place stay */
        uint32_t h;
        int32_t at, *b;
        GxVar was;
        i_checkkey(args[0]);
        i_checkkey(args[1]);
        at = i_find(d, args[0], i_hash(d, args[0]));
        if (at < 0)
            i_notfound();
        h = i_hash(d, args[1]);
        if (i_find(d, args[1], h) >= 0)
            gx_err(457);
        i_unlink(d, at);
        was = d->e[at].key;
        memset(&d->e[at].key, 0, sizeof(GxVar));
        gx_vset(&d->e[at].key, args[1]);
        d->e[at].hash = h;
        b = &d->bucket[h & (uint32_t)(d->nbucket - 1)];
        d->e[at].next = *b;
        *b = at;
        gx_vfree(&was);
        return 1;
    }
    if (gx_ieq(name, "CompareMode"))
    {
        if (get && nargs == 0)
        {
            *result = gx_vfromi(d->compare, GXV_LONG);
            return 1;
        }
        if ((kind & GX_LET) && nargs == 1)
        {
            int64_t m = gx_v2ll(args[0]);
            if (d->count > 0 || m < 0 || m > 0x7FFFFFFF)
                gx_err(5);
            d->compare = (int32_t)m;
            return 1;
        }
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

const GxClass gx_dictionary_class = {"Dictionary", sizeof(i_Dict), NULL, NULL, i_fields, i_invoke, NULL};
