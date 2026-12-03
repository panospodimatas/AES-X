/*
 * AES Everywhere
 * nbrt: arrays
 */

#include "nbrt.h"
#include "nbrt.inl"
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

static int64_t i_total(const NBArray *a)
{
    int64_t n = 1;
    int16_t i;
    for (i = 0; i < a->ndims; ++i)
        n *= a->dim[i].count;
    return n;
}

/*---------------------------------------------------------------------------*/

/* Releases what the elements hold, the memory stays */
void i_release(NBArray *a)
{
    int64_t i, n = i_total(a);
    if (a->type == NBT_STRING)
    {
        NBStr *s = (NBStr *)a->data;
        for (i = 0; i < n; ++i)
            nb_sfree(&s[i]);
    }
    else if (a->type == NBT_VARIANT)
    {
        NBVar *v = (NBVar *)a->data;
        for (i = 0; i < n; ++i)
            nb_vfree(&v[i]);
    }
    else if (a->type == NBT_OBJECT)
    {
        NBObj **o = (NBObj **)a->data;
        for (i = 0; i < n; ++i)
            nb_ofree(&o[i]);
    }
    else if (a->ops != NULL)
    {
        for (i = 0; i < n; ++i)
            a->ops->free(a->data + i * a->elsize);
    }
}

/*---------------------------------------------------------------------------*/

/* Elements of a user-defined type with fixed arrays inside get them */
static void i_init(NBArray *a, int64_t from)
{
    if (a->ops != NULL)
    {
        int64_t i, n = i_total(a);
        for (i = from; i < n; ++i)
            a->ops->init(a->data + i * a->elsize);
    }
}

/*---------------------------------------------------------------------------*/

static NBArray *i_new(int32_t type, int32_t elsize, const NBOps *ops, int32_t ndims, const int32_t *bounds, int empty)
{
    NBArray *a;
    int64_t n = 1;
    int32_t i;
    if (ndims < 1 || ndims > 60)
        nb_err(9);
    a = i_alloc(offsetof(NBArray, dim) + sizeof(nbdim_t) * (size_t)ndims);
    a->type = type;
    a->elsize = elsize;
    a->ops = ops;
    a->ndims = (int16_t)ndims;
    for (i = 0; i < ndims; ++i)
    {
        int64_t count = (int64_t)bounds[2 * i + 1] - bounds[2 * i] + 1;
        if (count < (empty ? 0 : 1))
        {
            free(a);
            nb_err(9);
        }
        a->dim[i].lb = bounds[2 * i];
        a->dim[i].count = (int32_t)count;
        n *= count;
        if (n * elsize > ((int64_t)1 << 40))
        {
            free(a);
            nb_err(7);
        }
    }
    a->data = i_alloc((size_t)(n * elsize) + 1);
    i_live++;
    i_init(a, 0);
    return a;
}

/*---------------------------------------------------------------------------*/

void nb_adim(NBArray **a, int32_t type, int32_t elsize, const NBOps *ops, int32_t ndims, const int32_t *bounds)
{
    nb_afree(a);
    *a = i_new(type, elsize, ops, ndims, bounds, 0);
    (*a)->fixed = 1;
}

/*---------------------------------------------------------------------------*/

void nb_redim(NBArray **a, int32_t type, int32_t elsize, const NBOps *ops, int32_t preserve, int32_t ndims, const int32_t *bounds)
{
    NBArray *old = *a, *na;
    if (old != NULL && old->fixed)
        nb_err(10);
    na = i_new(type, elsize, ops, ndims, bounds, 0);
    if (preserve && old != NULL)
    {
        int64_t keep, oldn = i_total(old);
        int16_t i;
        /* Only the last dimension may change */
        if (old->ndims != na->ndims)
        {
            nb_afree(&na);
            nb_err(9);
        }
        for (i = 0; i < na->ndims - 1; ++i)
        {
            if (old->dim[i].lb != na->dim[i].lb || old->dim[i].count != na->dim[i].count)
            {
                nb_afree(&na);
                nb_err(9);
            }
        }
        keep = i_total(na) < oldn ? i_total(na) : oldn;
        if (ops != NULL)
        {
            /* The elements that move over replace new ones */
            int64_t k;
            for (k = 0; k < keep; ++k)
                ops->free(na->data + k * elsize);
        }
        memcpy(na->data, old->data, (size_t)(keep * elsize));
        /* What moved over is na's now; release the rest */
        memset(old->data, 0, (size_t)(keep * elsize));
    }
    *a = na;
    nb_afree(&old);
}

/*---------------------------------------------------------------------------*/

void nb_aerase(NBArray **a)
{
    if (*a == NULL)
        return;
    if ((*a)->fixed)
    {
        i_release(*a);
        memset((*a)->data, 0, (size_t)(i_total(*a) * (*a)->elsize));
        i_init(*a, 0);
    }
    else
    {
        nb_afree(a);
    }
}

/*---------------------------------------------------------------------------*/

void nb_afree(NBArray **a)
{
    NBArray *arr = *a;
    *a = NULL;
    if (arr != NULL)
    {
        i_release(arr);
        free(arr->data);
        free(arr);
        i_live--;
    }
}

/*---------------------------------------------------------------------------*/

void *nb_ai1(NBArray *a, int32_t i)
{
    int64_t off;
    if (a == NULL || a->ndims != 1)
        nb_err(9);
    off = (int64_t)i - a->dim[0].lb;
    if (off < 0 || off >= a->dim[0].count)
        nb_err(9);
    return a->data + off * a->elsize;
}

/*---------------------------------------------------------------------------*/

void *nb_ai2(NBArray *a, int32_t i, int32_t j)
{
    int64_t o0, o1;
    if (a == NULL || a->ndims != 2)
        nb_err(9);
    o0 = (int64_t)i - a->dim[0].lb;
    o1 = (int64_t)j - a->dim[1].lb;
    if (o0 < 0 || o0 >= a->dim[0].count || o1 < 0 || o1 >= a->dim[1].count)
        nb_err(9);
    return a->data + (o0 + o1 * a->dim[0].count) * a->elsize;
}

/*---------------------------------------------------------------------------*/

void *nb_ain(NBArray *a, int32_t n, const int32_t *idx)
{
    int64_t off = 0, mul = 1;
    int32_t d;
    if (a == NULL || a->ndims != n)
        nb_err(9);
    for (d = 0; d < n; ++d)
    {
        int64_t o = (int64_t)idx[d] - a->dim[d].lb;
        if (o < 0 || o >= a->dim[d].count)
            nb_err(9);
        off += o * mul;
        mul *= a->dim[d].count;
    }
    return a->data + off * a->elsize;
}

/*---------------------------------------------------------------------------*/

int32_t nb_lbound(NBArray *a, int32_t dim)
{
    if (a == NULL || dim < 1 || dim > a->ndims)
        nb_err(9);
    return a->dim[dim - 1].lb;
}

/*---------------------------------------------------------------------------*/

int32_t nb_ubound(NBArray *a, int32_t dim)
{
    if (a == NULL || dim < 1 || dim > a->ndims)
        nb_err(9);
    return a->dim[dim - 1].lb + a->dim[dim - 1].count - 1;
}

/*---------------------------------------------------------------------------*/

static void i_copy(NBArray **dst, NBArray *src)
{
    NBArray *na = NULL;
    if (src == *dst)
        return;
    if (src != NULL)
    {
        int64_t i, n = i_total(src);
        int32_t *bounds = i_alloc(sizeof(int32_t) * 2 * (size_t)src->ndims);
        int16_t d;
        for (d = 0; d < src->ndims; ++d)
        {
            bounds[2 * d] = src->dim[d].lb;
            bounds[2 * d + 1] = src->dim[d].lb + src->dim[d].count - 1;
        }
        na = i_new(src->type, src->elsize, src->ops, src->ndims, bounds, 1);
        free(bounds);
        if (src->ops != NULL)
        {
            for (i = 0; i < n; ++i)
                src->ops->copy(na->data + i * src->elsize, src->data + i * src->elsize);
        }
        else if (src->type == NBT_VARIANT)
        {
            for (i = 0; i < n; ++i)
                nb_vset((NBVar *)na->data + i, ((NBVar *)src->data)[i]);
        }
        else
        {
            memcpy(na->data, src->data, (size_t)(n * src->elsize));
            if (src->type == NBT_STRING)
            {
                NBStr *s = (NBStr *)na->data;
                for (i = 0; i < n; ++i)
                    nb_sref(s[i]);
            }
            else if (src->type == NBT_OBJECT)
            {
                NBObj **o = (NBObj **)na->data;
                for (i = 0; i < n; ++i)
                    nb_oref(o[i]);
            }
        }
    }
    nb_afree(dst);
    *dst = na;
}

/*---------------------------------------------------------------------------*/

/* a = b for arrays: a copy */
void nb_acopy(NBArray **dst, NBArray *src)
{
    if (*dst != NULL && (*dst)->fixed)
        nb_err(10);
    i_copy(dst, src);
}

/*---------------------------------------------------------------------------*/

/* A fixed array inside a Type that is copied: it stays fixed */
void nb_acopyx(NBArray **dst, NBArray *src)
{
    i_copy(dst, src);
    if (*dst != NULL && src != NULL)
        (*dst)->fixed = src->fixed;
}

/*---------------------------------------------------------------------------*/

void nb_amove(NBArray **dst, NBArray **src)
{
    if (*dst != NULL && (*dst)->fixed)
        nb_err(10);
    nb_afree(dst);
    *dst = *src;
    *src = NULL;
}

/*---------------------------------------------------------------------------*/

NBArray *i_anew(int32_t type, int32_t elsize, int32_t lb, int32_t count)
{
    int32_t bounds[2];
    bounds[0] = lb;
    bounds[1] = lb + count - 1;
    return i_new(type, elsize, NULL, 1, bounds, 1);
}

/*---------------------------------------------------------------------------*/

NBArray *nb_split(NBStr s, NBStr delim, int32_t limit, int32_t text)
{
    int32_t bounds[2] = {0, -1};
    int32_t n = 0, cap = 8, start = 1;
    NBStr *parts;
    NBArray *a;
    if (limit < -1)
        nb_err(5);
    if (s == NULL || limit == 0)
        return i_new(NBT_STRING, sizeof(NBStr), NULL, 1, bounds, 1);

    parts = i_alloc(sizeof(NBStr) * (size_t)cap);
    for (;;)
    {
        int32_t at = delim != NULL && (limit == -1 || n < limit - 1) ? nb_instr(start, s, delim, text) : 0;
        if (n == cap)
        {
            cap *= 2;
            parts = realloc(parts, sizeof(NBStr) * (size_t)cap);
            if (parts == NULL)
                nb_err(7);
        }
        if (at == 0)
        {
            parts[n++] = start <= nb_len(s) ? nb_mid2(s, start) : NULL;
            break;
        }
        parts[n++] = nb_mid(s, start, at - start);
        start = at + nb_len(delim);
    }

    bounds[1] = n - 1;
    a = i_new(NBT_STRING, sizeof(NBStr), NULL, 1, bounds, 1);
    memcpy(a->data, parts, sizeof(NBStr) * (size_t)n);
    free(parts);
    return a;
}

/*---------------------------------------------------------------------------*/

NBStr nb_join(NBArray *a, NBStr delim)
{
    NBStr r = NULL;
    int64_t i, n;
    if (a == NULL || a->ndims != 1 || a->type != NBT_STRING)
        nb_err(13);
    n = i_total(a);
    for (i = 0; i < n; ++i)
    {
        NBStr t;
        if (i > 0)
        {
            t = nb_cat(r, delim);
            nb_smove(&r, &t);
        }
        t = nb_cat(r, ((NBStr *)a->data)[i]);
        nb_smove(&r, &t);
    }
    return r;
}
