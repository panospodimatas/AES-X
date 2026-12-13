/* font8x16.c - AES-X A12: the ST's 8x16 system font (EmuTOS's, GemX's third_party\emutos-fonts, staged by
 * tos\build.py) for TCodeEdit's Scintilla on TOS (aesxcl\ax_code_soft.inc): its bitmap, 256 bytes a row (character
 * c's 8 pixels at byte c), 16 rows.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "fonthdr.h"

extern const Fonthead fnt_st_8x16;

const unsigned char *tos_font8x16(void)
{
    return (const unsigned char *)fnt_st_8x16.dat_table;
}
