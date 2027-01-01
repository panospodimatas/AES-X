/* AESXCL (A13): a media player's device (ax_media.c) on Windows: its MCI, which plays what Windows has players for.
 * winmm.dll is loaded when the first one is opened: a program's link needs nothing more.
 * What MCI says in words (its mode, what it can do) is in Windows' language: asked for by numbers here.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef AESXCL_GDI
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include <digitalv.h>

void *aesw_window_hwnd(int wh, short *wx, short *wy);

struct dev {
    MCIDEVICEID id;
    wchar_t alias[24];
    HWND box;                               /* the picture's place */
    int has;                                /* it was told to show its picture there */
};

static struct {
    HMODULE lib;
    MCIERROR (WINAPI *command)(MCIDEVICEID, UINT, DWORD_PTR, DWORD_PTR);
    MCIERROR (WINAPI *string)(LPCWSTR, LPWSTR, UINT, HANDLE);
    BOOL (WINAPI *error)(MCIERROR, LPWSTR, UINT);
} M;

static void say(const wchar_t *w, char *to, int size)
{
    if (to && size > 0 && !WideCharToMultiByte(CP_UTF8, 0, w, -1, to, size, NULL, NULL))
        to[size - 1] = 0;
}

static int why(MCIERROR e, char *error, int size)
{
    wchar_t w[256] = L"";
    if (!e)
        return 1;
    if (!M.error(e, w, 256))
        swprintf(w, 256, L"MCI error %lu", (unsigned long)e);
    say(w, error, size);
    return 0;
}

static wchar_t *wide(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = malloc((size_t)(n > 0 ? n : 1) * sizeof(*w));
    if (w) {
        w[0] = 0;
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    }
    return w;
}

void *axm_open(const char *file, const char *type, int shared, char *error, int size)
{
    static unsigned count;
    if (!M.lib) {
        HMODULE h = LoadLibraryExW(L"winmm.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!h)
            return NULL;
        M.command = (void *)GetProcAddress(h, "mciSendCommandW");
        M.string = (void *)GetProcAddress(h, "mciSendStringW");
        M.error = (void *)GetProcAddress(h, "mciGetErrorStringW");
        if (!M.command || !M.string || !M.error)
            return NULL;
        M.lib = h;
    }
    struct dev *d = calloc(1, sizeof(*d));
    wchar_t *f = wide(file), *t = wide(type);
    MCIERROR e = MCIERR_OUT_OF_MEMORY;
    if (d && f && t) {
        MCI_OPEN_PARMSW o = { 0 };
        DWORD_PTR flags = MCI_OPEN_ALIAS | (shared ? MCI_OPEN_SHAREABLE : 0);
        swprintf(d->alias, 24, L"axmedia%u", ++count);
        o.lpstrAlias = d->alias;
        if (*f || !_wcsicmp(t, L"waveaudio"))    /* ("": a new sound, to record) */
            flags |= MCI_OPEN_ELEMENT, o.lpstrElementName = f;
        if (*t)
            flags |= MCI_OPEN_TYPE, o.lpstrDeviceType = t;
        e = M.command(0, MCI_OPEN, flags, (DWORD_PTR)&o);
        if (e && !*t && *f && GetFileAttributesW(f) != INVALID_FILE_ATTRIBUTES) {
            /* a file whose extension MCI has no player for (.mp4, .m4a): Windows' own codecs may */
            MCIERROR first = e;
            o.lpstrDeviceType = L"mpegvideo";
            if ((e = M.command(0, MCI_OPEN, flags | MCI_OPEN_TYPE, (DWORD_PTR)&o)) != 0)
                e = first;
        }
        d->id = o.wDeviceID;
    }
    free(f), free(t);
    if (!e) {
        wchar_t s[80];
        swprintf(s, 80, L"set %ls time format milliseconds", d->alias);
        M.string(s, NULL, 0, NULL);
        return d;
    }
    why(e, error, size);
    free(d);
    return NULL;
}

void axm_close(void *dev)
{
    struct dev *d = dev;
    M.command(d->id, MCI_CLOSE, MCI_WAIT, 0);
    if (d->box)
        DestroyWindow(d->box);
    free(d);
}

int axm_command(void *dev, const char *s, char *answer, int n, char *error, int size)
{
    static const struct { const char *name; DWORD item; } can[] = {
        { "can record", MCI_GETDEVCAPS_CAN_RECORD }, { "has audio", MCI_GETDEVCAPS_HAS_AUDIO },
        { "has video", MCI_GETDEVCAPS_HAS_VIDEO }, { "uses files", MCI_GETDEVCAPS_USES_FILES },
        { "can eject", MCI_GETDEVCAPS_CAN_EJECT }, { "can play", MCI_GETDEVCAPS_CAN_PLAY }, { "can save", MCI_GETDEVCAPS_CAN_SAVE } };
    static const char *const modes[] = { "not ready", "stopped", "playing", "recording", "seeking", "paused", "open" };
    struct dev *d = dev;
    while (*s == ' ')
        s++;
    if (!strcmp(s, "status mode")) {
        MCI_STATUS_PARMS p = { 0 };
        p.dwItem = MCI_STATUS_MODE;
        if (!why(M.command(d->id, MCI_STATUS, MCI_STATUS_ITEM, (DWORD_PTR)&p), error, size))
            return 0;
        size_t m = (size_t)p.dwReturn - MCI_MODE_NOT_READY;
        if (answer && n > 0)
            snprintf(answer, (size_t)n, "%s", m < sizeof(modes) / sizeof(modes[0]) ? modes[m] : "not ready");
        return 1;
    }
    if (!strncmp(s, "capability ", 11))
        for (size_t i = 0; i < sizeof(can) / sizeof(can[0]); i++)
            if (!strcmp(s + 11, can[i].name)) {
                MCI_GETDEVCAPS_PARMS p = { 0 };
                p.dwItem = can[i].item;
                if (!why(M.command(d->id, MCI_GETDEVCAPS, MCI_GETDEVCAPS_ITEM, (DWORD_PTR)&p), error, size))
                    return 0;
                if (answer && n > 0)
                    snprintf(answer, (size_t)n, "%s", p.dwReturn ? "true" : "false");
                return 1;
            }
    /* its name after the first word */
    wchar_t *w = wide(s), to[256] = L"";
    size_t verb = w ? wcscspn(w, L" ") : 0, all = w ? wcslen(w) + 32 : 0;
    wchar_t *line = w ? malloc(all * sizeof(*line)) : NULL;
    int ok = 0;
    if (line) {
        swprintf(line, all, L"%.*ls %ls%ls", (int)verb, w, d->alias, w + verb);
        ok = why(M.string(line, to, 256, NULL), error, size);
        if (ok)
            say(to, answer, n);
        if (ok && d->box && (!strncmp(s, "seek", 4) || !strncmp(s, "step", 4)))
            InvalidateRect(d->box, NULL, FALSE);
    }
    free(line), free(w);
    return ok;
}

/* black, and what the device shows now (one that does not play draws only when it is asked) */
static LRESULT CALLBACK box_proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    struct dev *d = (struct dev *)GetWindowLongPtrW(w, GWLP_USERDATA);
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_PAINT) {
        PAINTSTRUCT p;
        HDC dc = BeginPaint(w, &p);
        RECT r;
        GetClientRect(w, &r);
        FillRect(dc, &r, GetStockObject(BLACK_BRUSH));
        if (d && d->has) {
            MCI_DGV_UPDATE_PARMS u = { 0 };
            u.hDC = dc;
            M.command(d->id, MCI_UPDATE, MCI_DGV_UPDATE_HDC | MCI_DGV_UPDATE_PAINT, (DWORD_PTR)&u);
        }
        EndPaint(w, &p);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static HWND box_new(struct dev *d, HWND parent)
{
    static ATOM made;
    if (!made) {
        WNDCLASSW c = { 0 };
        c.lpfnWndProc = box_proc;
        c.hInstance = GetModuleHandleW(NULL);
        c.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
        c.lpszClassName = L"AesxclMedia";
        made = RegisterClassW(&c);
    }
    HWND w = CreateWindowExW(0, L"AesxclMedia", L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, 1, 1, parent, NULL, GetModuleHandleW(NULL), NULL);
    if (w)
        SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)d);
    return w;
}

/* the picture in a window of ours, a child of the program's: where the component is (on the AES's screen); W <= 0: none */
int axm_display(void *dev, int whandle, int shown, int x, int y, int w, int h)
{
    struct dev *d = dev;
    short wx = 0, wy = 0;
    HWND parent = whandle > 0 ? aesw_window_hwnd(whandle, &wx, &wy) : NULL;
    char answer[8], ignored[8], s[80];
    RECT r;
    if (!parent || w <= 0 || h <= 0) {
        if (d->has) {
            d->has = 0;
            axm_command(d, "window handle default", NULL, 0, ignored, sizeof(ignored));
        }
        if (d->box)
            DestroyWindow(d->box), d->box = NULL;
        return 1;
    }
    if (d->box && (!IsWindow(d->box) || GetParent(d->box) != parent)) {
        if (IsWindow(d->box))
            DestroyWindow(d->box);
        d->box = NULL, d->has = 0;
    }
    if (!d->box) {
        if (!axm_command(d, "capability has video", answer, sizeof(answer), ignored, sizeof(ignored)) || strcmp(answer, "true"))
            return 0;
        d->box = box_new(d, parent);
        if (!d->box)
            return 0;
    }
    GetWindowRect(d->box, &r);
    MapWindowPoints(NULL, parent, (POINT *)&r, 2);
    if (r.left != x - wx || r.top != y - wy || r.right - r.left != w || r.bottom - r.top != h || !d->has) {
        SetWindowPos(d->box, HWND_TOP, x - wx, y - wy, w, h, SWP_NOACTIVATE);
        if (!d->has) {
            snprintf(s, sizeof(s), "window handle %llu", (unsigned long long)(uintptr_t)d->box);
            d->has = axm_command(d, s, NULL, 0, ignored, sizeof(ignored));
        }
        snprintf(s, sizeof(s), "put destination at 0 0 %d %d", w, h);
        axm_command(d, s, NULL, 0, ignored, sizeof(ignored));
        InvalidateRect(d->box, NULL, FALSE);
    }
    if (!shown != !(GetWindowLongW(d->box, GWL_STYLE) & WS_VISIBLE))
        ShowWindow(d->box, shown ? SW_SHOWNOACTIVATE : SW_HIDE);
    return d->has;
}
#endif
