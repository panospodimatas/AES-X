/* AESXCL (A6a): the system's text for canvases (ax_text_win.c on Windows; GemX's VDI fonts at A7) -- a font by its
 * family name ("" or NULL: the system's), its size in points (96 dpi) and style (AX_FSBOLD ...).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AX_TEXT_H
#define AX_TEXT_H

#include <stdint.h>

/* the text's size (its line's height when empty) and the font's ascent, in pixels */
void ax_text_extent(const char *font, double points, int style, const char *text, int *w, int *h, int *ascent);

/* with the style, for the coverage: the text's colour is a dark one (Windows smooths it another way) */
#define AX_TEXTDARK 0x100

/* the text drawn: its coverage, 0..255 a pixel, w x h (malloc'd; NULL when empty) */
unsigned char *ax_text_coverage(const char *font, double points, int style, const char *text, int *w, int *h);

/* one of the system's colours by Windows's COLOR_ number, 0xRRGGBB (A6b: clInfoBk, clMenu ...) */
uint32_t ax_sys_color(int index);

#endif
