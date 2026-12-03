/*
 * AES Everywhere
 * gxrt: Collection, VB6's: Add item [, key] [, before] [, after], Item(index or key),
 * Count, Remove; from 1; keys are Strings, compared as text
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>

typedef struct _coll_t i_Coll;
struct _coll_t
{
    GxObj base;
    int32_t n;
    int32_t cap;
    GxVar *items;
    GxStr *keys;
};

/*---------------------------------------------------------------------------*/

static void i_fields(GxObj *o)
{
    i_Coll *c = (i_Coll *)o;
    int32_t i;
    for (i = 0; i < c->n; ++i)
    {
        gx_vfree(&c->items[i]);
        gx_sfree(&c->keys[i]);
    }
    free(c->items);
    free(c->keys);
}

/*---------------------------------------------------------------------------*/

static int32_t i_bykey(i_Coll *c, GxStr key)
{
    int32_t i;
    for (i = 0; i < c->n; ++i)
    {
        if (c->keys[i] != NULL && gx_scmp(c->keys[i], key, 1) == 0)
            return i;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

/* An index (1 based) or a key, as a position from 0 */
static int32_t i_pos(i_Coll *c, GxVar v)
{
    if (v.vt == GXV_STRING)
    {
        int32_t at = i_bykey(c, v.u.s);
        if (at < 0)
            gx_err(5);
        return at;
    }
    else
    {
        int64_t k = gx_v2ll(v);
        if (k < 1 || k > c->n)
            gx_err(9);
        return (int32_t)k - 1;
    }
}

/*---------------------------------------------------------------------------*/

static void i_add(i_Coll *c, GxVar item, GxVar key, GxVar before, GxVar after)
{
    int32_t at = c->n;
    GxStr k = NULL;
    if (!gx_ismissing(key) && key.vt != GXV_EMPTY)
    {
        k = gx_v2s(key);
        if (i_bykey(c, k) >= 0)
        {
            gx_sfree(&k);
            gx_err(457);
        }
    }
    if (!gx_ismissing(before) && before.vt != GXV_EMPTY)
        at = i_pos(c, before);
    else if (!gx_ismissing(after) && after.vt != GXV_EMPTY)
        at = i_pos(c, after) + 1;
    if (c->n == c->cap)
    {
        c->cap = c->cap ? c->cap * 2 : 8;
        c->items = realloc(c->items, sizeof(GxVar) * (size_t)c->cap);
        c->keys = realloc(c->keys, sizeof(GxStr) * (size_t)c->cap);
        if (c->items == NULL || c->keys == NULL)
            gx_err(7);
    }
    memmove(c->items + at + 1, c->items + at, sizeof(GxVar) * (size_t)(c->n - at));
    memmove(c->keys + at + 1, c->keys + at, sizeof(GxStr) * (size_t)(c->n - at));
    memset(&c->items[at], 0, sizeof(GxVar));
    gx_vset(&c->items[at], item);
    c->keys[at] = k;
    c->n++;
}

/*---------------------------------------------------------------------------*/

static int i_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Coll *c = (i_Coll *)o;
    if (gx_ieq(name, "Add") && (kind & GX_METHOD) && nargs >= 1 && nargs <= 4)
    {
        GxVar none = gx_vmissing();
        i_add(c, args[0], nargs > 1 ? args[1] : none, nargs > 2 ? args[2] : none, nargs > 3 ? args[3] : none);
        return 1;
    }
    if (gx_ieq(name, "Item") && (kind & (GX_GET | GX_METHOD)) && nargs == 1)
    {
        gx_vset(result, c->items[i_pos(c, args[0])]);
        return 1;
    }
    if (gx_ieq(name, "Count") && (kind & (GX_GET | GX_METHOD)) && nargs == 0)
    {
        *result = gx_vfromi(c->n, GXV_LONG);
        return 1;
    }
    if (gx_ieq(name, "Remove") && (kind & GX_METHOD) && nargs == 1)
    {
        int32_t at = i_pos(c, args[0]);
        gx_vfree(&c->items[at]);
        gx_sfree(&c->keys[at]);
        memmove(c->items + at, c->items + at + 1, sizeof(GxVar) * (size_t)(c->n - at - 1));
        memmove(c->keys + at, c->keys + at + 1, sizeof(GxStr) * (size_t)(c->n - at - 1));
        c->n--;
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

const GxClass gx_collection_class = {"Collection", sizeof(i_Coll), NULL, NULL, i_fields, i_invoke, NULL};

/*---------------------------------------------------------------------------*/

/* For Each over a Variant: the array it holds (a copy), or the items of the object */
GxArray *gx_vitems(GxVar v)
{
    GxArray *a = NULL;
    if (v.vt == GXV_OBJECT)
        return gx_oitems(v.u.o);
    gx_acopy(&a, gx_varr(v));
    return a;
}

/*---------------------------------------------------------------------------*/

/* For Each over an object: a Collection's items, or what its _NewEnum gives, as an array of Variants of its own */
GxArray *gx_oitems(GxObj *o)
{
    i_Coll *c;
    GxArray *a;
    gx_ochk(o);
    if (o->cls != &gx_collection_class)
    {
        GxVar r = gx_vfromi(0, GXV_EMPTY);
        if (o->cls->invoke == NULL || !o->cls->invoke(o, "_NewEnum", GX_GET, 0, NULL, &r) || !(r.vt & GXV_ARRAY))
        {
            gx_vfree(&r);
            gx_err(438);
        }
        a = r.u.a;
        return a;
    }
    c = (i_Coll *)o;
    a = gx_varray(c->n, c->items);
    return a;
}
