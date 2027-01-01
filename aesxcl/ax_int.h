/* AESXCL's insides: a control, a form, what ax_core.c and ax_form.c share.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AX_INT_H
#define AX_INT_H

#include <aes.h>
#include <vdi.h>
#include "aesx_edit.h"
#include "aesxcl.h"
#include "axlook.h"

#ifndef SMALLER
#define SMALLER         0x4000      /* the window's iconifier (MagiC's): Windows's minimize box */
#define AX_NOBAR        0x8000      /* AES-X's: a dialog's window -- no menu bar in a shell that puts the program's bar
                                     * in each window (Windows's, X11's); GemX's and the web's one bar never see it */
#endif
#define WM_WHEEL        345         /* GemX's (XaAES's number): the mouse's wheel (the shell, A3) */

enum { EV_CLICK, EV_DBLCLICK, EV_CHANGE, EV_ENTER, EV_EXIT, EV_KEYPRESS, EV_KEYDOWN, EV_RESIZE, EV_SHOW, EV_HIDE,
       EV_CLOSE, EV_CLOSEQUERY, EV_TIMER, EV_SELECT, EV_DROPDOWN, EV_CLOSEUP, EV_CLICKCHECK, EV_SCROLL, EV_POPUP, EV_MOVED,
       EV_COLUMNCLICK, EV_SECTIONRESIZE, EV_EXPANDED, EV_COLLAPSED, EV_STATUS, EV_FIND, EV_REPLACE, EV_EXECUTE,
       EV_UPDATE, EV_PAINT, EV_MOUSEDOWN, EV_MOUSEMOVE, EV_MOUSEUP, EV_DRAWCELL, EV_DRAWITEM, EV_MEASUREITEM, EV_LANGUAGE, EV_MOUSEWHEEL,
       EV_MOUSEOVER, EV_KEYUP, EV_ACTIVATE, EV_DEACTIVATE, EV_CANRESIZE, EV_CHANGING, EV_CONSTRAIN, EV_CONTEXT, EV_SHORTCUT,
       EV_DRAG, EV_ITEMSQUERY, EV_DRAWPANEL, EV_COUNT };

int ax_fires_own_mouse(const AxControl *c);   /* (A13) a paint box, shape or picture box: pb_mouse fires its mouse */
/* the button a self-drawn component's mouse is about (AX_MBLEFT, AX_MBRIGHT): ax_form.c's, as it calls it */
extern int ax_mouse_button;

struct ax_handler {
    void (*fn)(void);
    void *data;
};

#define AX_EDIT_ROOM    32768       /* an edit field's buffer: bytes */
#define AX_MEMO_ROOM    262144      /* a memo's */
#ifdef AESXCL_TOS                   /* (an Atari has little memory: tos\ax_tos.c) */
#include <stdlib.h>
long ax_tos_room(long n);
void *ax_tos_malloc(size_t n);
void *ax_tos_calloc(size_t n, size_t each);
void *ax_tos_realloc(void *p, size_t n);
#undef AX_EDIT_ROOM
#undef AX_MEMO_ROOM
#define AX_EDIT_ROOM    ((size_t)ax_tos_room(32768))
#define AX_MEMO_ROOM    ((size_t)ax_tos_room(262144))
#define malloc(n)       ax_tos_malloc(n)
#define calloc(n, each) ax_tos_calloc(n, each)
#define realloc(p, n)   ax_tos_realloc(p, n)
#endif

struct ax_form;

/* what the mouse does to a self-drawn component (control-relative coordinates) */
enum { AXM_DOWN, AXM_HOLD, AXM_UP };

/* a self-drawn component's class: a G_USERDEF object whose drawing and events are these */
struct ax_class {
    void (*init)(AxControl *c);
    void (*fini)(AxControl *c);
    void (*draw)(AxControl *c, short x, short y, short w, short h);   /* where it is on the screen */
    void (*mouse)(AxControl *c, int ev, int x, int y, int clicks, int ks);  /* AXM_HOLD: held there (moved, or time) */
    int (*key)(AxControl *c, uint16_t key, int ks, uint32_t ch);      /* 1 taken */
    void (*wheel)(AxControl *c, int lines, int ks);
    void (*focus)(AxControl *c, int on);
    int focusable;
    /* a component with a window of the system's own (TCodeEdit: Scintilla): its text, and its place kept with
     * the control's after each painting of its form (shown 1: the control shows, at x, y on the AES's screen; 0 it
     * is hidden; -1 its form's window goes) */
    void (*set_text)(AxControl *c, const char *s);
    const char *(*get_text)(AxControl *c);
    void (*sync)(AxControl *c, int shown, short x, short y);
    void (*font)(AxControl *c);         /* its font changed (B14a: TCodeEdit styled again) */
};

/* components outside the core library's own files, registered by their unit (axcode.h: AX_CODEEDIT) */
#define AX_EXTRA_FIRST  60
#define AX_EXTRA_COUNT  4
extern const struct ax_class *ax_extra_class[AX_EXTRA_COUNT];
/* ... one with a text of its own (TCodeEdit): what the edit fields' functions (ax_sel_start, ax_copy_to_clipboard,
 * ax_undo ...) do on it; NULL: it is not linked */
enum { AXE_COPY, AXE_CUT, AXE_PASTE, AXE_SELECTALL, AXE_UNDO, AXE_CANUNDO, AXE_CLEARUNDO, AXE_READONLY };
struct ax_edit_ops {
    void (*get_sel)(AxControl *c, int *start, int *len);     /* in characters */
    void (*set_sel)(AxControl *c, int start, int len);
    char *(*sel_text)(AxControl *c);                         /* its own copy (free) */
    void (*insert)(AxControl *c, const char *s);             /* in the selection's place */
    void (*caret)(AxControl *c, int set, int *x, int *y);    /* from 0 */
    int (*edit)(AxControl *c, int what, int arg);            /* AXE_ */
    /* its own properties by name (a form file's): VALUE set, or NULL and the value into OUT; 0: it has none so named */
    int (*prop)(AxControl *c, const char *name, const char *value, char *out, size_t room);
};
extern const struct ax_edit_ops *ax_extra_edit;
void ax_context_menu(AxControl *c, short mx, short my);      /* the right button's, at the AES's place (ax_form.c) */
/* Windows's own controls over the components (ax_nat_win.c); elsewhere none */
#ifdef _WIN32
int ax_nat_kind(const AxControl *c);        /* one of those: ax_nat_sync with each painting */
void ax_nat_sync(AxControl *c, int shown);
void ax_nat_drop(AxControl *c);
void ax_nat_push(AxControl *c);             /* the component changed: shown now, not with the next painting */
void ax_nat_focus(AxControl *form);         /* the form's focus is another */
int ax_nat_pointed(AxControl *c, int end);  /* the press is on the control itself, which did it (end: it is over) */
int ax_nat_nav(AxControl *c, uint16_t key, int ks);      /* the cursor moved by the control: 1 */
int ax_nat_scroll(AxControl *c, int lines);
void ax_nat_msg(void);
void ax_nat_stale(AxControl *c);            /* it has changed: shown at the next painting, or by ... */
void ax_nat_defer(AxControl *c);            /* ... the program's loop, once for all the changes till then */
/* a list view, a tree view: the row or node at x, y (*part: AX_NP*), -1 none; -2 no control of Windows's */
int ax_nat_hit(AxControl *c, int x, int y, int *part);
int ax_nat_rows(AxControl *c, int rows);    /* so many rows fit (ROWS: with no control) */
int ax_nat_row_top(AxControl *c);           /* the row or node on top as the user scrolled it, -1 not known */
int ax_nat_seen_top(AxControl *c, int set); /* the top as it was given last (SET >= 0: as it is now) */
int ax_nat_near(AxControl *c, int row, int scan);           /* an icon view's row beside it, -1 none; -2 row after row */
int ax_nat_sideways(AxControl *c, int dx);
int ax_nat_top(AxControl *c);               /* a list's first row shown */
int ax_nat_take(AxControl *c);              /* a list's rows as the user chose them in the control: 1 others */
int ax_nat_drop_list(AxControl *c, int on); /* a combo box's list: 1 the control shows (closes) it */
int ax_nat_dropped(const AxControl *c);
int ax_nat_drop_key(AxControl *c, uint16_t key);
/* a key for a control that does its own (a picker, a calendar): 1 it has had it */
int ax_nat_own_key(AxControl *c, uint16_t key, int ks, uint32_t ch);
/* Windows's own is (or will be) over it: nothing to draw under one that is seen through; 0 as a form's picture is made */
int ax_nat_shows(const AxControl *c);
int ax_nat_blank(const AxControl *c);       /* ... a button or a box: its object in the AES's tree draws nothing */
extern AxControl *ax_nat_held;              /* the button the mouse holds down */
int ax_bitbtn_plain(const AxControl *c, int *pressed);
int ax_is_link(const AxControl *c);         /* ax_link.c: a panel that is a link label */
void ax_link_facts(AxControl *c, int *fit, int *at);
extern int ax_nat_picture;
void ax_nat_painted(AxControl *form, const GRECT *r);
void ax_updown_step(AxControl *c, int dir);
struct nat_bar;
struct nat_item;
void ax_tabs_facts(AxControl *c, struct nat_bar *b);
void ax_tools_facts(AxControl *c, struct nat_bar *b);
void ax_slider_facts(AxControl *c, struct nat_bar *b);
void ax_bars_facts(AxControl *c, struct nat_bar *b);
void ax_tool_item(AxControl *c, int i, struct nat_item *t);
void ax_panel_item(AxControl *c, int i, struct nat_item *t);
void ax_tab_item(AxControl *c, int i, struct nat_item *t);
int ax_nat_place(AxControl *c, int item, int sub, int part, int *box);  /* Windows's own: 1 it shows, 0 not, -1 no such */
int ax_nat_covers(const AxControl *c);      /* it shows, all of it: nothing of the drawing under it is seen */
int ax_nat_under(AxControl *form);          /* what lies over what is looked up again: 1 a control is drawn otherwise now */
#else
#define ax_nat_covers(c)        0
#define ax_nat_under(f)         0
#define ax_nat_shows(c)         0
#define ax_nat_blank(c)         0
#define ax_nat_place(c, i, s, p, b) (-1)
#define ax_nat_painted(f, r)    ((void)0)
#define ax_nat_own_key(c, k, s, ch) 0
#define ax_nat_stale(c)         ((void)0)
#define ax_nat_defer(c)         ((void)0)
#define ax_nat_hit(c, x, y, p)  (*(p) = 0, -2)
#define ax_nat_rows(c, n)       (n)
#define ax_nat_row_top(c)       (-1)
#define ax_nat_seen_top(c, n)   (-1)
#define ax_nat_near(c, i, k)    (-2)
#define ax_nat_sideways(c, dx)  0
#define ax_nat_top(c)           0
#define ax_nat_take(c)          0
#define ax_nat_drop_list(c, on) 0
#define ax_nat_dropped(c)       0
#define ax_nat_drop_key(c, k)   0
#define ax_nat_kind(c)          0
#define ax_nat_sync(c, s)       ((void)0)
#define ax_nat_drop(c)          ((void)0)
#define ax_nat_push(c)          ((void)0)
#define ax_nat_focus(f)         ((void)0)
#define ax_nat_pointed(c, e)    0
#define ax_nat_nav(c, k, s)     0
#define ax_nat_scroll(c, n)     0
#define ax_nat_msg()            ((void)0)
#endif
void ax_edit_done(AxControl *c);            /* its editor's text is another: OnChange */
#define AX_EDIT_OPS(c) ((c)->kind == AX_CODEEDIT ? ax_extra_edit : NULL)
/* a message for those components, from the system's side (a native window's news): m[3] the form's window */
#define AX_WM_NATIVE    0x5A58
extern void (*ax_native_msg)(short *m);
/* the theme chosen again (GemX's AP_THEME, B14a): such a component styled again, before its form is drawn */
extern void (*ax_theme_hook)(void);
/* a form's window about to open (ax_show, before its kind is taken): such a component may ask for the window's own
 * sliders then (TCodeEdit on GemX and the Atari, filling the window's edge: ax_form_scrollbar) */
extern void (*ax_form_open_hook)(AxControl *form);
/* time for a component that keeps its own (A7c: TCodeEdit drawn by AESXCL, its caret and Scintilla's timers): called
 * with every round of the timers, fire 1 when their time is to be looked at; it answers the time to its next (ms),
 * -1 none */
extern long (*ax_tick_hook)(int fire);
/* the left button's release waited for (a pop-up that closed on a press: else the form's next round finds the
 * button still down -- an AES answers "pressed" at once while it is -- and takes it for a new click there) */
void ax_wait_release(void);

/* a list of strings and their flags: Items, Lines */
struct ax_strings {
    char **s;
    unsigned short *fl;             /* AXI_ */
    void **obj;                     /* each item's object (TStrings.Objects): a list view's sub-items */
    intptr_t *data;                 /* the program's own number of each (ax_set_item_data); NULL: none has one */
    int n, cap;
    void (*free_obj)(void *);       /* how an object goes with its item; NULL: it stays */
};
#define AXI_SELECTED    1
#define AXI_CHECKED     2
#define AXI_GRAYED      4           /* (A13) a check list's: grayed, not enabled, a header */
#define AXI_OFF         8
#define AXI_HEADER      16

/* a scroll bar: AESXCL's own and every scrolling component's */
struct ax_sb {
    int vert, min, max, page, pos, small, large;
    short x, y, w, h;               /* in the control */
    int hot, pressed;               /* SBH_ */
    int grab, grab_pos;             /* the thumb dragged: where it was taken */
    int disabled, hover;            /* hover: the mouse over its control (ax_is_hot) */
    int thumb;                      /* the thumb's length as of a page this long (Max reached all the same); 0 page's */
    int vb, rev, taken;             /* VB6's (ax_set_sb_vb); Min above Max; the position where the thumb was taken */
    int ask_min, ask_max, ask_pos;  /* as they were set */
    int arrow;                      /* its arrows' length; 0 as thick as it is (Windows's own has its one) */
};
enum { SBH_NONE, SBH_DEC, SBH_INC, SBH_PAGEDEC, SBH_PAGEINC, SBH_THUMB };

struct AxControl {
    AxKind kind;
    char name[64];
    AxControl *parent, *form;
    AxControl **kids;
    int nkids, capkids;
    int left, top, width, height;
    int told_w, told_h;             /* the size its OnResize was last told; -1 none yet (a form's: not used) */
    int align, anchors;
    int base_w, base_h;             /* the parent's client size its anchors were last measured against; -1 none */
    char *caption;                  /* as set, '&' and all */
    char *shown;                    /* as drawn: the '&'s out */
    int ul;                         /* the shortcut's byte in shown, -1 none */
    unsigned accel;                 /* the shortcut's letter, lower case; 0 none */
    int enabled, visible, tab_order, tab_stop;
    int cursor;                     /* AX_CR*: the mouse's form over it */
    intptr_t tag;
    /* a button, a check box, a radio button */
    int checked;                    /* AX_CB* */
    int allow_grayed, is_default, is_cancel, modal_result;
    /* a label, a panel */
    int alignment, auto_size, bevel_outer;
    int painting;                           /* (A13 V7) its OnPaint is at work: no drawing of it is asked for */
    AxControl *focus_control;
    TEDINFO ted;
    /* an edit field */
    int read_only, max_length;
    uint32_t password_char;
    XEDITINFO *xe;
    int xe_ready;
    char *ebuf;
    long changes;                   /* edit_x_changes as last seen */
    char *seltext;
    struct ax_undo *undo;           /* (A13) the user's last change of its text: ax_undo.c; NULL none */
    struct ax_hot { int key, bad, instead; } *hot;  /* (A13) an edit field that is a hot key's (ax_hotkey.c); NULL it is not */
    struct ax_flow *flow;           /* (A13) a flow panel, a grid panel (ax_flow.c); NULL none */
    struct ax_itemx *itemx;         /* (A13) a list view's, a tree view's: its items edited, drawn by the program; NULL neither */
    int inner;                      /* (A13) the library's own, in another control: its editor */
    struct ax_nat *nat;             /* Windows's own control over it (ax_nat.h); NULL AESXCL's drawing alone */
    int nat_news;                   /* what that control has to tell (AXG_*) */
    int nat_under;                  /* another component lies over it: drawn by AESXCL (ax_nat_under) */
    int want_sel, want_len;         /* (A13 V3) its selection, in characters, until it has an editor */
    /* A3: a self-drawn component */
    const struct ax_class *cls;
    void *ud;                       /* its own state */
    AxCanvas *canvas;               /* its Canvas (A6a: ax_canvas), made when asked for */
    /* A6b: its Font and Color -- its own (own_font, own_back), else its parent's font (ParentFont); its Hint */
    char font_name[64];
    short font_size, font_style;    /* points (0: the system's); AX_FS* */
    uint32_t font_color;            /* AX_CLNONE: the theme's ink */
    uint32_t back_color;            /* AX_CLNONE: the theme's ground */
    unsigned char own_font, own_back;
    char *hint;
    char *hint_text;                /* an edit's, a memo's TextHint: shown while it is empty */
    int word_wrap;                  /* a label's WordWrap: its lines wrapped at its width (self-drawn) */
    USERBLK ub;
    AxControl *popup;               /* PopupMenu */
    AxControl *buddy;               /* an edit field's up-down (Associate) */
    struct ax_edges *edges;         /* (A13) an edit field's buttons at its ends */
    AxControl *action;              /* its TAction (A3d) */
    struct ax_more *more;           /* (A13) the properties of ax_more.c it has not as they are by default; NULL none */
    unsigned char act_own;          /* what the program set of it since: its own, no more the action's (AXO_*) */
    AxControl *images;              /* its TImageList */
    int image_index;                /* a menu item's, an action's ImageIndex; -1 none */
    /* the descriptors' classes (ax_desc.c) */
    const char *vcl;                /* its VCL class when the kind alone does not say it ("TRadioGroup"); NULL */
    int variant;                    /* VAR_*: what of its kind it is */
    struct ax_kept *kept;           /* members kept for later (a hint, a font, a colour: AX_MEMBER_KEPT) */
    AxControl *buddy_label;         /* a labelled edit's label */
    short rsc_obj;                  /* its object in the GEM resource it was made from (ax_rsc.c); -1 none */
    /* A3: a timer */
    int interval;
    long long due;                  /* its next tick, ms */
    /* A3: a menu, a menu item */
    char *shortcut;
    uint16_t sc_key;                /* the shortcut as GEM's key: its ASCII (lower case) or scan code, */
    short sc_ks;                    /*   and the keyboard's state */
    int radio, menu_default;
    void *menu;                     /* a TMainMenu's or TPopupMenu's tree (ax_menu.c) */
    /* where it is */
    short obj;                      /* its object in the form's tree; -1 none */
    struct ax_handler ev[EV_COUNT];
    struct ax_form *f;              /* a form's */
};

struct ax_form {
    short whandle;                  /* 0: not open */
    OBJECT *tree;
    AxControl **objctl;             /* object -> control */
    int nobj;
    int dirty;                      /* the tree to build again */
    int border_style, position, key_preview;
    int sized, sized_w, sized_h;            /* a WindowState's size, told already: the message of it to come */
    int modal, closing;
    AxControl *active, *hot;
    int placed;                     /* its place chosen once */
    AxControl *menu;                /* its TMainMenu */
    struct ax_scroll *scroll;       /* its AutoScroll (ax_scroll.c); NULL none */
    int locked, pending;            /* ax_begin_update's count; a paint held (pending 2: the whole form's) */
    GRECT pend;                     /* the held paints' area (pending 1) */
    short exit_obj;                 /* a resource's form: the EXIT button's object it closed with; -1 */
    struct ax_lang_prop *lang;      /* A6d: its .xfm's words, translated again when the language changes */
    int nlang;
    AxControl *wbar[2];             /* the window's own sliders (ax_form_scrollbar), [AX_SBHORIZONTAL] [AX_SBVERTICAL] */
    struct pbxdata *surface;        /* (A13 V3) what is drawn on it, VB6's way (ax_desc.c); NULL nothing */
    int in_paint;                   /* its OnPaint is at work (ax_form_onpaint) */
    int state;                      /* WindowState while it is not open: AX_WS* */
    int style;                      /* (A13 V7) FormStyle: AX_FS* */
    struct ax_mdi *mdi;             /* an MDI frame's children (ax_mdi.c), once it was shown */
    AxControl *winmenu;             /* and its WindowMenu: the item with the list of them (a child's own menu's too) */
    int keys_off;                   /* its focused control shows no focus: another child, or the frame, has the keys */
    long keys_sel[3];               /* and what was selected in it */
    AxControl **winitem;            /* the items made there, the line before them first (ax_mdi.c) */
    int foot;                       /* the status bar's height the AES was last told (ax_foot_sync) */
    int cs_w, cs_h, cs_foot;        /* the size the last ax_set_client_size made (0: none), its bar had the sizer (ax_foot_fit) */
    short wsl[2][2];                /* what the AES was last told of each: its place and size (0-1000); -1 not yet */
};

/* the application's */
extern AxControl *ax_forms[64];
extern int ax_nforms;
void ax_action_own(AxControl *c, int what);     /* the program set it: AXO_* (ax_actions.c) */
void ax_action_gone(AxControl *a);              /* an action is freed: its controls have none */
int ax_tell_sizes(AxControl *form);         /* OnResize of the controls sized since; 0: a handler closed the form */

#define AX_NONVISUAL(k)  ((k) >= AX_TIMER)
#define AX_DRAWN(k)      ((k) >= AX_LISTBOX && (k) < AX_TIMER)

/* ax_mdi.c (A13 V7): a child's window is not the AES's, its handle is answered for here */
short axw_real(short h);                    /* the AES's window it is in (any other handle: itself) */
short axw_get(short h, short what, short *a, short *b, short *c, short *d);
short axw_set(short h, short what, short a, short b, short c, short d);
short axw_set_str(short h, short what, const char *s);
short axw_find(short x, short y);
short axw_open(short h, short x, short y, short w, short ht);
short axw_close(short h);
short axw_delete(short h);
short axw_edit_evnt(OBJECT *t, short obj, short h, EVNT *ev, long *err);
void axw_edit_point(OBJECT *t, short obj, short h, short mx, short my, short extend, short words);
void axw_edit_insert(OBJECT *t, short obj, short h, const char *text);
short axw_edit_cut(OBJECT *t, short obj, short h);
short axw_edit_paste(OBJECT *t, short obj, short h);
#ifndef AX_MDI_C
#undef wind_get
#undef wind_set
#undef wind_set_str
#undef wind_find
#undef wind_open
#undef wind_close
#undef wind_delete
#define wind_get        axw_get
#define wind_set        axw_set
#define wind_set_str    axw_set_str
#define wind_find       axw_find
#define wind_open       axw_open
#define wind_close      axw_close
#define wind_delete     axw_delete
#define edit_evnt       axw_edit_evnt
#define edit_x_point    axw_edit_point
#define edit_x_insert   axw_edit_insert
#define edit_x_cut      axw_edit_cut
#define edit_x_paste    axw_edit_paste
#endif
int ax_has_keys(const AxControl *c);            /* its form's focused control; the active one's among an MDI form's */
int ax_mdi_frame_size(const AxControl *form, int *w, int *h);   /* a child's: what its frame takes; 0 not a child */
int ax_mdi_shows(const AxControl *c, int x, int y, int w, int h, GRECT *r, int max);
void ax_mdi_painted(AxControl *form, const GRECT *clip);
int ax_mdi_part(const AxControl *c);        /* a scroll bar of a frame's client */
AxControl *ax_mdi_menu_form(AxControl *form);
void ax_mdi_activate(AxControl *form);
void ax_mdi_focus(AxControl *form);
void ax_mdi_prepare(AxControl *form);
void ax_mdi_opened(AxControl *form);
short ax_mdi_create(AxControl *c);
void ax_mdi_place(AxControl *c, short h);
void ax_mdi_shown(AxControl *c);
void ax_mdi_hidden(AxControl *form);
void ax_mdi_free(AxControl *form);
void ax_mdi_idle(void);
int ax_mdi_state(const AxControl *form);    /* AX_WS*; -1 not an open child */
int ax_mdi_set_state(AxControl *form, int state);
void ax_mdi_on_screen(const AxControl *form, short *x, short *y);
int ax_mdi_cursor(short mx, short my);
int ax_mdi_press(short mx, short my, short mb, short clicks);
int ax_mdi_key(AxControl *form, uint16_t key, int ks);

/* ax_form.c, for ax_mdi.c */
int ax_form_message(short *m);
void ax_native_sync(AxControl *form, int open);

/* ax_more.c (A13): AM_*, a number each; ax_more_set lays the form out and draws it again */
enum { AM_LAYOUT,                           /* a label's Layout, a panel's VerticalAlignment: 0 top, 1 middle, 2 bottom; -1 not said */
       AM_TRANSPARENT, AM_SHOWACCEL,        /* a label's */
       AM_BEVELINNER, AM_BEVELWIDTH, AM_BORDERWIDTH, AM_SHOWCAPTION, AM_PADLEFT, AM_PADTOP, AM_PADRIGHT, AM_PADBOTTOM,
       AM_BORDER,                           /* BorderStyle: 1 bsSingle, 0 bsNone; -1 as its kind has it */
       AM_GLYPHLAYOUT, AM_MARGIN, AM_SPACING, AM_NUMGLYPHS,     /* a bitmap button's, a speed button's */
       AM_AUTOSELECT, AM_CHARCASE, AM_NUMBERSONLY,              /* an edit's (CharCase: 0 as typed, 1 upper, 2 lower) */
       AM_AUTOCOMPLETE,                     /* a combo box's: what is typed finished from its list; -1 not said (it is not) */
       AM_EXTSELECT, AM_COLUMNS, AM_OWNERDRAW,                  /* a list box's (OwnerDraw: 1 each row the program's) */
       AM_TICKMARKS, AM_TICKSTYLE, AM_SELSTART, AM_SELEND,      /* a track bar's */
       AM_PBSTATE,                          /* a progress bar's: 0 normal, 1 an error, 2 paused */
       AM_THOUSANDS, AM_ALIGNLEFT, AM_ARROWKEYS,                /* an up-down's */
       AM_BEVELED, AM_AUTOSNAP, AM_LIVE,    /* a splitter's (LIVE: ResizeStyle, 0 none, 1 line, 2 update, 3 pattern) */
       AM_TABPOS, AM_TABSTYLE, AM_MULTILINE, AM_HOTTRACK, AM_TABHEIGHT, AM_TABWIDTH, AM_TABHIDDEN,
       AM_WRAPABLE, AM_EDGES, AM_LIST, AM_GRIDBARS, AM_FIXEDCOLOR, AM_GRIDLINE,      /* a tool bar's */
       AM_MINDATE, AM_MAXDATE,              /* y * 10000 + m * 100 + d; 0 none */
       AM_ENDDATE, AM_MULTISELECT, AM_NOTODAY, AM_NOTODAYCIRCLE, AM_WEEKNUMBERS, AM_SHOWCHECK, AM_UNCHECKED, AM_UPDOWN,
       AM_WITHMARGINS, AM_MARLEFT, AM_MARTOP, AM_MARRIGHT, AM_MARBOTTOM,  /* its Margins, when aligned with them */
       AM_MINW, AM_MINH, AM_MAXW, AM_MAXH,  /* its Constraints; 0 none */
       AM_SHOWHINT,                         /* -1 as its parent */
       AM_BORDERICONS,                      /* a form's: 1 the system menu (and the closer), 2 minimize, 4 maximize, 8 help */
       AM_DRAGMODE, AM_DRAGCURSOR,          /* 1: a press moved drags it */
       AM_COUNT };
struct ax_more {
    int v[AM_COUNT];
};
int ax_more(const AxControl *c, int which);
int ax_more_put(AxControl *c, int which, int v);
void ax_more_set(AxControl *c, int which, int v);
void ax_more_free(AxControl *c);
int ax_more_drawn(const AxControl *c);      /* its object is drawn by ax_more_draw, not by the AES */
int ax_more_draw(AxControl *c, short x, short y, short w, short h);
int ax_panel_edge(const AxControl *c);      /* a panel's border and bevels, pixels */
short ax_ink_of(const AxControl *c);        /* its text's pen: disabled, its Font.Color, the theme's */
void ax_text_box(const AxControl *c, short x, short y, short w, short h, int just, int layout, int wrap, short ink);
void ax_text_box_size(const AxControl *c, int wrap, int *w, int *h);
void ax_case_fix(AxControl *c);             /* its text as its CharCase has it */
char *ax_edit_chars(AxControl *c);          /* (ax_core.c) an edit's, a memo's, a combo box's text itself; NULL none */
OBJECT *ax_edit_object(AxControl *c, short *obj);       /* its editor, once it has one */
int ax_undo_key(AxControl *c, uint16_t key, int ks);    /* (ax_undo.c) a key for its editor: 1 it was Ctrl+Z, done */
void ax_type_text(AxControl *c, const char *s);         /* (ax_core.c) as ax_set_sel_text, but the user's */
void ax_undo_before(AxControl *c);          /* the user is about to change its text... */
void ax_undo_after(AxControl *c);           /* ...has changed it (before its OnChange) */
void ax_undo_drop(AxControl *c);            /* the program has: nothing to undo */
void ax_combo_typed(AxControl *c);          /* (ax_list.c) its item is the one of its text, if there is one */
void ax_edit_seen(AxControl *c);            /* its text's changes until now are known: no OnChange for them */
void ax_caption_again(AxControl *c);        /* (ax_core.c) its Caption read again: ShowAccelChar */
void ax_edges_draw(short x, short y, short w, short h, int sunk);      /* (ax_draw.c) one pixel of 3D around */

/* ax_core.c */
void ax_tree_build(AxControl *form);
void ax_tree_sync(AxControl *form);         /* every object from its control */
void ax_obj_sync(AxControl *c);
void ax_realign(AxControl *c);              /* its children's places: Align, Anchors */
void ax_client_area(const AxControl *c, int *x, int *y, int *w, int *h);
int ax_line_height(void);                   /* the UI font's line, pixels */
int ax_text_width(const char *s);
short ax_ui_font(short *points);            /* the UI font's id on the AES's workstation, and its points */
void ax_changed(AxControl *c);              /* a property changed: the form laid out and drawn again */
/* how deep objc_draw and objc_find go in a form's tree: all of it (GEM's MAX_DEPTH is 8; a panel in a sheet in a
 * splitter in a page goes deeper -- AESBuilder's designer, 2026-12-03) */
#define AX_DEPTH 64
void ax_edit_setup(AxControl *c);
/* A6b: a control's font (ax_font.c): its own or a parent's; the theme's when none (0) */
int ax_font_spec(const AxControl *c, const char **family, short *points, short *style);
short ax_font_id(const char *family);       /* a family's VDI font id; the UI font's if none */
void ax_font_on(const AxControl *c);        /* the VDI's text font: the control's */
int ax_text_width_of(const AxControl *c, const char *s);
int ax_line_height_of(const AxControl *c);
short ax_rgb_pen(uint32_t color);           /* a colour's VDI pen (a pool of 32) */
uint32_t ax_rgb(uint32_t color);            /* a colour as 0xRRGGBB, the system's the theme's (ax_canvas.c) */
void ax_font_init(void);
void ax_font_applied(AxControl *c);         /* (ax_core.c: labels sized again) */
void ax_hint_forget(AxControl *c);          /* (ax_form.c: c going, its tool tip with it) */
int ax_label_wrap_height(AxControl *c);     /* its lines' height at its width */
void ax_edit_font(void *tree, short obj, const AxControl *c);
void ax_ctl_set_font(AxControl *c, const char *name, int size, int style);
const char *ax_ctl_font_name(const AxControl *c);
int ax_ctl_font_size(const AxControl *c);
int ax_ctl_font_style(const AxControl *c);
void ax_ctl_set_color(AxControl *c, uint32_t color);
uint32_t ax_ctl_color(const AxControl *c);
uint32_t ax_ctl_ink(const AxControl *c);
int ax_effectively_enabled(const AxControl *c);
int ax_effectively_visible(const AxControl *c);
void ax_fire(AxControl *c, int ev);         /* a notify event */
void ax_set_ev(AxControl *c, int ev, void (*fn)(void), void *data);
char *ax_strdup(const char *s);
/* A6d (ax_lang.c): a form's word from its .xfm, its id remembered; the translation (else en) */
int ax_lang_translatable(const char *prop);
struct XfmObj;
void ax_xfm_apply(AxControl *c, const struct XfmObj *o);    /* (A13 V4) an .xfm object's properties, no handlers (ax_xfm.c) */
const char *ax_lang_form_text(AxControl *c, const char *prop, const char *en);
void ax_lang_forget(AxControl *form);

/* what is drawn on the screen in no window (a drop-down: kind 1) kept, to be put back by aes_screen_back
 * (aes_int.h's): Windows's shell is told the kind (it shows it in an overlay window), and X11's (A8:
 * AESXCL_X11, linux\build.sh's); GemX's AES keeps it as it is */
#if defined(_WIN32) || defined(AESXCL_X11)
#define AX_SCREEN_KEEP(x, y, w, h, kind) aes_screen_keep(x, y, w, h, kind)
#else
#define AX_SCREEN_KEEP(x, y, w, h, kind) aes_screen_keep(x, y, w, h)
#endif

/* AXTRACE=1 (A7a, ax_trace.c): "AESXCL: ..." lines on the standard output */
int ax_tracing(void);
void ax_trace(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
const char *ax_trace_q(const char *s);
const char *ax_trace_name(const AxControl *c);
void ax_trace_program(const char *argv0);
const char *ax_trace_program_name(void);
void ax_trace_form(AxControl *form);

/* a key word as AESXCL reads it: GemX's keys as a PC's (ax_gemx.c) -- End, which GemX's AES gives as the ST's Undo
 * (61h); Alt and a letter or a digit, which it gives without its character (TOS's), the layout's unshifted one */
#if defined(_WIN32)
#define ax_key_norm(k, ks) (k)
#else
uint16_t ax_key_norm(uint16_t k, short ks);
#endif

/* ax_form.c */
void ax_form_paint(AxControl *form, const GRECT *clip);   /* NULL: all */
void ax_invalidate(AxControl *c);
void ax_invalidate_rect(AxControl *c, short x, short y, short w, short h);   /* a part of it (its own x, y) */
void ax_form_place_root(AxControl *form);
void ax_focus_to(AxControl *form, AxControl *c, int by_key);
void ax_form_free(AxControl *form);
void ax_do_click(AxControl *c);             /* a button's, a check box's, a radio's action, then OnClick */
void ax_abs_xy(const AxControl *c, short *x, short *y);   /* where it is on the screen */
int ax_is_hot(const AxControl *c);          /* the mouse over it */
long long ax_now_ms(void);

short ax_wkind(int border_style);
short ax_form_wkind(const AxControl *form);
/* the form's status bar when the AES keeps its place at the window's bottom, under the window's own sliders and beside
 * its sizer (WF_STATUSBAR: GemX's and Windows's; ax_form.c); NULL none.  right, bottom: what the window's work area
 * has beyond the client area (the sliders); gap: the sizer's width */
AxControl *ax_form_foot(const AxControl *form, int *right, int *bottom, int *gap);
short ax_foot_kind(const AxControl *form);  /* the window's kind that makes the client area's size */
void ax_foot_sync(AxControl *form, short h);
int ax_foot_has_sizer(const AxControl *form);   /* GEM's frame: the sizer is in the status bar, no column or row of its own */
void ax_foot_fit(AxControl *form);          /* a form not yet open keeps its client size when that changes */
int ax_foot_grip(const AxControl *bar);     /* the bar draws its grip itself */
#ifndef WF_STATUSBAR
#define WF_STATUSBAR 0x4758                 /* (GemX's, 2026-12-31) */
#endif
void ax_wbar_sync(AxControl *c);            /* a window's slider (ax_form_scrollbar) told to the AES; else nothing */
int ax_sb_step(struct ax_sb *s, int part);  /* a scroll bar moved by an arrow or a page (SBH_); 1 it moved */   /* its window's: ax_wkind, AX_NOBAR for a dialog's */           /* the AES window's parts for a TFormBorderStyle */
void ax_set_state(AxControl *c, int state);

/* the look's hints (Windows: look_win.c) */
void ax_look_focus(AxControl *c);
void ax_look_hot(AxControl *c);
void ax_hints_again(AxControl *form);       /* the form's tree built again: the hints name its objects */
void ax_hints_forget(AxControl *c);         /* c freed (and what it holds): the hints no longer name it */

/* ax_draw.c: drawing in the theme, on the AES's workstation, within the AES's clip */
short ax_vh(void);
short ax_pen(int tc);                       /* a theme colour's pen (TC_*) */
void ax_fill(short x, short y, short w, short h, short pen);
void ax_frame(short x, short y, short w, short h, short pen);
void ax_draw_text(short x, short y, const char *s, short pen);         /* its top left */
void ax_draw_text_in(short x, short y, short w, short h, const char *s, short pen, int just);   /* centred up and down */
void ax_clip_push(short x, short y, short w, short h);          /* within the AES's */
void ax_clip_pop(void);
void ax_clip_get(short *x, short *y, short *w, short *h);       /* the clip now: the stack's top, else the AES's */
void ax_arrow(short x, short y, short w, short h, int dir, short pen);   /* dir: AXS_UP... */
void ax_focus_rect(short x, short y, short w, short h);
void ax_part(int part, int state, short x, short y, short w, short h);  /* the system's look, else the theme's */
short ax_sb_size(void);                     /* a scroll bar's width */

/* ax_ud.c: self-drawn components, scroll bars, string lists */
const struct ax_class *ax_class_of(AxKind kind);
short ax_ud_draw(PARMBLK *pb);
void ax_sb_draw(struct ax_sb *s, short ox, short oy);
int ax_sb_hit(const struct ax_sb *s, int x, int y);             /* control-relative */
int ax_sb_mouse(struct ax_sb *s, int ev, int x, int y);         /* 1: pos changed */
void ax_sb_set(struct ax_sb *s, int min, int max, int page, int pos);
int ax_sb_posmax(const struct ax_sb *s);
void ax_strings_clear(struct ax_strings *l);
int ax_strings_insert(struct ax_strings *l, int i, const char *s);
void ax_strings_delete(struct ax_strings *l, int i);
void ax_strings_set_text(struct ax_strings *l, const char *text);
struct ax_strings *ax_items_of(const AxControl *c);             /* NULL: none */

/* a track bar's, a progress bar's, an up-down's numbers (ax_bars.c) */
struct ax_range {
    int min, max, pos, page, line, step, freq, vert, wrap, inc;
    AxControl *associate;
    int *ticks, nticks;             /* a track bar's SetTick (TickStyle tsManual) */
    int dir;                        /* an up-down's last step: 1 up, -1 down */
    int grab, grab_pos, pressed;    /* the mouse: the thumb dragged, a button held (1 up/right, -1 down/left) */
};
struct ax_range *ax_range_of(const AxControl *c);   /* NULL: not one of those */
void ax_range_moved(AxControl *c);  /* drawn again, the associate's text, OnChange */
void ax_date_limits(AxControl *c);          /* ax_dates.c: its MinDate or MaxDate is another */
void ax_check_mark(AxControl *c, int x, int y, int size, int on);    /* ax_more.c: a check box alone */
/* ax_scroll.c (A13): what scrolls */
void ax_scroll_box(AxControl *panel);       /* a panel made a TScrollBox */
void ax_scroll_bars_room(const AxControl *c, int *r, int *b);
void ax_scroll_origin(const AxControl *c, int *x, int *y, int *w, int *h);
void ax_scroll_layout(AxControl *c);
void ax_scroll_open(AxControl *form);
void ax_scroll_draw(AxControl *form, const GRECT *r);
short ax_scroll_find(AxControl *form, short x, short y);
int ax_scroll_shows(AxControl *c);
void ax_scroll_free(AxControl *form);
void ax_panel_draw(AxControl *c, int x, int y, int w, int h);       /* ax_more.c: a panel's ground, bevels, border and caption */
void ax_image_again(AxControl *c);           /* ax_tools.c: its Transparent is another */
void ax_updown_show(AxControl *updown);     /* its number in its associate again */
int ax_constrain(AxControl *c, int *w, int *h);    /* a new size within its Constraints; 0: not (OnCanResize) */
int ax_shows_hint(const AxControl *c);
int ax_updown_pos(AxControl *updown);      /* its number, what was typed into its edit too */
void ax_updown_place(AxControl *updown);    /* beside its associate */
int ax_updown_key(AxControl *edit, uint16_t key);   /* an associate's Up and Down: 1 taken */

/* ax_tabs.c */
extern const struct ax_class ax_databar_class;      /* TDataControl (VB6's Data; ax_desc.c makes it of a panel) */
extern const struct ax_class ax_trackbar_class, ax_progress_class, ax_updown_class, ax_statusbar_class,
    ax_splitter_class, ax_bevel_class, ax_tabs_class;
int ax_tab_height(void);
void ax_tabs_edges(const AxControl *c, int *l, int *t, int *r, int *b);     /* its pane's insides from its edges */
void ax_pages_layout(AxControl *pages);     /* its sheets: the client's size, the active one alone shown */
void ax_page_gone(AxControl *c, int i);      /* page i left it: the page that shows stays the same one */
int ax_pages_key(AxControl *form, AxControl *active, int back);   /* Ctrl+Tab: 1 a page changed */
struct ax_strings *ax_tabs_items(const AxControl *c);
struct ax_strings *ax_status_items(const AxControl *c);

/* a list box's, a check list box's, a combo box's and a list view's rows (a list view's data starts with it) */
struct listdata {
    struct ax_strings it;
    int index, top, item_h, multi, sorted, anchor;
    struct ax_sb sb;
    int sb_on, sb_drag;
    /* a combo box */
    int style, dropcount, colors;           /* colors: a colour box (each item's object its 0xRRGGBB | 1 << 24) */
    int color_ext;                          /* a colour box's extended colours shown (Style) */
    OBJECT pt[1];                           /* the editable part's own tree */
    XEDITINFO *xe;
    char *buf;
    int pt_ready;
    long changes;
    int measured;                           /* the items OnMeasureItem was asked of */
    int drawn, dstate, dx, dy, dw, dh;      /* the row OnDrawItem draws now, 1 the first; 0 none */
    uint32_t ink[63];                       /* the rows' own colours: an item's flags >> AXI_INK_SHIFT, 1 the first */
    int nink;
    /* a list view's OwnerData: it has its rows' flags (it.fl) and none of their texts; the one row it asked for last */
    int virt, vat, asking;                  /* vat: that row + 1, 0 none; asking: the program tells it now */
    char *vtext;
    void *vrow;                             /* its sub-items and picture (a struct lvrow) */
};
#define AXI_INK_SHIFT   8
enum { AX_NPNONE, AX_NPITEM, AX_NPBOX, AX_NPBUTTON, AX_NPHEAD };       /* ax_nat_hit's parts (ax_nat.h's AXP_*) */
/* the pen a row is written in: its own colour (a pen tuned to it), else PEN */
short ax_list_ink(struct listdata *d, int i, short pen);
OBJECT *ax_combo_tree(AxControl *c);         /* a combo box's editable part: its editor (NULL not made yet), */
char *ax_combo_buf(AxControl *c);           /* its text (NULL: a drop-down list), */
long *ax_combo_changes(AxControl *c);       /* its changes as last seen */
void ax_sel_apply(AxControl *c, OBJECT *t, short o);   /* the selection given before the editor was (ax_core.c) */
void ax_lv_show_row(AxControl *c, int i);
/* the list d dropped down for c's field at x, y (in c), w by h: the row chosen, -1 none */
int ax_drop_list(AxControl *c, struct listdata *d, int x, int y, int w, int h);
const char *ax_lv_text(const AxControl *c, int i);     /* an OwnerData list's: asked for */
int ax_lv_item_at(const AxControl *c, int x, int y);

int ax_hotkey_key(AxControl *c, uint16_t key, int ks);      /* ax_hotkey.c */

/* ax_flow.c: flow panels, grid panels */
void ax_flow_free(AxControl *c);
void ax_flow_added(AxControl *c, AxControl *k);
void ax_flow_gone(const AxControl *c, const AxControl *k);
void ax_flow_sized(AxControl *k);
void ax_flow_again(AxControl *c);
int ax_flow_arrange(AxControl *c, int x, int y, int w, int h);

/* ax_itemx.c: items edited, drawn by the program */
extern int ax_itemx_inside;
extern int ax_focus_came;                   /* this press of the mouse brought its control the focus (ax_form.c) */
void ax_itemx_free(AxControl *c);
void ax_item_edit_wait(AxControl *c, int item);
long ax_item_edit_tick(int fire);
int ax_item_draws(const AxControl *c);      /* AX_ID* */
/* the program asked: its picture (malloc'd, clear where it drew nothing; NULL none), *rest: the control draws it too */
uint32_t *ax_item_ask(AxControl *c, int item, int sub, int x, int y, int w, int h, int state, AxItemLook *look, int *rest, int *pw,
                      int *ph);
int ax_list_choose(AxControl *c, struct listdata *d, int i, int ks, int toggle);   /* the user's: 1 changed */
void ax_combo_pick(AxControl *c, int i);     /* the user's choice in its list */
/* OnDrawItem's picture of a row (malloc'd; NULL: it draws none) */
uint32_t *ax_list_row_image(AxControl *c, int i, int x, int y, int w, int h, int state, int *pw, int *ph);

/* ax_dates.c, ax_dialogs.c, ax_actions.c (A3d) */
extern const struct ax_class ax_calendar_class, ax_picker_class;
void ax_nonvisual_init(AxControl *c);       /* a dialog's, an image list's, an action's own state */
void ax_nonvisual_fini(AxControl *c);
void ax_images_draw(AxControl *list, int i, short x, short y, int disabled);   /* nothing for no list or picture */
void ax_images_size(const AxControl *list, int *w, int *h);
unsigned ax_images_serial(const AxControl *list);           /* another number when its pictures are others */
void ax_actions_idle(void);                 /* the actions' OnUpdate, and their state into their controls */
void ax_action_click(AxControl *c);         /* a control's or a menu item's click: its action's Execute */
/* (A13, ax_bars.c) an edit field's buttons */
void ax_edges_place(AxControl *edit, OBJECT *o);    /* its object made narrower, they beside it */
void ax_edges_parent(AxControl *edit);              /* where it is now */
void ax_edges_drop(AxControl *edit);                /* gone with it */
void ax_edges_free(AxControl *edit);
void ax_edges_leave(AxControl *edit);               /* the focus goes */
int ax_edges_char(const AxControl *edit, uint32_t ch);      /* 0: not one a number has */
int ax_is_edge(const AxControl *c);                 /* such a button */
int ax_link_over(AxControl *c, int x, int y);       /* (ax_link.c) a link of a link label's is there */
void ax_find_deliver(void);
void ax_tray_deliver(void);                         /* (ax_tray.c) */
void ax_tray_done(void);
extern AxControl *ax_no_click;              /* a check box that takes its action's Checked: no OnClick */
void ax_action_changed(AxControl *a);       /* its properties into the controls linked to it */
int ax_actions_key(AxControl *form, uint16_t key, int ks);      /* an action's shortcut: 1 executed */
int ax_shortcut_matches(const AxControl *c, uint16_t key, int ks);
void ax_images_init(AxControl *c);
uint32_t *ax_load_argb(const char *path, int *w, int *h);      /* a picture file's pixels, malloc'd; NULL none */
void ax_cv_paint_part(AxCanvas *cv, int x, int y, int w, int h, uint32_t back);   /* a cell's paint (ax_canvas.c) */
void ax_cv_release(AxCanvas *cv);           /* a control's canvas freed (after its paint, if it paints) */
uint32_t *ax_scale_argb(const uint32_t *src, int sw, int sh, int w, int h);
extern const struct ax_class ax_toolbar_class, ax_toolbutton_class, ax_speed_class, ax_bitbtn_class, ax_image_class;
void ax_toolbar_layout(AxControl *bar);     /* its children in a row */
int ax_tool_click(AxControl *c);            /* a tool, speed or bitmap button's own part of a click: 1 handled */
void ax_images_fini(AxControl *c);

/* ax_desc.c: the descriptors' classes */
enum { VAR_NONE, VAR_RADIOGROUP, VAR_LABELEDEDIT, VAR_VALUELIST, VAR_DROPDOWNLIST, VAR_HLINE, VAR_VLINE, VAR_STATICTEXT,
       VAR_PICTUREBOX, VAR_MASKEDIT, VAR_RICHEDIT, VAR_WEBBROWSER, VAR_LAYOUT, VAR_SCROLLBOX, VAR_DRIVELIST, VAR_DIRLIST,
       VAR_FILELIST, VAR_FOLDERDIALOG, VAR_LINE, VAR_DATABAR, VAR_USERCONTROL, VAR_MDI };
struct ax_kept {
    char *name, *value;
    struct ax_kept *next;
};
void ax_kept_free(AxControl *c);
extern const struct ax_class ax_shape_class;
int ax_images_file(const AxControl *list, int i, const char **path);   /* the file a picture came from */
void ax_desc_moved(AxControl *c);
void ax_pbx_picture(AxControl *c, const uint32_t *px, int w, int h);  /* a picture box's Picture (ax_desc.c) */
const uint32_t *ax_pbx_pixels(const AxControl *c, int *w, int *h);
void ax_surface_draw(AxControl *form, short x, short y, short w, short h);  /* a form's ground, what was drawn on it */
void ax_surface_free(AxControl *form);
void ax_form_onpaint(AxControl *form);      /* its OnPaint: what it drew the last time goes, what it draws now comes */
int ax_alive(const AxControl *c);           /* (ax_form.c) no form nor control freed meanwhile */
const struct _ncomp_t *ax_desc_comp(const AxControl *c);            /* its descriptor (ax_desc.c), NULL none */
void ax_layout_init(AxControl *c, int ncols, int nrows);   /* ax_layout.c: a panel or group box made a grid layout */
void ax_layout_free(AxControl *c);
void ax_layout_arrange(AxControl *layout);           /* a composite moved or resized: its parts with it */
void ax_grid_info(const AxControl *c, int *fcols, int *frows, int *defw, int *defh);
const char *ax_simple_text(const AxControl *c);
AxControl *ax_splitter_target(AxControl *c);   /* the control a splitter resizes; NULL none */

/* ax_views.c, ax_grid.c */
extern const struct ax_class ax_header_class, ax_listview_class, ax_treeview_class, ax_grid_class;

/* ax_list.c, ax_memo.c, ax_menu.c */
extern const struct ax_class ax_listbox_class, ax_combobox_class, ax_memo_class, ax_scrollbar_class;
extern const struct ax_class ax_paintbox_class;  /* ax_paint.c */
void ax_list_changed(AxControl *c);         /* its items changed: scroll bar, index */
void ax_memo_lines_changed(AxControl *c);
int ax_memo_line_count(AxControl *c);
const char *ax_memo_line(AxControl *c, int i);
void ax_memo_set_lines(AxControl *c, struct ax_strings *l);
int ax_menu_letter(AxControl *form, short wh, unsigned letter);  /* Windows: the bar opened by Alt and a letter, F10 (0) */
void ax_menu_changed(AxControl *c);         /* a menu or an item changed: its tree again */
void ax_menu_free(AxControl *c);
AxControl *ax_menu_item_of(AxControl *menu, short obj);
int ax_menu_key(AxControl *form, uint16_t key, int ks);         /* a menu item's shortcut: 1 clicked */
void ax_menu_bar_show(AxControl *form);
AxControl *ax_menu_bar_form(void);
void ax_menu_selected(short title, short item);
const char *ax_combo_text(AxControl *c);
void ax_combo_set_text(AxControl *c, const char *s);
void ax_memo_set_text(AxControl *c, const char *s);
OBJECT *ax_memo_tree(AxControl *c);         /* its editor's tree, object 0; NULL not yet */

#endif
