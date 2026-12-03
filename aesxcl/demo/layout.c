/* AESXCL A5: a grid layout as a .nform has it -- labels and fields in two columns (the second takes the extra width),
 * a framed group of radios, a row of buttons on the right in a layout of its own.  It prints where each control is at
 * the form's natural size and after the form grows (the tests read it). */
#include <stdio.h>
#include "aesxcl.h"

static AxControl *Form1;
static const char *names[] = { "NameL", "Name", "PassL", "Pass", "Group", "Small", "Large", "Buttons", "OK", "Cancel" };

static void dump(const char *when)
{
    printf("%s: client %dx%d\n", when, ax_client_width(Form1), ax_client_height(Form1));
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        AxControl *c = ax_find(Form1, names[i]);
        printf("  %s %d,%d %dx%d\n", names[i], ax_left(c), ax_top(c), ax_width(c), ax_height(c));
    }
}

static void Grow(AxControl *s, void *d)
{
    (void)d;
    ax_set_enabled(s, 0);
    dump("natural");
    ax_set_client_size(Form1, ax_client_width(Form1) + 100, ax_client_height(Form1) + 40);
    dump("grown");
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: a grid layout");
    ax_set_form_position(Form1, AX_POSCREENCENTER);

    AxControl *root = ax_create_layout(Form1, "Root", 2, 4, NULL);
    ax_set_align(root, AX_ALCLIENT);
    ax_layout_margins(root, 10, 10, 10, 10);
    ax_layout_col(root, 0, 0, 8, 0);
    ax_layout_col(root, 1, 0, 0, 1);         /* the fields' column takes the extra width */
    ax_layout_row(root, 0, 0, 6, 0);
    ax_layout_row(root, 1, 0, 6, 0);
    ax_layout_row(root, 2, 0, 8, 1);         /* the group takes the extra height */

    AxControl *c = ax_create(AX_LABEL, root, "NameL");
    ax_set_caption(c, "&Name:");
    ax_layout_put(root, c, 0, 0);
    c = ax_create(AX_EDIT, root, "Name");
    ax_set_text(c, "ada");
    ax_layout_put(root, c, 1, 0);
    c = ax_create(AX_LABEL, root, "PassL");
    ax_set_caption(c, "&Password:");
    ax_layout_put(root, c, 0, 1);
    c = ax_create(AX_EDIT, root, "Pass");
    ax_set_password_char(c, '*');
    ax_layout_put(root, c, 1, 1);
    ax_layout_cell(root, 1, 1, -1, -1, 160, 0);   /* a width of its own */

    AxControl *group = ax_create_layout(root, "Group", 1, 2, "Size");
    ax_layout_margins(group, 4, 8, 4, 8);
    c = ax_create(AX_RADIOBUTTON, group, "Small");
    ax_set_caption(c, "&Small");
    ax_set_checked(c, 1);
    ax_layout_put(group, c, 0, 0);
    c = ax_create(AX_RADIOBUTTON, group, "Large");
    ax_set_caption(c, "&Large");
    ax_layout_put(group, c, 0, 1);
    ax_layout_put(root, group, 1, 2);

    AxControl *buttons = ax_create_layout(root, "Buttons", 2, 1, NULL);
    ax_layout_col(buttons, 0, 0, 8, 0);
    c = ax_create(AX_BUTTON, buttons, "OK");
    ax_set_caption(c, "OK");
    ax_set_default(c, 1);
    ax_layout_put(buttons, c, 0, 0);
    c = ax_create(AX_BUTTON, buttons, "Cancel");
    ax_set_caption(c, "Cancel");
    ax_layout_put(buttons, c, 1, 0);
    ax_layout_put(root, buttons, 1, 3);
    ax_layout_cell(root, 1, 3, AX_LA_END, -1, 0, 0);   /* the buttons on the right */

    int w, h;
    ax_layout_natural(root, &w, &h);
    ax_set_client_size(Form1, w, h);
    AxControl *t = ax_create(AX_TIMER, Form1, "GrowTimer");
    ax_set_interval(t, 400);
    ax_on_timer(t, Grow, NULL);
    ax_run();
    ax_done();
    return 0;
}
