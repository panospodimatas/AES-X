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
    AX_GROUPBOX             /* TGroupBox */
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
void ax_set_position(AxControl *form, int pos);         /* AX_PO*, as it is shown */
int ax_position(const AxControl *form);
void ax_set_key_preview(AxControl *form, int on);
int ax_show_modal(AxControl *form);         /* the ModalResult it closed with */
void ax_close(AxControl *form);
void ax_bring_to_front(AxControl *form);

/* ---- tests: where a control is in its form's client area, and its object -------------------------------- */

void ax_client_rect(const AxControl *c, int *x, int *y, int *w, int *h);

#ifdef __cplusplus
}
#endif

#endif
