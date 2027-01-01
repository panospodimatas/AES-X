/* AESXCL on Windows: Windows's own controls over the components (ax_nat.h) -- each in a box of ours, a child of the
 * AES window's, which has its notifications and colours and is cut to what shows of it.  The keys stay the form's
 * (OnKeyDown, shortcuts, masks): they go to the AES window as if typed there, and the component's change is shown
 * here; the mouse is the control's own and the AES's too (OnMouseDown, hints, the focus).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef _WIN32
#include "ax_natw.h"

static struct ax_nat *g_all;
static const wchar_t BOX[] = L"AESXCLNativeBox";
static int (*g_keys)(void *hwnd, unsigned vk, int ks);
static void *(*g_focus)(int wh);

static struct ax_nat *nat_of(HWND hw)
{
    for (struct ax_nat *n = g_all; n; n = n->next)
        if (n->hw == hw || (hw && n->ed == hw))
            return n;
    return NULL;
}

/* ---- text: the component's bytes (UTF-8, lines ended by LF) and the control's characters (UTF-16, CR LF) ---- */

static long units(const char *s, long bytes, int many)
{
    long n = 0;
    for (long i = 0; i < bytes && s[i]; i++) {
        unsigned char ch = (unsigned char)s[i];
        if ((ch & 0xC0) != 0x80)
            n += ch >= 0xF0 || (many && ch == '\n') ? 2 : 1;
    }
    return n;
}

static long bytes_of(const char *s, long at, int many)
{
    long i = 0;
    while (s[i] && at > 0) {
        unsigned char ch = (unsigned char)s[i];
        at -= ch >= 0xF0 || (many && ch == '\n') ? 2 : 1;
        for (i++; ((unsigned char)s[i] & 0xC0) == 0x80; i++)
            ;
    }
    return i;
}

wchar_t *axn_wide(const char *s, long n, int many)
{
    char *t = malloc((size_t)n * 2 + 1);
    long k = 0;
    for (long i = 0; i < n; i++) {
        if (many && s[i] == '\n')
            t[k++] = '\r';
        t[k++] = s[i];
    }
    t[k] = 0;
    int len = MultiByteToWideChar(CP_UTF8, 0, t, (int)k, NULL, 0);
    wchar_t *w = malloc(((size_t)len + 1) * sizeof(*w));
    MultiByteToWideChar(CP_UTF8, 0, t, (int)k, w, len);
    w[len] = 0;
    free(t);
    return w;
}

static char *narrow(HWND hw)
{
    int n = GetWindowTextLengthW(hw);
    wchar_t *w = malloc(((size_t)n + 2) * sizeof(*w));
    n = GetWindowTextW(hw, w, n + 1);
    wchar_t *p = w;
    for (int i = 0; i < n; i++)
        if (w[i] != '\r')
            *p++ = w[i];
    *p = 0;
    int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *s = malloc((size_t)len + 1);
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s, len, NULL, NULL);
    free(w);
    return s;
}

/* ---- the edit field, the memo ---- */

static void edit_sel_seen(struct ax_nat *n, int tell)
{
    DWORD b = 0, e = 0;
    int many = n->many;
    if (!n->seen)
        return;
    SendMessageW(n->ed, EM_GETSEL, (WPARAM)&b, (LPARAM)&e);
    long at = (long)SendMessageW(n->ed, EM_GETCARETINDEX, 0, 0);
    long first = bytes_of(n->seen, (long)b, many), last = bytes_of(n->seen, (long)e, many);
    long a = first, c = last;
    if (b != e && at == (long)b)
        a = last, c = first;
    if (a == n->sa && c == n->sc)
        return;
    n->sa = a, n->sc = c;
    if (tell)
        axg_select(n->c, a, c);
}

/* the control's text is another, not by us: an input method, text dropped on it */
static void edit_taken(struct ax_nat *n)
{
    char *s = narrow(n->ed);
    free(n->seen);
    n->seen = s, n->nseen = strlen(s);
    n->sa = n->sc = -1;
    edit_sel_seen(n, 0);
    axg_changed(n->c, s, n->sa, n->sc);
}

static void edit_push(struct ax_nat *n, const struct nat_facts *f)
{
    int many = n->many;
    if (f->read_only != n->read_only) {
        n->read_only = f->read_only;
        SendMessageW(n->ed, EM_SETREADONLY, (WPARAM)f->read_only, 0);
        InvalidateRect(n->ed, NULL, TRUE);
    }
    if (f->password != n->password) {
        n->password = f->password;
        SendMessageW(n->ed, EM_SETPASSWORDCHAR, f->password == '*' ? 0x25CF : f->password, 0);
        InvalidateRect(n->ed, NULL, TRUE);
    }
    const char *hint = f->hint ? f->hint : "";
    if (!n->hint || strcmp(hint, n->hint)) {
        free(n->hint);
        n->hint = strdup(hint);
        if (!many) {
            wchar_t *w = axn_wide(hint, (long)strlen(hint), 0);
            SendMessageW(n->ed, EM_SETCUEBANNER, 1, (LPARAM)w);
            free(w);
        } else
            InvalidateRect(n->ed, NULL, TRUE);
    }
    const char *s = f->text ? f->text : "", *was = n->seen ? n->seen : "";
    size_t k = strlen(s);
    n->pushing++;
    if (!n->seen || k != n->nseen || memcmp(s, n->seen, k)) {
        /* the part that is another, in the old one's place: the view stays */
        size_t p = 0, e = 0, least = k < n->nseen ? k : n->nseen;
        while (p < least && s[p] == was[p])
            p++;
        while (p > 0 && (((unsigned char)s[p] & 0xC0) == 0x80 || ((unsigned char)was[p] & 0xC0) == 0x80))
            p--;
        while (e < least - p && s[k - 1 - e] == was[n->nseen - 1 - e])
            e++;
        while (e > 0 && ((unsigned char)s[k - e] & 0xC0) == 0x80)
            e--;
        long from = units(was, (long)p, many), to = from + units(was + p, (long)(n->nseen - p - e), many);
        wchar_t *w = axn_wide(s + p, (long)(k - p - e), many);
        SendMessageW(n->ed, EM_SETSEL, (WPARAM)from, (LPARAM)to);
        SendMessageW(n->ed, EM_REPLACESEL, TRUE, (LPARAM)w);
        free(w);
        char *copy = malloc(k + 1);
        memcpy(copy, s, k + 1);
        free(n->seen);
        n->seen = copy, n->nseen = k;
        n->sa = -1;
    }
    if (!f->can_undo && SendMessageW(n->ed, EM_CANUNDO, 1, 0))
        SendMessageW(n->ed, EM_EMPTYUNDOBUFFER, 0, 0);
    long a = f->at == f->b ? f->e : f->b, c = f->at;
    if (a != n->sa || c != n->sc) {
        SendMessageW(n->ed, EM_SETSEL, (WPARAM)units(n->seen, a, many), (LPARAM)units(n->seen, c, many));
        SendMessageW(n->ed, EM_SCROLLCARET, 0, 0);
        n->sa = a, n->sc = c;
    }
    n->pushing--;
}

/* a memo's hint: Windows shows one in a single line only */
static void edit_hint(struct ax_nat *n)
{
    if (!n->many || !n->hint || !n->hint[0] || n->nseen)
        return;
    HDC dc = GetDC(n->hw);
    HFONT was = SelectObject(dc, n->font ? n->font : (HFONT)aesw_ui_font());
    RECT r;
    SendMessageW(n->hw, EM_GETRECT, 0, (LPARAM)&r);
    wchar_t *w = axn_wide(n->hint, (long)strlen(n->hint), 0);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, GetSysColor(COLOR_GRAYTEXT));
    DrawTextW(dc, w, -1, &r, DT_NOPREFIX | DT_WORDBREAK);
    free(w);
    SelectObject(dc, was);
    ReleaseDC(n->hw, dc);
}

/* ---- a list box, a combo box ---- */

uint32_t axn_mixed(uint32_t h, const void *p, size_t n)
{
    const unsigned char *b = p;
    while (n--)
        h = (h ^ *b++) * 16777619u;
    return h;
}

static uint32_t row_number(struct ax_nat *n, const struct nat_facts *f, int i)
{
    uint32_t h = axn_mixed(2166136261u, f->items[i], strlen(f->items[i]));
    if (f->owner) {
        struct nat_row r;
        axg_row(n->c, i, &r);
        int look[4] = { r.flags & ~NR_SELECTED, (int)r.ink, (int)r.patch, r.own };
        h = axn_mixed(h, look, sizeof(look));
    }
    return h;
}

static void rows_push(struct ax_nat *n, const struct nat_facts *f)
{
    int combo = n->what == AXN_COMBO, k = f->nitems, p = 0, e = 0, least = k < n->nrows ? k : n->nrows, many;
    UINT add = combo ? CB_INSERTSTRING : LB_INSERTSTRING, del = combo ? CB_DELETESTRING : LB_DELETESTRING;
    uint32_t *now = malloc(((size_t)k + 1) * sizeof(*now));
    for (int i = 0; i < k; i++)
        now[i] = row_number(n, f, i);
    while (p < least && now[p] == n->rows[p])
        p++;
    while (e < least - p && now[k - 1 - e] == n->rows[n->nrows - 1 - e])
        e++;
    if (p + e != k || p + e != n->nrows) {
        int top = combo ? 0 : (int)SendMessageW(n->hw, LB_GETTOPINDEX, 0, 0);
        many = k + n->nrows - 2 * (p + e) > 3;
        if (many)
            SendMessageW(n->hw, WM_SETREDRAW, FALSE, 0);
        if (!p && !e && n->nrows)
            SendMessageW(n->hw, combo ? CB_RESETCONTENT : LB_RESETCONTENT, 0, 0);
        else
            for (int i = n->nrows - e - 1; i >= p; i--)
                SendMessageW(n->hw, del, (WPARAM)i, 0);
        for (int i = p; i < k - e; i++) {
            wchar_t *w = axn_wide(f->items[i], (long)strlen(f->items[i]), 0);
            SendMessageW(n->hw, add, (WPARAM)i, (LPARAM)w);
            free(w);
        }
        if (!combo)
            SendMessageW(n->hw, LB_SETTOPINDEX, (WPARAM)top, 0);
        if (many) {
            SendMessageW(n->hw, WM_SETREDRAW, TRUE, 0);
            InvalidateRect(n->hw, NULL, TRUE);
        }
        free(n->rows);
        n->rows = now, n->nrows = k;
        n->index = n->anchor = -2;          /* (its choice goes with what is deleted: given again) */
    } else
        free(now);
}

extern void axg_top(AxControl *c, int top);
static void list_push(struct ax_nat *n, const struct nat_facts *f)
{
    int top = f->top == n->top && n->nrows ? (int)SendMessageW(n->hw, LB_GETTOPINDEX, 0, 0) : f->top;     /* (scrolled there) */
    if (f->item_h != n->item_h) {
        n->item_h = f->item_h;
        SendMessageW(n->hw, LB_SETITEMHEIGHT, 0, f->item_h);
        InvalidateRect(n->hw, NULL, TRUE);
    }
    int colw = f->columns ? (n->w - 4) / f->columns : 0;
    if (colw != n->colw) {
        n->colw = colw;
        SendMessageW(n->hw, LB_SETCOLUMNWIDTH, (WPARAM)(colw > 0 ? colw : 1), 0);
    }
    if (n->stale)
        rows_push(n, f);
    if (!f->multi) {
        int is = (int)SendMessageW(n->hw, LB_GETCURSEL, 0, 0);
        if (f->index != is && (f->index != n->index || !n->pressed))
            SendMessageW(n->hw, LB_SETCURSEL, (WPARAM)f->index, 0);
        n->index = f->index;
    } else if (!n->pressed) {
        for (int i = 0; i < f->nitems; i++) {
            int on = (axg_flags(n->c, i) & NR_SELECTED) != 0;
            if (on != (SendMessageW(n->hw, LB_GETSEL, (WPARAM)i, 0) > 0))
                SendMessageW(n->hw, LB_SETSEL, (WPARAM)on, i);
        }
        int at = f->anchor >= 0 ? f->anchor : f->index;
        if (at >= 0 && at != n->anchor)
            SendMessageW(n->hw, LB_SETCARETINDEX, (WPARAM)at, FALSE);
        n->anchor = at;
    }
    if (!n->pressed) {
        if (top != (int)SendMessageW(n->hw, LB_GETTOPINDEX, 0, 0))
            SendMessageW(n->hw, LB_SETTOPINDEX, (WPARAM)top, 0);
        n->top = (int)SendMessageW(n->hw, LB_GETTOPINDEX, 0, 0);
        axg_top(n->c, n->top);
    }
}

static void combo_push(struct ax_nat *n, const struct nat_facts *f)
{
    if (f->item_h != n->item_h) {
        n->item_h = f->item_h;
        SendMessageW(n->hw, CB_SETITEMHEIGHT, 0, f->item_h);
    }
    if (f->count != n->count) {
        n->count = f->count;
        SendMessageW(n->hw, CB_SETMINVISIBLE, (WPARAM)f->count, 0);
    }
    if (n->stale)
        rows_push(n, f);
    if (f->index != n->index) {
        n->index = f->index;
        SendMessageW(n->hw, CB_SETCURSEL, (WPARAM)f->index, 0);
        if (n->ed) {                        /* (that wrote the row's text in its field) */
            free(n->seen);
            n->seen = narrow(n->ed), n->nseen = strlen(n->seen), n->sa = -1;
        }
    }
}

/* a row of ours: its box, its colour, a colour's patch, or the program's picture */
static void row_draw(struct ax_nat *n, const DRAWITEMSTRUCT *d)
{
    RECT r = d->rcItem;
    struct nat_row row;
    int i = (int)d->itemID, w = r.right - r.left, h = r.bottom - r.top, sel = (d->itemState & ODS_SELECTED) != 0;
    int off = !n->enabled || (d->itemState & ODS_DISABLED), field = (d->itemState & ODS_COMBOBOXEDIT) != 0;
    COLORREF ground = n->ground >= 0 ? (COLORREF)n->ground : GetSysColor(n->enabled ? COLOR_WINDOW : COLOR_BTNFACE);
    axg_row(n->c, i, &row);
    if (row.own && w > 0 && h > 0) {
        int pw = 0, ph = 0, state = (sel ? AX_ODSELECTED : 0) | (d->itemState & ODS_FOCUS ? AX_ODFOCUSED : 0) |
                                    (off ? AX_ODDISABLED : 0) | (row.flags & NR_CHECKED ? AX_ODCHECKED : 0) | (field ? AX_ODCOMBOEDIT : 0);
        uint32_t *px = axg_row_image(n->c, i, r.left + (n->what == AXN_LIST || field ? 2 : 0), r.top + (n->what == AXN_LIST || field ? 2 : 0), w, h, state, &pw, &ph);
        if (px) {
            BITMAPINFO bi;
            ZeroMemory(&bi, sizeof(bi));
            bi.bmiHeader.biSize = sizeof(bi.bmiHeader), bi.bmiHeader.biWidth = pw, bi.bmiHeader.biHeight = -ph;
            bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
            SetDIBitsToDevice(d->hDC, r.left, r.top, (DWORD)pw, (DWORD)ph, 0, 0, 0, (UINT)ph, px, &bi, DIB_RGB_COLORS);
            free(px);
            if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT))
                DrawFocusRect(d->hDC, &r);
            return;
        }
    }
    if (row.flags & NR_HEADER && !sel)
        ground = GetSysColor(COLOR_BTNFACE);
    HBRUSH b = CreateSolidBrush(sel ? GetSysColor(COLOR_HIGHLIGHT) : ground);
    FillRect(d->hDC, &r, b);
    DeleteObject(b);
    RECT t = r;
    t.left += 2;
    if (row.box && !(row.flags & NR_HEADER)) {
        HTHEME th = OpenThemeData(n->hw, L"BUTTON");
        SIZE z = { 13, 13 };
        int st = row.flags & NR_GRAYED ? CBS_MIXEDNORMAL : row.flags & NR_CHECKED ? CBS_CHECKEDNORMAL : CBS_UNCHECKEDNORMAL;
        if (off || (row.flags & NR_OFF))
            st += 3;                        /* (..DISABLED) */
        if (th)
            GetThemePartSize(th, d->hDC, BP_CHECKBOX, st, NULL, TS_DRAW, &z);
        RECT q = { t.left, r.top + (h - z.cy) / 2, t.left + z.cx, r.top + (h - z.cy) / 2 + z.cy };
        if (th) {
            DrawThemeBackground(th, d->hDC, BP_CHECKBOX, st, &q, NULL);
            CloseThemeData(th);
        } else
            DrawFrameControl(d->hDC, &q, DFC_BUTTON, DFCS_BUTTONCHECK | (row.flags & NR_CHECKED ? DFCS_CHECKED : 0) | (off ? DFCS_INACTIVE : 0));
        t.left += z.cx + 4;
    }
    if (row.patch >= 0) {
        RECT q = { t.left, r.top + 3, t.left + 22, r.bottom - 3 };
        HBRUSH pb = CreateSolidBrush((COLORREF)row.patch);
        FillRect(d->hDC, &q, pb);
        DeleteObject(pb);
        FrameRect(d->hDC, &q, GetStockObject(BLACK_BRUSH));
        t.left += 28;
    }
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, off || (row.flags & NR_OFF) ? GetSysColor(COLOR_GRAYTEXT) : sel ? GetSysColor(COLOR_HIGHLIGHTTEXT) :
                 row.ink >= 0 ? (COLORREF)row.ink : n->ink >= 0 ? (COLORREF)n->ink : GetSysColor(COLOR_WINDOWTEXT));
    wchar_t *w16 = axn_wide(row.text, (long)strlen(row.text), 0);
    DrawTextW(d->hDC, w16, -1, &t, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    free(w16);
    if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT))
        DrawFocusRect(d->hDC, &r);
}

static DWORD list_style(const struct nat_facts *f, DWORD *ex)
{
    *ex = f->border ? WS_EX_CLIENTEDGE : 0;
    return WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_HASSTRINGS |
           (f->columns ? WS_HSCROLL | LBS_MULTICOLUMN : WS_VSCROLL) | (f->owner ? LBS_OWNERDRAWFIXED : 0) |
           (f->multi == 2 ? LBS_EXTENDEDSEL : f->multi ? LBS_MULTIPLESEL : 0);
}

static DWORD combo_style(const struct nat_facts *f, DWORD *ex)
{
    *ex = 0;
    return WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_VSCROLL | CBS_AUTOHSCROLL | CBS_HASSTRINGS |
           (f->fixed ? CBS_DROPDOWNLIST : CBS_DROPDOWN) | (f->owner ? CBS_OWNERDRAWFIXED : 0);
}

static DWORD edit_style(const struct nat_facts *f, DWORD *ex)
{
    DWORD s = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS;
    *ex = f->border ? WS_EX_CLIENTEDGE : 0;
    s |= f->align == 1 ? ES_CENTER : f->align == 2 ? ES_RIGHT : ES_LEFT;
    if (!f->many)
        return s | ES_AUTOHSCROLL;
    s |= ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN;
    if (!f->wrap)
        s |= ES_AUTOHSCROLL;
    if (f->bars & 1)
        s |= WS_HSCROLL;
    if (f->bars & 2)
        s |= WS_VSCROLL;
    return s;
}

/* ---- the control's window, the box ---- */

static int is_mouse(UINT m)
{
    return (m >= WM_MOUSEFIRST && m <= WM_MBUTTONDBLCLK) || m == WM_MOUSEWHEEL || m == WM_MOUSEHWHEEL;
}

static LRESULT CALLBACK ctl_proc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
    struct ax_nat *n = nat_of(hw);
    if (!n)
        return DefWindowProcW(hw, m, wp, lp);
    WNDPROC was = hw == n->hw ? n->was : n->edwas;
    if (m == WM_CAPTURECHANGED && n->down && (HWND)lp != hw) {      /* let go elsewhere: the AES is told */
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(hw, &p);
        for (int b = 1; b <= 2; b++)
            if (n->down & b)
                aesw_child_mouse(hw, b == 1 ? WM_LBUTTONUP : WM_RBUTTONUP, 0, MAKELPARAM(p.x, p.y));
        n->down = 0;
    }
    if (m == WM_NOTIFY && n->what == AXN_VIEWLIST) {
        LRESULT r = CallWindowProcW(was, hw, m, wp, lp);
        if (nat_of(hw) == n && axv_header(n, (NMHDR *)lp))
            return 1;
        return r;
    }
    if (m == WM_NCHITTEST && AXN_AIR(n->what))
        return HTTRANSPARENT;
    if (m == WM_NCHITTEST && n->what == AXN_LINK)
        return HTCLIENT;                    /* (it is clear itself beside its links) */
    if (m == BM_CLICK && AXN_BTN(n->what)) {       /* a screen reader's */
        axg_later(n->c, AXG_CLICKED);
        return 0;
    }
    if (m == WM_ERASEBKGND && AXN_CLEAR(n->what)) {
        axn_ground_draw(n, (HDC)wp, hw);
        return 1;
    }
    if (n->what == AXN_HOTKEY && (m == WM_KEYUP || m == WM_SYSKEYUP)) {
        LRESULT r = CallWindowProcW(was, hw, m, wp, lp);
        if (nat_of(hw) == n && GetKeyState(VK_SHIFT) >= 0 && GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_MENU) >= 0)
            axn_update(n);                  /* (the shifts let go, no key with them: what it had) */
        return r;
    }
    if (hw != n->ed && !is_mouse(m) && m != WM_SETCURSOR && m != WM_SETFOCUS && m != WM_CONTEXTMENU && m != WM_CHAR)
        return CallWindowProcW(was, hw, m, wp, lp);
    if (is_mouse(m)) {
        if (aesw_mouse_off())
            return 0;                       /* (a scripted run: the real mouse is not its) */
        if (n->what == AXN_COMBO && hw == n->hw && (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK)) {
            /* its arrow: the form drops the list (OnDropDown fills it first); its release is the list's then */
            aesw_child_mouse(hw, WM_LBUTTONDOWN, wp, lp);
            aesw_child_mouse(hw, WM_LBUTTONUP, 0, lp);
            return 0;
        }
        int ours = (n->what == AXN_TREE || n->what == AXN_VIEWLIST || n->what == AXN_TABS || n->what == AXN_TOOLBAR || n->what == AXN_SCROLL || AXN_BTN(n->what)) && m >= WM_LBUTTONDOWN && m <= WM_MBUTTONDBLCLK;
        if (ours && (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK || m == WM_RBUTTONDOWN))
            SetCapture(hw);
        if (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK)
            n->pressed = !ours, n->down |= 1;
        else if (m == WM_RBUTTONDOWN || m == WM_RBUTTONDBLCLK)
            n->down |= 2;
        else if (m == WM_LBUTTONUP)
            n->down &= ~1;
        else if (m == WM_RBUTTONUP)
            n->down &= ~2;
        aesw_child_mouse(hw, m, wp, lp);
        if (ours) {                         /* (what a press does, the component says: OnChanging, OnExpanding first) */
            if (!n->down && GetCapture() == hw)
                ReleaseCapture();
            return 0;
        }
        if (m == WM_MOUSEWHEEL || m == WM_MOUSEHWHEEL)
            return 0;                       /* the form's: OnMouseWheel, then the component scrolls (axn_scroll) */
        LRESULT r = CallWindowProcW(was, hw, m, wp, lp);
        if (nat_of(hw) == n && hw == n->ed && (m != WM_MOUSEMOVE || GetCapture() == hw))
            edit_sel_seen(n, 1);
        return r;
    }
    switch (m) {
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT)         /* the component's Cursor, the program's busy one: the AES's */
            return SendMessageW(GetAncestor(hw, GA_ROOT), m, wp, lp);
        break;
    case WM_SETFOCUS:
        if (!axg_has_keys(n->c))
            axg_later(n->c, AXG_FOCUS);     /* (not by the form: a screen reader) */
        break;
    case WM_CONTEXTMENU:
        if (axg_has_menu(n->c))
            return 0;                       /* the program's: the form shows it, of the button */
        break;
    case WM_CHAR:                           /* an input method's, the emoji panel's: the form's first, as a key's */
        return SendMessageW(GetAncestor(hw, GA_ROOT), m, wp, lp);
    case WM_CUT: axg_later(n->c, AXG_CUT); return 0;
    case WM_PASTE: axg_later(n->c, AXG_PASTE); return 0;
    case WM_CLEAR: axg_later(n->c, AXG_CLEAR); return 0;
    case WM_UNDO: case EM_UNDO: axg_later(n->c, AXG_UNDO); return TRUE;
    case WM_PAINT: {
        LRESULT r = CallWindowProcW(was, hw, m, wp, lp);
        edit_hint(n);
        return r;
    }
    case EM_SETSEL: {
        LRESULT r = CallWindowProcW(was, hw, m, wp, lp);
        if (!n->pushing)                    /* (Select All of its menu, a screen reader) */
            edit_sel_seen(n, 1);
        return r;
    }
    }
    return CallWindowProcW(was, hw, m, wp, lp);
}

static LRESULT CALLBACK box_proc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
    struct ax_nat *n = (struct ax_nat *)GetWindowLongPtrW(hw, GWLP_USERDATA);
    if (is_mouse(m)) {                      /* a control that is not enabled leaves it to its parent */
        if (!aesw_mouse_off())
            aesw_child_mouse(hw, m, wp, lp);
        return 0;
    }
    switch (m) {
    case WM_NCHITTEST:
        if (n && AXN_AIR(n->what))
            return HTTRANSPARENT;
        break;
    case WM_HSCROLL: case WM_VSCROLL:
        if (n && (HWND)lp == n->hw)
            axb_scrolled(n, wp);
        return 0;
    case WM_SIZE:
        if (n && n->hw && AXN_BAR(n->what))
            axb_fit(n, LOWORD(lp), HIWORD(lp));
        else if (n && n->hw && AXN_BTN(n->what))
            axk_fit(n, LOWORD(lp), HIWORD(lp));
        else if (n && n->hw)
            MoveWindow(n->hw, 0, 0, LOWORD(lp), HIWORD(lp), TRUE);
        return 0;
    case WM_SETCURSOR:
        return SendMessageW(GetAncestor(hw, GA_ROOT), m, wp, lp);
    case WM_ERASEBKGND:
        if (n && AXN_CLEAR(n->what))
            axn_ground_draw(n, (HDC)wp, hw);
        return 1;
    case WM_COMMAND:
        if (!n || (HWND)lp != n->hw || n->pushing)
            return 0;
        if (n->what == AXN_EDIT) {
            if (HIWORD(wp) == EN_CHANGE && n->seen)
                edit_taken(n);
        } else if (n->what == AXN_LIST) {
            if (HIWORD(wp) == LBN_SELCHANGE)
                axg_later(n->c, AXG_LIST);
        } else if (n->what != AXN_COMBO) {
            ;                               /* (a radio button that has the focus clicks: not news) */
        } else if (HIWORD(wp) == CBN_EDITCHANGE) {
            if (n->ed && n->seen)
                edit_taken(n);
        } else if (HIWORD(wp) == CBN_SELENDOK) {
            n->picked = (int)SendMessageW(n->hw, CB_GETCURSEL, 0, 0);
            axg_later(n->c, AXG_PICK);
        } else if (HIWORD(wp) == CBN_SELENDCANCEL)
            n->index = -2;                  /* (the arrows moved it: the component's again) */
        else if (HIWORD(wp) == CBN_CLOSEUP)
            axg_later(n->c, AXG_CLOSEUP);
        return 0;
    case WM_NOTIFY: {
        LRESULT r = 0;
        if (n && AXN_VIEW(n->what) && ((NMHDR *)lp)->hwndFrom == n->hw && axv_notify(n, (NMHDR *)lp, &r))
            return r;
        if (n && AXN_BAR(n->what) && ((NMHDR *)lp)->hwndFrom == n->hw && axb_notify(n, (NMHDR *)lp, &r))
            return r;
        if (n && AXN_OWN(n->what) && ((NMHDR *)lp)->hwndFrom == n->hw && axd_notify(n, (NMHDR *)lp, &r))
            return r;
        break;
    }
    case WM_DRAWITEM:
        if (n && n->what == AXN_STATUS)
            axb_draw(n, (const DRAWITEMSTRUCT *)lp);
        else if (n)
            row_draw(n, (const DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_MEASUREITEM:
        ((MEASUREITEMSTRUCT *)lp)->itemHeight = n && n->item_h > 0 ? (UINT)n->item_h : 17;
        return TRUE;
    case WM_CTLCOLORBTN: case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: case WM_CTLCOLORLISTBOX: {
        if (n && AXN_CLEAR(n->what)) {
            SetBkMode((HDC)wp, TRANSPARENT);
            if (n->ink >= 0 && n->enabled)
                SetTextColor((HDC)wp, (COLORREF)n->ink);
            return (LRESULT)axn_ground_brush(n);
        }
        if (!n || (!n->enabled && n->ground < 0))
            break;
        HDC dc = (HDC)wp;
        COLORREF g = n->ground >= 0 ? (COLORREF)n->ground : GetSysColor(COLOR_WINDOW);
        SetTextColor(dc, n->ink >= 0 ? (COLORREF)n->ink : GetSysColor(COLOR_WINDOWTEXT));
        SetBkColor(dc, g);
        if (n->ground < 0)
            return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
        if (!n->brush)
            n->brush = CreateSolidBrush(g);
        return (LRESULT)n->brush;
    }
    }
    return DefWindowProcW(hw, m, wp, lp);
}

/* every key the form's first; an input method's and the shifts alone stay */
static int keys(void *hwnd, unsigned vk, int ks)
{
    if (!nat_of((HWND)hwnd))
        return g_keys ? g_keys(hwnd, vk, ks) : 0;
    return !(vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN || vk == VK_PROCESSKEY ||
             vk == VK_CAPITAL || vk == VK_NUMLOCK || vk == VK_SCROLL);
}

static struct ax_nat *keyed(int wh)
{
    for (struct ax_nat *n = g_all; n; n = n->next)
        if (n->wh == wh && n->shown && axg_has_keys(n->c))
            return n;
    return NULL;
}

static void *focus_child(int wh)
{
    struct ax_nat *n = keyed(wh);
    return n ? (void *)(n->ed ? n->ed : n->hw) : g_focus ? g_focus(wh) : NULL;
}

static void ready(void)
{
    static int done;
    if (done)
        return;
    done = 1;
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = box_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = BOX;
    RegisterClassW(&wc);
    g_keys = aesw_child_keys, aesw_child_keys = keys;
    g_focus = aesw_focus_child, aesw_focus_child = focus_child;
}

static DWORD hot_style(DWORD *ex)
{
    *ex = WS_EX_CLIENTEDGE;
    return WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS;
}

/* the keys its component has (it takes none itself: every key is the form's first; the shifts alone it shows as they are
 * held) */
static void hot_push(struct ax_nat *n)
{
    int k = ax_hot_key(n->c), vk = k & 0xFF;
    WORD w = (WORD)(vk | ((k & 0x2000 ? HOTKEYF_SHIFT : 0) | (k & 0x4000 ? HOTKEYF_CONTROL : 0) | (k & 0x8000 ? HOTKEYF_ALT : 0) |
                          ((vk >= VK_PRIOR && vk <= VK_DOWN) || vk == VK_INSERT || vk == VK_DELETE ? HOTKEYF_EXT : 0)) << 8);
    if (w != (WORD)SendMessageW(n->hw, HKM_GETHOTKEY, 0, 0))
        SendMessageW(n->hw, HKM_SETHOTKEY, w, 0);
}

static DWORD style_of(const struct ax_nat *n, const struct nat_facts *f, DWORD *ex)
{
    return AXN_BTN(n->what) ? axk_style(n, ex) : AXN_BAR(n->what) ? axb_style(n, ex) : AXN_OWN(n->what) ? axd_style(n, ex) : AXN_VIEW(n->what) ? axv_style(n, f, ex) : n->what == AXN_HOTKEY ? hot_style(ex) : n->what == AXN_LIST ? list_style(f, ex) : n->what == AXN_COMBO ? combo_style(f, ex) : edit_style(f, ex);
}

static int has_focus(const struct ax_nat *n)
{
    HWND f = GetFocus();
    return f && (f == n->hw || f == n->ed);
}

/* its window, in the style its component asks for */
static int make(struct ax_nat *n, DWORD style, DWORD ex)
{
    HWND old = n->hw, hw;
    DWORD icc = 0;
    const wchar_t *bar = AXN_BTN(n->what) ? axk_class(n->what, &icc) : AXN_BAR(n->what) ? axb_class(n->what, &icc) : NULL;
    n->style = style, n->ex = ex;
    n->hw = n->ed = NULL;
    if (old)
        DestroyWindow(old);
    hw = aesw_common(ex, bar ? bar : AXN_OWN(n->what) ? axd_class(n->what) : AXN_VIEW(n->what) ? axv_class(n->what) : n->what == AXN_HOTKEY ? HOTKEY_CLASSW : n->what == AXN_LIST ? L"LISTBOX" : n->what == AXN_COMBO ? L"COMBOBOX" : L"EDIT", style, n->box,
                     bar ? icc : n->what == AXN_HOTKEY ? ICC_HOTKEY_CLASS : AXN_OWN(n->what) ? ICC_DATE_CLASSES : n->what == AXN_TREE ? ICC_TREEVIEW_CLASSES : AXN_VIEW(n->what) ? ICC_LISTVIEW_CLASSES : 0);
    if (!hw)
        return 0;
    RECT r;
    GetClientRect(n->box, &r);
    MoveWindow(hw, 0, 0, r.right, r.bottom, FALSE);
    n->hw = hw;
    n->was = (WNDPROC)SetWindowLongPtrW(hw, GWLP_WNDPROC, (LONG_PTR)ctl_proc);
    n->ed = n->what == AXN_EDIT ? hw : NULL;
    if (n->what == AXN_COMBO && !(style & 1 && style & 2)) {     /* (CBS_DROPDOWN: its own edit field) */
        COMBOBOXINFO ci = { sizeof(ci) };
        if (GetComboBoxInfo(hw, &ci) && ci.hwndItem) {
            n->ed = ci.hwndItem;
            n->edwas = (WNDPROC)SetWindowLongPtrW(n->ed, GWLP_WNDPROC, (LONG_PTR)ctl_proc);
        }
    }
    n->many = n->what == AXN_EDIT && (style & ES_MULTILINE);
    free(n->rows);
    n->rows = NULL, n->nrows = 0, n->index = n->anchor = -2, n->top = n->item_h = n->colw = n->count = n->field_h = 0;
    n->looked = 0, n->enabled = 1, n->read_only = 0, n->password = 0;
    free(n->seen), free(n->hint);
    n->seen = n->hint = NULL, n->nseen = 0, n->sa = n->sc = -1;
    if (n->ed)
        SendMessageW(n->ed, EM_SETLIMITTEXT, 0, 0);
    memset(&n->date, 0, sizeof(n->date));
    free(n->format);
    n->format = NULL;
    n->stale = 1;
    if (AXN_VIEW(n->what))
        axv_made(n);
    if (AXN_BAR(n->what))
        axb_made(n);
    if (AXN_BTN(n->what))
        axk_made(n);
    return 1;
}

struct ax_nat *axn_new(AxControl *c, int what, short whandle)
{
    HWND parent = aesw_window_hwnd(whandle, NULL, NULL);
    if (!parent)
        return NULL;
    ready();
    struct ax_nat *n = calloc(1, sizeof(*n));
    n->c = c, n->what = what, n->wh = whandle;
    n->box = CreateWindowExW(WS_EX_NOPARENTNOTIFY, BOX, L"", WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 0, 0, parent,
                             NULL, GetModuleHandleW(NULL), NULL);
    SetWindowLongPtrW(n->box, GWLP_USERDATA, (LONG_PTR)n);
    n->next = g_all, g_all = n;
    struct nat_facts f;
    DWORD ex, style;
    axg_facts(c, &f);
    style = style_of(n, &f, &ex);
    if (!make(n, style, ex)) {
        axn_free(n);
        return NULL;
    }
    return n;
}

void axn_free(struct ax_nat *n)
{
    for (struct ax_nat **p = &g_all; *p; p = &(*p)->next)
        if (*p == n) {
            *p = n->next;
            break;
        }
    SetWindowLongPtrW(n->box, GWLP_USERDATA, 0);
    HWND aes = GetAncestor(n->box, GA_ROOT);
    if (has_focus(n))
        SetFocus(aes);
    if (n->ed && n->ed != n->hw)
        SetWindowLongPtrW(n->ed, GWLP_WNDPROC, (LONG_PTR)n->edwas);
    if (n->hw)
        SetWindowLongPtrW(n->hw, GWLP_WNDPROC, (LONG_PTR)n->was);
    DestroyWindow(n->box);
    if (n->font)
        DeleteObject(n->font);
    if (n->brush)
        DeleteObject(n->brush);
    if (n->cut)
        DeleteObject(n->cut);
    free(n->seen);
    free(n->hint);
    free(n->rows);
    axv_free(n);
    axb_free(n);
    axn_images_drop(n->btn_images);
    if (n->back)
        DeleteObject(n->back);
    if (n->back_brush)
        DeleteObject(n->back_brush);
    free(n->format);
    free(n);
}

static void look(struct ax_nat *n, const struct nat_facts *f)
{
    if (!n->looked || f->own != n->own || (f->own && (f->points != n->points || f->style != n->fstyle || strcmp(f->family, n->family)))) {
        HFONT was = n->font;
        n->own = f->own, n->points = f->points, n->fstyle = f->style, n->font = NULL;
        snprintf(n->family, sizeof(n->family), "%s", f->family);
        if (f->own) {
            wchar_t face[LF_FACESIZE];
            MultiByteToWideChar(CP_UTF8, 0, f->family, -1, face, LF_FACESIZE);
            face[LF_FACESIZE - 1] = 0;
            n->font = CreateFontW(-(f->points * 96 + 36) / 72, 0, 0, 0, f->style & 1 ? FW_BOLD : FW_NORMAL, (f->style & 2) != 0,
                                  (f->style & 4) != 0, (f->style & 8) != 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
        }
        SendMessageW(n->hw, WM_SETFONT, (WPARAM)(n->font ? n->font : (HFONT)aesw_ui_font()), TRUE);
        if (was)
            DeleteObject(was);
    }
    if (!n->looked || f->ink != n->ink || f->ground != n->ground) {
        n->ink = f->ink, n->ground = f->ground;
        if (n->brush)
            DeleteObject(n->brush);
        n->brush = NULL;
        if (AXN_VIEW(n->what))
            axv_look(n);
        InvalidateRect(n->hw, NULL, TRUE);
    }
    if (f->enabled != n->enabled) {
        n->enabled = f->enabled;
        EnableWindow(n->hw, f->enabled);
    }
    n->looked = 1;
}

void axn_update(struct ax_nat *n)
{
    struct nat_facts f;
    DWORD ex, style;
    axg_facts(n->c, &f);
    style = style_of(n, &f, &ex);
    if (style != n->style || ex != n->ex) {
        int had = has_focus(n);
        make(n, style, ex);
        if (had)
            SetFocus(n->ed ? n->ed : n->hw);
    }
    if (!n->hw)
        return;
    n->pushing++;
    look(n, &f);
    if (AXN_BTN(n->what))
        axk_push(n);
    else if (AXN_BAR(n->what))
        axb_push(n);
    else if (AXN_OWN(n->what))
        axd_push(n);
    else if (AXN_VIEW(n->what))
        axv_push(n, &f);
    else if (n->what == AXN_LIST)
        list_push(n, &f);
    else if (n->what == AXN_COMBO)
        combo_push(n, &f);
    else if (n->what == AXN_HOTKEY)
        hot_push(n);
    if (n->ed && f.text)
        edit_push(n, &f);
    n->stale = 0;
    n->pushing--;
}

void axn_stale(struct ax_nat *n) { n->stale = 1; }

void axn_place(struct ax_nat *n, short whandle, int shown, int x, int y, int w, int h)
{
    short wx = 0, wy = 0;
    HWND parent = shown ? aesw_window_hwnd(whandle, &wx, &wy) : NULL;
    if (!parent || w <= 0 || h <= 0) {
        if (n->shown) {
            n->shown = 0;
            if (has_focus(n))
                SetFocus(GetAncestor(n->box, GA_ROOT));
            ShowWindow(n->box, SW_HIDE);
        }
        return;
    }
    if (n->wh != whandle) {
        SetParent(n->box, parent);
        n->wh = whandle, n->x = -32768;
    }
    x -= wx, y -= wy;
    if (x != n->x || y != n->y || w != n->w || h != n->h || !n->shown) {
        SetWindowPos(n->box, HWND_TOP, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        n->x = x, n->y = y, n->w = w, n->h = h, n->shown = 1;
    }
    if (n->what == AXN_COMBO && h != n->field_h) {  /* its field as high as the component (the control adds its frame) */
        RECT r;
        n->field_h = h;
        for (int i = 0, in = h - 6; i < 2; i++) {
            SendMessageW(n->hw, CB_SETITEMHEIGHT, (WPARAM)-1, in > 1 ? in : 1);
            GetWindowRect(n->hw, &r);
            in += h - (r.bottom - r.top);
        }
    }
}

void axn_clip(struct ax_nat *n, const short *at, const short (*in)[4], int nin, const short (*over)[4], int nover)
{
    HRGN all = NULL;
    if (nin >= 0 || nover) {
        int ox = at[0], oy = at[1];
        all = CreateRectRgn(0, 0, 0, 0);
        for (int i = 0; i < (nin < 0 ? 1 : nin); i++) {
            HRGN one = CreateRectRgn(in[i][0] - ox, in[i][1] - oy, in[i][0] - ox + in[i][2], in[i][1] - oy + in[i][3]);
            CombineRgn(all, all, one, RGN_OR);
            DeleteObject(one);
        }
        for (int i = 0; i < nover; i++) {
            HRGN one = CreateRectRgn(over[i][0] - ox, over[i][1] - oy, over[i][0] - ox + over[i][2], over[i][1] - oy + over[i][3]);
            CombineRgn(all, all, one, RGN_DIFF);
            DeleteObject(one);
        }
    }
    if ((!all && !n->cut) || (all && n->cut && EqualRgn(all, n->cut))) {
        if (all)
            DeleteObject(all);
        return;
    }
    if (n->cut)
        DeleteObject(n->cut);
    n->cut = all;
    HRGN give = NULL;
    if (all) {
        give = CreateRectRgn(0, 0, 0, 0);
        CombineRgn(give, all, NULL, RGN_COPY);
    }
    SetWindowRgn(n->box, give, TRUE);       /* (the region is the window's now) */
}

void axn_focus(short whandle)
{
    HWND aes = aesw_window_hwnd(whandle, NULL, NULL), has = GetFocus();
    if (!aes || !has || (has != aes && !IsChild(aes, has)))
        return;                             /* another window's: as this one is activated (aesw_focus_child) */
    struct ax_nat *n = keyed(whandle);
    if (n) {
        if (has != n->hw && has != n->ed)
            SetFocus(n->ed ? n->ed : n->hw);
    } else if (nat_of(has)) {
        SetFocus(aes);
    }
}

int axn_pointed(struct ax_nat *n, int end)
{
    int was = n->pressed;
    if (end)
        n->pressed = 0;
    return was;
}

int axn_nav(struct ax_nat *n, unsigned vk, int ks)
{
    BYTE keep[256], now[256];
    if (!n->shown || !GetKeyboardState(keep))
        return 0;
    memcpy(now, keep, sizeof(now));
    now[VK_SHIFT] = ks & 3 ? 0x80 : 0, now[VK_CONTROL] = ks & 4 ? 0x80 : 0, now[VK_MENU] = 0;
    SetKeyboardState(now);                  /* (the control asks for the shifts: as they were with the key) */
    if (n->what == AXN_EDIT || !n->ed || axn_dropped(n))
        CallWindowProcW(n->was, n->hw, WM_KEYDOWN, vk, 1);
    else
        CallWindowProcW(n->edwas, n->ed, WM_KEYDOWN, vk, 1);
    SetKeyboardState(keep);
    if (n->ed)
        edit_sel_seen(n, 1);
    return 1;
}

int axn_key(struct ax_nat *n, unsigned vk, unsigned ch, int ks)
{
    BYTE keep[256], now[256];
    if (!n->shown || !GetKeyboardState(keep))
        return 0;
    memcpy(now, keep, sizeof(now));
    now[VK_SHIFT] = ks & 3 ? 0x80 : 0, now[VK_CONTROL] = ks & 4 ? 0x80 : 0, now[VK_MENU] = ks & 8 ? 0x80 : 0;
    SetKeyboardState(now);
    if (vk) {
        CallWindowProcW(n->was, n->hw, ks & 8 ? WM_SYSKEYDOWN : WM_KEYDOWN, vk, ks & 8 ? 0x20000001 : 1);
        if (nat_of(n->hw) == n)
            CallWindowProcW(n->was, n->hw, ks & 8 ? WM_SYSKEYUP : WM_KEYUP, vk, (LPARAM)0xC0000001);
    } else
        CallWindowProcW(n->was, n->hw, WM_CHAR, ch, 1);
    SetKeyboardState(keep);
    return 1;
}

void axn_scroll(struct ax_nat *n, int lines)
{
    if (n->what == AXN_VIEWLIST)            /* (icons: down; a list: its columns, sideways) */
        SendMessageW(n->hw, LVM_SCROLL, (WPARAM)((n->style & LVS_TYPEMASK) == LVS_LIST ? lines : 0), lines * 16);
    else
        SendMessageW(n->hw, EM_LINESCROLL, 0, lines);
}

void axn_list(struct ax_nat *n, int *top, int *at, unsigned char *flags, int nflags)
{
    if (n->nrows <= 0)
        return;                             /* (not given them yet) */
    if (top)
        *top = n->top = (int)SendMessageW(n->hw, LB_GETTOPINDEX, 0, 0);
    if (at)
        *at = (int)SendMessageW(n->hw, n->style & (LBS_EXTENDEDSEL | LBS_MULTIPLESEL) ? LB_GETCARETINDEX : LB_GETCURSEL, 0, 0);
    for (int i = 0; flags && i < nflags; i++)
        flags[i] = SendMessageW(n->hw, LB_GETSEL, (WPARAM)i, 0) > 0;
}

int axn_picked(struct ax_nat *n) { return n->picked; }
int axn_dropped(const struct ax_nat *n) { return n->what == AXN_COMBO && SendMessageW(n->hw, CB_GETDROPPEDSTATE, 0, 0); }

void axn_drop(struct ax_nat *n, int on)
{
    SendMessageW(n->hw, CB_SHOWDROPDOWN, (WPARAM)on, 0);
}

int axn_covers(const struct ax_nat *n) { return n->shown && !n->cut && n->what != AXN_TABS && n->what != AXN_TOOLBAR; }

void axn_post(short whandle)
{
    aesw_post(AX_WM_NATIVE, whandle, 0, 0, 0, 0);
}
#endif
