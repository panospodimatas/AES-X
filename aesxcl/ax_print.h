/* AESXCL (A13 V6): printing -- what the systems' sides (ax_print_win.c: GDI; ax_print_gemx.c: the others) give to
 * ax_print.c, and what is drawn on a page (ax_desc.c's surfaces: VB6's graphics methods), kept as steps.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AX_PRINT_H
#define AX_PRINT_H

#include <stdint.h>
#include "aesxcl.h"

enum { OP_PSET, OP_LINE, OP_CIRCLE, OP_TEXT, OP_BOX, OP_ELLIPSE, OP_ARC, OP_IMAGE, OP_POLY };
struct op {
    int type, x1, y1, x2, y2, r, width, fill;   /* a box: its corners; an ellipse, an arc: centre x1, y1, radii x2, y2 */
    uint32_t color, fill_color;
    char *text;
    double a, b;                            /* an arc's angles (radians, counterclockwise from 3 o'clock) */
    int pie;                                /* lines from its ends to the centre */
    int style, mode;                        /* (A13 V3) DrawStyle 0-6, DrawMode 1-16 as they were */
    uint32_t *px;                           /* a picture painted: r x fill pixels into x2 x y2 at x1, y1, by rop */
    uint32_t rop;
    char font[64];                          /* a text's own font: its family, points (0: the system's), AX_FS* */
    int points, fstyle;
    double scale;                           /* a printer's page: its pixels to a screen's (dpi / 96); 0: 1 */
    int pixels;                             /* the VDI has it not: drawn as pixels */
    int *xy, nxy, closed;                   /* a polygon (closed) or a polyline: x, y, x, y ...; one without an outline
                                             * fills to its corners, not through them (a rectangle's right, bottom) */
    int clip, cx1, cy1, cx2, cy2;           /* drawn in this rectangle alone (its right and bottom outside) */
};

/* a step drawn on a canvas (ax_desc.c) */
void ax_op_canvas(AxCanvas *cv, const struct op *o);
/* a page's steps */
const struct op *ax_page_ops(const AxControl *page, int *n);
struct op *ax_page_step(AxControl *page, int type);         /* a new one, its last */
void ax_cv_set_page(AxCanvas *cv, AxControl *page, int w, int h, int dpi);   /* (ax_canvas.c) */

/* ---- a system's printers ---- */

int axp_printers(AxPrinterInfo *out, int room);     /* how many it has (more than room, perhaps) */
int axp_setup(const char *name, AxPrintSetup *s);   /* s's paper, orientation ... as the printer has them: its dpi,
                                                     * the page's size and place filled in; 0: no such printer */
void *axp_begin(const char *name, const char *title, const AxPrintSetup *s);
int axp_page(void *job, const AxPrintSetup *s, const struct op *ops, int n);
int axp_end(void *job, int keep);                   /* keep 0: thrown away */
int axp_dialog(AxPrintDialog *d);                   /* the system's own: 1, 0 cancelled, -1 it has none */

/* ---- PDF (ax_print.c) ---- */

struct ax_pdf;
struct ax_pdf *ax_pdf_new(const char *path, const char *title);
int ax_pdf_page(struct ax_pdf *p, const AxPrintSetup *s, const struct op *ops, int n);
int ax_pdf_end(struct ax_pdf *p, int keep);         /* 1 whole on the disk */

/* a paper's size (DMPAPER_ number) in tenths of a millimetre, upright; 0 not known */
int ax_paper_size(int paper, int *w, int *h);
/* A4, or Letter where the person's country has it; its name as CUPS and GemX know it (NULL: another size) */
int ax_paper_local(void);
const char *ax_paper_name(int paper);
/* s's width, height, page_w ... from its paper, orientation, dpi and a margin (tenths of a millimetre) */
void ax_paper_setup(AxPrintSetup *s, int margin);

#endif
