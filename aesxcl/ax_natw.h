/* AESXCL on Windows: what the files of Windows's own controls share (ax_native_win.c, ax_natviews_win.c).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AX_NATW_H
#define AX_NATW_H
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <vssym32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_nat.h"

#ifndef AX_WM_NATIVE
#define AX_WM_NATIVE    0x5A58
#endif
#ifndef EM_GETCARETINDEX
#define EM_GETCARETINDEX 0x1512
#endif

/* the shell's (spike\aes_win.c, look_win.c) */
extern void *aesw_window_hwnd(int wh, short *wx, short *wy);
extern void aesw_post(short type, int wh, short a, short b, short c, short d);
extern int (*aesw_child_keys)(void *hwnd, unsigned vk, int ks);
extern void *(*aesw_focus_child)(int wh);
extern void aesw_child_mouse(void *child, unsigned m, uintptr_t wp, intptr_t lp);
extern int aesw_mouse_off(void);
extern HWND aesw_common(DWORD ex, const wchar_t *cls, DWORD style, HWND parent, DWORD icc);
extern void *aesw_ui_font(void);

struct ax_nat {
    struct ax_nat *next;
    AxControl *c;
    int what;
    HWND box, hw;
    HWND ed;                        /* the edit field: hw itself, a combo box's own; NULL none */
    WNDPROC was, edwas;
    DWORD style, ex;
    short wh;
    int x, y, w, h, shown;
    int pushing;                    /* the change is the component's: not news */
    int pressed;                    /* the mouse went down on it */
    int down;                       /* the buttons the AES was told of and not their release: 1 left, 2 right */
    HRGN cut;                       /* what shows, in the box; NULL all */
    HFONT font;                     /* its own; NULL the system's */
    char family[64];
    int points, fstyle, own, looked;
    long ink, ground;
    HBRUSH brush;
    int enabled;
    /* an edit field's */
    int many;                       /* lines */
    char *seen, *hint;              /* the text as it is in the control (UTF-8, LF); the hint */
    size_t nseen;
    long sa, sc;                    /* the selection there: anchor, cursor */
    int read_only;
    uint32_t password;
    /* a list's: a number of each row's text and look, as they are in the control */
    uint32_t *rows;
    int nrows, index, anchor, top, item_h, field_h, columns, colw, count, picked;
    /* a list view's, a tree view's, a header's (ax_natviews_win.c) */
    int stale;                      /* the component has changed since */
    HIMAGELIST images, grays;               /* (grays: a tool bar's, for its buttons that are disabled) */
    unsigned images_key;
    struct col { char *text; int width, look; } *cols;
    int ncols;
    unsigned char *sel;             /* the rows chosen as they are in it */
    struct nodeh { HTREEITEM h; unsigned serial; uint32_t look; } *nodes;
    int nnodes, checks;
    HFONT styled[16], styled_of;    /* its font in the styles the program draws items in (AX_FS* the number) */
    COLORREF cd_ink, cd_ground;     /* ... a row's colours as it said, for its cells; CLR_NONE none */
    int cd_style;
    /* a calendar's, a picker's */
    struct nat_date date;
    char *format;
    /* a bar's, tabs' (ax_natbars_win.c) */
    struct nat_bar bar;
    uint32_t bar_look;              /* a number of its items; 0 not given yet */
    int *tabs, ntabs;               /* each tab's number in the component (some are hidden) */
    int steps;
    struct nat_button btn;
    HIMAGELIST btn_images;
    /* what the AES drew under it, where that is seen */
    HBITMAP back;
    int back_w, back_h;
    uint32_t back_look;
    HBRUSH back_brush;
};

#define AXN_BAR(what)   ((what) >= AXN_TABS && (what) <= AXN_SCROLL)
#define AXN_BTN(what)   ((what) >= AXN_BUTTON && (what) <= AXN_LINK)
#define AXN_CLEAR(what) ((what) == AXN_TABS || (what) == AXN_TOOLBAR || (what) == AXN_TRACK || AXN_BTN(what))
#define AXN_AIR(what)   ((what) == AXN_STATUS || (what) == AXN_PROGRESS || (what) == AXN_GROUP)     /* the mouse goes through it */
const wchar_t *axk_class(int what, DWORD *icc);
DWORD axk_style(const struct ax_nat *n, DWORD *ex);
void axk_made(struct ax_nat *n);
void axk_fit(struct ax_nat *n, int w, int h);
void axk_push(struct ax_nat *n);
int axk_hit(struct ax_nat *n, int x, int y);
HIMAGELIST axn_button_images(const uint32_t *px, int w, int h);     /* a button's picture in its six states */
const wchar_t *axb_class(int what, DWORD *icc);
DWORD axb_style(const struct ax_nat *n, DWORD *ex);
void axb_made(struct ax_nat *n);
void axb_free(struct ax_nat *n);
void axb_fit(struct ax_nat *n, int w, int h);
void axb_push(struct ax_nat *n);
int axb_hit(struct ax_nat *n, int x, int y);
void axb_draw(struct ax_nat *n, const DRAWITEMSTRUCT *d);
int axb_notify(struct ax_nat *n, NMHDR *h, LRESULT *r);
void axb_scrolled(struct ax_nat *n, WPARAM wp);
void axn_ground_draw(struct ax_nat *n, HDC dc, HWND hw);
HBRUSH axn_ground_brush(struct ax_nat *n);
int axn_images(struct ax_nat *n, HIMAGELIST *was);   /* its image list as Windows has one: 1 another; *was: the old one */
HIMAGELIST axn_grays(struct ax_nat *n);     /* the same pictures gray and half there, as AESXCL draws a disabled one */
void axn_images_drop(HIMAGELIST was);

/* Windows does their keys and presses: a calendar, a picker */
#define AXN_OWN(what)   ((what) == AXN_CALENDAR || (what) == AXN_PICKER)
const wchar_t *axd_class(int what);
DWORD axd_style(const struct ax_nat *n, DWORD *ex);
void axd_push(struct ax_nat *n);
int axd_notify(struct ax_nat *n, NMHDR *h, LRESULT *r);

/* the controls' own files: a window's style; the component's changes shown; what a WM_NOTIFY says (1: *r is its answer) */
DWORD axv_style(const struct ax_nat *n, const struct nat_facts *f, DWORD *ex);
const wchar_t *axv_class(int what);
void axv_made(struct ax_nat *n);
void axv_free(struct ax_nat *n);
void axv_look(struct ax_nat *n);
void axv_push(struct ax_nat *n, const struct nat_facts *f);
int axv_notify(struct ax_nat *n, NMHDR *h, LRESULT *r);
extern int ax_hot_key(const AxControl *c);
int axv_header(struct ax_nat *n, NMHDR *h);        /* a list view's header told the list view */
wchar_t *axn_wide(const char *s, long n, int many);
uint32_t axn_mixed(uint32_t h, const void *p, size_t n);
#define AXN_VIEW(what)  ((what) == AXN_TREE || (what) == AXN_VIEWLIST || (what) == AXN_HEADER)


#endif
