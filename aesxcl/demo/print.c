/* AESXCL (A13 V6): printing -- two pages drawn into print.pdf (the printer "PDF file", every system's), the form as it
 * is on the screen as a third, a job thrown away, and AESXCL's own print dialog, answered by Return.  It prints what it
 * finds (the tests read it).
 *   print NAME    a page on that printer instead, across, twice; then lp.txt, what the test's own lp was told */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#ifndef _WIN32
#define _putenv putenv
#endif

static AxControl *Form;

static void check(const char *what, int ok)
{
    printf("%s: %s\n", what, ok ? "ok" : "FAIL");
}

static void print(AxControl *page, const char *text)
{
    AxValue a[2] = { { AXV_STR, 0, 0, text }, { AXV_BOOL, 1, 1, NULL } };
    ax_member_call(page, "Print", a, 2, NULL);
}

static void number(AxControl *page, const char *name, int n)
{
    AxValue v = { AXV_INT, n, n, NULL };
    ax_member_set(page, name, NULL, 0, &v);
}

static int pdf(const char *name, int *pages)
{
    FILE *f = fopen(name, "rb");
    static char b[8192];
    size_t n, had = 0, all = 0;
    int is = 0;
    *pages = 0;
    while (f && (n = fread(b + had, 1, sizeof(b) - had, f)) > 0) {
        if (!all)
            is = n > 100 && !memcmp(b, "%PDF-1.", 7);
        all += n, n += had;
        for (size_t i = 0; i + 11 <= n; i++)
            *pages += !memcmp(b + i, "/Type/Page/", 11);
        had = n < 10 ? n : 10;              /* (one between two pieces) */
        memmove(b, b + n - had, had);
    }
    if (f)
        fclose(f);
    return is;
}

static void Pages(void)
{
    AxPrintSetup s;
    AxPrinterInfo p[32];
    int n = ax_printers(p, 32), w, h, pages, image = 0;
    memset(&s, 0, sizeof(s));
    check("printers", n > 0 && n <= 32 && !strcmp(p[n - 1].name, AX_PDF_PRINTER));
    s.paper = 9;
    check("setup", ax_printer_setup(AX_PDF_PRINTER, &s) && s.paper == 9 && s.width == 2100 && s.height == 2970 && s.dpi > 0 &&
                       s.page_w > 0 && s.page_h > s.page_w);
    AxControl *page = ax_page_new();
    ax_page_size(page, s.page_w, s.page_h, s.dpi);
    AxPrintJob *j = ax_print_begin(AX_PDF_PRINTER, "print.pdf", "AESXCL prints", &s);
    check("job", j != NULL);
    number(page, "FontSize", 24);
    print(page, "AESXCL prints");
    AxValue line[4] = { { AXV_INT, s.dpi, s.dpi, NULL }, { AXV_INT, s.dpi, s.dpi, NULL },
                        { AXV_INT, s.dpi * 3, s.dpi * 3, NULL }, { AXV_INT, s.dpi * 2, s.dpi * 2, NULL } };
    ax_member_call(page, "Line", line, 4, NULL);
    check("page 1", ax_print_page(j, page, &s));
    print(page, "the second page");
    check("page 2", ax_print_page(j, page, &s));
    uint32_t *px = ax_form_image(Form, &w, &h);
    if (px) {
        ax_surface_paint(page, px, w, h, 0, 0, s.dpi * 3, s.dpi * 3 * h / w, 0xCC0020);
        image = ax_print_page(j, page, &s) && w > 100 && h > 50;
    }
#if defined(__MINT__)
    check("form's image", !px && !image);   /* (an ST's screen is planes: none) */
#else
    check("form's image", image);
#endif
    free(px);
    check("job's end", ax_print_end(j, 1));
    check("file", pdf("print.pdf", &pages) && pages == 2 + image);
    remove("print.pdf");
    j = ax_print_begin(AX_PDF_PRINTER, "gone.pdf", "x", &s);
    print(page, "x");
    ax_print_page(j, page, &s);
    ax_print_end(j, 0);
    check("thrown away", !pdf("gone.pdf", &pages));
    /* the page's canvas: everything one draws, what is not on it clipped away */
    AxCanvas *cv = ax_page_canvas(page), *pic = ax_cv_new(4, 3);
    int d = s.dpi, tw, th, big;
    const int poly[] = { d, d, d * 2, d * 2, d, d * 2, d * 2, d };
    ax_cv_font(cv, "", 12, 0, 0);
    ax_cv_text_size(cv, "Ag", &tw, &th);
    ax_cv_font(cv, "", 24, 0, 0);
    big = ax_cv_text_height(cv, "Ag");
    check("canvas", cv == ax_page_canvas(page) && ax_cv_width(cv) == s.page_w && ax_cv_height(cv) == s.page_h &&
                        ax_cv_pixel(cv, 0, 0) == AX_CLNONE && tw > 0 && th > d / 8 && big > th * 3 / 2 && big < th * 5 / 2);
    ax_cv_pen(cv, 0x000000, d / 50, AX_PSSOLID), ax_cv_brush(cv, 0x00FFFF, AX_BSSOLID);
    ax_cv_polygon(cv, poly, 4), ax_cv_rectangle(cv, d * 3, d, d * 4, d * 2), ax_cv_ellipse(cv, d * 5, d, d * 6, d * 2);
    ax_cv_round_rect(cv, d, d * 3, d * 2, d * 4, d / 4, d / 4), ax_cv_pie(cv, d * 3, d * 3, d * 4, d * 4, d * 4, d * 3, d * 3, d * 3);
    ax_cv_chord(cv, d * 5, d * 3, d * 6, d * 4, d * 6, d * 3, d * 5, d * 3), ax_cv_arc(cv, d, d * 5, d * 2, d * 6, d * 2, d * 5, d, d * 5);
    ax_cv_clip(cv, d * 3, d * 5, d * 4, d * 6);
    ax_cv_fill_rect(cv, 0, 0, d * 7, d * 9), ax_cv_text_out(cv, d * 3 - tw, d * 5, "clipped on both sides, left and right");
    ax_cv_unclip(cv);
    ax_cv_text_rect(cv, d * 5, d * 5, d * 7, d * 6, "words wrapped in a rectangle", AX_TFWORDBREAK | AX_TFCENTER);
    ax_cv_gradient(cv, d, d * 7, d * 2, d * 8, 0xFF0000, 0x0000FF, 1), ax_cv_fill_alpha(cv, d * 3, d * 7, d * 4, d * 8, 0x8000FF00);
    ax_cv_brush(pic, 0xFF0000, AX_BSSOLID), ax_cv_fill_rect(pic, 0, 0, 2, 3);
    ax_cv_stretch_draw(cv, d * 5, d * 7, d * 6, d * 8, pic);
    j = ax_print_begin(AX_PDF_PRINTER, "canvas.pdf", "x", &s);
    int ok = ax_print_page(j, page, &s);
    check("canvas's page", ax_print_end(j, 1) && ok && pdf("canvas.pdf", &pages) && pages == 1);
    if (!getenv("AXPRINT_KEEP"))
        remove("canvas.pdf");
    ax_cv_free(pic);
    ax_page_free(page);
}

/* one page on the system's printer of that name */
static void On(const char *name)
{
    AxPrinterInfo p[32];
    AxPrintSetup s;
    char b[1024];
    int n = ax_printers(p, 32);
    for (int i = 0; i < n && i < 32; i++)
        printf("printer: %s%s\n", p[i].name, p[i].is_default ? ", the default" : "");
    memset(&s, 0, sizeof(s));
    s.paper = 9, s.orientation = 2, s.copies = 2, s.duplex = 2;
    printf("setup: %d, %dx%d\n", ax_printer_setup(name, &s), s.width, s.height);
    AxControl *page = ax_page_new();
    ax_page_size(page, s.page_w, s.page_h, s.dpi);
    AxPrintJob *j = ax_print_begin(name, NULL, "Cancelled", &s);   /* two pages thrown away: nothing for the printer */
    for (int i = 0; i < 2; i++) {
        print(page, "cancelled");
        ax_print_page(j, page, &s);
    }
    ax_print_end(j, 0);
    FILE *f = fopen("lp.txt", "r");
    printf("cancelled: %d\n", j && !f);
    if (f)
        fclose(f);
    print(page, name);
    j = ax_print_begin(name, NULL, "A job", &s);
    int ok = ax_print_page(j, page, &s);
    printf("printed: %d\n", ax_print_end(j, 1) && ok);
    ax_page_free(page);
    f = fopen("lp.txt", "r");
    while (f && fgets(b, sizeof(b), f))
        fputs(b, stdout);
    if (f)
        fclose(f);
}

static void Timer(AxControl *t, void *d)
{
    AxPrintDialog a;
    ax_set_enabled(t, 0);
    if (d) {
        On(d);
        ax_close(Form);
        return;
    }
    Pages();
    memset(&a, 0, sizeof(a));
    strcpy(a.name, AX_PDF_PRINTER);
    a.min_page = 1, a.max_page = 9, a.range = 2, a.from_page = 2, a.to_page = 5;
    a.setup.copies = 3, a.setup.orientation = 2, a.setup.paper = 9;
    int r = ax_print_dialog(&a);
    printf("dialog: %d %s, pages %d %d-%d, copies %d, orientation %d, paper %d, %dx%d\n", r, a.name, a.range, a.from_page, a.to_page,
           a.setup.copies, a.setup.orientation, a.setup.paper, a.setup.width, a.setup.height);
    ax_close(Form);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    _putenv("AXPRINT_OWN=1");               /* (Windows's own dialog would wait for a person) */
    if (ax_init(argc, argv))
        return 1;
    Form = ax_create(AX_FORM, NULL, "PrintForm");
    ax_set_caption(Form, "Printing");
    ax_set_client_size(Form, 300, 160);
    AxControl *c = ax_create(AX_LABEL, Form, "Label1");
    ax_set_caption(c, "This form is the third page");
    ax_set_bounds(c, 16, 16, 250, 20);
    c = ax_create(AX_BUTTON, Form, "Button1");
    ax_set_caption(c, "A button");
    ax_set_bounds(c, 16, 50, 100, 28);
    AxControl *t = ax_create(AX_TIMER, Form, "Timer1");
    ax_set_interval(t, 600);
    ax_on_timer(t, Timer, argc > 1 ? argv[1] : NULL);
    ax_show(Form);
    ax_run();
    printf("ended\n");
    ax_done();
    return 0;
}
