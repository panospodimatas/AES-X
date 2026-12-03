/*
 * AES Everywhere
 * bgifont.h: the BGI's fonts (bgifont.c, made by tools/mkbgifont.py)
 */

#ifndef BGIFONT_H
#define BGIFONT_H

#include <stdint.h>

/* A stroked font: glyphs for ASCII 32..127. A glyph at data + at[c - 32]: its left and
 * right, then points (x, y), a pen up (-128, -128) between strokes, (-128, 127) its end;
 * y grows downwards, the capitals from top to base */
typedef struct
{
    const int8_t *data;
    const uint16_t *at;
    int8_t top, base;
    uint8_t cap; /* the capitals' height in pixels at charsize 4 */
} BGIStroked;

extern const uint16_t bgi_cp437[256];
extern const uint8_t bgi_font8x8[256][8];
extern const BGIStroked bgi_stroked[10];

#endif
