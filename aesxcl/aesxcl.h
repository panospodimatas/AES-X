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

#include <stddef.h>                         /* (NULL: musl's stdint.h does not bring it) */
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
#define AX_SSHWHEEL     0x100       /* (OnMouseWheel's: the horizontal wheel) */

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
/* (A13) OnKeyUp: GEM has no key's release, so the key's OnKeyUp follows once the key is done with (its OnKeyDown,
 * OnKeyPress, what the control did with it), the same key and shift; a form's as its OnKeyDown has them */
void ax_on_key_up(AxControl *c, AxKeyEvent fn, void *data);
void ax_on_resize(AxControl *c, AxNotifyEvent fn, void *data);          /* a form's; a panel's or another control's: once as
                                             * its form opens, then each time its width or height is another */
void ax_on_show(AxControl *c, AxNotifyEvent fn, void *data);            /* a form */
void ax_on_hide(AxControl *c, AxNotifyEvent fn, void *data);
void ax_on_activate(AxControl *c, AxNotifyEvent fn, void *data);        /* (A13) a form: its window on top, the */
void ax_on_deactivate(AxControl *c, AxNotifyEvent fn, void *data);      /* keys' (another's: deactivated) */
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
/* (A13) Application's OnIdle: once each time all that came is handled; *done (1) set 0: again at once, the program busy
 * between the events.  ax_on_round: each round of events, at least four a second, in a modal form's too */
typedef void (*AxIdleEvent)(int *done, void *data);
void ax_on_idle(AxIdleEvent fn, void *data);
void ax_on_round(void (*fn)(void *data), void *data);
int ax_process_waiting(void);               /* (A13) all that waits, without waiting for more (VB6's DoEvents) */
void ax_send_key(uint16_t key, int ks, uint32_t ch);    /* (A13) a key for the top form, as if typed there: GEM's code,
                                             * AX_SS*, its character (0: the code's); handled in the next round */
void ax_terminate(void);                    /* ax_run returns */
void ax_done(void);                         /* the forms freed, the AES left */
AxControl *ax_main_form(void);
AxControl *ax_active_form(void);            /* (A13) the form whose window is on top (Screen.ActiveForm); NULL none */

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
void ax_place(AxControl *c);                /* what is on c gets its place (Align, Anchors) now, not as it is drawn */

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
int ax_takes_focus(const AxControl *c);     /* one of a kind that does, shown or not */
AxControl *ax_active_control(const AxControl *form);
void ax_repaint(AxControl *c);
/* the mouse's form over the control (the VCL's Cursor and its numbers: AX_CR*); AX_CRDEFAULT its parent's, at last
 * the program's own.  A splitter's default is the sizing one */
void ax_set_cursor(AxControl *c, int cursor);
int ax_cursor(const AxControl *c);
void ax_set_screen_cursor(int cursor);      /* (A13) the program's everywhere (Screen.Cursor); AX_CRDEFAULT: the controls' again */
int ax_screen_cursor(void);
/* (A13) a program's own pointer: of a picture (0xAARRGGBB; its hot spot), then the form of one of the numbers for
 * ax_set_cursor and ax_set_screen_cursor (above 0; one of AX_CR*: in its place).  On Windows it is an HCURSOR, and any
 * is good; on GEM it has 16 x 16 pixels, black and white, as GEM's own: a larger picture is made smaller.  NULL: the
 * number's own again.  It is the program's to free, when no number has it */
void *ax_cursor_new(const uint32_t *argb, int width, int height, int hotx, int hoty);
void ax_cursor_free(void *shape);
void ax_set_cursor_shape(int cursor, void *shape);
void *ax_cursor_shape(int cursor);          /* what the program gave; on Windows its own of AX_CR* too; NULL none */
void ax_begin_update(AxControl *c);         /* its form's painting held (counted)... */
void ax_end_update(AxControl *c);           /* ...and done once, when the last ends */

/* ---- a button -------------------------------------------------------------------------------------------- */

void ax_set_default(AxControl *c, int on);  /* Default: Return clicks it; a menu item's: bold (Windows) */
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
int ax_allow_grayed(const AxControl *c);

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
void ax_caret_pos(AxControl *c, int *x, int *y);     /* (A13) the cursor: its character in its line, 0 the first */
void ax_set_caret_pos(AxControl *c, int x, int y);
void ax_set_sel_text(AxControl *c, const char *s);
void ax_clear(AxControl *c);
void ax_copy_to_clipboard(AxControl *c);
/* the clipboard itself (A6c: TClipboard): the system's (Windows's; on GemX the AES's scrap) -- text (UTF-8, its
 * lines' ends \n), pictures (0xAARRGGBB, their transparency kept) */
#define AX_CFTEXT       1                   /* formats (HasFormat), as a set */
#define AX_CFPICTURE    2
int ax_clipboard_has(int formats);          /* 1: it holds one of them */
char *ax_clipboard_text(void);              /* malloc'd; NULL no text */
int ax_clipboard_set_text(const char *utf8);    /* 1 done */
uint32_t *ax_clipboard_picture(int *width, int *height);   /* malloc'd; NULL no picture */
int ax_clipboard_set_picture(const uint32_t *argb, int width, int height);
void ax_clipboard_clear(void);
void ax_cut_to_clipboard(AxControl *c);
void ax_paste_from_clipboard(AxControl *c);
/* (A13) an edit's, a memo's, a combo box's Undo (Ctrl+Z is it too): the user's last change of its text, letters typed
 * one after the other as one; undone again it is back, as in Windows' own.  0: there was none */
int ax_undo(AxControl *c);
int ax_can_undo(const AxControl *c);
void ax_clear_undo(AxControl *c);

/* ---- languages (A6d) ------------------------------------------------------------------------------------ */

/* A program's words by id, as GemX's apps keep them: <dir>/strings.msg the English ("TXT_OPEN_DOTS  Open...", C
 * comments), <dir>/po/LL.po (or <dir>/LL.po) each language's, msgid the id (gettext's .po; "pt_BR", then "pt").  A
 * form's words from its .xfm are translated as it loads, their ids "Form1.Caption", "Form1.Button1.Caption"
 * (Caption, Hint, TextHint, Title, Filter, Items), in the same .po.  The language is the system's (LC_ALL,
 * LC_MESSAGES, LANG; else Windows's), or the program's; changed while it runs, every form's words are translated
 * again, then each form's OnLanguageChange (what the program made in code).  A translation whose printf
 * conversions differ from its English's is not used (ax_lang_rejected counts them), so a word may be a format.
 * AESXCL's own words (AX_OK, AX_CANCEL, AX_YES, AX_NO, AX_ABORT, AX_RETRY, AX_IGNORE, AX_CLOSE, AX_HELP: a message
 * dialog's buttons) are the system's in its language. */
int ax_lang_load(const char *dir);          /* the words read (the English's, else the language's); -1 none */
void ax_lang_add(const char *id, const char *english);     /* an English word of the program's own */
const char *ax_tr(const char *id);          /* the word in the language, else its English, else the id; stays valid */
const char *ax_language(void);              /* the language in effect: "en", "el", "pt_BR" */
const char *ax_system_language(void);
void ax_set_language(const char *lang);     /* NULL or "": the system's */
int ax_lang_rejected(void);                 /* translations not used: formats unlike their English's */
void ax_on_language_change(AxControl *form, AxNotifyEvent fn, void *data);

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
int ax_key_preview(const AxControl *form);
/* its WindowState (A13 V3); before it is shown, the one it opens with.  Minimized where the system's windows can be
 * (Windows, X11): elsewhere the form stays as it is */
enum { AX_WSNORMAL, AX_WSMINIMIZED, AX_WSMAXIMIZED };
void ax_set_window_state(AxControl *form, int state);
int ax_window_state(const AxControl *form);
int ax_show_modal(AxControl *form);         /* the ModalResult it closed with */
/* FormStyle (A13 V7): an MDI form has the children in it -- windows of its own within its client, each with a title,
 * moved, sized, minimized and maximized there.  A child's Left and Top are the client's.  Set before it is shown; a
 * child shown while the MDI form is not opens with it.  The active child's main menu is the bar's in the place of the
 * MDI form's; WindowMenu, an item of its menu, lists the children under the item's own */
enum { AX_FSNORMAL, AX_FSMDICHILD, AX_FSMDIFORM, AX_FSSTAYONTOP };
void ax_set_form_style(AxControl *form, int style);
int ax_form_style(const AxControl *form);
void ax_set_window_menu(AxControl *form, AxControl *item);
AxControl *ax_window_menu(const AxControl *form);
int ax_mdi_count(const AxControl *form);            /* the children open, in the order they were opened */
AxControl *ax_mdi_child(const AxControl *form, int i);
AxControl *ax_mdi_active(const AxControl *form);    /* NULL none */
AxControl *ax_mdi_frame(const AxControl *form);     /* an open child's MDI form */
void ax_mdi_next(AxControl *form, int back);
enum { AX_MDCASCADE, AX_MDTILEHORZ, AX_MDTILEVERT, AX_MDICONS };
void ax_mdi_arrange(AxControl *form, int how);
void ax_close(AxControl *form);
void ax_bring_to_front(AxControl *c);       /* a form: its window; a control: over the others of its parent (one with an
                                             * Align keeps its turn: its place hangs on it) */
void ax_send_to_back(AxControl *c);         /* a control: under them (a form: nothing) */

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
void ax_set_item_state(AxControl *c, int i, int state);     /* (A13) a check list's: AX_CB*; one not enabled, a header (no box) */
int ax_item_state(const AxControl *c, int i);
void ax_set_item_enabled(AxControl *c, int i, int on);
int ax_item_enabled(const AxControl *c, int i);
void ax_set_item_header(AxControl *c, int i, int on);
int ax_item_header(const AxControl *c, int i);
void ax_set_item_checked(AxControl *c, int i, int on);    /* a check list box's Checked[i] */
/* a list box's, a check list box's, a list view's row i in its own colour (0xRRGGBB; AX_CLNONE the theme's ink)
 * while it is not selected; up to 63 colours in one list */
void ax_set_item_color(AxControl *c, int i, uint32_t color);
int ax_item_checked(const AxControl *c, int i);
int ax_item_at_pos(const AxControl *c, int x, int y);      /* ItemAtPos: -1 none */
/* (A13 V3) a list box's, a combo box's, a list view's: a number of the program's own with each item (0 at first), which
 * goes with it as the list is changed or sorted; the rows in another order (row k: the one that was order[k]); an
 * item scrolled into sight; the properties as they are */
void ax_set_item_data(AxControl *c, int i, intptr_t data);
intptr_t ax_item_data(const AxControl *c, int i);
void ax_items_order(AxControl *c, const int *order);
void ax_show_item(AxControl *c, int i);
int ax_multi_select(const AxControl *c);
int ax_sorted(const AxControl *c);
uint32_t ax_item_color(const AxControl *c, int i);          /* AX_CLNONE: the theme's ink */

/* ---- a combo box -------------------------------------------------------------------------------------- */

enum { AX_CSDROPDOWN, AX_CSSIMPLE, AX_CSDROPDOWNLIST, AX_CSOWNERDRAWFIXED, AX_CSOWNERDRAWVARIABLE };    /* TComboBoxStyle (csSimple shows as csDropDown) */
void ax_set_style(AxControl *c, int style);
void ax_set_items_own(AxControl *c, int on);   /* a combo box of any Style: its list (and field, if not typed in) by OnDrawItem */
int ax_style(const AxControl *c);
void ax_set_drop_down_count(AxControl *c, int n);
void ax_set_dropped_down(AxControl *c, int on);

/* ---- a memo ------------------------------------------------------------------------------------------- */

enum { AX_SSNONE, AX_SSHORIZONTAL, AX_SSVERTICAL, AX_SSBOTH };   /* TScrollStyle */
int ax_scroll_bars(const AxControl *c);
void ax_set_scroll_bars(AxControl *c, int ss);
int ax_want_tabs(const AxControl *c);
void ax_set_want_tabs(AxControl *c, int on);
int ax_want_returns(const AxControl *c);
void ax_set_want_returns(AxControl *c, int on);     /* (True by default) */
void ax_append_text(AxControl *c, const char *s);   /* at the end, the cursor after it and shown; no OnChange */
int ax_memo_add(AxControl *c, const char *s);       /* Lines.Add: a line at the end, shown; OnChange; its number */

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
int ax_small_change(const AxControl *c);
int ax_large_change(const AxControl *c);
/* VB6's scroll bar: OnScroll alone while the thumb is dragged and OnChange once it is let go (an arrow, the track, a
 * key: OnChange alone), Min above Max turning it round, the thumb as long as LargeChange is to the range */
void ax_set_sb_vb(AxControl *c, int on);
/* a form's window's own slider (AX_SBVERTICAL, AX_SBHORIZONTAL), as TForm.VertScrollBar and HorzScrollBar: a
 * TScrollBar never shown in the form, whose numbers are the window's slider's; the window's arrows, track and slider
 * move it (OnScroll, OnChange).  Asked for before the form is shown (its window has the slider from then on), the
 * form's client size kept.  NULL: not a form, or an AES whose windows have no sliders (X11's, the web's: the
 * program's own TScrollBars there) */
AxControl *ax_form_scrollbar(AxControl *form, int kind);

/* ---- a scroll box, and a form with AutoScroll ------------------------------------------------------------- *
 * TScrollBox (ax_create_component): its children scroll within it, its bars come as they are needed; their Left and Top
 * are where they are now.  A form scrolls once its AutoScroll is set (or a Range), with its window's sliders, which it has
 * from its opening on if it needs them then (none where the AES's windows have none: ax_form_scrollbar).  vert:
 * AX_HORIZONTAL, AX_VERTICAL */
void ax_set_auto_scroll(AxControl *c, int on);      /* 1: as far as its children go; 0: as Range says */
int ax_auto_scroll(const AxControl *c);
void ax_set_scroll_range(AxControl *c, int vert, int range);
int ax_scroll_range(const AxControl *c, int vert);
void ax_set_scroll_pos(AxControl *c, int vert, int pos);
int ax_scroll_pos(const AxControl *c, int vert);
void ax_set_scroll_visible(AxControl *c, int vert, int on);     /* 0: never a bar there */
int ax_scroll_visible(const AxControl *c, int vert);
int ax_scroll_shown(const AxControl *c, int vert);              /* its bar is there now */
void ax_set_scroll_increment(AxControl *c, int vert, int n);
int ax_scroll_increment(const AxControl *c, int vert);
void ax_scroll_in_view(AxControl *c);               /* c's scroll boxes scrolled so that it is seen (the focus does it) */

/* (Min, Max, Position, PageSize: a scroll bar's, and a track bar's, a progress bar's, an up-down's) */

/* ---- a track bar, a progress bar, an up-down (A3b) ---------------------------------------------------- */

enum { AX_HORIZONTAL, AX_VERTICAL };                /* TTrackBarOrientation, TProgressBarOrientation, TUDOrientation */
void ax_set_orientation(AxControl *c, int o);       /* (an up-down is vertical by default) */
int ax_orientation(const AxControl *c);
int ax_frequency(const AxControl *c);
int ax_line_size(const AxControl *c);
int ax_step(const AxControl *c);
int ax_increment(const AxControl *c);
int ax_wrap(const AxControl *c);
int ax_track_page(const AxControl *c);              /* a track bar's PageSize */
void ax_set_tick(AxControl *c, int v);              /* a track bar's tick at v (its TickStyle "manual") */
void ax_set_frequency(AxControl *c, int n);         /* a track bar's ticks: one every n (0 none) */
void ax_set_line_size(AxControl *c, int n);         /* a track bar's arrow keys' step */
void ax_set_step(AxControl *c, int n);              /* a progress bar's StepIt */
void ax_step_it(AxControl *c);
void ax_step_by(AxControl *c, int n);
void ax_set_increment(AxControl *c, int n);         /* an up-down's */
void ax_set_wrap(AxControl *c, int on);
/* (A13) an edit field's buttons, at its left and right within its bounds: Delphi's TButtonedEdit, TSearchBox, TSpinEdit */
enum { AX_EBLEFT, AX_EBRIGHT };
enum { AX_EBNONE, AX_EBSEARCH, AX_EBCLEAR, AX_EBDOTS, AX_EBIMAGE, AX_EBSPIN };
typedef void (*AxEditButtonEvent)(AxControl *edit, int side, void *data);
void ax_set_edit_button(AxControl *edit, int side, int glyph);          /* AX_EBNONE: no button there */
int ax_edit_button(const AxControl *edit, int side);
void ax_set_edit_button_image(AxControl *edit, int side, AxControl *images, int index);     /* AX_EBIMAGE's */
void ax_set_edit_button_enabled(AxControl *edit, int side, int on);
void ax_on_edit_button(AxControl *edit, AxEditButtonEvent fn, void *data);      /* clicked */
/* a whole number with two arrows at its right: they, and the keys Up and Down, change it by increment, from min to max
 * (the same: no limits); what is not a number, or outside them, is put right as the focus goes */
void ax_set_spin(AxControl *edit, int min, int max, int increment);
int ax_spin_value(const AxControl *edit);
void ax_set_spin_value(AxControl *edit, int value);
void ax_set_spin_typing(AxControl *edit, int on);                       /* 0: the arrows alone change it */
/* a panel made a text with links in it, its Caption: "Read <a href=\"notes.html\">the notes</a> first." (or id="...") */
typedef void (*AxLinkEvent)(AxControl *label, const char *ref, int is_id, void *data);
void ax_link_label(AxControl *panel);
void ax_link_fit(AxControl *label, int on);                             /* it takes its text's size, now and as its font changes */
int ax_link_height(AxControl *label, int width);                        /* its text's, its lines broken at that width */
void ax_on_link(AxControl *label, AxLinkEvent fn, void *data);
/* an icon in the system's notification area (Windows; elsewhere there is none: ax_tray_show 0) */
typedef struct AxTray AxTray;
enum { AX_TRCLICK, AX_TRDBLCLICK, AX_TRDOWN, AX_TRUP, AX_TRMOVE, AX_TRBALLOON };
typedef void (*AxTrayEvent)(AxTray *tray, int what, int button, int x, int y, void *data);  /* x, y: the screen's */
AxTray *ax_tray_new(AxTrayEvent fn, void *data);
void ax_tray_free(AxTray *tray);
int ax_tray_show(AxTray *tray, int on);
void ax_tray_set_hint(AxTray *tray, const char *s);
void ax_tray_set_picture(AxTray *tray, const uint32_t *argb, int width, int height);    /* NULL: the program's icon */
int ax_tray_balloon(AxTray *tray, const char *title, const char *text, int icon, int ms);   /* icon: 1 information, 2 warning, 3 error */
void ax_set_associate(AxControl *updown, AxControl *edit);  /* Associate: the edit field shows the position, its
                                                             * Up and Down keys move it; the up-down beside it */

AxControl *ax_associate(const AxControl *updown);
int ax_updown_dir(const AxControl *updown);         /* its last step: 1 up, -1 down */
void ax_set_thousands_separator(char c);            /* in the edits of up-downs with Thousands: "," if not said; 0: none */

/* ---- tabs: a tab control's Tabs are its items (ax_items_*); a page control's pages are its TTabSheets ------- */

void ax_set_tab_index(AxControl *c, int i);         /* a tab control's TabIndex; a page control's ActivePageIndex */
int ax_tab_index(const AxControl *c);
void ax_set_active_page(AxControl *pages, AxControl *sheet);
AxControl *ax_active_page(const AxControl *pages);
int ax_page_count(const AxControl *pages);
AxControl *ax_page(const AxControl *pages, int i);
void ax_set_page_index(AxControl *sheet, int i);     /* its PageIndex: moved among its page control's */
/* a page control's, a tab control's OnChanging: the user chose another; 0: not.  A page's OnShow and OnHide: ax_on_show,
 * ax_on_hide of its TTabSheet */
typedef int (*AxChangingEvent)(AxControl *c, void *data);
void ax_on_changing(AxControl *c, AxChangingEvent fn, void *data);
/* Ctrl+Tab and Ctrl+Shift+Tab: the next and the previous page of the page control the focus is in */

/* ---- a status bar ------------------------------------------------------------------------------------- */

int ax_panels_add(AxControl *c, int width);         /* a TStatusPanel: its index; the last one takes what is left */
int ax_panels_insert(AxControl *c, int i, int width);       /* before panel i */
void ax_panels_delete(AxControl *c, int i);
void ax_panels_clear(AxControl *c);
int ax_panels_count(const AxControl *c);
void ax_set_panel_text(AxControl *c, int i, const char *s);
const char *ax_panel_text(const AxControl *c, int i);
void ax_set_panel_width(AxControl *c, int i, int width);
int ax_panel_width(const AxControl *c, int i);
void ax_set_panel_alignment(AxControl *c, int i, int align);        /* AX_TA* */
int ax_panel_alignment(const AxControl *c, int i);
void ax_set_panel_bevel(AxControl *c, int i, int on);               /* its frame (pbNone: 0) */
int ax_panel_bevel(const AxControl *c, int i);
/* (A13) Style psOwnerDraw: OnDrawPanel draws it on the bar's Canvas (ax_canvas), within its rectangle in the bar */
void ax_set_panel_owner_draw(AxControl *c, int i, int on);
int ax_panel_owner_draw(const AxControl *c, int i);
typedef void (*AxDrawPanelEvent)(AxControl *sender, int panel, int x1, int y1, int x2, int y2, void *data);
void ax_on_draw_panel(AxControl *c, AxDrawPanelEvent fn, void *data);
int ax_drawing_panel(const AxControl *c, int *panel, int *x1, int *y1, int *x2, int *y2);   /* 1 while one is */
int ax_simple_panel(const AxControl *c);
int ax_size_grip(const AxControl *c);               /* SizeGrip: drawn where the window is sized by it (doc/sdk.md) */
void ax_set_simple_panel(AxControl *c, int on);     /* SimplePanel: SimpleText across the whole bar */
void ax_set_simple_text(AxControl *c, const char *s);
void ax_set_size_grip(AxControl *c, int on);

/* ---- a splitter, a bevel ------------------------------------------------------------------------------- */

int ax_min_size(const AxControl *c);
/* a splitter's OnCanResize: *size what it will make its neighbour, changed at will; 0: not */
typedef int (*AxCanResizeEvent)(AxControl *splitter, int *size, void *data);
void ax_on_can_resize(AxControl *c, AxCanResizeEvent fn, void *data);
/* a control's or a form's new size, before it has it (its Constraints: the members Constraints.MinWidth ...): w and h
 * and the limits (the least width, the least height, the greatest ones; 0 none) changed at will; 0: not resized */
typedef int (*AxConstrainEvent)(AxControl *c, int *w, int *h, int limits[4], void *data);
void ax_on_constrain(AxControl *c, AxConstrainEvent fn, void *data);
/* OnContextPopup: the right button on it, or on one of its controls with no menu; 1: done, no PopupMenu */
typedef int (*AxContextEvent)(AxControl *c, int x, int y, void *data);
void ax_on_context_popup(AxControl *c, AxContextEvent fn, void *data);
/* a form's OnShortCut: every key before its controls and menus have it; 1: taken */
typedef int (*AxShortCutEvent)(AxControl *form, uint16_t key, unsigned ks, void *data);
void ax_on_short_cut(AxControl *form, AxShortCutEvent fn, void *data);
/* drag and drop: the VCL's.  A control whose member DragMode is "automatic" is dragged by a press that moves; else its
 * OnMouseDown or OnMouseMove calls ax_begin_drag (after so many pixels; 0 at once).  The source's OnDrag is told all of
 * it: AX_DRAGSTART (no target); ENTER, MOVE: 1 the target would take it (the pointer shows it: DragCursor); LEAVE, also
 * before a drop: 1 it may be dropped; DROP;
 * END, target NULL: dropped nowhere (Escape too).  x, y: the target's coordinates */
enum { AX_DRAGSTART, AX_DRAGENTER, AX_DRAGLEAVE, AX_DRAGMOVE, AX_DRAGDROP, AX_DRAGEND };
typedef int (*AxDragEvent)(AxControl *source, int what, AxControl *target, int x, int y, void *data);
void ax_on_drag(AxControl *source, AxDragEvent fn, void *data);
void ax_begin_drag(AxControl *source, int threshold);
void ax_end_drag(int drop);
int ax_dragging(const AxControl *c);
/* tool tips: all of the program's (a control's: its member ShowHint); how long the mouse rests, how long one is shown */
void ax_set_hints(int on);
int ax_hints(void);
void ax_set_hint_times(int pause_ms, int hide_ms);  /* -1: as it is */
int ax_hint_pause(void);
int ax_hint_hide_pause(void);
void ax_set_min_size(AxControl *c, int n);          /* the splitter's neighbour is never smaller (30) */
enum { AX_SHBOX, AX_SHFRAME, AX_SHTOPLINE, AX_SHBOTTOMLINE, AX_SHLEFTLINE, AX_SHRIGHTLINE, AX_SHSPACER };   /* TBevelShape */
void ax_set_shape(AxControl *c, int shape);
void ax_set_bevel_style(AxControl *c, int style);   /* AX_BVLOWERED, AX_BVRAISED */

/* ---- a header control's Sections; a list view's Columns ------------------------------------------------ */

int ax_sections_add(AxControl *c, const char *text, int width);    /* its index */
int ax_sections_insert(AxControl *c, int i, const char *text, int width);  /* before section i */
void ax_sections_delete(AxControl *c, int i);
void ax_sections_clear(AxControl *c);
int ax_sections_count(const AxControl *c);
const char *ax_section_text(const AxControl *c, int i);
void ax_set_section_width(AxControl *c, int i, int width);
void ax_set_section_text(AxControl *c, int i, const char *text);  /* a section's, a column's Caption */
void ax_set_section_alignment(AxControl *c, int i, int align);    /* a column's Alignment (AX_TA*): its cells too */
void ax_set_section_sort(AxControl *c, int i, int dir);   /* its header's arrow: 1 up (ascending), -1 down, 0 none */
void ax_set_section_limits(AxControl *c, int i, int min, int max);        /* (A13) as narrow, as wide as it may be; max 0: any */
void ax_set_section_click(AxControl *c, int i, int on);   /* 0: a click of it is none */
void ax_set_section_image(AxControl *c, int i, int image);     /* a header's: a picture of its Images; -1 none */
enum { AX_SHMIN, AX_SHMAX, AX_SHIMAGE, AX_SHCLICK };
int ax_section_has(const AxControl *c, int i, int what);  /* those three's: AX_SH* */
int ax_section_width(const AxControl *c, int i);
int ax_section_alignment(const AxControl *c, int i);
/* a data bar (TDataControl, VB6's Data; ax_create_component makes it): the button its OnClick is for, 0 none */
#define AX_DBFIRST  1
#define AX_DBPRIOR  2
#define AX_DBNEXT   3
#define AX_DBLAST   4
#define AX_DBINSERT 5                       /* (A13) and a TDBNavigator's others */
#define AX_DBDELETE 6
#define AX_DBEDIT   7
#define AX_DBPOST   8
#define AX_DBCANCEL 9
#define AX_DBREFRESH 10
/* a bar of buttons alone, no caption: those shown, those that can be clicked (1 << AX_DB...); shown 0: VB6's again */
void ax_set_data_buttons(AxControl *c, int shown, int enabled);
int ax_data_button(const AxControl *c);
void ax_data_click(AxControl *c, int button);      /* as the user's click of it */
int ax_clicked_section(const AxControl *c);         /* OnColumnClick's, OnSectionResize's: which; -1 none */

/* ---- a list view: Items are its rows (ax_items_*: their captions; ax_item_index, ax_selected, checked) ---- */

enum { AX_VSICON, AX_VSSMALLICON, AX_VSLIST, AX_VSREPORT };    /* TViewStyle (icons: as a list; Windows's own shows them) */
void ax_set_view_style(AxControl *c, int style);
int ax_columns_add(AxControl *c, const char *caption, int width);  /* (= ax_sections_add) */
void ax_set_sub_item(AxControl *c, int item, int sub, const char *s);   /* SubItems[sub]: column sub + 1 */
const char *ax_sub_item(const AxControl *c, int item, int sub);
int ax_sub_items_count(const AxControl *c, int item);
void ax_set_check_boxes(AxControl *c, int on);
void ax_set_row_select(AxControl *c, int on);       /* (True: the whole row is the selection) */
void ax_set_grid_lines(AxControl *c, int on);
/* (A13) OwnerData: a list view that has none of its rows' texts, for very many of them.  ax_set_items_count says how
 * many; the query asks for row `first` as it is drawn or read (AX_IQDATA: the handler tells it with ax_set_item,
 * ax_set_sub_item, ax_set_item_image ...), says which rows are about to be asked for (AX_IQHINT: first..last), and
 * has the program find the next row whose text starts with `text` from `first` on (AX_IQFIND: its number, -1 none).
 * The rows chosen and their check boxes the list keeps itself */
enum { AX_IQDATA, AX_IQHINT, AX_IQFIND };
typedef int (*AxItemsQueryEvent)(AxControl *sender, int what, int first, int last, const char *text, void *data);
void ax_set_owner_data(AxControl *c, int on);       /* its rows go, either way */
int ax_owner_data(const AxControl *c);
void ax_set_items_count(AxControl *c, int n);
void ax_on_items_query(AxControl *c, AxItemsQueryEvent fn, void *data);
int ax_view_style(const AxControl *c);
int ax_check_boxes(const AxControl *c);
int ax_row_select(const AxControl *c);
int ax_grid_lines(const AxControl *c);
int ax_ticked_item(const AxControl *c);     /* OnClickCheck's: the row whose check box it was */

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
/* (A13) a node in front of another child of parent (-1: the last); moved with its children: 0 it cannot be (into itself) */
AxNode ax_node_insert(AxControl *c, AxNode parent, AxNode before, const char *text);
int ax_node_move(AxControl *c, AxNode n, AxNode parent, AxNode before);
/* its first, last child (-1: the top's), its next, previous sibling, the one after, before it as they are listed */
enum { AX_NNFIRST, AX_NNLAST, AX_NNNEXT, AX_NNPREV, AX_NNAFTER, AX_NNBEFORE };
AxNode ax_node_near(const AxControl *c, AxNode n, int which);
int ax_nodes_count(const AxControl *c);             /* all of them */
AxNode ax_node_at(const AxControl *c, int at);      /* by its place in the list of them all, as they are listed */
int ax_node_place(const AxControl *c, AxNode n);
void ax_node_set_has_children(AxControl *c, AxNode n, int on);  /* HasChildren: to open, though it has none yet */
int ax_node_has_children(const AxControl *c, AxNode n);
void ax_node_set_selected_image(AxControl *c, AxNode n, int image); /* SelectedIndex; -1 its ImageIndex */
void ax_node_show(AxControl *c, AxNode n);          /* MakeVisible: its parents opened, scrolled into sight */
AxNode ax_node_at_pos(AxControl *c, int x, int y);  /* GetNodeAt */
AxNode ax_top_node(AxControl *c);                   /* TopItem: the first row shown */
void ax_set_top_node(AxControl *c, AxNode n);
/* (A13) a list view's row (its first column's text), a tree view's node edited in its place.  By the user when
 * ax_set_items_editable says so: a click on the one already selected; Return, or the focus gone, keeps it, Escape does not.
 * The program is asked before (AX_IEBEGIN; text as it is; 0: it may not) and told after (AX_IEEND: text as typed, 0: not
 * put there, the program did or does not want it; AX_IECANCEL) */
enum { AX_IEBEGIN, AX_IEEND, AX_IECANCEL };
typedef int (*AxItemEditEvent)(AxControl *sender, int item, int what, const char *text, void *data);
void ax_on_item_edit(AxControl *c, AxItemEditEvent fn, void *data);
void ax_set_items_editable(AxControl *c, int on);   /* 0 as it is made */
int ax_items_editable(const AxControl *c);
int ax_item_edit(AxControl *c, int item);           /* begun now: 1 it is */
void ax_item_edit_end(AxControl *c, int keep);
int ax_item_editing(const AxControl *c);            /* -1 none */
/* where it is in the control: all of it, its picture, its text, both; sub: a list view's column (0 the first).  1 it shows */
enum { AX_IPBOUNDS, AX_IPICON, AX_IPLABEL, AX_IPSELECT };
int ax_item_place(AxControl *c, int item, int sub, int part, int *x1, int *y1, int *x2, int *y2);
/* drawn by the program (OnCustomDrawItem), on the control's Canvas (ax_canvas), in its coordinates, before the control does:
 * 1 the control draws it too, over that and as LOOK says; 0 it is drawn.  WHAT it is asked about: the control before its
 * items (item -1), each item (sub 0), each cell after a row's first (sub 1 on), each item once more when it is drawn
 * (the control too: state has AX_ODAFTER).  state: AX_OD* */
enum { AX_IDVIEW = 1, AX_IDITEMS = 2, AX_IDCELLS = 4, AX_IDAFTER = 8 };
#define AX_ODAFTER      0x10000
typedef struct {
    uint32_t ink, ground;                   /* AX_CLNONE: as they are */
    int style;                              /* AX_FS* of its words; -1 as it is */
} AxItemLook;
typedef int (*AxItemDrawEvent)(AxControl *sender, int item, int sub, int x1, int y1, int x2, int y2, int state, AxItemLook *look,
                               void *data);
void ax_on_item_draw(AxControl *c, int what, AxItemDrawEvent fn, void *data);
int ax_drawing_view_item(const AxControl *c, int *item, int *sub, int *x1, int *y1, int *x2, int *y2, int *state);
/* OnChanging, OnExpanding, OnCollapsing: 0 it may not (AX_NQCHANGE: n is to be the one selected, -1 none) */
enum { AX_NQCHANGE, AX_NQEXPAND, AX_NQCOLLAPSE };
typedef int (*AxNodeQueryEvent)(AxControl *sender, AxNode n, int what, void *data);
void ax_on_node_query(AxControl *c, AxNodeQueryEvent fn, void *data);
int ax_item_image(const AxControl *c, int item);    /* ax_set_item_image's: a row's, a node's; -1 none */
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
#define AX_GOCOLMOVING      0x4000  /* (A13) columns dragged by their fixed cells */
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
/* OnDrawCell (A6a): each cell that shows, after the grid has drawn it (DefaultDrawing; a draw grid's cells blank),
 * on the grid's Canvas (ax_canvas), in the grid's coordinates, within the cell */
#define AX_GDSELECTED   1                   /* TGridDrawState */
#define AX_GDFOCUSED    2
#define AX_GDFIXED      4
typedef void (*AxDrawCellEvent)(AxControl *sender, int col, int row, int x1, int y1, int x2, int y2, int state,
                                void *data);
void ax_on_draw_cell(AxControl *c, AxDrawCellEvent fn, void *data);
/* OnDrawItem (A13): a list box's, a combo box's rows drawn by the program on its Canvas (ax_canvas), in its coordinates:
 * "Style" OwnerDrawFixed, or OwnerDrawVariable, whose rows are all as high as the highest OnMeasureItem gives */
#define AX_ODSELECTED   1                   /* TOwnerDrawState, a bit each */
#define AX_ODDISABLED   4
#define AX_ODCHECKED    8
#define AX_ODFOCUSED    16
#define AX_ODCOMBOEDIT  4096                /* a combo box's own row, not its list's */
typedef void (*AxDrawItemEvent)(AxControl *sender, int index, int x1, int y1, int x2, int y2, int state, void *data);
void ax_on_draw_item(AxControl *c, AxDrawItemEvent fn, void *data);
typedef int (*AxMeasureItemEvent)(AxControl *sender, int index, int height, void *data);    /* its height */
void ax_on_measure_item(AxControl *c, AxMeasureItemEvent fn, void *data);
int ax_drawing_item(const AxControl *c, int *index, int *x1, int *y1, int *x2, int *y2, int *state);    /* 1: one is drawn now */
void ax_item_rect(const AxControl *c, int index, int *x1, int *y1, int *x2, int *y2);
int ax_dropped_down(const AxControl *c);    /* a combo box's list is shown */
int ax_drop_down_count(const AxControl *c);
int ax_drawing_cell(const AxControl *c, int *col, int *row, int *x1, int *y1, int *x2, int *y2);  /* 1 while one draws */

/* (A13) what the grid asks: 0 it may not.  The cell to be the current one (OnSelectCell); the current one's editor to
 * open; a fixed cell was clicked; the bar of ax_set_grid_scroll was moved: row is where to (the last two only tell).
 * A cell was pressed with the mouse: 0 that is all; column col was dragged to where row is: 0 the grid leaves it to the
 * program; it is there now; what the cell's editor has at its right (AX_GB...); its list is to drop down (the program
 * gives it with ax_set_grid_pick); row col of the list was chosen: 0 its text goes in the editor, 1 the program has
 * put it in the cell; the editor's "..." was clicked */
enum { AX_GQSELECT, AX_GQEDIT, AX_GQTITLE, AX_GQSCROLL, AX_GQPRESS, AX_GQMOVE, AX_GQMOVED, AX_GQBUTTON, AX_GQDROP,
       AX_GQPICKED, AX_GQELLIPSIS };
enum { AX_GBNONE, AX_GBLIST, AX_GBELLIPSIS, AX_GBLISTONLY };    /* LISTONLY: nothing is typed, the list only */
void ax_set_grid_pick(AxControl *c, const char *lines, int index, int rows);    /* the one chosen; rows shown at once */
void ax_grid_move_col(AxControl *c, int from, int to);      /* with its width, look and cells; the current cell too */
void ax_set_grid_row_selected(AxControl *c, int row, int on);   /* drawn as chosen, besides the current one */
int ax_grid_row_selected(const AxControl *c, int row);
int ax_grid_keys(const AxControl *c);       /* Shift, Ctrl, Alt (AX_SS...) of the user's key or press now asked about; -1 none */
typedef int (*AxGridQueryEvent)(AxControl *sender, int what, int col, int row, void *data);
void ax_on_grid_query(AxControl *c, AxGridQueryEvent fn, void *data);
/* a data grid's: its rows are some of many, its bar at pos of 0..max (-1: its own rows'), and AX_GQSELECT has rows
 * outside it too (above the first, below the last): the program brings them, and answers 0 */
void ax_set_grid_scroll(AxControl *c, int pos, int max);
void ax_set_grid_current(AxControl *c, int col, int row);   /* the current cell, nobody asked or told */
enum { AX_GMNONE, AX_GMARROW, AX_GMEDIT, AX_GMINSERT };
void ax_set_grid_mark(AxControl *c, int row, int mark);     /* a sign in the first fixed column */
/* a column's texts, its fixed cells' (AX_TA...), its ground and ink (0xRRGGBB; AX_CLNONE the theme's) */
void ax_set_col_look(AxControl *c, int col, int align, int title_align, uint32_t back, uint32_t ink);
enum { AX_GEOPEN, AX_GEKEEP, AX_GEDROP };
void ax_grid_edit(AxControl *c, int how);           /* EditorMode: opened; closed, what was typed kept or not */
int ax_grid_editing(const AxControl *c);
int ax_grid_left(const AxControl *c);               /* LeftCol, TopRow: the first that scroll */
int ax_grid_top(const AxControl *c);
void ax_set_grid_corner(AxControl *c, int left, int top);
void ax_grid_visible(AxControl *c, int *cols, int *rows);   /* how many of those show whole */
int ax_grid_cell_rect(const AxControl *c, int col, int row, int *x, int *y, int *w, int *h);    /* 0: not in sight */
int ax_grid_cell_at(const AxControl *c, int x, int y, int *col, int *row);  /* MouseToCell: -1 none */

/* ---- dates: a month calendar, a date-time picker (A3d) ---------------------------------------------------- */

void ax_set_date(AxControl *c, int year, int month, int day);      /* Date (month 1-12) */
void ax_date(const AxControl *c, int *year, int *month, int *day);
void ax_set_time(AxControl *c, int hour, int minute, int second);  /* a picker's Time */
void ax_time(const AxControl *c, int *hour, int *minute, int *second);
enum { AX_DTKDATE, AX_DTKTIME };            /* TDateTimeKind */
void ax_set_date_kind(AxControl *c, int kind);
/* a picker's Format, its parts in Windows's words ("dd/MM/yyyy", "HH:mm", "d MMMM yyyy", 'text' as it is); "" its kind's
 * own (2026-12-03, 14:05:09) */
void ax_set_date_format(AxControl *c, const char *format);
const char *ax_date_format(const AxControl *c);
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
#define AX_OFPREVIEW          0x0100        /* (A13) the file chosen shown, a picture (Windows; the others' as they are) */
#define AX_OFASK              0x0200        /* AESXCL asks what the system's dialog does not (the AES's selector): the file
                                             * is there, over it?; it is not there */
void ax_set_options(AxControl *d, int options);
int ax_options(const AxControl *d);
int ax_file_count(const AxControl *d);      /* the files chosen (AX_OFALLOWMULTISELECT, on Windows; elsewhere one) */
const char *ax_file_at(const AxControl *d, int i);
/* a colour dialog's 16 own colours (0xRRGGBB; AX_CLNONE none), opened out or not (AX_CD*); a font dialog's least and
 * greatest size (0: any) and whether it offers effects -- Windows' dialogs' */
#define AX_CDFULLOPEN         0x0001
#define AX_CDPREVENTFULLOPEN  0x0002
void ax_set_custom_color(AxControl *d, int i, uint32_t rgb);
uint32_t ax_custom_color(const AxControl *d, int i);
void ax_set_font_limits(AxControl *d, int least, int greatest, int effects);
void ax_set_color(AxControl *d, uint32_t rgb);            /* a colour dialog's Color (in and out); another
                                                           * control's Color (A6b: its ground; AX_CLNONE the theme's) */
uint32_t ax_color(const AxControl *d);
void ax_set_font(AxControl *d, const char *name, int size, int style);  /* a font dialog's Font (in and out); another
    * control's Font (A6b): name NULL, size 0 or style -1 keep what it has; its children take it (ParentFont) */
#define AX_FSBOLD       1                   /* TFontStyles */
#define AX_FSITALIC     2
#define AX_FSUNDERLINE  4
#define AX_FSSTRIKEOUT  8
const char *ax_font_name(const AxControl *d);
int ax_font_size(const AxControl *d);
int ax_font_style(const AxControl *d);
int ax_font_count(void);                    /* (A13) the screen's fonts (Screen.Fonts), by name */
const char *ax_font_family(int i);          /* 0 to ax_font_count() - 1; NULL none */
void ax_set_font_color(AxControl *c, uint32_t color);     /* Font.Color (A6b); AX_CLNONE the theme's */
uint32_t ax_font_color(const AxControl *c);
void ax_set_parent_font(AxControl *c, int on);            /* ParentFont: its parent's font (on), or its own */
int ax_parent_font(const AxControl *c);
#define AX_FONT_MONO 1
#define AX_FDFIXEDPITCHONLY 0x0100          /* a font dialog's Options (TFontDialogOptions): fixed-pitch fonts only */
void ax_set_font_mono(AxControl *fontdialog, int on);     /* the same, by itself (B14a) */
int ax_font_mono(const AxControl *fontdialog);
/* colour schemes (B14a): NAME.colors, `key = value` with #rrggbb colours -- editor.ground, .ink, .caret, .caretline,
 * .selection, .margin, .margin-ink; syntax.comment, .keyword, .type, .string, .number, .preprocessor, .operator,
 * .error; term.ground, .ink, .cursor, .selection, term.color0 .. term.color15 -- and `label`, `dark = yes|no`; a key
 * left out follows the theme.  Built in: theme, paper, night, atari, phosphor, amber, high-contrast; files in the
 * folders added, ~/.config/gemx/colors, /System/GEM/share/colors and the SDK's share/colors override them.  A scheme
 * is a name ("night") or a .colors file's path. */
#define AX_COLORS 1
const char *const *ax_colors_list(void);   /* the names, NULL-terminated: the built-in ones first, "theme" not */
const char *ax_colors_label(const char *scheme);           /* "High contrast"; the name if it has none */
int ax_colors_dark(const char *scheme);                    /* 1: dark = yes */
int ax_colors_exists(const char *scheme);                  /* 1: built in or found */
int ax_colors_get(const char *scheme, const char *key, uint32_t *rgb);   /* 1 and *rgb (0xRRGGBB) if it sets key */
void ax_colors_add_dir(const char *dir);                   /* a folder of the program's, searched first */
void ax_colors_reload(void);                               /* files read again (the schemes are kept once read) */
const char *ax_colors_theme(void);                         /* the theme's choice (GemX THEME.INF colors=), NULL none */
void ax_set_hint(AxControl *c, const char *s);            /* Hint (A6b): shown as a tool tip, the mouse resting on it */
const char *ax_hint(const AxControl *c);
const char *ax_hint_here(void);                           /* (A13) the one where the mouse is (Application.Hint) */
AxControl *ax_hint_shown(void);                           /* the control whose tool tip shows; NULL none */
void ax_set_text_hint(AxControl *c, const char *s);       /* an edit's, a memo's TextHint: grey while it is empty */
void ax_set_word_wrap(AxControl *c, int on);              /* a label's WordWrap: its lines at its width (AutoSize: its
                                                           * height grows, its width stays) */
int ax_word_wrap(const AxControl *c);
const char *ax_text_hint(const AxControl *c);             /* (an edit's Alignment: ax_set_alignment) */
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
#define AX_NOPOS (-32768)
int ax_input_query_at(const char *caption, const char *prompt, char *value, int room, int x, int y);    /* (A13) its
                                             * window's corner on the screen; AX_NOPOS: in the middle */

/* ---- (A13) a media player's device (TMediaPlayer) ----------------------------------------------------------------
 * Windows: its MCI, sound and video.  A web page: the browser's player.  Linux, GemX, the BSDs: WAV files.  Atari: none.
 * TYPE: an MCI device's name ("waveaudio", "mpegvideo", "cdaudio"...), "" by the file.  A command is MCI's, without the
 * device's name ("play from 0 to 2000", "pause", "resume", "stop", "seek to 500", "status position", "status length",
 * "status mode", "capability can play"); times in milliseconds; ANSWER gets what it says, in English words. */
typedef struct AxMedia AxMedia;
AxMedia *ax_media_open(const char *file, const char *type, int shared, char *error, int size);  /* NULL: ERROR says why */
void ax_media_close(AxMedia *m);
int ax_media_command(AxMedia *m, const char *command, char *answer, int size);  /* 0: ax_media_error says why */
const char *ax_media_error(const AxMedia *m);
int ax_media_display(AxMedia *m, AxControl *c);     /* its picture there (again after C moved); NULL: its own window */

/* ---- a task dialog (TTaskDialog): Windows' own; on the other systems a form of AESXCL's ------------------------ *
 * The program fills in the structure, all 0 but what it wants, and keeps it and its texts while the dialog shows.
 * Its buttons are the common ones (AX_TC*) and its own; each has a number that is not 0, the common ones AX_MR* */
enum { AX_TDNONE, AX_TDWARNING, AX_TDERROR, AX_TDINFORMATION, AX_TDSHIELD };     /* TTaskDialogIcon */
#define AX_TCOK         0x01                /* TTaskDialogCommonButtons */
#define AX_TCYES        0x02
#define AX_TCNO         0x04
#define AX_TCCANCEL     0x08
#define AX_TCRETRY      0x10
#define AX_TCCLOSE      0x20
#define AX_TFLINKS      0x0001              /* TTaskDialogFlags: <a href="...">...</a> in its texts */
#define AX_TFCANCEL     0x0008              /* Esc and its window's closer, with no Cancel button too */
#define AX_TFCOMMANDS   0x0010              /* its own buttons as command links */
#define AX_TFCOMMANDS0  0x0020              /* the same without their arrows */
#define AX_TFFOOTER     0x0040              /* the expanded text at its foot */
#define AX_TFEXPANDED   0x0080              /* shown from the start */
#define AX_TFVERIFIED   0x0100              /* the verification checked from the start */
#define AX_TFPROGRESS   0x0200              /* a progress bar */
#define AX_TFMARQUEE    0x0400              /* one that only shows that something goes on */
#define AX_TFTIMER      0x0800              /* AX_TETIMER about five times a second */
#define AX_TFINWINDOW   0x1000              /* in the middle of the program's window, not of the screen */
#define AX_TFRTL        0x2000              /* (Windows') */
#define AX_TFNORADIO    0x4000              /* no radio button chosen from the start */
#define AX_TFMINIMIZE   0x8000              /* (Windows') */
enum { AX_TECREATED, AX_TENAVIGATED, AX_TEBUTTON, AX_TELINK, AX_TETIMER, AX_TEDESTROYED, AX_TERADIO,
       AX_TECONSTRUCTED, AX_TEVERIFICATION, AX_TEEXPANDED = 10 };               /* what its event tells */
enum { AX_TXTEXT, AX_TXEXPANDED, AX_TXFOOTER, AX_TXTITLE, AX_TXCAPTION };       /* its texts, for ax_task_set_text */

typedef struct AxTaskButton {
    const char *caption, *hint;             /* hint: a command link's second line */
    int number, enabled, is_default, shield;
} AxTaskButton;

typedef struct AxTaskDialog AxTaskDialog;
struct AxTaskDialog {
    const char *caption, *title, *text, *footer, *expanded, *expand, *verification;      /* expand: its expand button's */
    int flags, icon, footer_icon, common, chosen;      /* chosen: the number of the button that Enter presses */
    const AxTaskButton *buttons, *radios;
    int nbuttons, nradios;
    int least, greatest, position, state, marquee;     /* the bar's; state 0 normal, 1 error, 2 paused; marquee: ms */
    const uint32_t *picture, *footer_picture;          /* in place of the icons: 0xAARRGGBB, picture_w x picture_h ... */
    int picture_w, picture_h, footer_w, footer_h;
    /* n: the button's or the radio button's number, 1 for checked or expanded, the timer's milliseconds.  It answers
     * 1 to keep the dialog (AX_TEBUTTON), to start the timer's count again (AX_TETIMER); else 0 */
    int (*event)(AxTaskDialog *d, int what, intptr_t n, const char *link);
    void *data;
    int number, radio, verified;            /* the answer */
    void *handle, *own;                     /* while it shows: Windows' window; AESXCL's own things */
};
int ax_task_dialog(AxTaskDialog *d);        /* 1 shown and answered, 0 not (no memory) */
/* while it shows: */
void ax_task_set_text(AxTaskDialog *d, int which, const char *s);
void ax_task_set_icons(AxTaskDialog *d);               /* icon and footer_icon as they are now */
void ax_task_set_progress(AxTaskDialog *d);            /* least, greatest, position, state, marquee as they are now */
void ax_task_enable(AxTaskDialog *d, int number, int on);      /* a button */
void ax_task_enable_radio(AxTaskDialog *d, int number, int on);
void ax_task_press(AxTaskDialog *d, int number);       /* as if it were clicked */
void ax_task_navigate(AxTaskDialog *d);                /* made anew from the structure: another page */

/* ---- an image list: pictures of one size, by index (TImageList) ------------------------------------------- */

void ax_set_image_size(AxControl *c, int width, int height);  /* Width, Height (16 by default): each added picture
                                                               * is scaled to it */
int ax_images_add_file(AxControl *c, const char *path);   /* a PNG, a BMP, a JPEG...: its index, -1 not read */
int ax_images_add_name(AxControl *c, const char *path);   /* the same, a file not read kept by its name (clear) */
int ax_images_add_rgba(AxControl *c, const uint32_t *pixels, int width, int height);  /* 0xAARRGGBB */
int ax_images_count(const AxControl *c);
const uint32_t *ax_images_pixels(const AxControl *c, int i, int *width, int *height);  /* a picture of it; NULL none */
void ax_images_delete(AxControl *c, int i);
void ax_images_move(AxControl *c, int from, int to);    /* a picture to another place among them */
void ax_images_clear(AxControl *c);
void ax_set_images(AxControl *c, AxControl *image_list);  /* a list view's, a tree view's, a menu's Images (drawn in Windows's menus) */
int ax_image_index(const AxControl *c);
void ax_set_image_index(AxControl *c, int i);             /* a menu item's, an action's ImageIndex */
void ax_set_item_image(AxControl *c, int item, int image);   /* a list view row's, a tree node's ImageIndex */

/* ---- actions: TActionList's TActions; a control or menu item with an Action takes its Caption, Enabled,
 *      Checked, Visible, ShortCut and OnClick from it, and OnUpdate runs while the program is idle ---------- */

void ax_set_action(AxControl *c, AxControl *action);
/* (A13) the same, but what of it is its own, not the action's: AXO_*.  What the program sets of a linked control
 * afterwards (its Caption, its Enabled ...) is its own too, as in the VCL */
void ax_link_action(AxControl *c, AxControl *action, int own);
enum { AXO_CAPTION = 1, AXO_ENABLED = 2, AXO_VISIBLE = 4, AXO_SHORTCUT = 16, AXO_HINT = 32, AXO_IMAGE = 64 };
AxControl *ax_action(const AxControl *c);
void ax_execute_action(AxControl *action);  /* Execute: OnExecute */
/* (A13) a component moved: an action to another list, a menu item to another menu or item, a menu or a list to another
 * form; index: its place there, -1 the last.  0: it cannot be there */
int ax_move_component(AxControl *c, AxControl *parent, int index);
/* ---- a paint box (TPaintBox): its Canvas while OnPaint runs, in its own coordinates ------------------------ */

typedef void (*AxMouseEvent)(AxControl *sender, int button, unsigned shift, int x, int y, void *data);
enum { AX_MBLEFT, AX_MBRIGHT, AX_MBMIDDLE };                /* TMouseButton */
void ax_on_paint(AxControl *c, AxNotifyEvent fn, void *data);
/* a paint box's; (A13) any other control's and a form's too: pressed on it (the form: where it has no control),
 * then OnMouseMove as it moves with the button held, OnMouseUp as it is let go -- after the control has done what a
 * press does (a button's click: OnClick before OnMouseUp) */
void ax_on_mouse_down(AxControl *c, AxMouseEvent fn, void *data);
int ax_mouse_clicks(void);         /* in OnMouseDown: 1, 2 the second press of a double click (the AES's count) */
void ax_on_mouse_move(AxControl *c, AxMouseEvent fn, void *data);  /* with the button held */
void ax_on_mouse_up(AxControl *c, AxMouseEvent fn, void *data);
/* the mouse over it with no button held (the VCL's OnMouseMove without one): button AX_MBNONE, in its
 * coordinates, once each time the mouse moves there; once more with x = y = -1 as the mouse leaves it (to another
 * control, another window, or as a button is pressed) -- the VCL's OnMouseLeave */
#define AX_MBNONE (-1)
void ax_on_mouse_over(AxControl *c, AxMouseEvent fn, void *data);
/* OnMouseWheel: any control, or the nearest of its parents with one, before the control's own scrolling;
 * lines: the wheel's notches (as the AES counts them: one each), > 0 down (towards the user), < 0 up; shift has
 * AX_SSHWHEEL for the horizontal wheel (> 0 right); x, y the mouse in its coordinates; *handled 1 (as it comes):
 * the control's own scrolling not done, 0 let it scroll too */
typedef void (*AxMouseWheelEvent)(AxControl *sender, unsigned shift, int lines, int x, int y, int *handled,
                                  void *data);
void ax_on_mouse_wheel(AxControl *c, AxMouseWheelEvent fn, void *data);
/* colours: 0xRRGGBB, or the system's (its theme's) */
/* Cursor */
#define AX_CRDEFAULT    0
#define AX_CRARROW      (-2)
#define AX_CRCROSS      (-3)
#define AX_CRIBEAM      (-4)
#define AX_CRSIZENESW   (-6)
#define AX_CRSIZENS     (-7)
#define AX_CRSIZENWSE   (-8)
#define AX_CRSIZEWE     (-9)
#define AX_CRUPARROW    (-10)
#define AX_CRHOURGLASS  (-11)
#define AX_CRDRAG       (-12)
#define AX_CRNODROP     (-13)
#define AX_CRHSPLIT     (-14)
#define AX_CRVSPLIT     (-15)
#define AX_CRNO         (-18)
#define AX_CRAPPSTART   (-19)
#define AX_CRHELP       (-20)
#define AX_CRHANDPOINT  (-21)
#define AX_CRSIZEALL    (-22)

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

/* ---- canvases (A6a): pictures of 0xAARRGGBB pixels drawn by the VCL's TCanvas rules (GDI's) ----------------
 * Coordinates are whole pixels, no smoothing; a rectangle's right and bottom are outside it; a line leaves its last
 * pixel out.  The Pen draws lines and outlines (AX_PSCLEAR none), the Brush fills (AX_BSCLEAR none) and is the
 * text's background; the Font draws text (smoothed).  Pen modes (GDI's binary raster operations) act on lines and
 * shapes, copy modes (the ternary ones) on pictures drawn.  A bitmap's canvas keeps its picture; a control's
 * (ax_canvas: a paint box's, an image's, a draw grid's cell's) draws while the control paints (OnPaint,
 * OnDrawCell), in the control's coordinates -- an image's keeps its picture. */
typedef struct AxCanvas AxCanvas;
AxCanvas *ax_cv_new(int width, int height);         /* a bitmap's: white */
void ax_cv_free(AxCanvas *cv);
AxCanvas *ax_canvas(AxControl *c);                  /* a control's Canvas (the control frees it); NULL: none */
int ax_cv_width(const AxCanvas *cv);
int ax_cv_height(const AxCanvas *cv);
void ax_cv_set_size(AxCanvas *cv, int width, int height);  /* what it has stays at the top left, the rest white */
enum { AX_PSSOLID, AX_PSDASH, AX_PSDOT, AX_PSDASHDOT, AX_PSDASHDOTDOT, AX_PSCLEAR };   /* TPenStyle */
enum { AX_PMBLACK, AX_PMWHITE, AX_PMNOP, AX_PMNOT, AX_PMCOPY, AX_PMNOTCOPY, AX_PMMERGEPENNOT, AX_PMMASKPENNOT,
       AX_PMMERGENOTPEN, AX_PMMASKNOTPEN, AX_PMMERGE, AX_PMNOTMERGE, AX_PMMASK, AX_PMNOTMASK, AX_PMXOR,
       AX_PMNOTXOR };                                                                     /* TPenMode */
enum { AX_BSSOLID, AX_BSCLEAR };                                                          /* TBrushStyle */
#define AX_CMSRCCOPY    0x00CC0020u         /* TCopyMode: GDI's ROP3 codes */
#define AX_CMSRCPAINT   0x00EE0086u
#define AX_CMSRCAND     0x008800C6u
#define AX_CMSRCINVERT  0x00660046u
#define AX_CMDSTINVERT  0x00550009u
#define AX_CMBLACKNESS  0x00000042u
#define AX_CMWHITENESS  0x00FF0062u
void ax_cv_pen(AxCanvas *cv, uint32_t color, int width, int style);
void ax_cv_pen_mode(AxCanvas *cv, int mode);
void ax_cv_brush(AxCanvas *cv, uint32_t color, int style);
void ax_cv_font(AxCanvas *cv, const char *name, double points, int style, uint32_t color);  /* name "": the system's */
void ax_cv_copy_mode(AxCanvas *cv, uint32_t rop3);
void ax_cv_clip(AxCanvas *cv, int x1, int y1, int x2, int y2);     /* only there from now on (ClipRect) */
void ax_cv_unclip(AxCanvas *cv);
void ax_cv_move_to(AxCanvas *cv, int x, int y);
void ax_cv_line_to(AxCanvas *cv, int x, int y);
void ax_cv_line(AxCanvas *cv, int x1, int y1, int x2, int y2);
void ax_cv_rectangle(AxCanvas *cv, int x1, int y1, int x2, int y2);    /* Brush inside, Pen around */
void ax_cv_ellipse(AxCanvas *cv, int x1, int y1, int x2, int y2);
void ax_cv_round_rect(AxCanvas *cv, int x1, int y1, int x2, int y2, int rx, int ry);
void ax_cv_fill_rect(AxCanvas *cv, int x1, int y1, int x2, int y2);    /* Brush only */
void ax_cv_frame_rect(AxCanvas *cv, int x1, int y1, int x2, int y2);   /* a pixel's frame in Brush's colour */
void ax_cv_focus_rect(AxCanvas *cv, int x1, int y1, int x2, int y2);   /* DrawFocusRect: dotted, inverting */
void ax_cv_polygon(AxCanvas *cv, const int *xy, int n);                /* x, y, x, y ...: Brush inside, Pen around */
void ax_cv_polyline(AxCanvas *cv, const int *xy, int n);
void ax_cv_arc(AxCanvas *cv, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4);  /* counterclockwise */
void ax_cv_pie(AxCanvas *cv, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4);
void ax_cv_chord(AxCanvas *cv, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4);
void ax_cv_text_out(AxCanvas *cv, int x, int y, const char *s);         /* x, y: its top left */
void ax_cv_text_size(AxCanvas *cv, const char *s, int *width, int *height);
int ax_cv_text_width(AxCanvas *cv, const char *s);
int ax_cv_text_height(AxCanvas *cv, const char *s);
#define AX_TFLEFT       0x00                /* TTextFormat (TextRect) */
#define AX_TFCENTER     0x01
#define AX_TFRIGHT      0x02
#define AX_TFVCENTER    0x04
#define AX_TFBOTTOM     0x08
#define AX_TFWORDBREAK  0x10                /* lines wrapped at the rectangle's width */
#define AX_TFENDELLIPSIS 0x20               /* a line too long ends with "..." */
#define AX_TFSINGLELINE 0x40                /* line ends are not new lines */
#define AX_TFNOCLIP     0x80
void ax_cv_text_rect(AxCanvas *cv, int x1, int y1, int x2, int y2, const char *s, int format);
void ax_cv_draw(AxCanvas *cv, int x, int y, const AxCanvas *src);       /* by CopyMode */
void ax_cv_stretch_draw(AxCanvas *cv, int x1, int y1, int x2, int y2, const AxCanvas *src);
void ax_cv_copy_rect(AxCanvas *cv, int dx1, int dy1, int dx2, int dy2, const AxCanvas *src, int sx1, int sy1, int sx2, int sy2);
void ax_cv_image(AxCanvas *cv, int x1, int y1, int x2, int y2, const uint32_t *argb, int w, int h);  /* blended, scaled */
void ax_cv_fill_alpha(AxCanvas *cv, int x1, int y1, int x2, int y2, uint32_t argb);   /* 0xAARRGGBB over it */
void ax_cv_gradient(AxCanvas *cv, int x1, int y1, int x2, int y2, uint32_t from, uint32_t to, int vertical);
uint32_t ax_cv_pixel(const AxCanvas *cv, int x, int y);   /* 0xRRGGBB; AX_CLNONE outside or while a control paints */
void ax_cv_set_pixel(AxCanvas *cv, int x, int y, uint32_t color);
#define AX_CLNONE       0xFFFFFFFFu
int ax_cv_load(AxCanvas *cv, const char *path);     /* PNG, JPEG, GIF, BMP: the picture, its size; 0 not read */
int ax_cv_load_memory(AxCanvas *cv, const void *data, int size);    /* (A13) the same from a file's bytes */
int ax_cv_save(const AxCanvas *cv, const char *path);   /* PNG, or BMP by the name's extension; 0 not written */
void ax_cv_assign(AxCanvas *cv, const AxCanvas *src);   /* the same picture */
uint32_t *ax_cv_pixels(AxCanvas *cv, int *w, int *h);    /* the picture itself (an engine that draws its own) */
void ax_cv_changed(AxCanvas *cv);                   /* after the pixels were written: the control shows them */
/* for the languages' run times: a canvas of their own lent to a control's paint, and its picture after it */
void ax_cv_on_change(AxCanvas *cv, void (*fn)(void *data), void *data);
void ax_cv_paint_begin(AxCanvas *cv, int w, int h, uint32_t back);  /* the paint's picture: back, its picture over */
uint32_t *ax_cv_paint_end(AxCanvas *cv, int *w, int *h);            /* the paint's picture (malloc'd) */
void ax_cv_control(AxCanvas *cv, uint32_t back);    /* a control's picture: clear where nothing is drawn, back under */
/* a shape (0 rectangle, 1 ellipse, 2 rounded rectangle), its inside by the Brush (fill), its outline by the Pen (frame) */
void ax_cv_shape(AxCanvas *cv, int kind, int x1, int y1, int x2, int y2, int rx, int ry, int fill, int frame);

/* a picture box's and a form's drawing, VB6's way (ax_member_call: PSet, Line, Circle, Print, Cls, TextWidth ...): kept
 * and drawn again with the control, a form's under its controls (A13 V3).  A picture painted on it (its pixels
 * copied) into a rectangle, by a copy mode; a pixel's colour, 0xRRGGBB (AX_CLNONE outside); all of it, 0xAARRGGBB,
 * good until it is drawn on again */
void ax_surface_paint(AxControl *c, const uint32_t *argb, int w, int h, int x, int y, int width, int height, uint32_t rop3);
uint32_t ax_surface_point(AxControl *c, int x, int y);
const uint32_t *ax_surface_image(AxControl *c, int *width, int *height);

/* ---- printing (A13 V6) -----------------------------------------------------------------------------------------
 * A page is drawn on as a form is (ax_member_call: Print, Line, Circle, PSet; ax_surface_paint), in the printer's
 * pixels, its text by the page's FontName, FontSize ...; a job takes the pages one after the other.  The printers are
 * the system's (Windows's; CUPS's on Linux and the BSDs; GemX's; a web page's is the browser's print) and, the last,
 * AX_PDF_PRINTER: each page in a PDF file.  A job with a file is that PDF, whatever its printer. */
#define AX_PDF_PRINTER "PDF file"

typedef struct AxPrinterInfo {
    char name[256], driver[128], port[256];
    int is_default;
} AxPrinterInfo;

typedef struct AxPrintSetup {
    int paper;                  /* Windows's DMPAPER_ number: 1 Letter, 5 Legal, 8 A3, 9 A4, 11 A5 ... 256 width x height */
    int orientation;            /* 1 upright, 2 across */
    int copies, color;          /* color: 1 none, 2 colour */
    int duplex, bin, quality;   /* duplex: 1 one side, 2 both, turned at the long edge, 3 at the short one */
    int width, height;          /* the paper as it lies, tenths of a millimetre */
    int dpi;                    /* pixels an inch, across and down */
    int page_w, page_h;         /* what can be printed on, in pixels */
    int off_x, off_y;           /* where it begins on the paper, in pixels */
} AxPrintSetup;

int ax_printers(AxPrinterInfo *out, int room);              /* how many there are, AX_PDF_PRINTER the last */
/* what is 0 in s set to the printer's own, then the rest filled in; name NULL or "": the default printer; 0 none so named */
int ax_printer_setup(const char *name, AxPrintSetup *s);

AxControl *ax_page_new(void);                               /* a page to draw on: no window, no form of the program's */
void ax_page_size(AxControl *page, int w, int h, int dpi);
void ax_page_free(AxControl *page);
/* the same page by a canvas's calls (ax_cv_*, the page's: it frees it), as Delphi's Printer.Canvas: a font's points are
 * the paper's, sizes the printer's pixels; what it draws is kept as steps, so no pixel can be read */
AxCanvas *ax_page_canvas(AxControl *page);

typedef struct AxPrintJob AxPrintJob;
AxPrintJob *ax_print_begin(const char *name, const char *file, const char *title, const AxPrintSetup *s);   /* NULL: not printed */
int ax_print_page(AxPrintJob *job, AxControl *page, const AxPrintSetup *s); /* the page as it is, then empty; 0 failed */
int ax_print_end(AxPrintJob *job, int keep);                /* keep 0: the job is thrown away; 1 done, 0 failed */

/* the print dialog: the system's (Windows's), else AESXCL's own */
typedef struct AxPrintDialog {
    char name[256];             /* in: the printer it opens with ("" the default); out: the chosen one */
    AxPrintSetup setup;         /* in and out */
    int min_page, max_page;     /* 0, 0: no pages to choose */
    int from_page, to_page;
    int range;                  /* 0 all, 1 the selection, 2 from_page to to_page */
    int selection;              /* there is one: it may be chosen */
    int collate, to_file;
    int only_setup;             /* the printer's setup alone */
} AxPrintDialog;

int ax_print_dialog(AxPrintDialog *d);                      /* 1 chosen, 0 cancelled, -1 it could not open */

/* a form's inside as it is on the screen, its controls too: 0xAARRGGBB, malloc'd; NULL: it is not shown */
uint32_t *ax_form_image(AxControl *form, int *width, int *height);

/* ---- a tool bar and its tool buttons, a speed button, a bitmap button, an image (A3e) --------------------------
 * A tool bar (Align alTop) lays its children out in a row; a tool button shows its tool bar's Images[ImageIndex]
 * (and its Caption with ShowCaptions); a check-style button stays down, a Grouped one lets go of the others of its
 * group; a speed button with a GroupIndex the same.  An action gives them its caption, picture and state. */

enum { AX_TBSBUTTON, AX_TBSCHECK, AX_TBSDROPDOWN, AX_TBSSEPARATOR, AX_TBSDIVIDER };     /* TToolButtonStyle */
void ax_set_button_style(AxControl *c, int style);
/* a tool button's menu: shown under it as it is pressed (AX_TBSDROPDOWN: on its arrow; else it is not clicked) */
void ax_set_drop_down_menu(AxControl *c, AxControl *popup);
AxControl *ax_drop_down_menu(const AxControl *c);
void ax_set_down(AxControl *c, int on);     /* Down: a tool button's, a speed button's */
int ax_down(const AxControl *c);
void ax_set_grouped(AxControl *c, int on);  /* a check-style tool button's */
void ax_set_group_index(AxControl *c, int n);   /* a speed button's; 0 none */
void ax_set_allow_all_up(AxControl *c, int on);
void ax_set_flat(AxControl *c, int on);     /* a speed button's */
void ax_set_button_size(AxControl *toolbar, int width, int height);    /* ButtonWidth, ButtonHeight */
void ax_set_show_captions(AxControl *toolbar, int on);
int ax_button_width(const AxControl *toolbar);
int ax_button_height(const AxControl *toolbar);
int ax_show_captions(const AxControl *toolbar);
int ax_button_style(const AxControl *toolbutton);
int ax_grouped(const AxControl *toolbutton);
int ax_allow_all_up(const AxControl *button);
int ax_set_glyph(AxControl *c, const char *path);   /* a speed or bitmap button's Glyph, from a file: 1 read */
/* (A13) a picture with no transparency of its own: seen through where it has its bottom left corner's colour, as
 * Delphi's glyphs */
void ax_glyph_key(uint32_t *px, int w, int h);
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
int ax_decode_hot_spot(const void *data, int size, int *hotx, int *hoty);      /* a .cur's: ax_images.c */
uint32_t *ax_decode_picture(const void *data, int size, int *width, int *height);   /* a picture file's bytes in
                                                             * memory as 0xAARRGGBB pixels, malloc'd (free it); NULL none */

/* ---- a timer ------------------------------------------------------------------------------------------ */

void ax_set_interval(AxControl *c, int ms);         /* 1000 by default; Enabled starts and stops it */
int ax_interval(const AxControl *c);

/* Windows's own controls (its edit field, ...) for the components that have one there, as each shows: 0 AESXCL's
 * drawing instead, 1 those, -1 as it is; it answers what it was.  Before the forms show.  (The environment's
 * AESXCL_DRAWN=1: 0.)  Elsewhere always 0. */
int ax_native_controls(int on);

/* ---- menus: TMainMenu, TPopupMenu and their TMenuItems (children: ax_create(AX_MENUITEM, menu, ...)) ------ */

void ax_set_menu(AxControl *form, AxControl *main_menu);    /* a form's Menu */
AxControl *ax_menu(const AxControl *form);
void ax_set_popup_menu(AxControl *c, AxControl *popup);     /* a control's PopupMenu: the right button shows it */
AxControl *ax_popup_menu(const AxControl *c);
void ax_set_short_cut(AxControl *item, const char *keys);   /* "Ctrl+O", "Shift+F5", "Alt+X", "Del"... */
const char *ax_short_cut(const AxControl *item);
int ax_radio_item(const AxControl *item);
AxControl *ax_popup_control(const AxControl *popup_menu);   /* (A13) in its OnPopup: the control under the mouse whose
                                                             * PopupMenu it is, or one it is on; NULL none */
void ax_set_radio_item(AxControl *item, int on);            /* Checked shown as a dot; one checked in its group */
void ax_popup(AxControl *popup, int x, int y);              /* Popup(X, Y): the screen's (AES) coordinates */
void ax_popup_form(AxControl *popup, AxControl *form, const int *x, const int *y);  /* in an open form's client area; NULL: the pointer's */
/* (A13 V4) MenuIndex: an item's place among its menu's items, from 0 (-1: not an item) */
int ax_menu_index(const AxControl *item);
void ax_set_menu_index(AxControl *item, int index);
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

/* A hot key field (A13; THotKey): an edit field that keeps the keys pressed in it as a shortcut: a virtual key and AX_SC*,
 * 0 none (Backspace, Delete, Space alone); OnChange as the user changes it.  BAD: with which shifts alone a key is none
 * (1 << 0 none of them, 1 << 1 Shift, 1 << 2 Ctrl, 1 << 3 Shift and Ctrl, 1 << 4 Alt ...), INSTEAD: what it gets then
 * (AX_SC*; as it is made: a key alone or with Shift gets Alt). */
#define AX_SCSHIFT  0x2000
#define AX_SCCTRL   0x4000
#define AX_SCALT    0x8000
enum { AX_HKNONE = 1, AX_HKSHIFT = 2, AX_HKCTRL = 4, AX_HKSHIFTCTRL = 8, AX_HKALT = 16, AX_HKSHIFTALT = 32, AX_HKCTRLALT = 64,
       AX_HKSHIFTCTRLALT = 128 };
void ax_hot_key_field(AxControl *edit);
int ax_is_hot_key_field(const AxControl *c);
int ax_hot_key(const AxControl *c);
void ax_set_hot_key(AxControl *c, int key);
void ax_set_hot_key_rules(AxControl *c, int bad, int instead);
int ax_key_vk(uint16_t key);                /* a key as OnKeyDown has it (GEM's) as a virtual key (VK_*); 0 none */

/* A panel that places what is in it (A13), as the VCL's.  A flow panel (TFlowPanel): its controls one after the other, in
 * their order (ax_set_child_index), a new line where there is no room (wrap); style: AX_FS*, < 0 a plain panel again.  A
 * grid panel (TGridPanel): columns and rows of a fixed size (AX_GSABSOLUTE), of a part of what the others leave
 * (AX_GSPERCENT: each its value of their values' sum) or as large as the largest in them (AX_GSAUTO).  A control that comes
 * to it gets the next free cell (none: a row more, or a column, or it stays where it was: AX_EM*); in its cell it is as
 * its Align (client: all of it) or its Anchors say (left and right: as wide; none: centred).  Their margins count
 * (AlignWithMargins). */
enum { AX_FSLEFTRIGHTTOPBOTTOM, AX_FSRIGHTLEFTTOPBOTTOM, AX_FSLEFTRIGHTBOTTOMTOP, AX_FSRIGHTLEFTBOTTOMTOP,
       AX_FSTOPBOTTOMLEFTRIGHT, AX_FSBOTTOMTOPLEFTRIGHT, AX_FSTOPBOTTOMRIGHTLEFT, AX_FSBOTTOMTOPRIGHTLEFT };
enum { AX_GSABSOLUTE, AX_GSPERCENT, AX_GSAUTO };
enum { AX_EMADDROWS, AX_EMADDCOLUMNS, AX_EMFIXEDSIZE };
void ax_set_flow(AxControl *panel, int style, int wrap);
void ax_set_grid_panel(AxControl *panel, int cols, int rows);
void ax_set_grid_panel_expand(AxControl *panel, int style);
int ax_grid_panel_count(const AxControl *panel, int row);                       /* its columns (row 0), its rows (1) */
void ax_grid_panel_line(AxControl *panel, int row, int i, int style, double value);     /* column i (row 0), row i (1) */
void ax_grid_panel_put(AxControl *panel, AxControl *c, int col, int row, int colspan, int rowspan);     /* col < 0: in none */
int ax_grid_panel_where(const AxControl *panel, const AxControl *c, int *col, int *row, int *colspan, int *rowspan);
AxControl *ax_grid_panel_at(const AxControl *panel, int col, int row);
int ax_grid_panel_cell(AxControl *panel, int col, int row, int *x1, int *y1, int *x2, int *y2);        /* where it is */
int ax_child_index(const AxControl *c);     /* a control's place among its parent's controls */
void ax_set_child_index(AxControl *c, int index);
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
/* (A13 V4) another control like c, in the same container, called name: its class, place, size and properties as they
 * are now, but not a list's or a table's rows, a radio button's Checked or its children; it is not Visible.  NULL: a
 * form, no room */
AxControl *ax_copy_component(AxControl *c, const char *name);
/* the lines of a list property ("Items") that an object of a .xfm's text has, malloc'd; NULL none */
int ax_xfm_into(AxControl *c, const char *text, int *w, int *h);    /* (A13 V7) a TUserControl's form into it (ax_xfm.c) */
AxControl *ax_xfm_made(int i);                      /* what it made, from 0; NULL no more */
int ax_xfm_set(AxControl *c, const char *text);     /* (A13) an object's properties in text ("object X: TY ... end") set of c */
char *ax_xfm_lines(const char *text, const char *object, const char *prop);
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
 * ax_describe writes a form (NULL: every form) as JSON: each control's name, VCL class, caption or text (an edit's,
 * a memo's, a combo box's, a TCodeEdit's document), state (enabled, visible, focused, checked...), items, bounds, its
 * AES object (number and type), and its children; a password field's text is never written (its length only).
 * ax_act does what a user would, through the same code as the mouse and the keys, so the program's handlers run: a
 * disabled or hidden control, or one under another modal form, refuses.  Controls by name: "Form1.Button1", or
 * "Button1" in any form.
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
