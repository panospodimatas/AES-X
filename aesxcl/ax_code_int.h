/* AESXCL: TCodeEdit's system side -- the window Scintilla lives in, one file per system (ax_code_win.c).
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
enum { AXC_N_CHANGED = 1, AXC_N_STATUS = 2, AXC_N_FOCUSIN = 4, AXC_N_FOCUSOUT = 8, AXC_N_NOTIFY = 16 };

void *axc_create(AxControl *c, int w, int h);  /* hidden, not yet in an AES window; NULL: none on this system */
void axc_destroy(void *nh);
void axc_place(void *nh, short whandle, int shown, short x, short y, short w, short h);   /* x, y: the AES's screen */
void axc_focus(void *nh, int on);
intptr_t axc_send(void *nh, unsigned msg, uintptr_t wp, intptr_t lp);
void axc_look(struct axc_look *lk);
int axc_eol(void);                  /* the system's line end: SC_EOL_CRLF, SC_EOL_LF */
void axc_post(short whandle);       /* the program told (AX_WM_NATIVE) */

void axc_news(AxControl *c, int what);   /* ax_code.c */
void axc_notify(AxControl *c, int code, intptr_t a, intptr_t b);   /* a Scintilla notification, queued */
int ax_can_focus(const AxControl *c);    /* ax_form.c */

#endif
