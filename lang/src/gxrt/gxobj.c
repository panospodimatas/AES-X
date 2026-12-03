/*
 * AES Everywhere
 * gxrt: objects, their references, late binding
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

GxObj *gx_onew(const GxClass *cls)
{
    GxObj *o = i_alloc(cls->size);
    o->ref = 1;
    o->cls = cls;
    i_live++;
    if (cls->init != NULL)
        cls->init(o);
    return o;
}

/*---------------------------------------------------------------------------*/

GxObj *gx_oref(GxObj *o)
{
    if (o != NULL)
        o->ref++;
    return o;
}

/*---------------------------------------------------------------------------*/

struct nbsink_s
{
    int32_t event;
    GxHandler fn;
    void *owner;
    void *key; /* the WithEvents variable */
    GxSink *next;
};

/*---------------------------------------------------------------------------*/

void gx_ofree(GxObj **o)
{
    GxObj *obj = *o;
    *o = NULL;
    if (obj != NULL && --obj->ref == 0)
    {
        /* Class_Terminate may still use Me */
        obj->ref = 1;
        if (obj->cls->term != NULL)
            obj->cls->term(obj);
        if (obj->cls->fields != NULL)
            obj->cls->fields(obj);
        while (obj->sinks != NULL)
        {
            GxSink *s = obj->sinks;
            obj->sinks = s->next;
            free(s);
        }
        free(obj);
        i_live--;
    }
}

/*---------------------------------------------------------------------------*/

/* Set of a WithEvents variable: its handlers leave the object it had and come to the new one */
void gx_wire(GxObj **var, GxObj *obj, void *owner, const GxSinkDef *defs, int32_t ndefs)
{
    GxObj *old = *var;
    int32_t i;
    if (old != NULL)
    {
        GxSink **p = &old->sinks;
        while (*p != NULL)
        {
            if ((*p)->key == (void *)var)
            {
                GxSink *s = *p;
                *p = s->next;
                free(s);
            }
            else
            {
                p = &(*p)->next;
            }
        }
    }
    gx_oset(var, obj);
    if (obj != NULL)
    {
        for (i = ndefs - 1; i >= 0; --i)
        {
            GxSink *s = i_alloc(sizeof(GxSink));
            s->event = defs[i].event;
            s->fn = defs[i].fn;
            s->owner = owner;
            s->key = (void *)var;
            s->next = obj->sinks;
            obj->sinks = s;
        }
    }
}

/*---------------------------------------------------------------------------*/

/* RaiseEvent: every handler, in the order they came */
void gx_raiseevent(GxObj *o, int32_t event, int32_t nargs, GxVar *args)
{
    GxSink *s;
    for (s = o->sinks; s != NULL; s = s->next)
    {
        if (s->event == event)
            s->fn(s->owner, nargs, args);
    }
}

/*---------------------------------------------------------------------------*/

/* o is a cls, or a class that Implements it */
static int i_is(const GxObj *o, const GxClass *cls)
{
    const GxClass *const *p;
    if (o->cls == cls)
        return 1;
    for (p = o->cls->impl; p != NULL && *p != NULL; ++p)
    {
        if (*p == cls)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

void gx_oset(GxObj **dst, GxObj *src)
{
    GxObj *old = *dst;
    *dst = gx_oref(src);
    gx_ofree(&old);
}

/*---------------------------------------------------------------------------*/

void gx_omove(GxObj **dst, GxObj **src)
{
    GxObj *old = *dst;
    *dst = *src;
    *src = NULL;
    gx_ofree(&old);
}

/*---------------------------------------------------------------------------*/

/* Object variable or With block variable not set */
GxObj *gx_ochk(GxObj *o)
{
    if (o == NULL)
        gx_err(91);
    return o;
}

/*---------------------------------------------------------------------------*/

/* Dim x As New C: made when first used */
GxObj *gx_oauto(GxObj **o, const GxClass *cls)
{
    if (*o == NULL)
        *o = gx_onew(cls);
    return *o;
}

/*---------------------------------------------------------------------------*/

/* An Object as a C: Type mismatch when it is another class */
GxObj *gx_ocast(GxObj *o, const GxClass *cls)
{
    if (o != NULL && !i_is(o, cls))
        gx_err(13);
    return o;
}

/*---------------------------------------------------------------------------*/

gxbool gx_typeof(GxObj *o, const GxClass *cls)
{
    return GX_B(o != NULL && i_is(o, cls));
}

/*---------------------------------------------------------------------------*/

GxVar gx_vfromo(GxObj *o)
{
    GxVar v;
    v.vt = GXV_OBJECT;
    v.pad = 0;
    v.u.o = gx_oref(o);
    return v;
}

/*---------------------------------------------------------------------------*/

/* The object in a Variant, a reference of its own */
GxObj *gx_v2o(GxVar v)
{
    if (v.vt != GXV_OBJECT)
        gx_err(13);
    return gx_oref((GxObj *)v.u.o);
}

/*---------------------------------------------------------------------------*/

/* The object in a Variant, for Is: Object required when there is none */
GxObj *gx_vobj(GxVar v)
{
    if (v.vt != GXV_OBJECT)
        gx_err(424);
    return (GxObj *)v.u.o;
}

/*---------------------------------------------------------------------------*/

int gx_ieq(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; ++a, ++b)
    {
        char x = *a, y = *b;
        if (x >= 'A' && x <= 'Z')
            x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z')
            y = (char)(y - 'A' + 'a');
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

/* o.name(args): the class's invoke, or Object doesn't support this property or method */
GxVar gx_ocall(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args)
{
    GxVar r;
    memset(&r, 0, sizeof(r));
    gx_ochk(o);
    if (o->cls->invoke == NULL || !o->cls->invoke(o, name, kind, nargs, args, &r))
        gx_err(438);
    return r;
}

/*---------------------------------------------------------------------------*/

GxVar gx_vcall(GxVar v, const char *name, int32_t kind, int32_t nargs, GxVar *args)
{
    if (v.vt != GXV_OBJECT)
        gx_err(v.vt == GXV_EMPTY ? 91 : 424);
    return gx_ocall((GxObj *)v.u.o, name, kind, nargs, args);
}
