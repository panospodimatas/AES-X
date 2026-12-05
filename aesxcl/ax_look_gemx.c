/* AESXCL (A7a): the system's look on GemX (axlook.h) -- GemX's look is its theme, which AESXCL's own drawing
 * already follows (ax_draw.c, in the theme's colours): ax_look_part and ax_look_size answer 0 for every part.  A
 * picture is the VDI's: what is under it read from the screen, the picture laid over it by its alpha, the result
 * copied back through the AES's clip (vro_cpyfm clips only the screen; its 32-plane forms are 0x00RRGGBB).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"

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

int ax_look_image(const uint32_t *argb, int w, int h, short x, short y, int disabled)
{
    if (!argb || w <= 0 || h <= 0 || w > 8192 || h > 8192)
        return 0;
    short vh = aes_screen_handle();
    if (vh <= 0)
        return 0;
    int words = (w + 15) / 16, stride = words * 16;     /* (a 32-plane form's row: whole 16-pixel words) */
    uint32_t *buf = malloc(sizeof(uint32_t) * (size_t)stride * (size_t)h);
    if (!buf)
        return 0;
    MFDB scr, mem;
    memset(&scr, 0, sizeof(scr));
    memset(&mem, 0, sizeof(mem));
    mem.fd_addr = buf, mem.fd_w = (short)w, mem.fd_h = (short)h, mem.fd_wdwidth = (short)words, mem.fd_nplanes = 32;
    int opaque = !disabled;
    for (int i = 0; i < w * h && opaque; i++)
        opaque = argb[i] >> 24 == 255;
    if (!opaque) {                          /* what is under it, to lay the picture over */
        short in[8] = { x, y, (short)(x + w - 1), (short)(y + h - 1), 0, 0, (short)(w - 1), (short)(h - 1) };
        vro_cpyfm(vh, S_ONLY, in, &scr, &mem);
    }
    for (int j = 0; j < h; j++) {
        const uint32_t *s = argb + (size_t)j * (size_t)w;
        uint32_t *d = buf + (size_t)j * (size_t)stride;
        for (int i = 0; i < w; i++) {
            uint32_t p = s[i], a = p >> 24, r = (p >> 16) & 255, g = (p >> 8) & 255, b = p & 255;
            if (disabled) {                 /* greyed, half seen: as Windows's look does it */
                uint32_t l = (r * 30 + g * 59 + b * 11) / 100;
                r = g = b = l, a /= 2;
            }
            if (a == 255) {
                d[i] = r << 16 | g << 8 | b;
            } else {
                uint32_t q = d[i], qr = (q >> 16) & 255, qg = (q >> 8) & 255, qb = q & 255;
                d[i] = ((r * a + qr * (255 - a)) / 255) << 16 | ((g * a + qg * (255 - a)) / 255) << 8 |
                       ((b * a + qb * (255 - a)) / 255);
            }
        }
    }
    short out[8] = { 0, 0, (short)(w - 1), (short)(h - 1), x, y, (short)(x + w - 1), (short)(y + h - 1) };
    vro_cpyfm(vh, S_ONLY, out, &mem, &scr);
    free(buf);
    return 1;
}
