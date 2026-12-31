/* AESXCL (A2): menu_popup as the system's own pop-up menu (the user, 2026-12-03: menus are each OS's
 * native ones).  build.ps1 puts this into libaes's menu.c, before aes_menu_popup, which asks it first.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The box's items (and the submenus menu_attach gave them) are flattened into a list the shell turns into
 * its own menu: kind 0 an item, 1 an item whose submenu follows, 2 the end of a submenu.  The shell answers
 * the list's index of the item chosen, -1 none, -2 no native menus here (the AES draws it, as before). */

struct aesw_mitem {
    const char *text;
    short state, kind;
};

int aesw_menu_popup(const struct aesw_mitem *items, int n, short x, short y);

#define NPOP 512
static struct aesw_mitem pop_items[NPOP];
static OBJECT *pop_tree[NPOP];
static short pop_box[NPOP], pop_obj[NPOP];
static int pop_n;

/* the object of the list's item K, for the shell's aesw_menu_more (Windows); -1 none */
int aesw_popup_obj(int k)
{
    return k >= 0 && k < pop_n && pop_items[k].kind != 2 ? pop_obj[k] : -1;
}

static void pop_add(OBJECT *t, short box, int depth)
{
    for (short o = ob_head(t, box); o != NIL && o != box && pop_n < NPOP - 2; o = ob_next(t, o)) {
        if (ob_flags(t, o) & OF_HIDETREE)
            continue;
        unsigned type = ob_type(t, o) & 0xFF;
        const char *s = type == G_STRING || type == G_BUTTON || type == G_TITLE ? ob_spec(t, o).free_string : NULL;
        if (s && s[0] == '\x01')
            s++;                            /* a menu item's mark (D130) */
        struct attached *a = depth < 4 ? find(t, o) : NULL;
        int k = pop_n++;
        pop_items[k].text = s ? s : "";
        pop_items[k].state = (short)ob_state(t, o);
        pop_items[k].kind = a ? 1 : 0;
        pop_tree[k] = t, pop_box[k] = box, pop_obj[k] = o;
        if (a) {
            pop_add(a->m.mn_tree, a->m.mn_menu, depth + 1);
            pop_items[pop_n].text = "", pop_items[pop_n].state = 0, pop_items[pop_n].kind = 2;
            pop_n++;
        }
    }
}

/* 1 chosen, 0 none, -1 not native */
static int native_popup(MENU *in, short x, short y, MENU *out)
{
    pop_n = 0;
    pop_add(in->mn_tree, in->mn_menu, 0);
    int r = aesw_menu_popup(pop_items, pop_n, x, y);
    if (r == -2)
        return -1;
    if (r < 0 || r >= pop_n || pop_items[r].kind != 0)
        return 0;
    short mx, my, mb, ks;
    graf_mkstate(&mx, &my, &mb, &ks);
    out->mn_tree = pop_tree[r], out->mn_menu = pop_box[r], out->mn_item = pop_obj[r];
    out->mn_scroll = 0, out->mn_keystate = ks;
    return 1;
}

