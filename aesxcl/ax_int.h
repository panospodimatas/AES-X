/* AESXCL's insides: a control, a form, what ax_core.c and ax_form.c share.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AX_INT_H
#define AX_INT_H

#include <aes.h>
#include <vdi.h>
#include "aesx_edit.h"
#include "aesxcl.h"

#ifndef SMALLER
#define SMALLER         0x4000      /* the window's iconifier (MagiC's): Windows's minimize box */
#endif

enum { EV_CLICK, EV_DBLCLICK, EV_CHANGE, EV_ENTER, EV_EXIT, EV_KEYPRESS, EV_KEYDOWN, EV_RESIZE, EV_SHOW, EV_HIDE,
       EV_CLOSE, EV_CLOSEQUERY, EV_COUNT };

struct ax_handler {
    void (*fn)(void);
    void *data;
};

#define AX_EDIT_ROOM    32768       /* an edit field's buffer: bytes */

struct ax_form;

struct AxControl {
    AxKind kind;
    char name[64];
    AxControl *parent, *form;
    AxControl **kids;
    int nkids, capkids;
    int left, top, width, height;
    int align, anchors;
    int base_w, base_h;             /* the parent's client size its anchors were last measured against; -1 none */
    char *caption;                  /* as set, '&' and all */
    char *shown;                    /* as drawn: the '&'s out */
    int ul;                         /* the shortcut's byte in shown, -1 none */
    unsigned accel;                 /* the shortcut's letter, lower case; 0 none */
    int enabled, visible, tab_order, tab_stop;
    intptr_t tag;
    /* a button, a check box, a radio button */
    int checked;                    /* AX_CB* */
    int allow_grayed, is_default, is_cancel, modal_result;
    /* a label, a panel */
    int alignment, auto_size, bevel_outer;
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
    int modal, closing;
    AxControl *active, *hot;
    int placed;                     /* its place chosen once */
};

/* the application's */
extern AxControl *ax_forms[64];
extern int ax_nforms;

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
void ax_edit_setup(AxControl *c);
int ax_effectively_enabled(const AxControl *c);
int ax_effectively_visible(const AxControl *c);
void ax_fire(AxControl *c, int ev);         /* a notify event */

/* ax_form.c */
void ax_form_paint(AxControl *form, const GRECT *clip);   /* NULL: all */
void ax_invalidate(AxControl *c);
void ax_form_place_root(AxControl *form);
void ax_focus_to(AxControl *form, AxControl *c, int by_key);
void ax_form_free(AxControl *form);
void ax_do_click(AxControl *c);             /* a button's, a check box's, a radio's action, then OnClick */

short ax_wkind(int border_style);           /* the AES window's parts for a TFormBorderStyle */
void ax_set_state(AxControl *c, int state);

/* the look's hints (Windows: look_win.c) */
void ax_look_focus(AxControl *c);
void ax_look_hot(AxControl *c);
void ax_hints_again(AxControl *form);       /* the form's tree built again: the hints name its objects */

#endif
