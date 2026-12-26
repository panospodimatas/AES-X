/*
 * AES-X
 * nprt: objects of classes, and exceptions
 *
 * Raising walks the frames: each cleanup frame releases what its routine
 * holds, until a handler frame (a try), which the raise jumps to. With no try
 * left, the program says what the exception was and ends (exit code 217, as
 * Delphi's). The System unit's Exception keeps its Message first.
 */

#include "nprt.h"
#include <ctype.h>
#include <stdlib.h>

/* each thread's own frames */
_Thread_local NPFrame *np_top = NULL;
static _Thread_local void *i_exc = NULL;
static _Thread_local void *i_excaddr, *i_handaddr; /* where it was raised; the handled one's */

/*---------------------------------------------------------------------------*/

void *np_newobj(const NPClass *c)
{
    NPObj *o = calloc(1, c->size);
    if (o == NULL)
        np_runerror(203);
    o->_class = c;
    if (c->init != NULL)
        c->init(o);
    return o;
}

/*---------------------------------------------------------------------------*/

void np_freeobj(void *o)
{
    NPObj *obj = o;
    if (obj == NULL)
        return;
    if (obj->_class->fini != NULL)
        obj->_class->fini(obj);
    free(obj);
}

/*---------------------------------------------------------------------------*/

int np_inherits(const NPClass *c, const NPClass *base)
{
    for (; c != NULL; c = c->parent)
    {
        if (c == base)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

int np_is(void *o, const NPClass *c)
{
    return o != NULL && np_inherits(((NPObj *)o)->_class, c);
}

/*---------------------------------------------------------------------------*/

void *np_as(void *o, const NPClass *c)
{
    if (o != NULL && !np_inherits(((NPObj *)o)->_class, c))
        np_runerror(219);
    return o;
}

/*---------------------------------------------------------------------------*/

GxStr np_classname(const NPClass *c)
{
    if (c == NULL || c->name == NULL)
        return NULL;
    return gx_snew(c->name, (int32_t)strlen(c->name));
}

/*---------------------------------------------------------------------------*/
/* Interfaces */

NPIntf np_getintf(void *obj, const NPIntfInfo *info)
{
    NPIntf r = {NULL, NULL};
    const NPClass *c;
    if (obj == NULL)
        return r;
    for (c = ((NPObj *)obj)->_class; c != NULL; c = c->parent)
    {
        const NPIntfEntry *e = c->intfs;
        for (; e != NULL && e->info != NULL; e++)
        {
            if (e->info == info)
            {
                r.obj = obj;
                r.t = e->t;
                return r;
            }
        }
    }
    return r;
}

/*---------------------------------------------------------------------------*/

NPIntf np_getintf_x(void *obj, const NPIntfInfo *info)
{
    NPIntf r = np_getintf(obj, info);
    if (obj != NULL && r.obj == NULL)
        np_runerror(228);
    return r;
}

/*---------------------------------------------------------------------------*/

int np_supports(void *obj, const NPIntfInfo *info, NPIntf *out)
{
    NPIntf r = np_getintf(obj, info);
    if (out != NULL)
        np_iassign(out, r);
    return r.obj != NULL;
}

/*---------------------------------------------------------------------------*/

static int i_sameguid(const char *g, const uint8_t *id)
{
    /* the text's bytes in the record's order: D1, D2, D3 are numbers */
    char b[40];
    uint32_t d1;
    uint16_t d2, d3;
    int i;
    memcpy(&d1, id, 4);
    memcpy(&d2, id + 4, 2);
    memcpy(&d3, id + 6, 2);
    snprintf(b, sizeof(b), "{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", (unsigned long)d1, d2, d3, id[8], id[9], id[10], id[11], id[12], id[13], id[14], id[15]);
    for (i = 0; b[i] != '\0'; i++)
    {
        if (toupper((unsigned char)g[i]) != b[i])
            return 0;
    }
    return g[i] == '\0';
}

int32_t np_getinterface(void *obj, void *guid, void *out)
{
    const NPClass *c;
    NPIntf r = {NULL, NULL};
    for (c = obj != NULL ? ((NPObj *)obj)->_class : NULL; c != NULL && r.obj == NULL; c = c->parent)
    {
        const NPIntfEntry *e;
        for (e = c->intfs; e != NULL && e->info != NULL && r.obj == NULL; e++)
        {
            if (e->info->guid != NULL && i_sameguid(e->info->guid, guid))
            {
                r.obj = obj;
                r.t = e->t;
            }
        }
    }
    if (out != NULL)
        np_iassign(out, r);
    return r.obj != NULL;
}

/*---------------------------------------------------------------------------*/

/* An interface is two pointers here; Pointer(I) is the place where they are kept, one for each pair ever asked
   for (a hash table; an object's place in memory comes back for another, so it does not grow with every object) */
static NPIntf **i_pairs;
static uint32_t i_npairs, i_cappairs;
static int32_t i_pairlock;

static uint32_t i_pairslot(NPIntf i, NPIntf **tab, uint32_t cap)
{
    uint64_t h = ((uint64_t)(uintptr_t)i.obj ^ ((uint64_t)(uintptr_t)i.t << 7)) * 0x9E3779B97F4A7C15ull;
    uint32_t k = (uint32_t)(h >> 32) & (cap - 1);
    while (tab[k] != NULL && (tab[k]->obj != i.obj || tab[k]->t != i.t))
        k = (k + 1) & (cap - 1);
    return k;
}

void *np_i2ptr(NPIntf i)
{
    NPIntf *r;
    uint32_t k;
    if (i.obj == NULL)
        return NULL;
    while (np_ilcmpxchg(&i_pairlock, 1, 0) != 0)
        ;
    if ((i_npairs + 1) * 2 > i_cappairs)
    {
        uint32_t cap = i_cappairs != 0 ? i_cappairs * 2 : 64, j;
        NPIntf **tab = calloc(cap, sizeof(NPIntf *));
        if (tab == NULL)
        {
            np_ilxchg(&i_pairlock, 0);
            np_runerror(203);
        }
        for (j = 0; j < i_cappairs; j++)
        {
            if (i_pairs[j] != NULL)
                tab[i_pairslot(*i_pairs[j], tab, cap)] = i_pairs[j];
        }
        free(i_pairs);
        i_pairs = tab;
        i_cappairs = cap;
    }
    k = i_pairslot(i, i_pairs, i_cappairs);
    r = i_pairs[k];
    if (r == NULL && (r = malloc(sizeof(NPIntf))) != NULL)
    {
        *r = i;
        i_pairs[k] = r;
        i_npairs++;
    }
    np_ilxchg(&i_pairlock, 0);
    if (r == NULL)
        np_runerror(203);
    return r;
}

/*---------------------------------------------------------------------------*/

void np_ifini(void *p)
{
    np_ifree((NPIntf *)p);
}

static void i_iref(void *p)
{
    np_iaddref(*(NPIntf *)p);
}

const NPElOps np_ops_i = {np_ifini, i_iref};

/*---------------------------------------------------------------------------*/

NP_NORETURN void np_abstract(void)
{
    np_runerror(211);
}

/*---------------------------------------------------------------------------*/

/* TObject's MethodAddress, MethodName, FieldAddress: through the published tables */

static int i_sameword(const char *a, const char *b, int32_t n)
{
    int32_t i;
    for (i = 0; i < n; i++)
    {
        if (a[i] == '\0' || tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return 0;
    }
    return a[n] == '\0';
}

int32_t np_dispatch(void *self, void *msg, int32_t str)
{
    const NPClass *c = ((NPObj *)self)->_class;
    void *const *vm = c->vm;
    const uint8_t *s = msg;
    uint32_t id = 0;
    if (!str)
        memcpy(&id, msg, sizeof(id));
    for (; c != NULL; c = c->parent)
    {
        const NPMessage *m;
        for (m = c->msg; m != NULL && (m->code != NULL || m->slot >= 0); m++)
        {
            if (str ? m->str != NULL && strlen(m->str) == s[0] && memcmp(m->str, s + 1, s[0]) == 0 : m->str == NULL && (uint32_t)m->id == id)
            {
                ((void (*)(void *, void *))(m->slot >= 0 ? vm[m->slot] : m->code))(self, msg);
                return 1;
            }
        }
    }
    return 0;
}

void *np_methodaddress(const NPClass *c, GxStr name)
{
    const char *n = gx_cstr(name);
    int32_t len = np_slen(name);
    for (; c != NULL; c = c->parent)
    {
        const NPPublished *p;
        for (p = c->pub; p != NULL && p->name != NULL; p++)
        {
            if (p->code != NULL && i_sameword(p->name, n, len))
                return p->code;
        }
    }
    return NULL;
}

GxStr np_methodname(const NPClass *c, void *code)
{
    for (; c != NULL && code != NULL; c = c->parent)
    {
        const NPPublished *p;
        for (p = c->pub; p != NULL && p->name != NULL; p++)
        {
            if (p->code == code)
                return gx_snew(p->name, (int32_t)strlen(p->name));
        }
    }
    return NULL;
}

GxStr np_methodat(const NPClass *c, int32_t index, void **code)
{
    const NPPublished *p;
    *code = NULL;
    for (p = c != NULL ? c->pub : NULL; p != NULL && p->name != NULL; p++)
    {
        if (p->code != NULL && index-- == 0)
        {
            *code = p->code;
            return gx_snew(p->name, (int32_t)strlen(p->name));
        }
    }
    return NULL;
}

void *np_fieldaddress(void *obj, GxStr name)
{
    const NPClass *c = obj != NULL ? ((NPObj *)obj)->_class : NULL;
    const char *n = gx_cstr(name);
    int32_t len = np_slen(name);
    for (; c != NULL; c = c->parent)
    {
        const NPPublished *p;
        for (p = c->pub; p != NULL && p->name != NULL; p++)
        {
            if (p->code == NULL && i_sameword(p->name, n, len))
                return (char *)obj + p->offset;
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* TObject's Destroy (slot 0), freeing the object */
static void i_destroy(void *o)
{
    void (*destroy)(void *, int);
    if (o == NULL)
        return;
    destroy = (void (*)(void *, int))((NPObj *)o)->_class->vm[0];
    destroy(o, 1);
}

/*---------------------------------------------------------------------------*/

static void i_unhandled(void *exc)
{
    NPObj *o = exc;
    const NPClass *c;
    int isexc = 0;
    fflush(stdout);
    for (c = o->_class; c != NULL; c = c->parent)
    {
        if (strcmp(c->name, "Exception") == 0 && c->parent != NULL && c->parent->parent == NULL)
            isexc = 1;
    }
    if (isexc)
    {
        GxStr msg = *(GxStr *)((char *)o + sizeof(void *));
        fprintf(stderr, "Exception %s: %s\n", o->_class->name, gx_cstr(msg));
    }
    else
        fprintf(stderr, "Exception %s\n", o->_class->name);
    fflush(stderr);
    i_destroy(exc);
    np_halt(217);
}

/*---------------------------------------------------------------------------*/

void np_raise_at(void *exc, void *addr)
{
#if !defined(__EMSCRIPTEN__)
    if (addr == NULL)
        addr = __builtin_return_address(0);
#endif
    i_excaddr = addr;
    np_raise(exc);
}

void *np_exc_addr(void)
{
    return i_handaddr;
}

/*---------------------------------------------------------------------------*/

void np_raise(void *exc)
{
    if (exc == NULL)
        np_runerror(210);
    while (np_top != NULL)
    {
        NPFrame *f = np_top;
        np_top = f->prev;
        if (f->kind == 0)
        {
            int32_t i;
            for (i = 0; i < f->n; i++)
                f->slots[i].fini(f->slots[i].addr);
        }
        else
        {
            i_exc = exc;
            longjmp(((NPHandler *)f)->jb, 1);
        }
    }
    i_unhandled(exc);
    exit(217);
}

/*---------------------------------------------------------------------------*/

/* The exception a handler has (ExceptObject), and one AcquireExceptionObject keeps from being
   freed as the handler ends (a thread's FatalException); each thread's own */
static _Thread_local void *i_handling, *i_kept;

void *np_exc_take(void)
{
    void *e = i_exc;
    i_exc = NULL;
    i_handling = e;
    i_handaddr = i_excaddr;
    return e;
}

/*---------------------------------------------------------------------------*/

static void i_release(void *exc)
{
    if (exc == i_handling)
        i_handling = NULL;
    if (exc != NULL && exc == i_kept)
    {
        i_kept = NULL;
        return;
    }
    i_destroy(exc);
}

void np_exc_free(void *exc)
{
    i_release(exc);
}

/*---------------------------------------------------------------------------*/

void np_exc_slot(void *p)
{
    void **pe = p;
    if (*pe != NULL)
    {
        void *e = *pe;
        *pe = NULL;
        i_release(e);
    }
}

/*---------------------------------------------------------------------------*/

void *np_exc_object(void)
{
    return i_handling;
}

void *np_exc_acquire(void)
{
    i_kept = i_handling;
    return i_kept;
}

void np_exc_release(void)
{
    i_kept = NULL;
}

/*---------------------------------------------------------------------------*/

void np_ctor_cleanup(void *p)
{
    void **ps = p;
    if (*ps != NULL)
        i_destroy(*ps);
}
