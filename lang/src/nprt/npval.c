/*
 * npval.c: the Rtti unit's values by their run-time type information -- a string's, an
 * interface's and a dynamic array's reference taken and released where Pascal has no word for
 * it (rtl/rtti.pas declares these with Pointer and Int64 parameters: void * and int64_t here).
 */

#include "nprt.h"

void np_rtti_sref(void *p)
{
    (void)gx_sref(*(GxStr *)p);
}

void np_rtti_sfree(void *p)
{
    gx_sfree((GxStr *)p);
}

void np_rtti_iref(void *p)
{
    np_iaddref(*(NPIntf *)p);
}

void np_rtti_ifree(void *p)
{
    np_ifree((NPIntf *)p);
}

void np_rtti_dref(void *p)
{
    (void)np_dref(*(void **)p);
}

/* ops: the elements' (NULL when they hold nothing managed; else what np_rtti_ops gives, or a
   record's release and reference from its extended information) */
void np_rtti_dfree(void *p, int64_t elsize, void *ops)
{
    np_dfree((void **)p, (size_t)elsize, (const NPElOps *)ops);
}

void np_rtti_dsetlength(void *p, int64_t n, int64_t elsize, void *ops)
{
    np_dsetlength((void **)p, n, (size_t)elsize, (const NPElOps *)ops);
}

int64_t np_rtti_dlength(void *a)
{
    return np_dlen(a);
}

/* The elements' operations of a dynamic array of strings (0) or interfaces (1) */
void *np_rtti_ops(int32_t which)
{
    return which == 0 ? (void *)&np_ops_s : (void *)&np_ops_i;
}
