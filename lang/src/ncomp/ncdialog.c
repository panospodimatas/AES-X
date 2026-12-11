/*
 * AES-X
 * ncdialog: the system's own dialogs (ncdialog.h); moved here from gxBasic's CommonDialog
 */

#include "ncdialog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#elif defined(__EMSCRIPTEN__)
#else
#include <aesxcl.h>
#endif

/*---------------------------------------------------------------------------*/

void ncdlg_init(NCDlg *d)
{
    memset(d, 0, sizeof(NCDlg));
    d->maxfilesize = 260;
    d->fontsize = 8;
}

/*---------------------------------------------------------------------------*/

void ncdlg_free(NCDlg *d)
{
    free(d->filename);
    free(d->filetitle);
    free(d->filter);
    free(d->initdir);
    free(d->title);
    free(d->defext);
    free(d->fontname);
    d->filename = d->filetitle = d->filter = d->initdir = d->title = d->defext = d->fontname = NULL;
}

/*---------------------------------------------------------------------------*/

void ncdlg_set(char **field, const char *s)
{
    char *copy = NULL;
    if (s != NULL)
    {
        size_t n = strlen(s);
        copy = calloc(n + 2, 1);
        memcpy(copy, s, n);
    }
    free(*field);
    *field = copy;
}

/*---------------------------------------------------------------------------*/

#if !defined(__EMSCRIPTEN__)
/* A field's text, "" for none */
static const char *i_s(const char *s)
{
    return s != NULL ? s : "";
}
#endif

#if defined(_WIN32)

/*---------------------------------------------------------------------------*/

/* UTF-8 to UTF-16, n characters more room (free() it) */
static wchar_t *i_w(const char *s, size_t room)
{
    int len = s != NULL ? (int)strlen(s) : 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, i_s(s), len, NULL, 0);
    wchar_t *w = calloc((size_t)n + room + 1, sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, i_s(s), len, w, n);
    return w;
}

/*---------------------------------------------------------------------------*/

/* UTF-16 into a field: n characters, or up to the first NUL when n < 0 */
static void i_u(char **field, const wchar_t *w, int n)
{
    int len;
    char *b;
    if (n < 0)
        n = (int)wcslen(w);
    len = WideCharToMultiByte(CP_UTF8, 0, w, n, NULL, 0, NULL, NULL);
    b = calloc((size_t)(len > 0 ? len : 0) + 2, 1);
    if (len > 0)
        WideCharToMultiByte(CP_UTF8, 0, w, n, b, len, NULL, NULL);
    free(*field);
    *field = b;
}

/*---------------------------------------------------------------------------*/

static int i_cancelled(void)
{
    return CommDlgExtendedError() != 0 ? NCDLG_FAILED : NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

/* "Text (*.txt)|*.txt|All|*.*" filters; several files with cdlOFNAllowMultiselect, NUL between */
int ncdlg_file(NCDlg *d, const int save)
{
    OPENFILENAMEW ofn;
    DWORD size = d->maxfilesize > 260 ? (DWORD)d->maxfilesize : 260;
    wchar_t *file = calloc((size_t)size + 1, sizeof(wchar_t)), *filter = i_w(d->filter, 2), *dir = i_w(d->initdir, 0), *title = i_w(d->title, 0), *ext = i_w(d->defext, 0), *p, *name;
    wchar_t *cur = i_w(d->filename, 0);
    BOOL ok;
    wcsncpy(file, cur, size);
    free(cur);
    for (p = filter; *p != L'\0'; ++p)
    {
        if (*p == L'|')
            *p = L'\0';
    }
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFilter = filter[0] != L'\0' ? filter : NULL;
    ofn.nFilterIndex = (DWORD)(d->filterindex > 0 ? d->filterindex : 1);
    ofn.lpstrFile = file;
    ofn.nMaxFile = size;
    ofn.lpstrInitialDir = dir[0] != L'\0' ? dir : NULL;
    ofn.lpstrTitle = title[0] != L'\0' ? title : NULL;
    ofn.lpstrDefExt = ext[0] != L'\0' ? ext : NULL;
    ofn.Flags = (DWORD)d->flags | ((d->flags & OFN_ALLOWMULTISELECT) ? OFN_EXPLORER : 0);
    ok = save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
    if (ok)
    {
        int n = (int)wcslen(file);
        /* Several files: the folder, then each name, NULs between */
        if ((ofn.Flags & OFN_ALLOWMULTISELECT) && file[n + 1] != L'\0')
        {
            while (file[n] != L'\0' || file[n + 1] != L'\0')
                n++;
        }
        i_u(&d->filename, file, n);
        for (name = file, p = file; *p != L'\0'; ++p)
        {
            if (*p == L'\\' || *p == L'/' || *p == L':')
                name = p + 1;
        }
        i_u(&d->filetitle, name, -1);
        d->filterindex = (int32_t)ofn.nFilterIndex;
        d->flags = (int32_t)ofn.Flags;
    }
    free(file);
    free(filter);
    free(dir);
    free(title);
    free(ext);
    return ok ? NCDLG_OK : i_cancelled();
}

/*---------------------------------------------------------------------------*/

/* The folder to start in, once the dialog is up */
static int CALLBACK i_OnBrowse(HWND hwnd, UINT msg, LPARAM lp, LPARAM data)
{
    (void)lp;
    if (msg == BFFM_INITIALIZED && data != 0)
        SendMessageW(hwnd, BFFM_SETSELECTIONW, TRUE, data);
    return 0;
}

/*---------------------------------------------------------------------------*/

int ncdlg_folder(NCDlg *d)
{
    BROWSEINFOW bi;
    wchar_t name[MAX_PATH], path[MAX_PATH];
    wchar_t *title = i_w(d->title, 0), *dir = i_w(d->initdir, 0);
    LPITEMIDLIST id = NULL;
    int ok = 0;
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    memset(&bi, 0, sizeof(bi));
    bi.hwndOwner = GetActiveWindow();
    bi.pszDisplayName = name;
    bi.lpszTitle = title[0] != L'\0' ? title : NULL;
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    bi.lpfn = i_OnBrowse;
    bi.lParam = dir[0] != L'\0' ? (LPARAM)dir : 0;
    id = SHBrowseForFolderW(&bi);
    if (id != NULL)
    {
        ok = SHGetPathFromIDListW(id, path) != FALSE;
        CoTaskMemFree(id);
        if (ok)
        {
            i_u(&d->filename, path, -1);
            i_u(&d->filetitle, name, -1);
        }
    }
    if (SUCCEEDED(com))
        CoUninitialize();
    free(title);
    free(dir);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_color(NCDlg *d)
{
    static COLORREF custom[16];
    CHOOSECOLORW cc;
    memset(&cc, 0, sizeof(cc));
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = GetActiveWindow();
    cc.rgbResult = (COLORREF)d->color;
    cc.lpCustColors = custom;
    cc.Flags = (DWORD)d->flags | CC_RGBINIT;
    if (ChooseColorW(&cc))
    {
        d->color = (uint32_t)cc.rgbResult;
        return NCDLG_OK;
    }
    return i_cancelled();
}

/*---------------------------------------------------------------------------*/

int ncdlg_font(NCDlg *d)
{
    CHOOSEFONTW cf;
    LOGFONTW lf;
    HDC dc = GetDC(NULL);
    int dpi = GetDeviceCaps(dc, LOGPIXELSY);
    wchar_t *face = i_w(d->fontname, 0);
    ReleaseDC(NULL, dc);
    memset(&lf, 0, sizeof(lf));
    wcsncpy(lf.lfFaceName, face, LF_FACESIZE - 1);
    free(face);
    lf.lfHeight = -MulDiv((int)(d->fontsize + 0.5f), dpi, 72);
    lf.lfWeight = d->bold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = (BYTE)(d->italic != 0);
    lf.lfUnderline = (BYTE)(d->underline != 0);
    lf.lfStrikeOut = (BYTE)(d->strike != 0);
    lf.lfCharSet = DEFAULT_CHARSET;
    memset(&cf, 0, sizeof(cf));
    cf.lStructSize = sizeof(cf);
    cf.hwndOwner = GetActiveWindow();
    cf.lpLogFont = &lf;
    cf.rgbColors = (COLORREF)d->color;
    /* cdlCFScreenFonts and friends; the font given at first */
    cf.Flags = ((DWORD)d->flags & ~(DWORD)CF_ENABLEHOOK) | CF_INITTOLOGFONTSTRUCT | ((d->flags & 3) == 0 ? CF_SCREENFONTS : 0);
    if (ChooseFontW(&cf))
    {
        i_u(&d->fontname, lf.lfFaceName, -1);
        d->fontsize = (float)cf.iPointSize / 10.0f;
        d->bold = lf.lfWeight >= FW_BOLD;
        d->italic = lf.lfItalic != 0;
        d->underline = lf.lfUnderline != 0;
        d->strike = lf.lfStrikeOut != 0;
        d->color = (uint32_t)cf.rgbColors;
        return NCDLG_OK;
    }
    return i_cancelled();
}

#elif defined(__EMSCRIPTEN__)

/*---------------------------------------------------------------------------*/

int ncdlg_file(NCDlg *d, const int save)
{
    (void)d;
    (void)save;
    return NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_folder(NCDlg *d)
{
    (void)d;
    return NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_color(NCDlg *d)
{
    (void)d;
    return NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_font(NCDlg *d)
{
    (void)d;
    return NCDLG_CANCEL;
}

#else

/*---------------------------------------------------------------------------*/

/* (A11 G1) GemX, Linux and the BSDs: AESXCL's dialogs, the system's where it has them (on X11 the desktop portal's
 * file chooser; on GemX the AES's selector, colour and font dialogs).  A form of their own owns them, never shown. */
static AxControl *i_dialog(const char *cls)
{
    static AxControl *host = NULL;
    if (host == NULL)
        host = ax_create(AX_FORM, NULL, "NcDlgHost");
    return host != NULL ? ax_create_component(cls, host, "NcDlg") : NULL;
}

/*---------------------------------------------------------------------------*/

/* VB6's colours (Windows's COLORREF, 0x00BBGGRR) and AESXCL's (0xRRGGBB), each way */
static uint32_t i_swap(uint32_t c)
{
    return ((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF);
}

/*---------------------------------------------------------------------------*/

static void i_title(AxControl *c, const NCDlg *d)
{
    if (d->title != NULL && d->title[0] != '\0')
        ax_set_title(c, d->title);
}

/*---------------------------------------------------------------------------*/

/* One file (cdlOFNAllowMultiselect: still one); cdlOFNOverwritePrompt, FileMustExist and PathMustExist kept */
int ncdlg_file(NCDlg *d, const int save)
{
    AxControl *c = i_dialog(save ? "TSaveDialog" : "TOpenDialog");
    int ok, opts = 0;
    if (c == NULL)
        return NCDLG_FAILED;
    ax_set_file_name(c, i_s(d->filename));
    ax_set_filter(c, i_s(d->filter));
    ax_set_filter_index(c, d->filterindex > 0 ? d->filterindex : 1);
    ax_set_initial_dir(c, i_s(d->initdir));
    ax_set_default_ext(c, i_s(d->defext));
    i_title(c, d);
    if (d->flags & 0x2)
        opts |= AX_OFOVERWRITEPROMPT;
    if (d->flags & 0x1000)
        opts |= AX_OFFILEMUSTEXIST;
    if (d->flags & 0x800)
        opts |= AX_OFPATHMUSTEXIST;
    ax_set_options(c, opts);
    ok = ax_execute(c);
    if (ok)
    {
        const char *f = ax_file_name(c), *base = strrchr(f, '/');
        ncdlg_set(&d->filename, f);
        ncdlg_set(&d->filetitle, base != NULL ? base + 1 : f);
        d->filterindex = ax_filter_index(c);
    }
    ax_free(c);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_folder(NCDlg *d)
{
    AxControl *c = i_dialog("TSelectDirectoryDialog");
    int ok;
    if (c == NULL)
        return NCDLG_FAILED;
    ax_set_initial_dir(c, i_s(d->initdir));
    i_title(c, d);
    ok = ax_execute(c);
    if (ok)
    {
        const char *f = ax_file_name(c), *base = strrchr(f, '/');
        ncdlg_set(&d->filename, f);
        ncdlg_set(&d->filetitle, base != NULL && base[1] != '\0' ? base + 1 : f);
    }
    ax_free(c);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_color(NCDlg *d)
{
    AxControl *c = i_dialog("TColorDialog");
    int ok;
    if (c == NULL)
        return NCDLG_FAILED;
    ax_set_color(c, i_swap(d->color));
    ok = ax_execute(c);
    if (ok)
        d->color = i_swap(ax_color(c));
    ax_free(c);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_font(NCDlg *d)
{
    AxControl *c = i_dialog("TFontDialog");
    int ok, style = (d->bold ? AX_FSBOLD : 0) | (d->italic ? AX_FSITALIC : 0) | (d->underline ? AX_FSUNDERLINE : 0) |
                    (d->strike ? AX_FSSTRIKEOUT : 0);
    if (c == NULL)
        return NCDLG_FAILED;
    ax_set_font(c, d->fontname != NULL && d->fontname[0] != '\0' ? d->fontname : NULL,
                d->fontsize > 0 ? (int)(d->fontsize + 0.5f) : 0, style);
    ax_set_font_color(c, i_swap(d->color));
    ok = ax_execute(c);
    if (ok)
    {
        style = ax_font_style(c);
        if (ax_font_name(c) != NULL)
            ncdlg_set(&d->fontname, ax_font_name(c));
        d->fontsize = (float)ax_font_size(c);
        d->bold = (style & AX_FSBOLD) != 0;
        d->italic = (style & AX_FSITALIC) != 0;
        d->underline = (style & AX_FSUNDERLINE) != 0;
        d->strike = (style & AX_FSSTRIKEOUT) != 0;
        d->color = i_swap(ax_font_color(c));
    }
    ax_free(c);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

#endif
