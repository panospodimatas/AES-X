/* AESVCL (A1b): Windows's fonts for the VDI's text.  See gdi_text.h.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The system font is GNU Unifont (fonts\UNIFONT.OTF beside the program), added for this process alone
 * (AddFontResourceEx, FR_PRIVATE); the others are the TrueType and OpenType families Windows lists.  A font is
 * a GDI font of the family at an em of so many pixels (a negative lfHeight), bold and italic by GDI, rotated
 * by its escapement.  Text is drawn with ExtTextOutW at the baseline; inverting (XOR) and outlined text go
 * through a path. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gdi_text.h"

struct family {
    wchar_t name[LF_FACESIZE];
    char utf8[LF_FACESIZE * 3];
    int mono;
    double ascent_ratio;                    /* 0 until asked */
};

struct gt_font {
    int family, bold, italic, rotation, aa;
    double em;
    HFONT font;
    TEXTMETRICW tm;
    double ascent, descent;                 /* the hhea table's, as FreeType and cairo give them */
    struct gt_font *next;
};

static struct family *fam;
static int nfam, capfam;
static HDC mdc;                             /* measuring */
static struct gt_font *cache;
static int ncache;

static void add_family(const wchar_t *name, int mono)
{
    for (int i = 0; i < nfam; i++)
        if (!wcscmp(fam[i].name, name))
            return;
    if (nfam == capfam) {
        capfam = capfam ? capfam * 2 : 64;
        fam = realloc(fam, (size_t)capfam * sizeof(*fam));
    }
    struct family *f = &fam[nfam++];
    memset(f, 0, sizeof(*f));
    wcsncpy(f->name, name, LF_FACESIZE - 1);
    WideCharToMultiByte(CP_UTF8, 0, name, -1, f->utf8, sizeof(f->utf8), NULL, NULL);
    f->mono = mono;
}

static int CALLBACK enum_cb(const LOGFONTW *lf, const TEXTMETRICW *tm, DWORD type, LPARAM lp)
{
    (void)tm;
    (void)lp;
    if (!(type & TRUETYPE_FONTTYPE) || lf->lfFaceName[0] == L'@')
        return 1;                           /* outline fonts only; no vertical ones */
    add_family(lf->lfFaceName, (lf->lfPitchAndFamily & 3) == FIXED_PITCH);
    return 1;
}

static int by_name(const void *a, const void *b)
{
    return _wcsicmp(((const struct family *)a)->name, ((const struct family *)b)->name);
}

int gt_init(const char *font_dir)
{
    if (mdc)
        return nfam;
    mdc = CreateCompatibleDC(NULL);
    wchar_t dir[MAX_PATH], path[MAX_PATH];
    if (font_dir) {
        MultiByteToWideChar(CP_UTF8, 0, font_dir, -1, dir, MAX_PATH);
    } else {                                /* the program's folder's fonts\ */
        GetModuleFileNameW(NULL, dir, MAX_PATH);
        wchar_t *s = wcsrchr(dir, L'\\');
        if (s)
            s[1] = 0;
        wcscat(dir, L"fonts\\");
    }
    swprintf(path, MAX_PATH, L"%lsUNIFONT.OTF", dir);
    AddFontResourceExW(path, FR_PRIVATE, 0);
    add_family(L"Unifont", 1);              /* font 1, the system font */
    LOGFONTW lf;
    memset(&lf, 0, sizeof(lf));
    lf.lfCharSet = DEFAULT_CHARSET;
    int first = nfam;
    EnumFontFamiliesExW(mdc, &lf, (FONTENUMPROCW)enum_cb, 0, 0);
    /* Unifont again among Windows's (it was added privately): once is enough */
    for (int i = first; i < nfam; i++)
        if (!wcscmp(fam[i].name, L"Unifont")) {
            memmove(&fam[i], &fam[i + 1], (size_t)(nfam - i - 1) * sizeof(*fam));
            nfam--;
            break;
        }
    qsort(fam + first, (size_t)(nfam - first), sizeof(*fam), by_name);
    return nfam;
}

int gt_family_count(void) { return nfam; }
const char *gt_family_name(int i) { return i >= 0 && i < nfam ? fam[i].utf8 : ""; }
int gt_family_mono(int i) { return i >= 0 && i < nfam ? fam[i].mono : 0; }

double gt_ascent_ratio(int family)
{
    if (family < 0 || family >= nfam)
        return 1;
    struct family *f = &fam[family];
    if (f->ascent_ratio > 0)
        return f->ascent_ratio;
    LOGFONTW lf;
    memset(&lf, 0, sizeof(lf));
    lf.lfHeight = -2048;
    wcscpy(lf.lfFaceName, f->name);
    HFONT h = CreateFontIndirectW(&lf), o = SelectObject(mdc, h);
    OUTLINETEXTMETRICW otm;
    otm.otmSize = sizeof(otm);
    /* the hhea ascender (GDI's "Mac" ascent), as FreeType's face->ascender: GemX's vst_height sums */
    f->ascent_ratio = GetOutlineTextMetricsW(mdc, sizeof(otm), &otm) && otm.otmEMSquare
                          ? (double)otm.otmMacAscent / otm.otmEMSquare : 0.8;
    if (f->ascent_ratio <= 0)
        f->ascent_ratio = 0.8;
    SelectObject(mdc, o);
    DeleteObject(h);
    return f->ascent_ratio;
}

gt_font *gt_open(int family, double em, int bold, int italic, int rotation, int aa)
{
    if (family < 0 || family >= nfam)
        family = 0;
    for (gt_font *f = cache; f; f = f->next)
        if (f->family == family && f->em == em && f->bold == bold && f->italic == italic &&
            f->rotation == rotation && f->aa == aa)
            return f;
    if (ncache >= 64) {                     /* the oldest let go */
        gt_font **pp = &cache;
        while ((*pp)->next)
            pp = &(*pp)->next;
        DeleteObject((*pp)->font);
        free(*pp);
        *pp = NULL;
        ncache--;
    }
    gt_font *f = calloc(1, sizeof(*f));
    f->family = family, f->em = em, f->bold = bold, f->italic = italic, f->rotation = rotation, f->aa = aa;
    LOGFONTW lf;
    memset(&lf, 0, sizeof(lf));
    lf.lfHeight = -(LONG)lround(em);
    lf.lfWeight = bold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = (BYTE)(italic != 0);
    lf.lfEscapement = lf.lfOrientation = rotation;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfOutPrecision = OUT_TT_ONLY_PRECIS;
    lf.lfQuality = aa ? CLEARTYPE_QUALITY : NONANTIALIASED_QUALITY;   /* Windows's own text, ClearType */
    wcscpy(lf.lfFaceName, fam[family].name);
    f->font = CreateFontIndirectW(&lf);
    HFONT o = SelectObject(mdc, f->font);
    GetTextMetricsW(mdc, &f->tm);
    OUTLINETEXTMETRICW otm;
    otm.otmSize = sizeof(otm);
    if (GetOutlineTextMetricsW(mdc, sizeof(otm), &otm) && otm.otmMacAscent > 0) {
        f->ascent = otm.otmMacAscent;       /* the hhea's: the cell as cairo's font extents give it */
        f->descent = -otm.otmMacDescent;
    } else {
        f->ascent = f->tm.tmAscent;
        f->descent = f->tm.tmDescent;
    }
    SelectObject(mdc, o);
    f->next = cache;
    cache = f;
    ncache++;
    return f;
}

void gt_metrics(gt_font *f, double *ascent, double *descent, double *max_advance)
{
    *ascent = f->ascent;
    *descent = f->descent;
    *max_advance = f->tm.tmMaxCharWidth;
}

double gt_advance(gt_font *f, const unsigned short *s, int n)
{
    if (n <= 0)
        return 0;
    HFONT o = SelectObject(mdc, f->font);
    SIZE sz = { 0, 0 };
    GetTextExtentPoint32W(mdc, (const wchar_t *)s, n, &sz);
    SelectObject(mdc, o);
    return sz.cx;
}

int gt_has(gt_font *f, unsigned cp)
{
    if (cp < 0x20 || cp > 0xFFFF)
        return 1;
    wchar_t c = (wchar_t)cp;
    WORD g = 0xFFFF;
    HFONT o = SelectObject(mdc, f->font);
    GetGlyphIndicesW(mdc, &c, 1, &g, GGI_MARK_NONEXISTING_GLYPHS);
    SelectObject(mdc, o);
    return g != 0xFFFF;
}

void gt_char(gt_font *f, unsigned cp, double *advance, double *bearing_x, double *width, double *y_bearing)
{
    HFONT o = SelectObject(mdc, f->font);
    GLYPHMETRICS gm;
    MAT2 m = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } };
    memset(&gm, 0, sizeof(gm));
    if (GetGlyphOutlineW(mdc, cp, GGO_METRICS, &gm, 0, NULL, &m) != GDI_ERROR) {
        *advance = gm.gmCellIncX;
        *bearing_x = gm.gmptGlyphOrigin.x;
        *width = gm.gmBlackBoxX;
        *y_bearing = -gm.gmptGlyphOrigin.y;
    } else {
        *advance = *bearing_x = *width = *y_bearing = 0;
    }
    SelectObject(mdc, o);
}

void gt_draw(void *hdc, gt_font *f, double x, double y, const unsigned short *s, int n, unsigned rgb, int mode,
             int outline)
{
    HDC dc = hdc;
    HFONT o = SelectObject(dc, f->font);
    UINT align = SetTextAlign(dc, TA_BASELINE | TA_LEFT | TA_NOUPDATECP);
    int bk = SetBkMode(dc, TRANSPARENT);
    COLORREF c = RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255);
    int ix = (int)lround(x), iy = (int)lround(y);
    if (mode == 1 || outline) {             /* the glyphs as a path: inverted, or their outline */
        BeginPath(dc);
        ExtTextOutW(dc, ix, iy, 0, NULL, (const wchar_t *)s, (UINT)n, NULL);
        EndPath(dc);
        if (outline) {
            HPEN pen = CreatePen(PS_SOLID, 1, c), op = SelectObject(dc, pen);
            int rop = SetROP2(dc, mode == 1 ? R2_NOT : R2_COPYPEN);
            StrokePath(dc);
            SetROP2(dc, rop);
            SelectObject(dc, op);
            DeleteObject(pen);
        } else {
            HRGN r = PathToRegion(dc);
            if (r) {
                InvertRgn(dc, r);
                DeleteObject(r);
            }
        }
    } else {
        COLORREF tc = SetTextColor(dc, c);
        ExtTextOutW(dc, ix, iy, 0, NULL, (const wchar_t *)s, (UINT)n, NULL);
        SetTextColor(dc, tc);
    }
    SetBkMode(dc, bk);
    SetTextAlign(dc, align);
    SelectObject(dc, o);
}
