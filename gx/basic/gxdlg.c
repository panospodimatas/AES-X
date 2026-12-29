/*
 * AES-X
 * nbgui: CommonDialog, what VB6's MSComDlg control did (Dim cd As New CommonDialog):
 * ShowOpen, ShowSave, ShowColor and ShowFont with the system's own dialogs (ncomp's
 * ncdialog.h: Windows's; elsewhere AESXCL's, A11). Where a system has no such dialog
 * (a web page) it is cancelled: error 32755 with CancelError, as when the user cancels.
 */

#include <gxrt/gxrt.h>
#include <ncomp/ncdialog.h>
#include "aesxcl.h"
#include "gxbind.h"
#include <stdlib.h>
#include <string.h>

typedef struct _dlg_t i_Dlg;
struct _dlg_t
{
    GxObj base;
    NCDlg c;
    gxbool cancelerror;
    GxPrintDlg p;           /* (A13 V6) ShowPrinter's: Copies, FromPage, ToPage, Min, Max, Orientation, PrinterDefault */
};

/* VB6's cdlCancel: CancelError True and the user cancelled */
#define i_CANCEL 32755

/*---------------------------------------------------------------------------*/

static void i_dlg_fields(GxObj *o)
{
    ncdlg_free(&((i_Dlg *)o)->c);
}

/*---------------------------------------------------------------------------*/

static void i_dlg_init(GxObj *o)
{
    ncdlg_init(&((i_Dlg *)o)->c);
    ((i_Dlg *)o)->p.copies = ((i_Dlg *)o)->p.orientation = ((i_Dlg *)o)->p.set = 1;
}

/*---------------------------------------------------------------------------*/

/* What a dialog gave: error 5 when it could not open; 32755 when cancelled and CancelError */
static void i_done(i_Dlg *d, const int r)
{
    if (r == NCDLG_FAILED)
        gx_errtext(5, "the dialog could not open");
    if (r == NCDLG_CANCEL && d->cancelerror)
        gx_errtext(i_CANCEL, "Cancel was selected.");
}

/*---------------------------------------------------------------------------*/

/* A Variant of len bytes of text */
static GxVar i_vstr(const char *text, const int32_t len)
{
    GxStr s = gx_snew(text, len);
    GxVar v = gx_vfroms(s);
    gx_sfree(&s);
    return v;
}

/*---------------------------------------------------------------------------*/

static int i_strprop(char **field, const char *name, const char *want, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    if (!gx_ieq(name, want))
        return 0;
    if ((kind & GX_GET) && nargs == 0)
    {
        const char *s = *field != NULL ? *field : "";
        /* Several files: NULs inside, so the length is the last name's end */
        int32_t len = (int32_t)strlen(s);
        while (*field != NULL && s[len] == '\0' && s[len + 1] != '\0' && strcmp(want, "FileName") == 0)
            len += 1 + (int32_t)strlen(s + len + 1);
        *result = i_vstr(s, len);
        return 1;
    }
    if ((kind & GX_LET) && nargs == 1)
    {
        GxStr s = gx_v2s(args[0]);
        ncdlg_set(field, gx_cstr(s));
        gx_sfree(&s);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_numprop(int32_t *field, const char *name, const char *want, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    if (!gx_ieq(name, want))
        return 0;
    if ((kind & GX_GET) && nargs == 0)
    {
        *result = gx_vfromi(*field, GXV_LONG);
        return 1;
    }
    if ((kind & GX_LET) && nargs == 1)
    {
        *field = (int32_t)gx_v2ll(args[0]);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_boolprop(int *field, const char *name, const char *want, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    if (!gx_ieq(name, want))
        return 0;
    if ((kind & GX_GET) && nargs == 0)
    {
        *result = gx_vfromb(*field ? -1 : 0);
        return 1;
    }
    if ((kind & GX_LET) && nargs == 1)
    {
        *field = gx_v2b(args[0]) ? 1 : 0;
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_dlg_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Dlg *d = (i_Dlg *)o;
    NCDlg *c = &d->c;
    int32_t color = (int32_t)c->color;
    if ((kind & GX_METHOD) && nargs == 0)
    {
        if (gx_ieq(name, "ShowOpen") || gx_ieq(name, "ShowSave"))
        {
            i_done(d, ncdlg_file(c, gx_ieq(name, "ShowSave")));
            return 1;
        }
        if (gx_ieq(name, "ShowColor"))
        {
            i_done(d, ncdlg_color(c));
            return 1;
        }
        if (gx_ieq(name, "ShowFont"))
        {
            i_done(d, ncdlg_font(c));
            return 1;
        }
        if (gx_ieq(name, "ShowHelp"))
            return 1;
        if (gx_ieq(name, "ShowPrinter"))
        {
            int r;
            d->p.flags = c->flags;
            r = gxprint_dialog(&d->p);
            c->flags = d->p.flags;
            i_done(d, r > 0 ? NCDLG_OK : r == 0 ? NCDLG_CANCEL : NCDLG_FAILED);
            return 1;
        }
    }
    if (gx_ieq(name, "FileTitle") && (kind & GX_GET) && nargs == 0)
    {
        const char *t = c->filetitle != NULL ? c->filetitle : "";
        *result = i_vstr(t, (int32_t)strlen(t));
        return 1;
    }
    if (gx_ieq(name, "FontSize") && (kind & GX_GET) && nargs == 0)
    {
        *result = gx_vfromd(c->fontsize, GXV_SINGLE);
        return 1;
    }
    if (gx_ieq(name, "FontSize") && (kind & GX_LET) && nargs == 1)
    {
        c->fontsize = (float)gx_v2d(args[0]);
        return 1;
    }
    if (i_numprop(&color, name, "Color", kind, nargs, args, result))
    {
        c->color = (uint32_t)color;
        return 1;
    }
    if (i_numprop(&d->p.copies, name, "Copies", kind, nargs, args, result) || i_numprop(&d->p.from, name, "FromPage", kind, nargs, args, result) ||
        i_numprop(&d->p.to, name, "ToPage", kind, nargs, args, result) || i_numprop(&d->p.min, name, "Min", kind, nargs, args, result) ||
        i_numprop(&d->p.max, name, "Max", kind, nargs, args, result) || i_numprop(&d->p.orientation, name, "Orientation", kind, nargs, args, result) ||
        i_boolprop(&d->p.set, name, "PrinterDefault", kind, nargs, args, result))
        return 1;
    if (gx_ieq(name, "CancelError"))
    {
        int ce = d->cancelerror != 0;
        if (!i_boolprop(&ce, name, "CancelError", kind, nargs, args, result))
            return 0;
        d->cancelerror = ce ? -1 : 0;
        return 1;
    }
    return i_strprop(&c->filename, name, "FileName", kind, nargs, args, result) || i_strprop(&c->filter, name, "Filter", kind, nargs, args, result) ||
           i_strprop(&c->initdir, name, "InitDir", kind, nargs, args, result) || i_strprop(&c->title, name, "DialogTitle", kind, nargs, args, result) ||
           i_strprop(&c->defext, name, "DefaultExt", kind, nargs, args, result) || i_strprop(&c->fontname, name, "FontName", kind, nargs, args, result) ||
           i_numprop(&c->filterindex, name, "FilterIndex", kind, nargs, args, result) || i_numprop(&c->flags, name, "Flags", kind, nargs, args, result) ||
           i_numprop(&c->maxfilesize, name, "MaxFileSize", kind, nargs, args, result) || i_boolprop(&c->bold, name, "FontBold", kind, nargs, args, result) ||
           i_boolprop(&c->italic, name, "FontItalic", kind, nargs, args, result) || i_boolprop(&c->underline, name, "FontUnderline", kind, nargs, args, result) ||
           i_boolprop(&c->strike, name, "FontStrikethru", kind, nargs, args, result);
}

/*---------------------------------------------------------------------------*/

const GxClass gx_commondialog_class = {"CommonDialog", sizeof(i_Dlg), i_dlg_init, NULL, i_dlg_fields, i_dlg_invoke, NULL};
