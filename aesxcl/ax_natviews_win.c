/* AESXCL on Windows: Windows's own list view, tree view and header over the components' (ax_nat.h).  What a press and a
 * key do, the component says (OnChanging, OnExpanding, OnSelectItem as before) and it is shown here; the control has
 * the drawing, the scrolling and the header.  A list view asks for its cells as it draws them (LVS_OWNERDATA).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef _WIN32
#include "ax_natw.h"

extern void axg_top(AxControl *c, int top);
extern void *aesw_common_proc(const char *name);

static HIMAGELIST (WINAPI *il_create)(int, int, UINT, int, int);
static int (WINAPI *il_add)(HIMAGELIST, HBITMAP, HBITMAP);
static BOOL (WINAPI *il_destroy)(HIMAGELIST);

static int il_ready(void)
{
    if (!il_create) {
        *(void **)&il_add = aesw_common_proc("ImageList_Add");
        *(void **)&il_destroy = aesw_common_proc("ImageList_Destroy");
        *(void **)&il_create = aesw_common_proc("ImageList_Create");
    }
    return il_create && il_add && il_destroy;
}

const wchar_t *axv_class(int what)
{
    return what == AXN_TREE ? WC_TREEVIEWW : what == AXN_VIEWLIST ? WC_LISTVIEWW : WC_HEADERW;
}

DWORD axv_style(const struct ax_nat *n, const struct nat_facts *f, DWORD *ex)
{
    DWORD s = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS;
    static const DWORD view[] = { LVS_ICON | LVS_AUTOARRANGE, LVS_SMALLICON | LVS_AUTOARRANGE, LVS_LIST, LVS_REPORT };
    *ex = n->what == AXN_HEADER ? 0 : WS_EX_CLIENTEDGE;
    if (n->what == AXN_HEADER)
        return s | HDS_HORZ | HDS_BUTTONS | HDS_FULLDRAG;
    if (n->what == AXN_TREE)
        return s | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_SHOWSELALWAYS | TVS_FULLROWSELECT | TVS_DISABLEDRAGDROP |
               TVS_NONEVENHEIGHT;
    return s | LVS_OWNERDATA | LVS_SHOWSELALWAYS | LVS_SHAREIMAGELISTS | view[f->view & 3] | (f->multi ? 0 : LVS_SINGLESEL) |
           (f->columns_shown ? 0 : LVS_NOCOLUMNHEADER);
}

void axv_look(struct ax_nat *n)
{
    COLORREF g = n->ground >= 0 ? (COLORREF)n->ground : GetSysColor(n->enabled ? COLOR_WINDOW : COLOR_BTNFACE);
    COLORREF t = n->ink >= 0 ? (COLORREF)n->ink : GetSysColor(COLOR_WINDOWTEXT);
    if (n->what == AXN_TREE) {
        SendMessageW(n->hw, TVM_SETBKCOLOR, 0, n->ground >= 0 ? (LPARAM)g : -1);
        SendMessageW(n->hw, TVM_SETTEXTCOLOR, 0, n->ink >= 0 ? (LPARAM)t : -1);
    } else if (n->what == AXN_VIEWLIST) {
        SendMessageW(n->hw, LVM_SETBKCOLOR, 0, (LPARAM)g);
        SendMessageW(n->hw, LVM_SETTEXTBKCOLOR, 0, (LPARAM)CLR_NONE);
        SendMessageW(n->hw, LVM_SETTEXTCOLOR, 0, (LPARAM)t);
    }
}

static void cols_drop(struct ax_nat *n)
{
    for (int i = 0; i < n->ncols; i++)
        free(n->cols[i].text);
    free(n->cols);
    n->cols = NULL, n->ncols = 0;
}

static void views_drop(struct ax_nat *n)
{
    cols_drop(n);
    free(n->nodes), free(n->sel);
    n->nodes = NULL, n->sel = NULL, n->nnodes = 0;
    n->images_key = 0;
}

void axv_made(struct ax_nat *n)
{
    views_drop(n);
    n->checks = -1, n->nrows = 0;
    if (n->what != AXN_HEADER && IsAppThemed())
        SetWindowTheme(n->hw, L"Explorer", NULL);
    if (n->what == AXN_TREE)
        SendMessageW(n->hw, TVM_SETEXTENDEDSTYLE, TVS_EX_DOUBLEBUFFER, TVS_EX_DOUBLEBUFFER);
    if (n->what == AXN_VIEWLIST)
        SendMessageW(n->hw, LVM_SETCALLBACKMASK, LVIS_STATEIMAGEMASK, 0);
}

void axv_free(struct ax_nat *n)
{
    n->nnodes = 0;                          /* (its window has gone: nothing is told of it) */
    views_drop(n);
    if (n->images)
        il_destroy(n->images);
    if (n->grays)
        il_destroy(n->grays);
    n->images = n->grays = NULL;
    for (int i = 0; i < 16; i++)
        if (n->styled[i])
            DeleteObject(n->styled[i]);
    memset(n->styled, 0, sizeof(n->styled));
}

static uint32_t gray(uint32_t v)
{
    uint32_t g = ((v >> 16 & 255) * 77 + (v >> 8 & 255) * 151 + (v & 255) * 28) >> 8;
    return (v >> 24) / 2 << 24 | g << 16 | g << 8 | g;
}

/* the component's K pictures, W x H, as an image list of Windows's */
static HIMAGELIST list_of(struct ax_nat *n, int k, int w, int h, int grays)
{
    HIMAGELIST l = NULL;
    if (k > 0 && w > 0 && h > 0 && il_ready()) {
        l = il_create(w, h, ILC_COLOR32, k, 4);
        HDC dc = GetDC(NULL);
        for (int i = 0; i < k; i++) {
            BITMAPINFO bi;
            void *bits = NULL;
            ZeroMemory(&bi, sizeof(bi));
            bi.bmiHeader.biSize = sizeof(bi.bmiHeader), bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h;
            bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
            HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
            const uint32_t *px = axg_image(n->c, i);
            if (b && px) {
                for (long j = 0; j < (long)w * h; j++)
                    ((uint32_t *)bits)[j] = grays ? gray(px[j]) : px[j];
                GdiFlush();
            }
            if (b) {
                il_add(l, b, NULL);
                DeleteObject(b);
            }
        }
        ReleaseDC(NULL, dc);
    }
    return l;
}

/* the image list as Windows has one; 1 it is another */
int axn_images(struct ax_nat *n, HIMAGELIST *old)
{
    int k = 0, w = 0, h = 0;
    unsigned key = axg_images(n->c, &k, &w, &h);
    if (key == n->images_key)
        return 0;
    *old = n->images;
    n->images_key = key, n->images = list_of(n, k, w, h, 0);
    return 1;
}

HIMAGELIST axn_grays(struct ax_nat *n)
{
    int k = 0, w = 0, h = 0;
    axg_images(n->c, &k, &w, &h);
    return list_of(n, k, w, h, 1);
}

HIMAGELIST axn_button_images(const uint32_t *px, int w, int h)
{
    if (!px || w <= 0 || h <= 0 || !il_ready())
        return NULL;
    HIMAGELIST l = il_create(w, h, ILC_COLOR32, 6, 0);
    HDC dc = GetDC(NULL);
    for (int i = 0; i < 6; i++) {
        BITMAPINFO bi;
        void *bits = NULL;
        ZeroMemory(&bi, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader), bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
        HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
        if (!b)
            continue;
        uint32_t *to = bits;
        for (long k = 0; k < (long)w * h; k++) {
            to[k] = i == PBS_DISABLED - 1 ? gray(px[k]) : px[k];
        }
        GdiFlush();
        il_add(l, b, NULL);
        DeleteObject(b);
    }
    ReleaseDC(NULL, dc);
    return l;
}

void axn_images_drop(HIMAGELIST was)
{
    if (was)
        il_destroy(was);
}

static int images_push(struct ax_nat *n)
{
    HIMAGELIST was = NULL;
    if (!axn_images(n, &was))
        return 0;
    if (n->what == AXN_HEADER)
        SendMessageW(n->hw, HDM_SETIMAGELIST, 0, (LPARAM)n->images);
    else if (n->what == AXN_TREE)
        SendMessageW(n->hw, TVM_SETIMAGELIST, TVSIL_NORMAL, (LPARAM)n->images);
    else {
        SendMessageW(n->hw, LVM_SETIMAGELIST, LVSIL_SMALL, (LPARAM)n->images);
        SendMessageW(n->hw, LVM_SETIMAGELIST, LVSIL_NORMAL, (LPARAM)n->images);
    }
    axn_images_drop(was);
    return 1;
}

/* ---- a header's sections, a list view's columns ---- */

static int hd_format(const struct nat_col *c)
{
    return (c->align == 1 ? HDF_RIGHT : c->align == 2 ? HDF_CENTER : HDF_LEFT) | HDF_STRING |
           (c->sort > 0 ? HDF_SORTUP : c->sort < 0 ? HDF_SORTDOWN : 0);
}

static void columns_push(struct ax_nat *n)
{
    int k = axg_columns(n->c), list = n->what == AXN_VIEWLIST, made = 0;
    HWND hd = list ? (HWND)SendMessageW(n->hw, LVM_GETHEADER, 0, 0) : n->hw;
    if (k != n->ncols) {                    /* (which one came or went is not asked) */
        for (int i = n->ncols - 1; i >= 0; i--)
            SendMessageW(n->hw, list ? LVM_DELETECOLUMN : HDM_DELETEITEM, (WPARAM)i, 0);
        cols_drop(n);
        n->cols = calloc((size_t)k + 1, sizeof(*n->cols)), n->ncols = k, made = 1;
    }
    for (int i = 0; i < k; i++) {
        struct nat_col c;
        axg_column(n->c, i, &c);
        int look = hd_format(&c) | (c.image >= 0 ? HDF_IMAGE | (c.image + 1) << 16 : 0);
        struct col *has = &n->cols[i];
        if (!made && has->text && !strcmp(has->text, c.text) && has->width == c.width && has->look == look)
            continue;
        wchar_t *w = axn_wide(c.text, (long)strlen(c.text), 0);
        if (list) {
            LVCOLUMNW lc;
            ZeroMemory(&lc, sizeof(lc));
            lc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT, lc.pszText = w, lc.cx = c.width;
            lc.fmt = c.align == 1 ? LVCFMT_RIGHT : c.align == 2 ? LVCFMT_CENTER : LVCFMT_LEFT;
            SendMessageW(n->hw, made ? LVM_INSERTCOLUMNW : LVM_SETCOLUMNW, (WPARAM)i, (LPARAM)&lc);
        }
        HDITEMW hi;
        ZeroMemory(&hi, sizeof(hi));
        hi.mask = HDI_TEXT | HDI_WIDTH | HDI_FORMAT, hi.pszText = w, hi.cxy = c.width, hi.fmt = look & 0xffff;
        if (!list)
            hi.mask |= HDI_IMAGE, hi.iImage = c.image >= 0 ? c.image : I_IMAGENONE;
        if (!list)
            SendMessageW(hd, made ? HDM_INSERTITEMW : HDM_SETITEMW, (WPARAM)i, (LPARAM)&hi);
        else if (hd && (c.sort || (!made && has->look != look))) {
            hi.mask = HDI_FORMAT;
            SendMessageW(hd, HDM_SETITEMW, (WPARAM)i, (LPARAM)&hi);
        }
        free(w);
        free(has->text);
        has->text = _strdup(c.text), has->width = c.width, has->look = look;
    }
}

/* the user's hand on a header: the widths as they are drawn out, then OnSectionResize; a click */
static int header_told(struct ax_nat *n, NMHDR *h)
{
    NMHEADERW *d = (NMHEADERW *)h;
    if (n->pushing)
        return 0;
    switch (h->code) {
    case HDN_ITEMCHANGINGW:                 /* (1: it may not be so wide; as wide as it may, then) */
        if (d->pitem && (d->pitem->mask & HDI_WIDTH) && d->iItem >= 0 && d->iItem < n->ncols) {
            int may = axg_column_fit(n->c, d->iItem, d->pitem->cxy);
            if (may == d->pitem->cxy)
                break;
            if (may != n->cols[d->iItem].width) {
                HDITEMW hi;
                ZeroMemory(&hi, sizeof(hi));
                hi.mask = HDI_WIDTH, hi.cxy = may;
                SendMessageW(h->hwndFrom, HDM_SETITEMW, (WPARAM)d->iItem, (LPARAM)&hi);
            }
            return 1;
        }
        break;
    case HDN_ITEMCHANGEDW:
        if (d->pitem && (d->pitem->mask & HDI_WIDTH) && d->iItem >= 0 && d->iItem < n->ncols) {
            n->cols[d->iItem].width = d->pitem->cxy;
            axg_column_told(n->c, d->iItem, d->pitem->cxy);
        }
        break;
    case HDN_ENDTRACKW:
    case HDN_DIVIDERDBLCLICKW:
        axg_later(n->c, AXG_COLSIZED);
        break;
    case HDN_ITEMCLICKW:
        if (axg_column_quiet(n->c, d->iItem))
            break;
        axg_column_told(n->c, d->iItem, -1);
        axg_later(n->c, AXG_COLCLICK);
        break;
    }
    return 0;
}

int axv_header(struct ax_nat *n, NMHDR *h)
{
    return h->hwndFrom == (HWND)SendMessageW(n->hw, LVM_GETHEADER, 0, 0) ? header_told(n, h) : 0;
}

/* ---- the list view ---- */

static int row_height(struct ax_nat *n)
{
    int one = HIWORD((DWORD)SendMessageW(n->hw, LVM_APPROXIMATEVIEWRECT, 1, MAKELPARAM(-1, -1)));
    int two = HIWORD((DWORD)SendMessageW(n->hw, LVM_APPROXIMATEVIEWRECT, 2, MAKELPARAM(-1, -1)));
    return two > one ? two - one : 1;
}

static int report(const struct ax_nat *n) { return (n->style & LVS_TYPEMASK) == LVS_REPORT; }

static void view_push(struct ax_nat *n, const struct nat_facts *f)
{
    DWORD xs = LVS_EX_DOUBLEBUFFER | (f->checks ? LVS_EX_CHECKBOXES : 0) | (f->row_sel ? LVS_EX_FULLROWSELECT : 0) |
               (f->grid ? LVS_EX_GRIDLINES : 0);
    int looks = f->checks | f->row_sel << 1 | f->grid << 2, others = 0;
    if (looks != n->checks) {
        n->checks = looks;
        SendMessageW(n->hw, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_DOUBLEBUFFER | LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT |
                     LVS_EX_GRIDLINES, (LPARAM)xs);
        SendMessageW(n->hw, LVM_SETCALLBACKMASK, LVIS_STATEIMAGEMASK, 0);
    }
    images_push(n);
    columns_push(n);
    if (f->nitems != n->nrows) {
        unsigned char *sel = calloc(1, (size_t)f->nitems + 1);
        SendMessageW(n->hw, LVM_SETITEMCOUNT, (WPARAM)f->nitems, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
        if (n->sel)
            memcpy(sel, n->sel, (size_t)(f->nitems < n->nrows ? f->nitems : n->nrows));
        free(n->sel);
        n->sel = sel, n->nrows = f->nitems, others = 1;
        n->index = -2;
    }
    if (n->stale || others)
        InvalidateRect(n->hw, NULL, FALSE);
    int at = f->multi && f->anchor >= 0 ? f->anchor : f->index;
    for (int i = 0; i < f->nitems; i++) {
        int on = f->multi ? (axg_flags(n->c, i) & NR_SELECTED) != 0 : i == f->index;
        if (on == n->sel[i])
            continue;
        LVITEMW it;
        ZeroMemory(&it, sizeof(it));
        it.stateMask = LVIS_SELECTED, it.state = on ? LVIS_SELECTED : 0;
        SendMessageW(n->hw, LVM_SETITEMSTATE, (WPARAM)i, (LPARAM)&it);
        n->sel[i] = (unsigned char)on;
    }
    if (at != n->index) {
        LVITEMW it;
        ZeroMemory(&it, sizeof(it));
        it.stateMask = LVIS_FOCUSED, it.state = at >= 0 ? LVIS_FOCUSED : 0;
        SendMessageW(n->hw, LVM_SETITEMSTATE, (WPARAM)(at >= 0 ? at : -1), (LPARAM)&it);
        if (at >= 0)
            SendMessageW(n->hw, LVM_SETSELECTIONMARK, 0, at);
        if (at >= 0 && !report(n))
            SendMessageW(n->hw, LVM_ENSUREVISIBLE, (WPARAM)at, FALSE);
        n->index = at;
    }
    if (report(n)) {
        int top = (int)SendMessageW(n->hw, LVM_GETTOPINDEX, 0, 0);
        if (f->top != n->top && f->top != top)
            SendMessageW(n->hw, LVM_SCROLL, 0, (LPARAM)((f->top - top) * row_height(n)));
        n->top = (int)SendMessageW(n->hw, LVM_GETTOPINDEX, 0, 0);
        axg_top(n->c, n->top);
    }
}

static void cell_told(struct ax_nat *n, LVITEMW *it)
{
    struct nat_cell c;
    axg_cell(n->c, it->iItem, it->iSubItem, &c);
    if ((it->mask & LVIF_TEXT) && it->cchTextMax > 0) {
        int k = MultiByteToWideChar(CP_UTF8, 0, c.text, -1, it->pszText, it->cchTextMax);
        if (!k)                             /* (cut: what fits) */
            it->pszText[it->cchTextMax - 1] = 0;
    }
    if (it->mask & LVIF_IMAGE)
        it->iImage = it->iSubItem || !n->images ? I_IMAGENONE : c.image >= 0 ? c.image : I_IMAGENONE;
    if (it->mask & LVIF_STATE) {
        it->stateMask |= LVIS_STATEIMAGEMASK;
        it->state = (it->state & ~LVIS_STATEIMAGEMASK) | (n->checks & 1 ? INDEXTOSTATEIMAGEMASK(c.checked ? 2 : 1) : 0);
    }
}

/* ---- the tree view ---- */

static HTREEITEM node_next(struct ax_nat *n, HTREEITEM h)
{
    return (HTREEITEM)SendMessageW(n->hw, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)h);
}

/* the children from FIRST on, as they are now, under PARENT: those it has stay, the others go, come and are put right */
static void nodes_push(struct ax_nat *n, HTREEITEM parent, int first)
{
    HTREEITEM at = (HTREEITEM)SendMessageW(n->hw, TVM_GETNEXTITEM, parent ? TVGN_CHILD : TVGN_ROOT, (LPARAM)parent), prev = TVI_FIRST;
    for (int i = first; i >= 0;) {
        struct nat_node d;
        if (!axg_node(n->c, i, &d))
            break;
        struct nodeh *has = &n->nodes[i];
        uint32_t look = axn_mixed(2166136261u, d.text, strlen(d.text));
        int rest[3] = { d.image, d.sel_image, d.kids };
        look = axn_mixed(look, rest, sizeof(rest));
        TVITEMEXW it;
        ZeroMemory(&it, sizeof(it));
        it.mask = TVIF_TEXT | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_CHILDREN;
        it.iImage = d.image >= 0 ? d.image : I_IMAGENONE;
        it.iSelectedImage = d.sel_image >= 0 ? d.sel_image : it.iImage;
        it.cChildren = d.kids;
        if (has->h && has->h != at) {       /* it is elsewhere */
            SendMessageW(n->hw, TVM_DELETEITEM, 0, (LPARAM)has->h);
            has->h = NULL;
        }
        if (!has->h || has->look != look)
            it.pszText = axn_wide(d.text, (long)strlen(d.text), 0);
        if (!has->h) {
            TVINSERTSTRUCTW in;
            ZeroMemory(&in, sizeof(in));
            in.hParent = parent ? parent : TVI_ROOT, in.hInsertAfter = prev, in.itemex = it;
            in.itemex.mask |= TVIF_PARAM, in.itemex.lParam = i;
            has->h = (HTREEITEM)SendMessageW(n->hw, TVM_INSERTITEMW, 0, (LPARAM)&in);
            has->serial = d.serial;
        } else {
            at = node_next(n, at);
            if (has->look != look) {
                it.mask |= TVIF_HANDLE, it.hItem = has->h;
                SendMessageW(n->hw, TVM_SETITEMW, 0, (LPARAM)&it);
            }
        }
        has->look = look;
        free(it.pszText);
        prev = has->h;
        HTREEITEM h = has->h;
        nodes_push(n, h, d.first);
        int open = (SendMessageW(n->hw, TVM_GETITEMSTATE, (WPARAM)h, TVIS_EXPANDED) & TVIS_EXPANDED) != 0;
        if (open != (d.expanded && d.first >= 0))
            SendMessageW(n->hw, TVM_EXPAND, open ? TVE_COLLAPSE : TVE_EXPAND, (LPARAM)h);
        i = d.next;
    }
    while (at) {
        HTREEITEM gone = at;
        at = node_next(n, at);
        SendMessageW(n->hw, TVM_DELETEITEM, 0, (LPARAM)gone);
    }
}

static int node_of(struct ax_nat *n, HTREEITEM h)
{
    TVITEMEXW it;
    ZeroMemory(&it, sizeof(it));
    it.mask = TVIF_PARAM | TVIF_HANDLE, it.hItem = h;
    return h && SendMessageW(n->hw, TVM_GETITEMW, 0, (LPARAM)&it) ? (int)it.lParam : -1;
}

static void tree_push(struct ax_nat *n, const struct nat_facts *f)
{
    int first = -1, sel = -1, room = axg_nodes(n->c, &first, &sel);
    if (f->item_h != n->item_h) {
        n->item_h = f->item_h;
        SendMessageW(n->hw, TVM_SETITEMHEIGHT, (WPARAM)f->item_h, 0);
        SendMessageW(n->hw, TVM_SETINDENT, 19, 0);
    }
    if (images_push(n))
        InvalidateRect(n->hw, NULL, TRUE);
    if (n->stale) {
        if (room > n->nnodes) {
            n->nodes = realloc(n->nodes, (size_t)room * sizeof(*n->nodes));
            memset(n->nodes + n->nnodes, 0, (size_t)(room - n->nnodes) * sizeof(*n->nodes));
            n->nnodes = room;
        }
        SendMessageW(n->hw, WM_SETREDRAW, FALSE, 0);
        for (int i = 0; i < n->nnodes; i++) {       /* those that went (a number may be another node's by now) */
            struct nat_node d;
            if (n->nodes[i].h && (!axg_node(n->c, i, &d) || d.serial != n->nodes[i].serial))
                SendMessageW(n->hw, TVM_DELETEITEM, 0, (LPARAM)n->nodes[i].h);
        }
        nodes_push(n, NULL, first);
        SendMessageW(n->hw, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(n->hw, NULL, TRUE);
    }
    HTREEITEM want = sel >= 0 && sel < n->nnodes ? n->nodes[sel].h : NULL;
    HTREEITEM top = (HTREEITEM)SendMessageW(n->hw, TVM_GETNEXTITEM, TVGN_FIRSTVISIBLE, 0);
    if (want != (HTREEITEM)SendMessageW(n->hw, TVM_GETNEXTITEM, TVGN_CARET, 0))
        SendMessageW(n->hw, TVM_SELECTITEM, TVGN_CARET, (LPARAM)want);
    if (f->top != n->top) {
        int to = axg_row_node(n->c, f->top);
        top = to >= 0 && to < n->nnodes ? n->nodes[to].h : NULL;
    }
    if (top && top != (HTREEITEM)SendMessageW(n->hw, TVM_GETNEXTITEM, TVGN_FIRSTVISIBLE, 0))
        SendMessageW(n->hw, TVM_SELECTITEM, TVGN_FIRSTVISIBLE, (LPARAM)top);
    int row = axg_node_row(n->c, node_of(n, (HTREEITEM)SendMessageW(n->hw, TVM_GETNEXTITEM, TVGN_FIRSTVISIBLE, 0)));
    n->top = row >= 0 ? row : 0;
    axg_top(n->c, n->top);
}

/* ---- items drawn by the program (AxItemDrawEvent), and where they are ---- */

/* what it drew, over what is there */
static void picture_over(HDC dc, const RECT *r, const uint32_t *px, int w, int h)
{
    BITMAPINFO bi;
    void *bits = NULL;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader), bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    HDC m = b ? CreateCompatibleDC(dc) : NULL;
    if (m) {
        HGDIOBJ was = SelectObject(m, b);
        BitBlt(m, 0, 0, w, h, dc, r->left, r->top, SRCCOPY);
        GdiFlush();
        for (long k = 0; k < (long)w * h; k++)
            if (px[k] >> 24)
                ((uint32_t *)bits)[k] = px[k];
        BitBlt(dc, r->left, r->top, w, h, m, 0, 0, SRCCOPY);
        SelectObject(m, was);
        DeleteDC(m);
    }
    if (b)
        DeleteObject(b);
}

static COLORREF cref(uint32_t v) { return v == AX_CLNONE ? CLR_NONE : (COLORREF)((v & 255) << 16 | (v & 0xFF00) | (v >> 16 & 255)); }

/* 1: the control draws it too, in n->cd_ink, cd_ground, cd_style */
static int program_draws(struct ax_nat *n, HDC dc, int item, int sub, const RECT *at, int state)
{
    AxItemLook k;
    int rest = 1, pw = 0, ph = 0;
    RECT r = *at;
    POINT o = { 0, 0 };
    MapWindowPoints(n->hw, n->box, &o, 1);
    uint32_t *px = ax_item_ask(n->c, item, sub, r.left + o.x, r.top + o.y, r.right - r.left, r.bottom - r.top, state, &k, &rest, &pw, &ph);
    if (k.ground != AX_CLNONE && item >= 0 && !(state & (AX_ODSELECTED | AX_ODAFTER))) {
        HBRUSH b = CreateSolidBrush(cref(k.ground));
        FillRect(dc, &r, b);
        DeleteObject(b);
    }
    if (px)
        picture_over(dc, &r, px, pw, ph);
    free(px);
    if (!sub || k.ink != AX_CLNONE)
        n->cd_ink = cref(k.ink);
    if (!sub || k.ground != AX_CLNONE)
        n->cd_ground = cref(k.ground);
    if (!sub || k.style >= 0)
        n->cd_style = k.style;
    return rest;
}

static HFONT styled(struct ax_nat *n, int style)
{
    HFONT f = (HFONT)SendMessageW(n->hw, WM_GETFONT, 0, 0);
    LOGFONTW l;
    style &= 15;
    if (f != n->styled_of) {
        for (int i = 0; i < 16; i++)
            if (n->styled[i])
                DeleteObject(n->styled[i]), n->styled[i] = NULL;
        n->styled_of = f;
    }
    if (!n->styled[style] && GetObjectW(f ? f : GetStockObject(DEFAULT_GUI_FONT), sizeof(l), &l)) {
        l.lfWeight = style & AX_FSBOLD ? FW_BOLD : FW_NORMAL, l.lfItalic = (style & AX_FSITALIC) != 0;
        l.lfUnderline = (style & AX_FSUNDERLINE) != 0, l.lfStrikeOut = (style & AX_FSSTRIKEOUT) != 0;
        n->styled[style] = CreateFontIndirectW(&l);
    }
    return n->styled[style];
}

/* NM_CUSTOMDRAW of a list view and a tree view: what the control is to go on with */
static LRESULT custom(struct ax_nat *n, NMCUSTOMDRAW *d, COLORREF *ink, COLORREF *ground, int sub)
{
    int asks = ax_item_draws(n->c), tree = n->what == AXN_TREE, item = tree ? (int)d->lItemlParam : (int)d->dwItemSpec;
    LRESULT go = CDRF_DODEFAULT;
    RECT r;
    switch (d->dwDrawStage) {
    case CDDS_PREPAINT:
    case CDDS_POSTPAINT:
        GetClientRect(n->hw, &r);
        HWND hd = tree ? NULL : (HWND)SendMessageW(n->hw, LVM_GETHEADER, 0, 0);
        RECT q;
        if (hd && IsWindowVisible(hd) && GetWindowRect(hd, &q))
            r.top += q.bottom - q.top;
        if (d->dwDrawStage == CDDS_POSTPAINT) {
            program_draws(n, d->hdc, -1, 0, &r, AX_ODAFTER);
            return go;
        }
        if ((asks & AX_IDVIEW) && !program_draws(n, d->hdc, -1, 0, &r, 0))
            return CDRF_SKIPDEFAULT;
        if ((asks & AX_IDVIEW) && (asks & AX_IDAFTER))
            go |= CDRF_NOTIFYPOSTPAINT;
        return tree && !(asks & (AX_IDITEMS | AX_IDAFTER)) ? go : go | CDRF_NOTIFYITEMDRAW;
    case CDDS_ITEMPREPAINT:
    case CDDS_ITEMPOSTPAINT:
        n->cd_ink = n->cd_ground = CLR_NONE, n->cd_style = -1;
        if (!tree) {
            struct nat_cell c;
            axg_cell(n->c, item, 0, &c);
            if (c.ink >= 0 && n->enabled)
                *ink = (COLORREF)c.ink;
            else if (!n->enabled)
                *ink = GetSysColor(COLOR_GRAYTEXT);
        }
        if (!(asks & (AX_IDITEMS | AX_IDCELLS | AX_IDAFTER)))
            return go;
        if (tree)
            r = d->rc;
        else {
            r.left = LVIR_BOUNDS;
            SendMessageW(n->hw, LVM_GETITEMRECT, (WPARAM)item, (LPARAM)&r);
        }
        if (r.bottom <= r.top)
            return go;
        if (d->dwDrawStage == CDDS_ITEMPOSTPAINT) {
            program_draws(n, d->hdc, item, 0, &r, axg_item_state(n->c, item) | AX_ODAFTER);
            return go;
        }
        if ((asks & AX_IDITEMS) && !program_draws(n, d->hdc, item, 0, &r, axg_item_state(n->c, item)))
            return CDRF_SKIPDEFAULT;
        if (asks & AX_IDAFTER)
            go |= CDRF_NOTIFYPOSTPAINT;
        if (asks & AX_IDCELLS)
            go |= CDRF_NOTIFYSUBITEMDRAW;
        break;
    case CDDS_ITEMPREPAINT | CDDS_SUBITEM:
        if (sub > 0 && (asks & AX_IDCELLS)) {
            COLORREF i = n->cd_ink, g = n->cd_ground;
            int s = n->cd_style;
            r.top = sub, r.left = LVIR_BOUNDS;
            SendMessageW(n->hw, LVM_GETSUBITEMRECT, (WPARAM)item, (LPARAM)&r);
            if (!program_draws(n, d->hdc, item, sub, &r, axg_item_state(n->c, item)))
                go = CDRF_SKIPDEFAULT;
            if (n->cd_ink != CLR_NONE)
                *ink = n->cd_ink;
            else
                *ink = n->ink >= 0 ? (COLORREF)n->ink : GetSysColor(COLOR_WINDOWTEXT);
            *ground = n->cd_ground;
            SelectObject(d->hdc, n->cd_style >= 0 ? styled(n, n->cd_style) : (HFONT)SendMessageW(n->hw, WM_GETFONT, 0, 0));
            n->cd_ink = i, n->cd_ground = g, n->cd_style = s;   /* (the next cell: the row's again) */
            return go == CDRF_SKIPDEFAULT ? go : CDRF_NEWFONT;
        }
        break;
    default:
        return go;
    }
    if (n->cd_ink != CLR_NONE && n->enabled)
        *ink = n->cd_ink;
    if (n->cd_ground != CLR_NONE)
        *ground = n->cd_ground;
    if (n->cd_style >= 0) {
        SelectObject(d->hdc, styled(n, n->cd_style));
        go |= CDRF_NEWFONT;
    }
    return go;
}

int axn_place_of(struct ax_nat *n, int item, int sub, int part, int *box)
{
    RECT r, in;
    if (n->what == AXN_TREE) {
        HTREEITEM h = item >= 0 && item < n->nnodes ? n->nodes[item].h : NULL;
        *(HTREEITEM *)&r = h;
        if (!h || !SendMessageW(n->hw, TVM_GETITEMRECT, part != AX_IPBOUNDS, (LPARAM)&r))
            return 0;
        int w = 0, k = 0, ih = 0;
        axg_images(n->c, &k, &w, &ih);
        if (!n->images)
            w = 0;
        if (part == AX_IPICON)
            r.right = r.left - (w ? 3 : 0), r.left = r.right - w;
        else if (part == AX_IPSELECT && w)
            r.left -= w + 3;
    } else if (n->what == AXN_VIEWLIST) {
        r.top = sub;
        r.left = part == AX_IPICON ? LVIR_ICON : part == AX_IPLABEL ? LVIR_LABEL : part == AX_IPSELECT ? LVIR_SELECTBOUNDS : LVIR_BOUNDS;
        if (sub > 0)
            r.left = LVIR_BOUNDS;
        if (!SendMessageW(n->hw, sub > 0 ? LVM_GETSUBITEMRECT : LVM_GETITEMRECT, (WPARAM)item, (LPARAM)&r))
            return 0;
    } else
        return -1;
    GetClientRect(n->hw, &in);
    int shows = r.top >= 0 && r.top < in.bottom && r.left < in.right;
    MapWindowPoints(n->hw, n->box, (POINT *)&r, 2);
    box[0] = r.left, box[1] = r.top, box[2] = r.right, box[3] = r.bottom;
    return shows;
}

/* ---- all three ---- */

void axv_push(struct ax_nat *n, const struct nat_facts *f)
{
    if (n->what == AXN_TREE)
        tree_push(n, f);
    else if (n->what == AXN_VIEWLIST)
        view_push(n, f);
    else {
        images_push(n);
        columns_push(n);
    }
}

int axv_notify(struct ax_nat *n, NMHDR *h, LRESULT *r)
{
    *r = 0;
    if (n->what == AXN_HEADER) {
        return *r = header_told(n, h), *r != 0;
    }
    if (n->what == AXN_TREE) {
        if (h->code == TVN_DELETEITEMW) {
            int i = (int)((NMTREEVIEWW *)h)->itemOld.lParam;
            if (i >= 0 && i < n->nnodes && n->nodes[i].h == ((NMTREEVIEWW *)h)->itemOld.hItem)
                n->nodes[i].h = NULL;
        }
        if (h->code == NM_CUSTOMDRAW) {
            NMTVCUSTOMDRAW *d = (NMTVCUSTOMDRAW *)h;
            *r = custom(n, &d->nmcd, &d->clrText, &d->clrTextBk, 0);
            return 1;
        }
        return 0;
    }
    switch (h->code) {
    case LVN_GETDISPINFOW:
        cell_told(n, &((NMLVDISPINFOW *)h)->item);
        return 1;
    case LVN_ODCACHEHINT:
        axg_cells_hint(n->c, ((NMLVCACHEHINT *)h)->iFrom, ((NMLVCACHEHINT *)h)->iTo);
        return 1;
    case LVN_ODFINDITEMW:
        *r = -1;
        return 1;
    case NM_CUSTOMDRAW: {
        NMLVCUSTOMDRAW *d = (NMLVCUSTOMDRAW *)h;
        *r = custom(n, &d->nmcd, &d->clrText, &d->clrTextBk, d->iSubItem);
        return 1;
    }
    }
    return 0;
}

int axn_hit(struct ax_nat *n, int x, int y, int *part)
{
    *part = AXP_NONE;
    if (AXN_BAR(n->what))
        return axb_hit(n, x, y);
    if (AXN_BTN(n->what))
        return axk_hit(n, x, y);
    POINT p = { x, y };
    MapWindowPoints(n->box, n->hw, &p, 1);  /* (its inside begins past its frame) */
    if (n->what == AXN_TREE) {
        TVHITTESTINFO t;
        ZeroMemory(&t, sizeof(t));
        t.pt = p;
        SendMessageW(n->hw, TVM_HITTEST, 0, (LPARAM)&t);
        if (!t.hItem)
            return -1;
        *part = t.flags & TVHT_ONITEMBUTTON ? AXP_BUTTON : AXP_ITEM;
        return node_of(n, t.hItem);
    }
    if (n->what != AXN_VIEWLIST)
        return -1;
    HWND hd = (HWND)SendMessageW(n->hw, LVM_GETHEADER, 0, 0);
    RECT r;
    if (report(n) && hd && IsWindowVisible(hd) && GetWindowRect(hd, &r)) {
        POINT q = p;
        ClientToScreen(n->hw, &q);
        if (PtInRect(&r, q)) {
            HDHITTESTINFO t;
            ZeroMemory(&t, sizeof(t));
            t.pt = q;
            ScreenToClient(hd, &t.pt);
            SendMessageW(hd, HDM_HITTEST, 0, (LPARAM)&t);
            *part = AXP_HEAD;
            return t.iItem;
        }
    }
    LVHITTESTINFO t;
    ZeroMemory(&t, sizeof(t));
    t.pt = p;
    SendMessageW(n->hw, LVM_SUBITEMHITTEST, 0, (LPARAM)&t);
    if (t.iItem < 0 || t.iItem >= n->nrows)
        return -1;
    *part = t.flags == LVHT_ONITEMSTATEICON ? AXP_BOX : AXP_ITEM;
    return t.iItem;
}

int axn_rows(struct ax_nat *n)
{
    int k = (int)SendMessageW(n->hw, n->what == AXN_TREE ? TVM_GETVISIBLECOUNT : LVM_GETCOUNTPERPAGE, 0, 0);
    return k > 0 ? k : 1;
}

int axn_row_top(struct ax_nat *n)
{
    if (n->what == AXN_TREE)
        return node_of(n, (HTREEITEM)SendMessageW(n->hw, TVM_GETNEXTITEM, TVGN_FIRSTVISIBLE, 0));
    return report(n) && n->nrows > 0 ? (int)SendMessageW(n->hw, LVM_GETTOPINDEX, 0, 0) : -1;
}

int axn_seen_top(struct ax_nat *n, int set)
{
    if (set >= 0)
        n->top = set;
    return n->top;
}

int axn_near(struct ax_nat *n, int row, int way)
{
    int to = way == 0x48 ? LVNI_ABOVE : way == 0x50 ? LVNI_BELOW : way == 0x4B ? LVNI_TOLEFT : LVNI_TORIGHT;
    return report(n) ? -2 : (int)SendMessageW(n->hw, LVM_GETNEXTITEM, (WPARAM)row, MAKELPARAM(to, 0));
}

void axn_sideways(struct ax_nat *n, int dx) { SendMessageW(n->hw, LVM_SCROLL, (WPARAM)dx, 0); }
#endif
