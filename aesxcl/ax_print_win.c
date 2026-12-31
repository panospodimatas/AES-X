/* AESXCL (A13 V6): Windows's printers (ax_print.h) -- winspool's list and settings, GDI's pages: a page's lines,
 * shapes and texts are the printer's own, a picture its pixels.  winspool.drv is loaded as it is first asked for
 * (a program that never prints does not need it, and no program's link line names it).
 * A page's pixels are square: as wide as the printer's are across (its own may be flatter: 600 x 300).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winspool.h>
#include <commdlg.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_print.h"

void *aesw_owner(void);                     /* the top AES window's (aes_win.c) */
uint32_t ax_rgb(uint32_t color);

static struct {
    HMODULE dll;
    BOOL (WINAPI *open)(LPWSTR, LPHANDLE, LPPRINTER_DEFAULTSW);
    BOOL (WINAPI *close)(HANDLE);
    LONG (WINAPI *properties)(HWND, HANDLE, LPWSTR, PDEVMODEW, PDEVMODEW, DWORD);
    BOOL (WINAPI *list)(DWORD, LPWSTR, DWORD, LPBYTE, DWORD, LPDWORD, LPDWORD);
    BOOL (WINAPI *standard)(LPWSTR, LPDWORD);
} sp;

static int spool(void)
{
    if (!sp.dll) {
        wchar_t path[MAX_PATH + 20];
        UINT n = GetSystemDirectoryW(path, MAX_PATH);
        if (!n || n >= MAX_PATH)
            return 0;
        wcscpy(path + n, L"\\winspool.drv");
        sp.dll = LoadLibraryW(path);
        if (sp.dll) {
            *(FARPROC *)&sp.open = GetProcAddress(sp.dll, "OpenPrinterW");
            *(FARPROC *)&sp.close = GetProcAddress(sp.dll, "ClosePrinter");
            *(FARPROC *)&sp.properties = GetProcAddress(sp.dll, "DocumentPropertiesW");
            *(FARPROC *)&sp.list = GetProcAddress(sp.dll, "EnumPrintersW");
            *(FARPROC *)&sp.standard = GetProcAddress(sp.dll, "GetDefaultPrinterW");
        }
    }
    return sp.dll && sp.open && sp.close && sp.properties && sp.list && sp.standard;
}

static wchar_t *wide(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = calloc((size_t)(n > 0 ? n : 1), sizeof(wchar_t));
    if (w && n > 0)
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}

static void utf8(const wchar_t *w, char *out, int n)
{
    if (!w || !WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL))
        out[0] = 0;
}

int axp_printers(AxPrinterInfo *out, int room)
{
    DWORD need = 0, n = 0, dn = 256;
    wchar_t def[256] = L"";
    if (!spool())
        return 0;
    sp.standard(def, &dn);
    sp.list(PRINTER_ENUM_LOCAL | PRINTER_ENUM_CONNECTIONS, NULL, 2, NULL, 0, &need, &n);
    BYTE *b = need ? malloc(need) : NULL;
    if (!b || !sp.list(PRINTER_ENUM_LOCAL | PRINTER_ENUM_CONNECTIONS, NULL, 2, b, need, &need, &n)) {
        free(b);
        return 0;
    }
    const PRINTER_INFO_2W *p = (const PRINTER_INFO_2W *)b;
    for (DWORD i = 0; i < n && (int)i < room; i++) {
        memset(&out[i], 0, sizeof(out[i]));
        utf8(p[i].pPrinterName, out[i].name, sizeof(out[i].name));
        utf8(p[i].pDriverName, out[i].driver, sizeof(out[i].driver));
        utf8(p[i].pPortName, out[i].port, sizeof(out[i].port));
        out[i].is_default = !wcscmp(p[i].pPrinterName, def);
    }
    free(b);
    return (int)n;
}

/* the printer's settings with s's in them (malloc'd); NULL: no such printer */
static DEVMODEW *mode_of(wchar_t *name, const AxPrintSetup *s)
{
    HANDLE h;
    DEVMODEW *m = NULL;
    if (!spool() || !sp.open(name, &h, NULL))
        return NULL;
    LONG n = sp.properties(NULL, h, name, NULL, NULL, 0);
    if (n > 0)
        m = calloc(1, (size_t)n);
    if (m && sp.properties(NULL, h, name, m, NULL, DM_OUT_BUFFER) != IDOK) {
        free(m);
        m = NULL;
    }
    if (m && s) {
        if (s->orientation)
            m->dmOrientation = (short)s->orientation, m->dmFields |= DM_ORIENTATION;
        if (s->paper == 256 && s->width > 0 && s->height > 0) {     /* (Windows's are upright) */
            m->dmPaperSize = 256;
            m->dmPaperWidth = (short)(s->orientation == 2 ? s->height : s->width);
            m->dmPaperLength = (short)(s->orientation == 2 ? s->width : s->height);
            m->dmFields |= DM_PAPERSIZE | DM_PAPERWIDTH | DM_PAPERLENGTH;
        } else if (s->paper) {
            m->dmPaperSize = (short)s->paper;
            m->dmFields = (m->dmFields | DM_PAPERSIZE) & ~(DWORD)(DM_PAPERWIDTH | DM_PAPERLENGTH);
        }
        if (s->copies)
            m->dmCopies = (short)s->copies, m->dmFields |= DM_COPIES;
        if (s->color)
            m->dmColor = (short)s->color, m->dmFields |= DM_COLOR;
        if (s->duplex)
            m->dmDuplex = (short)s->duplex, m->dmFields |= DM_DUPLEX;
        if (s->bin)
            m->dmDefaultSource = (short)s->bin, m->dmFields |= DM_DEFAULTSOURCE;
        if (s->quality)
            m->dmPrintQuality = (short)s->quality, m->dmYResolution = 0, m->dmFields = (m->dmFields | DM_PRINTQUALITY) & ~(DWORD)DM_YRESOLUTION;
        sp.properties(NULL, h, name, m, m, DM_IN_BUFFER | DM_OUT_BUFFER);   /* (what the driver has of it) */
    }
    sp.close(h);
    return m;
}

static void setup_of(HDC dc, const DEVMODEW *m, AxPrintSetup *s)
{
    int dx = GetDeviceCaps(dc, LOGPIXELSX), dy = GetDeviceCaps(dc, LOGPIXELSY);
    dx = dx > 0 ? dx : 600, dy = dy > 0 ? dy : dx;
    s->dpi = dx;
    s->page_w = GetDeviceCaps(dc, HORZRES), s->page_h = MulDiv(GetDeviceCaps(dc, VERTRES), dx, dy);
    s->off_x = GetDeviceCaps(dc, PHYSICALOFFSETX), s->off_y = MulDiv(GetDeviceCaps(dc, PHYSICALOFFSETY), dx, dy);
    s->width = MulDiv(GetDeviceCaps(dc, PHYSICALWIDTH), 254, dx), s->height = MulDiv(GetDeviceCaps(dc, PHYSICALHEIGHT), 254, dy);
    s->paper = m->dmFields & DM_PAPERSIZE && m->dmPaperSize ? m->dmPaperSize : 256;
    s->orientation = m->dmFields & DM_ORIENTATION && m->dmOrientation == DMORIENT_LANDSCAPE ? 2 : 1;
    s->copies = m->dmFields & DM_COPIES && m->dmCopies > 0 ? m->dmCopies : 1;
    s->color = m->dmFields & DM_COLOR && m->dmColor ? m->dmColor : 2;
    s->duplex = m->dmFields & DM_DUPLEX && m->dmDuplex ? m->dmDuplex : 1;
    s->bin = m->dmFields & DM_DEFAULTSOURCE && m->dmDefaultSource ? m->dmDefaultSource : DMBIN_AUTO;
    s->quality = m->dmFields & DM_PRINTQUALITY && m->dmPrintQuality ? m->dmPrintQuality : dx;
}

int axp_setup(const char *name, AxPrintSetup *s)
{
    wchar_t *w = wide(name);
    DEVMODEW *m = w ? mode_of(w, s) : NULL;
    HDC dc = m ? CreateICW(L"WINSPOOL", w, NULL, m) : NULL;
    if (dc) {
        setup_of(dc, m, s);
        DeleteDC(dc);
    }
    free(m), free(w);
    return dc != NULL;
}

struct job {
    HDC dc;
    wchar_t *name;
    int failed;
};

void *axp_begin(const char *name, const char *title, const AxPrintSetup *s)
{
    struct job *j = calloc(1, sizeof(*j));
    wchar_t *t = wide(title);
    if (!j || !t) {
        free(j), free(t);
        return NULL;
    }
    j->name = wide(name);
    DEVMODEW *m = j->name ? mode_of(j->name, s) : NULL;
    j->dc = m ? CreateDCW(L"WINSPOOL", j->name, NULL, m) : NULL;
    free(m);
    DOCINFOW di;
    memset(&di, 0, sizeof(di));
    di.cbSize = sizeof(di), di.lpszDocName = t;
    wchar_t out[MAX_PATH];                  /* (a test's: where a printer that would ask for its file writes it) */
    DWORD on = GetEnvironmentVariableW(L"AXPRINT_OUTPUT", out, MAX_PATH);
    if (on && on < MAX_PATH)
        di.lpszOutput = out;
    if (!j->dc || StartDocW(j->dc, &di) <= 0) {     /* (0 or less: cancelled too, a port that asks for a file) */
        if (j->dc)
            DeleteDC(j->dc);
        free(j->name), free(j), free(t);
        return NULL;
    }
    free(t);
    return j;
}

static COLORREF cref(uint32_t c)
{
    c = ax_rgb(c);
    return RGB(c >> 16 & 255, c >> 8 & 255, c & 255);
}

static int is_outline(const struct op *o)
{
    return o->type == OP_LINE || o->type == OP_BOX || o->type == OP_CIRCLE || o->type == OP_ELLIPSE || o->type == OP_ARC || o->type == OP_POLY;
}

/* A dashed line, box, circle or arc: drawn dash by dash, as ax_print.c's PDF has them.  A cosmetic pen's dashes are
 * the printer's pixels, too fine to see, and Windows' own PDF driver takes the first two of a pen's own pattern only. */
static void dashed(HDC dc, const struct op *o, int dpi)
{
    static const unsigned char part[5][7] = { { 0 }, { 2, 18, 6 }, { 2, 3, 3 }, { 4, 9, 6, 3, 6 }, { 6, 9, 3, 3, 3, 3, 3 } };
    const unsigned char *d = part[o->style];
    double fixed[2 * 184], *x = fixed, *y, left = d[1] * dpi / 96.0;
    int room = o->type == OP_POLY && o->nxy + 1 > 184 ? o->nxy + 1 : 184;
    int n = 0, at = 0;
    if (room > 184 && !(x = malloc(sizeof(*x) * 2 * (size_t)room)))
        return;
    y = x + room;
    HPEN pen = CreatePen(PS_SOLID, 1, cref(o->color));
    HGDIOBJ old = SelectObject(dc, pen);
    if (o->type == OP_POLY) {
        for (; n < o->nxy + (o->closed != 0); n++)
            x[n] = o->xy[2 * (n % o->nxy)], y[n] = o->xy[2 * (n % o->nxy) + 1];
    } else if (o->type == OP_LINE)
        x[0] = o->x1, y[0] = o->y1, x[1] = o->x2, y[1] = o->y2, n = 2;
    else if (o->type == OP_BOX) {
        for (n = 0; n < 5; n++)
            x[n] = n == 1 || n == 2 ? o->x2 : o->x1, y[n] = n == 2 || n == 3 ? o->y2 : o->y1;
    } else {
        double rx = o->type == OP_CIRCLE ? o->r : o->x2, ry = o->type == OP_CIRCLE ? o->r : o->y2, a = 0, sweep = 2 * 3.14159265358979;
        int pie = o->type == OP_ARC && o->pie;
        if (o->type == OP_ARC) {
            a = o->a, sweep = o->b - o->a;
            if (sweep <= 0)
                sweep += 2 * 3.14159265358979;
        }
        if (pie)
            x[n] = o->x1, y[n++] = o->y1;
        for (int k = 0; k <= 180; k++, n++)
            x[n] = o->x1 + rx * cos(a + sweep * k / 180), y[n] = o->y1 - ry * sin(a + sweep * k / 180);
        if (pie)
            x[n] = o->x1, y[n++] = o->y1;
    }
    MoveToEx(dc, lround(x[0]), lround(y[0]), NULL);
    for (int i = 1; i < n; i++) {
        double len = hypot(x[i] - x[i - 1], y[i] - y[i - 1]), done = 0;
        while (done < len) {
            double step = left < len - done ? left : len - done;
            int px, py;
            done += step, left -= step;
            px = lround(x[i - 1] + (x[i] - x[i - 1]) * done / len), py = lround(y[i - 1] + (y[i] - y[i - 1]) * done / len);
            if (at % 2 == 0)
                LineTo(dc, px, py);
            else
                MoveToEx(dc, px, py, NULL);
            if (left <= 1e-6)
                at = (at + 1) % d[0], left = d[at + 1] * dpi / 96.0;
        }
    }
    SelectObject(dc, old);
    DeleteObject(pen);
    if (x != fixed)
        free(x);
}

static void one(HDC dc, const struct op *o, int dpi)
{
    int w = o->width < 1 ? 1 : o->width, dashes = w <= 1 && o->style >= 1 && o->style <= 4 && is_outline(o), none = o->style == 5 || dashes;
    HPEN pen;
    HBRUSH brush = o->fill && o->type != OP_IMAGE ? CreateSolidBrush(cref(o->type == OP_PSET ? o->color : o->fill_color)) : NULL;
    if (none)
        pen = CreatePen(PS_NULL, 0, 0);
    else
        pen = CreatePen(PS_SOLID, w, cref(o->color));
    HGDIOBJ op = SelectObject(dc, pen), ob = SelectObject(dc, brush ? (HGDIOBJ)brush : GetStockObject(NULL_BRUSH));
    SetROP2(dc, o->type != OP_TEXT && o->mode >= 1 && o->mode <= 16 ? o->mode : R2_COPYPEN);
    SetBkMode(dc, TRANSPARENT);
    switch (o->type) {
    case OP_POLY:
        if (o->closed)
            Polygon(dc, (const POINT *)o->xy, o->nxy);     /* (two LONGs a point) */
        else
            Polyline(dc, (const POINT *)o->xy, o->nxy);
        break;
    case OP_PSET: {
        HBRUSH b = CreateSolidBrush(cref(o->color));
        SelectObject(dc, b);
        if (w <= 2)
            PatBlt(dc, o->x1 - w / 2, o->y1 - w / 2, w, w, PATCOPY);
        else {
            SelectObject(dc, GetStockObject(NULL_PEN));
            Ellipse(dc, o->x1 - w / 2, o->y1 - w / 2, o->x1 - w / 2 + w + 1, o->y1 - w / 2 + w + 1);
        }
        SelectObject(dc, GetStockObject(NULL_BRUSH));
        DeleteObject(b);
        break;
    }
    case OP_LINE:
        MoveToEx(dc, o->x1, o->y1, NULL);
        LineTo(dc, o->x2, o->y2);
        break;
    case OP_BOX:
        Rectangle(dc, o->x1 < o->x2 ? o->x1 : o->x2, o->y1 < o->y2 ? o->y1 : o->y2, (o->x1 < o->x2 ? o->x2 : o->x1) + 1,
                  (o->y1 < o->y2 ? o->y2 : o->y1) + 1);
        break;
    case OP_CIRCLE:
    case OP_ELLIPSE: {
        int rx = o->type == OP_CIRCLE ? o->r : o->x2, ry = o->type == OP_CIRCLE ? o->r : o->y2;
        Ellipse(dc, o->x1 - rx, o->y1 - ry, o->x1 + rx + 1, o->y1 + ry + 1);
        break;
    }
    case OP_ARC: {
        POINT p[98];
        int n = 0;
        double sweep = o->b - o->a;
        if (sweep <= 0)
            sweep += 2 * 3.14159265358979;
        if (o->pie)
            p[n].x = o->x1, p[n++].y = o->y1;
        for (int k = 0; k <= 96; k++, n++) {
            double t = o->a + sweep * k / 96;
            p[n].x = lround(o->x1 + o->x2 * cos(t)), p[n].y = lround(o->y1 - o->y2 * sin(t));
        }
        if (o->pie)
            Polygon(dc, p, n);
        else
            Polyline(dc, p, n);
        break;
    }
    case OP_TEXT: {
        /* ax_text_win.c's font, at the printer's pixels: as it was measured */
        double points = (o->points > 0 ? o->points : 9) * (o->scale > 0 ? o->scale : 1);
        wchar_t *face = wide(o->font[0] ? o->font : "Segoe UI"), *t = wide(o->text);
        HFONT f = CreateFontW(-(int)(points * 96.0 / 72.0 + .5), 0, 0, 0, (o->fstyle & 1) ? FW_BOLD : FW_NORMAL, (o->fstyle & 2) != 0,
                              (o->fstyle & 4) != 0, (o->fstyle & 8) != 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              DEFAULT_QUALITY, DEFAULT_PITCH, face ? face : L"");
        HGDIOBJ of = SelectObject(dc, f);
        SetTextColor(dc, cref(o->color));
        if (t)
            TextOutW(dc, o->x1, o->y1, t, (int)wcslen(t));
        SelectObject(dc, of);
        DeleteObject(f);
        free(face), free(t);
        break;
    }
    case OP_IMAGE: {
        BITMAPINFO bi;
        size_t n = (size_t)o->r * (size_t)o->fill;
        uint32_t *px = malloc(n * sizeof(*px));
        if (!px)
            break;
        for (size_t i = 0; i < n; i++) {    /* what lets through, on the paper's white (or what leaves the paper as it is) */
            uint32_t c = o->px[i], a = c >> 24, u = o->rop == SRCPAINT || o->rop == SRCINVERT ? 0 : 255;
            px[i] = ((c >> 16 & 255) * a + u * (255 - a)) / 255 << 16 | ((c >> 8 & 255) * a + u * (255 - a)) / 255 << 8 |
                    ((c & 255) * a + u * (255 - a)) / 255;
        }
        memset(&bi, 0, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = o->r, bi.bmiHeader.biHeight = -o->fill, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
        SetStretchBltMode(dc, HALFTONE);
        SetBrushOrgEx(dc, 0, 0, NULL);
        StretchDIBits(dc, o->x1, o->y1, o->x2, o->y2, 0, 0, o->r, o->fill, px, &bi, DIB_RGB_COLORS, o->rop);
        free(px);
        break;
    }
    }
    if (dashes)
        dashed(dc, o, dpi);
    SelectObject(dc, op), SelectObject(dc, ob);
    DeleteObject(pen);
    if (brush)
        DeleteObject(brush);
}

int axp_page(void *job, const AxPrintSetup *s, const struct op *ops, int n)
{
    struct job *j = job;
    DEVMODEW *m = mode_of(j->name, s);
    if (m)                                  /* (a page may lie the other way, or be another paper) */
        ResetDCW(j->dc, m);
    free(m);
    if (StartPage(j->dc) <= 0) {
        j->failed = 1;
        return 0;
    }
    int dy = GetDeviceCaps(j->dc, LOGPIXELSY);
    if (dy > 0 && dy != s->dpi) {
        SetMapMode(j->dc, MM_ANISOTROPIC);
        SetWindowExtEx(j->dc, s->dpi, s->dpi, NULL);
        SetViewportExtEx(j->dc, GetDeviceCaps(j->dc, LOGPIXELSX), dy, NULL);
    }
    for (int i = 0; i < n; i++) {
        int was = ops[i].clip ? SaveDC(j->dc) : 0;
        if (was)
            IntersectClipRect(j->dc, ops[i].cx1, ops[i].cy1, ops[i].cx2, ops[i].cy2);
        one(j->dc, &ops[i], s->dpi);
        if (was)
            RestoreDC(j->dc, was);
    }
    if (EndPage(j->dc) <= 0)
        j->failed = 1;
    return !j->failed;
}

int axp_end(void *job, int keep)
{
    struct job *j = job;
    int ok = keep && !j->failed ? EndDoc(j->dc) > 0 : AbortDoc(j->dc) > 0;
    DeleteDC(j->dc);
    free(j->name), free(j);
    return ok;
}

/* ---- PrintDlg ---- */

extern int aesw_look_on(ULONG_PTR *key);    /* (spike\aes_win.c) */
extern void aesw_look_off(ULONG_PTR key);

static HGLOBAL names_of(const wchar_t *name)
{
    size_t n = wcslen(name) + 1;
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DEVNAMES) + (n + 2) * sizeof(wchar_t));
    DEVNAMES *d = h ? GlobalLock(h) : NULL;
    if (!d)
        return h;
    wchar_t *w = (wchar_t *)d;
    WORD at = sizeof(DEVNAMES) / sizeof(wchar_t);
    d->wDriverOffset = at;                  /* (an empty driver, the name, an empty port) */
    d->wDeviceOffset = (WORD)(at + 1);
    wcscpy(w + d->wDeviceOffset, name);
    d->wOutputOffset = (WORD)(d->wDeviceOffset + n);
    GlobalUnlock(h);
    return h;
}

static UINT_PTR CALLBACK classic(HWND h, UINT m, WPARAM w, LPARAM l)
{
    (void)h, (void)m, (void)w, (void)l;
    return 0;
}

int axp_dialog(AxPrintDialog *d)
{
    PRINTDLGW pd;
    AxPrinterInfo *p;
    int n = axp_printers(NULL, 0), r, known = 0;
    if (n <= 0)
        return -1;                          /* (no printer: AESXCL's own dialog, for the PDF file) */
    p = calloc((size_t)n, sizeof(*p));
    if (!p)
        return -1;
    axp_printers(p, n);
    memset(&pd, 0, sizeof(pd));
    pd.lStructSize = sizeof(pd);
    pd.hwndOwner = aesw_owner();
    for (int i = 0; i < n; i++)
        known |= !strcmp(p[i].name, d->name);
    for (int i = 0; i < n; i++)             /* ("PDF file" is not one of Windows': the default one, with its settings) */
        if (known ? !strcmp(p[i].name, d->name) : p[i].is_default) {
            wchar_t *w = wide(p[i].name);
            DEVMODEW *m = w ? mode_of(w, &d->setup) : NULL;
            if (m) {
                size_t size = (size_t)m->dmSize + m->dmDriverExtra;
                pd.hDevMode = GlobalAlloc(GMEM_MOVEABLE, size);
                void *to = pd.hDevMode ? GlobalLock(pd.hDevMode) : NULL;
                if (to) {
                    memcpy(to, m, size);
                    GlobalUnlock(pd.hDevMode);
                }
                pd.hDevNames = names_of(w);
            }
            free(m), free(w);
            break;
        }
    free(p);
    pd.Flags = PD_USEDEVMODECOPIESANDCOLLATE | (d->only_setup ? PD_PRINTSETUP : 0) | (d->selection ? 0 : PD_NOSELECTION) |
               (d->max_page > 0 ? 0 : PD_NOPAGENUMS) | (d->range == 1 ? PD_SELECTION : d->range == 2 ? PD_PAGENUMS : PD_ALLPAGES) |
               (d->collate ? PD_COLLATE : 0) | (d->to_file ? PD_PRINTTOFILE : 0);
    pd.nMinPage = (WORD)d->min_page, pd.nMaxPage = (WORD)d->max_page;
    pd.nFromPage = (WORD)(d->from_page > d->min_page ? d->from_page : d->min_page);
    pd.nToPage = (WORD)(d->to_page > 0 && d->to_page <= d->max_page ? d->to_page : d->max_page);
    pd.nCopies = (WORD)(d->setup.copies > 0 ? d->setup.copies : 1);
    if (GetEnvironmentVariableW(L"AXPRINT_CLASSIC", NULL, 0))
        pd.Flags |= PD_ENABLEPRINTHOOK, pd.lpfnPrintHook = classic;     /* (a test's: the dialog of before Windows 11, that messages reach) */
    ULONG_PTR look;
    int on = aesw_look_on(&look);           /* (in the present look, whatever the program's manifest) */
    r = PrintDlgW(&pd) ? 1 : CommDlgExtendedError() ? -1 : 0;
    if (on)
        aesw_look_off(look);
    if (r == 1) {
        DEVNAMES *dn = pd.hDevNames ? GlobalLock(pd.hDevNames) : NULL;
        if (dn) {
            utf8((wchar_t *)dn + dn->wDeviceOffset, d->name, sizeof(d->name));
            GlobalUnlock(pd.hDevNames);
        }
        DEVMODEW *m = pd.hDevMode ? GlobalLock(pd.hDevMode) : NULL;
        wchar_t *w = wide(d->name);
        HDC ic = m && w ? CreateICW(L"WINSPOOL", w, NULL, m) : NULL;
        if (ic) {
            setup_of(ic, m, &d->setup);
            DeleteDC(ic);
        }
        free(w);
        if (m)
            GlobalUnlock(pd.hDevMode);
        d->range = pd.Flags & PD_SELECTION ? 1 : pd.Flags & PD_PAGENUMS ? 2 : 0;
        d->from_page = pd.nFromPage, d->to_page = pd.nToPage;
        d->collate = (pd.Flags & PD_COLLATE) != 0, d->to_file = (pd.Flags & PD_PRINTTOFILE) != 0;
        if (pd.nCopies > 1)
            d->setup.copies = pd.nCopies;
    }
    if (pd.hDevMode)
        GlobalFree(pd.hDevMode);
    if (pd.hDevNames)
        GlobalFree(pd.hDevNames);
    return r;
}
