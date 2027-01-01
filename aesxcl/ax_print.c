/* AESXCL (A13 V6): printing (aesxcl.h says what a page, a printer and a job are) -- the list of printers, a printer's
 * page, jobs, and the PDF writer the "PDF file" printer and the systems that take PDF (CUPS, a web page) print by.
 *
 * A PDF's lines and shapes are its own; a text is its letters' coverage at the page's resolution (ax_text.h, the
 * fonts of every system), so it prints as it is measured, in any script, and is not text to search in.  Everything
 * is written as it comes: one picture in the memory at a time.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "ax_print.h"
#include "ax_text.h"

#if defined(__MINT__)
#define PDF_DPI 300                         /* (an Atari's letters are its screen's, larger: 600 is memory for nothing) */
#else
#define PDF_DPI 600
#endif

/* ---- papers -------------------------------------------------------------------------------------------------- */

int ax_paper_size(int paper, int *w, int *h)
{
    static const short p[][3] = {           /* DMPAPER_ number, tenths of a millimetre */
        { 1, 2159, 2794 }, { 2, 2159, 2794 }, { 3, 2794, 4318 }, { 4, 4318, 2794 }, { 5, 2159, 3556 }, { 6, 1397, 2159 },
        { 7, 1842, 2667 }, { 8, 2970, 4200 }, { 9, 2100, 2970 }, { 10, 2100, 2970 }, { 11, 1480, 2100 }, { 12, 2500, 3540 },
        { 13, 1820, 2570 }, { 14, 2159, 3302 }, { 15, 2150, 2750 }, { 16, 2540, 3556 }, { 17, 2794, 4318 }, { 18, 2159, 2794 },
        { 19, 984, 2254 }, { 20, 1048, 2413 }, { 21, 1143, 2635 }, { 22, 1207, 2794 }, { 23, 1270, 2921 }, { 27, 1100, 2200 },
        { 28, 1620, 2290 }, { 29, 3240, 4580 }, { 30, 2290, 3240 }, { 31, 1140, 1620 }, { 32, 1140, 2290 }, { 33, 2500, 3530 },
        { 34, 1760, 2500 }, { 35, 1760, 1250 }, { 36, 1100, 2300 }, { 37, 984, 1905 }, { 38, 921, 1651 }, { 39, 3778, 2794 },
        { 40, 2159, 3048 }, { 41, 2159, 3302 } };
    for (size_t i = 0; i < sizeof(p) / sizeof(p[0]); i++)
        if (p[i][0] == paper) {
            *w = p[i][1], *h = p[i][2];
            return 1;
        }
    return 0;
}

int ax_paper_local(void)
{
#if defined(_WIN32)
    const char *l = ax_system_language();
#else
    const char *l = getenv("LC_ALL");
    if (!l || !*l)
        l = getenv("LC_PAPER");
    if (!l || !*l)
        l = getenv("LANG");
    if (!l || !*l)
        l = ax_system_language();
#endif
    return l && (strstr(l, "_US") || strstr(l, "_CA") || strstr(l, "-US") || strstr(l, "-CA")) ? 1 : 9;
}

const char *ax_paper_name(int paper)
{
    return paper == 1 ? "Letter" : paper == 5 ? "Legal" : paper == 8 ? "A3" : paper == 9 ? "A4" : paper == 11 ? "A5" : NULL;
}

static int px_of(int tenths, int dpi)
{
    return (int)((double)tenths * dpi / 254.0 + .5);
}

void ax_paper_setup(AxPrintSetup *s, int margin)
{
    int w, h;
    if (s->orientation != 2)
        s->orientation = 1;
    if (s->paper != 256 || s->width <= 0 || s->height <= 0) {
        if (!ax_paper_size(s->paper, &w, &h)) {
            s->paper = 9;
            ax_paper_size(9, &w, &h);
        }
        s->width = s->orientation == 2 ? h : w, s->height = s->orientation == 2 ? w : h;
    }
    if (s->copies < 1)
        s->copies = 1;
    if (s->color != 1)
        s->color = 2;
    if (s->duplex < 1 || s->duplex > 3)
        s->duplex = 1;
    if (s->dpi <= 0)
        s->dpi = PDF_DPI;
    if (!s->quality)
        s->quality = s->dpi;
    if (!s->bin)
        s->bin = 7;                         /* (DMBIN_AUTO) */
    s->off_x = s->off_y = px_of(margin, s->dpi);
    s->page_w = px_of(s->width, s->dpi) - 2 * s->off_x, s->page_h = px_of(s->height, s->dpi) - 2 * s->off_y;
}

/* ---- bytes made smaller: deflate (RFC 1951), its fixed codes ------------------------------------------------- */

struct bits {
    unsigned char *b;
    size_t n, cap;
    uint32_t acc;
    int have;
    int failed;
};

static void byte(struct bits *o, unsigned char c)
{
    if (o->n == o->cap) {
        size_t cap = o->cap ? o->cap * 2 : 4096;
        unsigned char *b = o->failed ? NULL : realloc(o->b, cap);
        if (!b) {
            o->failed = 1;
            return;
        }
        o->b = b, o->cap = cap;
    }
    o->b[o->n++] = c;
}

static void put_bits(struct bits *o, uint32_t v, int n)     /* the lowest first */
{
    o->acc |= v << o->have;
    o->have += n;
    while (o->have >= 8) {
        byte(o, (unsigned char)o->acc);
        o->acc >>= 8;
        o->have -= 8;
    }
}

static void put_code(struct bits *o, uint32_t v, int n)     /* a code: its highest first */
{
    uint32_t r = 0;
    for (int i = 0; i < n; i++)
        r |= (v >> i & 1) << (n - 1 - i);
    put_bits(o, r, n);
}

static void symbol(struct bits *o, int s)
{
    if (s < 144)
        put_code(o, (uint32_t)(0x30 + s), 8);
    else if (s < 256)
        put_code(o, (uint32_t)(0x190 + s - 144), 9);
    else if (s < 280)
        put_code(o, (uint32_t)(s - 256), 7);
    else
        put_code(o, (uint32_t)(0xC0 + s - 280), 8);
}

static void match(struct bits *o, int len, int dist)
{
    static const short lbase[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const char lbits[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const short dbase[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073,
                                   4097, 6145, 8193, 12289, 16385, 24577 };
    int i = 28, d = 29;
    while (lbase[i] > len)
        i--;
    symbol(o, 257 + i);
    put_bits(o, (uint32_t)(len - lbase[i]), lbits[i]);
    while (dbase[d] > dist)
        d--;
    put_code(o, (uint32_t)d, 5);
    put_bits(o, (uint32_t)(dist - dbase[d]), d < 4 ? 0 : d / 2 - 1);
}

#define HASH 4096
#define WINDOW 32768

/* zlib's form of it (RFC 1950); malloc'd, NULL no memory */
static unsigned char *smaller(const unsigned char *s, size_t n, size_t *out)
{
    struct bits o = { 0 };
    int32_t *last = malloc(HASH * sizeof(*last));
    uint32_t a = 1, b = 0;
    size_t i = 0;
    if (!last)
        return NULL;
    for (int k = 0; k < HASH; k++)
        last[k] = -1;
    byte(&o, 0x78), byte(&o, 0x01);
    put_bits(&o, 1, 1), put_bits(&o, 1, 2);
    while (i < n) {
        size_t len = 0, dist = 0;
        if (i + 3 <= n) {
            uint32_t h = ((uint32_t)s[i] * 40503u ^ (uint32_t)s[i + 1] * 2654435u ^ (uint32_t)s[i + 2] * 7919u) % HASH;
            int32_t p = last[h];
            last[h] = (int32_t)i;
            if (p >= 0 && i - (size_t)p <= WINDOW) {
                while (len < 258 && i + len < n && s[(size_t)p + len] == s[i + len])
                    len++;
                dist = i - (size_t)p;
            }
        }
        if (len >= 3) {
            match(&o, (int)len, (int)dist);
            i += len;
        } else
            symbol(&o, s[i++]);
    }
    symbol(&o, 256);
    if (o.have)
        put_bits(&o, 0, 8 - o.have);
    for (i = 0; i < n; ) {
        size_t k = n - i < 5552 ? n - i : 5552;
        for (; k; k--)
            a += s[i++], b += a;
        a %= 65521, b %= 65521;
    }
    byte(&o, (unsigned char)(b >> 8)), byte(&o, (unsigned char)b), byte(&o, (unsigned char)(a >> 8)), byte(&o, (unsigned char)a);
    free(last);
    if (o.failed) {
        free(o.b);
        return NULL;
    }
    *out = o.n;
    return o.b;
}

/* ---- PDF ------------------------------------------------------------------------------------------------------ */

struct ax_pdf {
    FILE *f;
    char *path;
    long *at;                               /* the objects' places, from 1 */
    int nat, capat;
    int *pages, npages, cappages;
    struct bits c;                          /* the page's drawing */
    int *used, nused, capused;              /* its pictures */
    uint32_t fill, stroke;                  /* the colours now, 0xFFFFFFFF none yet */
    int width, dash, blend;                 /* the line's, -1 none yet; the blending: 0 none, 1 Multiply, 2 Screen */
    int mono;
    int failed;
};

enum { O_CATALOG = 1, O_PAGES, O_INFO, O_BLEND };

static int grown(int **a, int *n, int *cap, int v)
{
    if (*n == *cap) {
        int c = *cap ? *cap * 2 : 16;
        int *b = realloc(*a, (size_t)c * sizeof(**a));
        if (!b)
            return 0;
        *a = b, *cap = c;
    }
    (*a)[(*n)++] = v;
    return 1;
}

static int obj_new(struct ax_pdf *p)
{
    if (p->nat == p->capat) {
        int c = p->capat ? p->capat * 2 : 32;
        long *b = realloc(p->at, (size_t)c * sizeof(*b));
        if (!b) {
            p->failed = 1;
            return p->nat;
        }
        p->at = b, p->capat = c;
    }
    p->at[p->nat] = 0;
    return ++p->nat;
}

static void obj_begin(struct ax_pdf *p, int o)
{
    p->at[o - 1] = ftell(p->f);
    fprintf(p->f, "%d 0 obj\n", o);
}

static void stream(struct ax_pdf *p, int o, const char *dict, const unsigned char *data, size_t n)
{
    size_t k = 0;
    unsigned char *z = smaller(data, n, &k);
    obj_begin(p, o);
    fprintf(p->f, "<<%s/Length %lu%s>>stream\n", dict, (unsigned long)(z ? k : n), z ? "/Filter/FlateDecode" : "");
    if (fwrite(z ? z : data, 1, z ? k : n, p->f) != (z ? k : n))
        p->failed = 1;
    fprintf(p->f, "\nendstream\nendobj\n");
    free(z);
}

static void words(struct ax_pdf *p, const char *s)
{
    while (*s)
        byte(&p->c, (unsigned char)*s++);
}

/* a number, its thousandths kept (never by the locale) */
static void number(struct ax_pdf *p, double v)
{
    char s[40];
    long long k = llround(v * 1000);
    unsigned long long u = k < 0 ? (unsigned long long)-k : (unsigned long long)k;
    snprintf(s, sizeof(s), "%s%llu.%03u ", k < 0 ? "-" : "", u / 1000, (unsigned)(u % 1000));
    words(p, s);
}

struct ax_pdf *ax_pdf_new(const char *path, const char *title)
{
    struct ax_pdf *p = calloc(1, sizeof(*p));
    if (!p)
        return NULL;
    p->path = malloc(strlen(path) + 1);
    p->f = p->path ? fopen(path, "wb") : NULL;
    if (!p->f) {
        free(p->path);
        free(p);
        return NULL;
    }
    strcpy(p->path, path);
    fprintf(p->f, "%%PDF-1.4\n%%\xE2\xE3\xCF\xD3\n");
    obj_new(p), obj_new(p), obj_new(p), obj_new(p);
    obj_begin(p, O_INFO);
    fprintf(p->f, "<</Producer(AESXCL)/Title<FEFF");
    for (const unsigned char *s = (const unsigned char *)(title ? title : ""); *s; ) {    /* UTF-8 as UTF-16 */
        int k = *s < 0x80 ? 0 : *s >= 0xF0 ? 3 : *s >= 0xE0 ? 2 : 1;
        uint32_t c = !k ? *s : *s & (0x3Fu >> k);
        s++;
        while (k-- > 0 && (*s & 0xC0) == 0x80)
            c = c << 6 | (*s++ & 0x3F);
        if (c > 0xFFFF)
            fprintf(p->f, "%04X%04X", (unsigned)(0xD800 + ((c - 0x10000) >> 10 & 0x3FF)), (unsigned)(0xDC00 + (c & 0x3FF)));
        else
            fprintf(p->f, "%04X", (unsigned)c);
    }
    fprintf(p->f, ">>>\nendobj\n");
    obj_begin(p, O_BLEND);
    fprintf(p->f, "<</B0<</BM/Normal>>/B1<</BM/Multiply>>/B2<</BM/Screen>>>>\nendobj\n");
    return p;
}

static uint32_t grey(const struct ax_pdf *p, uint32_t c)
{
    if (!p->mono)
        return c;
    uint32_t l = ((c >> 16 & 255) * 30 + (c >> 8 & 255) * 59 + (c & 255) * 11) / 100;
    return l << 16 | l << 8 | l;
}

/* VB6's DrawMode on paper: black, white, nothing, else the colour */
static int mode_color(const struct op *o, uint32_t *c)
{
    if (o->mode == 11)
        return 0;
    if (o->mode == 1)
        *c = 0;
    else if (o->mode == 16)
        *c = 0xFFFFFF;
    return 1;
}

static void color(struct ax_pdf *p, uint32_t c, int stroke)
{
    uint32_t *now = stroke ? &p->stroke : &p->fill;
    c = grey(p, ax_rgb(c));
    if (*now == c)
        return;
    *now = c;
    number(p, (c >> 16 & 255) / 255.0), number(p, (c >> 8 & 255) / 255.0), number(p, (c & 255) / 255.0);
    words(p, stroke ? "RG\n" : "rg\n");
}

static void blend(struct ax_pdf *p, int b)
{
    static const char *const gs[] = { "/B0 gs\n", "/B1 gs\n", "/B2 gs\n" };
    if (p->blend != b)
        words(p, gs[b]);
    p->blend = b;
}

/* pixels as a picture of the file (its transparency one of its own), its object */
static int picture(struct ax_pdf *p, const uint32_t *px, int w, int h)
{
    size_t n = (size_t)w * (size_t)h;
    int mask = 0, comps = p->mono ? 1 : 3, o;
    char dict[200];
    unsigned char *b = malloc(n * 3);
    if (!b) {
        p->failed = 1;
        return 0;
    }
    for (size_t i = 0; i < n && !mask; i++)
        mask = px[i] >> 24 != 255;
    if (mask) {
        for (size_t i = 0; i < n; i++)
            b[i] = (unsigned char)(px[i] >> 24);
        mask = obj_new(p);
        snprintf(dict, sizeof(dict), "/Type/XObject/Subtype/Image/Width %d/Height %d/ColorSpace/DeviceGray/BitsPerComponent 8", w, h);
        stream(p, mask, dict, b, n);
    }
    for (size_t i = 0; i < n; i++) {
        uint32_t c = grey(p, px[i] & 0xFFFFFF);
        if (comps == 1)
            b[i] = (unsigned char)c;
        else
            b[i * 3] = (unsigned char)(c >> 16), b[i * 3 + 1] = (unsigned char)(c >> 8), b[i * 3 + 2] = (unsigned char)c;
    }
    o = obj_new(p);
    snprintf(dict, sizeof(dict), "/Type/XObject/Subtype/Image/Width %d/Height %d/ColorSpace/%s/BitsPerComponent 8", w, h,
             comps == 1 ? "DeviceGray" : "DeviceRGB");
    if (mask)
        snprintf(dict + strlen(dict), sizeof(dict) - strlen(dict), "/SMask %d 0 R", mask);
    stream(p, o, dict, b, n * (size_t)comps);
    free(b);
    return o;
}

/* a text's letters: one pixel of its colour, their coverage its transparency */
static int letters(struct ax_pdf *p, const unsigned char *cov, int w, int h, uint32_t c)
{
    unsigned char px[3];
    char dict[200];
    int mask = obj_new(p), o = obj_new(p);
    snprintf(dict, sizeof(dict), "/Type/XObject/Subtype/Image/Width %d/Height %d/ColorSpace/DeviceGray/BitsPerComponent 8", w, h);
    stream(p, mask, dict, cov, (size_t)w * (size_t)h);
    c = grey(p, ax_rgb(c));
    px[0] = (unsigned char)(c >> 16), px[1] = (unsigned char)(c >> 8), px[2] = (unsigned char)c;
    snprintf(dict, sizeof(dict), "/Type/XObject/Subtype/Image/Width 1/Height 1/ColorSpace/DeviceRGB/BitsPerComponent 8/SMask %d 0 R", mask);
    stream(p, o, dict, px, 3);
    return o;
}

struct place {                              /* the printer's pixels in PDF's points, up from the paper's bottom */
    double s, x, y;
};

static void point(struct ax_pdf *p, const struct place *t, double x, double y)
{
    number(p, t->x + x * t->s), number(p, t->y - y * t->s);
}

static void show(struct ax_pdf *p, const struct place *t, int o, double x, double y, double w, double h)
{
    char s[40];
    if (!o || !grown(&p->used, &p->nused, &p->capused, o))
        return;
    words(p, "q ");
    number(p, w * t->s), words(p, "0 0 "), number(p, h * t->s);
    point(p, t, x, y + h);
    snprintf(s, sizeof(s), "cm /I%d Do Q\n", o);
    words(p, s);
}

/* the pen: 1 it draws; a dashed line's patterns are VB6's, at a screen's size */
static int pen(struct ax_pdf *p, const struct place *t, const struct op *o)
{
    static const char dash[5][7] = { { 0 }, { 2, 18, 6 }, { 2, 3, 3 }, { 4, 9, 6, 3, 6 }, { 6, 9, 3, 3, 3, 3, 3 } };
    uint32_t c = o->color;
    int d = o->style >= 1 && o->style <= 4 && o->width <= 1 ? o->style : 0, w = o->width < 1 ? 1 : o->width;
    if (o->style == 5 || !mode_color(o, &c))
        return 0;
    color(p, c, 1);
    if (p->width != w)
        number(p, w * t->s), words(p, "w\n");
    p->width = w;
    if (p->dash != d) {
        words(p, "[");
        for (int i = 1; i <= dash[d][0]; i++)
            number(p, dash[d][i] * .75);
        words(p, "] 0 d\n");
    }
    p->dash = d;
    return 1;
}

static void ellipse(struct ax_pdf *p, const struct place *t, double x, double y, double rx, double ry)
{
    const double k = 0.5522847498;
    point(p, t, x + rx, y), words(p, "m ");
    for (int q = 0; q < 4; q++) {
        static const signed char c[5] = { 1, 0, -1, 0, 1 }, s[5] = { 0, 1, 0, -1, 0 };
        double x0 = c[q], y0 = s[q], x1 = c[q + 1], y1 = s[q + 1];
        point(p, t, x + rx * (x0 + k * x1), y + ry * (y0 + k * y1));
        point(p, t, x + rx * (x1 + k * x0), y + ry * (y1 + k * y0));
        point(p, t, x + rx * x1, y + ry * y1);
        words(p, "c ");
    }
    words(p, "h ");
}

static void paint(struct ax_pdf *p, int fill, int frame)
{
    words(p, fill && frame ? "B\n" : fill ? "f\n" : frame ? "S\n" : "n\n");
}

static void one(struct ax_pdf *p, const struct place *t, const struct op *o)
{
    uint32_t inside = o->fill_color, c = o->color;
    int fill = o->fill && mode_color(o, &inside), frame;
    if (o->type != OP_IMAGE)
        blend(p, 0);
    switch (o->type) {
    case OP_POLY: {
        frame = pen(p, t, o);
        if (fill)
            color(p, inside, 0);
        for (int i = 0; i < o->nxy; i++) {
            double half = frame ? .5 : 0;
            point(p, t, o->xy[2 * i] + half, o->xy[2 * i + 1] + half), words(p, i ? "l " : "m ");
        }
        words(p, o->closed ? "h " : "");
        words(p, fill && frame ? "B*\n" : fill ? "f*\n" : frame ? "S\n" : "n\n");      /* (GDI's alternate) */
        break;
    }
    case OP_PSET: {
        int s = o->width < 1 ? 1 : o->width;
        if (!mode_color(o, &c))
            break;
        color(p, c, 0);
        if (s <= 2) {
            point(p, t, o->x1 - s / 2, o->y1 - s / 2 + s);
            number(p, s * t->s), number(p, s * t->s), words(p, "re ");
        } else
            ellipse(p, t, o->x1 + .5, o->y1 + .5, s / 2.0, s / 2.0);
        words(p, "f\n");
        break;
    }
    case OP_LINE:
        if (!pen(p, t, o))
            break;
        point(p, t, o->x1 + .5, o->y1 + .5), words(p, "m ");
        point(p, t, o->x2 + .5, o->y2 + .5), words(p, "l S\n");
        break;
    case OP_BOX: {
        int x1 = o->x1 < o->x2 ? o->x1 : o->x2, x2 = o->x1 < o->x2 ? o->x2 : o->x1;
        int y1 = o->y1 < o->y2 ? o->y1 : o->y2, y2 = o->y1 < o->y2 ? o->y2 : o->y1;
        frame = pen(p, t, o);
        if (fill)
            color(p, inside, 0);
        point(p, t, x1 + .5, y2 + .5), number(p, (x2 - x1) * t->s), number(p, (y2 - y1) * t->s), words(p, "re ");
        paint(p, fill, frame);
        break;
    }
    case OP_CIRCLE:
    case OP_ELLIPSE:
        frame = pen(p, t, o);
        if (fill)
            color(p, inside, 0);
        ellipse(p, t, o->x1 + .5, o->y1 + .5, o->type == OP_CIRCLE ? o->r : o->x2, o->type == OP_CIRCLE ? o->r : o->y2);
        paint(p, fill, frame);
        break;
    case OP_ARC: {
        double sweep = o->b - o->a;
        if (sweep <= 0)
            sweep += 2 * 3.14159265358979;
        frame = pen(p, t, o);
        if (fill && o->pie)
            color(p, inside, 0);
        if (o->pie)
            point(p, t, o->x1 + .5, o->y1 + .5), words(p, "m ");
        for (int k = 0; k <= 96; k++) {
            double a = o->a + sweep * k / 96;
            point(p, t, o->x1 + .5 + o->x2 * cos(a), o->y1 + .5 - o->y2 * sin(a)), words(p, k || o->pie ? "l " : "m ");
        }
        if (o->pie)
            words(p, "h ");
        paint(p, fill && o->pie, frame);
        break;
    }
    case OP_TEXT: {
        int w = 0, h = 0;
        unsigned char *cov = ax_text_coverage(o->font, o->points * (o->scale > 0 ? o->scale : 1), o->fstyle, o->text, &w, &h);
        size_t n = cov ? (size_t)w * (size_t)h : 0, i = 0;
        while (i < n && !cov[i])
            i++;
        if (i < n)                          /* (not spaces alone) */
            show(p, t, letters(p, cov, w, h, o->color), o->x1, o->y1, w, h);
        free(cov);
        break;
    }
    case OP_IMAGE:
        blend(p, o->rop == 0x8800C6u ? 1 : o->rop == 0xEE0086u ? 2 : 0);    /* (vbSrcAnd, vbSrcPaint: as near as paper is) */
        show(p, t, picture(p, o->px, o->r, o->fill), o->x1, o->y1, o->x2, o->y2);
        break;
    }
}

int ax_pdf_page(struct ax_pdf *p, const AxPrintSetup *s, const struct op *ops, int n)
{
    double k = 72.0 / s->dpi, w = s->width * 72.0 / 254, h = s->height * 72.0 / 254;
    struct place t = { k, s->off_x * k, h - s->off_y * k };
    int page = obj_new(p), body = obj_new(p);
    p->c.n = 0, p->nused = 0;
    p->fill = p->stroke = 0xFFFFFFFFu, p->width = p->dash = -1, p->blend = 0;
    p->mono = s->color == 1;
    words(p, "1 J 1 j\n");                  /* (GDI's round ends) */
    for (int i = 0; i < n; i++) {
        const struct op *o = &ops[i];
        uint32_t fill = p->fill, stroke = p->stroke;
        int width = p->width, dash = p->dash, blended = p->blend;
        if (o->clip) {
            words(p, "q ");
            point(p, &t, o->cx1, o->cy2), number(p, (o->cx2 - o->cx1) * k), number(p, (o->cy2 - o->cy1) * k), words(p, "re W n\n");
        }
        one(p, &t, o);
        if (o->clip) {                      /* (what the pen and the brush were before it, again) */
            words(p, "Q\n");
            p->fill = fill, p->stroke = stroke, p->width = width, p->dash = dash, p->blend = blended;
        }
    }
    if (p->c.failed || p->failed || !grown(&p->pages, &p->npages, &p->cappages, page)) {
        p->failed = 1;
        return 0;
    }
    stream(p, body, "", p->c.b, p->c.n);
    obj_begin(p, page);
    fprintf(p->f, "<</Type/Page/Parent %d 0 R/MediaBox[0 0 %d.%02d %d.%02d]/Contents %d 0 R/Resources<</ExtGState %d 0 R/XObject<<",
            O_PAGES, (int)w, (int)((w - (int)w) * 100), (int)h, (int)((h - (int)h) * 100), body, O_BLEND);
    for (int i = 0; i < p->nused; i++)
        fprintf(p->f, "/I%d %d 0 R", p->used[i], p->used[i]);
    fprintf(p->f, ">>>>>>\nendobj\n");
    return !ferror(p->f) && !p->failed;
}

int ax_pdf_end(struct ax_pdf *p, int keep)
{
    int ok = 0;
    if (!p)
        return 0;
    if (keep) {
        long x;
        obj_begin(p, O_CATALOG);
        fprintf(p->f, "<</Type/Catalog/Pages %d 0 R>>\nendobj\n", O_PAGES);
        obj_begin(p, O_PAGES);
        fprintf(p->f, "<</Type/Pages/Count %d/Kids[", p->npages);
        for (int i = 0; i < p->npages; i++)
            fprintf(p->f, "%d 0 R ", p->pages[i]);
        fprintf(p->f, "]>>\nendobj\n");
        x = ftell(p->f);
        fprintf(p->f, "xref\n0 %d\n0000000000 65535 f \n", p->nat + 1);
        for (int i = 0; i < p->nat; i++)
            fprintf(p->f, "%010ld 00000 %c \n", p->at[i], p->at[i] ? 'n' : 'f');
        fprintf(p->f, "trailer\n<</Size %d/Root %d 0 R/Info %d 0 R>>\nstartxref\n%ld\n%%%%EOF\n", p->nat + 1, O_CATALOG, O_INFO, x);
        ok = !ferror(p->f) && !p->failed;
    }
    ok = fclose(p->f) == 0 && ok;
    if (!ok)
        remove(p->path);
    free(p->path), free(p->at), free(p->pages), free(p->used), free(p->c.b);
    free(p);
    return ok;
}

/* ---- a form's picture ------------------------------------------------------------------------------------------ */

uint32_t *ax_form_image(AxControl *form, int *w, int *h)
{
#if defined(AESXCL_TOS)
    (void)form, (void)w, (void)h;           /* (an ST's screen is planes) */
    return NULL;
#else
    int x, y;
    short vh = ax_vh();
    if (!form || form->kind != AX_FORM || !form->f->whandle || vh <= 0)
        return NULL;
    ax_bring_to_front(form);
#ifdef _WIN32
    ax_nat_picture = 1;                     /* (what Windows's own controls show: drawn) */
    form->f->dirty = 1;
#endif
    ax_repaint(form);
    ax_client_area(form, &x, &y, w, h);
    short wx, wy, ww, wh;
    wind_get(form->f->whandle, WF_WORKXYWH, &wx, &wy, &ww, &wh);
    x += wx, y += wy;
    if (*w <= 0 || *h <= 0)
        return NULL;
    int words = (*w + 15) / 16, stride = words * 16;
    uint32_t *b = malloc((size_t)stride * (size_t)*h * sizeof(*b)), *px = malloc((size_t)*w * (size_t)*h * sizeof(*px));
    if (!b || !px) {
        free(b), free(px);
        return NULL;
    }
    MFDB scr, mem;
    memset(&scr, 0, sizeof(scr)), memset(&mem, 0, sizeof(mem));
    mem.fd_addr = b, mem.fd_w = (short)*w, mem.fd_h = (short)*h, mem.fd_wdwidth = (short)words, mem.fd_nplanes = 32;
    short p[8] = { (short)x, (short)y, (short)(x + *w - 1), (short)(y + *h - 1), 0, 0, (short)(*w - 1), (short)(*h - 1) };
    vro_cpyfm(vh, S_ONLY, p, &scr, &mem);
#ifdef _WIN32
    ax_nat_picture = 0;
    form->f->dirty = 1;
    ax_repaint(form);
#endif
    for (int r = 0; r < *h; r++)
        for (int i = 0; i < *w; i++)
            px[(size_t)r * (size_t)*w + (size_t)i] = 0xFF000000u | (b[(size_t)r * (size_t)stride + (size_t)i] & 0xFFFFFF);
    free(b);
    return px;
#endif
}

/* ---- printers and jobs ---------------------------------------------------------------------------------------- */

int ax_printers(AxPrinterInfo *out, int room)
{
    int n = axp_printers(out, room), def = 0;
    for (int i = 0; i < n && i < room; i++)
        def |= out[i].is_default;
    if (n < room) {
        AxPrinterInfo *p = &out[n];
        memset(p, 0, sizeof(*p));
        snprintf(p->name, sizeof(p->name), "%s", AX_PDF_PRINTER);
        snprintf(p->driver, sizeof(p->driver), "PDF");
        snprintf(p->port, sizeof(p->port), "FILE:");
        p->is_default = !n || !def;
    }
    return n + 1;
}

/* the printer of that name ("" the default one's), 0 none: AX_PDF_PRINTER or a system's (*pdf 0) */
static int named(const char *name, char *full, size_t room, int *pdf)
{
    int cap = 64, n, found = 0;
    AxPrinterInfo *p;
    *pdf = 0;
    for (;; ) {
        p = calloc((size_t)cap, sizeof(*p));
        if (!p)
            return 0;
        n = ax_printers(p, cap);
        if (n <= cap)
            break;
        free(p);
        cap = n;
    }
    for (int i = 0; i < n && !found; i++)
        if (name && *name ? strcmp(p[i].name, name) == 0 : p[i].is_default) {
            snprintf(full, room, "%s", p[i].name);
            *pdf = i == n - 1;
            found = 1;
        }
    free(p);
    return found;
}

int ax_printer_setup(const char *name, AxPrintSetup *s)
{
    char full[256];
    int pdf;
    if (!named(name, full, sizeof(full), &pdf))
        return 0;
    if (!pdf)
        return axp_setup(full, s);
    s->dpi = PDF_DPI;
    if (!s->paper)
        s->paper = ax_paper_local();
    ax_paper_setup(s, 0);
    return 1;
}

struct AxPrintJob {
    struct ax_pdf *pdf;
    void *sys;
    int failed;
};

AxPrintJob *ax_print_begin(const char *name, const char *file, const char *title, const AxPrintSetup *s)
{
    char full[256];
    int pdf = 1;
    AxPrintJob *j;
    if (!(file && *file) && !named(name, full, sizeof(full), &pdf))
        return NULL;
    j = calloc(1, sizeof(*j));
    if (!j)
        return NULL;
    if (file && *file)
        j->pdf = ax_pdf_new(file, title);
    else if (!pdf)
        j->sys = axp_begin(full, title && *title ? title : "AESXCL", s);
    if (!j->pdf && !j->sys) {               /* (AX_PDF_PRINTER without a file: whose is not known) */
        free(j);
        return NULL;
    }
    return j;
}

int ax_print_page(AxPrintJob *j, AxControl *page, const AxPrintSetup *s)
{
    int n, ok;
    const struct op *o = ax_page_ops(page, &n);
    if (!j)
        return 0;
    ok = j->pdf ? ax_pdf_page(j->pdf, s, o, n) : axp_page(j->sys, s, o, n);
    j->failed |= !ok;
    ax_member_call(page, "Cls", NULL, 0, NULL);
    return ok;
}

int ax_print_end(AxPrintJob *j, int keep)
{
    int ok;
    if (!j)
        return 0;
    keep = keep && !j->failed;
    ok = j->pdf ? ax_pdf_end(j->pdf, keep) : axp_end(j->sys, keep);
    ok = keep ? ok : !j->failed;
    free(j);
    return ok;
}

/* ---- the print dialog: the system's, else a form of AESXCL's --------------------------------------------------- */

struct pdlg {
    AxControl *form, *printer, *all, *sel, *range, *from, *to, *copies, *paper, *across;
};

static int num_of(const AxControl *c)
{
    return atoi(ax_caption(c));
}

static void pages_clicked(AxControl *c, void *data)
{
    struct pdlg *g = data;
    (void)c;
    ax_set_checked(g->range, 1);
}

int ax_print_dialog(AxPrintDialog *d)
{
    AxPrinterInfo p[64];
    struct pdlg g;
    char s[32];
    const char *own = getenv("AXPRINT_OWN");                 /* (a test's: this dialog where the system has one) */
    int r = own ? -1 : axp_dialog(d), n, y = 12, x = 100, chosen = 0;
    if (r >= 0)
        return r;
    AxPrintSetup was = d->setup;
    n = ax_printers(p, 64);
    n = n < 64 ? n : 64;
    memset(&g, 0, sizeof(g));
    g.form = ax_create(AX_FORM, NULL, "PrintDialog");
    if (!g.form)
        return -1;
    ax_set_caption(g.form, ax_tr("AX_PRINT"));
    ax_set_border_style(g.form, AX_BSDIALOG);
    ax_set_form_position(g.form, AX_POSCREENCENTER);
#define PUT(c, l, t, w, h) ax_set_bounds(c, l, t, w, h)
    AxControl *c = ax_create(AX_LABEL, g.form, "Label1");
    ax_set_caption(c, ax_tr("AX_PRINTER"));
    PUT(c, 12, y + 4, 80, 17);
    g.printer = ax_create(AX_COMBOBOX, g.form, "Printer");
    ax_set_style(g.printer, AX_CSDROPDOWNLIST);
    PUT(g.printer, x, y, 252, 23);
    for (int i = 0; i < n; i++) {
        ax_items_add(g.printer, p[i].name);
        if (d->name[0] ? !strcmp(p[i].name, d->name) : p[i].is_default)
            chosen = i;
    }
    ax_set_item_index(g.printer, chosen);
    y += 34;
    if (!d->only_setup) {
        g.all = ax_create(AX_RADIOBUTTON, g.form, "All");
        ax_set_caption(g.all, ax_tr("AX_PRINT_ALL"));
        PUT(g.all, x, y, 252, 19), y += 23;
        if (d->selection) {
            g.sel = ax_create(AX_RADIOBUTTON, g.form, "Selection");
            ax_set_caption(g.sel, ax_tr("AX_PRINT_SELECTION"));
            PUT(g.sel, x, y, 252, 19), y += 23;
        }
        if (d->max_page > 0) {
            g.range = ax_create(AX_RADIOBUTTON, g.form, "Range");
            ax_set_caption(g.range, ax_tr("AX_PRINT_PAGES"));
            PUT(g.range, x, y, 110, 19);
            g.from = ax_create(AX_EDIT, g.form, "From");
            g.to = ax_create(AX_EDIT, g.form, "To");
            PUT(g.from, x + 116, y - 2, 60, 23), PUT(g.to, x + 192, y - 2, 60, 23);
            snprintf(s, sizeof(s), "%d", d->from_page > 0 ? d->from_page : d->min_page > 0 ? d->min_page : 1);
            ax_set_caption(g.from, s);
            snprintf(s, sizeof(s), "%d", d->to_page > 0 ? d->to_page : d->max_page);
            ax_set_caption(g.to, s);
            ax_on_change(g.from, pages_clicked, &g), ax_on_change(g.to, pages_clicked, &g);
            y += 27;
        }
        ax_set_checked(d->range == 2 && g.range ? g.range : d->range == 1 && g.sel ? g.sel : g.all, 1);
        y += 4;
        c = ax_create(AX_LABEL, g.form, "Label2");
        ax_set_caption(c, ax_tr("AX_PRINT_COPIES"));
        PUT(c, 12, y + 4, 80, 17);
        g.copies = ax_create(AX_EDIT, g.form, "Copies");
        snprintf(s, sizeof(s), "%d", d->setup.copies > 0 ? d->setup.copies : 1);
        ax_set_caption(g.copies, s);
        PUT(g.copies, x, y, 60, 23);
        y += 32;
    }
    static const int papers[] = { 9, 1, 5, 8, 11 };
    c = ax_create(AX_LABEL, g.form, "Label3");
    ax_set_caption(c, ax_tr("AX_PRINT_PAPER"));
    PUT(c, 12, y + 4, 80, 17);
    g.paper = ax_create(AX_COMBOBOX, g.form, "Paper");
    ax_set_style(g.paper, AX_CSDROPDOWNLIST);
    for (int i = 0; i < 5; i++) {
        ax_items_add(g.paper, ax_paper_name(papers[i]));
        if (papers[i] == d->setup.paper || (d->setup.paper == 0 && papers[i] == ax_paper_local()))
            ax_set_item_index(g.paper, i);
    }
    if (ax_item_index(g.paper) < 0) {       /* (one of its own size) */
        snprintf(s, sizeof(s), "%d x %d mm", (d->setup.width + 5) / 10 % 10000, (d->setup.height + 5) / 10 % 10000);
        ax_items_add(g.paper, s);
        ax_set_item_index(g.paper, 5);
    }
    PUT(g.paper, x, y, 120, 23);
    y += 31;
    g.across = ax_create(AX_CHECKBOX, g.form, "Landscape");
    ax_set_caption(g.across, ax_tr("AX_PRINT_LANDSCAPE"));
    ax_set_checked(g.across, d->setup.orientation == 2);
    PUT(g.across, x, y, 252, 19);
    y += 34;
    AxControl *ok = ax_create(AX_BUTTON, g.form, "OK"), *cancel = ax_create(AX_BUTTON, g.form, "Cancel");
    ax_set_caption(ok, ax_tr("AX_OK")), ax_set_caption(cancel, ax_tr("AX_CANCEL"));
    ax_set_default(ok, 1), ax_set_cancel(cancel, 1);
    ax_set_modal_result(ok, AX_MROK), ax_set_modal_result(cancel, AX_MRCANCEL);
    PUT(ok, x + 94, y, 75, 25), PUT(cancel, x + 177, y, 75, 25);
    ax_set_client_size(g.form, x + 264, y + 37);
    r = ax_show_modal(g.form) == AX_MROK;
    if (r) {
        int i = ax_item_index(g.printer);
        if (i >= 0 && i < n)
            snprintf(d->name, sizeof(d->name), "%s", p[i].name);
        if (!d->only_setup) {
            d->setup.copies = num_of(g.copies) > 0 ? num_of(g.copies) : 1;
            d->range = g.range && ax_checked(g.range) ? 2 : g.sel && ax_checked(g.sel) ? 1 : 0;
            if (g.range) {
                int a = num_of(g.from), b = num_of(g.to), lo = d->min_page > 0 ? d->min_page : 1;
                d->from_page = a < lo ? lo : a > d->max_page ? d->max_page : a;
                d->to_page = b < d->from_page ? d->from_page : b > d->max_page ? d->max_page : b;
            }
        }
        d->setup.orientation = ax_checked(g.across) ? 2 : 1;
        if (d->setup.orientation != was.orientation && d->setup.paper == 256) {
            int w = d->setup.width;
            d->setup.width = d->setup.height, d->setup.height = w;
        }
        int k = ax_item_index(g.paper);
        if (k >= 0 && k < 5)
            d->setup.paper = papers[k];
        ax_printer_setup(d->name, &d->setup);   /* (its size and what is printed on, now) */
    }
    ax_free(g.form);
    return r;
}
