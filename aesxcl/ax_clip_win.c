/* AESXCL (A6c): the clipboard on Windows -- text as CF_UNICODETEXT; pictures as CF_DIBV5 (32 bits, with their alpha)
 * and PNG (the format other programs paste pictures with transparency from), read back from PNG first, then from a
 * DIB (24 or 32 bits).  The AES's scrap (SCRAP.TXT) follows the clipboard's text by itself (aes_win.c).  On GemX the
 * same calls are the AES's scrap (A7).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"

static UINT png_format(void)
{
    static UINT f;
    if (!f)
        f = RegisterClipboardFormatW(L"PNG");
    return f;
}

static int open_clip(void)
{
    for (int i = 0; i < 10; i++) {          /* (another program may have it a moment) */
        if (OpenClipboard(NULL))
            return 1;
        Sleep(10);
    }
    return 0;
}

int ax_clipboard_has(int format)
{
    int has = 0;
    if (format & AX_CFTEXT)
        has |= IsClipboardFormatAvailable(CF_UNICODETEXT) || IsClipboardFormatAvailable(CF_TEXT);
    if (format & AX_CFPICTURE)
        has |= IsClipboardFormatAvailable(CF_DIB) || IsClipboardFormatAvailable(CF_DIBV5) ||
               IsClipboardFormatAvailable(png_format());
    return has;
}

char *ax_clipboard_text(void)
{
    char *s = NULL;
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !open_clip())
        return NULL;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    const wchar_t *w = h ? GlobalLock(h) : NULL;
    if (w) {
        int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
        s = malloc((size_t)(n > 0 ? n : 1));
        if (s) {
            WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
            /* (Windows's line ends as the program's: \n) */
            char *o = s;
            for (const char *p = s; *p; p++)
                if (!(*p == '\r' && p[1] == '\n'))
                    *o++ = *p;
            *o = '\0';
        }
        GlobalUnlock(h);
    }
    CloseClipboard();
    return s;
}

int ax_clipboard_set_text(const char *utf8)
{
    if (!utf8)
        utf8 = "";
    /* \n as Windows's \r\n */
    size_t n = strlen(utf8), lf = 0;
    for (size_t i = 0; i < n; i++)
        lf += utf8[i] == '\n' && (i == 0 || utf8[i - 1] != '\r');
    char *t = malloc(n + lf + 1), *o = t;
    for (size_t i = 0; i < n; i++) {
        if (utf8[i] == '\n' && (i == 0 || utf8[i - 1] != '\r'))
            *o++ = '\r';
        *o++ = utf8[i];
    }
    *o = '\0';
    int wn = MultiByteToWideChar(CP_UTF8, 0, t, -1, NULL, 0);
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (size_t)(wn > 0 ? wn : 1) * sizeof(wchar_t));
    int ok = 0;
    if (g) {
        MultiByteToWideChar(CP_UTF8, 0, t, -1, GlobalLock(g), wn);
        GlobalUnlock(g);
        if (open_clip()) {
            EmptyClipboard();
            ok = SetClipboardData(CF_UNICODETEXT, g) != NULL;
            CloseClipboard();
        }
        if (!ok)
            GlobalFree(g);
    }
    free(t);
    return ok;
}

void ax_clipboard_clear(void)
{
    if (open_clip()) {
        EmptyClipboard();
        CloseClipboard();
    }
}

/* ---- pictures ------------------------------------------------------------------------------------------------ */

/* a PNG of the picture, its bytes (malloc'd): stored, not compressed (ax_cv_save's writer, through a file) */
static unsigned char *png_of(const uint32_t *argb, int w, int h, size_t *n)
{
    wchar_t dir[MAX_PATH], file[MAX_PATH];
    char path[MAX_PATH * 3];
    GetTempPathW(MAX_PATH, dir);
    if (!GetTempFileNameW(dir, L"axc", 0, file))
        return NULL;
    WideCharToMultiByte(CP_UTF8, 0, file, -1, path, sizeof(path), NULL, NULL);
    AxCanvas *cv = ax_cv_new(w, h);
    int cw, ch;
    memcpy(ax_cv_pixels(cv, &cw, &ch), argb, sizeof(uint32_t) * (size_t)w * (size_t)h);
    unsigned char *b = NULL;
    if (ax_cv_save(cv, path)) {
        HANDLE f = CreateFileW(file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            DWORD size = GetFileSize(f, NULL), got = 0;
            b = malloc(size ? size : 1);
            if (b && ReadFile(f, b, size, &got, NULL) && got == size)
                *n = size;
            else
                free(b), b = NULL;
            CloseHandle(f);
        }
    }
    ax_cv_free(cv);
    DeleteFileW(file);
    return b;
}

int ax_clipboard_set_picture(const uint32_t *argb, int w, int h)
{
    if (!argb || w <= 0 || h <= 0)
        return 0;
    size_t px = (size_t)w * (size_t)h * 4;
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPV5HEADER) + px);
    if (!g)
        return 0;
    BITMAPV5HEADER *bh = GlobalLock(g);
    memset(bh, 0, sizeof(*bh));
    bh->bV5Size = sizeof(*bh);
    bh->bV5Width = w, bh->bV5Height = h;    /* (bottom-up, as programs expect) */
    bh->bV5Planes = 1, bh->bV5BitCount = 32, bh->bV5Compression = BI_BITFIELDS;
    bh->bV5RedMask = 0x00FF0000, bh->bV5GreenMask = 0x0000FF00, bh->bV5BlueMask = 0x000000FF;
    bh->bV5AlphaMask = 0xFF000000;
    bh->bV5CSType = LCS_sRGB;
    bh->bV5SizeImage = (DWORD)px;
    uint32_t *d = (uint32_t *)(bh + 1);
    for (int y = 0; y < h; y++)
        memcpy(d + (size_t)(h - 1 - y) * w, argb + (size_t)y * w, (size_t)w * 4);
    GlobalUnlock(g);
    size_t pn = 0;
    unsigned char *png = png_of(argb, w, h, &pn);
    HGLOBAL gp = png ? GlobalAlloc(GMEM_MOVEABLE, pn) : NULL;
    if (gp) {
        memcpy(GlobalLock(gp), png, pn);
        GlobalUnlock(gp);
    }
    free(png);
    int ok = 0;
    if (open_clip()) {
        EmptyClipboard();
        ok = SetClipboardData(CF_DIBV5, g) != NULL;
        if (gp && !SetClipboardData(png_format(), gp))
            GlobalFree(gp);
        gp = NULL;
        CloseClipboard();
    }
    if (!ok)
        GlobalFree(g);
    if (gp)
        GlobalFree(gp);
    return ok;
}

/* a DIB's pixels as 0xAARRGGBB (24 or 32 bits; BI_RGB or BI_BITFIELDS); NULL another kind */
static uint32_t *from_dib(const BITMAPINFOHEADER *bi, size_t size, int *w, int *h)
{
    int bits = bi->biBitCount, top = bi->biHeight < 0;
    int W = bi->biWidth, H = top ? -bi->biHeight : bi->biHeight;
    if (W <= 0 || H <= 0 || (bits != 24 && bits != 32) || (bi->biCompression != BI_RGB && bi->biCompression != BI_BITFIELDS))
        return NULL;
    size_t off = bi->biSize, stride = (((size_t)W * (size_t)bits + 31) / 32) * 4;
    if (bi->biCompression == BI_BITFIELDS && bi->biSize == sizeof(BITMAPINFOHEADER))
        off += 12;                          /* (the three masks after a plain header) */
    if (off + stride * (size_t)H > size)
        return NULL;
    const unsigned char *p = (const unsigned char *)bi + off;
    uint32_t *out = malloc(sizeof(uint32_t) * (size_t)W * (size_t)H);
    int any_alpha = 0;
    for (int y = 0; y < H; y++) {
        const unsigned char *row = p + stride * (size_t)(top ? y : H - 1 - y);
        for (int x = 0; x < W; x++) {
            const unsigned char *q = row + (size_t)x * (size_t)(bits / 8);
            uint32_t a = bits == 32 ? q[3] : 255;
            any_alpha |= bits == 32 && a != 0;
            out[(size_t)y * W + x] = a << 24 | (uint32_t)q[2] << 16 | (uint32_t)q[1] << 8 | q[0];
        }
    }
    if (bits == 32 && !any_alpha)           /* (32 bits with no alpha at all: opaque) */
        for (size_t i = 0; i < (size_t)W * (size_t)H; i++)
            out[i] |= 0xFF000000u;
    *w = W, *h = H;
    return out;
}

uint32_t *ax_clipboard_picture(int *w, int *h)
{
    uint32_t *out = NULL;
    *w = *h = 0;
    if (!open_clip())
        return NULL;
    HANDLE hp = IsClipboardFormatAvailable(png_format()) ? GetClipboardData(png_format()) : NULL;
    if (hp) {
        const unsigned char *b = GlobalLock(hp);
        if (b)
            out = ax_decode_picture(b, (int)GlobalSize(hp), w, h);
        GlobalUnlock(hp);
    }
    UINT fmt = IsClipboardFormatAvailable(CF_DIBV5) ? CF_DIBV5 : CF_DIB;
    HANDLE hd = !out && IsClipboardFormatAvailable(fmt) ? GetClipboardData(fmt) : NULL;
    if (hd) {
        const BITMAPINFOHEADER *bi = GlobalLock(hd);
        if (bi)
            out = from_dib(bi, GlobalSize(hd), w, h);
        GlobalUnlock(hd);
    }
    CloseClipboard();
    return out;
}
