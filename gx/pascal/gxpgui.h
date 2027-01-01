/*
 * gx (AES-X A5d): gxPascal's forms on AESXCL -- what the Pascal units Controls, StdCtrls, ComCtrls, Menus,
 * ExtCtrls, Forms, Dialogs and Graphics call (external routines: NappBuilder's npgui.h's calls, npg_* and npc_*,
 * kept as the units have them).
 *
 * A program that uses Forms starts in npg_main(): AESXCL starts, the program's units and body run, then AESXCL's
 * loop (Application.Run: npg_run) until the main form closes.  GXRT_GUI_HIDDEN=1 shows no window (tests): forms are made
 * and their events run when the code calls them; ShowModal returns at once, MessageDlg prints and answers its first
 * button, InputBox gives its default.  GXRT_GUI_HIDDEN=<ms> runs the loop with no window shown, until the forms
 * close or that long has passed: timers tick.
 *
 * A form is the AESXCL form its .xfm makes (the compiler's glue: <Unit>__nform gives it as the "layout"); its
 * components are found in it by name (gxbind.c), each one's events to the Pascal object through the dispatcher Forms
 * sets.  A form with no controls draws on itself: a paint box over it (its surface).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef GXPGUI_H
#define GXPGUI_H

#include <gxrt/gxrt.h>
#include <stdint.h>

/* the components' kinds (ncomp.h's NC_KIND_), as the units have them */
enum
{
    NPG_K_LABEL = 1, NPG_K_BUTTON, NPG_K_CHECK, NPG_K_CHECK3, NPG_K_RADIO, NPG_K_EDIT, NPG_K_POPUP, NPG_K_COMBO,
    NPG_K_LISTBOX, NPG_K_SLIDER, NPG_K_PROGRESS, NPG_K_UPDOWN, NPG_K_TEXTVIEW, NPG_K_VIEW, NPG_K_HLINE, NPG_K_VLINE,
    NPG_K_IMAGEVIEW, NPG_K_TABLEVIEW, NPG_K_WEBVIEW, NPG_K_PICTURE, NPG_K_SHAPE, NPG_K_DRIVELIST, NPG_K_DIRLIST,
    NPG_K_FILELIST, NPG_K_LAYOUT, NPG_K_MENUITEM, NPG_K_TIMER
};

/* what the dispatcher is told beyond the components' events (NC_EV_) */
enum
{
    NPG_E_CLOSE = 100,
    NPG_E_KEYDOWN = 101,                    /* a form's surface's keys: Delphi's virtual key (VK_), which OnKeyDown may change */
    NPG_E_KEYUP = 102,
    NPG_E_LANGUAGE = 103,                   /* A6d: the program's language changed (its .xfm words already are) */
    NPG_E_RESIZE = 104,                     /* (A13 V7) a form's or a control's size changed */
    NPG_E_SELECT = 105,                     /* a list view's: the rows selected changed */
    NPG_E_CHECKED = 106,                    /* ... a row's check box */
    NPG_E_COLUMN = 107,                     /* ... a column's header clicked */
    NPG_E_COLUMNSIZED = 108,
    NPG_E_EXPANDED = 109,                   /* a tree's node (ax_event_node) */
    NPG_E_COLLAPSED = 110,
    NPG_E_NODEQUERY = 111,                  /* may it: key is int32_t[3]: the node, AX_NQ*, the answer */
    NPG_E_EXECUTE = 113,                    /* an action's (TAction): run, looked at while the program is idle */
    NPG_E_UPDATE = 114,
    NPG_E_POPUP = 115,                      /* a pop-up menu's, before it shows (npg_popup_control) */
    NPG_E_BUTTONLEFT = 116,                 /* an edit field's button (npg_edge_events) */
    NPG_E_BUTTONRIGHT = 117,
    NPG_E_LINK = 118,                       /* a link label's link: key is an NPGLink */
    NPG_E_TRAY = 119,                       /* a notification icon's: key is int32_t[4]: AX_TR*, the button, x, y */
    NPG_E_IDLE = 120,                       /* the program's (npg_app): all that came is handled; the answer 0: go on */
    NPG_E_ACTIVEFORM = 121,                 /* another form is on top (npg_active_form), another control has the keys */
    NPG_E_ACTIVECONTROL = 122,
    NPG_E_HINT = 123,                       /* the mouse is where another Hint is (npg_hint_here) */
    NPG_E_DRAWITEM = 124,                   /* a list's row (npg_canvas_begin: the column its index, the row its state) */
    NPG_E_MEASUREITEM = 125,                /* key is int32_t[2]: the index, its height (the answer) */
    NPG_E_DROPDOWN = 126,                   /* a combo box's list */
    NPG_E_CLOSEUP = 127,
    NPG_E_SCROLL = 128,                     /* a scroll bar's, as it moves */
    NPG_E_MOVED = 129,                      /* a splitter's, moved */
    NPG_E_CANRESIZE = 130,                  /* ... may it: key is int32_t[2]: the size, the answer */
    NPG_E_CHANGING = 131,                   /* a tab control's, may the user: key is int32_t[2]: 0, the answer */
    NPG_E_WHEEL = 132,                      /* the mouse's wheel: key is int32_t[5]: lines, x, y, shift, the answer: taken */
    NPG_E_MOUSEENTER = 133,
    NPG_E_MOUSELEAVE = 134,
    NPG_E_ACTIVATE = 135,                   /* a form's */
    NPG_E_DEACTIVATE = 136,
    NPG_E_SHOW = 137,                       /* a page's */
    NPG_E_HIDE = 138,
    NPG_E_CONSTRAIN = 139,     /* int32[7]: the new width and height, the least ones, the greatest ones, answer: it may */
    NPG_E_CONTEXT = 140,       /* int32[3]: x, y, answer: done */
    NPG_E_SHORTCUT = 141,      /* int32[3]: the key (VK_), Alt held, answer: taken */
    NPG_E_DRAG = 142,          /* a NpgDrag */
    NPG_E_ITEMSQUERY = 143,    /* an OwnerData list's: int32[4]: AX_IQ*, the first row, the last, the answer (npg_find_text) */
    NPG_E_STATUS = 144,        /* a code editor's: its cursor, its selection or whether it is changed */
    NPG_E_ITEMDRAW = 145,      /* a view's item, drawn by the program: int32[7]: item, column, state, answer: the view too; its
                                * ink, its ground (TColor; -1 as they are), its style (-1) (npg_canvas_begin) */
    NPG_E_ITEMEDIT = 146,      /* ... edited: int32[3]: item, AX_IE*, the answer (npg_find_text: its text) */
    NPG_E_GRIDQUERY = 112                   /* a grid's: key is int32_t[4]: AX_GQ*, the column, the row, the answer */
};

/* (A13 V7) npg_ctl_get's and npg_ctl_set's */
enum
{
    NPG_P_LEFT = 1, NPG_P_TOP, NPG_P_WIDTH, NPG_P_HEIGHT, NPG_P_CLIENTWIDTH, NPG_P_CLIENTHEIGHT, NPG_P_ALIGN,
    NPG_P_ANCHORS, NPG_P_CURSOR, NPG_P_TABORDER, NPG_P_TABSTOP, NPG_P_FOCUSED, NPG_P_CANFOCUS, NPG_P_FRONT, NPG_P_UPDATE
};

typedef int32_t (*NPGDispatch)(void *obj, int32_t event, int16_t *key);

int npg_main(int argc, char **argv, void (*body)(void));
void npg_set_dispatch(NPGDispatch fn);
void npg_view_draws(void *bind, int32_t what);              /* AX_ID*: what NPG_E_ITEMDRAW is fired for */
void npg_set_destroy(void (*fn)(void));
int32_t npg_hidden(void);
void npg_run(void);
void npg_terminate(void);

void *npg_window(void *obj, void *layout, GxStr title, void *menubar);
void *npg_layout_empty(void);
/* (A13) the program and its screen */
void npg_app(void *obj);                    /* who hears NPG_E_IDLE and the three after it */
int32_t npg_process(void);                  /* ProcessMessages */
void npg_wait(void);                        /* HandleMessage: one round of events */
void npg_main_form(int32_t on);             /* the program has a main form (1), none any more (0) */
void *npg_cursor_new(void *canvas, int32_t hotx, int32_t hoty);
void npg_cursor_free(void *shape);
void npg_set_cursor_shape(int32_t cursor, void *shape);
void *npg_active_form(void);
int32_t npg_screen(int32_t what);           /* 0, 1 its width and height; 2 to 5 the desktop's place in it */
void npg_origin(void *ctl, int32_t *x, int32_t *y);     /* its corner's place on the screen */
void npg_mouse_at(int32_t *x, int32_t *y);
GxStr npg_hint_here(void);
/* (A13) a TAction, a menu item, an action list ...: made alone, moved, freed, linked */
void *npg_action_new(void *obj);
void npg_drop(void *ctl);
void npg_action_out(void *action);          /* out of its list, in none */
void npg_menu_out(void *item);              /* out of its menu, in none */
void *npg_obj(void *ctl);                   /* its object; NULL: none */
void *npg_popup_of(void *control);
void *npg_popup_control(void *menu);        /* the object of the control it is shown for */
void *npg_menu_child(void *menu, int32_t index);        /* its item's object; NULL: it has none (npg_menu_wrap) */
int32_t npg_menu_count(void *menu);
void *npg_menu_wrap(void *menu, int32_t index, void *obj);
void npg_link(void *ctl, GxStr prop, void *target);
int32_t npg_is_text(void *ctl);             /* an edit field, a memo, a rich or code editor: it has a selection */
/* (A13) a frame: its .xfm's text into its place, *nf: in its control, out what was made (npg_bind's nf) */
void *npg_frame(void **nf, const char *text);
void npg_frame_size(const void *nf, int32_t *w, int32_t *h);
int32_t npg_over(void *ctl, GxStr text);
void npg_window_title(void *window, GxStr title);
void npg_window_show(void *window);
void npg_window_hide(void *window);
int32_t npg_mdi(void *window, int32_t op, int32_t arg);
void *npg_mdi_form(void *window, int32_t index);
void *npg_mdi_menu(void *window);
void npg_mdi_set_menu(void *window, void *bind);
int32_t npg_window_modal(void *window);
void npg_window_stop_modal(void *window, int32_t code);
void npg_window_destroy(void *window);
void npg_free(void *p);

void *npg_bind(const void *defs, int32_t index, void *nf, void *layout, void *window, void *obj);
void *npg_bind_alone(GxStr word, void *obj);
void *npg_bind_sheet(void *pages, int32_t index, void *obj);    /* (A13 V7) an .xfm's page, first asked for */
void *npg_sheet(void *pages, int32_t index);        /* its object; index < 0: the page that shows */
int32_t npg_sheet_index(void *sheet);
void npg_sheet_move(void *sheet, int32_t index);
void npg_unbind(void *bind);
void npg_move_children(void *from, void *to);
enum { NPG_GET = 1, NPG_SET = 2, NPG_CALL = 3 };
int32_t npg_member(void *bind, GxStr name, int32_t op, const void *args, int32_t nargs, void *out);
GxStr npg_cstr(const char *s);
void *npg_bind_control(void *bind);
int32_t npg_bind_kind(void *bind);
void npg_focus(void *window, void *ctl);
void npg_forget(void *obj);

/* (A13 V7) a control made, placed and moved by the program: ctl is AESXCL's (npg_bind_control's, or a form's window) */
void npg_window_enable(void *window, int32_t on);
void npg_window_going(void *window);
int32_t npg_ctl_going(void *ctl);
void *npg_ctl_parent(void *ctl);
void *npg_ctl_form(void *ctl);
int32_t npg_ctl_set_parent(void *ctl, void *parent);
int32_t npg_ctl_count(void *ctl);
void *npg_ctl_child(void *ctl, int32_t index);
int32_t npg_ctl_get(void *ctl, int32_t what);
void npg_ctl_set(void *ctl, int32_t what, int32_t value);
void npg_ctl_bounds(void *ctl, int32_t left, int32_t top, int32_t width, int32_t height);
int32_t npg_ctl_member(void *ctl, GxStr name, int32_t set, int32_t *num, GxStr *str);

int32_t npg_count(void *ctl, int32_t kind);
GxStr npg_item(void *ctl, int32_t kind, int32_t index);
void npg_set_item(void *ctl, int32_t kind, int32_t index, GxStr text);
void npg_insert(void *ctl, int32_t kind, int32_t index, GxStr text);
void npg_delete(void *ctl, int32_t kind, int32_t index);
void npg_clear(void *ctl, int32_t kind);
GxStr npg_lines(void *ctl);
void npg_set_lines(void *ctl, GxStr text);
void npg_progress_undefined(void *ctl, int32_t on);

/* canvases (gxcanvas.c) */
void *npc_new(void);
void npc_free(void *canvas);
void npc_state(void *canvas, int32_t pencolor, int32_t penwidth, int32_t penstyle, int32_t brushcolor, int32_t brushstyle, GxStr fontname, double fontsize, int32_t fontstyle, int32_t fontcolor);
void npc_modes(void *canvas, int32_t penmode, int32_t copymode);
void npc_back(void *canvas, int32_t color, int32_t control);
void npc_size(void *canvas, int32_t width, int32_t height);
int32_t npc_width(void *canvas);
int32_t npc_height(void *canvas);
void npc_line(void *canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void npc_shape(void *canvas, int32_t shape, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t rx, int32_t ry, int32_t fill, int32_t frame);
void npc_poly(void *canvas, const int32_t *xy, int32_t n, int32_t closed);
void npc_arc(void *canvas, int32_t kind, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t x3, int32_t y3, int32_t x4, int32_t y4);
void npc_text(void *canvas, int32_t x, int32_t y, GxStr text);
void npc_extent(void *canvas, GxStr text, int32_t *width, int32_t *height);
void npc_draw(void *canvas, int32_t x, int32_t y, int32_t w, int32_t h, void *source);
void npc_copy(void *canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2, void *source, int32_t sx1, int32_t sy1, int32_t sx2, int32_t sy2);
int32_t npc_pixel(void *canvas, int32_t x, int32_t y);
/* a bitmap's picture into an image list (an AxControl), as many as it is wide: the first one's index, -1 none.  MASK:
 * white where it is seen through; COLOR: that one is seen through (-1 none, clDefault the corner's); AT: put in there */
int32_t npc_images_put(void *images, void *canvas, void *mask, int32_t color, int32_t at);
int32_t npc_images_get(void *images, int32_t i, void *canvas);      /* and out of it, into a bitmap of its size */
void npc_set_pixel(void *canvas, int32_t x, int32_t y, int32_t color);
int32_t npc_load(void *canvas, GxStr path);
int32_t npc_load_memory(void *canvas, const void *data, int32_t size);
int32_t npc_save(void *canvas, GxStr path);
void npc_assign(void *canvas, void *source);
void npg_draws_items(void *bind, int32_t on, int32_t measures);  /* a list's OnDrawItem, OnMeasureItem */
void npg_glyph(void *ctl, void *canvas, int32_t set);    /* a button's Glyph from the canvas, or into it */
void npg_canvas_attach(void *bind, void *canvas);
int32_t npg_canvas_begin(void *bind, int32_t *col, int32_t *row, int32_t *rect);
void npg_canvas_end(void *bind);
void npg_grid_draws(void *bind, int32_t on);
/* a control's property by its name in AESXCL's descriptors (a radio group's Items): 0 it has none */
int32_t npg_prop_set(void *ctl, GxStr name, GxStr value);
GxStr npg_prop(void *ctl, GxStr name);
/* gxcanvas.c's, for the controls */
void npc_changed(void *canvas, void (*fn)(void *data), void *data);
const uint32_t *gx_canvas_pixels(void *canvas, int *w, int *h);
void gx_canvas_live(void *canvas, int w, int h);
uint32_t *gx_canvas_unlive(void *canvas, int *w, int *h);
void gx_canvas_lend(void *canvas, AxCanvas *cv);    /* it draws on cv (a control's while it paints); NULL its own */

void npg_mouse(void *bind, int32_t *button, int32_t *shift, int32_t *x, int32_t *y);
void npg_invalidate(void *bind);
void npg_view_size(void *bind, int32_t *width, int32_t *height);

void *npg_surface(void *layout, void *obj);
void npg_surface_need(void *surface);                  /* it draws on itself, controls or not */
void npg_surface_free(void *surface);
void npg_surface_window(void *surface, void *window);
void npg_surface_focus(void *surface);
void npg_surface_canvas(void *surface, void *canvas);
int32_t npg_surface_begin(void *surface);
void npg_surface_end(void *surface);
void npg_surface_mouse(void *surface, int32_t *button, int32_t *shift, int32_t *x, int32_t *y);
int32_t npg_surface_shift(void *surface);
int32_t npg_surface_color(void *surface, int32_t color);
void npg_surface_invalidate(void *surface);
void npg_client_size(void *surface, void *window, int32_t *width, int32_t *height);
void npg_set_client_size(void *surface, void *window, int32_t width, int32_t height);

/* (A13) an edit field's buttons, a link label's links: their clicks to the control's object */
typedef struct { const char *ref; int32_t id; } NPGLink;
void npg_edge_events(void *bind);
void *npg_status_event(void);                 /* the unit CodeEdit's, for ax_on_status_change */
void npg_link_events(void *bind);
/* an icon in the system's notification area: none shown when hidden */
void *npg_tray_new(void *obj);
void npg_tray_free(void *tray);
int32_t npg_tray_show(void *tray, int32_t on);
void npg_tray_hint(void *tray, GxStr hint);
void npg_tray_picture(void *tray, void *canvas, void *images, int32_t index);   /* neither: the program's icon */
int32_t npg_tray_balloon(void *tray, GxStr title, GxStr text, int32_t icon, int32_t ms);
void npg_tray_menu(void *menu, int32_t x, int32_t y);

int32_t npg_msgbox(GxStr text, int32_t flags, GxStr title);
int32_t npg_task_dialog(void *dialog);     /* an AxTaskDialog */
GxStr npg_inputbox(GxStr prompt, GxStr title, GxStr def, int32_t *ok);

#endif
