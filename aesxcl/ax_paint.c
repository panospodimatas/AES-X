/* AESXCL: TPaintBox -- a G_USERDEF object whose drawing is the program's (OnPaint, on its Canvas) and whose mouse
 * is the program's (OnMouseDown, OnMouseMove with a button held, OnMouseUp).  It draws nothing of its own, so what
 * is under it shows (the VCL's: a graphic control is transparent).  With TabStop set it takes the focus when
 * clicked, and its keys come as OnKeyDown and OnKeyPress (AESBuilder's form designer: Delete, the arrows).
 * The Canvas is the VDI on the AES's workstation, within the AES's clip, in the control's coordinates; it draws
 * only while OnPaint runs.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"
#include "axlook.h"

static AxControl *g_painting;       /* the paint box whose OnPaint runs */
static short g_ox, g_oy;            /* its place on the screen */

struct paintdata {
    int lx, ly;                     /* the mouse's last place, held */
};

static void pb_init(AxControl *c)
{
    c->ud = calloc(1, sizeof(struct paintdata));
    c->width = 105, c->height = 105;
    c->tab_stop = 0;
}

static void pb_fini(AxControl *c)
{
    free(c->ud);
    c->ud = NULL;
}

static void pb_draw(AxControl *c, short x, short y, short w, short h)
{
    (void)w, (void)h;
    if (!c->ev[EV_PAINT].fn)
        return;
    AxControl *was = g_painting;
    short ox = g_ox, oy = g_oy;
    g_painting = c, g_ox = x, g_oy = y;
    ax_clip_push(x, y, (short)c->width, (short)c->height);
    ax_fire(c, EV_PAINT);
    ax_clip_pop();
    g_painting = was, g_ox = ox, g_oy = oy;
}

static void fire_mouse(AxControl *c, int ev, int button, int ks, int x, int y)
{
    if (c->ev[ev].fn)
        ((AxMouseEvent)c->ev[ev].fn)(c, button, (unsigned)(ks & 0xFF), x, y, c->ev[ev].data);
}

static void pb_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks;
    struct paintdata *d = c->ud;
    switch (ev) {
    case AXM_DOWN:
        d->lx = x, d->ly = y;
        fire_mouse(c, EV_MOUSEDOWN, AX_MBLEFT, ks, x, y);
        break;
    case AXM_HOLD:
        if (x != d->lx || y != d->ly) {
            d->lx = x, d->ly = y;
            fire_mouse(c, EV_MOUSEMOVE, AX_MBLEFT, ks, x, y);
        }
        break;
    case AXM_UP:
        fire_mouse(c, EV_MOUSEUP, AX_MBLEFT, ks, x, y);
        break;
    }
}

static int pb_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)c, (void)key, (void)ks, (void)ch;
    return 0;                               /* (OnKeyDown and OnKeyPress have had it) */
}

const struct ax_class ax_paintbox_class = { pb_init, pb_fini, pb_draw, pb_mouse, pb_key, NULL, NULL, 1 };

void ax_on_paint(AxControl *c, AxNotifyEvent fn, void *data) { ax_set_ev(c, EV_PAINT, (void (*)(void))fn, data); }
void ax_on_mouse_down(AxControl *c, AxMouseEvent fn, void *data) { ax_set_ev(c, EV_MOUSEDOWN, (void (*)(void))fn, data); }
void ax_on_mouse_move(AxControl *c, AxMouseEvent fn, void *data) { ax_set_ev(c, EV_MOUSEMOVE, (void (*)(void))fn, data); }
void ax_on_mouse_up(AxControl *c, AxMouseEvent fn, void *data) { ax_set_ev(c, EV_MOUSEUP, (void (*)(void))fn, data); }

/* ---- the Canvas ------------------------------------------------------------------------------------------- */

/* a colour's pen: the theme's for the system colours, else one of 32 pens set to it (the last ones used kept) */
#define PEN_FIRST 160
#define PEN_COUNT 32
static uint32_t pen_rgb[PEN_COUNT];
static int pen_set[PEN_COUNT], pen_next;

static short pen(uint32_t color)
{
    if (color & AX_CLSYSTEM) {
        static const int tc[] = { TC_WINDOW, TC_INK, TC_PAPER, TC_SELECTED, TC_ACCENT, TC_DARK, TC_LIGHT,
                                  TC_MENU_DISABLED };
        unsigned i = color & 0xFF;
        return ax_pen(tc[i < sizeof(tc) / sizeof(tc[0]) ? i : 0]);
    }
    color &= 0xFFFFFF;
    for (int i = 0; i < PEN_COUNT; i++)
        if (pen_set[i] && pen_rgb[i] == color)
            return (short)(PEN_FIRST + i);
    int i = pen_next;
    pen_next = (pen_next + 1) % PEN_COUNT;
    short rgb[3] = { (short)(((color >> 16) & 255) * 1000 / 255), (short)(((color >> 8) & 255) * 1000 / 255),
                     (short)((color & 255) * 1000 / 255) };
    vs_color(ax_vh(), (short)(PEN_FIRST + i), rgb);
    pen_rgb[i] = color, pen_set[i] = 1;
    return (short)(PEN_FIRST + i);
}

static int on(const AxControl *c)
{
    return c && c == g_painting;
}

void ax_canvas_fill_rect(AxControl *c, int x, int y, int w, int h, uint32_t color)
{
    if (on(c))
        ax_fill((short)(g_ox + x), (short)(g_oy + y), (short)w, (short)h, pen(color));
}

void ax_canvas_frame_rect(AxControl *c, int x, int y, int w, int h, uint32_t color)
{
    if (on(c) && w > 0 && h > 0)
        ax_frame((short)(g_ox + x), (short)(g_oy + y), (short)w, (short)h, pen(color));
}

void ax_canvas_line(AxControl *c, int x0, int y0, int x1, int y1, uint32_t color)
{
    if (!on(c))
        return;
    short vh = ax_vh(), p[4] = { (short)(g_ox + x0), (short)(g_oy + y0), (short)(g_ox + x1), (short)(g_oy + y1) };
    vswr_mode(vh, MD_REPLACE);
    vsl_color(vh, pen(color));
    vsl_width(vh, 1);
    vsl_type(vh, 1);
    v_pline(vh, 2, p);
}

void ax_canvas_dotted_rect(AxControl *c, int x, int y, int w, int h)
{
    if (on(c) && w > 0 && h > 0)
        ax_focus_rect((short)(g_ox + x), (short)(g_oy + y), (short)w, (short)h);
}

void ax_canvas_text_out(AxControl *c, int x, int y, const char *s, uint32_t color)
{
    if (on(c))
        ax_draw_text((short)(g_ox + x), (short)(g_oy + y), s, pen(color));
}

int ax_canvas_text_width(const char *s)
{
    return ax_text_width(s ? s : "");
}

int ax_canvas_text_height(void)
{
    return ax_line_height();
}

/* a picture's 0xAARRGGBB pixels at x, y (its transparency kept) */
void ax_canvas_image(AxControl *c, int x, int y, const uint32_t *argb, int w, int h)
{
    if (on(c) && argb && w > 0 && h > 0)
        ax_look_image(argb, w, h, (short)(g_ox + x), (short)(g_oy + y), 0);
}
