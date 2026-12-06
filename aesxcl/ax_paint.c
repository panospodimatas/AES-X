/* AESXCL: TPaintBox -- a G_USERDEF object whose drawing is the program's (OnPaint, on its Canvas) and whose mouse
 * is the program's (OnMouseDown, OnMouseMove with a button held, OnMouseUp; the left button or the right, when
 * no PopupMenu has it; OnMouseOver with none, OnMouseWheel: ax_form.c's).  It draws nothing of its own, so what
 * is under it shows (the VCL's: a graphic control is transparent).  With TabStop set it takes the focus when
 * clicked, and its keys come as OnKeyDown and OnKeyPress (AESBuilder's form designer: Delete, the arrows).
 * The Canvas is ax_canvas.c's (A6a), in the control's coordinates; it draws only while OnPaint runs, on a picture
 * clear where nothing is drawn, which goes on the window as OnPaint ends.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"
#include "axlook.h"

struct paintdata {
    int lx, ly;                     /* the mouse's last place, held */
    int button;                     /* the one held */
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

/* OnPaint on its Canvas (A6a): the paint's picture clear where nothing is drawn, put on the window as it ends */
static void pb_draw(AxControl *c, short x, short y, short w, short h)
{
    (void)w, (void)h;
    if (!c->ev[EV_PAINT].fn || c->width <= 0 || c->height <= 0)
        return;
    AxCanvas *cv = ax_canvas(c);
    ax_cv_paint_begin(cv, c->width, c->height, AX_CLNONE);
    ax_fire(c, EV_PAINT);                   /* (it may free the paint box: c is not used after it) */
    int pw, ph;
    uint32_t *px = ax_cv_paint_end(cv, &pw, &ph);
    if (px) {
        ax_clip_push(x, y, (short)pw, (short)ph);
        ax_look_image(px, pw, ph, x, y, 0);
        ax_clip_pop();
        free(px);
    }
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
        d->button = ax_mouse_button;
        fire_mouse(c, EV_MOUSEDOWN, d->button, ks, x, y);
        break;
    case AXM_HOLD:
        if (x != d->lx || y != d->ly) {
            d->lx = x, d->ly = y;
            fire_mouse(c, EV_MOUSEMOVE, d->button, ks, x, y);
        }
        break;
    case AXM_UP:
        fire_mouse(c, EV_MOUSEUP, d->button, ks, x, y);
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
void ax_on_mouse_over(AxControl *c, AxMouseEvent fn, void *data) { ax_set_ev(c, EV_MOUSEOVER, (void (*)(void))fn, data); }
void ax_on_mouse_wheel(AxControl *c, AxMouseWheelEvent fn, void *data)
{
    ax_set_ev(c, EV_MOUSEWHEEL, (void (*)(void))fn, data);
}
