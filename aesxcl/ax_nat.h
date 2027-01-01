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
    int view, checks, row_sel, grid, columns_shown;     /* a list view: AX_VS*; its header shows */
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
       AXG_PICK = 128, AXG_CLOSEUP = 256, AXG_CLOSED = 512, AXG_STALE = 1024,
       AXG_COLCLICK = 2048, AXG_COLSIZED = 4096, AXG_DATE = 8192, AXG_DATEDROP = 16384,
       AXG_MOVED = 32768, AXG_TRACKED = 65536, AXG_STEP = 131072, AXG_CLICKED = 262144, AXG_EDITEND = 524288 };
void axg_later(AxControl *c, int what);     /* done by the program's own loop (AX_WM_NATIVE) */
int axg_has_menu(AxControl *c);             /* its PopupMenu or OnContextPopup, or a parent's: not Windows's menu */
int axg_has_keys(AxControl *c);
short axg_window(AxControl *c);             /* the AES window it is in */

/* ---- ax_native_win.c ---- */
enum { AXN_EDIT = 1, AXN_LIST, AXN_COMBO, AXN_TREE, AXN_VIEWLIST, AXN_HEADER,
       AXN_CALENDAR, AXN_PICKER, AXN_TABS, AXN_STATUS, AXN_TOOLBAR, AXN_PROGRESS, AXN_TRACK, AXN_UPDOWN, AXN_SCROLL,
       AXN_BUTTON, AXN_CHECK, AXN_RADIO, AXN_GROUP, AXN_LINK, AXN_HOTKEY };   /* the controls: an edit field's and
                                               a memo's, a list box's, a combo box's, a tree view's, a list view's, a header's */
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
void axn_stale(struct ax_nat *n);           /* its component has changed */

/* the numbers of a track bar, a progress bar, an up-down, a scroll bar; of tabs, a status bar, a tool bar */
struct nat_bar {
    int lo, hi, pos, page, line, vert;
    int tick_style, tick_marks, freq, s0, s1, nticks;       /* (AM_TICKSTYLE, AM_TICKMARKS; s0 .. s1 the selection) */
    const int *ticks;
    int state;                              /* a progress bar's: AM_PBSTATE */
    int items, index, w, h;                 /* tabs, panels, buttons: so many; the component's size */
    int simple, grip;                       /* a status bar's */
    int tab_style, multiline, tab_w, tab_h, hot_track, band;     /* band: the tabs' rows, and the pane's edge */
    int bw, bh, captions, list, rows, left, top;            /* a tool bar's: its first button's place */
    int font;                               /* its font is another when this is */
};
void axg_bar(AxControl *c, struct nat_bar *b);
enum { NT_BUTTON, NT_CHECK, NT_DROP, NT_LINE, NT_GAP };     /* a tool bar's: a line between, another component's room */
/* a tab, a panel (-1: the SimpleText), a button of a tool bar */
struct nat_item {
    const char *text;
    int width, align, flat, own;
    int image, hidden, kind, enabled, down, pressed, wrap, y, h;
};
void axg_item(AxControl *c, int i, struct nat_item *t);
uint32_t *axg_panel_image(AxControl *c, int i, int x, int y, int w, int h, int *pw, int *ph);     /* OnDrawPanel's */
void axg_bar_told(AxControl *c, int pos);   /* the user's */
int axn_steps(struct ax_nat *n);            /* an up-down's presses since asked: up less down */
void axn_ground(struct ax_nat *n, int x, int y);    /* the AES has painted under it */

/* an item's place in Windows's own (part: AX_IP*), in the control: 1 it shows, 0 not; its state (AX_OD*) */
int axn_place_of(struct ax_nat *n, int item, int sub, int part, int *box);
int axg_item_state(AxControl *c, int i);
/* (ax_itemx.c: ax_int.h's) */
int ax_item_draws(const AxControl *c);
uint32_t *ax_item_ask(AxControl *c, int item, int sub, int x, int y, int w, int h, int state, AxItemLook *look, int *rest, int *pw,
                      int *ph);

/* a push button, a check box, a radio button, a group box, a link label */
struct nat_button {
    const char *text;                       /* as its Caption is: with its & */
    int pressed, dflt, checked /* 2 grayed */, wrap, left_text, image;
    int fit, at;                            /* a link label's: it takes its text's size; the link with the focus */
};
void axg_button(AxControl *c, struct nat_button *b);

/* a calendar's, a picker's: dates as 20261231, times as 235959 */
struct nat_date {
    int date, last, lo, hi, time;           /* last: MultiSelect's last day; lo, hi: 0 none */
    int multi, many, week_numbers, no_today, no_circle, firstdow;       /* many: MaxSelectRange; firstdow: 0 Monday */
    int is_time, updown, check, unchecked;
    const char *format;                     /* NULL: Windows's own */
};
void axg_date(AxControl *c, struct nat_date *d);
void axg_date_told(AxControl *c, int date, int last, int time, int unchecked);      /* the user's */
int axn_key(struct ax_nat *n, unsigned vk, unsigned ch, int ks);    /* a key of the component's: the control does it */

/* a header's section, a list view's column */
struct nat_col { const char *text; int width, align /* 0 left, 1 right, 2 the middle */, sort, image; };
void ax_view_facts(AxControl *c, struct nat_facts *f);
void ax_tree_top(AxControl *c, int top);
int axg_columns(AxControl *c);
void axg_column(AxControl *c, int i, struct nat_col *col);
int axg_column_fit(AxControl *c, int i, int width);         /* the width it may have */
int axg_column_quiet(AxControl *c, int i);                  /* it is not clicked */
void axg_column_told(AxControl *c, int i, int width);       /* the user's: its width (-1 clicked) */
/* a list view's row: its text (SUB 0) or a sub-item; the picture, the colour, the box */
struct nat_cell { const char *text; int image, checked; long ink; };
void axg_cell(AxControl *c, int row, int sub, struct nat_cell *out);
void axg_cells_hint(AxControl *c, int first, int last);     /* what it is about to ask for */
/* a tree's nodes, by their numbers; 0 no such node */
struct nat_node { const char *text; int image, sel_image, kids, expanded, first, next; unsigned serial; };
int axg_node(AxControl *c, int i, struct nat_node *out);
int axg_nodes(AxControl *c, int *first, int *selected);     /* room for so many */
int axg_node_row(AxControl *c, int node);   /* its row of those shown, -1 none; and the other way */
int axg_row_node(AxControl *c, int row);
/* the pictures its rows have: a number that is another when they change; how many; one */
unsigned axg_images(AxControl *c, int *n, int *w, int *h);
const uint32_t *axg_image(AxControl *c, int i);

enum { AXP_NONE, AXP_ITEM, AXP_BOX, AXP_BUTTON, AXP_HEAD };
int axn_hit(struct ax_nat *n, int x, int y, int *part);     /* the row or node there (AXP_HEAD: the column), -1 none */
int axn_rows(struct ax_nat *n);             /* so many fit */
int axn_row_top(struct ax_nat *n);          /* the first row or node shown, -1 not known */
int axn_near(struct ax_nat *n, int row, int way);           /* the one beside it: 0x48 above ... (a key's code), -1 none */
void axn_sideways(struct ax_nat *n, int dx);
int axn_seen_top(struct ax_nat *n, int set);   /* the top as the component knew it last */
void axn_post(short whandle);
int axn_covers(const struct ax_nat *n);

#endif
