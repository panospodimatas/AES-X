/* AESXCL: the standard parts its self-drawn components are made of, drawn in the system's own look.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * A list box's frame, a scroll bar's arrows and thumb, a combo box's button, a tab... Each system's look
 * draws a part as that system's widgets have it (Windows: the visual styles, look_win.c; macOS: AppKit's
 * cells, A9); ax_look_part answers 0 where it cannot, and AESXCL draws the part itself in the theme's
 * colours (ax_draw.c).  The parts are AESXCL's words, not any system's.
 */
#ifndef AXLOOK_H
#define AXLOOK_H

#include <stdint.h>

enum {
    AXP_FIELD = 1,          /* a list's, a grid's, a memo's frame and ground */
    AXP_SCROLL_ARROW,       /* a scroll bar's arrow button (AXS_UP, DOWN, LEFT, RIGHT) */
    AXP_SCROLL_THUMB,       /* its thumb (AXS_VERT: a vertical bar's) */
    AXP_SCROLL_TRACK,       /* its track */
    AXP_SCROLL_CORNER,      /* the square where two bars meet */
    AXP_COMBO,              /* a drop-down list's face (read only) */
    AXP_COMBO_FRAME,        /* an editable combo box's frame */
    AXP_COMBO_BUTTON,       /* its drop-down button */
    AXP_TAB,                /* a tab (AXS_SELECTED the chosen one) */
    AXP_TAB_PANE,           /* the page under the tabs */
    AXP_PROGRESS,           /* a progress bar's trough (AXS_VERT) */
    AXP_PROGRESS_FILL,      /* its fill */
    AXP_TRACK,              /* a track bar's channel (AXS_VERT) */
    AXP_TRACK_THUMB,        /* its thumb */
    AXP_SPIN,               /* an up-down's button (AXS_UP, DOWN, LEFT, RIGHT) */
    AXP_HEADER,             /* a header's (a list view's, a grid's) section */
    AXP_TREE_GLYPH,         /* a tree's expand button (AXS_OPEN: expanded) */
    AXP_STATUS,             /* a status bar's ground */
    AXP_STATUS_PANE,        /* one of its panels */
    AXP_STATUS_GRIPPER,     /* its size grip */
    AXP_TOOL_BUTTON,        /* a tool bar's button (AXS_SELECTED: down) */
    AXP_LIST_ITEM,          /* a list's or a tree's row, selected or hot (the system's selection) */
    AXP_CHECKBOX,           /* a check box's box alone (AXS_SELECTED ticked): a check list's, a tree's */
    AXP_PUSHBUTTON,         /* a push button's face (AXS_SELECTED: the default's ring): a bitmap button's */
    AXP_COUNT
};

/* states, ORed */
#define AXS_HOT         0x0001
#define AXS_PRESSED     0x0002
#define AXS_DISABLED    0x0004
#define AXS_FOCUSED     0x0008
#define AXS_SELECTED    0x0010
#define AXS_OPEN        0x0020
#define AXS_VERT        0x0040
#define AXS_HOVER       0x0080      /* the mouse over the whole (a scroll bar's arrows show then on Windows 11) */
#define AXS_UP          0x0100
#define AXS_DOWN        0x0200
#define AXS_LEFT        0x0400
#define AXS_RIGHT       0x0800

/* the part drawn in the system's look at (x, y, w, h), through the AES's clip: 1 drawn, 0 not (AESXCL draws it) */
int ax_look_part(int part, int state, short x, short y, short w, short h);

/* a picture (0xAARRGGBB, w by h) at (x, y), its transparency kept, through the AES's clip; disabled: greyed.
 * 1 drawn, 0 not (no way to here yet) */
int ax_look_image(const uint32_t *argb, int w, int h, short x, short y, int disabled);

/* the part's own size in the system's look (a scroll bar's width, a check box's side): 1 known */
int ax_look_size(int part, int state, short *w, short *h);

#endif
