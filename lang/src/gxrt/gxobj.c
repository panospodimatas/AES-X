/*
 * AES-X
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

void (*gx_wired_fn)(GxObj *o, int32_t event);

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
            if (gx_wired_fn != NULL)
                gx_wired_fn(obj, defs[i].event);
        }
    }
}

/*---------------------------------------------------------------------------*/

/* RaiseEvent: every handler, in the order they came. A handler may take a variable from the object (Set x = Nothing),
 * or let the object go: each is looked for again before it is called */
void gx_raiseevent(GxObj *o, int32_t event, int32_t nargs, GxVar *args)
{
    GxSink *s, **all;
    int32_t n = 0, i;
    GxFrame frame;
    for (s = o->sinks; s != NULL; s = s->next)
        n += s->event == event;
    if (n == 0)
        return;
    all = i_alloc(sizeof(GxSink *) * (size_t)n);
    n = 0;
    for (s = o->sinks; s != NULL; s = s->next)
        if (s->event == event)
            all[n++] = s;
    gx_oref(o);
    gx_try(&frame);
    if (setjmp(frame.jb) != 0) /* a handler's error goes on to RaiseEvent, the object let go */
    {
        gx_untry(&frame);
        free(all);
        gx_ofree(&o);
        gx_reraise();
    }
    frame.mode = 1;
    for (i = 0; i < n; ++i)
    {
        for (s = o->sinks; s != NULL && s != all[i]; s = s->next)
            ;
        if (s != NULL)
            s->fn(s->owner, nargs, args);
    }
    gx_untry(&frame);
    free(all);
    gx_ofree(&o);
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

/* (A13 V7) A form's default instance, there while its Form_Initialize and Form_Load run: they may call it by its name */
GxObj *gx_fauto(GxObj **o, const GxClass *cls)
{
    if (*o == NULL)
    {
        *o = i_alloc(cls->size);
        (*o)->ref = 1;
        (*o)->cls = cls;
        i_live++;
        if (cls->init != NULL)
            cls->init(*o);
    }
    return *o;
}

/*---------------------------------------------------------------------------*/

/* (A13 V6) The same of a WithEvents variable: its handlers go with the object */
GxObj *gx_oautow(GxObj **o, const GxClass *cls, void (*wire)(GxObj **, GxObj *))
{
    if (*o == NULL)
    {
        GxObj *made = gx_onew(cls);
        wire(o, made);
        gx_ofree(&made);
    }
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

/* A control says its kind ("_TypeName"), a form that it is one ("_IsForm": gx/basic/gxgui.c) */
GxStr gx_otypename(GxObj *o)
{
    GxVar r;
    memset(&r, 0, sizeof(r));
    if (gx_ieq(o->cls->name, "Control") && o->cls->invoke != NULL && o->cls->invoke(o, "_TypeName", GX_GET, 0, NULL, &r))
    {
        GxStr s = gx_v2s(r);
        gx_vfree(&r);
        return s;
    }
    return gx_snew(o->cls->name, (int32_t)strlen(o->cls->name));
}

/*---------------------------------------------------------------------------*/

gxbool gx_typeofs(GxObj *o, const char *name)
{
    GxStr s;
    int is;
    if (o == NULL)
        return GX_B(0);
    if (gx_ieq(name, "Control") && !gx_ieq(o->cls->name, "Control"))
    {
        /* (A13 V7: a user control is its class's object) */
        GxVar r;
        memset(&r, 0, sizeof(r));
        is = o->cls->invoke != NULL && o->cls->invoke(o, "_IsUserControl", GX_GET, 0, NULL, &r);
        gx_vfree(&r);
        return GX_B(is);
    }
    if (gx_ieq(name, "Control"))
        return GX_B(1);
    if (gx_ieq(name, "Form") || gx_ieq(name, "MDIForm"))
    {
        GxVar r;
        memset(&r, 0, sizeof(r));
        is = o->cls->invoke != NULL && o->cls->invoke(o, gx_ieq(name, "Form") ? "_IsForm" : "_IsMDIForm", GX_GET, 0, NULL, &r);
        gx_vfree(&r);
        return GX_B(is);
    }
    if (gx_ieq(name, "StdPicture") || gx_ieq(name, "IPictureDisp"))
        name = "Picture";
    s = gx_otypename(o);
    is = gx_ieq(gx_cstr(s), name);
    gx_sfree(&s);
    return GX_B(is);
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
int i_wantobj;

GxVar gx_ocall(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args)
{
    GxVar r;
    int wanto = kind & GX_OBJ;
    memset(&r, 0, sizeof(r));
    gx_ochk(o);
    kind &= ~GX_OBJ;
    i_wantobj = wanto != 0;
    if (o->cls->invoke == NULL || !o->cls->invoke(o, name, kind, nargs, args, &r))
    {
        /* x.Tabs.Count: a tab strip's tabs are its _Tabs (A13 V3), any other object's Tabs its own */
        if (o->cls->invoke == NULL || strcmp(name, "_Tabs") != 0 || !o->cls->invoke(o, "Tabs", kind, nargs, args, &r))
        {
            /* o.List(2) of a member that takes nothing: its value's Item(2), as when its class is known; o.List(2) = x too */
            GxVar v;
            i_Hold h;
            int least = (kind & (GX_LET | GX_SET)) ? 2 : 1;
            memset(&v, 0, sizeof(v));
            if (o->cls->invoke == NULL || nargs < least || !(kind & (GX_GET | GX_LET | GX_SET)) || !o->cls->invoke(o, name, GX_GET, 0, NULL, &v))
                gx_err(438);
            if (v.vt != GXV_OBJECT || v.u.o == NULL)
            {
                gx_vfree(&v);
                gx_err(450);
            }
            i_hold(&h, v);
            r = gx_ocall((GxObj *)v.u.o, "Item", (kind & (GX_LET | GX_SET)) ? kind : GX_GET | GX_METHOD | wanto, nargs, args);
            i_unhold(&h);
        }
    }
    return r;
}

/*---------------------------------------------------------------------------*/

GxVar gx_vcall(GxVar v, const char *name, int32_t kind, int32_t nargs, GxVar *args)
{
    if (v.vt != GXV_OBJECT)
        gx_err(v.vt == GXV_EMPTY ? 91 : 424);
    return gx_ocall((GxObj *)v.u.o, name, kind, nargs, args);
}

/*---------------------------------------------------------------------------*/

/* StdFont (A13 V2): a control's (its members are the control's FontName, FontSize ...: changed here, changed there),
 * or one of the program's own (New StdFont) */

typedef struct
{
    GxObj base;
    GxObj *ctl; /* whose it is; NULL: its own values */
    GxStr name;
    double size;
    gxbool on[4]; /* Bold, Italic, Underline, Strikethrough */
} i_Font;

static const char *i_FONT_PARTS[] = {"Name", "Size", "Bold", "Italic", "Underline", "Strikethrough"};
static const char *i_CTL_PARTS[] = {"FontName", "FontSize", "FontBold", "FontItalic", "FontUnderline", "FontStrikethru"};

static void i_font_init(GxObj *o)
{
    i_Font *f = (i_Font *)o;
    f->name = gx_snew("MS Sans Serif", 13); /* (VB6's) */
    f->size = 8.25;
}

static void i_font_fields(GxObj *o)
{
    i_Font *f = (i_Font *)o;
    gx_sfree(&f->name);
    gx_ofree(&f->ctl);
}

static GxVar i_font_get(i_Font *f, int i)
{
    if (f->ctl != NULL)
        return gx_ocall(f->ctl, i_CTL_PARTS[i], GX_GET, 0, NULL);
    return i == 0 ? gx_vfroms(f->name) : i == 1 ? gx_vfromd(f->size, GXV_SINGLE) : gx_vfromb(f->on[i - 2]);
}

static void i_font_let(i_Font *f, int i, GxVar v)
{
    if (f->ctl != NULL)
    {
        GxVar r = gx_ocall(f->ctl, i_CTL_PARTS[i], GX_LET, 1, &v);
        gx_vfree(&r);
    }
    else if (i == 0)
    {
        GxStr s = gx_v2s(v);
        gx_smove(&f->name, &s);
    }
    else if (i == 1)
    {
        double d = gx_v2d(v);
        if (d <= 0)
            gx_err(380);
        f->size = d;
    }
    else
        f->on[i - 2] = gx_v2b(v);
}

static int i_font_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Font *f = (i_Font *)o;
    int let = (kind & GX_LET) != 0 && nargs == 1, get = (kind & GX_GET) != 0 && nargs == 0, i;
    if (!let && !get)
        return 0;
    for (i = 0; i < 6; ++i)
    {
        if (!gx_ieq(name, i_FONT_PARTS[i]))
            continue;
        if (get)
            *result = i_font_get(f, i);
        else
            i_font_let(f, i, args[0]);
        return 1;
    }
    if (gx_ieq(name, "Weight"))
    {
        GxVar b;
        if (get)
        {
            b = i_font_get(f, 2);
            *result = gx_vfromi(gx_v2b(b) ? 700 : 400, GXV_INTEGER);
        }
        else
        {
            b = gx_vfromb(GX_B(gx_v2ll(args[0]) > 550));
            i_font_let(f, 2, b);
        }
        gx_vfree(&b);
        return 1;
    }
    if (gx_ieq(name, "Charset")) /* (text is UTF-8: every set; what is given is not kept) */
    {
        if (get)
            *result = gx_vfromi(0, GXV_INTEGER);
        return 1;
    }
    return 0;
}

const GxClass gx_font_class = {"Font", sizeof(i_Font), i_font_init, NULL, i_font_fields, i_font_invoke, NULL};

/*---------------------------------------------------------------------------*/

GxObj *gx_font_of(GxObj *ctl)
{
    i_Font *f = (i_Font *)gx_onew(&gx_font_class);
    f->ctl = gx_oref(ctl);
    return (GxObj *)f;
}

/*---------------------------------------------------------------------------*/

void gx_font_give(GxObj *font, GxObj *ctl)
{
    int i;
    if (font == NULL)
        gx_err(91);
    if (font->cls != &gx_font_class)
        gx_err(13);
    if (((i_Font *)font)->ctl == ctl)
        return;
    for (i = 0; i < 6; ++i)
    {
        GxVar v = i_font_get((i_Font *)font, i), r = gx_ocall(ctl, i_CTL_PARTS[i], GX_LET, 1, &v);
        gx_vfree(&v);
        gx_vfree(&r);
    }
}
