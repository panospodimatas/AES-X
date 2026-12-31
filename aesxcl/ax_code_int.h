/* AESXCL: TCodeEdit's system side -- the window Scintilla lives in, one file per system: ax_code_win.c (Windows:
 * Scintilla's own window), ax_code_ot.c (GemX, A7c: Scintilla drawn by AESXCL in the control, ax_code_sci.cxx).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AX_CODE_INT_H
#define AX_CODE_INT_H

#include <stdint.h>
#include "aesxcl.h"

#ifndef AX_WM_NATIVE
#define AX_WM_NATIVE    0x5A58          /* (ax_int.h's; the system's side has no vdi.h: windows.h clashes with it) */
#endif

/* the system's look for code: its fixed-pitch font, its colours (Scintilla's: 0x00BBGGRR) */
struct axc_look {
    const char *font;
    int size100;                    /* points x 100 */
    intptr_t fore, back, sel_fore, sel_back, margin_fore, margin_back, line_back;
    int high_contrast;
};

/* news from the native window (axc_news) */
enum { AXC_N_CHANGED = 1, AXC_N_STATUS = 2, AXC_N_FOCUSIN = 4, AXC_N_FOCUSOUT = 8, AXC_N_NOTIFY = 16, AXC_N_CONTEXT = 32 };

void *axc_create(AxControl *c, int w, int h);  /* hidden, not yet in an AES window; NULL: none on this system */
void axc_destroy(void *nh);
/* (A13 V7) Windows: only r[0..n-1] of it shows, in its own coordinates -- an MDI child under another; n -1: all */
void axc_clip(void *nh, const short (*r)[4], int n);
void axc_place(void *nh, short whandle, int shown, short x, short y, short w, short h);   /* x, y: the AES's screen */
void axc_focus(void *nh, int on);
intptr_t axc_send(void *nh, unsigned msg, uintptr_t wp, intptr_t lp);
void axc_look(struct axc_look *lk);
void axc_window_bars(void *nh, int on);     /* the window's own sliders allowed (ax_code_ot.c; Windows: nothing) */
int axc_eol(void);                  /* the system's line end: SC_EOL_CRLF, SC_EOL_LF */
void axc_post(short whandle);       /* the program told (AX_WM_NATIVE) */

/* the control's own drawing, mouse, wheel and keys, for a system whose editor AESXCL draws (ax_code_ot.c); Windows's
 * window takes them itself: there they do nothing, and axc_key is -1 */
void axc_draw(void *nh, short x, short y, short w, short h);     /* the inside, where it is on the screen */
void axc_mouse(void *nh, int ev, int x, int y, int clicks, int ks);   /* AXM_*; x, y the inside's */
void axc_wheel(void *nh, int lines, int ks);
int axc_key(void *nh, uint16_t key, int ks, uint32_t ch);      /* 1 taken, 0 the program's, -1 the native way */
void axc_deliver(void);             /* ax_code.c: the news kept given now (ax_code_ot.c, after its own work) */

void axc_news(AxControl *c, int what);   /* ax_code.c */
void axc_context(AxControl *c, int x, int y);      /* the right button, for the program's PopupMenu: the AES's place */
void axc_notify(AxControl *c, int code, intptr_t a, intptr_t b);   /* a Scintilla notification, queued */
int ax_can_focus(const AxControl *c);    /* ax_form.c */

#endif
