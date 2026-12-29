/*
 * gx (AES-X, A13): gxPascal's Printers and the Dialogs unit's print dialogs -- Delphi's TPrinter on AESXCL's printing
 * (aesxcl.h).  There is one printer of the program's, as Delphi's: its settings here, so TPrintDialog's choice is
 * Printer's; its page is a canvas (ax_page_canvas) that Printer.Canvas draws on (gxcanvas.c lends it).
 *
 * Every system has "PDF file" as the last of its printers; Printer.FileName (gxPascal's own) is where it goes, and any
 * other printer's job too when it is set.  Without one the user is asked for it.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include <gxrt/gxrt.h>
#include "../basic/gxbind.h"
#include "gxpgui.h"

enum
{
    PP_PAPER, PP_ORIENTATION, PP_COPIES, PP_COLOR, PP_DUPLEX, PP_WIDTH, PP_HEIGHT, PP_DPI, PP_PAGE_W, PP_PAGE_H, PP_OFF_X,
    PP_OFF_Y
};

static struct
{
    AxPrinterInfo *list;
    int32_t n, at;
    AxPrintSetup s;
    int ready;                              /* s is the printer's */
    AxControl *page;
    AxPrintJob *job;
    int tofile;                             /* the dialog's "Print to file" */
} i_P = {NULL, 0, -1, {0}, 0, NULL, NULL, 0};

/* The system's printers, asked for anew; the program's stays the one it was, by its name */
int32_t npp_refresh(void)
{
    char was[256] = "";
    int32_t i;
    int room = 32, k;
    if (i_P.at >= 0)
        strcpy(was, i_P.list[i_P.at].name);
    for (;; )
    {
        AxPrinterInfo *p = calloc((size_t)room, sizeof(*p));
        if (p == NULL)
            return i_P.n;
        k = ax_printers(p, room);
        if (k <= room)
        {
            free(i_P.list);
            i_P.list = p;
            i_P.n = k;
            break;
        }
        free(p);
        room = k + 8;
    }
    i_P.at = -1;
    for (i = 0; i < i_P.n && i_P.at < 0; ++i)
        if (*was ? strcmp(i_P.list[i].name, was) == 0 : i_P.list[i].is_default)
            i_P.at = i;
    if (i_P.at < 0)                         /* (it is gone: the default one) */
    {
        i_P.ready = 0;
        for (i = 0; i < i_P.n; ++i)
            if (i_P.list[i].is_default)
                i_P.at = i;
    }
    return i_P.n;
}

static int i_list(void)
{
    if (i_P.list == NULL)
        npp_refresh();
    return i_P.at >= 0;
}

GxStr npp_name(int32_t i)
{
    const char *s = i_list() && i >= 0 && i < i_P.n ? i_P.list[i].name : "";
    return gx_snew(s, (int32_t)strlen(s));
}

int32_t npp_index(void)
{
    return i_list() ? i_P.at : -1;
}

static void i_size(void)
{
    if (i_P.page != NULL)
        ax_page_size(i_P.page, i_P.s.page_w, i_P.s.page_h, i_P.s.dpi);
}

static int i_ready(void)
{
    if (!i_list())
        return 0;
    if (!i_P.ready)
    {
        memset(&i_P.s, 0, sizeof(i_P.s));
        i_P.ready = ax_printer_setup(i_P.list[i_P.at].name, &i_P.s);
        if (i_P.s.copies < 1)
            i_P.s.copies = 1;
        i_size();
    }
    return i_P.ready;
}

/* The printer it prints on from now on, as it is set up itself (-1: the default one); 0 there is none so numbered */
int32_t npp_select(int32_t i)
{
    int32_t k;
    if (!i_list() || i >= i_P.n)
        return 0;
    for (k = 0; i < 0 && k < i_P.n; ++k)
        if (i_P.list[k].is_default)
            i = k;
    if (i < 0)
        return 0;
    i_P.at = i;
    i_P.ready = i_P.tofile = 0;
    return 1;
}

static int *i_field(AxPrintSetup *s, int32_t what)
{
    switch (what)
    {
    case PP_PAPER: return &s->paper;
    case PP_ORIENTATION: return &s->orientation;
    case PP_COPIES: return &s->copies;
    case PP_COLOR: return &s->color;
    case PP_DUPLEX: return &s->duplex;
    case PP_WIDTH: return &s->width;
    case PP_HEIGHT: return &s->height;
    case PP_DPI: return &s->dpi;
    case PP_PAGE_W: return &s->page_w;
    case PP_PAGE_H: return &s->page_h;
    case PP_OFF_X: return &s->off_x;
    default: return &s->off_y;
    }
}

int32_t npp_get(int32_t what)
{
    return i_ready() ? *i_field(&i_P.s, what) : 0;
}

/* A setting; 0: the printer has not that */
int32_t npp_set(int32_t what, int32_t v)
{
    AxPrintSetup s;
    if (!i_ready())
        return 0;
    s = i_P.s;
    if (*i_field(&s, what) == v)
        return 1;
    if (what == PP_ORIENTATION && s.paper == 256)
        s.width = i_P.s.height, s.height = i_P.s.width;
    *i_field(&s, what) = v;
    if (what != PP_COPIES && (!ax_printer_setup(i_P.list[i_P.at].name, &s) || *i_field(&s, what) != v))
        return 0;
    i_P.s = s;
    i_size();
    return 1;
}

/* Canvas (gxcanvas.c's) draws on the printer's page */
void npp_canvas(void *canvas)
{
    if (i_P.page == NULL)
    {
        i_P.page = ax_page_new();
        i_ready();
        i_size();
    }
    gx_canvas_lend(canvas, ax_page_canvas(i_P.page));
}

/* The page as it is thrown away */
static void i_wipe(void)
{
    ax_member_call(i_P.page, "Cls", NULL, 0, NULL);
}

/* 1 begun, 0 not, -1 the user gave no file */
int32_t npp_begin(GxStr title, GxStr file)
{
    const char *f = gx_cstr(file);
    char *asked = NULL;
    if (i_P.page == NULL || !i_ready())
        return 0;
    if (*f == '\0' && (i_P.tofile || strcmp(i_P.list[i_P.at].name, AX_PDF_PRINTER) == 0))
    {
        f = asked = gxprint_ask(gx_cstr(title));
        if (f == NULL)
            return -1;
    }
    i_wipe();
    i_P.job = ax_print_begin(i_P.list[i_P.at].name, f, gx_cstr(title), &i_P.s);
    free(asked);
    return i_P.job != NULL;
}

/* The page as it is to the job, then empty; 0 failed */
int32_t npp_page(void)
{
    return i_P.job != NULL && ax_print_page(i_P.job, i_P.page, &i_P.s);
}

/* The job ends: printed (keep), or thrown away */
int32_t npp_end(int32_t keep)
{
    AxPrintJob *j = i_P.job;
    i_P.job = NULL;
    i_wipe();
    return j != NULL && ax_print_end(j, keep);
}

/* The program ends */
void npp_free(void)
{
    ax_page_free(i_P.page);
    free(i_P.list);
    memset(&i_P, 0, sizeof(i_P));
    i_P.at = -1;
}

/* TPrintDialog (d: copies, min, max, from, to, range 0 all, 1 the selection, 2 the pages, has a selection, has pages,
 * collate, to a file) and TPrinterSetupDialog (d NULL): 1 chosen, and the printer is it; 0 cancelled */
int32_t npp_dialog(int32_t *d)
{
    AxPrintDialog a;
    int32_t i;
    if (gxgui_hidden() || i_P.job != NULL || !i_ready())
        return 0;
    memset(&a, 0, sizeof(a));
    strcpy(a.name, i_P.list[i_P.at].name);
    a.setup = i_P.s;
    a.only_setup = d == NULL;
    if (d != NULL)
    {
        a.setup.copies = d[0] > 0 ? d[0] : 1;
        a.min_page = d[7] ? d[1] : 0, a.max_page = d[7] ? d[2] : 0;
        a.from_page = d[3], a.to_page = d[4], a.range = d[5];
        a.selection = d[6], a.collate = d[8], a.to_file = d[9];
    }
    if (ax_print_dialog(&a) != 1)
        return 0;
    for (i = 0; i < i_P.n && strcmp(i_P.list[i].name, a.name) != 0; ++i)
        ;
    if (i == i_P.n)                         /* (one made as the dialog was open) */
    {
        npp_refresh();
        for (i = 0; i < i_P.n && strcmp(i_P.list[i].name, a.name) != 0; ++i)
            ;
    }
    if (npp_select(i < i_P.n ? i : -1))
    {
        AxPrintSetup s = a.setup;
        if (ax_printer_setup(i_P.list[i_P.at].name, &s))
        {
            i_P.s = s;
            i_P.ready = 1;
            i_size();
        }
    }
    if (d != NULL)
    {
        d[0] = a.setup.copies;
        d[3] = a.from_page, d[4] = a.to_page, d[5] = a.range;
        d[8] = a.collate, d[9] = a.to_file;
        i_P.tofile = a.to_file;
    }
    return 1;
}
