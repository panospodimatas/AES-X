/* AESXCL (A6a): a canvas's text on Windows -- GDI's fonts, the text drawn white on black (a dark one black on white:
 * GDI's strokes are thicker in white) in a 32-bit DIB (smoothed), its green the coverage ax_canvas.c blends the font's colour with.  Points as pixels at 96 dpi.  The last font
 * asked for is kept (wrapping text measures it word by word).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_text.h"

static HDC g_dc;
static HFONT g_font;
static char g_name[64];
static double g_points;
static int g_style;
static int g_ascent;

static wchar_t *wide(const char *s, int *n)
{
    *n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = calloc((size_t)(*n > 0 ? *n : 1), sizeof(wchar_t));
    if (*n > 0)
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, *n);
    *n = *n > 0 ? *n - 1 : 0;
    return w;
}

/* style: AX_FSBOLD 1, AX_FSITALIC 2, AX_FSUNDERLINE 4, AX_FSSTRIKEOUT 8 */
static HDC font_dc(const char *name, double points, int style)
{
    if (!g_dc)
        g_dc = CreateCompatibleDC(NULL);
    if (points <= 0)
        points = 9;
    if (!name || !*name)
        name = "Segoe UI";
    if (g_font && points == g_points && style == g_style && strcmp(name, g_name) == 0)
        return g_dc;
    if (g_font) {
        SelectObject(g_dc, GetStockObject(SYSTEM_FONT));
        DeleteObject(g_font);
    }
    int n;
    wchar_t *face = wide(name, &n);
    g_font = CreateFontW(-(int)(points * 96.0 / 72.0 + .5), 0, 0, 0, (style & 1) ? FW_BOLD : FW_NORMAL, (style & 2) != 0,
                         (style & 4) != 0, (style & 8) != 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                         ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
    free(face);
    SelectObject(g_dc, g_font);
    TEXTMETRICW tm;
    GetTextMetricsW(g_dc, &tm);
    g_ascent = tm.tmAscent;
    snprintf(g_name, sizeof(g_name), "%s", name);
    g_points = points, g_style = style;
    return g_dc;
}

void ax_text_extent(const char *font, double points, int style, const char *text, int *w, int *h, int *ascent)
{
    HDC dc = font_dc(font, points, style);
    int n;
    wchar_t *t = wide(text ? text : "", &n);
    SIZE s = { 0, 0 };
    if (n > 0)
        GetTextExtentPoint32W(dc, t, n, &s);
    else {
        TEXTMETRICW tm;
        GetTextMetricsW(dc, &tm);
        s.cy = tm.tmHeight;
    }
    free(t);
    *w = s.cx, *h = s.cy;
    if (ascent)
        *ascent = g_ascent;
}

unsigned char *ax_text_coverage(const char *font, double points, int style, const char *text, int *w, int *h)
{
    int dark = (style & AX_TEXTDARK) != 0;
    style &= ~AX_TEXTDARK;
    ax_text_extent(font, points, style, text, w, h, NULL);
    if (*w <= 0 || *h <= 0)
        return NULL;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = *w, bi.bmiHeader.biHeight = -*h;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HDC dc = font_dc(font, points, style);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp)
        return NULL;
    HGDIOBJ old = SelectObject(dc, bmp);
    memset(bits, dark ? 255 : 0, (size_t)*w * (size_t)*h * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, dark ? RGB(0, 0, 0) : RGB(255, 255, 255));
    int n;
    wchar_t *t = wide(text, &n);
    TextOutW(dc, 0, 0, t, n);
    GdiFlush();
    free(t);
    unsigned char *cov = malloc((size_t)*w * (size_t)*h);
    const uint32_t *p = bits;
    for (size_t i = 0; i < (size_t)*w * (size_t)*h; i++)
        cov[i] = (unsigned char)(dark ? 255 - (p[i] >> 8 & 255) : p[i] >> 8);
    SelectObject(dc, old);
    DeleteObject(bmp);
    return cov;
}

/* (A6b) one of Windows's system colours (GetSysColor's COLOR_ number) as 0xRRGGBB: those AESXCL has no name of
 * its own for (clInfoBk, clMenu, clAppWorkSpace ...) */
uint32_t ax_sys_color(int index)
{
    COLORREF c = GetSysColor(index);
    return (uint32_t)GetRValue(c) << 16 | (uint32_t)GetGValue(c) << 8 | GetBValue(c);
}
