/*
 * gx (AES Everywhere A5d): a canvas's text on Windows -- GDI's fonts, the text drawn white on black in a 32-bit DIB
 * (smoothed), its green the coverage gxcanvas.c blends the font's colour with.  Points as pixels at 96 dpi.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static wchar_t *i_wide(const char *s, int *n)
{
    *n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = calloc((size_t)(*n > 0 ? *n : 1), sizeof(wchar_t));
    if (*n > 0)
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, *n);
    *n = *n > 0 ? *n - 1 : 0;
    return w;
}

/* style: 1 bold, 2 italic, 4 underline, 8 strike out */
static HFONT i_font(const char *name, double points, int style)
{
    int n;
    wchar_t *face = i_wide(name != NULL && *name ? name : "Segoe UI", &n);
    HFONT f = CreateFontW(-(int)(points * 96.0 / 72.0 + .5), 0, 0, 0, (style & 1) ? FW_BOLD : FW_NORMAL, (style & 2) != 0,
                          (style & 4) != 0, (style & 8) != 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
    free(face);
    return f;
}

int gx_text_extent(const char *font, double points, int style, const char *text, int *w, int *h)
{
    HDC dc = CreateCompatibleDC(NULL);
    HFONT f = i_font(font, points > 0 ? points : 9, style), old = SelectObject(dc, f);
    int n;
    wchar_t *t = i_wide(text, &n);
    SIZE s = {0, 0};
    GetTextExtentPoint32W(dc, t, n, &s);
    free(t);
    SelectObject(dc, old);
    DeleteObject(f);
    DeleteDC(dc);
    *w = s.cx, *h = s.cy;
    return 1;
}

unsigned char *gx_text_render(const char *font, double points, int style, const char *text, int *w, int *h)
{
    gx_text_extent(font, points, style, text, w, h);
    if (*w <= 0 || *h <= 0)
        return NULL;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = *w, bi.bmiHeader.biHeight = -*h;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (bmp == NULL)
    {
        DeleteDC(dc);
        return NULL;
    }
    HGDIOBJ oldb = SelectObject(dc, bmp);
    HFONT f = i_font(font, points > 0 ? points : 9, style), oldf = SelectObject(dc, f);
    memset(bits, 0, (size_t)*w * (size_t)*h * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    int n;
    wchar_t *t = i_wide(text, &n);
    TextOutW(dc, 0, 0, t, n);
    GdiFlush();
    free(t);
    unsigned char *cov = malloc((size_t)*w * (size_t)*h);
    const uint32_t *p = bits;
    for (size_t i = 0; i < (size_t)*w * (size_t)*h; i++)
        cov[i] = (unsigned char)(p[i] >> 8);
    SelectObject(dc, oldf);
    DeleteObject(f);
    SelectObject(dc, oldb);
    DeleteObject(bmp);
    DeleteDC(dc);
    return cov;
}
