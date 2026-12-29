/*
 * AES-X
 * gxrt: run-time errors, On Error and the Err object
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GxFrame *i_FRAMES = NULL;
static int32_t i_NUMBER = 0;
static GxStr i_DESCRIPTION = NULL;
static GxStr i_SOURCE = NULL;
static GxStr i_HELPFILE = NULL;
static int32_t i_HELPCONTEXT = 0;
static int32_t i_LINE = 0;

/*---------------------------------------------------------------------------*/

static const char *i_message(int32_t number)
{
    switch (number)
    {
    case 0:
        return "";
    case 3:
        return "Return without GoSub";
    case 5:
        return "Invalid procedure call or argument";
    case 6:
        return "Overflow";
    case 7:
        return "Out of memory";
    case 9:
        return "Subscript out of range";
    case 10:
        return "This array is fixed or temporarily locked";
    case 11:
        return "Division by zero";
    case 13:
        return "Type mismatch";
    case 14:
        return "Out of string space";
    case 16:
        return "Expression too complex";
    case 17:
        return "Can't perform requested operation";
    case 18:
        return "User interrupt occurred";
    case 20:
        return "Resume without error";
    case 28:
        return "Out of stack space";
    case 35:
        return "Sub or Function not defined";
    case 48:
        return "Error in loading DLL";
    case 49:
        return "Bad DLL calling convention";
    case 51:
        return "Internal error";
    case 52:
        return "Bad file name or number";
    case 53:
        return "File not found";
    case 54:
        return "Bad file mode";
    case 55:
        return "File already open";
    case 57:
        return "Device I/O error";
    case 58:
        return "File already exists";
    case 59:
        return "Bad record length";
    case 61:
        return "Disk full";
    case 62:
        return "Input past end of file";
    case 63:
        return "Bad record number";
    case 67:
        return "Too many files";
    case 70:
        return "Permission denied";
    case 75:
        return "Path/File access error";
    case 76:
        return "Path not found";
    case 91:
        return "Object variable or With block variable not set";
    case 92:
        return "For loop not initialized";
    case 93:
        return "Invalid pattern string";
    case 94:
        return "Invalid use of Null";
    case 298:
        return "System DLL could not be loaded";
    case 320:
        return "Can't use character device names in specified file names";
    case 321:
        return "Invalid file format";
    case 322:
        return "Can't create necessary temporary file";
    case 325:
        return "Invalid format in resource file";
    case 326:
        return "Resource not found";
    case 457:
        return "This key is already associated with an element of this collection";
    case 340:
        return "Control array element doesn't exist";
    case 341:
        return "Invalid control array index";
    case 343:
        return "Object not an array";
    case 360:
        return "Object already loaded";
    case 361:
        return "Can't load or unload this object";
    case 362:
        return "Can't unload controls created at design time";
    case 364:
        return "Object was unloaded";
    case 380:
        return "Invalid property value";
    case 381:
        return "Invalid property array index";
    case 424:
        return "Object required";
    case 382:
        return "Property can't be set at run time";
    case 383:
        return "Property is read-only";
    case 387:
        return "Property can't be set on this control";
    case 393:
        return "Property can't be read at run time";
    case 394:
        return "Property is write-only";
    case 400:
        return "Form already displayed; can't show modally";
    case 366:
        return "No MDI form available to load";
    case 403:
        return "MDI forms cannot be shown modally";
    case 404:
        return "MDI child forms cannot be shown modally";
    case 401:
        return "Can't show non-modal form when modal form is displayed";
    case 422:
        return "Property not found";
    case 423:
        return "Property or method not found";
    case 429:
        return "ActiveX component can't create object";
    case 430:
        return "Class doesn't support Automation";
    case 438:
        return "Object doesn't support this property or method";
    case 730:
        return "Control not found";
    case 445:
        return "Object doesn't support this action";
    case 446:
        return "Object doesn't support named arguments";
    case 448:
        return "Named argument not found";
    case 449:
        return "Argument not optional";
    case 450:
        return "Wrong number of arguments or invalid property assignment";
    case 68:
        return "Device unavailable";
    case 71:
        return "Disk not ready";
    case 74:
        return "Can't rename with different drive";
    case 451:
        return "Property let procedure not defined and property get procedure did not return an object";
    case 453:
        return "Specified DLL function not found";
    case 458:
        return "Variable uses an Automation type not supported in Visual Basic";
    case 460:
        return "Invalid Clipboard format";
    case 461:
        return "Specified format doesn't match format of data";
    case 480:
        return "Can't create AutoRedraw image";
    case 481:
        return "Invalid picture";
    case 482:
        return "Printer error";
    case 485:
        return "Invalid picture type";
    case 520:
        return "Can't empty Clipboard";
    case 521:
        return "Can't open Clipboard";
    case 735:
        return "Can't save file to TEMP directory";
    case 744:
        return "Search text not found";
    case 746:
        return "Replacements too long";
    default:
        return "Application-defined or object-defined error";
    }
}

/*---------------------------------------------------------------------------*/

void gx_try(GxFrame *f)
{
    f->prev = i_FRAMES;
    f->mode = 0;
    f->handler = 0;
    f->inhandler = 0;
    f->err_st = 0;
    f->line = 0;
    f->leaves = gx_leaves;
    i_FRAMES = f;
}

/*---------------------------------------------------------------------------*/

void gx_untry(GxFrame *f)
{
    i_FRAMES = f->prev;
}

/*---------------------------------------------------------------------------*/

static GxStr i_lit(const char *s)
{
    return gx_snew(s, (int32_t)strlen(s));
}

/*---------------------------------------------------------------------------*/

GxLeave *gx_leaves = NULL;
static i_Hold *i_HOLDS = NULL;

void i_hold(i_Hold *h, GxVar v)
{
    h->v = v;
    h->frame = i_FRAMES;
    h->prev = i_HOLDS;
    i_HOLDS = h;
}

void i_unhold(i_Hold *h)
{
    i_HOLDS = h->prev;
    gx_vfree(&h->v);
}

GxStr i_argstr(i_Args *a, GxVar v)
{
    GxVar t = {0};
    if (v.vt == GXV_NULL)
        gx_err(13);
    t.vt = GXV_STRING;
    t.u.s = gx_v2s(v);
    i_hold(&a->h[a->n++], t);
    return t.u.s;
}

void i_argsdone(i_Args *a)
{
    while (a->n > 0)
        i_unhold(&a->h[--a->n]);
}

GX_NORETURN void i_errf(int32_t number, const char *fmt, ...)
{
    char t[300];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(t, sizeof(t), fmt, ap);
    va_end(ap);
    gx_errtext(number, t);
}

/* Err as it is, while something is released whose Class_Terminate may change it */
typedef struct
{
    int32_t number, context;
    GxStr source, description, helpfile;
} i_Err;

static i_Err i_keep(void)
{
    i_Err e;
    e.number = i_NUMBER;
    e.context = i_HELPCONTEXT;
    e.source = gx_sref(i_SOURCE);
    e.description = gx_sref(i_DESCRIPTION);
    e.helpfile = gx_sref(i_HELPFILE);
    return e;
}

static void i_putback(i_Err *e)
{
    i_NUMBER = e->number;
    i_HELPCONTEXT = e->context;
    gx_smove(&i_SOURCE, &e->source);
    gx_smove(&i_DESCRIPTION, &e->description);
    gx_smove(&i_HELPFILE, &e->helpfile);
}

/* What was held since the frame to came: released; then the locals of the procedures between, the innermost first */
static void i_letgo(const GxFrame *to)
{
    while (i_HOLDS != NULL)
    {
        i_Hold *h = i_HOLDS;
        const GxFrame *f = i_FRAMES;
        i_Err e;
        while (f != NULL && f != to && f != h->frame)
            f = f->prev;
        if (f == NULL || f != h->frame)
            break;
        e = i_keep();
        i_unhold(h);
        i_putback(&e);
    }
    while (gx_leaves != to->leaves && gx_leaves != NULL)
    {
        const GxLeave *l = gx_leaves;
        i_Err e = i_keep();
        int32_t i;
        gx_leaves = l->prev;
        for (i = 0; i < l->n; ++i)
            l->fn[i](l->at[i]);
        i_putback(&e);
    }
}

/*---------------------------------------------------------------------------*/

/* The error set: to the nearest handler, or the end of the program */
GX_NORETURN static void i_throw(int32_t number)
{
    GxFrame *f;
    /* The nearest procedure whose handler is on; those between are left */
    for (f = i_FRAMES; f != NULL; f = f->prev)
    {
        if (f->mode != 0 && !f->inhandler)
            break;
    }
    if (f != NULL)
    {
        i_letgo(f);
        i_LINE = f->line;
        i_FRAMES = f;
        longjmp(f->jb, 1);
    }

    i_files_end();
    fflush(stdout);
    fprintf(stderr, "Run-time error '%d':\n\n%s\n", (int)number, gx_cstr(i_DESCRIPTION));
    exit(1);
}

/*---------------------------------------------------------------------------*/

void gx_raise(int32_t number, GxStr source, GxStr description)
{
    if (number == 0)
    {
        /* Err.Raise 0 is itself an error */
        number = 5;
        source = NULL;
        description = NULL;
    }
    i_NUMBER = number;
    gx_sfree(&i_HELPFILE);
    i_HELPCONTEXT = 0;
    gx_sset(&i_SOURCE, source);
    if (description != NULL)
        gx_sset(&i_DESCRIPTION, description);
    else
    {
        GxStr d = i_lit(i_message(number));
        gx_smove(&i_DESCRIPTION, &d);
    }
    i_throw(number);
}

/*---------------------------------------------------------------------------*/

/* Err.Raise with a help file and its topic; what is left out stays as Err has it, as in VB6 */
void gx_raisex(int32_t number, GxStr source, GxStr description, GxStr helpfile, int32_t helpcontext)
{
    if (number == 0)
        gx_err(5);
    i_NUMBER = number;
    gx_sset(&i_SOURCE, source);
    gx_sset(&i_HELPFILE, helpfile);
    i_HELPCONTEXT = helpcontext;
    if (description != NULL)
    {
        gx_sset(&i_DESCRIPTION, description);
    }
    else
    {
        GxStr d = i_lit(i_message(number));
        gx_smove(&i_DESCRIPTION, &d);
    }
    i_throw(number);
}

/*---------------------------------------------------------------------------*/

/* An error with a description of its own (UTF-8), as a DLL's "File not found: user33" */
void gx_errtext(int32_t number, const char *text)
{
    GxStr d = i_lit(text);
    i_NUMBER = number;
    gx_sfree(&i_HELPFILE);
    i_HELPCONTEXT = 0;
    gx_sset(&i_SOURCE, NULL);
    gx_smove(&i_DESCRIPTION, &d);
    i_throw(number);
}

/*---------------------------------------------------------------------------*/

void gx_err(int32_t number)
{
    gx_raise(number, NULL, NULL);
}

/*---------------------------------------------------------------------------*/

void gx_reraise(void)
{
    i_throw(i_NUMBER);
}

/*---------------------------------------------------------------------------*/

void gx_errclear(void)
{
    i_NUMBER = 0;
    i_LINE = 0;
    i_HELPCONTEXT = 0;
    gx_sfree(&i_DESCRIPTION);
    gx_sfree(&i_SOURCE);
    gx_sfree(&i_HELPFILE);
}

/*---------------------------------------------------------------------------*/

/* Err.Number = n and the others, which raise nothing */
void gx_errsetnum(int32_t number)
{
    i_NUMBER = number;
}

/*---------------------------------------------------------------------------*/

void gx_errsetdesc(GxStr s)
{
    gx_sset(&i_DESCRIPTION, s);
}

/*---------------------------------------------------------------------------*/

void gx_errsetsrc(GxStr s)
{
    gx_sset(&i_SOURCE, s);
}

/*---------------------------------------------------------------------------*/

void gx_errsethelp(GxStr s)
{
    gx_sset(&i_HELPFILE, s);
}

/*---------------------------------------------------------------------------*/

void gx_errsetcontext(int32_t n)
{
    i_HELPCONTEXT = n;
}

/*---------------------------------------------------------------------------*/

GxStr gx_errhelp(void)
{
    return gx_sref(i_HELPFILE);
}

/*---------------------------------------------------------------------------*/

int32_t gx_errcontext(void)
{
    return i_HELPCONTEXT;
}

/*---------------------------------------------------------------------------*/

/* Erl: the last numbered line passed before the error; 0 none */
int32_t gx_erl(void)
{
    return i_LINE;
}

/*---------------------------------------------------------------------------*/

int32_t gx_errnum(void)
{
    return i_NUMBER;
}

/*---------------------------------------------------------------------------*/

GxStr gx_errdesc(void)
{
    return gx_sref(i_DESCRIPTION);
}

/*---------------------------------------------------------------------------*/

GxStr gx_errsrc(void)
{
    return gx_sref(i_SOURCE);
}

/*---------------------------------------------------------------------------*/

GxStr gx_error_s(int32_t number)
{
    if (number < 0 || number > 65535)
        gx_err(5);
    if (number >= 1000 && strcmp(i_message(number), i_message(-1)) == 0)
        return i_lit("Application-defined or object-defined error");
    return i_lit(i_message(number));
}
