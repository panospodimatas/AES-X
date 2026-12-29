/*
 * AES-X
 * gxrt: arrays
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

static int64_t i_total(const GxArray *a)
{
    int64_t n = 1;
    int16_t i;
    for (i = 0; i < a->ndims; ++i)
        n *= a->dim[i].count;
    return n;
}

/*---------------------------------------------------------------------------*/

/* Releases what the elements hold, the memory stays */
void i_release(GxArray *a)
{
    int64_t i, n = i_total(a);
    if (a->type == GXT_STRING)
    {
        GxStr *s = (GxStr *)a->data;
        for (i = 0; i < n; ++i)
            gx_sfree(&s[i]);
    }
    else if (a->type == GXT_VARIANT)
    {
        GxVar *v = (GxVar *)a->data;
        for (i = 0; i < n; ++i)
            gx_vfree(&v[i]);
    }
    else if (a->type == GXT_OBJECT)
    {
        GxObj **o = (GxObj **)a->data;
        for (i = 0; i < n; ++i)
            gx_ofree(&o[i]);
    }
    else if (a->ops != NULL)
    {
        for (i = 0; i < n; ++i)
            a->ops->free(a->data + i * a->elsize);
    }
}

/*---------------------------------------------------------------------------*/

/* Elements of a user-defined type with fixed arrays inside get them */
static void i_init(GxArray *a, int64_t from)
{
    if (a->ops != NULL)
    {
        int64_t i, n = i_total(a);
        for (i = from; i < n; ++i)
            a->ops->init(a->data + i * a->elsize);
    }
}

/*---------------------------------------------------------------------------*/

static GxArray *i_new(int32_t type, int32_t elsize, const GxOps *ops, int32_t ndims, const int32_t *bounds, int empty)
{
    GxArray *a;
    int64_t n = 1;
    int32_t i;
    if (ndims < 1 || ndims > 60)
        gx_err(9);
    a = i_alloc(offsetof(GxArray, dim) + sizeof(nbdim_t) * (size_t)ndims);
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
            gx_err(9);
        }
        a->dim[i].lb = bounds[2 * i];
        a->dim[i].count = (int32_t)count;
        n *= count;
        if (n * elsize > ((int64_t)1 << 40))
        {
            free(a);
            gx_err(7);
        }
    }
    a->data = i_alloc((size_t)(n * elsize) + 1);
    i_live++;
    i_init(a, 0);
    return a;
}

/*---------------------------------------------------------------------------*/

void gx_adim(GxArray **a, int32_t type, int32_t elsize, const GxOps *ops, int32_t ndims, const int32_t *bounds)
{
    gx_afree(a);
    *a = i_new(type, elsize, ops, ndims, bounds, 0);
    (*a)->fixed = 1;
}

/*---------------------------------------------------------------------------*/

void gx_redim(GxArray **a, int32_t type, int32_t elsize, const GxOps *ops, int32_t preserve, int32_t ndims, const int32_t *bounds)
{
    GxArray *old = *a, *na;
    if (old != NULL && old->fixed)
        gx_err(10);
    na = i_new(type, elsize, ops, ndims, bounds, 0);
    if (preserve && old != NULL)
    {
        int64_t keep, oldn = i_total(old);
        int16_t i;
        /* Only the last dimension may change */
        if (old->ndims != na->ndims)
        {
            gx_afree(&na);
            gx_err(9);
        }
        for (i = 0; i < na->ndims - 1; ++i)
        {
            if (old->dim[i].lb != na->dim[i].lb || old->dim[i].count != na->dim[i].count)
            {
                gx_afree(&na);
                gx_err(9);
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
    gx_afree(&old);
}

/*---------------------------------------------------------------------------*/

void gx_aerase(GxArray **a)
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
        gx_afree(a);
    }
}

/*---------------------------------------------------------------------------*/

void gx_afree(GxArray **a)
{
    GxArray *arr = *a;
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

void *gx_ai1(GxArray *a, int32_t i)
{
    int64_t off;
    if (a == NULL || a->ndims != 1)
        gx_err(9);
    off = (int64_t)i - a->dim[0].lb;
    if (off < 0 || off >= a->dim[0].count)
        gx_err(9);
    return a->data + off * a->elsize;
}

/*---------------------------------------------------------------------------*/

void *gx_ai2(GxArray *a, int32_t i, int32_t j)
{
    int64_t o0, o1;
    if (a == NULL || a->ndims != 2)
        gx_err(9);
    o0 = (int64_t)i - a->dim[0].lb;
    o1 = (int64_t)j - a->dim[1].lb;
    if (o0 < 0 || o0 >= a->dim[0].count || o1 < 0 || o1 >= a->dim[1].count)
        gx_err(9);
    return a->data + (o0 + o1 * a->dim[0].count) * a->elsize;
}

/*---------------------------------------------------------------------------*/

void *gx_ain(GxArray *a, int32_t n, const int32_t *idx)
{
    int64_t off = 0, mul = 1;
    int32_t d;
    if (a == NULL || a->ndims != n)
        gx_err(9);
    for (d = 0; d < n; ++d)
    {
        int64_t o = (int64_t)idx[d] - a->dim[d].lb;
        if (o < 0 || o >= a->dim[d].count)
            gx_err(9);
        off += o * mul;
        mul *= a->dim[d].count;
    }
    return a->data + off * a->elsize;
}

/*---------------------------------------------------------------------------*/

int32_t gx_lbound(GxArray *a, int32_t dim)
{
    if (a == NULL || dim < 1 || dim > a->ndims)
        gx_err(9);
    return a->dim[dim - 1].lb;
}

/*---------------------------------------------------------------------------*/

int32_t gx_ubound(GxArray *a, int32_t dim)
{
    if (a == NULL || dim < 1 || dim > a->ndims)
        gx_err(9);
    return a->dim[dim - 1].lb + a->dim[dim - 1].count - 1;
}

/*---------------------------------------------------------------------------*/

static void i_copy(GxArray **dst, GxArray *src)
{
    GxArray *na = NULL;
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
        else if (src->type == GXT_VARIANT)
        {
            for (i = 0; i < n; ++i)
                gx_vset((GxVar *)na->data + i, ((GxVar *)src->data)[i]);
        }
        else
        {
            memcpy(na->data, src->data, (size_t)(n * src->elsize));
            if (src->type == GXT_STRING)
            {
                GxStr *s = (GxStr *)na->data;
                for (i = 0; i < n; ++i)
                    gx_sref(s[i]);
            }
            else if (src->type == GXT_OBJECT)
            {
                GxObj **o = (GxObj **)na->data;
                for (i = 0; i < n; ++i)
                    gx_oref(o[i]);
            }
        }
    }
    gx_afree(dst);
    *dst = na;
}

/*---------------------------------------------------------------------------*/

/* a = b for arrays: a copy */
void gx_acopy(GxArray **dst, GxArray *src)
{
    if (*dst != NULL && (*dst)->fixed)
        gx_err(10);
    i_copy(dst, src);
}

/*---------------------------------------------------------------------------*/

/* A fixed array inside a Type that is copied: it stays fixed */
void gx_acopyx(GxArray **dst, GxArray *src)
{
    i_copy(dst, src);
    if (*dst != NULL && src != NULL)
        (*dst)->fixed = src->fixed;
}

/*---------------------------------------------------------------------------*/

void gx_amove(GxArray **dst, GxArray **src)
{
    if (*dst != NULL && (*dst)->fixed)
        gx_err(10);
    gx_afree(dst);
    *dst = *src;
    *src = NULL;
}

/*---------------------------------------------------------------------------*/

GxArray *i_anew(int32_t type, int32_t elsize, int32_t lb, int32_t count)
{
    int32_t bounds[2];
    bounds[0] = lb;
    bounds[1] = lb + count - 1;
    return i_new(type, elsize, NULL, 1, bounds, 1);
}

/*---------------------------------------------------------------------------*/

GxArray *gx_split(GxStr s, GxStr delim, int32_t limit, int32_t text)
{
    int32_t bounds[2] = {0, -1};
    int32_t n = 0, cap = 8, start = 1;
    GxStr *parts;
    GxArray *a;
    if (limit < -1)
        gx_err(5);
    if (s == NULL || limit == 0)
        return i_new(GXT_STRING, sizeof(GxStr), NULL, 1, bounds, 1);

    parts = i_alloc(sizeof(GxStr) * (size_t)cap);
    for (;;)
    {
        int32_t at = delim != NULL && (limit == -1 || n < limit - 1) ? gx_instr(start, s, delim, text) : 0;
        if (n == cap)
        {
            cap *= 2;
            parts = realloc(parts, sizeof(GxStr) * (size_t)cap);
            if (parts == NULL)
                gx_err(7);
        }
        if (at == 0)
        {
            parts[n++] = start <= gx_len(s) ? gx_mid2(s, start) : NULL;
            break;
        }
        parts[n++] = gx_mid(s, start, at - start);
        start = at + gx_len(delim);
    }

    bounds[1] = n - 1;
    a = i_new(GXT_STRING, sizeof(GxStr), NULL, 1, bounds, 1);
    memcpy(a->data, parts, sizeof(GxStr) * (size_t)n);
    free(parts);
    return a;
}

/*---------------------------------------------------------------------------*/

/* a: of Strings, or of Variants, each as CStr has it (13 for one that is an array, an object or Null, as VB6's) */
GxStr gx_join(GxArray *a, GxStr delim)
{
    GxStr *parts;
    GxVar *v = NULL;
    GxStr r = NULL;
    char *p;
    int64_t i, n, size = 0;
    if (a == NULL || a->ndims != 1 || (a->type != GXT_STRING && a->type != GXT_VARIANT))
        gx_err(13);
    n = i_total(a);
    if (a->type == GXT_VARIANT)
    {
        v = (GxVar *)a->data;
        for (i = 0; i < n; ++i)
            if (v[i].vt == GXV_NULL || v[i].vt == GXV_OBJECT || v[i].vt == GXV_ERROR || (v[i].vt & GXV_ARRAY))
                gx_err(13);
    }
    if (n == 0)
        return NULL;
    parts = v == NULL ? (GxStr *)a->data : calloc((size_t)n, sizeof(GxStr));
    if (parts == NULL)
        gx_err(7);
    for (i = 0; i < n; ++i)
    {
        if (v != NULL)
            parts[i] = gx_v2s(v[i]);
        size += (parts[i] != NULL ? parts[i]->len : 0) + (i > 0 && delim != NULL ? delim->len : 0);
    }
    p = size < INT32_MAX ? malloc((size_t)size + 1) : NULL;
    if (p != NULL)
    {
        char *to = p;
        for (i = 0; i < n; ++i)
        {
            if (i > 0 && delim != NULL)
            {
                memcpy(to, delim->s, (size_t)delim->len);
                to += delim->len;
            }
            if (parts[i] != NULL)
            {
                memcpy(to, parts[i]->s, (size_t)parts[i]->len);
                to += parts[i]->len;
            }
        }
        r = size > 0 ? gx_snew(p, (int32_t)size) : NULL;
        free(p);
    }
    if (v != NULL)
    {
        for (i = 0; i < n; ++i)
            gx_sfree(&parts[i]);
        free(parts);
    }
    if (p == NULL)
        gx_err(14);
    return r;
}

/*---------------------------------------------------------------------------*/

/* A Byte array of n bytes, as a Variant */
GxVar gx_vbytes(const void *p, int32_t n)
{
    GxVar v;
    memset(&v, 0, sizeof(v));
    v.vt = GXV_ARRAY | GXV_BYTE;
    v.u.a = i_anew(GXT_BYTE, 1, 0, n);
    memcpy(v.u.a->data, p, (size_t)n);
    return v;
}
