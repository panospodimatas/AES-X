/* AESVCL (A1b): Windows's fonts for the VDI's text (vditext_head.c).  No windows.h here (vdi.h clashes with it).
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef AESVCL_GDI_TEXT_H
#define AESVCL_GDI_TEXT_H

typedef struct gt_font gt_font;

/* the fonts: the system font (GNU Unifont, from the folder given, private to this program) first, then
 * every TrueType and OpenType family Windows has, by name */
int gt_init(const char *font_dir);
int gt_family_count(void);
const char *gt_family_name(int i);          /* UTF-8; 0 is "Unifont" */
int gt_family_mono(int i);
double gt_ascent_ratio(int family);         /* the typographic ascender over the em */

/* a font: family, em in pixels, bold, italic, rotation in tenths of a degree (GEM's and GDI's both
 * anticlockwise), aa 0 none 1 grey; cached, never freed */
gt_font *gt_open(int family, double em, int bold, int italic, int rotation, int aa);
void gt_metrics(gt_font *f, double *ascent, double *descent, double *max_advance);
double gt_advance(gt_font *f, const unsigned short *s, int n);
int gt_has(gt_font *f, unsigned cp);
void gt_char(gt_font *f, unsigned cp, double *advance, double *bearing_x, double *width, double *y_bearing);

/* s at (x, y), the baseline's start, on hdc: mode 0 in rgb (0x00RRGGBB), 1 inverting; outline: its outline only */
void gt_draw(void *hdc, gt_font *f, double x, double y, const unsigned short *s, int n, unsigned rgb, int mode,
             int outline);

#endif
