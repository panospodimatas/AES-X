/* AESXCL (A13 V6): printing (ax_print.h) on the systems with GEM's side of AESXCL:
 *   Linux, the BSDs   CUPS, by its own commands: lpstat's list, a job a PDF file for lp (no library of its asked for;
 *                     where there is no lpstat there is no printer but the PDF file)
 *   a web page        one printer, the browser's print: the pages as a PDF, shown to it as the job ends
 *   GemX              the VDI's printers (vq_printers, v_opnprn): a page in bands of pixels; its queue sends it
 *   an Atari          none (GEM's printers need GDOS and drivers): the PDF file
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "ax_int.h"
#include "ax_print.h"

int axp_dialog(AxPrintDialog *d) { (void)d; return -1; }

#if defined(AESXCL_X11) || defined(__EMSCRIPTEN__)
/* ---- a job that is a PDF ---- */

struct job {
    struct ax_pdf *pdf;
    char path[256], name[256], title[256];
    AxPrintSetup s;
};

int axp_page(void *job, const AxPrintSetup *s, const struct op *ops, int n)
{
    return ax_pdf_page(((struct job *)job)->pdf, s, ops, n);
}
#endif

#if defined(AESXCL_X11)
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* a command run, in English; what it says into out (NULL: not asked for); 1 it ended well */
static int run(char *const argv[], char *out, size_t room)
{
    int p[2], st = 0;
    size_t n = 0;
    if (pipe(p))
        return 0;
    pid_t pid = fork();
    if (pid == 0) {
        int nul = open("/dev/null", O_RDWR);
        dup2(nul, 0), dup2(p[1], 1), dup2(nul, 2);
        close(p[0]), close(p[1]);
        if (nul > 2)
            close(nul);
        setenv("LC_ALL", "C", 1);
        execvp(argv[0], argv);
        _exit(127);
    }
    close(p[1]);
    if (pid < 0) {
        close(p[0]);
        return 0;
    }
    for (;; ) {
        char b[512];
        ssize_t k = read(p[0], b, sizeof(b));
        if (k <= 0)
            break;
        for (ssize_t i = 0; out && i < k && n + 1 < room; i++)
            out[n++] = b[i];
    }
    if (out && room)
        out[n] = 0;
    close(p[0]);
    while (waitpid(pid, &st, 0) < 0)
        ;
    return WIFEXITED(st) && WEXITSTATUS(st) == 0;
}

/* CUPS's printers; asked for again after ten seconds */
int axp_printers(AxPrinterInfo *out, int room)
{
    static char names[8192], def[256];
    static time_t asked;
    time_t now = time(NULL);
    int n = 0;
    if (!asked || now - asked > 10 || now < asked) {
        char *list[] = { "lpstat", "-e", NULL }, *all[] = { "lpstat", "-a", NULL }, *dest[] = { "lpstat", "-d", NULL }, d[512];
        asked = now;
        def[0] = 0;
        if (!run(list, names, sizeof(names)) && !run(all, names, sizeof(names)))
            names[0] = 0;
        if (names[0] && run(dest, d, sizeof(d))) {      /* system default destination: NAME */
            char *c = strstr(d, ": ");
            if (c)
                snprintf(def, sizeof(def), "%.*s", (int)strcspn(c + 2, "\r\n"), c + 2);
        }
    }
    for (const char *s = names; *s; ) {
        size_t line = strcspn(s, "\n"), k = strcspn(s, " \t\n");
        if (k && k < 256) {
            if (n < room) {
                memset(&out[n], 0, sizeof(out[n]));
                memcpy(out[n].name, s, k);
                snprintf(out[n].driver, sizeof(out[n].driver), "CUPS");
                snprintf(out[n].port, sizeof(out[n].port), "lp");
                out[n].is_default = !strcmp(out[n].name, def);
            }
            n++;
        }
        s += line + (s[line] == '\n');
    }
    return n;
}

int axp_setup(const char *name, AxPrintSetup *s)
{
    (void)name;
    s->dpi = 600;
    if (!s->paper)
        s->paper = ax_paper_local();
    ax_paper_setup(s, 64);                  /* (a quarter of an inch: what most printers leave) */
    return 1;
}

void *axp_begin(const char *name, const char *title, const AxPrintSetup *s)
{
    struct job *j = calloc(1, sizeof(*j));
    const char *tmp = getenv("TMPDIR");
    int f;
    if (!j)
        return NULL;
    j->s = *s;
    snprintf(j->name, sizeof(j->name), "%s", name);
    snprintf(j->title, sizeof(j->title), "%s", title);
    snprintf(j->path, sizeof(j->path), "%s/axprint-XXXXXX", tmp && *tmp && strlen(tmp) < 200 ? tmp : "/tmp");
    f = mkstemp(j->path);
    if (f >= 0) {
        close(f);
        j->pdf = ax_pdf_new(j->path, title);
        if (!j->pdf)
            remove(j->path);
    }
    if (!j->pdf) {
        free(j);
        return NULL;
    }
    return j;
}

int axp_end(void *job, int keep)
{
    struct job *j = job;
    int ok = ax_pdf_end(j->pdf, keep);
    if (keep && ok) {
        char copies[16], media[48], *a[24];
        int n = 0;
        const char *known = ax_paper_name(j->s.paper);
        snprintf(copies, sizeof(copies), "%d", j->s.copies);
        if (known)
            snprintf(media, sizeof(media), "media=%s", known);
        else {
            int w = j->s.orientation == 2 ? j->s.height : j->s.width, h = j->s.orientation == 2 ? j->s.width : j->s.height;
            snprintf(media, sizeof(media), "media=Custom.%dx%dmm", (w + 5) / 10, (h + 5) / 10);
        }
        a[n++] = "lp", a[n++] = "-d", a[n++] = j->name, a[n++] = "-n", a[n++] = copies, a[n++] = "-t", a[n++] = j->title;
        a[n++] = "-o", a[n++] = media;
        a[n++] = "-o", a[n++] = j->s.duplex == 2 ? "sides=two-sided-long-edge" : j->s.duplex == 3 ? "sides=two-sided-short-edge" : "sides=one-sided";
        if (j->s.color == 1)
            a[n++] = "-o", a[n++] = "print-color-mode=monochrome";
        a[n++] = "--", a[n++] = j->path, a[n] = NULL;
        ok = run(a, NULL, 0);               /* (lp takes a copy of the file) */
    }
    remove(j->path);
    free(j);
    return ok;
}

#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>

EM_JS_DEPS(axw_print_deps, "$FS,$UTF8ToString");
/* the PDF printed by the browser, in a frame that is not seen; Module.axwPrint (a page's own, a test's) instead */
EM_JS(void, axw_print, (const char *path, const char *title), {
    var data = FS.readFile(UTF8ToString(path)), name = UTF8ToString(title);
    if (Module.axwPrint) {
        Module.axwPrint(data, name);
        return;
    }
    if (typeof document === 'undefined')
        return;
    var url = URL.createObjectURL(new Blob([data], { type: 'application/pdf' }));
    var f = document.createElement('iframe');
    f.style.position = 'fixed';
    f.style.width = f.style.height = '1px';
    f.style.right = f.style.bottom = '0';
    f.style.border = '0';
    f.style.opacity = '0';
    f.onload = function() {
        try {
            f.contentWindow.focus();
            f.contentWindow.print();
        } catch (e) {
            window.open(url);
        }
    };
    f.src = url;
    document.body.appendChild(f);
    setTimeout(function() { f.remove(); URL.revokeObjectURL(url); }, 600000);
});

int axp_printers(AxPrinterInfo *out, int room)
{
    if (room > 0) {
        memset(out, 0, sizeof(*out));
        snprintf(out->name, sizeof(out->name), "Browser");
        snprintf(out->driver, sizeof(out->driver), "PDF");
        snprintf(out->port, sizeof(out->port), "print");
        out->is_default = 1;
    }
    return 1;
}

int axp_setup(const char *name, AxPrintSetup *s)
{
    (void)name;
    s->dpi = 600;
    if (!s->paper)
        s->paper = ax_paper_local();
    ax_paper_setup(s, 64);
    return 1;
}

void *axp_begin(const char *name, const char *title, const AxPrintSetup *s)
{
    struct job *j = calloc(1, sizeof(*j));
    static int nth;
    (void)name;
    if (!j)
        return NULL;
    j->s = *s;
    snprintf(j->title, sizeof(j->title), "%s", title);
    snprintf(j->path, sizeof(j->path), "/tmp/axprint%d.pdf", ++nth);
    j->pdf = ax_pdf_new(j->path, title);
    if (!j->pdf) {
        free(j);
        return NULL;
    }
    return j;
}

int axp_end(void *job, int keep)
{
    struct job *j = job;
    int ok = ax_pdf_end(j->pdf, keep);
    if (keep && ok)
        axw_print(j->path, j->title);
    remove(j->path);
    free(j);
    return ok;
}

#elif defined(__GEMX__)
#include <vdi.h>

#define BAND 64

struct page {
    struct page *next;
    AxPrintSetup s;
    int n;
    struct op ops[];
};

struct job {
    short h;
    int w, h_px;
    struct page *first, **last;             /* kept until the job ends: the VDI forgets no page it has ended */
};

int axp_printers(AxPrinterInfo *out, int room)
{
    VDI_PRINTER p[VDI_PRINTERS];
    short def = -1, n = vq_printers(p, VDI_PRINTERS, &def);
    for (int i = 0; i < n && i < room; i++) {
        memset(&out[i], 0, sizeof(out[i]));
        snprintf(out[i].name, sizeof(out[i].name), "%s", p[i].name);
        snprintf(out[i].driver, sizeof(out[i].driver), "GemX");
        snprintf(out[i].port, sizeof(out[i].port), "%s", p[i].uri);
        out[i].is_default = i == def;
    }
    return n > 0 ? n : 0;
}

int axp_setup(const char *name, AxPrintSetup *s)
{
    (void)name;
    s->dpi = 300;
    if (!s->paper || !ax_paper_name(s->paper))
        s->paper = ax_paper_local();
    ax_paper_setup(s, 64);
    return 1;
}

void *axp_begin(const char *name, const char *title, const AxPrintSetup *s)
{
    VDI_PRINTER p[VDI_PRINTERS];
    PRN_SETTINGS t;
    short wo[57], n = vq_printers(p, VDI_PRINTERS, NULL);
    struct job *j = calloc(1, sizeof(*j));
    if (!j)
        return NULL;
    v_read_default_settings(0, &t);
    t.printer_id = 0;
    for (int i = 0; i < n; i++)
        if (!strcmp(p[i].name, name))
            t.printer_id = i + 1;
    snprintf(t.device, sizeof(t.device), "%s", name);
    t.size_id = s->paper == 1 ? PAGE_LETTER : s->paper == 5 ? PAGE_LEGAL : s->paper == 8 ? PAGE_A3 : s->paper == 11 ? PAGE_A5 : PAGE_A4;
    t.orientation = s->orientation == 2 ? PG_LANDSCAPE : PG_PORTRAIT;
    t.mode_hdpi = t.mode_vdpi = (short)s->dpi;
    t.no_copies = (short)s->copies;
    t.prn_sides = s->duplex == 2 ? 1 : s->duplex == 3 ? 2 : 0;
    t.color_mode = s->color == 1 ? CC_MONO : CC_16M_COLOR;
    snprintf(t.mac_settings.inside, sizeof(t.mac_settings.inside), "%s", title);
    j->h = t.printer_id ? v_opnprn(0, &t, wo) : 0;
    if (j->h <= 0) {
        free(j);
        return NULL;
    }
    j->w = wo[0] + 1, j->h_px = wo[1] + 1, j->last = &j->first;
    return j;
}

static void page_free(struct page *p)
{
    for (int i = 0; i < p->n; i++)
        free(p->ops[i].text), free(p->ops[i].px), free(p->ops[i].xy);
    free(p);
}

int axp_page(void *job, const AxPrintSetup *s, const struct op *ops, int n)
{
    struct job *j = job;
    struct page *p = calloc(1, sizeof(*p) + (size_t)n * sizeof(*ops));
    int ok = p != NULL;
    if (!p)
        return 0;
    p->s = *s;
    for (; p->n < n && ok; p->n++) {        /* (the steps' own texts and pictures: the page is emptied after this) */
        struct op *o = &p->ops[p->n];
        const struct op *from = &ops[p->n];
        *o = *from, o->text = NULL, o->px = NULL, o->xy = NULL;
        if (from->text)
            ok = (o->text = strdup(from->text)) != NULL;
        if (from->xy && ok) {
            size_t size = 2 * (size_t)from->nxy * sizeof(*from->xy);
            ok = (o->xy = malloc(size)) != NULL;
            if (ok)
                memcpy(o->xy, from->xy, size);
        }
        if (from->px && ok) {
            size_t size = (size_t)from->r * (size_t)from->fill * sizeof(*from->px);
            ok = (o->px = malloc(size ? size : 1)) != NULL;
            if (ok)
                memcpy(o->px, from->px, size);
        }
    }
    if (!ok) {
        page_free(p);
        return 0;
    }
    *j->last = p, j->last = &p->next;
    return 1;
}

static void page_draw(const struct job *j, const struct page *pg)
{
    const AxPrintSetup *s = &pg->s;
    int w = s->page_w + s->off_x > j->w ? j->w - s->off_x : s->page_w;
    AxCanvas *cv = ax_cv_new(1, 1);
    for (int y = 0; y < s->page_h && y + s->off_y < j->h_px; y += BAND) {
        int bw, bh, used = y == 0;          /* (the first band always: a page with nothing on it is a page too) */
        ax_cv_paint_part(cv, 0, y, w, BAND, 0xFFFFFF);
        for (int i = 0; i < pg->n; i++)
            ax_op_canvas(cv, &pg->ops[i]);
        uint32_t *px = ax_cv_paint_end(cv, &bw, &bh);
        for (int i = 0; px && i < bw * bh && !used; i++)
            used = (px[i] & 0xFFFFFF) != 0xFFFFFF;
        if (px && used) {                       /* (a 32-plane form's row: whole 16-pixel words) */
            int words = (bw + 15) / 16;
            uint32_t *f = calloc((size_t)words * 16 * (size_t)bh, sizeof(*f));
            if (f) {
                MFDB m, scr;
                memset(&m, 0, sizeof(m)), memset(&scr, 0, sizeof(scr));
                m.fd_addr = f, m.fd_w = (short)bw, m.fd_h = (short)bh, m.fd_wdwidth = (short)words, m.fd_nplanes = 32;
                for (int r = 0; r < bh; r++)
                    for (int i = 0; i < bw; i++)
                        f[(size_t)r * (size_t)words * 16 + (size_t)i] = px[(size_t)r * (size_t)bw + (size_t)i] & 0xFFFFFF;
                short x0 = (short)s->off_x, y0 = (short)(y + s->off_y);
                short p[8] = { 0, 0, (short)(bw - 1), (short)(bh - 1), x0, y0, (short)(x0 + bw - 1), (short)(y0 + bh - 1) };
                vro_cpyfm(j->h, S_ONLY, p, &m, &scr);
                free(f);
            }
        }
        free(px);
    }
    ax_cv_free(cv);
}

int axp_end(void *job, int keep)
{
    struct job *j = job;
    for (struct page *p = j->first, *next; p; p = next) {
        next = p->next;
        if (keep)
            page_draw(j, p);
        if (keep && next)
            v_clrwk(j->h);
        page_free(p);
    }
    v_clswk(j->h);                          /* (a job without a page leaves nothing in the queue) */
    free(j);
    return 1;
}

#else
int axp_printers(AxPrinterInfo *out, int room) { (void)out, (void)room; return 0; }
int axp_setup(const char *name, AxPrintSetup *s) { (void)name, (void)s; return 0; }
void *axp_begin(const char *name, const char *title, const AxPrintSetup *s) { (void)name, (void)title, (void)s; return NULL; }
int axp_page(void *job, const AxPrintSetup *s, const struct op *ops, int n) { (void)job, (void)s, (void)ops, (void)n; return 0; }
int axp_end(void *job, int keep) { (void)job, (void)keep; return 0; }
#endif
