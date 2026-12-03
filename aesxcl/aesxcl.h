/* AESXCL: the VCL's components on the AES, a C API.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * A form and its controls are a tree of AxControls, as the VCL's TForm and TControls are: each has a parent
 * (the form, a panel, a group box), Left/Top/Width/Height in its parent's client area, Align and Anchors,
 * Caption or Text, Enabled, Visible, TabOrder, TabStop, Tag, and events (OnClick, OnChange...).  Each form is
 * an AES window, and its controls are one AES object tree: a button is a G_BUTTON, a label a G_STRING or
 * G_TEXT, an edit field the AES's editor object, a check box and a radio button MagiC's styled buttons, a panel
 * a G_BOXTEXT, a group box MagiC's frame -- drawn by the AES, in the system's current look.
 *
 * This header is plain C and includes nothing of the AES's or the OS's: a program written against it is the
 * same on every system.  Names follow the VCL's: ax_set_caption is Caption, AX_ALCLIENT is alClient,
 * ax_on_click is OnClick.  The C++ classes (aesxcl.hpp, C++Builder's), the Pascal units (Delphi's) and the
 * Basic forms (VB6's) are made over this API.
 *
 * Strings are UTF-8.  A caption's '&' marks its shortcut (Alt with the letter), "&&" is an '&'.
 *
 * A program: ax_init, its forms made (the first is the main form), ax_run.  ax_run returns when the main form
 * is closed (or ax_terminate is called); ax_done frees everything.
 */
#ifndef AESXCL_H
#define AESXCL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AxControl AxControl;

/* the components (A2: the simple ones) */
typedef enum AxKind {
    AX_FORM = 1,            /* TForm */
    AX_LABEL,               /* TLabel */
    AX_BUTTON,              /* TButton */
    AX_EDIT,                /* TEdit */
    AX_CHECKBOX,            /* TCheckBox */
    AX_RADIOBUTTON,         /* TRadioButton */
    AX_PANEL,               /* TPanel */
    AX_GROUPBOX,            /* TGroupBox */
    AX_TABSHEET = 16,       /* TTabSheet: a page control's page (A3b) */
    /* A3: drawn by AESXCL (G_USERDEF objects) */
    AX_LISTBOX = 32,        /* TListBox */
    AX_CHECKLISTBOX,        /* TCheckListBox */
    AX_COMBOBOX,            /* TComboBox */
    AX_MEMO,                /* TMemo */
    AX_SCROLLBAR,           /* TScrollBar */
    AX_TRACKBAR,            /* TTrackBar (A3b) */
    AX_PROGRESSBAR,         /* TProgressBar */
    AX_UPDOWN,              /* TUpDown */
    AX_TABCONTROL,          /* TTabControl: tabs over a pane that holds controls */
    AX_PAGECONTROL,         /* TPageControl: its children are TTabSheets */
    AX_STATUSBAR,           /* TStatusBar */
    AX_SPLITTER,            /* TSplitter */
    AX_BEVEL,               /* TBevel */
    AX_HEADERCONTROL,       /* THeaderControl (A3c) */
    AX_LISTVIEW,            /* TListView */
    AX_TREEVIEW,            /* TTreeView */
    AX_STRINGGRID,          /* TStringGrid */
    AX_DRAWGRID,            /* TDrawGrid (its cells drawn by the program: A6's canvas) */
    AX_MONTHCALENDAR,       /* TMonthCalendar (A3d) */
    AX_DATETIMEPICKER,      /* TDateTimePicker */
    AX_COLORBOX,            /* TColorBox: a drop-down list of colours */
    AX_TOOLBAR,             /* TToolBar (A3e): its TToolButtons in a row */
    AX_TOOLBUTTON,          /* TToolButton */
    AX_SPEEDBUTTON,         /* TSpeedButton */
    AX_PAINTBOX = 56,       /* TPaintBox: the program draws it (OnPaint) and has its mouse (AESBuilder's designer) */
    AX_BITBTN = 57,         /* TBitBtn: a push button with a picture (56 is TPaintBox's, AESBuilder's) */
    AX_IMAGE,               /* TImage: a picture */
    AX_SHAPE,               /* TShape (the descriptors' table) */
    /* units of their own (their header and their library) */
    AX_CODEEDIT = 60,       /* TCodeEdit: Scintilla (axcode.h) */
    /* A3: no object of their own */
    AX_TIMER = 64,          /* TTimer */
    AX_MAINMENU,            /* TMainMenu: a form's menu bar */
    AX_POPUPMENU,           /* TPopupMenu */
    AX_MENUITEM,            /* TMenuItem: a menu's, or another item's (a submenu) */
    AX_OPENDIALOG,          /* TOpenDialog (A3d): the system's own */
    AX_SAVEDIALOG,          /* TSaveDialog */
    AX_COLORDIALOG,         /* TColorDialog */
    AX_FONTDIALOG,          /* TFontDialog */
    AX_FINDDIALOG,          /* TFindDialog: an AESXCL form (modeless) */
    AX_REPLACEDIALOG,       /* TReplaceDialog */
    AX_IMAGELIST,           /* TImageList */
    AX_ACTIONLIST,          /* TActionList: its children are TActions */
    AX_ACTION               /* TAction */
} AxKind;

/* TAlign */
enum { AX_ALNONE, AX_ALTOP, AX_ALBOTTOM, AX_ALLEFT, AX_ALRIGHT, AX_ALCLIENT };

/* TAnchors: a set */
#define AX_AKLEFT       1
#define AX_AKTOP        2
#define AX_AKRIGHT      4
#define AX_AKBOTTOM     8

/* TAlignment */
enum { AX_TALEFTJUSTIFY, AX_TARIGHTJUSTIFY, AX_TACENTER };

/* TCheckBoxState */
enum { AX_CBUNCHECKED, AX_CBCHECKED, AX_CBGRAYED };

/* TModalResult */
enum { AX_MRNONE, AX_MROK, AX_MRCANCEL, AX_MRABORT, AX_MRRETRY, AX_MRIGNORE, AX_MRYES, AX_MRNO, AX_MRCLOSE };

/* TFormBorderStyle */
enum { AX_BSNONE, AX_BSSINGLE, AX_BSSIZEABLE, AX_BSDIALOG, AX_BSTOOLWINDOW, AX_BSSIZETOOLWIN };

/* TPosition */
enum { AX_PODESIGNED, AX_PODEFAULT, AX_PODEFAULTPOSONLY, AX_PODEFAULTSIZEONLY, AX_POSCREENCENTER,
       AX_PODESKTOPCENTER, AX_POMAINFORMCENTER, AX_POOWNERFORMCENTER };

/* TPanelBevel */
enum { AX_BVNONE, AX_BVLOWERED, AX_BVRAISED, AX_BVSPACE };

/* TCloseAction */
enum { AX_CANONE, AX_CAHIDE, AX_CAFREE, AX_CAMINIMIZE };

/* TShiftState, as GEM's keyboard state gives it */
#define AX_SSSHIFT      3
#define AX_SSCTRL       4
#define AX_SSALT        8

/* ---- events: the handler and a pointer of the program's -------------------------------------------------- */

typedef void (*AxNotifyEvent)(AxControl *sender, void *data);                       /* TNotifyEvent */
typedef void (*AxKeyPressEvent)(AxControl *sender, uint32_t *key, void *data);      /* the character (Unicode): 0 eats it */
typedef void (*AxKeyEvent)(AxControl *sender, uint16_t *key, unsigned shift, void *data); /* GEM's key (scan << 8 | ASCII): 0 eats it */
typedef void (*AxCloseEvent)(AxControl *sender, int *action, void *data);           /* AX_CA*  */
typedef void (*AxCloseQueryEvent)(AxControl *sender, int *can_close, void *data);

void ax_on_click(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_dbl_click(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_change(AxControl *c, AxNotifyEvent fn, void *data);          /* an edit's text changed */
void ax_on_enter(AxControl *c, AxNotifyEvent fn, void *data);           /* the focus came */
void ax_on_exit(AxControl *c, AxNotifyEvent fn, void *data);            /* the focus went */
void ax_on_key_press(AxControl *c, AxKeyPressEvent fn, void *data);
void ax_on_key_down(AxControl *c, AxKeyEvent fn, void *data);
void ax_on_resize(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_show(AxControl *c, AxNotifyEvent fn, void *data);            /* a form */
void ax_on_hide(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_close(AxControl *c, AxCloseEvent fn, void *data);
void ax_on_close_query(AxControl *c, AxCloseQueryEvent fn, void *data);
void ax_on_timer(AxControl *c, AxNotifyEvent fn, void *data);           /* a timer's */
void ax_on_select(AxControl *c, AxNotifyEvent fn, void *data);          /* a combo box's item chosen */
void ax_on_drop_down(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_close_up(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_click_check(AxControl *c, AxNotifyEvent fn, void *data);     /* a check list box's */
void ax_on_scroll(AxControl *c, AxNotifyEvent fn, void *data);          /* a scroll bar's, as it moves */
void ax_on_popup(AxControl *c, AxNotifyEvent fn, void *data);           /* a pop-up menu's, before it shows */
void ax_on_moved(AxControl *c, AxNotifyEvent fn, void *data);           /* a splitter's, once moved */
void ax_on_column_click(AxControl *c, AxNotifyEvent fn, void *data);    /* a list view's column, a header's
                                                                         * section (ax_clicked_section) */
void ax_on_section_resize(AxControl *c, AxNotifyEvent fn, void *data);  /* a header's, a list view's, a grid's */
void ax_on_expanded(AxControl *c, AxNotifyEvent fn, void *data);        /* a tree view's node (ax_event_node) */
void ax_on_collapsed(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_find(AxControl *c, AxNotifyEvent fn, void *data);            /* a find or replace dialog's Find Next */
void ax_on_replace(AxControl *c, AxNotifyEvent fn, void *data);         /* a replace dialog's Replace, Replace All */
void ax_on_execute(AxControl *c, AxNotifyEvent fn, void *data);         /* an action's */
void ax_on_update(AxControl *c, AxNotifyEvent fn, void *data);          /* an action's, when the program is idle */

/* ---- the application ------------------------------------------------------------------------------------- */

int ax_init(int argc, char **argv);         /* 0: done (the AES there) */
void ax_run(void);                          /* Application->Run: the main form shown, until it closes */
int ax_process_messages(void);              /* what has come, handled; 0: the program ends */
void ax_terminate(void);                    /* ax_run returns */
void ax_done(void);                         /* the forms freed, the AES left */
AxControl *ax_main_form(void);

/* ---- every control --------------------------------------------------------------------------------------- */

AxControl *ax_create(AxKind kind, AxControl *parent, const char *name);    /* parent NULL: a form */
void ax_free(AxControl *c);                 /* and its children */
AxKind ax_kind(const AxControl *c);
const char *ax_name(const AxControl *c);
AxControl *ax_parent(const AxControl *c);
AxControl *ax_form_of(const AxControl *c);
int ax_count(const AxControl *c);           /* ControlCount */
AxControl *ax_control(const AxControl *c, int i);  /* Controls[i] */
AxControl *ax_find(const AxControl *form, const char *name);              /* FindComponent */

void ax_set_bounds(AxControl *c, int left, int top, int width, int height);
void ax_set_left(AxControl *c, int v);
void ax_set_top(AxControl *c, int v);
void ax_set_width(AxControl *c, int v);
void ax_set_height(AxControl *c, int v);
int ax_left(const AxControl *c);
int ax_top(const AxControl *c);
int ax_width(const AxControl *c);
int ax_height(const AxControl *c);
void ax_set_client_size(AxControl *c, int width, int height);           /* ClientWidth, ClientHeight */
int ax_client_width(const AxControl *c);
int ax_client_height(const AxControl *c);
void ax_set_align(AxControl *c, int align);
int ax_align(const AxControl *c);
void ax_set_anchors(AxControl *c, int anchors);
int ax_anchors(const AxControl *c);

void ax_set_caption(AxControl *c, const char *s);   /* Caption; an edit's Text */
const char *ax_caption(const AxControl *c);
void ax_set_text(AxControl *c, const char *s);      /* Text; others' Caption */
const char *ax_text(const AxControl *c);            /* good until it changes */
void ax_set_enabled(AxControl *c, int on);
int ax_enabled(const AxControl *c);
void ax_set_visible(AxControl *c, int on);
int ax_visible(const AxControl *c);
void ax_show(AxControl *c);                 /* Visible := True; a form: shown */
void ax_hide(AxControl *c);
void ax_set_tab_order(AxControl *c, int order);
int ax_tab_order(const AxControl *c);
void ax_set_tab_stop(AxControl *c, int on);
int ax_tab_stop(const AxControl *c);
void ax_set_tag(AxControl *c, intptr_t tag);
intptr_t ax_tag(const AxControl *c);
void ax_set_focus(AxControl *c);            /* SetFocus */
int ax_focused(const AxControl *c);         /* Focused */
int ax_can_focus(const AxControl *c);       /* CanFocus */
AxControl *ax_active_control(const AxControl *form);
void ax_repaint(AxControl *c);
void ax_begin_update(AxControl *c);         /* its form's painting held (counted)... */
void ax_end_update(AxControl *c);           /* ...and done once, when the last ends */

/* ---- a button -------------------------------------------------------------------------------------------- */

void ax_set_default(AxControl *c, int on);  /* Default: Return clicks it */
int ax_default(const AxControl *c);
void ax_set_cancel(AxControl *c, int on);   /* Cancel: Escape clicks it */
int ax_cancel(const AxControl *c);
void ax_set_modal_result(AxControl *c, int mr);    /* a button's and a form's ModalResult */
int ax_modal_result(const AxControl *c);
void ax_click(AxControl *c);                /* Click */

/* ---- a check box, a radio button -------------------------------------------------------------------------- */

void ax_set_checked(AxControl *c, int on);
int ax_checked(const AxControl *c);
void ax_set_state(AxControl *c, int state);         /* AX_CB*: a check box's State */
int ax_state(const AxControl *c);
void ax_set_allow_grayed(AxControl *c, int on);

/* ---- an edit field ---------------------------------------------------------------------------------------- */

void ax_set_read_only(AxControl *c, int on);
int ax_read_only(const AxControl *c);
void ax_set_max_length(AxControl *c, int n);        /* characters; 0 no limit */
int ax_max_length(const AxControl *c);
void ax_set_password_char(AxControl *c, uint32_t ch);   /* 0 none */
uint32_t ax_password_char(const AxControl *c);
void ax_set_sel_start(AxControl *c, int n);         /* characters */
int ax_sel_start(const AxControl *c);
void ax_set_sel_length(AxControl *c, int n);
int ax_sel_length(const AxControl *c);
void ax_select_all(AxControl *c);
const char *ax_sel_text(AxControl *c);              /* good until the next call */
void ax_set_sel_text(AxControl *c, const char *s);
void ax_clear(AxControl *c);
void ax_copy_to_clipboard(AxControl *c);
void ax_cut_to_clipboard(AxControl *c);
void ax_paste_from_clipboard(AxControl *c);

/* ---- a label ------------------------------------------------------------------------------------------- */

void ax_set_alignment(AxControl *c, int a);         /* AX_TA* (a panel's caption too) */
int ax_alignment(const AxControl *c);
void ax_set_auto_size(AxControl *c, int on);
int ax_auto_size(const AxControl *c);
void ax_set_focus_control(AxControl *label, AxControl *c);  /* its shortcut gives c the focus */

/* ---- a panel ------------------------------------------------------------------------------------------- */

void ax_set_bevel_outer(AxControl *c, int bevel);   /* AX_BV* */
int ax_bevel_outer(const AxControl *c);

/* ---- a form -------------------------------------------------------------------------------------------- */

void ax_set_border_style(AxControl *form, int style);  /* AX_BS* */
int ax_border_style(const AxControl *form);
void ax_set_form_position(AxControl *form, int pos);    /* Position: AX_PO*, as it is shown */
int ax_form_position(const AxControl *form);
void ax_set_key_preview(AxControl *form, int on);
int ax_show_modal(AxControl *form);         /* the ModalResult it closed with */
void ax_close(AxControl *form);
void ax_bring_to_front(AxControl *form);

/* ---- lists: a list box's, a check list box's, a combo box's Items; a memo's Lines (TStrings) ------------- */

int ax_items_count(const AxControl *c);
const char *ax_item(const AxControl *c, int i);     /* good until the list changes */
int ax_items_add(AxControl *c, const char *s);      /* its index (Sorted: where it went) */
void ax_items_insert(AxControl *c, int i, const char *s);
void ax_items_delete(AxControl *c, int i);
void ax_items_clear(AxControl *c);
void ax_set_item(AxControl *c, int i, const char *s);
int ax_items_index_of(const AxControl *c, const char *s);
void ax_set_items_text(AxControl *c, const char *lines);    /* Items.Text: one item a line */
void ax_set_item_index(AxControl *c, int i);        /* ItemIndex; -1 none */
int ax_item_index(const AxControl *c);
void ax_set_selected(AxControl *c, int i, int on);  /* Selected[i] (MultiSelect) */
int ax_selected(const AxControl *c, int i);
int ax_sel_count(const AxControl *c);
void ax_set_multi_select(AxControl *c, int on);
void ax_set_sorted(AxControl *c, int on);
void ax_set_top_index(AxControl *c, int i);
int ax_top_index(const AxControl *c);
void ax_set_item_height(AxControl *c, int h);
int ax_item_height(const AxControl *c);
void ax_set_item_checked(AxControl *c, int i, int on);    /* a check list box's Checked[i] */
int ax_item_checked(const AxControl *c, int i);
int ax_item_at_pos(const AxControl *c, int x, int y);      /* ItemAtPos: -1 none */

/* ---- a combo box -------------------------------------------------------------------------------------- */

enum { AX_CSDROPDOWN, AX_CSSIMPLE, AX_CSDROPDOWNLIST };    /* TComboBoxStyle (csSimple shows as csDropDown) */
void ax_set_style(AxControl *c, int style);
int ax_style(const AxControl *c);
void ax_set_drop_down_count(AxControl *c, int n);
void ax_set_dropped_down(AxControl *c, int on);

/* ---- a memo ------------------------------------------------------------------------------------------- */

enum { AX_SSNONE, AX_SSHORIZONTAL, AX_SSVERTICAL, AX_SSBOTH };   /* TScrollStyle */
void ax_set_scroll_bars(AxControl *c, int ss);
void ax_set_want_tabs(AxControl *c, int on);
void ax_set_want_returns(AxControl *c, int on);     /* (True by default) */
void ax_append_text(AxControl *c, const char *s);   /* at the end, the cursor after it and shown; no OnChange */

/* ---- a scroll bar ------------------------------------------------------------------------------------- */

enum { AX_SBHORIZONTAL, AX_SBVERTICAL };            /* TScrollBarKind */
void ax_set_sb_kind(AxControl *c, int kind);        /* Kind */
void ax_set_min(AxControl *c, int v);
void ax_set_max(AxControl *c, int v);
void ax_set_position(AxControl *c, int v);          /* Position */
int ax_min(const AxControl *c);
int ax_max(const AxControl *c);
int ax_position(const AxControl *c);
void ax_set_page_size(AxControl *c, int v);
void ax_set_small_change(AxControl *c, int v);
void ax_set_large_change(AxControl *c, int v);

/* (Min, Max, Position, PageSize: a scroll bar's, and a track bar's, a progress bar's, an up-down's) */

/* ---- a track bar, a progress bar, an up-down (A3b) ---------------------------------------------------- */

enum { AX_HORIZONTAL, AX_VERTICAL };                /* TTrackBarOrientation, TProgressBarOrientation, TUDOrientation */
void ax_set_orientation(AxControl *c, int o);       /* (an up-down is vertical by default) */
int ax_orientation(const AxControl *c);
void ax_set_frequency(AxControl *c, int n);         /* a track bar's ticks: one every n (0 none) */
void ax_set_line_size(AxControl *c, int n);         /* a track bar's arrow keys' step */
void ax_set_step(AxControl *c, int n);              /* a progress bar's StepIt */
void ax_step_it(AxControl *c);
void ax_step_by(AxControl *c, int n);
void ax_set_increment(AxControl *c, int n);         /* an up-down's */
void ax_set_wrap(AxControl *c, int on);
void ax_set_associate(AxControl *updown, AxControl *edit);  /* Associate: the edit field shows the position, its
                                                             * Up and Down keys move it; the up-down beside it */

/* ---- tabs: a tab control's Tabs are its items (ax_items_*); a page control's pages are its TTabSheets ------- */

void ax_set_tab_index(AxControl *c, int i);         /* a tab control's TabIndex; a page control's ActivePageIndex */
int ax_tab_index(const AxControl *c);
void ax_set_active_page(AxControl *pages, AxControl *sheet);
AxControl *ax_active_page(const AxControl *pages);
int ax_page_count(const AxControl *pages);
AxControl *ax_page(const AxControl *pages, int i);
/* Ctrl+Tab and Ctrl+Shift+Tab: the next and the previous page of the page control the focus is in */

/* ---- a status bar ------------------------------------------------------------------------------------- */

int ax_panels_add(AxControl *c, int width);         /* a TStatusPanel: its index; the last one takes what is left */
int ax_panels_count(const AxControl *c);
void ax_set_panel_text(AxControl *c, int i, const char *s);
const char *ax_panel_text(const AxControl *c, int i);
void ax_set_panel_width(AxControl *c, int i, int width);
void ax_set_simple_panel(AxControl *c, int on);     /* SimplePanel: SimpleText across the whole bar */
void ax_set_simple_text(AxControl *c, const char *s);
void ax_set_size_grip(AxControl *c, int on);

/* ---- a splitter, a bevel ------------------------------------------------------------------------------- */

void ax_set_min_size(AxControl *c, int n);          /* the splitter's neighbour is never smaller (30) */
enum { AX_SHBOX, AX_SHFRAME, AX_SHTOPLINE, AX_SHBOTTOMLINE, AX_SHLEFTLINE, AX_SHRIGHTLINE, AX_SHSPACER };   /* TBevelShape */
void ax_set_shape(AxControl *c, int shape);
void ax_set_bevel_style(AxControl *c, int style);   /* AX_BVLOWERED, AX_BVRAISED */

/* ---- a header control's Sections; a list view's Columns ------------------------------------------------ */

int ax_sections_add(AxControl *c, const char *text, int width);    /* its index */
int ax_sections_count(const AxControl *c);
const char *ax_section_text(const AxControl *c, int i);
void ax_set_section_width(AxControl *c, int i, int width);
int ax_section_width(const AxControl *c, int i);
int ax_clicked_section(const AxControl *c);         /* OnColumnClick's, OnSectionResize's: which; -1 none */

/* ---- a list view: Items are its rows (ax_items_*: their captions; ax_item_index, ax_selected, checked) ---- */

enum { AX_VSICON, AX_VSSMALLICON, AX_VSLIST, AX_VSREPORT };    /* TViewStyle (icons: as a list until A6) */
void ax_set_view_style(AxControl *c, int style);
int ax_columns_add(AxControl *c, const char *caption, int width);  /* (= ax_sections_add) */
void ax_set_sub_item(AxControl *c, int item, int sub, const char *s);   /* SubItems[sub]: column sub + 1 */
const char *ax_sub_item(const AxControl *c, int item, int sub);
void ax_set_check_boxes(AxControl *c, int on);
void ax_set_row_select(AxControl *c, int on);       /* (True: the whole row is the selection) */
void ax_set_grid_lines(AxControl *c, int on);

/* ---- a tree view: its nodes by number (TTreeNode); -1 none, or the top as a parent ------------------------- */

typedef int AxNode;
AxNode ax_node_add(AxControl *c, AxNode parent, const char *text);     /* the last child of parent */
void ax_node_delete(AxControl *c, AxNode n);        /* and its children */
void ax_nodes_clear(AxControl *c);
const char *ax_node_text(const AxControl *c, AxNode n);
void ax_node_set_text(AxControl *c, AxNode n, const char *s);
AxNode ax_node_parent(const AxControl *c, AxNode n);
int ax_node_count(const AxControl *c, AxNode n);    /* its children; -1: the top nodes */
AxNode ax_node_child(const AxControl *c, AxNode n, int i);
void ax_node_expand(AxControl *c, AxNode n, int on);
int ax_node_expanded(const AxControl *c, AxNode n);
void ax_node_select(AxControl *c, AxNode n);        /* Selected: the tree shown so it is */
AxNode ax_selected_node(const AxControl *c);
void ax_node_set_data(AxControl *c, AxNode n, intptr_t data);
intptr_t ax_node_data(const AxControl *c, AxNode n);
AxNode ax_event_node(const AxControl *c);           /* OnExpanded's, OnCollapsed's */
/* OnChange: the selection changed (the user's or the program's) */

/* ---- a string grid, a draw grid ------------------------------------------------------------------------- */

#define AX_GOFIXEDVERTLINE  0x0001  /* TGridOptions */
#define AX_GOFIXEDHORZLINE  0x0002
#define AX_GOVERTLINE       0x0004
#define AX_GOHORZLINE       0x0008
#define AX_GORANGESELECT    0x0010
#define AX_GODRAWFOCUSSELECTED 0x0020
#define AX_GOCOLSIZING      0x0080
#define AX_GOEDITING        0x0200
#define AX_GOTABS           0x0400
#define AX_GOROWSELECT      0x0800
#define AX_GOALWAYSSHOWEDITOR 0x1000
void ax_set_grid_options(AxControl *c, int options);    /* (the VCL's default: the four lines and range select) */
int ax_grid_options(const AxControl *c);
void ax_set_col_count(AxControl *c, int n);
void ax_set_row_count(AxControl *c, int n);
int ax_col_count(const AxControl *c);
int ax_row_count(const AxControl *c);
void ax_set_fixed_cols(AxControl *c, int n);
void ax_set_fixed_rows(AxControl *c, int n);
void ax_set_default_col_width(AxControl *c, int w);
void ax_set_default_row_height(AxControl *c, int h);
void ax_set_col_width(AxControl *c, int col, int w);    /* ColWidths[col] */
int ax_col_width(const AxControl *c, int col);
void ax_set_cell(AxControl *c, int col, int row, const char *s);   /* a string grid's Cells[col, row] */
const char *ax_cell(const AxControl *c, int col, int row);
void ax_set_col(AxControl *c, int col);             /* the current cell: Col, Row */
void ax_set_row(AxControl *c, int row);
int ax_col(const AxControl *c);
int ax_row(const AxControl *c);
/* OnSelectCell (ax_on_select): the current cell moved; OnSetEditText (ax_on_change): a cell's text typed in */

/* ---- dates: a month calendar, a date-time picker (A3d) ---------------------------------------------------- */

void ax_set_date(AxControl *c, int year, int month, int day);      /* Date (month 1-12) */
void ax_date(const AxControl *c, int *year, int *month, int *day);
void ax_set_time(AxControl *c, int hour, int minute, int second);  /* a picker's Time */
void ax_time(const AxControl *c, int *hour, int *minute, int *second);
enum { AX_DTKDATE, AX_DTKTIME };            /* TDateTimeKind */
void ax_set_date_kind(AxControl *c, int kind);
void ax_set_first_day_of_week(AxControl *c, int day);   /* 0 Monday ... 6 Sunday (the VCL's dowMonday...) */
/* OnChange (ax_on_change): the date or the time changed */

/* ---- a colour box ---------------------------------------------------------------------------------------- */
/* colours are 0xRRGGBB; its items are the colours' names (ax_items_*) */

void ax_set_selected_color(AxControl *c, uint32_t rgb);   /* Selected: a colour not in the list is added */
uint32_t ax_selected_color(const AxControl *c);
int ax_colors_add(AxControl *c, const char *name, uint32_t rgb);
uint32_t ax_color_at(const AxControl *c, int i);           /* Colors[i] */
void ax_set_color_style(AxControl *c, int extended);       /* Style: the standard colours, 1 the extended ones too */
int ax_color_style(const AxControl *c);

/* ---- dialogs: Execute shows one, modal; 1 the user said OK ---------------------------------------------- */

int ax_execute(AxControl *dialog);
void ax_set_file_name(AxControl *d, const char *path);    /* an open or save dialog's FileName (in and out) */
const char *ax_file_name(const AxControl *d);
void ax_set_filter(AxControl *d, const char *filter);     /* "Text files (*.txt)|*.txt|All files|*.*" */
void ax_set_filter_index(AxControl *d, int i);            /* 1 the first */
int ax_filter_index(const AxControl *d);
void ax_set_initial_dir(AxControl *d, const char *dir);
void ax_set_default_ext(AxControl *d, const char *ext);   /* "txt" */
void ax_set_title(AxControl *d, const char *title);
#define AX_OFOVERWRITEPROMPT  0x0001        /* TOpenOptions, as a set */
#define AX_OFFILEMUSTEXIST    0x0002
#define AX_OFPATHMUSTEXIST    0x0004
#define AX_OFALLOWMULTISELECT 0x0008
void ax_set_options(AxControl *d, int options);
void ax_set_color(AxControl *d, uint32_t rgb);            /* a colour dialog's Color (in and out) */
uint32_t ax_color(const AxControl *d);
void ax_set_font(AxControl *d, const char *name, int size, int style);  /* a font dialog's Font (in and out) */
#define AX_FSBOLD       1                   /* TFontStyles */
#define AX_FSITALIC     2
#define AX_FSUNDERLINE  4
#define AX_FSSTRIKEOUT  8
const char *ax_font_name(const AxControl *d);
int ax_font_size(const AxControl *d);
int ax_font_style(const AxControl *d);
/* a find or replace dialog: modeless, OnFind and OnReplace while it shows; FindText, ReplaceText, Options */
void ax_set_find_text(AxControl *d, const char *s);
const char *ax_find_text(const AxControl *d);
void ax_set_replace_text(AxControl *d, const char *s);
const char *ax_replace_text(const AxControl *d);
#define AX_FRDOWN       0x0001              /* TFindOptions, as a set */
#define AX_FRWHOLEWORD  0x0002
#define AX_FRMATCHCASE  0x0004
#define AX_FRREPLACE    0x0010              /* (OnReplace: Replace) */
#define AX_FRREPLACEALL 0x0020              /* (OnReplace: Replace All) */
void ax_set_find_options(AxControl *d, int options);
int ax_find_options(const AxControl *d);
void ax_close_dialog(AxControl *d);         /* CloseDialog */

/* messages: the system's own message box (the AES's alert where there is none) */
enum { AX_MTWARNING, AX_MTERROR, AX_MTINFORMATION, AX_MTCONFIRMATION, AX_MTCUSTOM };   /* TMsgDlgType */
#define AX_MBYES        0x0001              /* TMsgDlgButtons */
#define AX_MBNO         0x0002
#define AX_MBOK         0x0004
#define AX_MBCANCEL     0x0008
#define AX_MBABORT      0x0010
#define AX_MBRETRY      0x0020
#define AX_MBIGNORE     0x0040
void ax_show_message(const char *text);
int ax_message_dlg(const char *text, int type, int buttons);    /* the AX_MR* of the button */
int ax_input_query(const char *caption, const char *prompt, char *value, int room);   /* 1 OK; value in and out */

/* ---- an image list: pictures of one size, by index (TImageList) ------------------------------------------- */

void ax_set_image_size(AxControl *c, int width, int height);  /* Width, Height (16 by default): each added picture
                                                               * is scaled to it */
int ax_images_add_file(AxControl *c, const char *path);   /* a PNG, a BMP, a JPEG...: its index, -1 not read */
int ax_images_add_name(AxControl *c, const char *path);   /* the same, a file not read kept by its name (clear) */
int ax_images_add_rgba(AxControl *c, const uint32_t *pixels, int width, int height);  /* 0xAARRGGBB */
int ax_images_count(const AxControl *c);
void ax_images_delete(AxControl *c, int i);
void ax_images_clear(AxControl *c);
void ax_set_images(AxControl *c, AxControl *image_list);  /* a list view's, a tree view's, a menu's Images */
void ax_set_image_index(AxControl *c, int i);             /* a menu item's, an action's ImageIndex */
void ax_set_item_image(AxControl *c, int item, int image);   /* a list view row's, a tree node's ImageIndex */

/* ---- actions: TActionList's TActions; a control or menu item with an Action takes its Caption, Enabled,
 *      Checked, Visible, ShortCut and OnClick from it, and OnUpdate runs while the program is idle ---------- */

void ax_set_action(AxControl *c, AxControl *action);
AxControl *ax_action(const AxControl *c);
void ax_execute_action(AxControl *action);  /* Execute: OnExecute */
/* ---- a paint box (TPaintBox): its Canvas while OnPaint runs, in its own coordinates ------------------------ */

typedef void (*AxMouseEvent)(AxControl *sender, int button, unsigned shift, int x, int y, void *data);
enum { AX_MBLEFT, AX_MBRIGHT, AX_MBMIDDLE };                /* TMouseButton */
void ax_on_paint(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_mouse_down(AxControl *c, AxMouseEvent fn, void *data);
void ax_on_mouse_move(AxControl *c, AxMouseEvent fn, void *data);  /* with the button held */
void ax_on_mouse_up(AxControl *c, AxMouseEvent fn, void *data);
/* colours: 0xRRGGBB, or the system's (its theme's) */
#define AX_CLSYSTEM     0x80000000u
#define AX_CLWINDOW     (AX_CLSYSTEM | 0)
#define AX_CLWINDOWTEXT (AX_CLSYSTEM | 1)
#define AX_CLBTNFACE    (AX_CLSYSTEM | 2)
#define AX_CLHIGHLIGHT  (AX_CLSYSTEM | 3)
#define AX_CLHOTLIGHT   (AX_CLSYSTEM | 4)   /* the accent */
#define AX_CLBTNSHADOW  (AX_CLSYSTEM | 5)
#define AX_CLBTNHIGHLIGHT (AX_CLSYSTEM | 6)
#define AX_CLGRAYTEXT   (AX_CLSYSTEM | 7)
void ax_canvas_fill_rect(AxControl *c, int x, int y, int w, int h, uint32_t color);
void ax_canvas_frame_rect(AxControl *c, int x, int y, int w, int h, uint32_t color);
void ax_canvas_line(AxControl *c, int x0, int y0, int x1, int y1, uint32_t color);
void ax_canvas_dotted_rect(AxControl *c, int x, int y, int w, int h);      /* DrawFocusRect */
void ax_canvas_text_out(AxControl *c, int x, int y, const char *s, uint32_t color);   /* x, y: its top left */
int ax_canvas_text_width(const char *s);
int ax_canvas_text_height(void);
void ax_canvas_image(AxControl *c, int x, int y, const uint32_t *argb, int w, int h);  /* 0xAARRGGBB pixels */

/* ---- a tool bar and its tool buttons, a speed button, a bitmap button, an image (A3e) --------------------------
 * A tool bar (Align alTop) lays its children out in a row; a tool button shows its tool bar's Images[ImageIndex]
 * (and its Caption with ShowCaptions); a check-style button stays down, a Grouped one lets go of the others of its
 * group; a speed button with a GroupIndex the same.  An action gives them its caption, picture and state. */

enum { AX_TBSBUTTON, AX_TBSCHECK, AX_TBSDROPDOWN, AX_TBSSEPARATOR, AX_TBSDIVIDER };     /* TToolButtonStyle */
void ax_set_button_style(AxControl *c, int style);
void ax_set_down(AxControl *c, int on);     /* Down: a tool button's, a speed button's */
int ax_down(const AxControl *c);
void ax_set_grouped(AxControl *c, int on);  /* a check-style tool button's */
void ax_set_group_index(AxControl *c, int n);   /* a speed button's; 0 none */
void ax_set_allow_all_up(AxControl *c, int on);
void ax_set_flat(AxControl *c, int on);     /* a speed button's */
void ax_set_button_size(AxControl *toolbar, int width, int height);    /* ButtonWidth, ButtonHeight */
void ax_set_show_captions(AxControl *toolbar, int on);
int ax_set_glyph(AxControl *c, const char *path);   /* a speed or bitmap button's Glyph, from a file: 1 read */
void ax_set_glyph_rgba(AxControl *c, const uint32_t *pixels, int width, int height);  /* 0xAARRGGBB */
enum { AX_BKCUSTOM, AX_BKOK, AX_BKCANCEL, AX_BKHELP, AX_BKYES, AX_BKNO, AX_BKCLOSE, AX_BKABORT, AX_BKRETRY,
       AX_BKIGNORE, AX_BKALL };             /* TBitBtnKind: its caption and ModalResult (bkOK: Default; bkCancel:
                                             * Cancel; bkClose closes the form) */
void ax_set_bitbtn_kind(AxControl *c, int kind);
int ax_load_picture(AxControl *image, const char *path);  /* an image's Picture, from a file: 1 read */
void ax_set_picture_rgba(AxControl *image, const uint32_t *pixels, int width, int height);
void ax_set_stretch(AxControl *image, int on);
void ax_set_proportional(AxControl *image, int on);
void ax_set_center(AxControl *image, int on);
void ax_picture_size(const AxControl *image, int *width, int *height);
const uint32_t *ax_picture_pixels(const AxControl *c, int *width, int *height);  /* an image's, a button's glyph, a
                                                             * picture box's picture: 0xAARRGGBB; NULL none */
uint32_t *ax_decode_picture(const void *data, int size, int *width, int *height);   /* a picture file's bytes in
                                                             * memory as 0xAARRGGBB pixels, malloc'd (free it); NULL none */

/* ---- a timer ------------------------------------------------------------------------------------------ */

void ax_set_interval(AxControl *c, int ms);         /* 1000 by default; Enabled starts and stops it */
int ax_interval(const AxControl *c);

/* ---- menus: TMainMenu, TPopupMenu and their TMenuItems (children: ax_create(AX_MENUITEM, menu, ...)) ------ */

void ax_set_menu(AxControl *form, AxControl *main_menu);    /* a form's Menu */
void ax_set_popup_menu(AxControl *c, AxControl *popup);     /* a control's PopupMenu: the right button shows it */
void ax_set_short_cut(AxControl *item, const char *keys);   /* "Ctrl+O", "Shift+F5", "Alt+X", "Del"... */
const char *ax_short_cut(const AxControl *item);
void ax_set_radio_item(AxControl *item, int on);            /* Checked shown as a dot; one checked in its group */
void ax_popup(AxControl *popup, int x, int y);              /* Popup(X, Y): the screen's (AES) coordinates */
/* a menu item's Caption, Checked, Enabled, Visible, OnClick: the common calls (ax_set_caption...); "-" is a line */

/* ---- the AES's own model ----------------------------------------------------------------------------------
 * A program that keeps its own evnt_multi loop (as AES programs do) gives AESXCL each answer, as MagiC's window
 * dialogs take theirs (wdlg_evnt): ax_evnt takes what is AESXCL's -- its windows' messages, the menu bar's
 * items when its main menu is the bar, a click on its forms, a key when one of its forms is on top -- clears
 * those bits, runs its timers, and leaves the rest to the program.  The program asks for MU_MESAG, MU_KEYBD,
 * MU_BUTTON (0x102, 3, 3: either button), MU_M1 (ax_evnt_m1: the control under the mouse lights) and MU_TIMER
 * (ax_evnt_timeout: the next timer's tick).  Its own windows and objects stay its own: AESXCL's forms are AES
 * windows (ax_window) whose object trees (ax_tree) the program may read. */

int ax_evnt(void *evnt);                    /* an EVNT (aes.h) filled from evnt_multi: 0 the program ends */
long ax_evnt_timeout(void);                 /* the evnt_multi's milliseconds */
void ax_evnt_m1(short *x, short *y, short *w, short *h);   /* its first mouse rectangle (leave) */
void *ax_tree(const AxControl *form);       /* the form's OBJECT tree */
short ax_object(const AxControl *c);        /* the control's object in it; -1 none */
short ax_window(const AxControl *form);     /* the form's AES window; 0 not open */
AxControl *ax_control_of(const AxControl *form, short obj);
AxControl *ax_form_of_window(short handle);

/* ---- the components' descriptors (desc\ncomp.h: NappBuilder's table, the one source of truth) ------------------
 * A component made by its class name -- Delphi's ("TButton"), VB6's ("CommandButton") or the .nform word
 * ("button") -- and its members reached by name (Delphi's or VB6's), as NappPascal and NappBasic reach them.
 * Some classes are made of others: a radio group (a group box and its radios), a labelled edit (an edit and its
 * label), a value list editor (a two-column grid), the drive, folder and file lists. */

typedef struct AxValue {
    int type;                               /* AXV_* */
    long long i;
    double r;
    const char *s;                          /* (a string given back stays good until the next member call) */
} AxValue;
enum { AXV_NONE, AXV_STR, AXV_BOOL, AXV_INT, AXV_REAL };
enum { AX_MEMBER_OK = 0, AX_MEMBER_KEPT = 1, AX_MEMBER_NONE = -1, AX_MEMBER_BADVALUE = -2, AX_MEMBER_READONLY = -3,
       AX_MEMBER_BADINDEX = -4, AX_MEMBER_NOTNOW = -5 };
/* AX_MEMBER_BADINDEX: an index it has not (a cell, a node); AX_MEMBER_NOTNOW: not at this time (a draw grid's drawing
 * outside OnDrawCell) */
/* AX_MEMBER_KEPT: the value is kept and given back, but nothing shows it yet (a hint, a font, a colour: A6) */

AxControl *ax_create_component(const char *class_name, AxControl *parent, const char *name);   /* NULL: unknown */
const char *ax_class_name(const AxControl *c);      /* its VCL class ("TRadioGroup" for a radio group) */
int ax_member_get(AxControl *c, const char *name, const AxValue *args, int nargs, AxValue *out);
int ax_member_set(AxControl *c, const char *name, const AxValue *args, int nargs, const AxValue *value);
int ax_member_call(AxControl *c, const char *name, const AxValue *args, int nargs, AxValue *out);

/* ---- grid layouts (A5): TLayout, a .nform's grid of cells (NAppGUI's model) -----------------------------------
 * Columns and rows as wide or high as their largest cell (or a size of their own), a margin after each, the extra
 * space shared by expand weights (none: equally); each cell's control fills its line or sits at its natural size.
 * A cell holds a control or another layout; a layout is a panel without a frame, or a group box (group: its title).
 * It lays its cells out whenever its form does; a form sized to ax_layout_natural shows them all. */

enum { AX_LA_START, AX_LA_CENTER, AX_LA_END, AX_LA_FILL };     /* a cell's alignment: left/top, centred, right/bottom, all */
AxControl *ax_create_layout(AxControl *parent, const char *name, int ncols, int nrows, const char *group);
void ax_layout_put(AxControl *layout, AxControl *c, int col, int row);  /* c moved into the cell (made in the layout) */
AxControl *ax_layout_get(const AxControl *layout, int col, int row);
void ax_layout_cell(AxControl *layout, int col, int row, int halign, int valign, int width, int height);  /* -1: the
                                                                 * control's default alignment; 0: its natural size */
void ax_layout_col(AxControl *layout, int col, int width, int margin, double expand);   /* width 0: natural */
void ax_layout_row(AxControl *layout, int row, int height, int margin, double expand);
void ax_layout_margins(AxControl *layout, int top, int right, int bottom, int left);
void ax_layout_natural(AxControl *layout, int *width, int *height);   /* its cells' area (inside a group's frame) */

/* ---- forms in Delphi's text form format (A4): AESBuilder's .xfm, Delphi's and C++Builder's text .dfm -------------
 * Each object made by its class name, its properties set by name (the descriptors), its events ("OnClick =
 * Button1Click") given to the binder, which finds the handler of that name; a table of them for C. */

typedef void (*AxXfmBinder)(AxControl *c, const char *event, const char *handler, void *data);
typedef struct AxXfmHandler {
    const char *name;                       /* "Button1Click" */
    void (*fn)(void);                       /* the event's type (AxNotifyEvent...), cast */
    void *data;
} AxXfmHandler;                             /* a table: the last {NULL} */
AxControl *ax_form_load_xfm(AxControl *form, const char *path, AxXfmBinder bind, void *data);   /* form NULL: a new one */
AxControl *ax_form_read_xfm(AxControl *form, const char *text, AxXfmBinder bind, void *data);
AxControl *ax_form_load_xfm_table(const char *path, const AxXfmHandler *handlers);
const char *ax_xfm_error(void);             /* why a form was not read */
/* the form as .xfm text (malloc'd): its controls, places and design properties (ax_xfmw.c); class_of: a control's
 * VCL class where its own does not say it (NULL: AESXCL's); save: 1 written */
char *ax_form_write_xfm(AxControl *form, const char *(*class_of)(AxControl *c));
int ax_form_save_xfm(AxControl *form, const char *path, const char *(*class_of)(AxControl *c));
const char *ax_xfm_skipped(void);           /* what was not set ("Image1.Picture.Data; ..."), "" nothing */
int ax_on_event(AxControl *c, const char *event, void (*fn)(void), void *data);   /* by its name ("OnClick"): 1 done */
void ax_set_name(AxControl *c, const char *name);   /* Name */
void ax_set_parent(AxControl *c, AxControl *parent);
void ax_on_free(void (*fn)(AxControl *c));  /* told of each control as it is freed (the C++ layer's objects) */   /* Parent: moved, with its children, to another container or form */

/* ---- GEM resources (A3r): a .RSC made in a GEM resource editor, its dialogs as forms and its menus as main menus
 * ax_rsc_load reads the resource with the AES's rsrc_load (it is the program's, as GEM's: rsrc_gaddr reaches its
 * free strings and alerts) and the editor's names from the file beside it: .RSO (ORCS), .HRD (Interface,
 * ResourceMaster, ORCS), .DFN (RCS 1), .DEF or .RSD (RCS 2, K-Resource), else a C header (.H).  Each object is
 * a component (buttons, check boxes and radios by their flags; edit fields from editable texts, their template's
 * prompt a label; boxes panels; MagiC's frames group boxes; images and icons images), named by the editor's
 * name ("OK_BUTTON"; "Obj7" when it has none), so ax_find(form, "OK_BUTTON") and handlers by name work; by its
 * object number too (ax_rsc_control).  An EXIT button closes the form: DEFAULT mrOK, a Cancel mrCancel, any other
 * 100 + its object; ax_rsc_exit_object says which closed it. */

enum { AX_RTUNKNOWN, AX_RTFREE, AX_RTMENU, AX_RTDIALOG, AX_RTALERT, AX_RTFRSTR, AX_RTFRIMG };   /* the editors' kinds */
int ax_rsc_load(const char *path);          /* 1 read */
const char *ax_rsc_names_file(void);        /* the names file found; "" none */
int ax_rsc_tree_count(void);
const char *ax_rsc_tree_name(int tree);     /* "" none */
int ax_rsc_tree_type(int tree);             /* AX_RT*: the editor's, else a menu when it has titles, else a dialog */
int ax_rsc_tree_index(const char *name);    /* by name, or a number as text; -1 none */
const char *ax_rsc_object_name(int tree, int obj);
AxControl *ax_form_from_rsc(int tree);      /* a dialog tree as a form (not shown) */
AxControl *ax_form_load_rsc(const char *path, const char *tree);   /* ax_rsc_load, then the tree by name */
AxControl *ax_menu_from_rsc(AxControl *form, int tree);           /* a menu tree as the form's main menu */
AxControl *ax_form_from_tree(void *tree, const char *name, const char *const *names, int nnames);   /* a program's
                                                                   * own OBJECT array, names by object number */
AxControl *ax_menu_from_tree(AxControl *form, void *tree, const char *const *names, int nnames);
AxControl *ax_rsc_control(const AxControl *form, int obj);        /* the component of a dialog's object */
AxControl *ax_rsc_menu_item(const AxControl *form, int obj);      /* the menu item of a menu tree's object */
int ax_rsc_object(const AxControl *c);      /* its object; -1 none */
int ax_rsc_exit_object(const AxControl *form);

/* ---- the AI view: the application as a tree an assistant reads, and acts on by names ------------------------
 * ax_describe writes a form (NULL: every form) as JSON: each control's name, VCL class, caption or text, state
 * (enabled, visible, focused, checked...), items, bounds, its AES object (number and type), and its children; a
 * password field's text is never written (its length only).  ax_act does what a user would, through the same
 * code as the mouse and the keys, so the program's handlers run: a disabled or hidden control, or one under
 * another modal form, refuses.  Controls by name: "Form1.Button1", or "Button1" in any form.
 *   click        a button, a check box, a radio button, a menu item, a label, a panel
 *   focus        any control that takes the focus
 *   set_text     an edit field, a memo, an editable combo box (value: the text)
 *   check        a check box ("1", "0", "grayed"), a radio button, a menu item ("1", "0")
 *   select       a list's, a combo box's or a list view's item, a tab (value: its index or its text), a tree
 *                view's node (value: its path "A/B/C", or its text)
 *   expand, collapse  a tree view's node (as select)
 *   select_cell  a grid's cell (value: "col,row"); set_cell: typed into it ("col,row,text"; goEditing)
 *   check_item, uncheck_item   a check list box's item (value: its index or its text)
 *   set_position a scroll bar, a track bar, an up-down (value: the number)
 *   set_date, set_time  a month calendar, a date-time picker ("2026-12-03", "14:30:00")
 *   click        also an action: executed (OnExecute)
 *   close        a form */

enum { AX_ACT_OK = 0, AX_ACT_NOTFOUND = -1, AX_ACT_REFUSED = -2, AX_ACT_BADACTION = -3, AX_ACT_BADVALUE = -4 };

char *ax_describe(const AxControl *c);      /* JSON, malloc'd: free() it */
int ax_act(const char *control, const char *action, const char *value);    /* AX_ACT_* */
const char *ax_act_error(int result);
char *ax_act_json(const char *request);     /* {"control","action","value"} -> {"ok":...,"error":...}, malloc'd */
AxControl *ax_find_path(const char *control);

/* ---- tests: where a control is in its form's client area, and its object -------------------------------- */

void ax_client_rect(const AxControl *c, int *x, int *y, int *w, int *h);

#ifdef __cplusplus
}
#endif

#endif
