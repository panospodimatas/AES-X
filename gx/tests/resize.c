/* OnResize of panels (and a form's): once as the form opens, then for each size, however it comes -- the program's,
 * Align's as the form or a neighbour is sized, Anchors', a handler's own; none for a size that stays.
 * With -user the sizes are the user's (a test script's: AESW_INJECT): the window's border and a splitter dragged.
 *   gx\sdktest.ps1 builds it with aesxcl-cc and compares what it prints with resize.out, resize-user.out.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include "aesxcl.h"

static AxControl *Form1, *Left1, *Rest, *Inner, *Late, *Drop, *Edit1;
static int busy;

static void Sized(AxControl *c, void *data)
{
    int form = c == Form1;                  /* (its client area: its frame is the system's) */
    printf("  %s %d x %d\n", (const char *)data, form ? ax_client_width(c) : ax_width(c), form ? ax_client_height(c) : ax_height(c));
}

static void RestSized(AxControl *c, void *data)
{
    Sized(c, data);
    if (!busy) {                            /* a handler that places a child by hand: the child's comes too */
        busy = 1;
        ax_set_bounds(Inner, 5, 5, ax_width(c) - 10, 20);
        busy = 0;
    }
}

static void DropSized(AxControl *c, void *data)
{
    printf("  drop\n");
    ax_free(c);
    (void)data;
}

static AxControl *panel(AxControl *parent, const char *name, int align, int l, int t, int w, int h)
{
    AxControl *p = ax_create(AX_PANEL, parent, name);
    ax_set_bounds(p, l, t, w, h);
    ax_set_align(p, align);
    return p;
}

static void Moved(AxControl *c, void *data)
{
    printf("splitter moved\n");
    (void)c, (void)data;
}

static void Shown(AxControl *c, void *data)
{
    printf("show\n");
    (void)c, (void)data;
}

int main(int argc, char **argv)
{
    ax_init(argc, argv);
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_client_size(Form1, 300, 200);
    Left1 = panel(Form1, "Left1", AX_ALLEFT, 0, 0, 80, 200);
    Rest = panel(Form1, "Rest", AX_ALCLIENT, 0, 0, 10, 10);
    Inner = panel(Rest, "Inner", AX_ALNONE, 0, 0, 30, 20);
    ax_on_resize(Left1, Sized, "Left1");
    ax_on_resize(Rest, RestSized, "Rest");
    ax_on_resize(Inner, Sized, "Inner");
    ax_on_resize(Form1, Sized, "Form1");
    ax_on_show(Form1, Shown, NULL);
    if (argc > 1) {
        AxControl *s = ax_create(AX_SPLITTER, Form1, "Splitter1");
        ax_set_left(s, 81);
        ax_set_align(s, AX_ALLEFT);
        ax_on_moved(s, Moved, NULL);
        ax_run();
        ax_done();
        return 0;
    }
    ax_set_width(Left1, 90);                /* not open: nothing yet */
    printf("open\n");
    ax_show(Form1);
    printf("Left1 100\n");
    ax_set_width(Left1, 100);
    printf("Left1 100 again, a caption\n");
    ax_set_width(Left1, 100);
    ax_set_caption(Rest, "Rest");
    printf("moved only\n");
    ax_set_left(Inner, 9);
    printf("the form's client 340 x 220\n");
    ax_set_client_size(Form1, 340, 220);
    printf("hidden: the rest wider\n");
    ax_set_visible(Left1, 0);
    printf("made while open, anchored; an edit\n");
    Late = panel(Rest, "Late", AX_ALNONE, 10, 40, 200, 20);
    ax_set_anchors(Late, AX_AKLEFT | AX_AKTOP | AX_AKRIGHT);
    ax_on_resize(Late, Sized, "Late");
    Edit1 = ax_create(AX_EDIT, Form1, "Edit1");
    ax_on_resize(Edit1, Sized, "Edit1");
    ax_set_width(Edit1, 77);
    ax_set_visible(Left1, 1);
    printf("one that frees itself\n");
    Drop = panel(Form1, "Drop", AX_ALNONE, 0, 0, 10, 10);
    ax_on_resize(Drop, DropSized, NULL);
    ax_set_width(Drop, 20);
    printf("none\n");
    ax_on_resize(Left1, NULL, NULL);
    ax_set_width(Left1, 60);
    ax_hide(Form1);
    printf("closed\n");
    ax_set_width(Left1, 70);
    ax_done();
    return 0;
}
