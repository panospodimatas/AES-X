/* AESXCL: TPaintBox -- a box the program draws (a frame, a filled square where the mouse was let go, a line of the
 * drag, text), its mouse (down, move held, up), and its keys when TabStop gives it the focus.  It prints what
 * happens (the tests read it). */
#include <stdio.h>
#include "aesxcl.h"

static AxControl *Form1, *Paint1, *Button1;
static int sx = 20, sy = 20, dx0 = -1, dy0, dx1, dy1, paints;

static void Paint(AxControl *s, void *d)
{
    (void)d;
    paints++;
    ax_canvas_fill_rect(s, 0, 0, ax_width(s), ax_height(s), AX_CLWINDOW);
    ax_canvas_frame_rect(s, 0, 0, ax_width(s), ax_height(s), AX_CLBTNSHADOW);
    ax_canvas_fill_rect(s, sx - 5, sy - 5, 11, 11, 0x2060C0);
    if (dx0 >= 0)
        ax_canvas_line(s, dx0, dy0, dx1, dy1, 0xC02020);
    ax_canvas_text_out(s, 8, ax_height(s) - ax_canvas_text_height() - 6, "Drag in the box", AX_CLWINDOWTEXT);
    if (ax_focused(s))
        ax_canvas_dotted_rect(s, 2, 2, ax_width(s) - 4, ax_height(s) - 4);
}

static void Down(AxControl *s, int b, unsigned shift, int x, int y, void *d)
{
    (void)d;
    printf("down: %d %u %d,%d focused %d\n", b, shift, x, y, ax_focused(s));
    dx0 = dx1 = x, dy0 = dy1 = y;
}

static void Move(AxControl *s, int b, unsigned shift, int x, int y, void *d)
{
    (void)b, (void)shift, (void)d;
    dx1 = x, dy1 = y;
    ax_repaint(s);
}

static void Up(AxControl *s, int b, unsigned shift, int x, int y, void *d)
{
    (void)d;
    printf("up: %d %u %d,%d from %d,%d\n", b, shift, x, y, dx0, dy0);
    sx = x, sy = y;
    ax_repaint(s);
}

static void Key(AxControl *s, uint16_t *key, unsigned shift, void *d)
{
    (void)d;
    printf("key: %04X %u\n", (unsigned)*key, shift);
    if ((*key >> 8) == 0x4D) {              /* Right: the square one pixel on */
        sx++;
        *key = 0;
        ax_repaint(s);
    }
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: TPaintBox");
    ax_set_client_size(Form1, 400, 300);
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    Button1 = ax_create(AX_BUTTON, Form1, "Button1");
    ax_set_caption(Button1, "Button");
    ax_set_bounds(Button1, 290, 250, 90, 28);
    Paint1 = ax_create(AX_PAINTBOX, Form1, "Paint1");
    ax_set_bounds(Paint1, 20, 20, 260, 200);
    ax_set_tab_stop(Paint1, 1);
    ax_on_paint(Paint1, Paint, NULL);
    ax_on_mouse_down(Paint1, Down, NULL);
    ax_on_mouse_move(Paint1, Move, NULL);
    ax_on_mouse_up(Paint1, Up, NULL);
    ax_on_key_down(Paint1, Key, NULL);
    ax_run();
    printf("ended: square %d,%d, painted %s\n", sx, sy, paints > 2 ? "often" : "seldom");
    ax_done();
    return 0;
}
