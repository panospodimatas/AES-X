/* AESXCL on Atari TOS (A12): GemX's "aes_int.h" -- its AES library's insides -- as far as AESXCL and GemX's editor
 * (edit.c, editdraw.c) use them, made by tos/ax_tos.c over the Atari's AES and VDI.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AES_INT_H
#define AES_INT_H

#include <stddef.h>
#include <stdint.h>
#include "aes.h"
#include "vdi.h"
#include "aes_obfont.h"

short aes_screen_handle(void);              /* the program's VDI workstation (a virtual one, opened at appl_init) */
int aes_screen_width(void);
int aes_screen_height(void);
/* GemX's GEM.PRG's own calls: here only 51, FMD_FINISH's redraw of a place (form_dial) */
short aes_server(short op, const short *in, int nin, const void *data, int ndata);
short aes_objc_offset(OBJECT *t, short obj, short *x, short *y);
short aes_objc_draw(OBJECT *t, short start, short depth, short x, short y, short w, short h);
void aes_objc_clip(short *x, short *y, short *w, short *h);  /* objc_draw's clip while it draws (a USERDEF's) */
void aes_objc_window(short whandle);        /* aes_objc_draw through the window's rectangles; 0 the screen */
void aes_screen_keep(short x, short y, short w, short h);   /* what is under, kept (a pop-up's) */
void aes_screen_back(void);                 /* the last kept, back */
struct tos_kept { MFDB m; short x, y, w, h; };  /* (tos/ax_tos.c) */
void tos_keep(struct tos_kept *k, short x, short y, short w, short h);
void tos_keep_back(struct tos_kept *k);

/* menus on an AES without menu_popup (tos/menu_tos.c), and a test's pick:N for them (tos/inject_tos.c) */
int tos_menu_own(void);
short tos_menu_follow(MENU *m, short x, short y, MENU *chosen);
int tos_menu_told(OBJECT *bar, short *msg);
int tos_inject_pick(void);                  /* N; -1 none; -2 the script is over */

/* GemX's editor (edit.c) */
XEDITINFO *aes_edit_create(void);
void aes_edit_delete(XEDITINFO *e);
short aes_edit_open(OBJECT *t, short obj);
void aes_edit_close(OBJECT *t, short obj);
short aes_edit_cursor(OBJECT *t, short obj, short whdl, short show);
short aes_edit_evnt(OBJECT *t, short obj, short whdl, EVNT *ev, long *errc);
short aes_edit_get(short what, OBJECT *t, short obj, void *p1, void *p2, void *p3, void *p4, void *p5, void *p6);
short aes_edit_set(short what, OBJECT *t, short obj, long v, void *p1, void *p2, short a, short b, short c);
void aes_edit_draw(OBJECT *t, short obj, short x, short y, short w, short h);

#define LONG_AT(w, k)       ((long)(int32_t)(((uint32_t)(unsigned short)(w)[k] << 16) | (unsigned short)(w)[(k) + 1]))
#define LONG_TO(w, k, v)    ((w)[k] = (short)((unsigned long)(v) >> 16), (w)[(k) + 1] = (short)(v))

#endif
