/*
 * AES Everywhere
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
#elif defined(__GEMX__)
#include <unistd.h>
#include <aes.h>
#else
#include <gtk/gtk.h>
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

#elif defined(__GEMX__)

/*---------------------------------------------------------------------------*/

/* "Text (*.txt)|*.txt;*.text|All|*.*": FilterIndex's pair's first pattern ("*.txt"); "*.*" when none */
static void i_pattern(const NCDlg *d, char *pat, size_t n)
{
    const char *p = i_s(d->filter);
    int32_t k = 1, want = d->filterindex > 0 ? d->filterindex : 1;
    snprintf(pat, n, "*.*");
    while (*p != '\0')
    {
        const char *s = strchr(p, '|'), *e;
        if (s == NULL)
            break;
        s++;
        for (e = s; *e != '\0' && *e != '|' && *e != ';'; ++e)
            ;
        if (k == want && e > s)
        {
            snprintf(pat, n, "%.*s", (int)(e - s), s);
            break;
        }
        p = strchr(s, '|') != NULL ? strchr(s, '|') + 1 : "";
        k++;
    }
}

/*---------------------------------------------------------------------------*/

/* GEM's file selector, one file, in InitDir (else the current folder) */
int ncdlg_file(NCDlg *d, const int save)
{
    char path[512], name[256], dir[400], pat[64];
    const char *f = i_s(d->filename), *base = strrchr(f, '/');
    short button = 0;
    size_t n;
    if (d->initdir != NULL && d->initdir[0] != '\0')
        snprintf(dir, sizeof(dir), "%s", d->initdir);
    else if (getcwd(dir, sizeof(dir)) == NULL)
        snprintf(dir, sizeof(dir), "%s", getenv("HOME") != NULL ? getenv("HOME") : "/");
    n = strlen(dir);
    if (n > 1 && dir[n - 1] == '/')
        dir[n - 1] = '\0';
    i_pattern(d, pat, sizeof(pat));
    snprintf(path, sizeof(path), "%s/%s", dir, pat);
    snprintf(name, sizeof(name), "%s", base != NULL ? base + 1 : f);
    if (fsel_exinput(path, name, &button, d->title != NULL && d->title[0] != '\0' ? d->title : save ? "Save As" : "Open") != 0 && button != 0 && name[0] != '\0')
    {
        char full[800];
        char *slash = strrchr(path, '/');
        if (slash != NULL)
            *slash = '\0';
        snprintf(full, sizeof(full), "%s/%s", path, name);
        /* DefaultExt for a name with none */
        if (save && d->defext != NULL && d->defext[0] != '\0' && strchr(name, '.') == NULL)
        {
            strncat(full, ".", sizeof(full) - strlen(full) - 1);
            strncat(full, d->defext, sizeof(full) - strlen(full) - 1);
        }
        ncdlg_set(&d->filename, full);
        ncdlg_set(&d->filetitle, strrchr(full, '/') + 1);
        return NCDLG_OK;
    }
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

/* A field set to n bytes of s */
static void i_setn(char **field, const char *s, const size_t n)
{
    char *copy = calloc(n + 2, 1);
    memcpy(copy, s, n);
    free(*field);
    *field = copy;
}

/*---------------------------------------------------------------------------*/

/* The program's active window, the dialog's owner; FALSE before GTK has started (no window yet) */
static int i_parent(GtkWindow **parent)
{
    GList *wins, *l;
    *parent = NULL;
    if (gdk_display_get_default() == NULL)
        return 0;
    wins = gtk_window_list_toplevels();
    for (l = wins; l != NULL; l = l->next)
    {
        if (gtk_window_is_active(GTK_WINDOW(l->data)))
            *parent = GTK_WINDOW(l->data);
    }
    g_list_free(wins);
    return 1;
}

/*---------------------------------------------------------------------------*/

/* "Text (*.txt)|*.txt|All|*.*": a GTK filter for each pair, its patterns split at ';' */
static void i_filters(const NCDlg *d, GtkFileChooser *chooser)
{
    char *spec = strdup(i_s(d->filter)), *p = spec;
    int32_t k = 0;
    while (*p != '\0')
    {
        char *name = p, *pat, *s, *save = NULL;
        GtkFileFilter *f;
        while (*p != '\0' && *p != '|')
            p++;
        if (*p == '\0')
            break;
        *p++ = '\0';
        pat = p;
        while (*p != '\0' && *p != '|')
            p++;
        if (*p != '\0')
            *p++ = '\0';
        f = gtk_file_filter_new();
        gtk_file_filter_set_name(f, name);
        for (s = strtok_r(pat, ";", &save); s != NULL; s = strtok_r(NULL, ";", &save))
        {
            while (*s == ' ')
                s++;
            gtk_file_filter_add_pattern(f, strcmp(s, "*.*") == 0 ? "*" : s);
        }
        gtk_file_chooser_add_filter(chooser, f);
        if (++k == (d->filterindex > 0 ? d->filterindex : 1))
            gtk_file_chooser_set_filter(chooser, f);
    }
    free(spec);
}

/*---------------------------------------------------------------------------*/

/* Several files with cdlOFNAllowMultiselect: the folder, then each name, NULs between */
int ncdlg_file(NCDlg *d, const int save)
{
    GtkWindow *parent = NULL;
    int multi = (d->flags & 0x200) != 0 && !save, ok;
    const char *title = d->title != NULL && d->title[0] != '\0' ? d->title : g_dgettext("gtk30", save ? "Save File" : "Open File");
    GtkWidget *dlg = NULL;
    GtkFileChooser *chooser = NULL;
    if (!i_parent(&parent))
        return NCDLG_FAILED;
    dlg = gtk_file_chooser_dialog_new(title, parent, save ? GTK_FILE_CHOOSER_ACTION_SAVE : GTK_FILE_CHOOSER_ACTION_OPEN, g_dgettext("gtk30", "_Cancel"), GTK_RESPONSE_CANCEL, g_dgettext("gtk30", save ? "_Save" : "_Open"), GTK_RESPONSE_ACCEPT, NULL);
    chooser = GTK_FILE_CHOOSER(dlg);
    gtk_file_chooser_set_select_multiple(chooser, multi);
    /* cdlOFNOverwritePrompt */
    gtk_file_chooser_set_do_overwrite_confirmation(chooser, (d->flags & 2) != 0);
    i_filters(d, chooser);
    if (d->initdir != NULL && d->initdir[0] != '\0')
        gtk_file_chooser_set_current_folder(chooser, d->initdir);
    if (d->filename != NULL && d->filename[0] != '\0')
    {
        const char *f = d->filename, *base = strrchr(f, '/');
        if (f[0] == '/')
            gtk_file_chooser_set_filename(chooser, f);
        if (save)
            gtk_file_chooser_set_current_name(chooser, base != NULL ? base + 1 : f);
    }
    ok = gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT;
    if (ok)
    {
        GSList *files = gtk_file_chooser_get_filenames(chooser), *l;
        GString *all = g_string_new(NULL);
        GtkFileFilter *chosen = gtk_file_chooser_get_filter(chooser);
        GSList *filters = gtk_file_chooser_list_filters(chooser);
        const char *first = files != NULL ? (const char *)files->data : "", *base = strrchr(first, '/');
        if (g_slist_length(files) > 1)
        {
            /* The folder, then the names */
            g_string_append_len(all, first, base != NULL ? (gssize)(base - first) : 0);
            for (l = files; l != NULL; l = l->next)
            {
                const char *b = strrchr((const char *)l->data, '/');
                g_string_append_c(all, '\0');
                g_string_append(all, b != NULL ? b + 1 : (const char *)l->data);
            }
        }
        else
        {
            g_string_append(all, first);
            /* DefaultExt for a name with none */
            if (save && d->defext != NULL && d->defext[0] != '\0' && strchr(base != NULL ? base : first, '.') == NULL)
            {
                g_string_append_c(all, '.');
                g_string_append(all, d->defext);
            }
        }
        i_setn(&d->filename, all->str, all->len);
        base = strrchr(all->str, '/');
        ncdlg_set(&d->filetitle, g_slist_length(files) > 1 ? NULL : (base != NULL ? base + 1 : all->str));
        if (chosen != NULL && g_slist_index(filters, chosen) >= 0)
            d->filterindex = (int32_t)g_slist_index(filters, chosen) + 1;
        g_slist_free(filters);
        g_string_free(all, TRUE);
        g_slist_free_full(files, g_free);
    }
    gtk_widget_destroy(dlg);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_folder(NCDlg *d)
{
    GtkWindow *parent = NULL;
    GtkWidget *dlg = NULL;
    int ok;
    if (!i_parent(&parent))
        return NCDLG_FAILED;
    dlg = gtk_file_chooser_dialog_new(d->title != NULL && d->title[0] != '\0' ? d->title : g_dgettext("gtk30", "Select a folder"), parent, GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER, g_dgettext("gtk30", "_Cancel"), GTK_RESPONSE_CANCEL, g_dgettext("gtk30", "_Select"), GTK_RESPONSE_ACCEPT, NULL);
    if (d->initdir != NULL && d->initdir[0] != '\0')
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dlg), d->initdir);
    ok = gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT;
    if (ok)
    {
        char *folder = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        const char *base = folder != NULL ? strrchr(folder, '/') : NULL;
        ncdlg_set(&d->filename, folder);
        ncdlg_set(&d->filetitle, base != NULL ? base + 1 : folder);
        g_free(folder);
    }
    gtk_widget_destroy(dlg);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

int ncdlg_color(NCDlg *d)
{
    GtkWindow *parent = NULL;
    GtkWidget *dlg = NULL;
    GdkRGBA c;
    int ok;
    if (!i_parent(&parent))
        return NCDLG_FAILED;
    dlg = gtk_color_chooser_dialog_new(d->title != NULL && d->title[0] != '\0' ? d->title : NULL, parent);
    c.red = (double)(d->color & 0xFF) / 255.0;
    c.green = (double)((d->color >> 8) & 0xFF) / 255.0;
    c.blue = (double)((d->color >> 16) & 0xFF) / 255.0;
    c.alpha = 1.0;
    gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(dlg), FALSE);
    gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(dlg), &c);
    ok = gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK;
    if (ok)
    {
        gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(dlg), &c);
        d->color = (uint32_t)((uint32_t)(c.red * 255 + .5) | ((uint32_t)(c.green * 255 + .5) << 8) | ((uint32_t)(c.blue * 255 + .5) << 16));
    }
    gtk_widget_destroy(dlg);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

/*---------------------------------------------------------------------------*/

/* GTK's font chooser has no underline or strikeout: they stay as they were */
int ncdlg_font(NCDlg *d)
{
    GtkWindow *parent = NULL;
    GtkWidget *dlg = NULL;
    PangoFontDescription *fd = NULL;
    int ok;
    if (!i_parent(&parent))
        return NCDLG_FAILED;
    dlg = gtk_font_chooser_dialog_new(d->title != NULL && d->title[0] != '\0' ? d->title : NULL, parent);
    fd = pango_font_description_new();
    pango_font_description_set_family(fd, d->fontname != NULL && d->fontname[0] != '\0' ? d->fontname : "Sans");
    pango_font_description_set_size(fd, (gint)(d->fontsize * PANGO_SCALE));
    pango_font_description_set_weight(fd, d->bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL);
    pango_font_description_set_style(fd, d->italic ? PANGO_STYLE_ITALIC : PANGO_STYLE_NORMAL);
    gtk_font_chooser_set_font_desc(GTK_FONT_CHOOSER(dlg), fd);
    pango_font_description_free(fd);
    ok = gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK;
    if (ok)
    {
        fd = gtk_font_chooser_get_font_desc(GTK_FONT_CHOOSER(dlg));
        if (fd != NULL)
        {
            const char *family = pango_font_description_get_family(fd);
            if (family != NULL)
                ncdlg_set(&d->fontname, family);
            d->fontsize = (float)pango_font_description_get_size(fd) / (float)PANGO_SCALE;
            d->bold = pango_font_description_get_weight(fd) >= PANGO_WEIGHT_BOLD;
            d->italic = pango_font_description_get_style(fd) != PANGO_STYLE_NORMAL;
            pango_font_description_free(fd);
        }
    }
    gtk_widget_destroy(dlg);
    return ok ? NCDLG_OK : NCDLG_CANCEL;
}

#endif
