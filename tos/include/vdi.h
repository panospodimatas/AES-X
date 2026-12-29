/* AESXCL on Atari TOS (A12): <vdi.h> as AESXCL knows it from GemX, made of gemlib's VDI (EmuTOS's, NVDI's) with
 * tos/vdi_tos.c between them where GemX's VDI does more than an Atari's:
 *  - its pens: GemX's theme sets pens 200 and up (THEME_SLOT) and AESXCL its own; a pen the screen has not keeps
 *    its colour here, drawn in the nearest pen it has -- and no pen of the screen's is changed (the screen's
 *    colours are every program's under XaAES);
 *  - its text: UTF-8 in, the Atari's character set out (GemX's codepages.h's table);
 *  - vqt_xname: a font's name as its family (GemX's).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESXCL_TOS_VDI_H
#define AESXCL_TOS_VDI_H

#include "aes.h"            /* (gemlib's <gem.h>: the AES and the VDI together) */

/* the VDI's colours by name, as GemX's <vdi.h> has them (gemlib: G_WHITE ...) -- but under the BGI's graphics.h
 * (__COLORS), whose names they are too, with its own numbers */
#if !defined(WHITE) && !defined(__COLORS)
enum { WHITE, BLACK, RED, GREEN, BLUE, CYAN, YELLOW, MAGENTA, LWHITE, LBLACK, LRED, LGREEN, LBLUE, LCYAN, LYELLOW,
       LMAGENTA };
#endif

void tos_vdi_open(short handle);    /* the pens' table: the screen's colours (ax_tos.c, at the workstation's opening) */
short tos_pen(short handle, short pen);
short tos_ink(short handle, short pen);     /* ... for lines and text: seen with 2 and 4 colours too */
void tos_vs_color(short handle, short pen, const short *rgb);
short tos_vq_color(short handle, short pen, short flag, short *rgb);
void tos_v_gtext(short handle, short x, short y, const char *s);
void tos_vqt_extent(short handle, const char *s, short *pts);
short tos_vst_load_fonts(short handle, short select);  /* (GDOS's fonts: none without a GDOS) */
short tos_vst_point(short handle, short points, short *cw, short *ch, short *bw, short *bh);
char *tos_atari_text(const char *utf8, char *out, int room);      /* UTF-8 to the Atari's characters */
short vqt_xname(short handle, short element, char *family, char *style, short *weight, short *width,
                short *italic, short *mono);

#ifndef TOS_VDI_SELF
#define vsf_color(h, c)         vsf_color(h, tos_pen(h, c))
#define vsl_color(h, c)         vsl_color(h, tos_ink(h, c))
#define vst_color(h, c)         vst_color(h, tos_ink(h, c))
#define vsm_color(h, c)         vsm_color(h, tos_ink(h, c))
#define vs_color(h, c, rgb)     tos_vs_color(h, c, rgb)
#define vq_color(h, c, f, rgb)  tos_vq_color(h, c, f, rgb)
#define v_gtext(h, x, y, s)     tos_v_gtext(h, x, y, s)
#define vst_load_fonts(h, r)    tos_vst_load_fonts(h, r)
#define vst_point(h, p, a, b, c, d) tos_vst_point(h, p, a, b, c, d)
#define vqt_extent(h, s, p)     tos_vqt_extent(h, s, p)
#endif

#endif
