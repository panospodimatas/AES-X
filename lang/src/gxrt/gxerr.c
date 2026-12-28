/*
 * AES-X
 * gxrt: run-time errors, On Error and the Err object
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GxFrame *i_FRAMES = NULL;
static int32_t i_NUMBER = 0;
static GxStr i_DESCRIPTION = NULL;
static GxStr i_SOURCE = NULL;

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
    case 20:
        return "Resume without error";
    case 28:
        return "Out of stack space";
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
    case 94:
        return "Invalid use of Null";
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
    case 383:
        return "Property is read-only";
    case 438:
        return "Object doesn't support this property or method";
    case 730:
        return "Control not found";
    case 449:
        return "Argument not optional";
    case 450:
        return "Wrong number of arguments or invalid property assignment";
    case 68:
        return "Device unavailable";
    case 71:
        return "Disk not ready";
    case 481:
        return "Invalid picture";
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

/* An error with a description of its own (UTF-8), as a DLL's "File not found: user33" */
void gx_errtext(int32_t number, const char *text)
{
    GxStr d = i_lit(text);
    i_NUMBER = number;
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

void gx_errclear(void)
{
    i_NUMBER = 0;
    gx_sfree(&i_DESCRIPTION);
    gx_sfree(&i_SOURCE);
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
