/* AESXCL on Windows: Windows's own push button, check box, radio button, group box and link label over the components'
 * (ax_nat.h).  A press is the component's (OnMouseDown, its OnClick when let go over it) and shown here; the ground
 * is what the AES drew under them.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef _WIN32
#include "ax_natw.h"

#ifndef BCM_SETIMAGELIST
#define BCM_SETIMAGELIST 0x1602
#endif
struct btn_images { HIMAGELIST list; RECT margin; UINT align; };     /* (BUTTON_IMAGELIST) */

const wchar_t *axk_class(int what, DWORD *icc)
{
    *icc = what == AXN_LINK ? ICC_LINK_CLASS : ICC_STANDARD_CLASSES;
    return what == AXN_LINK ? WC_LINK : L"BUTTON";
}

DWORD axk_style(const struct ax_nat *n, DWORD *ex)
{
    struct nat_button b;
    DWORD s = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS;
    *ex = 0;
    axg_button(n->c, &b);
    switch (n->what) {
    case AXN_LINK: return s | LWS_TRANSPARENT;
    case AXN_GROUP: return s | BS_GROUPBOX;
    case AXN_CHECK: case AXN_RADIO:
        return s | (n->what == AXN_CHECK ? BS_3STATE : BS_RADIOBUTTON) | (b.left_text ? BS_LEFTTEXT : 0) | (b.wrap ? BS_MULTILINE : 0);
    default: return s | BS_PUSHBUTTON | (b.wrap ? BS_MULTILINE : 0);
    }
}

void axk_made(struct ax_nat *n)
{
    memset(&n->btn, 0, sizeof(n->btn));
    n->btn.image = -1;
}

/* a link label that has its text's size: a little more room than it says, so that Windows's letters never wrap */
void axk_fit(struct ax_nat *n, int w, int h)
{
    MoveWindow(n->hw, 0, 0, n->what == AXN_LINK && n->btn.fit ? w + 24 : w, h, TRUE);
}

static void picture_push(struct ax_nat *n, const struct nat_button *b)
{
    HIMAGELIST was = NULL;
    int pics = axn_images(n, &was), w = 0, h = 0, k = 0;
    if (pics || b->image != n->btn.image) {
        struct btn_images i;
        ZeroMemory(&i, sizeof(i));
        HIMAGELIST one = NULL;
        axg_images(n->c, &k, &w, &h);
        if (b->image >= 0 && b->image < k)
            one = axn_button_images(axg_image(n->c, b->image), w, h);
        i.list = one, i.margin.left = 4, i.margin.right = 2, i.align = 0;       /* (at the left, as Delphi's) */
        SendMessageW(n->hw, BCM_SETIMAGELIST, 0, (LPARAM)&i);
        axn_images_drop(n->btn_images);
        n->btn_images = one;
    }
    axn_images_drop(was);
}

void axk_push(struct ax_nat *n)
{
    struct nat_button b, *is = &n->btn;
    axg_button(n->c, &b);
    if (!n->hint || strcmp(n->hint, b.text)) {
        free(n->hint);
        n->hint = _strdup(b.text);
        wchar_t *w = axn_wide(b.text, (long)strlen(b.text), 0);
        SetWindowTextW(n->hw, w);
        free(w);
        is->at = -1;
    }
    if (n->what == AXN_BUTTON) {
        if (b.dflt != is->dflt)
            SendMessageW(n->hw, BM_SETSTYLE, (WPARAM)((b.dflt ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON) | (b.wrap ? BS_MULTILINE : 0)), TRUE);
        if (b.image >= 0 || is->image >= 0)
            picture_push(n, &b);
    }
    if (n->what == AXN_CHECK || n->what == AXN_RADIO) {
        int st = b.checked == 2 ? BST_INDETERMINATE : b.checked ? BST_CHECKED : BST_UNCHECKED;
        if (st != (int)SendMessageW(n->hw, BM_GETCHECK, 0, 0))
            SendMessageW(n->hw, BM_SETCHECK, (WPARAM)st, 0);
    }
    if (n->what <= AXN_RADIO && b.pressed != ((SendMessageW(n->hw, BM_GETSTATE, 0, 0) & BST_PUSHED) != 0))
        SendMessageW(n->hw, BM_SETSTATE, (WPARAM)b.pressed, 0);
    if (n->what == AXN_LINK) {
        if (b.fit != is->fit) {
            RECT r;
            is->fit = b.fit;
            GetClientRect(n->box, &r);
            axk_fit(n, r.right, r.bottom);
        }
        if (b.at != is->at && b.at >= 0) {
            LITEM it;
            ZeroMemory(&it, sizeof(it));
            it.mask = LIF_ITEMINDEX | LIF_STATE, it.iLink = b.at, it.state = it.stateMask = LIS_FOCUSED;
            SendMessageW(n->hw, LM_SETITEM, 0, (LPARAM)&it);
        }
    }
    b.text = NULL;
    n->btn = b;
}

/* the link there, -1 none */
int axk_hit(struct ax_nat *n, int x, int y)
{
    LHITTESTINFO t;
    ZeroMemory(&t, sizeof(t));
    t.pt.x = x, t.pt.y = y;
    return n->what == AXN_LINK && SendMessageW(n->hw, LM_HITTEST, 0, (LPARAM)&t) ? t.item.iLink : -1;
}
#endif
