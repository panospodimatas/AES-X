/*
 * AES-X
 * gxrt: VB6's Printer and Printers (A13 V6). What prints is AESXCL's, so a program with
 * a form has it (gx/basic/gxprint.c gives gx_printing); in one without, asking for the
 * Printer is error 482.
 *
 * A Printer object is one of the system's printers with its own settings and page; the
 * name Printer is one of them, the default printer's until Set Printer = another.
 */

#include "gxrt.h"
#include <stdlib.h>

typedef struct _printer_t i_Printer;
struct _printer_t
{
    GxObj base;
    void *p;
};

const GxPrinting *gx_printing;
static GxObj *i_CUR;

/*---------------------------------------------------------------------------*/

static const GxPrinting *i_print(void)
{
    if (gx_printing == NULL)
        gx_errtext(482, "Printer error: only a program with a form prints");
    return gx_printing;
}

/*---------------------------------------------------------------------------*/

/* The printer of that number, -1 the default one */
static GxObj *i_new(int32_t at)
{
    void *p = i_print()->open(at);
    i_Printer *o;
    if (p == NULL)
        gx_err(at < 0 ? 482 : 9);
    o = (i_Printer *)gx_onew(&gx_printer_class);
    o->p = p;
    return (GxObj *)o;
}

/*---------------------------------------------------------------------------*/

static void i_fields(GxObj *o)
{
    if (((i_Printer *)o)->p != NULL && gx_printing != NULL)
        gx_printing->close(((i_Printer *)o)->p);
}

/*---------------------------------------------------------------------------*/

static int i_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    return i_print()->invoke(o, ((i_Printer *)o)->p, name, kind, nargs, args, result);
}

/*---------------------------------------------------------------------------*/

const GxClass gx_printer_class = {"Printer", sizeof(i_Printer), NULL, NULL, i_fields, i_invoke, NULL};

/*---------------------------------------------------------------------------*/

GxObj *gx_printer(void)
{
    if (i_CUR == NULL)
        i_CUR = i_new(-1);
    return i_CUR;
}

/*---------------------------------------------------------------------------*/

void gx_setprinter(GxObj *o)
{
    if (o == NULL)
        gx_err(91);
    if (o->cls != &gx_printer_class)
        gx_err(13);
    gx_oref(o);
    gx_ofree(&i_CUR);
    i_CUR = o;
}

/*---------------------------------------------------------------------------*/

void *gx_printer_impl(GxObj *o)
{
    return o != NULL && o->cls == &gx_printer_class ? ((i_Printer *)o)->p : NULL;
}

/*---------------------------------------------------------------------------*/

/* The program ends: what was not printed yet is (VB6's EndDoc of its own) */
void gx_printer_end(void)
{
    if (i_CUR != NULL)
        gx_ofree(&i_CUR);
}

/*---------------------------------------------------------------------------*/

/* Printers: Count, Item(i) from 0, For Each */
static int i_all_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int32_t n = i_print()->count();
    (void)o;
    if (!(kind & (GX_GET | GX_METHOD)))
        return 0;
    if (gx_ieq(name, "Count") && nargs == 0)
    {
        *result = gx_vfromi(n, GXV_LONG);
        return 1;
    }
    if (gx_ieq(name, "Item") && nargs == 1)
    {
        int64_t i = gx_v2ll(args[0]);
        GxObj *p;
        if (i < 0 || i >= n)
            gx_err(9);
        p = i_new((int32_t)i);
        *result = gx_vfromo(p);
        gx_ofree(&p);
        return 1;
    }
    if (gx_ieq(name, "_NewEnum") && nargs == 0)
    {
        GxVar *v = calloc((size_t)n + 1, sizeof(GxVar));
        int32_t i;
        if (v == NULL)
            gx_err(7);
        for (i = 0; i < n; ++i)
        {
            GxObj *p = i_new(i);
            v[i] = gx_vfromo(p);
            gx_ofree(&p);
        }
        result->u.a = gx_varray(n, v);
        result->vt = GXV_ARRAY | GXV_VARIANT;
        for (i = 0; i < n; ++i)
            gx_vfree(&v[i]);
        free(v);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

const GxClass gx_printers_class = {"Printers", sizeof(GxObj), NULL, NULL, NULL, i_all_invoke, NULL};

GxObj *gx_printers(void)
{
    static GxObj o = {1, 0, &gx_printers_class, NULL};
    return &o;
}
