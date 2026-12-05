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

/* the layout's rules, whatever the fonts' sizes (the numbers above are a system's own) */
typedef struct { int cw, ch, x[10], y[10], w[10], h[10]; } Places;

static void places(Places *p)
{
    p->cw = ax_client_width(Form1), p->ch = ax_client_height(Form1);
    for (int i = 0; i < 10; i++) {
        AxControl *c = ax_find(Form1, names[i]);
        p->x[i] = ax_left(c), p->y[i] = ax_top(c), p->w[i] = ax_width(c), p->h[i] = ax_height(c);
    }
}

static void check(const char *what, int ok)
{
    printf("%s: %s\n", what, ok ? "ok" : "FAIL");
}

enum { NAMEL, NAME, PASSL, PASS, GROUP, SMALL, LARGE, BUTTONS, OK, CANCEL };

static void Grow(AxControl *s, void *d)
{
    (void)d;
    Places a, b;
    ax_set_enabled(s, 0);
    dump("natural");
    places(&a);
    ax_set_client_size(Form1, ax_client_width(Form1) + 100, ax_client_height(Form1) + 40);
    dump("grown");
    places(&b);
    check("margins", a.x[NAMEL] == 10 && a.y[NAME] == 10 && a.x[NAME] + a.w[NAME] + 10 == a.cw &&
                     a.y[BUTTONS] + a.h[BUTTONS] + 10 == a.ch);
    check("columns", a.x[NAME] == a.x[PASS] && a.x[NAME] == a.x[GROUP] && a.x[NAME] >= a.x[NAMEL] + a.w[NAMEL] + 8 &&
                     a.x[NAME] >= a.x[PASSL] + a.w[PASSL] + 8);
    check("expanding column", b.w[NAME] == a.w[NAME] + 100 && b.w[PASS] == a.w[PASS] + 100 &&
                              b.w[GROUP] == a.w[GROUP] + 100 && b.w[NAMEL] == a.w[NAMEL]);
    check("expanding row", b.h[GROUP] == a.h[GROUP] + 40 && b.y[BUTTONS] == a.y[BUTTONS] + 40 && b.y[NAME] == a.y[NAME]);
    check("buttons on the right", a.x[BUTTONS] + a.w[BUTTONS] == a.x[NAME] + a.w[NAME] &&
                                  b.x[BUTTONS] + b.w[BUTTONS] == b.x[NAME] + b.w[NAME] && b.w[BUTTONS] == a.w[BUTTONS]);
    check("nested row", a.x[OK] == 0 && a.x[CANCEL] == a.w[OK] + 8 && a.w[BUTTONS] == a.x[CANCEL] + a.w[CANCEL]);
    check("group", a.y[SMALL] > 0 && a.y[LARGE] > a.y[SMALL] + a.h[SMALL] - 1 && b.x[SMALL] == a.x[SMALL]);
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
