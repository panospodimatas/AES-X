/* AESXCL (A7a, A7b): the system's small parts on GemX that Windows's shell has (aes_win.c, tip_win.c there).
 *
 * A Hint's tool tip: GemX's AES has none of its own, so it is drawn here, on the screen over whatever is there, in the
 * theme's menu colours and the AES's font (a line a '\n'), kept on the screen; it goes by GEM.PRG drawing that place
 * again (every window there and the desktop sent their redraws), so nothing under it is kept or put back by hand.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"

static short g_tip[4];                      /* where the shown tip is (w 0: none) */

static void tip_gone(void)
{
    if (g_tip[2] <= 0)
        return;
    /* GEM.PRG's FMD_FINISH with nothing kept (op 51): the place drawn again -- straight, as libaes's form_dial
     * would put back a list's kept screen instead while one is open (aes_screen_keep) */
    aes_server(51, g_tip, 4, NULL, 0);
    g_tip[2] = g_tip[3] = 0;
}

/* a Hint's tool tip at x, y (NULL: none) */
void aesw_tooltip(const char *s, short x, short y)
{
    tip_gone();
    if (!s || !*s)
        return;
    char buf[512];
    const char *line[16];
    int n = 0, wide = 0;
    snprintf(buf, sizeof(buf), "%s", s);
    for (char *p = buf; p && n < 16;) {
        char *nl = strchr(p, '\n');
        if (nl)
            *nl++ = 0;
        line[n++] = p;
        int tw = ax_text_width(p);
        wide = tw > wide ? tw : wide;
        p = nl;
    }
    short lh = (short)ax_line_height(), w = (short)(wide + 12), h = (short)(n * lh + 6);
    short sx, sy, sw, sh;
    wind_get(0, WF_CURRXYWH, &sx, &sy, &sw, &sh);  /* the screen; kept on it */
    if (x + w > sx + sw)
        x = (short)(sx + sw - w);
    if (y + h > sy + sh)
        y = (short)(y - h - 30);                /* (above the mouse when there is no room below) */
    if (x < sx)
        x = sx;
    if (y < sy)
        y = sy;
    wind_update(BEG_UPDATE);
    graf_mouse(M_OFF, NULL);
    short clip[4] = { x, y, (short)(x + w - 1), (short)(y + h - 1) };
    vs_clip(ax_vh(), 1, clip);
    ax_fill(x, y, w, h, ax_pen(TC_MENU));
    ax_frame(x, y, w, h, ax_pen(TC_WINDOW_FRAME));
    for (int i = 0; i < n; i++)
        ax_draw_text((short)(x + 6), (short)(y + 3 + i * lh), line[i], ax_pen(TC_MENU_TEXT));
    vs_clip(ax_vh(), 0, clip);
    graf_mouse(M_ON, NULL);
    wind_update(END_UPDATE);
    g_tip[0] = x, g_tip[1] = y, g_tip[2] = w, g_tip[3] = h;
}
