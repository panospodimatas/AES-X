/* AESXCL on Atari TOS (A12): the system's text for canvases (ax_text.h) -- GemX's is FreeType's (ax_text_gemx.c),
 * an Atari's the system font's bitmaps: Line-A's three (6x6, 8x8, 8x16), the one nearest the size asked, made larger
 * by whole steps past 16 pixels; bold as the VDI makes it (each pixel one to the right too).  UTF-8 in, the Atari's
 * characters (tos_atari_text).  The system's colours: the theme's (GemX's), as on GemX.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <mint/linea.h>
#include "ax_int.h"
#include "ax_text.h"
#include "look.h"

char *tos_atari_text(const char *utf8, char *out, int room);

static const __FONT *font_for(double points, int *scale)
{
    static int inited;
    if (!inited) {
        linea0();
        inited = 1;
    }
    int px = (int)(points * 96.0 / 72.0 + 0.5);     /* (AESXCL's points are at 96 dpi) */
    const __FONT *f = __fonts[2];                   /* 8x16 */
    *scale = 1;
    if (px <= 7 && __fonts[0])
        f = __fonts[0];
    else if (px <= 11 && __fonts[1])
        f = __fonts[1];
    else if (px >= 24)
        *scale = (px + 8) / 16;
    return f;
}

/* (B14a) TCodeEdit's 8x8 (ax_code_soft.inc): Line-A's 8x8 system font's bitmap, character c's 8 pixels at byte c
 * of each of its 8 rows, *stride bytes a row; NULL if this TOS has none of that shape */
const unsigned char *tos_font8x8(int *stride)
{
    int s;
    const __FONT *f = font_for(7.0, &s);
    f = __fonts[1];
    if (!f || f->form_height != 8 || f->first_ade != 0 || f->form_width < 256)
        return NULL;
    *stride = f->form_width;
    return (const unsigned char *)f->dat_table;
}

static int char_w(const __FONT *f, unsigned char c)
{
    if (c < f->first_ade || c > f->last_ade)
        c = (unsigned char)(f->first_ade <= '?' && '?' <= f->last_ade ? '?' : f->first_ade);
    int k = c - f->first_ade;
    return f->off_table[k + 1] - f->off_table[k];
}

void ax_text_extent(const char *font, double points, int style, const char *text, int *w, int *h, int *ascent)
{
    (void)font;
    int s;
    const __FONT *f = font_for(points > 0 ? points : 9, &s);
    char buf[1024];
    tos_atari_text(text ? text : "", buf, (int)sizeof(buf));
    int width = 0;
    for (const unsigned char *p = (const unsigned char *)buf; *p; p++)
        width += char_w(f, *p);
    if (width && (style & AX_FSBOLD))
        width += 1;
    if (w)
        *w = width * s;
    if (h)
        *h = f->form_height * s;
    if (ascent)
        *ascent = f->top * s;
}

unsigned char *ax_text_coverage(const char *font, double points, int style, const char *text, int *w, int *h)
{
    (void)font;
    int s;
    const __FONT *f = font_for(points > 0 ? points : 9, &s);
    char buf[1024];
    tos_atari_text(text ? text : "", buf, (int)sizeof(buf));
    int width = 0, bold = (style & AX_FSBOLD) != 0;
    for (const unsigned char *p = (const unsigned char *)buf; *p; p++)
        width += char_w(f, *p);
    if (!width)
        return NULL;
    width += bold;
    int fh = f->form_height, ww = width * s, hh = fh * s;
    unsigned char *cov = calloc((size_t)ww * (size_t)hh, 1);
    if (!cov)
        return NULL;
    int x = 0;
    for (const unsigned char *p = (const unsigned char *)buf; *p; p++) {
        unsigned char c = *p;
        if (c < f->first_ade || c > f->last_ade)
            c = '?';
        int k = c - f->first_ade, x0 = f->off_table[k], cw = f->off_table[k + 1] - x0;
        for (int row = 0; row < fh; row++) {
            const unsigned char *line = (const unsigned char *)f->dat_table + (size_t)row * (size_t)f->form_width;
            for (int i = 0; i < cw; i++) {
                int bit = x0 + i;
                if (!(line[bit >> 3] & (0x80 >> (bit & 7))))
                    continue;
                for (int b = 0; b <= bold; b++)
                    for (int dy = 0; dy < s; dy++)
                        for (int dx = 0; dx < s; dx++) {
                            int px = (x + i + b) * s + dx, py = row * s + dy;
                            if (px < ww)
                                cov[(size_t)py * (size_t)ww + (size_t)px] = 255;
                        }
            }
        }
        if (style & AX_FSUNDERLINE) {
            size_t row = (size_t)((f->top + 1) * s < hh ? (f->top + 1) * s : hh - 1) * (size_t)ww;
            for (int i = 0; i < cw * s; i++)
                cov[row + (size_t)(x * s + i)] = 255;
        }
        x += cw;
    }
    *w = ww, *h = hh;
    return cov;
}

uint32_t ax_sys_color(int index)
{
    static const signed char tok[31] = {
        TC_SCROLL_TROUGH, TC_DESKTOP, TC_TITLE_ACTIVE, TC_TITLE_INACTIVE, TC_MENU, TC_WINDOW, TC_WINDOW_FRAME,
        TC_MENU_TEXT, TC_INK, TC_TITLE_TEXT, TC_WINDOW_FRAME, TC_WINDOW_FRAME, TC_SCREEN, TC_SELECTED,
        TC_SELECTED_TEXT, TC_PAPER, TC_DARK, TC_MENU_DISABLED, TC_BUTTON_TEXT, TC_TITLE_TEXT, TC_LIGHT, TC_SHADOW,
        TC_LIGHT, TC_MENU_TEXT, TC_MENU, -1, TC_ACCENT, TC_TITLE_ACTIVE, TC_TITLE_INACTIVE, TC_SELECTION, TC_BAR,
    };   /* (Windows's COLOR_ numbers, as ax_text_gemx.c's) */
    const struct theme *t = look();
    int k = index >= 0 && index < 31 ? tok[index] : -1;
    if (!t || k < 0)
        return 0xC0C0C0;
    return (uint32_t)t->color[k].r << 16 | (uint32_t)t->color[k].g << 8 | t->color[k].b;
}
