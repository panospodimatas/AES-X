/* AESXCL on Windows: Windows's own tabs, status bar, tool bar, progress bar, track bar, up-down and scroll bar over the
 * components' (ax_nat.h).  The track bar and the up-down have the mouse themselves; what a press does on the others
 * the component says, and it is shown here.  What is seen through them (a track bar's ground, a tool bar's) is a
 * copy of what the AES drew there.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef _WIN32
#include "ax_natw.h"

extern void *aesw_dc(void);

const wchar_t *axb_class(int what, DWORD *icc)
{
    *icc = ICC_BAR_CLASSES;
    switch (what) {
    case AXN_TABS: *icc = ICC_TAB_CLASSES; return WC_TABCONTROLW;
    case AXN_STATUS: return STATUSCLASSNAMEW;
    case AXN_TOOLBAR: return TOOLBARCLASSNAMEW;
    case AXN_PROGRESS: *icc = ICC_PROGRESS_CLASS; return PROGRESS_CLASSW;
    case AXN_TRACK: return TRACKBAR_CLASSW;
    case AXN_UPDOWN: *icc = ICC_UPDOWN_CLASS; return UPDOWN_CLASSW;
    default: *icc = ICC_STANDARD_CLASSES; return L"SCROLLBAR";
    }
}

DWORD axb_style(const struct ax_nat *n, DWORD *ex)
{
    struct nat_bar b;
    DWORD s = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS;
    *ex = 0;
    axg_bar(n->c, &b);
    switch (n->what) {
    case AXN_TABS:
        return s | WS_CLIPCHILDREN | (b.multiline ? TCS_MULTILINE : 0) | (b.tab_style ? TCS_BUTTONS : 0) |
               (b.tab_style == 2 ? TCS_FLATBUTTONS : 0) | (b.tab_w ? TCS_FIXEDWIDTH : 0) | (b.hot_track ? TCS_HOTTRACK : 0);
    case AXN_STATUS:
        return s | CCS_NOPARENTALIGN | CCS_NORESIZE | CCS_NODIVIDER | (b.grip ? SBARS_SIZEGRIP : 0);
    case AXN_TOOLBAR:
        return s | CCS_NOPARENTALIGN | CCS_NORESIZE | CCS_NODIVIDER | TBSTYLE_FLAT | TBSTYLE_TRANSPARENT | (b.list ? TBSTYLE_LIST : 0) |
               (b.rows > 1 ? TBSTYLE_WRAPABLE : 0);
    case AXN_PROGRESS:
        return s | (b.vert ? PBS_VERTICAL : 0);
    case AXN_TRACK:
        return s | (b.vert ? TBS_VERT : TBS_HORZ) | (b.tick_style == 1 ? TBS_AUTOTICKS : b.tick_style ? 0 : TBS_NOTICKS) |
               (b.tick_marks == 2 ? TBS_BOTH : b.tick_marks ? TBS_TOP : 0) | (b.s1 > b.s0 ? TBS_ENABLESELRANGE : 0);
    case AXN_UPDOWN:
        return s | (b.vert ? 0 : UDS_HORZ);
    default:
        return s | (b.vert ? SBS_VERT : SBS_HORZ);
    }
}

void axb_free(struct ax_nat *n)
{
    free(n->tabs);
    n->tabs = NULL, n->ntabs = 0;
    memset(&n->bar, 0, sizeof(n->bar));
    n->bar_look = 0;
}

void axb_made(struct ax_nat *n)
{
    axb_free(n);
    n->bar.pos = -2147483647 - 1, n->bar.index = -2;
    if (n->what == AXN_UPDOWN) {
        UDACCEL one = { 0, 1 };
        SendMessageW(n->hw, UDM_SETRANGE32, 0, 2);
        SendMessageW(n->hw, UDM_SETPOS32, 0, 1);
        SendMessageW(n->hw, UDM_SETACCEL, 1, (LPARAM)&one);
    } else if (n->what == AXN_TOOLBAR) {
        SendMessageW(n->hw, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
        SendMessageW(n->hw, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_DRAWDDARROWS);
    }
}

/* where it is in its box: a tool bar begins at its first button, tabs have a pane under them that is not seen */
void axb_fit(struct ax_nat *n, int w, int h)
{
    if (n->what == AXN_TABS)
        MoveWindow(n->hw, 0, 0, w, n->bar.h > h ? n->bar.h : h, TRUE);
    else if (n->what == AXN_TOOLBAR)
        MoveWindow(n->hw, n->bar.left, n->bar.top, w - n->bar.left, h - n->bar.top, TRUE);
    else
        MoveWindow(n->hw, 0, 0, w, h, TRUE);
}

static void fit_now(struct ax_nat *n)
{
    RECT r;
    GetClientRect(n->box, &r);
    axb_fit(n, r.right, r.bottom);
}

/* ---- each one's numbers ---- */

static void track_push(struct ax_nat *n, const struct nat_bar *b)
{
    const struct nat_bar *is = &n->bar;
    int other = b->lo != is->lo || b->hi != is->hi || !n->bar_look;
    if (other) {
        SendMessageW(n->hw, TBM_SETRANGEMIN, FALSE, b->lo);
        SendMessageW(n->hw, TBM_SETRANGEMAX, TRUE, b->hi);
    }
    if (b->page != is->page || other)
        SendMessageW(n->hw, TBM_SETPAGESIZE, 0, b->page);
    if (b->line != is->line || other)
        SendMessageW(n->hw, TBM_SETLINESIZE, 0, b->line);
    if (b->tick_style == 1 && (b->freq != is->freq || other))
        SendMessageW(n->hw, TBM_SETTICFREQ, (WPARAM)b->freq, 0);
    if (b->tick_style == 2 && (b->nticks != is->nticks || other)) {
        SendMessageW(n->hw, TBM_CLEARTICS, TRUE, 0);
        for (int i = 0; i < b->nticks; i++)
            SendMessageW(n->hw, TBM_SETTIC, 0, b->ticks[i]);
    }
    if (b->s1 > b->s0 && (b->s0 != is->s0 || b->s1 != is->s1 || other)) {
        SendMessageW(n->hw, TBM_SETSELSTART, FALSE, b->s0);
        SendMessageW(n->hw, TBM_SETSELEND, TRUE, b->s1);
    }
    if ((int)SendMessageW(n->hw, TBM_GETPOS, 0, 0) != b->pos)
        SendMessageW(n->hw, TBM_SETPOS, TRUE, b->pos);
    n->bar_look = 1;
}

static void progress_push(struct ax_nat *n, const struct nat_bar *b)
{
    const struct nat_bar *is = &n->bar;
    int other = b->lo != is->lo || b->hi != is->hi || b->state != is->state || !n->bar_look;
    if (!other && b->pos == is->pos)
        return;
    SendMessageW(n->hw, PBM_SETSTATE, b->state == 1 ? PBST_ERROR : b->state ? PBST_PAUSED : PBST_NORMAL, 0);
    /* (it walks up to a new position for a while, and steps down at once: so one further, and back) */
    SendMessageW(n->hw, PBM_SETRANGE32, (WPARAM)b->lo, b->hi + 1);
    SendMessageW(n->hw, PBM_SETPOS, (WPARAM)(b->pos + 1), 0);
    SendMessageW(n->hw, PBM_SETPOS, (WPARAM)b->pos, 0);
    SendMessageW(n->hw, PBM_SETRANGE32, (WPARAM)b->lo, b->hi);
    n->bar_look = 1;
}

static void scroll_push(struct ax_nat *n, const struct nat_bar *b)
{
    const struct nat_bar *is = &n->bar;
    if (n->bar_look && b->lo == is->lo && b->hi == is->hi && b->page == is->page && b->pos == is->pos)
        return;
    SCROLLINFO si = { sizeof(si), SIF_ALL | SIF_DISABLENOSCROLL, b->lo, b->hi, (UINT)b->page, b->pos, 0 };
    SetScrollInfo(n->hw, SB_CTL, &si, TRUE);
    n->bar_look = 1;
}

/* ---- the status bar ---- */

static void status_push(struct ax_nat *n, const struct nat_bar *b)
{
    int simple = b->simple || !b->items, own = 0;
    uint32_t look = 2166136261u;
    struct nat_item t;
    int head[4] = { simple, b->items, b->h, b->w };
    look = axn_mixed(look, head, sizeof(head));
    for (int i = simple ? -1 : 0; i < (simple ? 0 : b->items); i++) {
        axg_item(n->c, i, &t);
        int k[4] = { t.width, t.align, t.flat, t.own };
        look = axn_mixed(axn_mixed(look, k, sizeof(k)), t.text, strlen(t.text) + 1);
        own |= t.own;
    }
    if (look == n->bar_look) {
        if (own && n->stale)
            InvalidateRect(n->hw, NULL, FALSE);
        return;
    }
    n->bar_look = look;
    SendMessageW(n->hw, SB_SETMINHEIGHT, (WPARAM)(b->h > 4 ? b->h - 4 : 0), 0);
    SendMessageW(n->hw, WM_SIZE, 0, 0);
    SendMessageW(n->hw, SB_SIMPLE, (WPARAM)simple, 0);
    if (!simple) {
        int *at = malloc((size_t)b->items * sizeof(*at)), x = 0;
        for (int i = 0; i < b->items; i++) {
            axg_item(n->c, i, &t);
            x += t.width;
            at[i] = i == b->items - 1 ? -1 : x;
        }
        SendMessageW(n->hw, SB_SETPARTS, (WPARAM)b->items, (LPARAM)at);
        free(at);
    }
    for (int i = simple ? -1 : 0; i < (simple ? 0 : b->items); i++) {
        axg_item(n->c, i, &t);
        if (t.own) {
            SendMessageW(n->hw, SB_SETTEXTW, (WPARAM)(i | SBT_OWNERDRAW | (t.flat ? SBT_NOBORDERS : 0)), i);
            continue;
        }
        wchar_t *w = axn_wide(t.text, (long)strlen(t.text), 0), *all = malloc((wcslen(w) + 3) * sizeof(*all));
        wcscpy(all, t.align == 2 ? L"\t" : t.align ? L"\t\t" : L"");      /* (the tabs: in the middle, at the right) */
        wcscat(all, w);
        SendMessageW(n->hw, SB_SETTEXTW, (WPARAM)(i < 0 ? SB_SIMPLEID | SBT_NOBORDERS : i | (t.flat ? SBT_NOBORDERS : 0)), (LPARAM)all);
        free(all), free(w);
    }
}

void axb_draw(struct ax_nat *n, const DRAWITEMSTRUCT *d)
{
    RECT r = d->rcItem;
    int w = r.right - r.left, h = r.bottom - r.top, pw = 0, ph = 0;
    uint32_t *px = w > 0 && h > 0 ? axg_panel_image(n->c, (int)d->itemID, r.left, r.top, w, h, &pw, &ph) : NULL;
    if (!px)
        return;
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader), bi.bmiHeader.biWidth = pw, bi.bmiHeader.biHeight = -ph;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    SetDIBitsToDevice(d->hDC, r.left, r.top, (DWORD)pw, (DWORD)ph, 0, 0, 0, (UINT)ph, px, &bi, DIB_RGB_COLORS);
    free(px);
}

/* ---- the tabs ---- */

static uint32_t items_look(struct ax_nat *n, int count)
{
    uint32_t look = axn_mixed(2166136261u, &count, sizeof(count));
    for (int i = 0; i < count; i++) {
        struct nat_item t;
        axg_item(n->c, i, &t);
        int k[6] = { t.width, t.image, t.hidden, t.kind, t.y, t.h };
        look = axn_mixed(axn_mixed(look, k, sizeof(k)), t.text, strlen(t.text) + 1);
    }
    return look ? look : 1;
}

static void tabs_push(struct ax_nat *n, const struct nat_bar *b)
{
    HIMAGELIST was = NULL;
    int pics = axn_images(n, &was);
    uint32_t look = items_look(n, b->items);
    if (pics)
        SendMessageW(n->hw, TCM_SETIMAGELIST, 0, (LPARAM)n->images);
    axn_images_drop(was);
    if (look != n->bar_look || pics || b->tab_w != n->bar.tab_w || b->tab_h != n->bar.tab_h || b->h != n->bar.h || b->font != n->bar.font) {
        SendMessageW(n->hw, WM_SETREDRAW, FALSE, 0);
        SendMessageW(n->hw, TCM_DELETEALLITEMS, 0, 0);
        SendMessageW(n->hw, TCM_SETPADDING, 0, MAKELPARAM(b->tab_style ? 6 : 8, 3));
        SendMessageW(n->hw, TCM_SETMINTABWIDTH, 0, 40);
        n->tabs = realloc(n->tabs, ((size_t)b->items + 1) * sizeof(*n->tabs));
        n->ntabs = 0;
        for (int i = 0; i < b->items; i++) {
            struct nat_item t;
            axg_item(n->c, i, &t);
            if (t.hidden)
                continue;
            wchar_t *w = axn_wide(t.text, (long)strlen(t.text), 0);
            TCITEMW it;
            ZeroMemory(&it, sizeof(it));
            it.mask = TCIF_TEXT | TCIF_IMAGE, it.pszText = w, it.iImage = t.image;
            SendMessageW(n->hw, TCM_INSERTITEMW, (WPARAM)n->ntabs, (LPARAM)&it);
            n->tabs[n->ntabs++] = i;
            free(w);
        }
        /* as high as the component has them: its pane's edge where the component drew it */
        SendMessageW(n->hw, TCM_SETITEMSIZE, 0, MAKELPARAM(b->tab_w, b->tab_h - 1));
        n->bar.h = b->h, n->bar.index = -2, n->bar_look = look;
        fit_now(n);
        SendMessageW(n->hw, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(n->hw, NULL, TRUE);
    }
    if (b->index != n->bar.index) {
        int at = -1;
        for (int i = 0; i < n->ntabs; i++)
            if (n->tabs[i] == b->index)
                at = i;
        SendMessageW(n->hw, TCM_SETCURSEL, (WPARAM)at, 0);
    }
}

int axb_hit(struct ax_nat *n, int x, int y)
{
    TCHITTESTINFO t = { { x, y }, 0 };
    int i = n->what == AXN_TABS ? (int)SendMessageW(n->hw, TCM_HITTEST, 0, (LPARAM)&t) : -1;
    return i >= 0 && i < n->ntabs ? n->tabs[i] : -1;
}

/* ---- the tool bar ---- */

static BYTE tool_state(const struct nat_item *t)
{
    return (BYTE)((t->enabled && t->kind != NT_GAP ? TBSTATE_ENABLED : 0) | (t->down ? TBSTATE_CHECKED : 0) | (t->pressed ? TBSTATE_PRESSED : 0) |
                  (t->wrap ? TBSTATE_WRAP : 0));
}

static void tools_push(struct ax_nat *n, const struct nat_bar *b)
{
    HIMAGELIST was = NULL;
    int pics = axn_images(n, &was), iw = 0, ih = 0, k;
    uint32_t look = items_look(n, b->items);
    if (pics) {
        HIMAGELIST wasg = n->grays;
        n->grays = axn_grays(n);            /* (Windows's own gray of a dark picture is as dark) */
        SendMessageW(n->hw, TB_SETIMAGELIST, 0, (LPARAM)n->images);
        SendMessageW(n->hw, TB_SETDISABLEDIMAGELIST, 0, (LPARAM)n->grays);
        axn_images_drop(was);
        axn_images_drop(wasg);
    }
    if (look != n->bar_look || pics || b->captions != n->bar.captions || b->bw != n->bar.bw || b->bh != n->bar.bh ||
        b->top != n->bar.top || b->left != n->bar.left || b->font != n->bar.font) {
        SendMessageW(n->hw, WM_SETREDRAW, FALSE, 0);
        for (k = (int)SendMessageW(n->hw, TB_BUTTONCOUNT, 0, 0); k > 0; k--)
            SendMessageW(n->hw, TB_DELETEBUTTON, 0, 0);
        axg_images(n->c, &k, &iw, &ih);
        SendMessageW(n->hw, TB_SETBITMAPSIZE, 0, MAKELPARAM(iw, ih));
        SendMessageW(n->hw, TB_SETPADDING, 0, MAKELPARAM(2, 6));
        SendMessageW(n->hw, TB_SETMAXTEXTROWS, (WPARAM)(b->captions ? 1 : 0), 0);
        for (int i = 0; i < b->items; i++) {
            struct nat_item t;
            TBBUTTON tb;
            axg_item(n->c, i, &t);
            ZeroMemory(&tb, sizeof(tb));
            wchar_t *w = axn_wide(t.text, (long)strlen(t.text), 0);
            tb.iBitmap = t.kind == NT_LINE ? t.width : t.image >= 0 ? t.image : I_IMAGENONE;
            tb.idCommand = i + 1;
            tb.fsState = tool_state(&t);    /* (a gap: a button with nothing on it, never enabled) */
            tb.fsStyle = (BYTE)(t.kind == NT_LINE ? BTNS_SEP : t.kind == NT_DROP ? BTNS_DROPDOWN :
                                t.kind == NT_CHECK ? BTNS_CHECK : BTNS_BUTTON);
            tb.iString = b->captions && *t.text ? (INT_PTR)w : 0;
            if (tb.fsStyle != BTNS_SEP)
                tb.fsStyle |= BTNS_NOPREFIX;
            SendMessageW(n->hw, TB_ADDBUTTONSW, 1, (LPARAM)&tb);
            free(w);
        }
        SendMessageW(n->hw, TB_SETBUTTONSIZE, 0, MAKELPARAM(b->bw, b->bh));
        for (int i = 0; i < b->items; i++) {
            struct nat_item t;
            TBBUTTONINFOW bi;
            axg_item(n->c, i, &t);
            ZeroMemory(&bi, sizeof(bi));
            bi.cbSize = sizeof(bi), bi.dwMask = TBIF_SIZE, bi.cx = (WORD)t.width;
            if (t.kind != NT_LINE)
                SendMessageW(n->hw, TB_SETBUTTONINFOW, (WPARAM)(i + 1), (LPARAM)&bi);
        }
        n->bar.left = b->left, n->bar.top = b->top, n->bar_look = look;
        fit_now(n);
        SendMessageW(n->hw, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(n->hw, NULL, TRUE);
        return;
    }
    for (int i = 0; i < b->items; i++) {
        struct nat_item t;
        axg_item(n->c, i, &t);
        LRESULT is = SendMessageW(n->hw, TB_GETSTATE, (WPARAM)(i + 1), 0);
        if (tool_state(&t) != (is & (TBSTATE_ENABLED | TBSTATE_CHECKED | TBSTATE_PRESSED | TBSTATE_WRAP)))
            SendMessageW(n->hw, TB_SETSTATE, (WPARAM)(i + 1), tool_state(&t));
    }
}

void axb_push(struct ax_nat *n)
{
    struct nat_bar b;
    axg_bar(n->c, &b);
    switch (n->what) {
    case AXN_TRACK: track_push(n, &b); break;
    case AXN_PROGRESS: progress_push(n, &b); break;
    case AXN_SCROLL: scroll_push(n, &b); break;
    case AXN_STATUS: status_push(n, &b); break;
    case AXN_TABS: tabs_push(n, &b); break;
    case AXN_TOOLBAR: tools_push(n, &b); break;
    }
    n->bar = b;
    n->bar.ticks = NULL;
}

/* ---- what they tell ---- */

int axb_notify(struct ax_nat *n, NMHDR *h, LRESULT *r)
{
    *r = 0;
    if (n->what == AXN_UPDOWN && h->code == UDN_DELTAPOS) {
        n->steps += ((NMUPDOWN *)h)->iDelta > 0 ? 1 : -1;
        axg_later(n->c, AXG_STEP);
        *r = 1;                             /* (its position stays in the middle: the component has the number) */
        return 1;
    }
    return 0;
}

int axn_steps(struct ax_nat *n)
{
    int k = n->steps;
    n->steps = 0;
    return k;
}

void axb_scrolled(struct ax_nat *n, WPARAM wp)
{
    if (n->what != AXN_TRACK || n->pushing)
        return;
    int pos = (int)SendMessageW(n->hw, TBM_GETPOS, 0, 0);
    if (pos == n->bar.pos)
        return;
    n->bar.pos = pos;
    axg_bar_told(n->c, pos);
    axg_later(n->c, LOWORD(wp) == TB_THUMBTRACK ? AXG_MOVED | AXG_TRACKED : AXG_MOVED);
}

/* ---- what is seen through them ---- */

/* the AES has painted there (x, y: its screen's): a copy, in the box's size; another than before: drawn again */
void axn_ground(struct ax_nat *n, int x, int y)
{
    int w = n->w, h = n->h;
    if (!AXN_CLEAR(n->what) || !n->shown || w <= 0 || h <= 0)
        return;
    BITMAPINFO bi;
    void *bits = NULL;
    HDC from = (HDC)aesw_dc(), dc = CreateCompatibleDC(from);
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader), bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!b) {
        DeleteDC(dc);
        return;
    }
    HGDIOBJ was = SelectObject(dc, b);
    BitBlt(dc, 0, 0, w, h, from, x, y, SRCCOPY);
    GdiFlush();
    uint32_t look = 2166136261u, *px = bits;
    for (long i = 0; i < (long)w * h; i++)
        look = (look ^ (px[i] & 0xFFFFFF)) * 16777619u;
    SelectObject(dc, was);
    DeleteDC(dc);
    if (n->back && n->back_w == w && n->back_h == h && n->back_look == look) {
        DeleteObject(b);
        return;
    }
    if (n->back)
        DeleteObject(n->back);
    n->back = b, n->back_w = w, n->back_h = h, n->back_look = look;
    if (n->back_brush)
        DeleteObject(n->back_brush);
    n->back_brush = NULL;
    if (n->what == AXN_TRACK)               /* (it keeps its first ground, till its range is given again) */
        SendMessageW(n->hw, TBM_SETRANGEMAX, TRUE, n->bar.hi);
    InvalidateRect(n->hw, NULL, TRUE);
}

void axn_ground_draw(struct ax_nat *n, HDC dc, HWND hw)
{
    RECT r;
    POINT p = { 0, 0 };
    GetClientRect(hw, &r);
    if (n->ground >= 0 && AXN_BTN(n->what)) {
        HBRUSH b = CreateSolidBrush((COLORREF)n->ground);
        FillRect(dc, &r, b);
        DeleteObject(b);
        return;
    }
    if (!n->back) {
        FillRect(dc, &r, GetSysColorBrush(COLOR_BTNFACE));
        return;
    }
    MapWindowPoints(hw, n->box, &p, 1);
    HDC from = CreateCompatibleDC(dc);
    HGDIOBJ was = SelectObject(from, n->back);
    BitBlt(dc, 0, 0, r.right, r.bottom, from, p.x, p.y, SRCCOPY);
    SelectObject(from, was);
    DeleteDC(from);
}

HBRUSH axn_ground_brush(struct ax_nat *n)
{
    if (n->ground >= 0 && AXN_BTN(n->what)) {
        if (!n->brush)
            n->brush = CreateSolidBrush((COLORREF)n->ground);
        return n->brush;
    }
    if (!n->back)
        return GetSysColorBrush(COLOR_BTNFACE);
    if (!n->back_brush)
        n->back_brush = CreatePatternBrush(n->back);
    return n->back_brush;
}
#endif
