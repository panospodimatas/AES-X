/* AESXCL A3r: a GEM resource's dialog as an AESXCL form.
 *   rsc FILE.RSC [-list] [TREE [-menu MENUTREE] [-act CONTROL:ACTION[:VALUE]]... [-ai]]
 * -list: the resource's trees and the names file found.  TREE (a name or a number): that dialog shown modal, a
 * handler on each of its buttons by the editor's names ("click NAME (obj N)"); -menu: a menu tree as its main
 * menu; -act: what a user would do, by the editor's names (the AI view's ax_act), one every 150 ms; -ai: the form
 * as the AI view describes it.  At the end, how it closed and its controls' state.  The tests read what it prints. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form;
static const char *acts[32];
static int nacts, next_act, want_ai;

static void Clicked(AxControl *s, void *d)
{
    (void)d;
    printf("click %s (obj %d)\n", ax_name(s), ax_rsc_object(s));
}

static void hook(AxControl *c)
{
    for (int i = 0; i < ax_count(c); i++) {
        AxControl *k = ax_control(c, i);
        AxKind kd = ax_kind(k);
        if (kd == AX_BUTTON || kd == AX_CHECKBOX || kd == AX_RADIOBUTTON || kd == AX_MENUITEM)
            ax_on_click(k, Clicked, NULL);
        hook(k);
    }
}

static void state(AxControl *c)
{
    for (int i = 0; i < ax_count(c); i++) {
        AxControl *k = ax_control(c, i);
        switch (ax_kind(k)) {
        case AX_CHECKBOX:
        case AX_RADIOBUTTON:
            printf("state %s checked %d\n", ax_name(k), ax_checked(k));
            break;
        case AX_EDIT:
            printf("state %s text \"%s\" max %d\n", ax_name(k), ax_text(k), ax_max_length(k));
            break;
        default:
            break;
        }
        state(k);
    }
}

static void Act(AxControl *s, void *d)
{
    (void)d;
    if (want_ai == 1) {
        char *j = ax_describe(Form);
        printf("ai: %s\n", j);
        free(j);
        want_ai = 2;
    }
    if (next_act >= nacts) {
        ax_set_enabled(s, 0);
        return;
    }
    char one[256], *ctl = one, *act, *val;
    snprintf(one, sizeof(one), "%s", acts[next_act++]);
    act = strchr(one, ':');
    if (!act)
        return;
    *act++ = 0;
    val = strchr(act, ':');
    if (val)
        *val++ = 0;
    char path[300];
    snprintf(path, sizeof(path), "%s.%s", ax_name(Form), ctl);
    int r = ax_act(path, act, val);
    if (r)
        printf("act %s %s: %s\n", ctl, act, ax_act_error(r));
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc < 2 || ax_init(argc, argv))
        return 1;
    const char *file = argv[1], *tree = NULL, *menu = NULL;
    int list = 0;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "-list"))
            list = 1;
        else if (!strcmp(argv[i], "-ai"))
            want_ai = 1;
        else if (!strcmp(argv[i], "-menu") && i + 1 < argc)
            menu = argv[++i];
        else if (!strcmp(argv[i], "-act") && i + 1 < argc && nacts < 32)
            acts[nacts++] = argv[++i];
        else
            tree = argv[i];
    }
    if (!ax_rsc_load(file)) {
        printf("rsc: %s not read\n", file);
        return 1;
    }
    const char *nf = ax_rsc_names_file(), *slash = strrchr(nf, '\\');
    if (strrchr(nf, '/') > slash)
        slash = strrchr(nf, '/');           /* (GemX's paths) */
    printf("rsc: %d trees, names from %s\n", ax_rsc_tree_count(), *nf ? (slash ? slash + 1 : nf) : "(none)");
    static const char *kinds[] = { "unknown", "free", "menu", "dialog", "alert", "string", "image" };
    if (list)
        for (int i = 0; i < ax_rsc_tree_count(); i++)
            printf("tree %d %s %s\n", i, *ax_rsc_tree_name(i) ? ax_rsc_tree_name(i) : "-", kinds[ax_rsc_tree_type(i)]);
    if (!tree) {
        ax_done();
        return 0;
    }
    int ti = ax_rsc_tree_index(tree);
    Form = ti >= 0 ? ax_form_from_rsc(ti) : NULL;
    if (!Form) {
        printf("rsc: no tree %s\n", tree);
        return 1;
    }
    if (menu && ax_rsc_tree_index(menu) >= 0)
        ax_menu_from_rsc(Form, ax_rsc_tree_index(menu));
    hook(Form);
    AxControl *t = ax_create(AX_TIMER, Form, "ActTimer");
    ax_set_interval(t, 150);
    ax_on_timer(t, Act, NULL);
    int mr = ax_show_modal(Form);
    int ex = ax_rsc_exit_object(Form);
    AxControl *eb = ex >= 0 ? ax_rsc_control(Form, ex) : NULL;
    printf("closed: modal result %d, exit object %d %s\n", mr, ex, eb ? ax_name(eb) : "-");
    state(Form);
    ax_done();
    return 0;
}
