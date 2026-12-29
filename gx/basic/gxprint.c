/*
 * gx (AES-X A13 V6): VB6's Printer, Printers, CommonDialog.ShowPrinter and a form's PrintForm, on AESXCL's printing
 * (aesxcl.h).  A Printer is a page drawn on as a form is (gxdraw.c), in the printer's pixels -- ScaleMode is twips
 * until the program has another -- and handed over as it ends: NewPage, EndDoc, a Print below its last line.  The job
 * begins with its first page and ends with EndDoc, or with the program.
 *
 * Every system has "PDF file" as the last of its printers; FileName (gxBasic's own) is where it goes, and any other
 * printer's job too when it is set.  Without one the user is asked for it.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include "gxbind.h"
#include <ncomp/ncdialog.h>

typedef struct _prn_t i_Prn;
struct _prn_t
{
    AxPrinterInfo info;
    AxPrintSetup s;
    int ready;              /* s is the printer's (asked for as it is first needed: a network's takes its time) */
    AxControl *page;
    GxDraw *g;
    AxPrintJob *job;
    int32_t npage;
    int drawn;              /* something is on the page */
    char *file;             /* FileName */
    char *asked;            /* the file the user gave this job's */
    int tofile;             /* ShowPrinter's "Print to file" */
    int transparent, track, rtl;
    int32_t zoom;
};

/* ---- printers ------------------------------------------------------------------------------------------------ */

static AxPrinterInfo *i_list(int32_t *n)
{
    int room = 32, k;
    for (;; )
    {
        AxPrinterInfo *p = calloc((size_t)room, sizeof(*p));
        if (p == NULL)
            gx_err(7);
        k = ax_printers(p, room);
        if (k <= room)
        {
            *n = k;
            return p;
        }
        free(p);
        room = k + 8;
    }
}

static int32_t i_count(void)
{
    int32_t n;
    free(i_list(&n));
    return n;
}

static void *i_open(int32_t at)
{
    int32_t n, i;
    AxPrinterInfo *l = i_list(&n);
    i_Prn *p = NULL;
    for (i = 0; at < 0 && i < n; ++i)
        if (l[i].is_default)
            at = i;
    if (at >= 0 && at < n)
        p = calloc(1, sizeof(*p));
    if (p != NULL)
    {
        p->info = l[at];
        p->npage = 1;
        p->zoom = 100;
        p->transparent = p->track = 1;
        p->page = ax_page_new();
        p->g = gxdraw_page(p->page);
    }
    free(l);
    return p;
}

static void i_size(i_Prn *p)
{
    ax_page_size(p->page, p->s.page_w, p->s.page_h, p->s.dpi);
    gxdraw_dpi(p->g, p->s.dpi);
}

static void i_ready(i_Prn *p)
{
    if (p->ready)
        return;
    if (!ax_printer_setup(p->info.name, &p->s))
        gx_err(482);
    p->ready = 1;
    i_size(p);
}

/* ---- the job --------------------------------------------------------------------------------------------------- */

/* where a PDF goes: FileName, else what the user says (NULL: cancelled, or nobody to ask); malloc'd */
char *gxprint_ask(const char *title)
{
    NCDlg d;
    char *r = NULL, name[200];
    size_t n = 0;
    if (gxgui_hidden())
        return NULL;
    for (; *title != '\0' && n < sizeof(name) - 5; ++title)
        name[n++] = strchr("\\/:*?\"<>|", *title) != NULL ? '_' : *title;
    strcpy(name + n, ".pdf");
    ncdlg_init(&d);
    ncdlg_set(&d.filename, name);
    ncdlg_set(&d.filter, "PDF (*.pdf)|*.pdf");
    ncdlg_set(&d.defext, "pdf");
    d.flags = 2;                            /* (cdlOFNOverwritePrompt) */
    if (ncdlg_file(&d, 1) == NCDLG_OK && d.filename != NULL && d.filename[0] != '\0')
        r = strdup(d.filename);
    ncdlg_free(&d);
    return r;
}

static AxPrintJob *i_begin(i_Prn *p)
{
    GxStr t = gx_app_title();
    const char *title = gx_cstr(t), *file = p->file;
    AxPrintJob *j = NULL;
    int ask = file == NULL && (p->tofile || strcmp(p->info.name, AX_PDF_PRINTER) == 0);
    if (ask)
    {
        free(p->asked);
        file = p->asked = gxprint_ask(title);
    }
    if (!ask || file != NULL)
        j = ax_print_begin(p->info.name, file, title, &p->s);
    gx_sfree(&t);
    return j;
}

/* What is there forgotten: the next thing drawn begins a job */
static void i_reset(i_Prn *p)
{
    p->job = NULL;
    p->npage = 1;
    p->drawn = 0;
    ax_member_call(p->page, "Cls", NULL, 0, NULL);
}

static void i_pageout(i_Prn *p)
{
    int ok;
    i_ready(p);
    if (p->job == NULL)
        p->job = i_begin(p);
    ok = p->job != NULL && ax_print_page(p->job, p->page, &p->s);
    if (!ok)
    {
        ax_print_end(p->job, 0);
        i_reset(p);
        gx_err(482);
    }
    p->drawn = 0;
}

static void i_newpage(i_Prn *p)
{
    i_pageout(p);
    p->npage++;
}

static void i_enddoc(i_Prn *p)
{
    if (p->drawn)
        i_pageout(p);
    if (p->job != NULL)
    {
        int ok = ax_print_end(p->job, 1);
        i_reset(p);
        if (!ok)
            gx_err(482);
    }
}

static void i_close(void *data)
{
    i_Prn *p = data;
    /* (its last pages: no error to raise any more) */
    if (p->drawn && p->job == NULL)
        p->job = i_begin(p);
    if (p->job != NULL)
    {
        if (p->drawn)
            ax_print_page(p->job, p->page, &p->s);
        ax_print_end(p->job, 1);
    }
    gxdraw_destroy(&p->g);
    ax_page_free(p->page);
    free(p->file);
    free(p->asked);
    free(p);
}

/* ---- members ------------------------------------------------------------------------------------------------------ */

static void i_text(GxVar *result, const char *s)
{
    GxStr t = gx_snew(s, (int32_t)strlen(s));
    *result = gx_vfroms(t);
    gx_sfree(&t);
}

/* A printer's setting changed: the printer asked what it makes of it */
static void i_change(i_Prn *p, const AxPrintSetup *to, const int *field, const int want)
{
    AxPrintSetup s = *to;
    ptrdiff_t at = (const char *)field - (const char *)to;
    if (p->drawn)
        gx_err(396);                        /* (cannot be set within a page) */
    if (!ax_printer_setup(p->info.name, &s))
        gx_err(482);
    if (*(const int *)((const char *)&s + at) != want)
        gx_err(483);                        /* (the driver has not that) */
    p->s = s;
    i_size(p);
}

/* Orientation, PaperSize ...: 0 none of them */
static int i_setting(i_Prn *p, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const struct { const char *name; size_t at; int lo, hi; } t[] = {
        {"Orientation", offsetof(AxPrintSetup, orientation), 1, 2}, {"PaperSize", offsetof(AxPrintSetup, paper), 1, 32767},
        {"PaperBin", offsetof(AxPrintSetup, bin), 1, 32767}, {"PrintQuality", offsetof(AxPrintSetup, quality), -4, 32767},
        {"ColorMode", offsetof(AxPrintSetup, color), 1, 2}, {"Copies", offsetof(AxPrintSetup, copies), 1, 32767},
        {"Duplex", offsetof(AxPrintSetup, duplex), 1, 3}};
    size_t i;
    for (i = 0; i < sizeof(t) / sizeof(t[0]); ++i)
    {
        int *f = (int *)((char *)&p->s + t[i].at);
        if (!gx_ieq(name, t[i].name))
            continue;
        i_ready(p);
        if ((kind & GX_GET) && nargs == 0)
        {
            *result = gx_vfromi(*f, GXV_INTEGER);
            return 1;
        }
        if ((kind & GX_LET) && nargs == 1)
        {
            AxPrintSetup s = p->s;
            int64_t v = gx_v2ll(args[0]);
            if (v < t[i].lo || v > t[i].hi || v == 0)
                gx_err(380);
            if (*f == (int)v)
                return 1;
            if (gx_ieq(name, "Copies"))     /* (the job's: no page changes by it) */
            {
                p->s.copies = (int)v;
                return 1;
            }
            if (s.paper == 256 && gx_ieq(name, "Orientation"))
                s.width = p->s.height, s.height = p->s.width;
            *(int *)((char *)&s + t[i].at) = (int)v;
            i_change(p, &s, (const int *)((const char *)&s + t[i].at), (int)v);
            return 1;
        }
        return 0;
    }
    return 0;
}

static double i_num(i_Prn *p, const char *name)
{
    AxValue v = {AXV_NONE, 0, 0, NULL};
    ax_member_get(p->page, name, NULL, 0, &v);
    return v.type == AXV_REAL ? v.r : (double)v.i;
}

/* Print: a line that does not fit under the last begins the next page (VB6's) */
static void i_printline(i_Prn *p, const char *s, size_t n, int nl)
{
    AxValue a[2] = {{AXV_STR, 0, 0, NULL}, {AXV_BOOL, 0, 0, NULL}}, h = {AXV_NONE, 0, 0, NULL};
    char *t = malloc(n + 1);
    double y = i_num(p, "CurrentY");
    if (t == NULL)
        gx_err(7);
    memcpy(t, s, n);
    t[n] = '\0';
    a[0].s = t;
    a[1].i = nl, a[1].r = nl;
    ax_member_call(p->page, "TextHeight", a, 1, &h);
    if (y > 0 && y + (double)h.i > p->s.page_h && (n > 0 || nl))
    {
        free(t);
        i_newpage(p);
        t = malloc(n + 1);
        if (t == NULL)
            gx_err(7);
        memcpy(t, s, n);
        t[n] = '\0';
        a[0].s = t;
    }
    ax_member_call(p->page, "Print", a, 2, NULL);
    free(t);
    p->drawn = 1;
}

static void i_print(i_Prn *p, GxVar text, int nl)
{
    GxStr s = gx_v2s(text);
    char *all = strdup(gx_cstr(s)), *t = all;
    gx_sfree(&s);
    if (all == NULL)
        gx_err(7);
    for (;; )
    {
        size_t n = strcspn(t, "\r\n");
        int last = t[n] == '\0';
        i_printline(p, t, n, last ? nl : 1);
        if (last)
            break;
        t += n + (t[n] == '\r' && t[n + 1] == '\n' ? 2 : 1);
    }
    free(all);
}

static int i_flag(int *f, const char *name, const char *want, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    if (!gx_ieq(name, want))
        return 0;
    if ((kind & GX_GET) && nargs == 0)
        *result = gx_vfromb(GX_B(*f));
    else if ((kind & GX_LET) && nargs == 1)
        *f = gx_v2b(args[0]) != 0;
    else
        return 0;
    return 1;
}

static int i_invoke(GxObj *o, void *data, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const char *const draws[] = {"Line", "Circle", "PSet", "PaintPicture", NULL};
    static const char *const none[] = {"Picture", "Image", "Point", "Cls", "AutoRedraw", "AutoSize", "ToolTipText", "BackColor", NULL};
    i_Prn *p = data;
    int get = (kind & GX_GET) && nargs == 0, let = (kind & GX_LET) && nargs == 1, call = (kind & GX_METHOD) && nargs == 0, i, change = 0;
    if (gx_ieq(name, "DeviceName") && get)
        return i_text(result, p->info.name), 1;
    if (gx_ieq(name, "DriverName") && get)
        return i_text(result, p->info.driver), 1;
    if (gx_ieq(name, "Port") && get)
        return i_text(result, p->info.port), 1;
    if (gx_ieq(name, "FileName") && get)
        return i_text(result, p->file != NULL ? p->file : ""), 1;
    if (gx_ieq(name, "FileName") && let)
    {
        GxStr s = gx_v2s(args[0]);
        const char *t = gx_cstr(s);
        free(p->file);
        p->file = t[0] != '\0' ? strdup(t) : NULL;
        gx_sfree(&s);
        return 1;
    }
    if (gx_ieq(name, "Page") && get)
        return *result = gx_vfromi(p->npage, GXV_INTEGER), 1;
    if (gx_ieq(name, "FontCount") && get)
        return *result = gx_vfromi(gx_screen_fontcount(), GXV_INTEGER), 1;
    if (gx_ieq(name, "Fonts") && (kind & (GX_GET | GX_METHOD)) && nargs == 1)
    {
        GxStr s = gx_screen_fonts((int32_t)gx_v2ll(args[0]));
        *result = gx_vfroms(s);
        gx_sfree(&s);
        return 1;
    }
    if (i_flag(&p->transparent, name, "FontTransparent", kind, nargs, args, result) || i_flag(&p->track, name, "TrackDefault", kind, nargs, args, result) ||
        i_flag(&p->rtl, name, "RightToLeft", kind, nargs, args, result) || i_setting(p, name, kind, nargs, args, result))
        return 1;
    if (gx_ieq(name, "Zoom") && (get || let))
    {
        if (get)
            *result = gx_vfromi(p->zoom, GXV_LONG);
        else if (gx_v2ll(args[0]) != 0 && gx_v2ll(args[0]) != 100)
            gx_err(483);                    /* (no driver here zooms) */
        return 1;
    }
    i_ready(p);
    if (gx_ieq(name, "NewPage") && call)
        return i_newpage(p), 1;
    if (gx_ieq(name, "EndDoc") && call)
        return i_enddoc(p), 1;
    if (gx_ieq(name, "KillDoc") && call)
    {
        if (p->job != NULL)
            ax_print_end(p->job, 0);
        i_reset(p);
        return 1;
    }
    if ((gx_ieq(name, "TwipsPerPixelX") || gx_ieq(name, "TwipsPerPixelY")) && get)
        return *result = gx_vfromd(1440.0 / p->s.dpi, GXV_SINGLE), 1;
    if ((gx_ieq(name, "Width") || gx_ieq(name, "Height")) && (get || let))
    {
        /* the paper's, in twips; another size: a paper of the program's own */
        int *f = gx_ieq(name, "Width") ? &p->s.width : &p->s.height;
        if (get)
            *result = gx_vfromi((int32_t)lround(*f * 1440.0 / 254), GXV_LONG);
        else
        {
            AxPrintSetup s = p->s;
            double v = gx_v2d(args[0]) * 254 / 1440;
            if (!(v >= 1 && v <= 32767))
                gx_err(380);
            s.paper = 256;
            *(f == &p->s.width ? &s.width : &s.height) = (int)lround(v);
            i_change(p, &s, &s.paper, 256);
        }
        return 1;
    }
    if (gx_ieq(name, "Font"))
    {
        if (get)
        {
            GxObj *f = gx_font_of(o);
            *result = gx_vfromo(f);
            gx_ofree(&f);
            return 1;
        }
        if ((kind & (GX_SET | GX_LET)) && nargs == 1)
            return gx_font_give(gx_vobj(args[0]), o), 1;
        return 0;
    }
    for (i = 0; none[i] != NULL; ++i)
        if (gx_ieq(name, none[i]))
            return 0;
    if (gx_ieq(name, "Print") && (kind & GX_METHOD) && nargs == 2)
        return i_print(p, args[0], gx_v2b(args[1]) != 0), 1;
    if (!gxdraw_invoke(p->g, name, kind, nargs, args, result, &change) && !gxgui_look(p->page, name, kind, nargs, args, result))
        return 0;
    for (i = 0; draws[i] != NULL; ++i)
        if (gx_ieq(name, draws[i]))
            p->drawn = 1;
    return 1;
}

static const GxPrinting i_PRINTING = {i_count, i_open, i_close, i_invoke};

void gxprint_init(void)
{
    gx_printing = &i_PRINTING;
}

/* ---- PrintForm: the form as it is on the screen, a page of its own ------------------------------------------------- */

void gxprint_form(AxControl *form)
{
    i_Prn *p = gx_printer_impl(gx_printer());
    AxControl *page;
    AxPrintJob *j;
    int w, h, ok = 0;
    uint32_t *px;
    double k;
    i_ready(p);
    px = ax_form_image(form, &w, &h);
    if (px == NULL)
        gx_err(482);
    page = ax_page_new();
    ax_page_size(page, p->s.page_w, p->s.page_h, p->s.dpi);
    k = p->s.dpi / 96.0;
    if (w * k > p->s.page_w)                /* (one wider than the paper: as wide as it) */
        k = (double)p->s.page_w / w;
    if (h * k > p->s.page_h)
        k = (double)p->s.page_h / h;
    ax_surface_paint(page, px, w, h, 0, 0, (int)(w * k), (int)(h * k), 0xCC0020);
    free(px);
    j = i_begin(p);
    if (j != NULL)
    {
        ok = ax_print_page(j, page, &p->s);
        ok = ax_print_end(j, ok) && ok;
    }
    ax_page_free(page);
    if (!ok)
        gx_err(482);
}

/* ---- CommonDialog.ShowPrinter --------------------------------------------------------------------------------------- */

/* 1 chosen (the Printer is what was chosen when set is not 0), 0 cancelled, -1 it could not open */
int gxprint_dialog(GxPrintDlg *d)
{
    i_Prn *p = gx_printer_impl(gx_printer());
    AxPrintDialog a;
    int32_t n, i;
    int r;
    i_ready(p);
    memset(&a, 0, sizeof(a));
    strcpy(a.name, p->info.name);
    a.setup = p->s;
    a.setup.copies = d->copies > 0 ? d->copies : 1;
    if (d->orientation == 1 || d->orientation == 2)
    {
        if (a.setup.paper == 256 && d->orientation != a.setup.orientation)
            a.setup.width = p->s.height, a.setup.height = p->s.width;
        a.setup.orientation = d->orientation;
    }
    a.min_page = d->min, a.max_page = d->flags & 8 ? 0 : d->max;
    a.from_page = d->from, a.to_page = d->to;
    a.selection = (d->flags & 4) == 0;      /* cdlPDNoSelection, cdlPDNoPageNums 8 */
    a.range = d->flags & 1 ? 1 : d->flags & 2 ? 2 : 0;
    a.collate = (d->flags & 0x10) != 0, a.to_file = (d->flags & 0x20) != 0, a.only_setup = (d->flags & 0x40) != 0;
    r = ax_print_dialog(&a);
    if (r != 1)
        return r;
    d->copies = a.setup.copies, d->orientation = a.setup.orientation;
    d->from = a.from_page, d->to = a.to_page;
    d->flags = (d->flags & ~0x33) | (a.range == 1 ? 1 : a.range == 2 ? 2 : 0) | (a.collate ? 0x10 : 0) | (a.to_file ? 0x20 : 0);
    if (!d->set)
        return 1;
    if (strcmp(a.name, p->info.name) != 0)
    {
        GxVar at;
        GxObj *all = gx_printers();
        AxPrinterInfo *l = i_list(&n);
        for (i = 0; i < n && strcmp(l[i].name, a.name) != 0; ++i)
            ;
        free(l);
        if (i < n)
        {
            GxVar o;
            at = gx_vfromi(i, GXV_LONG);
            o = gx_ocall(all, "Item", GX_GET, 1, &at);
            gx_setprinter(gx_vobj(o));
            gx_vfree(&o);
            p = gx_printer_impl(gx_printer());
        }
    }
    p->tofile = a.to_file;
    if (!p->drawn)
    {
        AxPrintSetup s = a.setup;
        p->ready = 0;
        if (ax_printer_setup(p->info.name, &s))
        {
            p->s = s;
            p->ready = 1;
            i_size(p);
        }
    }
    return 1;
}
