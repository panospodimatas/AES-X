/*
 * AES Everywhere
 * nbrt: objects, their references, late binding
 */

#include "nbrt.h"
#include "nbrt.inl"
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

NBObj *nb_onew(const NBClass *cls)
{
    NBObj *o = i_alloc(cls->size);
    o->ref = 1;
    o->cls = cls;
    i_live++;
    if (cls->init != NULL)
        cls->init(o);
    return o;
}

/*---------------------------------------------------------------------------*/

NBObj *nb_oref(NBObj *o)
{
    if (o != NULL)
        o->ref++;
    return o;
}

/*---------------------------------------------------------------------------*/

struct nbsink_s
{
    int32_t event;
    NBHandler fn;
    void *owner;
    void *key; /* the WithEvents variable */
    NBSink *next;
};

/*---------------------------------------------------------------------------*/

void nb_ofree(NBObj **o)
{
    NBObj *obj = *o;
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
            NBSink *s = obj->sinks;
            obj->sinks = s->next;
            free(s);
        }
        free(obj);
        i_live--;
    }
}

/*---------------------------------------------------------------------------*/

/* Set of a WithEvents variable: its handlers leave the object it had and come to the new one */
void nb_wire(NBObj **var, NBObj *obj, void *owner, const NBSinkDef *defs, int32_t ndefs)
{
    NBObj *old = *var;
    int32_t i;
    if (old != NULL)
    {
        NBSink **p = &old->sinks;
        while (*p != NULL)
        {
            if ((*p)->key == (void *)var)
            {
                NBSink *s = *p;
                *p = s->next;
                free(s);
            }
            else
            {
                p = &(*p)->next;
            }
        }
    }
    nb_oset(var, obj);
    if (obj != NULL)
    {
        for (i = ndefs - 1; i >= 0; --i)
        {
            NBSink *s = i_alloc(sizeof(NBSink));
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
void nb_raiseevent(NBObj *o, int32_t event, int32_t nargs, NBVar *args)
{
    NBSink *s;
    for (s = o->sinks; s != NULL; s = s->next)
    {
        if (s->event == event)
            s->fn(s->owner, nargs, args);
    }
}

/*---------------------------------------------------------------------------*/

/* o is a cls, or a class that Implements it */
static int i_is(const NBObj *o, const NBClass *cls)
{
    const NBClass *const *p;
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

void nb_oset(NBObj **dst, NBObj *src)
{
    NBObj *old = *dst;
    *dst = nb_oref(src);
    nb_ofree(&old);
}

/*---------------------------------------------------------------------------*/

void nb_omove(NBObj **dst, NBObj **src)
{
    NBObj *old = *dst;
    *dst = *src;
    *src = NULL;
    nb_ofree(&old);
}

/*---------------------------------------------------------------------------*/

/* Object variable or With block variable not set */
NBObj *nb_ochk(NBObj *o)
{
    if (o == NULL)
        nb_err(91);
    return o;
}

/*---------------------------------------------------------------------------*/

/* Dim x As New C: made when first used */
NBObj *nb_oauto(NBObj **o, const NBClass *cls)
{
    if (*o == NULL)
        *o = nb_onew(cls);
    return *o;
}

/*---------------------------------------------------------------------------*/

/* An Object as a C: Type mismatch when it is another class */
NBObj *nb_ocast(NBObj *o, const NBClass *cls)
{
    if (o != NULL && !i_is(o, cls))
        nb_err(13);
    return o;
}

/*---------------------------------------------------------------------------*/

nbbool nb_typeof(NBObj *o, const NBClass *cls)
{
    return NB_B(o != NULL && i_is(o, cls));
}

/*---------------------------------------------------------------------------*/

NBVar nb_vfromo(NBObj *o)
{
    NBVar v;
    v.vt = NBV_OBJECT;
    v.pad = 0;
    v.u.o = nb_oref(o);
    return v;
}

/*---------------------------------------------------------------------------*/

/* The object in a Variant, a reference of its own */
NBObj *nb_v2o(NBVar v)
{
    if (v.vt != NBV_OBJECT)
        nb_err(13);
    return nb_oref((NBObj *)v.u.o);
}

/*---------------------------------------------------------------------------*/

/* The object in a Variant, for Is: Object required when there is none */
NBObj *nb_vobj(NBVar v)
{
    if (v.vt != NBV_OBJECT)
        nb_err(424);
    return (NBObj *)v.u.o;
}

/*---------------------------------------------------------------------------*/

int nb_ieq(const char *a, const char *b)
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
NBVar nb_ocall(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args)
{
    NBVar r;
    memset(&r, 0, sizeof(r));
    nb_ochk(o);
    if (o->cls->invoke == NULL || !o->cls->invoke(o, name, kind, nargs, args, &r))
        nb_err(438);
    return r;
}

/*---------------------------------------------------------------------------*/

NBVar nb_vcall(NBVar v, const char *name, int32_t kind, int32_t nargs, NBVar *args)
{
    if (v.vt != NBV_OBJECT)
        nb_err(v.vt == NBV_EMPTY ? 91 : 424);
    return nb_ocall((NBObj *)v.u.o, name, kind, nargs, args);
}
