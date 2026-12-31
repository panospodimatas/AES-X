/* AESXCL on Windows: a component drawn by Windows's own control.  AESXCL's component stays what it is -- its text,
 * selection, undo and events are its own, its drawing goes on (under the control: AES pictures and prints have it) --
 * and the control over it shows it and takes the mouse, the input methods, the caret.  Two files, as windows.h and
 * vdi.h clash: ax_nat_win.c knows the component (ax_int.h), ax_native_win.c the control (windows.h).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AX_NAT_H
#define AX_NAT_H

#include <stdint.h>
#include "aesxcl.h"

struct ax_nat;                              /* a component's control (AxControl's nat) */

/* what of a component its control shows */
struct nat_facts {
    const char *family;                     /* its font: UTF-8, points, AX_FS*; own 0 the system's */
    int points, style, own;
    long ink, ground;                       /* 0x00BBGGRR, -1 the system's */
    int enabled, border;
    /* an edit field, a memo: selection in the text's bytes (b, e; at the cursor, one of them) */
    const char *text, *hint;
    long b, e, at;
    int many, read_only, align, bars, wrap, can_undo;
    uint32_t password;
    /* a list box, a check list, a combo box, a colour box: rows' texts and flags (NR_*) */
    char **items;
    int nitems, index, anchor, top, item_h, multi /* 1 a click each row's, 2 Shift and Ctrl */, columns, count;
    int owner;                              /* rows drawn by us (axg_row): boxes, colours, the program's */
    int fixed;                              /* a combo box: 0 its text typed too, 1 a list alone */
};
enum { NR_SELECTED = 1, NR_CHECKED = 2, NR_GRAYED = 4, NR_OFF = 8, NR_HEADER = 16 };

/* a row as we draw it: its flags, colour (-1 the system's), a colour's patch (-1 none), a check box */
struct nat_row {
    const char *text;
    int flags, box, own;                    /* own: the program draws it (axg_row_image) */
    long ink, patch;
};

/* ---- ax_nat_win.c: what the control asks of its component, and tells it ---- */
void axg_facts(AxControl *c, struct nat_facts *f);
void axg_changed(AxControl *c, const char *text, long anchor, long cursor);   /* the user, without a key: an input method */
int axg_flags(AxControl *c, int i);         /* row i's: NR_* */
void axg_row(AxControl *c, int i, struct nat_row *r);
/* OnDrawItem's picture of row i, at x, y in the control; malloc'd 0x00RRGGBB, NULL none; state: AX_OD* */
uint32_t *axg_row_image(AxControl *c, int i, int x, int y, int w, int h, int state, int *pw, int *ph);
void axg_select(AxControl *c, long anchor, long cursor);                      /* the user, with the mouse */
enum { AXG_CUT = 1, AXG_PASTE = 2, AXG_CLEAR = 4, AXG_UNDO = 8, AXG_CHANGED = 16, AXG_FOCUS = 32, AXG_LIST = 64,
       AXG_PICK = 128, AXG_CLOSEUP = 256, AXG_CLOSED = 512 };
void axg_later(AxControl *c, int what);     /* done by the program's own loop (AX_WM_NATIVE) */
int axg_has_menu(AxControl *c);             /* its PopupMenu or OnContextPopup, or a parent's: not Windows's menu */
int axg_has_keys(AxControl *c);
short axg_window(AxControl *c);             /* the AES window it is in */

/* ---- ax_native_win.c ---- */
enum { AXN_EDIT = 1, AXN_LIST, AXN_COMBO };  /* the controls: an edit field's and a memo's, a list box's, a combo box's */
struct ax_nat *axn_new(AxControl *c, int what, short whandle);   /* NULL: its window is not there */
void axn_free(struct ax_nat *n);
void axn_update(struct ax_nat *n);          /* as its component is now */
void axn_place(struct ax_nat *n, short whandle, int shown, int x, int y, int w, int h);   /* on the AES's screen */
/* what of it shows, in the AES's screen: AT its own place, rectangles it is in (nin -1: all of it), those over it */
void axn_clip(struct ax_nat *n, const short *at, const short (*in)[4], int nin, const short (*over)[4], int nover);
void axn_focus(short whandle);              /* the keys to the control whose component has them, in the active window */
int axn_pointed(struct ax_nat *n, int end); /* the mouse went down on the control itself (end: that press is done) */
int axn_nav(struct ax_nat *n, unsigned vk, int ks);     /* a key that moves the cursor, done by the control */
void axn_scroll(struct ax_nat *n, int lines);
/* a list's: its first row shown, its cursor row, its rows chosen (flags: 1 each, n of them; NULL: not asked) */
void axn_list(struct ax_nat *n, int *top, int *at, unsigned char *flags, int nflags);
int axn_picked(struct ax_nat *n);           /* the row chosen in a combo box's list */
void axn_drop(struct ax_nat *n, int on);    /* a combo box's list shown, or closed */
int axn_dropped(const struct ax_nat *n);
void axn_post(short whandle);
int axn_covers(const struct ax_nat *n);

#endif
