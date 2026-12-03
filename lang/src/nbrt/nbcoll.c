/*
 * AES Everywhere
 * nbrt: Collection, VB6's: Add item [, key] [, before] [, after], Item(index or key),
 * Count, Remove; from 1; keys are Strings, compared as text
 */

#include "nbrt.h"
#include "nbrt.inl"
#include <stdlib.h>
#include <string.h>

typedef struct _coll_t i_Coll;
struct _coll_t
{
    NBObj base;
    int32_t n;
    int32_t cap;
    NBVar *items;
    NBStr *keys;
};

/*---------------------------------------------------------------------------*/

static void i_fields(NBObj *o)
{
    i_Coll *c = (i_Coll *)o;
    int32_t i;
    for (i = 0; i < c->n; ++i)
    {
        nb_vfree(&c->items[i]);
        nb_sfree(&c->keys[i]);
    }
    free(c->items);
    free(c->keys);
}

/*---------------------------------------------------------------------------*/

static int32_t i_bykey(i_Coll *c, NBStr key)
{
    int32_t i;
    for (i = 0; i < c->n; ++i)
    {
        if (c->keys[i] != NULL && nb_scmp(c->keys[i], key, 1) == 0)
            return i;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

/* An index (1 based) or a key, as a position from 0 */
static int32_t i_pos(i_Coll *c, NBVar v)
{
    if (v.vt == NBV_STRING)
    {
        int32_t at = i_bykey(c, v.u.s);
        if (at < 0)
            nb_err(5);
        return at;
    }
    else
    {
        int64_t k = nb_v2ll(v);
        if (k < 1 || k > c->n)
            nb_err(9);
        return (int32_t)k - 1;
    }
}

/*---------------------------------------------------------------------------*/

static void i_add(i_Coll *c, NBVar item, NBVar key, NBVar before, NBVar after)
{
    int32_t at = c->n;
    NBStr k = NULL;
    if (!nb_ismissing(key) && key.vt != NBV_EMPTY)
    {
        k = nb_v2s(key);
        if (i_bykey(c, k) >= 0)
        {
            nb_sfree(&k);
            nb_err(457);
        }
    }
    if (!nb_ismissing(before) && before.vt != NBV_EMPTY)
        at = i_pos(c, before);
    else if (!nb_ismissing(after) && after.vt != NBV_EMPTY)
        at = i_pos(c, after) + 1;
    if (c->n == c->cap)
    {
        c->cap = c->cap ? c->cap * 2 : 8;
        c->items = realloc(c->items, sizeof(NBVar) * (size_t)c->cap);
        c->keys = realloc(c->keys, sizeof(NBStr) * (size_t)c->cap);
        if (c->items == NULL || c->keys == NULL)
            nb_err(7);
    }
    memmove(c->items + at + 1, c->items + at, sizeof(NBVar) * (size_t)(c->n - at));
    memmove(c->keys + at + 1, c->keys + at, sizeof(NBStr) * (size_t)(c->n - at));
    memset(&c->items[at], 0, sizeof(NBVar));
    nb_vset(&c->items[at], item);
    c->keys[at] = k;
    c->n++;
}

/*---------------------------------------------------------------------------*/

static int i_invoke(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result)
{
    i_Coll *c = (i_Coll *)o;
    if (nb_ieq(name, "Add") && (kind & NB_METHOD) && nargs >= 1 && nargs <= 4)
    {
        NBVar none = nb_vmissing();
        i_add(c, args[0], nargs > 1 ? args[1] : none, nargs > 2 ? args[2] : none, nargs > 3 ? args[3] : none);
        return 1;
    }
    if (nb_ieq(name, "Item") && (kind & (NB_GET | NB_METHOD)) && nargs == 1)
    {
        nb_vset(result, c->items[i_pos(c, args[0])]);
        return 1;
    }
    if (nb_ieq(name, "Count") && (kind & (NB_GET | NB_METHOD)) && nargs == 0)
    {
        *result = nb_vfromi(c->n, NBV_LONG);
        return 1;
    }
    if (nb_ieq(name, "Remove") && (kind & NB_METHOD) && nargs == 1)
    {
        int32_t at = i_pos(c, args[0]);
        nb_vfree(&c->items[at]);
        nb_sfree(&c->keys[at]);
        memmove(c->items + at, c->items + at + 1, sizeof(NBVar) * (size_t)(c->n - at - 1));
        memmove(c->keys + at, c->keys + at + 1, sizeof(NBStr) * (size_t)(c->n - at - 1));
        c->n--;
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

const NBClass nb_collection_class = {"Collection", sizeof(i_Coll), NULL, NULL, i_fields, i_invoke, NULL};

/*---------------------------------------------------------------------------*/

/* For Each over a Variant: the array it holds (a copy), or the items of the object */
NBArray *nb_vitems(NBVar v)
{
    NBArray *a = NULL;
    if (v.vt == NBV_OBJECT)
        return nb_oitems(v.u.o);
    nb_acopy(&a, nb_varr(v));
    return a;
}

/*---------------------------------------------------------------------------*/

/* For Each over an object: a Collection's items, or what its _NewEnum gives, as an array of Variants of its own */
NBArray *nb_oitems(NBObj *o)
{
    i_Coll *c;
    NBArray *a;
    nb_ochk(o);
    if (o->cls != &nb_collection_class)
    {
        NBVar r = nb_vfromi(0, NBV_EMPTY);
        if (o->cls->invoke == NULL || !o->cls->invoke(o, "_NewEnum", NB_GET, 0, NULL, &r) || !(r.vt & NBV_ARRAY))
        {
            nb_vfree(&r);
            nb_err(438);
        }
        a = r.u.a;
        return a;
    }
    c = (i_Coll *)o;
    a = nb_varray(c->n, c->items);
    return a;
}
