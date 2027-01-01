/* AESXCL (A13): the task dialog's other half (ax_taskdlg.c) on Windows: its own, TaskDialogIndirect of comctl32's sixth
 * version, whatever the program's manifest.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef AESXCL_GDI
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <commctrl.h>
#include "aesxcl.h"

void *aesw_common_proc(const char *name);   /* (spike\aes_win.c) */
void *aesw_owner(void);
int aesw_look_on(ULONG_PTR *key);
void aesw_look_off(ULONG_PTR key);

enum { AXT_TEXT, AXT_ICONS, AXT_PROGRESS, AXT_ENABLE, AXT_ENABLE_RADIO, AXT_PRESS, AXT_NAVIGATE };

static int has(const char *s) { return s && *s; }

static int report(AxTaskDialog *d, int what, intptr_t n, const char *link)
{
    return d->event ? d->event(d, what, n, link) : 0;
}

struct texts {                              /* all that a page points to */
    TASKDIALOGCONFIG c;
    wchar_t *of[9];
    TASKDIALOG_BUTTON *buttons, *radios;
    HICON icon, footer;
};

static wchar_t *wide(const char *s)
{
    if (!has(s))
        return NULL;
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = malloc((size_t)(n > 0 ? n : 1) * sizeof(*w));
    if (w) {
        w[0] = 0;
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    }
    return w;
}

static char *narrow(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *s = malloc((size_t)(n > 0 ? n : 1));
    if (s) {
        s[0] = 0;
        WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    }
    return s;
}

static HICON icon_of(const uint32_t *px, int w, int h)
{
    BITMAPINFO bi;
    ICONINFO ii;
    void *bits = NULL;
    HICON icon = NULL;
    if (!px || w <= 0 || h <= 0)
        return NULL;
    memset(&bi, 0, sizeof(bi)), memset(&ii, 0, sizeof(ii));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    ii.fIcon = TRUE;
    ii.hbmColor = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    ii.hbmMask = CreateBitmap(w, h, 1, 1, NULL);
    if (bits && ii.hbmMask) {
        memcpy(bits, px, (size_t)w * (size_t)h * 4);
        icon = CreateIconIndirect(&ii);
    }
    if (ii.hbmColor)
        DeleteObject(ii.hbmColor);
    if (ii.hbmMask)
        DeleteObject(ii.hbmMask);
    return icon;
}

static PCWSTR icon_name(int i)
{
    static const WORD ids[] = { 0, 65535, 65534, 65533, 65532 };    /* TD_WARNING_ICON, TD_ERROR_ICON ... */
    return i > 0 && i < 5 ? MAKEINTRESOURCEW(ids[i]) : NULL;
}

static TASKDIALOG_BUTTON *buttons_of(const AxTaskButton *b, int n, int *chosen)
{
    TASKDIALOG_BUTTON *t = n > 0 ? calloc((size_t)n, sizeof(*t)) : NULL;
    for (int i = 0; t && i < n; i++) {
        size_t room = strlen(b[i].caption ? b[i].caption : "") + strlen(b[i].hint ? b[i].hint : "") + 2;
        char *s = malloc(room);
        if (s)
            snprintf(s, room, "%s%s%s", b[i].caption ? b[i].caption : "", has(b[i].hint) ? "\n" : "", b[i].hint ? b[i].hint : "");
        t[i].nButtonID = b[i].number;
        t[i].pszButtonText = wide(has(s) ? s : " ");
        free(s);
        if (b[i].is_default)
            *chosen = b[i].number;
    }
    return t;
}

static void drop_texts(struct texts *t, int nbuttons, int nradios)
{
    for (size_t i = 0; i < sizeof(t->of) / sizeof(t->of[0]); i++)
        free(t->of[i]);
    for (int i = 0; t->buttons && i < nbuttons; i++)
        free((void *)t->buttons[i].pszButtonText);
    for (int i = 0; t->radios && i < nradios; i++)
        free((void *)t->radios[i].pszButtonText);
    free(t->buttons), free(t->radios);
    if (t->icon)
        DestroyIcon(t->icon);
    if (t->footer)
        DestroyIcon(t->footer);
    memset(t, 0, sizeof(*t));
}

static HRESULT CALLBACK on_event(HWND h, UINT what, WPARAM w, LPARAM l, LONG_PTR data)
{
    AxTaskDialog *d = (AxTaskDialog *)data;
    char *link = NULL;
    int r;
    d->handle = h;
    switch (what) {
    case TDN_CREATED:
    case TDN_NAVIGATED:
        for (int i = 0; i < d->nbuttons; i++) {
            if (!d->buttons[i].enabled)
                SendMessageW(h, TDM_ENABLE_BUTTON, (WPARAM)d->buttons[i].number, 0);
            if (d->buttons[i].shield)
                SendMessageW(h, TDM_SET_BUTTON_ELEVATION_REQUIRED_STATE, (WPARAM)d->buttons[i].number, 1);
        }
        for (int i = 0; i < d->nradios; i++)
            if (!d->radios[i].enabled)
                SendMessageW(h, TDM_ENABLE_RADIO_BUTTON, (WPARAM)d->radios[i].number, 0);
        ax_task_set_progress(d);
        break;
    case TDN_HYPERLINK_CLICKED:
        link = narrow((const wchar_t *)l);
        break;
    case TDN_RADIO_BUTTON_CLICKED:
        d->radio = (int)w;
        break;
    case TDN_VERIFICATION_CLICKED:
        d->verified = w != 0;
        break;
    case TDN_HELP:
        return S_OK;
    }
    r = report(d, (int)what, (intptr_t)w, link);
    free(link);
    if (what == TDN_DESTROYED)
        d->handle = NULL;
    return r ? S_FALSE : S_OK;
}

static void page_of(AxTaskDialog *d, struct texts *t)
{
    TASKDIALOGCONFIG *c = &t->c;
    AxControl *m = ax_main_form();
    memset(t, 0, sizeof(*t));
    c->cbSize = sizeof(*c);
    c->hwndParent = aesw_owner();
    c->dwFlags = (TASKDIALOG_FLAGS)(d->flags & 0xFFF9);
    c->dwCommonButtons = (TASKDIALOG_COMMON_BUTTON_FLAGS)d->common;
    c->pszWindowTitle = t->of[0] = wide(has(d->caption) ? d->caption : m ? ax_caption(m) : "");
    c->pszMainInstruction = t->of[1] = wide(d->title);
    c->pszContent = t->of[2] = wide(d->text);
    c->pszVerificationText = t->of[3] = wide(d->verification);
    c->pszExpandedInformation = t->of[4] = wide(d->expanded);
    c->pszCollapsedControlText = c->pszExpandedControlText = t->of[5] = wide(d->expand);
    c->pszFooter = t->of[6] = wide(d->footer);
    if ((t->icon = icon_of(d->picture, d->picture_w, d->picture_h)) != NULL)
        c->dwFlags |= TDF_USE_HICON_MAIN, c->hMainIcon = t->icon;
    else
        c->pszMainIcon = icon_name(d->icon);
    if ((t->footer = icon_of(d->footer_picture, d->footer_w, d->footer_h)) != NULL)
        c->dwFlags |= TDF_USE_HICON_FOOTER, c->hFooterIcon = t->footer;
    else
        c->pszFooterIcon = icon_name(d->footer_icon);
    c->nDefaultButton = d->chosen;
    c->pButtons = t->buttons = buttons_of(d->buttons, d->nbuttons, &c->nDefaultButton);
    c->cButtons = t->buttons ? (UINT)d->nbuttons : 0;
    c->pRadioButtons = t->radios = buttons_of(d->radios, d->nradios, &c->nDefaultRadioButton);
    c->cRadioButtons = t->radios ? (UINT)d->nradios : 0;
    d->radio = c->nDefaultRadioButton ? c->nDefaultRadioButton : d->nradios && !(d->flags & AX_TFNORADIO) ? d->radios[0].number : 0;
    d->verified = (d->flags & AX_TFVERIFIED) != 0;
    c->pfCallback = on_event;
    c->lpCallbackData = (LONG_PTR)d;
}

int axt_dialog(AxTaskDialog *d)
{
    HRESULT (WINAPI *show)(const TASKDIALOGCONFIG *, int *, int *, BOOL *) =
        (HRESULT (WINAPI *)(const TASKDIALOGCONFIG *, int *, int *, BOOL *))aesw_common_proc("TaskDialogIndirect");
    const char *drawn = getenv("AESXCL_DRAWN");
    struct texts t;
    ULONG_PTR look;
    int number = 0, radio = 0;
    BOOL verified = FALSE;
    if (!show || (drawn && *drawn && *drawn != '0'))
        return 0;
    int nb = d->nbuttons, nr = d->nradios;
    page_of(d, &t);
    int on = aesw_look_on(&look);
    HRESULT r = show(&t.c, &number, &radio, &verified);
    if (on)
        aesw_look_off(look);
    drop_texts(&t, nb, nr);
    d->handle = NULL;
    if (r != S_OK)
        return 0;
    d->number = number, d->radio = radio, d->verified = verified != 0;
    return 1;
}

static void show_progress(AxTaskDialog *d, HWND h)
{
    int top = d->greatest > d->least ? d->greatest : d->least + 100;
    if (d->flags & AX_TFMARQUEE) {
        SendMessageW(h, TDM_SET_PROGRESS_BAR_MARQUEE, 1, d->marquee);
        return;
    }
    /* (each number is 16 bits there) */
    int div = (top - d->least) / 30000 + 1;
    SendMessageW(h, TDM_SET_PROGRESS_BAR_RANGE, 0, MAKELPARAM(0, (top - d->least) / div));
    /* a bar in error or paused doesn't move: first normal */
    SendMessageW(h, TDM_SET_PROGRESS_BAR_STATE, 1, 0);
    SendMessageW(h, TDM_SET_PROGRESS_BAR_POS, (WPARAM)((d->position - d->least) / div), 0);
    if (d->state)
        SendMessageW(h, TDM_SET_PROGRESS_BAR_STATE, d->state == 1 ? 2 : 3, 0);
}

/* something of the dialog that shows changed */
void axt_do(AxTaskDialog *d, int what, int n, int on, const char *s)
{
    HWND h = d->handle;
    wchar_t *w;
    struct texts t;
    int nb = d->nbuttons, nr = d->nradios;
    switch (what) {
    case AXT_TEXT:
        w = wide(s);
        if (n == AX_TXCAPTION)
            SetWindowTextW(h, w ? w : L"");
        else
            SendMessageW(h, TDM_SET_ELEMENT_TEXT, (WPARAM)n, (LPARAM)(w ? w : L""));
        free(w);
        break;
    case AXT_ICONS:
        if (!d->picture)
            SendMessageW(h, TDM_UPDATE_ICON, TDIE_ICON_MAIN, (LPARAM)icon_name(d->icon));
        if (!d->footer_picture)
            SendMessageW(h, TDM_UPDATE_ICON, TDIE_ICON_FOOTER, (LPARAM)icon_name(d->footer_icon));
        break;
    case AXT_PROGRESS: show_progress(d, h); break;
    case AXT_ENABLE: SendMessageW(h, TDM_ENABLE_BUTTON, (WPARAM)n, on != 0); break;
    case AXT_ENABLE_RADIO: SendMessageW(h, TDM_ENABLE_RADIO_BUTTON, (WPARAM)n, on != 0); break;
    case AXT_PRESS: SendMessageW(h, TDM_CLICK_BUTTON, (WPARAM)n, 0); break;
    case AXT_NAVIGATE:
        page_of(d, &t);
        SendMessageW(h, TDM_NAVIGATE_PAGE, 0, (LPARAM)&t.c);
        drop_texts(&t, nb, nr);
        break;
    }
}
#endif
