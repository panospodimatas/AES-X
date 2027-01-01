/* AESXCL: drawing for the self-drawn components -- the VDI on the AES's workstation, in the theme's colours,
 * within the AES's clip; the standard parts in the system's look (axlook.h) or, where it has none, here.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"

short ax_vh(void)
{
    return aes_screen_handle();
}

short ax_pen(int tc)
{
    return LOOK_PEN(tc);
}

void ax_fill(short x, short y, short w, short h, short pen)
{
    if (w <= 0 || h <= 0)
        return;
    short vh = ax_vh(), p[4] = { x, y, (short)(x + w - 1), (short)(y + h - 1) };
    vswr_mode(vh, MD_REPLACE);
    vsf_color(vh, pen);
    vsf_interior(vh, FIS_SOLID);
    vsf_perimeter(vh, 0);
    vr_recfl(vh, p);
}

void ax_frame(short x, short y, short w, short h, short pen)
{
    ax_fill(x, y, w, 1, pen);
    ax_fill(x, (short)(y + h - 1), w, 1, pen);
    ax_fill(x, y, 1, h, pen);
    ax_fill((short)(x + w - 1), y, 1, h, pen);
}

static void font_on(short vh)
{
    short pts, cw, ch, bw, bh, ha, va;
    vst_font(vh, ax_ui_font(&pts));
    vst_point(vh, pts, &cw, &ch, &bw, &bh);
    vst_effects(vh, 0);
    vst_alignment(vh, 0, 5, &ha, &va);
}

void ax_draw_text(short x, short y, const char *s, short pen)
{
    if (!s || !*s)
        return;
    short vh = ax_vh();
    font_on(vh);
    vst_color(vh, pen);
    vswr_mode(vh, MD_TRANS);
    v_gtext(vh, x, y, (char *)s);
    vswr_mode(vh, MD_REPLACE);
    vst_font(vh, 1);
}

void ax_draw_text_in(short x, short y, short w, short h, const char *s, short pen, int just)
{
    if (!s || !*s)
        return;
    short tw = (short)ax_text_width(s), th = (short)ax_line_height();
    short tx = just == AX_TACENTER ? (short)(x + (w - tw) / 2) : just == AX_TARIGHTJUSTIFY ? (short)(x + w - tw) : x;
    ax_draw_text(tx, (short)(y + (h - th) / 2), s, pen);
}

/* the clip: a stack of rectangles within the AES's */
static short clips[16][4];
static int nclips;

static void apply(const short *c)
{
    short p[4] = { c[0], c[1], (short)(c[0] + c[2] - 1), (short)(c[1] + c[3] - 1) };
    if (c[2] <= 0 || c[3] <= 0) {
        /* an empty one: its corners would be reversed, and the VDI sorts them, which opens the row or the column beside it
           (a control wholly outside the rectangle being redrawn painted over its neighbour's edge). The VDI has no empty
           clip: a pixel off the screen; on an Atari, whose VDI cuts that to the screen, the screen's first */
#ifdef __MINT__
        p[0] = p[1] = p[2] = p[3] = 0;
#else
        p[0] = p[1] = p[2] = p[3] = -1;
#endif
    }
    vs_clip(ax_vh(), 1, p);
}

void ax_clip_push(short x, short y, short w, short h)
{
    short cx, cy, cw, ch;
    if (nclips)
        cx = clips[nclips - 1][0], cy = clips[nclips - 1][1], cw = clips[nclips - 1][2], ch = clips[nclips - 1][3];
    else
        aes_objc_clip(&cx, &cy, &cw, &ch);
    short x0 = x > cx ? x : cx, y0 = y > cy ? y : cy;
    short x1 = (short)(x + w < cx + cw ? x + w : cx + cw), y1 = (short)(y + h < cy + ch ? y + h : cy + ch);
    if (nclips < 16) {
        short *c = clips[nclips++];
        c[0] = x0, c[1] = y0, c[2] = (short)(x1 > x0 ? x1 - x0 : 0), c[3] = (short)(y1 > y0 ? y1 - y0 : 0);
        apply(c);
    }
}

void ax_clip_get(short *x, short *y, short *w, short *h)
{
    if (nclips)
        *x = clips[nclips - 1][0], *y = clips[nclips - 1][1], *w = clips[nclips - 1][2], *h = clips[nclips - 1][3];
    else
        aes_objc_clip(x, y, w, h);
}

void ax_clip_pop(void)
{
    if (nclips)
        nclips--;
    if (nclips) {
        apply(clips[nclips - 1]);
    } else {
        short c[4];
        aes_objc_clip(&c[0], &c[1], &c[2], &c[3]);
        apply(c);
    }
}

void ax_arrow(short x, short y, short w, short h, int dir, short pen)
{
    short vh = ax_vh(), cx = (short)(x + w / 2), cy = (short)(y + h / 2), s = (short)((w < h ? w : h) / 4 + 1);
    short p[6];
    if (dir & AXS_UP)
        p[0] = (short)(cx - s), p[1] = (short)(cy + s / 2), p[2] = (short)(cx + s), p[3] = p[1], p[4] = cx, p[5] = (short)(cy - s / 2 - 1);
    else if (dir & AXS_DOWN)
        p[0] = (short)(cx - s), p[1] = (short)(cy - s / 2), p[2] = (short)(cx + s), p[3] = p[1], p[4] = cx, p[5] = (short)(cy + s / 2 + 1);
    else if (dir & AXS_LEFT)
        p[0] = (short)(cx + s / 2), p[1] = (short)(cy - s), p[2] = p[0], p[3] = (short)(cy + s), p[4] = (short)(cx - s / 2 - 1), p[5] = cy;
    else
        p[0] = (short)(cx - s / 2), p[1] = (short)(cy - s), p[2] = p[0], p[3] = (short)(cy + s), p[4] = (short)(cx + s / 2 + 1), p[5] = cy;
    vswr_mode(vh, MD_REPLACE);
    vsf_color(vh, pen);
    vsf_interior(vh, FIS_SOLID);
    vsf_perimeter(vh, 0);
    v_fillarea(vh, 3, p);
}

void ax_focus_rect(short x, short y, short w, short h)
{
    short vh = ax_vh(), pen = ax_pen(TC_INK);
    for (short i = 0; i < w; i += 2) {
        ax_fill((short)(x + i), y, 1, 1, pen);
        ax_fill((short)(x + i), (short)(y + h - 1), 1, 1, pen);
    }
    for (short i = 0; i < h; i += 2) {
        ax_fill(x, (short)(y + i), 1, 1, pen);
        ax_fill((short)(x + w - 1), (short)(y + i), 1, 1, pen);
    }
    (void)vh;
}

void ax_edges_draw(short x, short y, short w, short h, int sunk)
{
    short lit = ax_pen(TC_LIGHT), dark = ax_pen(TC_DARK);
    ax_fill(x, y, w, 1, sunk ? dark : lit);
    ax_fill(x, y, 1, h, sunk ? dark : lit);
    ax_fill(x, (short)(y + h - 1), w, 1, sunk ? lit : dark);
    ax_fill((short)(x + w - 1), y, 1, h, sunk ? lit : dark);
}

short ax_sb_size(void)
{
    short w, h;
    if (ax_look_size(AXP_SCROLL_ARROW, 0, &w, &h) && w > 0)
        return w;
    return 17;
}

/* the part in the system's look, or here in the theme's colours */
void ax_part(int part, int st, short x, short y, short w, short h)
{
    if (w <= 0 || h <= 0 || ax_look_part(part, st, x, y, w, h))
        return;
    int dis = (st & AXS_DISABLED) != 0, prs = (st & AXS_PRESSED) != 0, hot = (st & AXS_HOT) != 0;
    short ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    switch (part) {
    case AXP_FIELD:
    case AXP_COMBO_FRAME:
        ax_fill(x, y, w, h, ax_pen(dis ? TC_PAPER : TC_WINDOW));
        ax_frame(x, y, w, h, ax_pen((st & AXS_FOCUSED) ? TC_ACCENT : TC_SCROLL_LINE));
        break;
    case AXP_SCROLL_ARROW:
    case AXP_SPIN:
        ax_fill(x, y, w, h, ax_pen(prs ? TC_SCROLL_THUMB : TC_SCROLL_BUTTON));
        ax_arrow(x, y, w, h, st, ink);
        break;
    case AXP_SCROLL_THUMB:
        ax_fill((short)(x + 2), (short)(y + 2), (short)(w - 4), (short)(h - 4), ax_pen(prs || hot ? TC_DARK : TC_SCROLL_THUMB));
        break;
    case AXP_SCROLL_TRACK:
        ax_fill(x, y, w, h, ax_pen(TC_SCROLL_TROUGH));
        break;
    case AXP_SCROLL_CORNER:
    case AXP_STATUS:
        ax_fill(x, y, w, h, ax_pen(TC_PAPER));
        break;
    case AXP_COMBO:
    case AXP_HEADER:
    case AXP_TAB:
        ax_fill(x, y, w, h, ax_pen((st & AXS_SELECTED) ? TC_WINDOW : prs ? TC_BUTTON_SELECTED : TC_BUTTON));
        ax_frame(x, y, w, h, ax_pen(TC_BUTTON_FRAME));
        break;
    case AXP_COMBO_BUTTON:
        ax_arrow(x, y, w, h, AXS_DOWN, ink);
        break;
    case AXP_TAB_PANE:
        ax_fill(x, y, w, h, ax_pen(TC_PAPER));
        ax_frame(x, y, w, h, ax_pen(TC_BUTTON_FRAME));
        break;
    case AXP_PROGRESS:
    case AXP_TRACK:
        ax_fill(x, y, w, h, ax_pen(TC_WINDOW));
        ax_frame(x, y, w, h, ax_pen(TC_SCROLL_LINE));
        break;
    case AXP_PROGRESS_FILL:
        ax_fill(x, y, w, h, ax_pen(TC_ACCENT));
        break;
    case AXP_TRACK_THUMB:
    case AXP_TOOL_BUTTON:
        if (part == AXP_TRACK_THUMB || hot || prs || (st & AXS_SELECTED)) {
            ax_fill(x, y, w, h, ax_pen(prs || (st & AXS_SELECTED) ? TC_BUTTON_SELECTED : TC_BUTTON));
            ax_edges_draw(x, y, w, h, prs || (st & AXS_SELECTED));
        }
        break;
    case AXP_TREE_GLYPH: {
        short s = (short)(w < h ? w : h), bx = (short)(x + (w - 9) / 2), by = (short)(y + (h - 9) / 2);
        (void)s;
        ax_fill(bx, by, 9, 9, ax_pen(TC_WINDOW));
        ax_frame(bx, by, 9, 9, ax_pen(TC_SCROLL_LINE));
        ax_fill((short)(bx + 2), (short)(by + 4), 5, 1, ink);
        if (!(st & AXS_OPEN))
            ax_fill((short)(bx + 4), (short)(by + 2), 1, 5, ink);
        break;
    }
    case AXP_STATUS_PANE:
        ax_fill((short)(x + w - 1), (short)(y + 2), 1, (short)(h - 4), ax_pen(TC_DARK));
        break;
    case AXP_STATUS_GRIPPER:
        for (short i = 0; i < 3; i++)
            for (short j = 0; j <= i; j++)
                ax_fill((short)(x + w - 4 - j * 4), (short)(y + h - 4 - (i - j) * 4), 2, 2, ax_pen(TC_DARK));
        break;
    case AXP_LIST_ITEM:
        if (st & AXS_SELECTED)
            ax_fill(x, y, w, h, ax_pen(TC_SELECTED));
        else if (hot)
            ax_fill(x, y, w, h, ax_pen(TC_BUTTON_SELECTED));
        break;
    case AXP_PUSHBUTTON:
        ax_fill(x, y, w, h, ax_pen(prs ? TC_BUTTON_SELECTED : TC_BUTTON));
        ax_frame(x, y, w, h, ax_pen((st & AXS_SELECTED) ? TC_BUTTON_DEFAULT_FRAME : TC_BUTTON_FRAME));
        ax_edges_draw((short)(x + 1), (short)(y + 1), (short)(w - 2), (short)(h - 2), prs);
        break;
    case AXP_CHECKBOX:
        ax_fill(x, y, w, h, ax_pen(TC_WINDOW));
        ax_frame(x, y, w, h, ax_pen(TC_SCROLL_LINE));
        if (st & AXS_SELECTED) {
            ax_fill((short)(x + 3), (short)(y + h / 2), 2, 2, ink);
            ax_fill((short)(x + 5), (short)(y + h / 2 + 2), 2, 2, ink);
            for (short i = 0; i < 4; i++)
                ax_fill((short)(x + 7 + i), (short)(y + h / 2 + 1 - i * 2), 2, 2, ink);
        }
        break;
    }
}
