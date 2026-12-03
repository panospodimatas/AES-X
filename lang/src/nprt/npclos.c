/*
 * AES Everywhere
 * gxPascal's runtime: anonymous methods
 *
 * A "reference to" value is an interface whose one method, after _AddRef and
 * _Release, is Invoke: {object, table}. Its object is a closure, NPClosure: a
 * count of references, the frame of the routine that made it (the variables
 * it captured, on the heap and counted too) or an object (a method's), and the
 * table's Invoke, the compiler's, calls the code with them.
 */

#include "nprt.h"
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

void *np_hframe_new(size_t size, void (*fini)(void *))
{
    NPHFrame *f = calloc(1, size);
    if (f == NULL)
        abort();
    f->refs = 1;
    f->fini = fini;
    return f;
}

/*---------------------------------------------------------------------------*/

void *np_hframe_ref(void *f)
{
    if (f != NULL)
        __atomic_add_fetch(&((NPHFrame *)f)->refs, 1, __ATOMIC_RELAXED);
    return f;
}

/*---------------------------------------------------------------------------*/

void np_hframe_release(void *f)
{
    NPHFrame *h = f;
    if (h == NULL || __atomic_sub_fetch(&h->refs, 1, __ATOMIC_ACQ_REL) > 0)
        return;
    if (h->fini != NULL)
        h->fini(h);
    free(h);
}

/*---------------------------------------------------------------------------*/

/* An exception leaving the routine: its frame released (a cleanup slot's) */
void np_hframe_slot(void *pp)
{
    void **p = pp;
    void *f = *p;
    *p = NULL;
    np_hframe_release(f);
}

/*---------------------------------------------------------------------------*/

int32_t np_cl_addref(void *c)
{
    return __atomic_add_fetch(&((NPClosure *)c)->refs, 1, __ATOMIC_RELAXED);
}

/*---------------------------------------------------------------------------*/

int32_t np_cl_release(void *c)
{
    NPClosure *cl = c;
    int32_t r = __atomic_sub_fetch(&cl->refs, 1, __ATOMIC_ACQ_REL);
    if (r == 0)
    {
        np_hframe_release(cl->frame);
        free(cl);
    }
    return r;
}

/*---------------------------------------------------------------------------*/

NPIntf np_cl_make(void *frame, void *const *table, void *obj)
{
    NPClosure *cl = calloc(1, sizeof(NPClosure));
    NPIntf r;
    if (cl == NULL)
        abort();
    cl->refs = 1;
    cl->frame = np_hframe_ref(frame);
    cl->obj = obj;
    r.obj = cl;
    r.t = table;
    return r;
}

/*---------------------------------------------------------------------------*/

int32_t np_hash_bytes(const void *p, size_t n)
{
    const unsigned char *b = p;
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < n; i++)
    {
        h ^= b[i];
        h *= 16777619u;
    }
    return (int32_t)(h & 0x7FFFFFFF);
}

/*---------------------------------------------------------------------------*/

int32_t np_hash_str(GxStr s)
{
    return s != NULL ? np_hash_bytes(s->s, (size_t)s->len) : np_hash_bytes("", 0);
}
