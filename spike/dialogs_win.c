/* AESXCL (A3d): the standard dialogs as Windows's own -- open and save (GetOpenFileName, GetSaveFileName),
 * colour (ChooseColor), font (ChooseFont), the message box (MessageBox).  AESXCL's dialogs (ax_dialogs.c) call
 * these on Windows; each system has its own (macOS: NSOpenPanel...; GemX: the AES's file selector).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <shobjidl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void *aesw_owner(void);                     /* the top AES window's (aes_win.c) */

static void wide(const char *s, wchar_t *out, int n)
{
    if (!MultiByteToWideChar(CP_UTF8, 0, s ? s : "", -1, out, n))
        out[0] = 0;
}

static void utf8(const wchar_t *w, char *out, int n)
{
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL))
        out[0] = 0;
}

/* the VCL's filter ("Text (*.txt)|*.txt|All|*.*") as Windows's (pairs ended by NULs) */
static void filter_of(const char *f, wchar_t *out, int n)
{
    wide(f && *f ? f : "All files (*.*)|*.*", out, n - 2);
    int len = (int)wcslen(out);
    for (int i = 0; i < len; i++)
        if (out[i] == L'|')
            out[i] = 0;
    out[len] = 0, out[len + 1] = 0;
}

/* 1 chosen: path the file (in: the name to begin with), *filter_index the filter chosen (1 the first) */
int aesw_file_dialog(int save, const char *title, const char *filter, int *filter_index, const char *initial_dir,
                     const char *def_ext, int options, char *path, int room)
{
    wchar_t wfilter[1024], wfile[4096], wdir[MAX_PATH], wtitle[256], wext[32];
    filter_of(filter, wfilter, 1024);
    wide(path, wfile, 4096);
    wide(initial_dir, wdir, MAX_PATH);
    wide(title, wtitle, 256);
    wide(def_ext, wext, 32);
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = aesw_owner();
    ofn.lpstrFilter = wfilter;
    ofn.nFilterIndex = filter_index && *filter_index > 0 ? (DWORD)*filter_index : 1;
    ofn.lpstrFile = wfile;
    ofn.nMaxFile = 4096;
    ofn.lpstrInitialDir = wdir[0] ? wdir : NULL;
    ofn.lpstrTitle = wtitle[0] ? wtitle : NULL;
    ofn.lpstrDefExt = wext[0] ? wext : NULL;
    ofn.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    if (options & 1)
        ofn.Flags |= OFN_OVERWRITEPROMPT;
    if (options & 2)
        ofn.Flags |= OFN_FILEMUSTEXIST;
    if (options & 4)
        ofn.Flags |= OFN_PATHMUSTEXIST;
    BOOL ok = save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
    if (!ok)
        return 0;
    utf8(wfile, path, room);
    if (filter_index)
        *filter_index = (int)ofn.nFilterIndex;
    return 1;
}

/* a folder: the file dialog choosing folders (IFileOpenDialog, FOS_PICKFOLDERS) -- TSelectDirectoryDialog */
int aesw_folder_dialog(const char *title, const char *initial_dir, char *path, int room)
{
    wchar_t wtitle[256], wdir[MAX_PATH];
    wide(title, wtitle, 256);
    wide(initial_dir && initial_dir[0] ? initial_dir : path, wdir, MAX_PATH);
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IFileOpenDialog *d = NULL;
    int ok = 0;
    if (SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&d))) {
        DWORD o = 0;
        IFileOpenDialog_GetOptions(d, &o);
        IFileOpenDialog_SetOptions(d, o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        if (wtitle[0])
            IFileOpenDialog_SetTitle(d, wtitle);
        IShellItem *start = NULL;
        if (wdir[0] && SUCCEEDED(SHCreateItemFromParsingName(wdir, NULL, &IID_IShellItem, (void **)&start))) {
            IFileOpenDialog_SetFolder(d, start);
            IShellItem_Release(start);
        }
        IShellItem *got = NULL;
        if (SUCCEEDED(IFileOpenDialog_Show(d, (HWND)aesw_owner())) && SUCCEEDED(IFileOpenDialog_GetResult(d, &got))) {
            wchar_t *w = NULL;
            if (SUCCEEDED(IShellItem_GetDisplayName(got, SIGDN_FILESYSPATH, &w))) {
                utf8(w, path, room);
                CoTaskMemFree(w);
                ok = 1;
            }
            IShellItem_Release(got);
        }
        IFileOpenDialog_Release(d);
    }
    if (SUCCEEDED(com))
        CoUninitialize();
    return ok;
}

int aesw_color_dialog(uint32_t *rgb)
{
    static COLORREF custom[16];
    CHOOSECOLORW cc;
    memset(&cc, 0, sizeof(cc));
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = aesw_owner();
    cc.rgbResult = RGB((*rgb >> 16) & 255, (*rgb >> 8) & 255, *rgb & 255);
    cc.lpCustColors = custom;
    cc.Flags = CC_RGBINIT | CC_FULLOPEN;
    if (!ChooseColorW(&cc))
        return 0;
    *rgb = (uint32_t)GetRValue(cc.rgbResult) << 16 | (uint32_t)GetGValue(cc.rgbResult) << 8 | GetBValue(cc.rgbResult);
    return 1;
}

/* name in and out, *size in points, *style AX_FS* (1 bold, 2 italic, 4 underline, 8 strike out) */
int aesw_font_dialog(char *name, int room, int *size, int *style, int mono)
{
    LOGFONTW lf;
    memset(&lf, 0, sizeof(lf));
    wide(name, lf.lfFaceName, LF_FACESIZE);
    HDC dc = GetDC(NULL);
    lf.lfHeight = -MulDiv(*size > 0 ? *size : 9, GetDeviceCaps(dc, LOGPIXELSY), 72);
    ReleaseDC(NULL, dc);
    lf.lfWeight = (*style & 1) ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = (BYTE)((*style & 2) != 0);
    lf.lfUnderline = (BYTE)((*style & 4) != 0);
    lf.lfStrikeOut = (BYTE)((*style & 8) != 0);
    CHOOSEFONTW cf;
    memset(&cf, 0, sizeof(cf));
    cf.lStructSize = sizeof(cf);
    cf.hwndOwner = aesw_owner();
    cf.lpLogFont = &lf;
    cf.Flags = CF_INITTOLOGFONTSTRUCT | CF_SCREENFONTS | CF_EFFECTS | (mono ? CF_FIXEDPITCHONLY : 0);   /* (B14a) */
    if (!ChooseFontW(&cf))
        return 0;
    utf8(lf.lfFaceName, name, room);
    *size = cf.iPointSize / 10;
    *style = (lf.lfWeight >= FW_BOLD ? 1 : 0) | (lf.lfItalic ? 2 : 0) | (lf.lfUnderline ? 4 : 0) | (lf.lfStrikeOut ? 8 : 0);
    return 1;
}

/* type: 0 warning, 1 error, 2 information, 3 confirmation, 4 none; buttons AX_MB* (yes 1, no 2, ok 4, cancel 8,
 * abort 16, retry 32, ignore 64); the AX_MR* of the button (1 OK, 2 Cancel, 3 Abort, 4 Retry, 5 Ignore, 6 Yes,
 * 7 No) */
/* form_alert as the system's message box: GEM's alert parsed by libaes (form.c) -- its icon, lines and buttons
 * (1 to 3, any texts) -- shown by MessageBox with as many buttons, renamed to the alert's texts as it opens (a CBT
 * hook).  Its caption is the program's top window's.  The button chosen, 1 to 3; 0 not shown. */
static HHOOK g_alert_hook;
static wchar_t g_alert_btn[3][64];
static int g_alert_n;

static LRESULT CALLBACK alert_cbt(int code, WPARAM wp, LPARAM lp)
{
    if (code == HCBT_ACTIVATE) {
        static const int ids[3][3] = { { IDOK }, { IDOK, IDCANCEL }, { IDYES, IDNO, IDCANCEL } };
        HWND d = (HWND)wp;
        for (int i = 0; i < g_alert_n; i++)
            SetDlgItemTextW(d, ids[g_alert_n - 1][i], g_alert_btn[i]);
        if (g_alert_n == 1)                 /* (a box with OK alone: its button is IDCANCEL, for Escape) */
            SetDlgItemTextW(d, IDCANCEL, g_alert_btn[0]);
        UnhookWindowsHookEx(g_alert_hook);
        g_alert_hook = NULL;
        return 0;
    }
    return CallNextHookEx(g_alert_hook, code, wp, lp);
}

static void trimmed(const char *s, char *out, size_t room)
{
    while (*s == ' ')
        s++;
    snprintf(out, room, "%s", s);
    for (size_t n = strlen(out); n && out[n - 1] == ' ';)
        out[--n] = 0;
}

int aesw_alert(int def, int icon, const char *lines, int nl, int line_room, const char *buttons, int nb, int button_room)
{
    if (nb < 1 || nb > 3)
        return 0;
    char text[2048] = "", one[256];
    for (int i = 0; i < nl; i++) {
        trimmed(lines + (size_t)i * line_room, one, sizeof(one));
        if (!*one)
            continue;
        snprintf(text + strlen(text), sizeof(text) - strlen(text), "%s%s", *text ? "\n" : "", one);
    }
    for (int i = 0; i < nb; i++) {
        trimmed(buttons + (size_t)i * button_room, one, sizeof(one));
        wide(one, g_alert_btn[i], 64);
    }
    g_alert_n = nb;
    wchar_t wtext[2048], wcap[256] = L"";
    wide(text, wtext, 2048);
    HWND owner = (HWND)aesw_owner();
    if (owner)
        GetWindowTextW(owner, wcap, 256);
    UINT f = MB_TASKMODAL | (nb == 1 ? MB_OK : nb == 2 ? MB_OKCANCEL : MB_YESNOCANCEL);
    switch (icon) {                         /* GEM's: 1 the note (!), 2 the question, 3 the stop; MagiC's 4: info */
    case 1: f |= MB_ICONWARNING; break;
    case 2: f |= MB_ICONQUESTION; break;
    case 3: f |= MB_ICONERROR; break;
    case 4: f |= MB_ICONINFORMATION; break;
    }
    if (def == 2)
        f |= MB_DEFBUTTON2;
    else if (def == 3)
        f |= MB_DEFBUTTON3;
    g_alert_hook = SetWindowsHookExW(WH_CBT, alert_cbt, NULL, GetCurrentThreadId());
    int r = MessageBoxW(owner, wtext, wcap, f);
    if (g_alert_hook) {
        UnhookWindowsHookEx(g_alert_hook);
        g_alert_hook = NULL;
    }
    switch (r) {
    case IDOK: case IDYES: return 1;
    case IDNO: return 2;
    case IDCANCEL: return nb == 3 ? 3 : nb;     /* (Escape, the close box: the last button) */
    }
    return 0;
}

int aesw_message_box(const char *text, const char *caption, int type, int buttons)
{
    wchar_t wtext[4096], wcap[256];
    wide(text, wtext, 4096);
    wide(caption, wcap, 256);
    UINT f = MB_TASKMODAL;
    switch (type) {
    case 0: f |= MB_ICONWARNING; break;
    case 1: f |= MB_ICONERROR; break;
    case 2: f |= MB_ICONINFORMATION; break;
    case 3: f |= MB_ICONQUESTION; break;
    }
    if ((buttons & 3) == 3)
        f |= (buttons & 8) ? MB_YESNOCANCEL : MB_YESNO;
    else if ((buttons & 0x70) == 0x70)
        f |= MB_ABORTRETRYIGNORE;
    else if ((buttons & 0x28) == 0x28)
        f |= MB_RETRYCANCEL;
    else if ((buttons & 0x0C) == 0x0C)
        f |= MB_OKCANCEL;
    else
        f |= MB_OK;
    int r = MessageBoxW(aesw_owner(), wtext, wcap, f);
    switch (r) {
    case IDOK: return 1;
    case IDCANCEL: return 2;
    case IDABORT: return 3;
    case IDRETRY: return 4;
    case IDIGNORE: return 5;
    case IDYES: return 6;
    case IDNO: return 7;
    }
    return 0;
}
