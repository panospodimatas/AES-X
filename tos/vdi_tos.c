/* AESXCL on Atari TOS (A12): the VDI between AESXCL (and GemX's theme and editor) and the Atari's (tos/include/vdi.h):
 *  - pens: the screen's own (its colours as they are: under XaAES they are every program's, so none is changed
 *    here) and the rest -- GemX's theme's from 200 (THEME_SLOT), AESXCL's from 160 (ax_rgb_pen) -- each a colour
 *    kept here, drawn in the screen's pen nearest to it;
 *  - text: UTF-8 in, the Atari's character set out (GemX's codepages.h's atari_st_high), a character it has not '?';
 *  - vqt_xname: a font's name, as its family.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define TOS_VDI_SELF
#include <stdint.h>
#include <string.h>
#include "vdi.h"
#include <mint/cookie.h>
#include "codepages.h"
#include "theme.h"

#define PENS    512

static short g_real = 16;                   /* the screen's pens */
static short g_rgb[PENS][3];                /* each pen's colour, GEM's 0..1000 */
static short g_near[PENS];                  /* its nearest of the screen's; -1 not known yet */

void tos_vdi_open(short handle)
{
    short out[57];
    vq_extnd(handle, 0, out);
    g_real = out[13] > 0 && out[13] < PENS ? out[13] : 16;
    if (g_real > 256)                       /* (a true-colour screen: its first 256 pens as they are) */
        g_real = 256;
    for (int i = 0; i < PENS; i++) {
        g_near[i] = -1;
        if (i < g_real) {
            short rgb[3];
            vq_color(handle, (short)i, 1, rgb);
            memcpy(g_rgb[i], rgb, sizeof(rgb));
            g_near[i] = (short)i;
        } else {
            g_rgb[i][0] = g_rgb[i][1] = g_rgb[i][2] = 0;
        }
    }
}

static short nearest(const short *rgb)
{
    long best = -1;
    short pen = 1;
    for (short i = 0; i < g_real; i++) {
        long dr = rgb[0] - g_rgb[i][0], dg = rgb[1] - g_rgb[i][1], db = rgb[2] - g_rgb[i][2];
        long d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
        if (best < 0 || d < best)
            best = d, pen = i;
    }
    return pen;
}

/* a colour's nearest pen of the screen's (0..255 each), and the screen's pens */
short tos_rgb_pen(int r, int g, int b)
{
    short rgb[3] = { (short)(r * 1000 / 255), (short)(g * 1000 / 255), (short)(b * 1000 / 255) };
    return nearest(rgb);
}

int tos_real_pens(void)
{
    return g_real;
}

static short near_pen(short handle, short pen)
{
    (void)handle;
    if (pen < 0 || pen >= PENS)
        return 1;
    if (pen < g_real)
        return pen;
    if (g_near[pen] < 0)
        g_near[pen] = nearest(g_rgb[pen]);
    return g_near[pen];
}

/* the same for a line or a text: with 2 or 4 colours black, but for a colour nearly white itself */
short tos_ink(short handle, short pen)
{
    short p = near_pen(handle, pen);
    if (g_real > 4 || pen < g_real || pen >= PENS)
        return p;
    const short *c = g_rgb[pen], *n = g_rgb[p];
    if (n[0] < 900 || n[1] < 900 || n[2] < 900 || c[0] * 3L + c[1] * 6L + c[2] >= 9000)
        return p;
    const short black[3] = { 0, 0, 0 };
    return nearest(black);
}

/* the theme's colours of lines: frames, rules, a scroll bar's thumb.  Greys, which with 2 or 4 colours (an ST's high
 * and medium) are nearest to white and would not be seen: black there */
static int of_line(short pen)
{
    switch (pen - THEME_SLOT_BASE) {
    case TC_BAR_RULE: case TC_MENU_SEPARATOR: case TC_MENU_FRAME: case TC_WINDOW_FRAME: case TC_BUTTON_FRAME:
    case TC_SCROLL_THUMB: case TC_SCROLL_LINE: case TC_DIALOG_FRAME: case TC_DARK: case TC_FM_LINE:
        return 1;
    }
    return 0;
}

short tos_pen(short handle, short pen)
{
    return g_real <= 4 && of_line(pen) ? tos_ink(handle, pen) : near_pen(handle, pen);
}

void tos_vs_color(short handle, short pen, const short *rgb)
{
    (void)handle;
    if (pen < g_real || pen >= PENS || !rgb)     /* (the screen's own pens: left as they are) */
        return;
    memcpy(g_rgb[pen], rgb, sizeof(g_rgb[pen]));
    g_near[pen] = -1;
}

short tos_vq_color(short handle, short pen, short flag, short *rgb)
{
    if (pen < g_real)
        return vq_color(handle, pen, flag, rgb);
    if (pen >= PENS)
        return -1;
    memcpy(rgb, flag ? g_rgb[tos_pen(handle, pen)] : g_rgb[pen], sizeof(g_rgb[pen]));
    return pen;
}

/* ---- text ----------------------------------------------------------------------------------------------------- */

unsigned tos_atari_unicode(unsigned char c)
{
    return c < 0x80 ? c : atari_st_high[c - 0x80];
}

static unsigned char atari_of(unsigned u)
{
    if (u < 0x80)
        return (unsigned char)u;
    for (int i = 0; i < 128; i++)
        if (atari_st_high[i] == u)
            return (unsigned char)(0x80 + i);
    return '?';
}

unsigned char tos_atari_char(unsigned u)    /* (inject_tos.c's type:) its code, 0 none */
{
    unsigned char c = atari_of(u);
    return c == '?' && u != '?' ? 0 : c;
}

char *tos_atari_text(const char *s, char *out, int room)
{
    int n = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p && n < room - 1) {
        unsigned u = *p++;
        if (u >= 0xC0) {                    /* a UTF-8 sequence's lead */
            int more = u >= 0xF0 ? 3 : u >= 0xE0 ? 2 : 1;
            u &= 0x3F >> more;
            while (more-- && (*p & 0xC0) == 0x80)
                u = u << 6 | (*p++ & 0x3F);
        } else if (u >= 0x80) {
            u = '?';                        /* (a byte out of place) */
        }
        out[n++] = (char)atari_of(u);
    }
    out[n] = 0;
    return out;
}

static int ascii(const char *s)
{
    for (; *s; s++)
        if ((unsigned char)*s >= 0x80)
            return 0;
    return 1;
}

void tos_v_gtext(short handle, short x, short y, const char *s)
{
    if (!s || ascii(s)) {
        v_gtext(handle, x, y, s ? s : "");
        return;
    }
    char buf[1024];
    v_gtext(handle, x, y, tos_atari_text(s, buf, (int)sizeof(buf)));
}

void tos_vqt_extent(short handle, const char *s, short *pts)
{
    if (!s || ascii(s)) {
        vqt_extent(handle, s ? s : "", pts);
        return;
    }
    char buf[1024];
    vqt_extent(handle, tos_atari_text(s, buf, (int)sizeof(buf)), pts);
}

/* vst_load_fonts without a GDOS (NVDI's, SpeedoGDOS's, fVDI's: their cookies): none -- EmuTOS's own would
 * byte-swap its ROM's system fonts, in the ROM: a bus error (and vq_gdos is no help there: it is not -2) */
short tos_vst_load_fonts(short handle, short select)
{
    long v;
    if (Getcookie(0x4E564449L, &v) != C_FOUND && Getcookie(0x46534D43L, &v) != C_FOUND &&
        Getcookie(0x66564449L, &v) != C_FOUND)
        return 0;
    return vst_load_fonts(handle, select);
}

short vqt_xname(short handle, short element, char *family, char *style, short *weight, short *width,
                short *italic, short *mono)
{
    char name[34] = "";
    short id = vqt_name(handle, element, name);
    int n = 32;
    while (n > 0 && (name[n - 1] == ' ' || name[n - 1] == 0))
        name[--n] = 0;
    if (family)
        strcpy(family, name);
    if (style)
        style[0] = 0;
    if (weight)
        *weight = 400;
    if (width)
        *width = 100;
    if (italic)
        *italic = 0;
    if (mono)
        *mono = 1;
    return id;
}

/* a size in AESXCL's points (96 dots an inch) as the VDI's: without a GDOS its system fonts' -- 8 points the 6x6,
 * 9 the 8x8, 10 the 8x16, the one nearest in pixels, and from 24 pixels up the 8x16 doubled and more (the VDI's
 * scaling) -- as the canvas's text has them (ax_text_tos.c) */
short tos_vst_point(short handle, short points, short *cw, short *ch, short *bw, short *bh)
{
    long v;
    if (Getcookie(0x4E564449L, &v) != C_FOUND && Getcookie(0x46534D43L, &v) != C_FOUND &&
        Getcookie(0x66564449L, &v) != C_FOUND) {
        int px = (points * 96 + 36) / 72;
        points = (short)(px <= 7 ? 8 : px <= 11 ? 9 : px < 24 ? 10 : 10 * ((px + 8) / 16));
    }
    return vst_point(handle, points, cw, ch, bw, bh);
}
