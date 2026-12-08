/* vditest.c - AESXCL for the web (A10, W1): GemX's VDI in the browser, no AES yet
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Opens the screen's workstation (v_opnwk: the page's framebuffer, gemsys_web.c), draws what GemX's draw.c does --
 * three bars, red, green and blue -- then lines, a rounded box, a filled ellipse, text in the system font (GNU
 * Unifont) and in Noto Sans by its family (vst_load_fonts: /System/Fonts, preloaded), shows them (axw_present), and
 * checks the framebuffer's pixels.  Each check prints "NAME: ok" or "NAME: FAIL (...)" on the console, then "ended". */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vdi.h>
#include "gemsys.h"

void axw_present(void);

static uint32_t *g_fb;
static size_t g_pitch;                      /* in pixels */
static int g_fail;

static uint32_t px(int x, int y) { return g_fb[(size_t)y * g_pitch + (size_t)x] & 0xFFFFFF; }

static void check(const char *name, int ok, const char *why)
{
    printf("%s: %s%s%s%s\n", name, ok ? "ok" : "FAIL", ok ? "" : " (", ok ? "" : why, ok ? "" : ")");
    g_fail += !ok;
}

/* pixels in a rectangle not of the ground (white) */
static int ink(int x, int y, int w, int h)
{
    int n = 0;
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            n += px(i, j) != 0xFFFFFF;
    return n;
}

int main(void)
{
    short wi[11] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2 }, wo[57], h = 0;
    v_opnwk(wi, &h, wo);
    check("workstation", h > 0, "v_opnwk gave no handle");
    if (h <= 0)
        return 1;
    void *fb;
    unsigned sw, sh, bits;
    size_t pitch;
    gemsys_screen(&fb, &sw, &sh, &bits, &pitch);
    g_fb = fb, g_pitch = pitch / 4;
    printf("screen: %ux%u, %u bits, workstation %dx%d\n", sw, sh, bits, wo[0] + 1, wo[1] + 1);
    check("screen size", wo[0] + 1 == (int)sw && wo[1] + 1 == (int)sh, "the workstation's is not the page's");

    short xy[8];
    vsf_interior(h, 1);                     /* solid */
    vsf_perimeter(h, 0);
    static const short pens[3] = { 2, 3, 4 };   /* red, green, blue */
    for (int k = 0; k < 3; k++) {
        vsf_color(h, pens[k]);
        xy[0] = (short)(20 + k * 120), xy[1] = 20, xy[2] = (short)(xy[0] + 99), xy[3] = 99;
        v_bar(h, xy);
    }
    vsl_color(h, 1);
    vsl_width(h, 3);
    xy[0] = 20, xy[1] = 120, xy[2] = 339, xy[3] = 120;
    v_pline(h, 2, xy);
    vsf_color(h, 6);                        /* yellow */
    vsf_perimeter(h, 1);
    xy[0] = 20, xy[1] = 140, xy[2] = 159, xy[3] = 199;
    v_rfbox(h, xy);
    vsf_color(h, 5);                        /* cyan */
    v_ellipse(h, 260, 170, 70, 30);

    short cw, ch, bw, bh, d;
    vst_color(h, 1);
    vst_alignment(h, 0, 5, &d, &d);         /* left, top */
    vst_height(h, 16, &cw, &ch, &bw, &bh);
    v_gtext(h, 20, 220, "GemX's VDI in a browser: Unifont, 16 px");

    short nf = vst_load_fonts(h, 0), noto = 0;
    for (short k = 2; k <= nf + 1 && !noto; k++) {
        char name[40] = "";
        short id = vqt_name(h, k, name);
        if (!strncmp(name, "Noto Sans", 9) && !strstr(name, "Bold"))
            noto = id;
    }
    printf("fonts: %d loaded, Noto Sans id %d\n", nf, noto);
    check("fonts loaded", nf > 0 && noto > 0, "no Noto Sans among the loaded fonts");
    if (noto) {
        vst_font(h, noto);
        vst_point(h, 18, &cw, &ch, &bw, &bh);
        v_gtext(h, 20, 250, "Noto Sans 18 pt: \xce\x93\xce\xb5\xce\xb9\xce\xb1 \xcf\x83\xce\xbf\xcf\x85");   /* (Greek, UTF-8) */
        vst_effects(h, 1);
        v_gtext(h, 20, 285, "and bold, by the VDI's effect");
        vst_effects(h, 0);
    }
    axw_present();

    check("red bar", px(70, 60) == 0xFF0000, "not red");
    check("green bar", px(190, 60) == 0x00FF00, "not green");
    check("blue bar", px(310, 60) == 0x0000FF, "not blue");
    check("line", px(180, 120) == 0x000000, "no black at its middle");
    check("rounded box", px(90, 170) == 0xFFFF00, "not yellow inside");
    check("ellipse", px(260, 170) == 0x00FFFF && px(200, 145) == 0xFFFFFF, "not cyan inside, or past its edge");
    check("system font text", ink(20, 220, 300, 16) > 200, "too little ink");
    check("outline font text", noto && ink(20, 250, 300, 24) > 200, "too little ink");
    printf("ended: %d failed\n", g_fail);
    return 0;
}
