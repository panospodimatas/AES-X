/* statusframe.c -- a window with its own sliders and a status bar (WF_STATUSBAR, 2026-12-31): the bar is the window's
 * last rows, its sliders above it, the sizer in it.  Its client area is what it was; the bar is under the sliders where
 * the AES has that ("in the frame"), else in the work area as ever ("in the work area").  AESW_INJECT may size it. */
#include <stdio.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *f, *memo, *bar, *v, *h;
static int step;

static void show(const char *what)
{
    int in = ax_top(bar) + ax_height(bar) > ax_client_height(f), cw = ax_client_width(f), ch = ax_client_height(f);
    printf("%s: %s; bar %s, %s; text %s\n", what, !ax_visible(bar) ? "no bar" : in ? "in the frame" : "in the work area",
           ax_left(bar) == 0 && ax_width(bar) >= cw ? "across" : "NOT across",
           ax_visible(bar) ? "shown" : "hidden",
           ax_left(memo) == 0 && ax_top(memo) == 0 && ax_width(memo) == cw &&
           ax_height(memo) == ch - (ax_visible(bar) ? ax_height(bar) : 0) ? "fills the rest" : "WRONG");
    fflush(stdout);
}

static void scrolled(AxControl *c, void *data)
{
    (void)data;
    printf("%s %d\n", c == v ? "down" : "right", ax_position(c));
    fflush(stdout);
}

static void sized(AxControl *c, void *data) { (void)c, (void)data; if (step) show("sized"); }

static void tick(AxControl *c, void *data)
{
    (void)data;
    switch (step++) {
    case 0: show("open"); ax_set_visible(bar, 0); break;
    case 1: show("bar hidden"); ax_set_visible(bar, 1); break;
    case 2: show("bar again"); ax_set_client_size(f, 420, 260); break;
    case 3: printf("client %d x %d\n", ax_client_width(f), ax_client_height(f)); show("larger"); ax_set_height(bar, 30); break;
    case 4: show("a higher bar"); ax_set_enabled(c, 0); break;
    }
}

int main(int argc, char **argv)
{
    ax_init(argc, argv);
    f = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(f, "Status bar");
    v = ax_form_scrollbar(f, AX_SBVERTICAL), h = ax_form_scrollbar(f, AX_SBHORIZONTAL);
    ax_set_client_size(f, 360, 220);
    bar = ax_create(AX_STATUSBAR, f, "StatusBar");
    ax_set_align(bar, AX_ALBOTTOM);
    ax_panels_add(bar, 120), ax_panels_add(bar, 60);
    ax_set_panel_text(bar, 0, "Line 1, column 1"), ax_set_panel_text(bar, 1, "UTF-8");
    memo = ax_create(AX_MEMO, f, "Memo");
    ax_set_align(memo, AX_ALCLIENT);
    ax_set_text(memo, "line 1\nline 2\nline 3");
    AxControl *b[2] = { v, h };
    for (int i = 0; i < 2; i++)
        if (b[i])
            ax_set_max(b[i], 100), ax_set_page_size(b[i], 25), ax_on_scroll(b[i], scrolled, NULL);
    ax_on_resize(f, sized, NULL);
    AxControl *t = ax_create(AX_TIMER, f, "Timer");
    ax_set_interval(t, 300);
    ax_on_timer(t, tick, NULL);
    printf("sliders: %s\n", v && h ? "the window's" : "none");
    ax_run();
    return 0;
}
