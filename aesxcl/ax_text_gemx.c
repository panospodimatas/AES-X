/* AESXCL (A7a): a canvas's text on GemX -- FreeType over the fonts the VDI has (/System/Fonts, ~/Fonts), a family
 * by its name ("" or NULL: the theme's UI font), its bold or italic face, else the regular one made bold or slanted.
 * Points as pixels at 96 dpi, as on Windows.  The last face asked for is kept (wrapping text measures word by word).
 * No shaping: one glyph a character, kerned (the VDI's own text is the same).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_SYNTHESIS_H
#include "ax_text.h"
#include "look.h"

struct face_file {
    char path[320];
    int index;
    char family[64];
    int bold, italic;
};

static FT_Library g_ft;
static struct face_file *g_files;
static int g_nfiles;
static FT_Face g_face;
static char g_name[64];
static double g_points;
static int g_style;
static int g_fake_bold, g_fake_italic;

static int ieq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
    return *a == *b;
}

/* every face of every font file in a folder */
static void scan(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d)
        return;
    struct dirent *e;
    while ((e = readdir(d))) {
        const char *x = strrchr(e->d_name, '.');
        if (!x || !(ieq(x, ".ttf") || ieq(x, ".otf") || ieq(x, ".ttc") || ieq(x, ".otc")))
            continue;
        char p[320];
        if (snprintf(p, sizeof(p), "%s/%s", dir, e->d_name) >= (int)sizeof(p))
            continue;
        FT_Face probe;
        if (FT_New_Face(g_ft, p, -1, &probe))
            continue;
        long n = probe->num_faces;
        FT_Done_Face(probe);
        for (long i = 0; i < n && i < 64; i++) {
            if (FT_New_Face(g_ft, p, i, &probe))
                continue;
            struct face_file *nf = realloc(g_files, sizeof(*g_files) * (size_t)(g_nfiles + 1));
            if (nf) {
                g_files = nf;
                struct face_file *f = &g_files[g_nfiles++];
                snprintf(f->path, sizeof(f->path), "%s", p);
                f->index = (int)i;
                snprintf(f->family, sizeof(f->family), "%s", probe->family_name ? probe->family_name : "");
                f->bold = (probe->style_flags & FT_STYLE_FLAG_BOLD) != 0;
                f->italic = (probe->style_flags & FT_STYLE_FLAG_ITALIC) != 0;
            }
            FT_Done_Face(probe);
        }
    }
    closedir(d);
}

static void fonts(void)
{
    if (g_ft)
        return;
    if (FT_Init_FreeType(&g_ft)) {
        g_ft = NULL;
        return;
    }
#ifdef AESXCL_X11
    scan("fonts");                          /* (A8: the program's own, the VDI's folder: linux\build.sh's) */
#endif
    scan("/System/Fonts");
    const char *home = getenv("HOME");
    if (home && *home) {
        char p[300];
        snprintf(p, sizeof(p), "%s/Fonts", home);
        scan(p);
    }
}

/* the family's face nearest the style; NULL no such family */
static const struct face_file *pick(const char *family, int bold, int italic)
{
    const struct face_file *best = NULL;
    int score = -1;
    for (int i = 0; i < g_nfiles; i++) {
        const struct face_file *f = &g_files[i];
        if (!ieq(f->family, family))
            continue;
        int s = (f->bold == bold ? 2 : 0) + (f->italic == italic ? 1 : 0);
        if (s > score)
            best = f, score = s;
    }
    return best;
}

/* style: AX_FSBOLD 1, AX_FSITALIC 2, AX_FSUNDERLINE 4, AX_FSSTRIKEOUT 8 */
static FT_Face font_face(const char *name, double points, int style)
{
    fonts();
    if (!g_ft)
        return NULL;
    if (points <= 0)
        points = 9;
    const struct theme *t = look();
    const char *ui = t && t->font[TF_UI].family[0] ? t->font[TF_UI].family : "Noto Sans";
    if (!name || !*name)
        name = ui;
    if (g_face && points == g_points && style == g_style && strcmp(name, g_name) == 0)
        return g_face;
    if (g_face)
        FT_Done_Face(g_face), g_face = NULL;
    int bold = (style & 1) != 0, italic = (style & 2) != 0;
    const struct face_file *f = pick(name, bold, italic);
    if (!f)
        f = pick(ui, bold, italic);         /* (a family GemX has not: the UI font's) */
    if (!f && g_nfiles)
        f = &g_files[0];
    if (!f || FT_New_Face(g_ft, f->path, f->index, &g_face)) {
        g_face = NULL;
        return NULL;
    }
    FT_Set_Char_Size(g_face, 0, (FT_F26Dot6)(points * 64.0 + .5), 96, 96);
    g_fake_bold = bold && !f->bold;
    g_fake_italic = italic && !f->italic;
    snprintf(g_name, sizeof(g_name), "%s", name);
    g_points = points, g_style = style;
    return g_face;
}

/* the next character of UTF-8 (a bad byte as itself) */
static unsigned long next_char(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    unsigned long c = *p++;
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (more)
        c &= 0x3F >> more;
    for (; more && (*p & 0xC0) == 0x80; more--)
        c = c << 6 | (*p++ & 0x3F);
    *s = (const char *)p;
    return c;
}

static int load(FT_Face f, FT_UInt g, int render)
{
    if (FT_Load_Glyph(f, g, FT_LOAD_DEFAULT | FT_LOAD_TARGET_LIGHT))
        return 0;
    if (g_fake_italic)
        FT_GlyphSlot_Oblique(f->glyph);
    if (g_fake_bold)
        FT_GlyphSlot_Embolden(f->glyph);
    return !render || !FT_Render_Glyph(f->glyph, FT_RENDER_MODE_NORMAL);
}

/* the pen's x after each character, kerned; *w its end */
static void measure(FT_Face f, const char *text, int *w)
{
    long pen = 0;
    FT_UInt prev = 0;
    for (const char *s = text; *s;) {
        FT_UInt g = FT_Get_Char_Index(f, next_char(&s));
        if (prev && g && FT_HAS_KERNING(f)) {
            FT_Vector k;
            if (!FT_Get_Kerning(f, prev, g, FT_KERNING_DEFAULT, &k))
                pen += k.x;
        }
        if (load(f, g, 0))
            pen += f->glyph->advance.x;
        prev = g;
    }
    *w = (int)((pen + 63) >> 6);
}

void ax_text_extent(const char *font, double points, int style, const char *text, int *w, int *h, int *ascent)
{
    FT_Face f = font_face(font, points, style);
    *w = *h = 0;
    if (ascent)
        *ascent = 0;
    if (!f)
        return;
    int asc = (int)((f->size->metrics.ascender + 63) >> 6), desc = (int)((-f->size->metrics.descender + 63) >> 6);
    *h = asc + desc;
    if (ascent)
        *ascent = asc;
    if (text && *text)
        measure(f, text, w);
}

unsigned char *ax_text_coverage(const char *font, double points, int style, const char *text, int *w, int *h)
{
    int asc;
    style &= ~AX_TEXTDARK;
    ax_text_extent(font, points, style, text, w, h, &asc);
    FT_Face f = g_face;
    if (!f || *w <= 0 || *h <= 0)
        return NULL;
    unsigned char *cov = calloc((size_t)*w * (size_t)*h, 1);
    if (!cov)
        return NULL;
    long pen = 0;
    FT_UInt prev = 0;
    for (const char *s = text; *s;) {
        FT_UInt g = FT_Get_Char_Index(f, next_char(&s));
        if (prev && g && FT_HAS_KERNING(f)) {
            FT_Vector k;
            if (!FT_Get_Kerning(f, prev, g, FT_KERNING_DEFAULT, &k))
                pen += k.x;
        }
        prev = g;
        if (!load(f, g, 1))
            continue;
        FT_GlyphSlot gs = f->glyph;
        const FT_Bitmap *b = &gs->bitmap;
        int x0 = (int)((pen + 32) >> 6) + gs->bitmap_left, y0 = asc - gs->bitmap_top;
        for (unsigned r = 0; r < b->rows; r++) {
            int y = y0 + (int)r;
            if (y < 0 || y >= *h)
                continue;
            const unsigned char *src = b->buffer + (long)r * b->pitch;
            unsigned char *dst = cov + (size_t)y * (size_t)*w;
            for (unsigned c = 0; c < b->width; c++) {
                int x = x0 + (int)c;
                if (x >= 0 && x < *w && src[c] > dst[x])
                    dst[x] = src[c];
            }
        }
        pen += gs->advance.x;
    }
    /* underline and strike out: lines a stroke thick */
    int thick = (int)((points > 0 ? points : 9) * 96.0 / 72.0 / 14.0 + .5);
    if (thick < 1)
        thick = 1;
    for (int k = 0; k < 2; k++) {
        if (!(style & (k ? 8 : 4)))
            continue;
        int y = k ? asc - asc * 3 / 10 : asc + (*h - asc) / 3;
        for (int t = 0; t < thick; t++)
            if (y + t >= 0 && y + t < *h)
                memset(cov + (size_t)(y + t) * (size_t)*w, 255, (size_t)*w);
    }
    return cov;
}

/* (A6b) Windows's system colours (GetSysColor's COLOR_ numbers) as the theme's: 0xRRGGBB */
uint32_t ax_sys_color(int index)
{
    static const signed char tok[31] = {
        TC_SCROLL_TROUGH,   /*  0 COLOR_SCROLLBAR */
        TC_DESKTOP,         /*  1 COLOR_BACKGROUND */
        TC_TITLE_ACTIVE,    /*  2 COLOR_ACTIVECAPTION */
        TC_TITLE_INACTIVE,  /*  3 COLOR_INACTIVECAPTION */
        TC_MENU,            /*  4 COLOR_MENU */
        TC_WINDOW,          /*  5 COLOR_WINDOW */
        TC_WINDOW_FRAME,    /*  6 COLOR_WINDOWFRAME */
        TC_MENU_TEXT,       /*  7 COLOR_MENUTEXT */
        TC_INK,             /*  8 COLOR_WINDOWTEXT */
        TC_TITLE_TEXT,      /*  9 COLOR_CAPTIONTEXT */
        TC_WINDOW_FRAME,    /* 10 COLOR_ACTIVEBORDER */
        TC_WINDOW_FRAME,    /* 11 COLOR_INACTIVEBORDER */
        TC_SCREEN,          /* 12 COLOR_APPWORKSPACE */
        TC_SELECTED,        /* 13 COLOR_HIGHLIGHT */
        TC_SELECTED_TEXT,   /* 14 COLOR_HIGHLIGHTTEXT */
        TC_PAPER,           /* 15 COLOR_BTNFACE */
        TC_DARK,            /* 16 COLOR_BTNSHADOW */
        TC_MENU_DISABLED,   /* 17 COLOR_GRAYTEXT */
        TC_BUTTON_TEXT,     /* 18 COLOR_BTNTEXT */
        TC_TITLE_TEXT,      /* 19 COLOR_INACTIVECAPTIONTEXT */
        TC_LIGHT,           /* 20 COLOR_BTNHIGHLIGHT */
        TC_SHADOW,          /* 21 COLOR_3DDKSHADOW */
        TC_LIGHT,           /* 22 COLOR_3DLIGHT */
        TC_MENU_TEXT,       /* 23 COLOR_INFOTEXT */
        TC_MENU,            /* 24 COLOR_INFOBK */
        -1,                 /* 25 (none) */
        TC_ACCENT,          /* 26 COLOR_HOTLIGHT */
        TC_TITLE_ACTIVE,    /* 27 COLOR_GRADIENTACTIVECAPTION */
        TC_TITLE_INACTIVE,  /* 28 COLOR_GRADIENTINACTIVECAPTION */
        TC_SELECTION,       /* 29 COLOR_MENUHILIGHT */
        TC_BAR,             /* 30 COLOR_MENUBAR */
    };
    const struct theme *t = look();
    int k = index >= 0 && index < 31 ? tok[index] : -1;
    if (!t || k < 0)
        return 0xC0C0C0;
    return (uint32_t)t->color[k].r << 16 | (uint32_t)t->color[k].g << 8 | t->color[k].b;
}
