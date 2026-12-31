/* AESXCL (A3d): the standard dialogs as Windows's own -- open and save (GetOpenFileName, GetSaveFileName),
 * colour (ChooseColor), font (ChooseFont), find and replace (FindText), the message box (MessageBox).  AESXCL's dialogs (ax_dialogs.c) call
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
#include <stdlib.h>
#include <string.h>

void *aesw_owner(void);                     /* the top AES window's (aes_win.c) */
extern int aesw_look_on(ULONG_PTR *key);    /* their buttons in the present look, whatever the program's manifest (aes_win.c) */
extern void aesw_look_off(ULONG_PTR key);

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

/* ---- find and replace: Windows's own (FindText, ReplaceText), beside the program's windows while it goes on.  What
 * is pressed waits here till the program's loop takes it (aesw_find_next), as the program may show a dialog then */
#define AX_WM_NATIVE    0x5A58              /* (aesxcl\ax_int.h's) */
void aesw_post(short type, int wh, short a, short b, short c, short d);         /* aes_win.c */

struct finder {
    void *who;                              /* the program's component; NULL a free place */
    HWND dlg, home;                         /* the dialog, the window its messages come to */
    FINDREPLACEW fr;
    wchar_t find[512], with[512];
    int news;                               /* FR_FINDNEXT, FR_REPLACE, FR_REPLACEALL not taken yet */
};
static struct finder finders[8];

static LRESULT CALLBACK find_proc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
    static UINT said;
    if (!said)
        said = RegisterWindowMessageW(FINDMSGSTRINGW);
    if (m == said) {
        struct finder *f = (struct finder *)((FINDREPLACEW *)lp)->lCustData;
        if (f->fr.Flags & FR_DIALOGTERM)
            f->dlg = NULL;
        else {
            f->news |= f->fr.Flags & (FR_FINDNEXT | FR_REPLACE | FR_REPLACEALL);
            aesw_post(AX_WM_NATIVE, 0, 0, 0, 0, 0);
        }
        return 0;
    }
    if (m == WM_DESTROY)
        for (int i = 0; i < 8; i++)
            if (finders[i].home == hw)      /* (the program's window gone, this and the dialog with it) */
                finders[i].home = NULL, finders[i].dlg = NULL;
    return DefWindowProcW(hw, m, wp, lp);
}

/* the dialog of WHO's shown (or come to the front), OPTIONS FR_DOWN, FR_WHOLEWORD, FR_MATCHCASE; 0: it cannot be */
int aesw_find_dialog(void *who, int replace, const char *find, const char *with, int options)
{
    struct finder *f = NULL;
    for (int i = 0; i < 8 && !f; i++)
        if (finders[i].who == who)
            f = &finders[i];
    for (int i = 0; i < 8 && !f; i++)
        if (!finders[i].who)
            f = &finders[i];
    if (!f)
        return 0;
    if (f->dlg) {
        SetForegroundWindow(f->dlg);
        return 1;
    }
    HWND owner = aesw_owner();
    if (f->home && GetWindow(f->home, GW_OWNER) != owner)
        DestroyWindow(f->home);
    if (!f->home) {
        WNDCLASSW wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = find_proc;
        wc.hInstance = GetModuleHandleW(NULL);
        wc.lpszClassName = L"AESXCL_FIND";
        RegisterClassW(&wc);
        f->home = CreateWindowExW(WS_EX_TOOLWINDOW, L"AESXCL_FIND", L"", WS_POPUP, 0, 0, 0, 0, owner, NULL, wc.hInstance, NULL);
    }
    f->who = who, f->news = 0;
    wide(find, f->find, 512), wide(with, f->with, 512);
    memset(&f->fr, 0, sizeof(f->fr));
    f->fr.lStructSize = sizeof(f->fr);
    f->fr.hwndOwner = f->home;
    f->fr.Flags = (DWORD)options & (FR_DOWN | FR_WHOLEWORD | FR_MATCHCASE);
    f->fr.lpstrFindWhat = f->find, f->fr.wFindWhatLen = sizeof(f->find);
    f->fr.lpstrReplaceWith = f->with, f->fr.wReplaceWithLen = sizeof(f->with);
    f->fr.lCustData = (LPARAM)f;
    ULONG_PTR look;
    int on = aesw_look_on(&look);
    f->dlg = f->home ? replace ? ReplaceTextW(&f->fr) : FindTextW(&f->fr) : NULL;
    if (on)
        aesw_look_off(look);
    if (!f->dlg) {
        f->who = NULL;
        return 0;
    }
    RECT o, d;                              /* in the middle of the program's window, on the screen */
    GetWindowRect(f->dlg, &d);
    if (!owner || IsIconic(owner) || !GetWindowRect(owner, &o))
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &o, 0);
    int w = d.right - d.left, h = d.bottom - d.top, x = (o.left + o.right - w) / 2, y = (o.top + o.bottom - h) / 2;
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(MonitorFromRect(&o, MONITOR_DEFAULTTONEAREST), &mi)) {
        x = x + w > mi.rcWork.right ? mi.rcWork.right - w : x, y = y + h > mi.rcWork.bottom ? mi.rcWork.bottom - h : y;
        x = x < mi.rcWork.left ? mi.rcWork.left : x, y = y < mi.rcWork.top ? mi.rcWork.top : y;
    }
    SetWindowPos(f->dlg, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_SHOWWINDOW);
    return 1;
}

void aesw_find_close(void *who, int forget)
{
    for (int i = 0; i < 8; i++)
        if (finders[i].who == who) {
            if (finders[i].dlg)
                DestroyWindow(finders[i].dlg);
            finders[i].dlg = NULL;
            if (forget) {
                if (finders[i].home)
                    DestroyWindow(finders[i].home);
                memset(&finders[i], 0, sizeof(finders[i]));
            }
        }
}

/* the next thing pressed: whose dialog, what (OPTIONS with FR_FINDNEXT, FR_REPLACE or FR_REPLACEALL), its texts */
int aesw_find_next(void **who, int *options, char *find, char *with, int room)
{
    for (int i = 0; i < 8; i++) {
        struct finder *f = &finders[i];
        if (!f->who || !f->news)
            continue;
        int what = f->news & FR_REPLACEALL ? FR_REPLACEALL : f->news & FR_REPLACE ? FR_REPLACE : FR_FINDNEXT;
        f->news &= ~what;
        *who = f->who;
        *options = (int)(f->fr.Flags & (FR_DOWN | FR_WHOLEWORD | FR_MATCHCASE)) | what;
        utf8(f->find, find, room), utf8(f->with, with, room);
        return 1;
    }
    return 0;
}

/* (the shell's loop) a message of an open one's: Tab, Return, Escape and the letters are the dialog's */
int aesw_find_message(void *msg)
{
    for (int i = 0; i < 8; i++)
        if (finders[i].dlg && IsDialogMessageW(finders[i].dlg, msg))
            return 1;
    return 0;
}

/* a test's script: a field of the open one filled (ID 1152 find, 1153 replace), or a button pressed (1 Find Next, 2
 * Cancel, 1024 Replace, 1025 Replace All, 1040 whole word, 1041 match case) */
void aesw_find_answer(int id, const char *text)
{
    wchar_t w[512];
    for (int i = 0; i < 8; i++)
        if (finders[i].dlg) {
            if (text)
                wide(text, w, 512), SetDlgItemTextW(finders[i].dlg, id, w);
            else
                {
                    /* (no BM_CLICK: a dialog that is not the active window ignores it) */
                    HWND b = GetDlgItem(finders[i].dlg, id);
                    if (id >= 1040 && id < 1056)
                        SendMessageW(b, BM_SETCHECK, !SendMessageW(b, BM_GETCHECK, 0, 0), 0);
                    SendMessageW(finders[i].dlg, WM_COMMAND, MAKEWPARAM(id, BN_CLICKED), (LPARAM)b);
                }
            return;
        }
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

/* ---- (A13) the file chosen shown, a picture: at the dialog's right, its size under it ---- */

uint32_t *(*aesw_picture)(const char *path, int *w, int *h);
#define PIC_BOX  0x7101
#define PIC_SIZE 0x7102
static uint32_t *g_pic;
static int g_picw, g_pich;

static WORD *dlg_item(WORD *p, DWORD style, int x, int y, int w, int h, int id)
{
    p = (WORD *)(((uintptr_t)p + 3) & ~(uintptr_t)3);
    DLGITEMTEMPLATE t = { style | WS_CHILD | WS_VISIBLE, 0, (short)x, (short)y, (short)w, (short)h, (WORD)id };
    memcpy(p, &t, sizeof(t));
    p += sizeof(t) / sizeof(WORD);
    *p++ = 0xFFFF, *p++ = 0x0082;           /* a static */
    *p++ = 0, *p++ = 0;                     /* no text, no data */
    return p;
}

static const DLGTEMPLATE *pic_template(void)
{
    static DWORD room[64];
    DLGTEMPLATE t = { WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | DS_3DLOOK | DS_CONTROL | DS_SETFONT, 0, 3, 0, 0, 340, 170 };
    WORD *p = (WORD *)room;
    memcpy(p, &t, sizeof(t));
    p += sizeof(t) / sizeof(WORD);
    *p++ = 0, *p++ = 0, *p++ = 0;           /* no menu, no class of its own, no title */
    *p++ = 8;
    static const wchar_t font[] = L"MS Shell Dlg";
    memcpy(p, font, sizeof(font));
    p += sizeof(font) / sizeof(WORD);
    p = dlg_item(p, SS_LEFT, 0, 0, 230, 168, 0x045F);           /* where Windows's own controls go (stc32) */
    p = dlg_item(p, SS_OWNERDRAW, 236, 14, 98, 98, PIC_BOX);
    dlg_item(p, SS_CENTER, 236, 116, 98, 10, PIC_SIZE);
    return (const DLGTEMPLATE *)room;
}

static void pic_draw(const DRAWITEMSTRUCT *d)
{
    RECT r = d->rcItem;
    FillRect(d->hDC, &r, GetSysColorBrush(COLOR_WINDOW));
    FrameRect(d->hDC, &r, GetSysColorBrush(COLOR_3DSHADOW));
    int w = r.right - r.left - 8, h = r.bottom - r.top - 8, pw = g_picw, ph = g_pich;
    if (!g_pic || w < 1 || h < 1)
        return;
    if (pw > w || ph > h) {                 /* smaller to fit, never larger */
        if ((long long)pw * h > (long long)ph * w)
            ph = (int)((long long)ph * w / pw), pw = w;
        else
            pw = (int)((long long)pw * h / ph), ph = h;
    }
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = g_picw, bi.bmiHeader.biHeight = -g_pich;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    SetStretchBltMode(d->hDC, HALFTONE);
    SetBrushOrgEx(d->hDC, 0, 0, NULL);
    StretchDIBits(d->hDC, r.left + 4 + (w - pw) / 2, r.top + 4 + (h - ph) / 2, pw > 0 ? pw : 1, ph > 0 ? ph : 1, 0, 0, g_picw, g_pich,
                  g_pic, &bi, DIB_RGB_COLORS, SRCCOPY);
}

static void pic_take(HWND page)
{
    wchar_t wpath[4096] = L"", size[64] = L"";
    char path[4096];
    free(g_pic);
    g_pic = NULL;
    LRESULT n = SendMessageW(GetParent(page), CDM_GETFILEPATH, 4096, (LPARAM)wpath);
    DWORD a = n > 0 ? GetFileAttributesW(wpath) : INVALID_FILE_ATTRIBUTES;
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) {       /* (none chosen in the list: the name in the box) */
        wchar_t name[MAX_PATH] = L"";
        size_t k = wcslen(wpath);
        GetDlgItemTextW(GetParent(page), 1148, name, MAX_PATH);                 /* cmb13 */
        if (name[0] && k + wcslen(name) + 2 < 4096) {
            wpath[k] = L'\\';
            wcscpy(wpath + k + 1, name);
            a = GetFileAttributesW(wpath);
        }
    }
    if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY) && aesw_picture) {
        utf8(wpath, path, sizeof(path));
        g_pic = aesw_picture(path, &g_picw, &g_pich);
    }
    if (g_pic) {
        COLORREF bg = GetSysColor(COLOR_WINDOW);        /* over the box's ground */
        for (int i = 0; i < g_picw * g_pich; i++) {
            uint32_t p = g_pic[i], k = p >> 24;
            if (k < 255)
                g_pic[i] = (((p >> 16 & 255) * k + GetRValue(bg) * (255 - k)) / 255) << 16 |
                           (((p >> 8 & 255) * k + GetGValue(bg) * (255 - k)) / 255) << 8 | ((p & 255) * k + GetBValue(bg) * (255 - k)) / 255;
        }
        wsprintfW(size, L"%d x %d", g_picw, g_pich);
    }
    SetDlgItemTextW(page, PIC_SIZE, size);
    InvalidateRect(GetDlgItem(page, PIC_BOX), NULL, FALSE);
}

static UINT_PTR CALLBACK pic_hook(HWND page, UINT m, WPARAM wp, LPARAM lp)
{
    (void)wp;
    if (m == WM_DRAWITEM) {
        pic_draw((const DRAWITEMSTRUCT *)lp);
        return 1;
    }
    static int ticks;
    if (m == WM_NOTIFY && ((NMHDR *)lp)->code == CDN_INITDONE)      /* (the name to begin with comes into its box later) */
        ticks = 0, SetTimer(page, 1, 100, NULL);
    if (m == WM_TIMER) {
        if (GetWindowTextLengthW(GetDlgItem(GetParent(page), 1148)) > 0)
            pic_take(page), ticks = 20;
        if (++ticks > 20)
            KillTimer(page, 1);
        return 1;
    }
    if (m == WM_NOTIFY && (((NMHDR *)lp)->code == CDN_SELCHANGE || ((NMHDR *)lp)->code == CDN_FOLDERCHANGE))
        pic_take(page);
    return 0;
}

/* 1 chosen: path the file (in: the name to begin with), *filter_index the filter chosen (1 the first) */
int aesw_file_dialog(int save, const char *title, const char *filter, int *filter_index, const char *initial_dir,
                     const char *def_ext, int options, char *path, int room)
{
    static wchar_t wfile[32768];
    wchar_t wfilter[1024], wdir[MAX_PATH], wtitle[256], wext[32];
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
    ofn.nMaxFile = 32768;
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
    if (options & 8)
        ofn.Flags |= OFN_ALLOWMULTISELECT;
    if (options & 0x100) {
        ofn.Flags |= OFN_ENABLEHOOK | OFN_ENABLETEMPLATEHANDLE | OFN_ENABLESIZING;
        ofn.lpfnHook = pic_hook;
        ofn.hInstance = (HINSTANCE)pic_template();
    }
    ULONG_PTR look;
    int on = aesw_look_on(&look);
    BOOL ok = save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
    if (on)
        aesw_look_off(look);
    free(g_pic);
    g_pic = NULL;
    if (!ok)
        return 0;
    if ((options & 8) && ofn.nFileOffset > 0 && !wfile[ofn.nFileOffset - 1]) {
        int n = 0;                          /* many: the folder, then each one's name -- each one's path, a line each */
        for (const wchar_t *w = wfile + ofn.nFileOffset; *w; w += wcslen(w) + 1) {
            char dir[4096], name[1024];
            utf8(wfile, dir, sizeof(dir)), utf8(w, name, sizeof(name));
            size_t dl = strlen(dir);
            int k = snprintf(path + n, (size_t)(room - n), "%s%s%s%s", n ? "\n" : "", dir, dl && dir[dl - 1] == '\\' ? "" : "\\", name);
            if (k < 0 || k >= room - n) {
                path[n] = 0;
                break;
            }
            n += k;
        }
    } else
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

uint32_t aesw_custom_colors[16];             /* 0xRRGGBB; 0xFF000000 and above: none */
int aesw_color_options = 1;                  /* 1 opened out, 2 not to be */

int aesw_color_dialog(uint32_t *rgb)
{
    static COLORREF custom[16];
    for (int i = 0; i < 16; i++) {
        uint32_t c = aesw_custom_colors[i];
        custom[i] = c >> 24 ? RGB(255, 255, 255) : RGB((c >> 16) & 255, (c >> 8) & 255, c & 255);
    }
    CHOOSECOLORW cc;
    memset(&cc, 0, sizeof(cc));
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = aesw_owner();
    cc.rgbResult = RGB((*rgb >> 16) & 255, (*rgb >> 8) & 255, *rgb & 255);
    cc.lpCustColors = custom;
    cc.Flags = CC_RGBINIT | (aesw_color_options & 1 ? CC_FULLOPEN : 0) | (aesw_color_options & 2 ? CC_PREVENTFULLOPEN : 0);
    ULONG_PTR look;
    int on = aesw_look_on(&look);
    BOOL ok = ChooseColorW(&cc);
    if (on)
        aesw_look_off(look);
    if (!ok)
        return 0;
    for (int i = 0; i < 16; i++)
        if (custom[i] != RGB(255, 255, 255) || !(aesw_custom_colors[i] >> 24))
            aesw_custom_colors[i] = (uint32_t)GetRValue(custom[i]) << 16 | (uint32_t)GetGValue(custom[i]) << 8 | GetBValue(custom[i]);
    *rgb = (uint32_t)GetRValue(cc.rgbResult) << 16 | (uint32_t)GetGValue(cc.rgbResult) << 8 | GetBValue(cc.rgbResult);
    return 1;
}

/* name in and out, *size in points, *style AX_FS* (1 bold, 2 italic, 4 underline, 8 strike out) */
int aesw_font_least, aesw_font_greatest, aesw_font_effects = 1;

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
    if (aesw_font_least > 0 || aesw_font_greatest > 0) {
        cf.Flags = CF_LIMITSIZE;
        cf.nSizeMin = aesw_font_least, cf.nSizeMax = aesw_font_greatest > 0 ? aesw_font_greatest : 999;
    }
    cf.Flags |= CF_INITTOLOGFONTSTRUCT | CF_SCREENFONTS | (aesw_font_effects ? CF_EFFECTS : 0) | (mono ? CF_FIXEDPITCHONLY : 0);   /* (B14a) */
    ULONG_PTR look;
    int on = aesw_look_on(&look);
    BOOL ok = ChooseFontW(&cf);
    if (on)
        aesw_look_off(look);
    if (!ok)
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
    ULONG_PTR look;
    int on = aesw_look_on(&look), r = MessageBoxW(owner, wtext, wcap, f);
    if (on)
        aesw_look_off(look);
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
    ULONG_PTR look;
    int on = aesw_look_on(&look), r = MessageBoxW(aesw_owner(), wtext, wcap, f);
    if (on)
        aesw_look_off(look);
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
