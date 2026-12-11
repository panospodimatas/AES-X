/* AESXCL: TCodeEdit drawn by AESXCL itself (A7c, GemX) -- what the control's side (ax_code_ot.c, C: the AES's
 * drawing, its scroll bars, its mouse and keys) and Scintilla's editor (ax_code_sci.cxx) and platform
 * (ax_code_plat.cxx: cairo, fontconfig) say to each other.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AX_CODE_OT_H
#define AX_CODE_OT_H

#include <stdint.h>
#include "aesxcl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct axsci AxSci;

AxSci *axsci_new(AxControl *c);         /* Scintilla's editor for the control c; NULL none */
void axsci_free(AxSci *s);
intptr_t axsci_send(AxSci *s, unsigned msg, uintptr_t wp, intptr_t lp);   /* SCI_*: its own meaning */

/* the size of the part it draws in (the control's inside without the scroll bars) */
void axsci_size(AxSci *s, int w, int h);
/* its picture, drawn up to date: w x h pixels, 0xAARRGGBB, a row each w; NULL none yet */
const uint32_t *axsci_picture(AxSci *s, int *w, int *h);
uint32_t axsci_ground(AxSci *s);        /* the default style's ground, 0xFFRRGGBB */

/* the mouse in that part: what 0 pressed (clicks 1 or 2), 1 moved held, 2 let go; shift AX_SS* */
void axsci_mouse(AxSci *s, int what, int clicks, unsigned shift, int x, int y);
void axsci_wheel(AxSci *s, int lines);  /* > 0 down */
int axsci_key(AxSci *s, uint16_t key, unsigned shift);  /* GEM's key: 1 Scintilla's, done */
int axsci_char(AxSci *s, uint32_t ch);  /* a character typed: 1 put in */
void axsci_focus(AxSci *s, int on);
long axsci_tick(AxSci *s, int fire);    /* its timers looked at (fire 1): the time to the next (ms), -1 none */

/* its scroll bars: what Scintilla says of them; a bar moved by the person */
struct axsci_bars {
    int vmax, vpage, vpos;              /* lines */
    int hshown, hmax, hpage, hpos, hstep;   /* pixels */
};
void axsci_bars(AxSci *s, struct axsci_bars *b);
void axsci_scroll_to(AxSci *s, int vertical, int pos);

/* the control's side (ax_code_ot.c): the editor's work left something to draw (its picture, its bars) */
void axc_ot_redraw(AxControl *c);

/* the platform's (ax_code_plat.cxx's Window, its wid the AxSci) */
void axsci_client_size(void *wid, double *width, double *height);
void axsci_invalidate(void *wid);
void axsci_invalidate_rect(void *wid, double left, double top, double right, double bottom);

#ifdef __cplusplus
}
#endif

#endif
