/* AESXCL on Atari TOS (A12): the system's look (axlook.h) -- as on GemX, the theme is AESXCL's own drawing's (no part
 * drawn by the system), and a picture (ARGB) put on the screen: GemX's VDI takes 32-plane forms, an Atari's the
 * screen's planes -- each pixel the screen's pen nearest its colour, as the VDI's standard form has it (the
 * hardware's colour numbers), laid over what is there (a pixel at least half seen), vr_trnfm to the screen's form;
 * only its part within the clip (the AES's rectangle, ax_clip_push's): vro_cpyfm takes no clip, and each pixel is
 * work (a TCodeEdit's whole picture about 2 s of a TT's, its caret's blink a line's).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"

short tos_rgb_pen(int r, int g, int b);

int ax_look_part(int part, int state, short x, short y, short w, short h)
{
    (void)part, (void)state, (void)x, (void)y, (void)w, (void)h;
    return 0;
}

int ax_look_size(int part, int state, short *w, short *h)
{
    (void)part, (void)state, (void)w, (void)h;
    return 0;
}

/* a VDI pen's colour number in the hardware's (the standard form's bits) */
static int hw_of(int pen, int planes)
{
    static const unsigned char four[16] = { 0, 15, 1, 2, 4, 6, 3, 5, 7, 8, 9, 10, 12, 14, 11, 13 };
    int top = (1 << planes) - 1;
    if (planes == 1)
        return pen ? 1 : 0;
    if (planes == 2)
        return pen == 1 ? 3 : pen == 2 ? 1 : pen == 3 ? 2 : 0;
    if (pen < 16)
        return four[pen] == 15 ? top : four[pen];
    return pen == top ? 15 : pen;
}

int ax_look_image(const uint32_t *argb, int w, int h, short x, short y, int disabled)
{
    if (!argb || w <= 0 || h <= 0 || w > 2048 || h > 2048)
        return 0;
    short vh = aes_screen_handle(), out[57];
    if (vh <= 0)
        return 0;
    vq_extnd(vh, 1, out);
    int planes = out[4];
    if (planes < 1 || planes > 8)           /* (a true-colour screen's form is not planes) */
        return 0;
    const uint32_t *all = argb;
    int stride = w;
    short cx, cy, cw, ch;
    ax_clip_get(&cx, &cy, &cw, &ch);
    {                                       /* (never past the screen: that is past an ST's memory, a bus error) */
        int sw = aes_screen_width(), sh = aes_screen_height();
        int x0 = x > 0 ? x : 0, y0 = y > 0 ? y : 0, x1 = x + w < sw ? x + w : sw, y1 = y + h < sh ? y + h : sh;
        if (cw > 0 && ch > 0) {             /* (none set yet: all of it) */
            x0 = x0 > cx ? x0 : cx, y0 = y0 > cy ? y0 : cy;
            x1 = x1 < cx + cw ? x1 : cx + cw, y1 = y1 < cy + ch ? y1 : cy + ch;
        }
        if (x1 <= x0 || y1 <= y0)
            return 1;
        all += (size_t)(y0 - y) * (size_t)stride + (size_t)(x0 - x);
        x = (short)x0, y = (short)y0, w = x1 - x0, h = y1 - y0;
    }
    int words = (w + 15) / 16;
    size_t plane = (size_t)words * 2 * (size_t)h;
    unsigned char *dev = calloc(plane, (size_t)planes), *std = calloc(plane, (size_t)planes);
    if (!dev || !std) {
        free(dev), free(std);
        return 0;
    }
    MFDB scr, d, s;
    memset(&scr, 0, sizeof(scr));
    memset(&d, 0, sizeof(d));
    d.fd_addr = dev, d.fd_w = (short)(words * 16), d.fd_h = (short)h, d.fd_wdwidth = (short)words;
    d.fd_nplanes = (short)planes, d.fd_stand = 0;
    s = d, s.fd_addr = std, s.fd_stand = 1;
    short in[8] = { x, y, (short)(x + w - 1), (short)(y + h - 1), 0, 0, (short)(w - 1), (short)(h - 1) };
    vro_cpyfm(vh, S_ONLY, in, &scr, &d);    /* what is under it */
    vr_trnfm(vh, &d, &s);
    short last = -1;
    int hw = 0;
    uint32_t lastc = 0;
    for (int j = 0; j < h; j++) {
        const uint32_t *row = all + (size_t)j * (size_t)stride;
        for (int i = 0; i < w; i++) {
            uint32_t p = row[i], a = p >> 24, r = (p >> 16) & 255, g = (p >> 8) & 255, b = p & 255;
            if (disabled) {
                uint32_t l = (r * 30 + g * 59 + b * 11) / 100;
                r = g = b = (l + 255) / 2;
            }
            if (a < 128)
                continue;
            uint32_t c = r << 16 | g << 8 | b;
            if (last < 0 || c != lastc)
                last = tos_rgb_pen((int)r, (int)g, (int)b), hw = hw_of(last, planes), lastc = c;
            size_t at = (size_t)j * (size_t)words * 2 + (size_t)(i >> 3);
            unsigned char bit = (unsigned char)(0x80 >> (i & 7));
            for (int k = 0; k < planes; k++) {
                unsigned char *q = std + (size_t)k * plane + at;
                *q = (unsigned char)((hw >> k) & 1 ? *q | bit : *q & ~bit);
            }
        }
    }
    vr_trnfm(vh, &s, &d);
    short o[8] = { 0, 0, (short)(w - 1), (short)(h - 1), x, y, (short)(x + w - 1), (short)(y + h - 1) };
    vro_cpyfm(vh, S_ONLY, o, &d, &scr);
    free(dev), free(std);
    return 1;
}
