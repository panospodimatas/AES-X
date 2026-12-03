/* AESXCL (A1b): the VDI's text on Windows's fonts -- GemX's vditext.c with GDI in FreeType's and cairo's place.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * build.ps1 appends the rest of GemX's vditext.c to this file (from its "the bindings" on: v_gtext and the
 * other bindings, the code page, the alpha screen's text), which uses draw(), sizes() and utf8_of() below.
 *
 * Font 1, the system font, is GNU Unifont (fonts\UNIFONT.OTF beside the program); vst_load_fonts adds every
 * TrueType and OpenType family Windows has, by name, ids from 2 (gdi_text.c).  A family is one font: its bold
 * and italic are the effects', GDI's own.  The text's size is its em in pixels (vst_point: a point is 4/3 of a
 * pixel at 96 dpi; vst_height: the em whose ascender is that height), as GemX's.  Not here yet: GDOS's bitmap
 * fonts (.FNT), right-to-left reordering, each style of a family as a font of its own (vqt_xname). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ft2build.h>
#include "gemvdi.h"
#include "vdi_int.h"
#include "codepages.h"
#include "gdi_text.h"

struct font {
    short id;
    char  name[33];
    short mono;
    int   gt;                               /* gdi_text's family */
};

static struct font *fonts;
static int nfonts;
static int gdos_n = -1, ngdos;              /* GDOS's fonts: not on Windows */

void vdi_gdos_fonts(const char *dir, const char *const *names, int n) { (void)dir; (void)names; (void)n; }

void vdi_ws_gdos(short handle)
{
    struct ws *w = vdi_ws_of(handle);
    if (w)
        w->gdos = 1;
}

/* the system font: Unifont, font 1 */
static int system_font(void)
{
    if (nfonts)
        return 0;
    gt_init(NULL);
    fonts = calloc(1, sizeof(*fonts));
    if (!fonts)
        return -1;
    fonts[0] = (struct font){ 1, "Unifont", 1, 0 };
    nfonts = 1;
    return 0;
}

/* vst_load_fonts: Windows's families after the system font; how many there are besides it */
static int load_fonts(void)
{
    if (system_font())
        return 0;
    if (nfonts > 1)
        return nfonts - 1;
    int n = gt_family_count();
    struct font *more = realloc(fonts, (size_t)(n > 1 ? n : 1) * sizeof(*more));
    if (!more)
        return 0;
    fonts = more;
    for (int i = 1; i < n; i++) {
        fonts[i].id = (short)(i + 1);
        snprintf(fonts[i].name, sizeof(fonts[i].name), "%.32s", gt_family_name(i));
        fonts[i].mono = (short)gt_family_mono(i);
        fonts[i].gt = i;
    }
    nfonts = n > 1 ? n : 1;
    return nfonts - 1;
}

static struct font *font_of(struct ws *w)
{
    if (system_font())
        return NULL;
    return &fonts[w->t_font >= 0 && w->t_font < nfonts ? w->t_font : 0];
}

/* the GDI font for w's text attributes in f */
static gt_font *gfont(struct ws *w, struct font *f)
{
    /* the system font at its own 16 pixels or a multiple: no shades (D97); none either in XOR, reverse transparent
     * or on an indexed screen */
    int native = f == &fonts[0] && w->t_size >= 16 && fmod(w->t_size, 16.0) == 0.0;
    int aa = !(native || w->wrmode == MD_XOR || w->wrmode == MD_ERASE || vdi_indexed(w));
    if (getenv("AESW_TEXTLOG"))
        fprintf(stderr, "text: font %d (%s) size %.4f effects %d mode %d aa %d\n", f->id, f->name, w->t_size,
                w->t_effects, w->wrmode, aa);
    return gt_open(f->gt, w->t_size, (w->t_effects & 1) != 0, (w->t_effects & 4) != 0, w->t_rotation, aa);
}

/* vst_height: the em whose ascender is px */
static double size_for_ascent(struct font *f, double px)
{
    return px / gt_ascent_ratio(f->gt);
}

/* ---- strings ---- */

/* UTF-8 into UTF-16 code units (at most n); how many */
static int u16_of(const char *s, unsigned short *out, int n)
{
    int k = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p && k < n) {
        unsigned c = *p++;
        if (c >= 0xC0 && c < 0xE0 && (p[0] & 0xC0) == 0x80)
            c = (c & 0x1F) << 6 | (p[0] & 0x3F), p += 1;
        else if (c >= 0xE0 && c < 0xF0 && (p[0] & 0xC0) == 0x80 && (p[1] & 0xC0) == 0x80)
            c = (c & 0x0F) << 12 | (p[0] & 0x3F) << 6 | (p[1] & 0x3F), p += 2;
        out[k++] = (unsigned short)c;
    }
    return k;
}

/* intin's code points as UTF-8 (n of them).  (Right-to-left text is not reordered on Windows yet.) */
static char *utf8_of(const short *in, int n)
{
    char *s = malloc((size_t)(n > 0 ? n : 0) * 3 + 1), *p = s;
    if (!s)
        return NULL;
    for (int i = 0; i < n; i++) {
        unsigned c = (unsigned short)in[i];
        if (c < 0x80) {
            *p++ = (char)c;
        } else if (c < 0x800) {
            *p++ = (char)(0xC0 | c >> 6);
            *p++ = (char)(0x80 | (c & 0x3F));
        } else {
            *p++ = (char)(0xE0 | c >> 12);
            *p++ = (char)(0x80 | (c >> 6 & 0x3F));
            *p++ = (char)(0x80 | (c & 0x3F));
        }
    }
    *p = 0;
    return s;
}

/* the font a character is drawn in: f's own when it has it, else the system font's (Unifont has nearly all) */
static struct font *glyph_font(struct ws *w, struct font *f, unsigned cp)
{
    if (f == &fonts[0] || cp < 0x80 || gt_has(gfont(w, f), cp) || !gt_has(gfont(w, &fonts[0]), cp))
        return f;
    return &fonts[0];
}

/* n characters' advance in f, each in its glyph_font */
static double advance_of(struct ws *w, struct font *f, const unsigned short *s, int n)
{
    int other = 0;
    for (int i = 0; i < n && !other; i++)
        other = glyph_font(w, f, s[i]) != f;
    if (!other)
        return gt_advance(gfont(w, f), s, n);
    double x = 0;
    for (int i = 0; i < n; i++)
        x += gt_advance(gfont(w, glyph_font(w, f, s[i])), &s[i], 1);
    return x;
}

/* GEM's four sizes: a character's width and height, a cell's */
static void sizes(struct ws *w, short *po)
{
    struct font *f = font_of(w);
    if (!f) {
        memset(po, 0, 8 * sizeof(short));
        return;
    }
    gt_font *g = gfont(w, f);
    double asc, desc, maxa, ma, mb, mw, my, ha, hb, hw, hy;
    gt_metrics(g, &asc, &desc, &maxa);
    gt_char(g, 'M', &ma, &mb, &mw, &my);
    gt_char(g, 'H', &ha, &hb, &hw, &hy);
    po[0] = (short)lround(ma);
    po[1] = (short)lround(-hy);
    po[2] = (short)lround(f == &fonts[0] ? ma : maxa);      /* the system font's cell: an ordinary character's */
    po[3] = (short)lround(asc + desc);
}

/* ---- drawing ---- */

/* the text at (x, y), as the alignment places it against it; `stretch` the extra pixels v_justified spreads
 * (wordspace: between words, else between characters) */
static void draw(struct ws *w, short x, short y, const char *str, double stretch, int wordspace)
{
    struct font *f = font_of(w);
    if (!f || !*str)
        return;
    unsigned short s[1024];
    int n = u16_of(str, s, 1024);
    gt_font *g = gfont(w, f);
    double asc, desc, maxa;
    gt_metrics(g, &asc, &desc, &maxa);
    double width = advance_of(w, f, s, n) + stretch;
    double dx = w->t_halign == 1 ? -width / 2 : w->t_halign == 2 ? -width : 0, dy = 0;
    switch (w->t_valign) {
    case 1: dy = asc / 2; break;            /* half */
    case 2: dy = asc; break;                /* ascent */
    case 3: dy = -desc; break;              /* bottom */
    case 4: dy = -desc; break;              /* descent */
    case 5: dy = asc; break;                /* top */
    }
    cairo_t *cr = w->cr;
    cairo_save(cr);
    cairo_translate(cr, x, y);
    if (w->t_rotation)
        cairo_rotate(cr, -w->t_rotation * M_PI / 1800.0);
    cairo_translate(cr, dx, dy);
    if (w->wrmode == MD_REPLACE) {          /* the cell, pen 0 */
        vdi_source_pen(w, WHITE);
        cairo_rectangle(cr, 0, -asc, width, asc + desc);
        cairo_fill(cr);
    }
    vdi_source_pen(w, w->t_color);
    int mode;
    unsigned rgb = cairo_gdi_source_rgb(cr, &mode);
    if ((w->t_effects & 2) && w->wrmode != MD_XOR && !vdi_indexed(w)) {    /* light: half the pen */
        const short *p = vdi_ws_rgb(w, w->t_color);
        rgb = (unsigned)lround((p[0] + 1000) / 2000.0 * 255) << 16 | (unsigned)lround((p[1] + 1000) / 2000.0 * 255) << 8 |
              (unsigned)lround((p[2] + 1000) / 2000.0 * 255);
    }
    if (mode >= 0) {
        int gaps = 0;
        for (int i = 0; i < n; i++)
            gaps += wordspace ? s[i] == ' ' : i + 1 < n;
        double extra = gaps ? stretch / gaps : 0;
        int whole = extra == 0;
        for (int i = 0; i < n && whole; i++)
            whole = glyph_font(w, f, s[i]) == f;
        void *dc = cairo_gdi_dc(cr);
        if (whole) {                        /* the string at once: the font's own spacing */
            double px = 0, py = 0;
            cairo_gdi_user_to_device(cr, &px, &py);
            gt_draw(dc, g, px, py, s, n, rgb, mode, (w->t_effects & 16) != 0);
        } else {
            double pen_x = 0;
            for (int i = 0; i < n; i++) {
                gt_font *gg = gfont(w, glyph_font(w, f, s[i]));
                double px = pen_x, py = 0;
                cairo_gdi_user_to_device(cr, &px, &py);
                gt_draw(dc, gg, px, py, &s[i], 1, rgb, mode, (w->t_effects & 16) != 0);
                pen_x += gt_advance(gg, &s[i], 1);
                if (wordspace ? s[i] == ' ' : i + 1 < n)
                    pen_x += extra;
            }
        }
        cairo_gdi_done(cr);
        if (w->t_effects & 8) {             /* underlined */
            cairo_rectangle(cr, 0, desc / 2, width, fmax(1, w->t_size / 14));
            cairo_fill(cr);
        }
    }
    cairo_restore(cr);
}

/* ---- the opcodes ---- */

void vdi_text_init(struct ws *w, short font_id, short color)
{
    w->t_font = 0;
    (void)font_id;
    w->t_color = vdi_clamp_pen(color);
    w->t_rotation = 0;
    w->t_effects = 0;
    w->t_halign = w->t_valign = 0;
    w->t_size = 16;                         /* Unifont at 16 px, 12pt (D53, D97) */
}

struct FT_FaceRec_ *vdi_ws_face(struct ws *w)
{
    (void)w;
    return NULL;                            /* no FreeType here: NVDI's outline calls answer none (vdix.c) */
}

double vdi_ws_em(struct ws *w)
{
    return w->t_size > 0 ? w->t_size : 16;
}

short vdi_ws_font_id(struct ws *w)
{
    struct font *f = font_of(w);
    return f ? f->id : 1;
}

short vdi_font_by_name(struct ws *w, const char *name)
{
    if (system_font() || !name)
        return 0;
    load_fonts();
    for (int i = 0; i < nfonts; i++)
        if (!_stricmp(fonts[i].name, name)) {
            w->t_font = i;
            return fonts[i].id;
        }
    return 0;
}

static short set_font(struct ws *w, short id)
{
    if (system_font())
        return 1;
    for (int i = 0; i < nfonts; i++)
        if (fonts[i].id == id) {
            w->t_font = i;
            return id;
        }
    w->t_font = 0;
    return 1;
}

void vdi_text(struct ws *w, short op, short sub, short *c, short *in, short *pt, short *io, short *po)
{
    switch (op) {
    case 8: {                                       /* v_gtext(x, y; the string) */
        char *s = utf8_of(in, c[3]);
        if (s)
            draw(w, pt[0], pt[1], s, 0, 0);
        free(s);
        vdi_flush(w);
        break;
    }
    case 11:                                        /* v_justified: GDP 10 */
        if (sub == 10) {
            char *s = utf8_of(in + 2, c[3] - 2);
            struct font *f = font_of(w);
            if (s && f) {
                unsigned short u[1024];
                int n = u16_of(s, u, 1024);
                draw(w, pt[0], pt[1], s, pt[2] > 0 ? pt[2] - advance_of(w, f, u, n) : 0, in[0] != 0);
            }
            free(s);
            vdi_flush(w);
        }
        break;
    case 12: {                                      /* vst_height(height) */
        struct font *f = font_of(w);
        if (f)
            w->t_size = size_for_ascent(f, pt[1] < 1 ? 1 : pt[1]);
        sizes(w, po);
        c[2] = 2;
        break;
    }
    case 107: {                                     /* vst_point(points) */
        short p = in[0] < 1 ? 1 : in[0];
        w->t_size = p * w->dpi / 72.0;
        io[0] = p;
        c[4] = 1;
        sizes(w, po);
        c[2] = 2;
        break;
    }
    case 13:                                        /* vst_rotation(tenths) */
        w->t_rotation = (short)(((in[0] % 3600) + 3600) % 3600);
        io[0] = w->t_rotation;
        c[4] = 1;
        break;
    case 21:                                        /* vst_font(id) */
        io[0] = set_font(w, in[0]);
        c[4] = 1;
        break;
    case 22:                                        /* vst_color */
        w->t_color = vdi_clamp_pen(in[0]);
        io[0] = w->t_color;
        c[4] = 1;
        break;
    case 106:                                       /* vst_effects */
        w->t_effects = (short)(in[0] & 0x1F);
        io[0] = w->t_effects;
        c[4] = 1;
        break;
    case 39:                                        /* vst_alignment(h, v) */
        w->t_halign = in[0] >= 0 && in[0] <= 2 ? in[0] : 0;
        w->t_valign = in[1] >= 0 && in[1] <= 5 ? in[1] : 0;
        io[0] = w->t_halign;
        io[1] = w->t_valign;
        c[4] = 2;
        break;
    case 38:                                        /* vqt_attributes */
        io[0] = font_of(w) ? font_of(w)->id : 1;
        io[1] = w->t_color;
        io[2] = w->t_rotation;
        io[3] = w->t_halign;
        io[4] = w->t_valign;
        io[5] = w->wrmode;
        c[4] = 6;
        sizes(w, po);
        c[2] = 2;
        break;
    case 116: {                                     /* vqt_extent(string) */
        struct font *f = font_of(w);
        double wd = 0, ht = 0;
        if (f && c[3] > 0) {
            unsigned short u[1024];
            int n = c[3] < 1024 ? c[3] : 1024;
            for (int i = 0; i < n; i++)
                u[i] = (unsigned short)in[i];
            wd = advance_of(w, f, u, n);
            double asc, desc, maxa;
            gt_metrics(gfont(w, f), &asc, &desc, &maxa);
            ht = asc + desc;
        }
        short ww = (short)lround(wd), hh = (short)lround(ht);
        short e[8] = { 0, 0, ww, 0, ww, hh, 0, hh };
        memcpy(po, e, sizeof(e));
        c[2] = 4;
        break;
    }
    case 117: {                                     /* vqt_width(character) */
        struct font *f = font_of(w);
        io[0] = -1;
        memset(po, 0, 6 * sizeof(short));
        if (f && gt_has(gfont(w, f), (unsigned short)in[0])) {
            double adv, bx, wd, yb;
            gt_char(gfont(w, f), (unsigned short)in[0], &adv, &bx, &wd, &yb);
            io[0] = in[0];
            po[0] = (short)lround(adv);
            po[2] = (short)lround(bx);
            po[4] = (short)lround(adv - bx - wd);
        }
        c[4] = 1;
        c[2] = 3;
        break;
    }
    case 119:                                       /* vst_load_fonts */
        io[0] = (short)load_fonts();
        w->t_loaded = io[0];
        c[4] = 1;
        break;
    case 120:                                       /* vst_unload_fonts */
        w->t_loaded = 0;
        break;
    case 130: {                                     /* vqt_name(index) */
        int i = in[0] - 1;
        if (sub == 0xAD) {                          /* GemX's: family, style, weight, width, slant (D99) */
            memset(io, 0, 103 * sizeof(short));
            if (!system_font() && i >= 0 && i < nfonts) {
                const struct font *f = &fonts[i];
                io[0] = f->id;
                for (int k = 0; k < 49 && f->name[k]; k++)
                    io[1 + k] = (unsigned char)f->name[k];
                const char *sty = "Regular";
                for (int k = 0; sty[k]; k++)
                    io[50 + k] = (unsigned char)sty[k];
                io[99] = 400;
                io[100] = 5;
                io[101] = 0;
                io[102] = f->mono;
            }
            c[4] = 103;
            break;
        }
        memset(io, 0, 33 * sizeof(short));
        if (!system_font() && i >= 0 && i < nfonts) {
            io[0] = fonts[i].id;
            for (int k = 0; k < 32 && fonts[i].name[k]; k++)
                io[1 + k] = (unsigned char)fonts[i].name[k];
        }
        c[4] = 33;
        if (c[3] >= 2) {                            /* NVDI's vqt_ext_name: a vector font, TrueType */
            io[33] = 1;
            io[34] = 4;
            c[4] = 35;
        }
        break;
    }
    case 131: {                                     /* vqt_fontinfo */
        struct font *f = font_of(w);
        memset(po, 0, 10 * sizeof(short));
        io[0] = 32;
        io[1] = (short)0xFFFF;
        if (f) {
            gt_font *g = gfont(w, f);
            double asc, desc, maxa, ma, mb, mw, my, xa, xb, xw, xy;
            gt_metrics(g, &asc, &desc, &maxa);
            gt_char(g, 'M', &ma, &mb, &mw, &my);
            gt_char(g, 'x', &xa, &xb, &xw, &xy);
            po[0] = (short)lround(f == &fonts[0] ? ma : maxa);
            po[1] = (short)lround(desc);
            po[3] = (short)lround(desc);
            po[5] = (short)lround(-xy / 2);
            po[7] = (short)lround(asc);
            po[9] = (short)lround(asc);
        }
        c[4] = 2;
        c[2] = 5;
        break;
    }
    }
}

/* ---- GemX's vditext.c from its bindings on, appended by build.ps1 ---- */
