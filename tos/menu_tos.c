/* What Atari's AES gained after TOS 1.04, on the TOS that has it not (A12).
 * An AES asked for a call it does not know stops the program with an alert, "Illegal AES function call" (EmuTOS lets
 * it pass), so each newer one is asked for by the AES's version (global[0]) first:
 *   objc_sysvar                         3.40 (Falcon, TT 3.06's is 3.20: not there)
 *   menu_popup, menu_attach             3.30: before, a pop-up and a bar's submenus are drawn and followed here
 *   graf_mouse's M_SAVE and M_RESTORE   4.00: before, the pointer's last form is kept here (one program at a time)
 *   scrp_clear                          no Atari's: the scrap's files are the caller's to remove
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "aes.h"
#include "aes_int.h"

extern int __mint;                          /* (MiNTLib's: 0 without FreeMiNT) */

static int aes_has(short version)
{
    return aes_global[0] >= version;
}

short tos_objc_sysvar(short mode, short which, short in1, short in2, short *out1, short *out2)
{
    if (!aes_has(0x0340)) {
        *out1 = *out2 = 0;
        return 0;
    }
    return mt_objc_sysvar(mode, which, in1, in2, out1, out2, aes_global);
}

short tos_scrp_clear(void)
{
    return 0;
}

short tos_graf_mouse(short form, const MFORM *mf)
{
    static short last = ARROW, kept = ARROW;
    static const MFORM *last_mf, *kept_mf;
    if (__mint || aes_has(0x0400))
        return mt_graf_mouse(form, mf, aes_global);
    if (form == M_SAVE) {
        kept = last, kept_mf = last_mf;
        return 1;
    }
    if (form == M_RESTORE)
        form = kept, mf = kept_mf;
    if (form != M_OFF && form != M_ON)
        last = form, last_mf = mf;
    return mt_graf_mouse(form, mf, aes_global);
}

/* ---- submenus: whose they are ------------------------------------------------------------------------------- */

static struct sub { OBJECT *tree; short item; MENU menu; } *g_sub;
static int g_nsub, g_subroom;

static struct sub *sub_of(const OBJECT *tree, short item)
{
    for (int i = 0; i < g_nsub; i++)
        if (g_sub[i].tree == tree && g_sub[i].item == item)
            return &g_sub[i];
    return NULL;
}

short tos_menu_attach(short mode, OBJECT *tree, short item, MENU *menu)
{
    if (aes_has(0x0330))
        return mt_menu_attach(mode, tree, item, menu, aes_global);
    struct sub *s = sub_of(tree, item);
    if (mode == ME_INQUIRE) {
        if (s && menu)
            *menu = s->menu;
        return s != NULL;
    }
    if (mode == ME_REMOVE || !menu) {
        if (!s)
            return 0;
        *s = g_sub[--g_nsub];
        return 1;
    }
    if (!s) {
        if (g_nsub == g_subroom) {
            struct sub *more = realloc(g_sub, (size_t)(g_subroom + 16) * sizeof(*more));
            if (!more)
                return 0;
            g_sub = more, g_subroom += 16;
        }
        s = &g_sub[g_nsub++];
        s->tree = tree, s->item = item;
    }
    s->menu = *menu;
    return 1;
}

/* ---- a pop-up ----------------------------------------------------------------------------------------------- */

enum { EDGE = 2, LEVELS = 6 };              /* (the box's border, outside it) */
struct level {
    OBJECT *t;
    short box, was_x, was_y;                /* the box, and where its tree had it */
    short x, y, w, h;                       /* what is seen of it */
    short hit;                              /* its item under the pointer, NIL none */
    struct tos_kept kept;
};

static short clampi(int v, int lo, int hi)
{
    return (short)(v > hi && hi >= lo ? hi : v < lo ? lo : v);
}

static void draw(struct level *l)
{
    tos_objc_draw(l->t, l->box, 8, (short)(l->x - EDGE), (short)(l->y - EDGE), (short)(l->w + 2 * EDGE),
                  (short)(l->h + 2 * EDGE));
}

/* MENU's box open with its start item at x, y (or its box there: a submenu), on the desktop */
static int open_box(struct level *l, const MENU *m, int x, int y)
{
    short dx, dy, dw, dh, bx, by, fx, fy;
    memset(l, 0, sizeof(*l));
    l->t = m->mn_tree, l->box = m->mn_menu, l->hit = NIL;
    OBJECT *b = &l->t[l->box];
    if (b->ob_head == NIL)
        return 0;
    wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
    l->was_x = b->ob_x, l->was_y = b->ob_y;
    objc_offset(l->t, l->box, &bx, &by);
    objc_offset(l->t, m->mn_item > 0 ? m->mn_item : b->ob_head, &fx, &fy);
    short nx = clampi(x - (fx - bx), dx + EDGE, dx + dw - EDGE - b->ob_width);
    short ny = clampi(y - (fy - by), dy + EDGE, dy + dh - EDGE - b->ob_height);
    b->ob_x += nx - bx, b->ob_y += ny - by;
    l->x = nx, l->y = ny, l->w = b->ob_width;
    l->h = b->ob_height < dy + dh - EDGE - ny ? b->ob_height : (short)(dy + dh - EDGE - ny);
    tos_keep(&l->kept, (short)(nx - EDGE), (short)(ny - EDGE), (short)(l->w + 2 * EDGE), (short)(l->h + 2 * EDGE));
    draw(l);
    return 1;
}

static void close_box(struct level *l)
{
    if (l->hit != NIL)
        l->t[l->hit].ob_state &= ~OS_SELECTED;
    tos_keep_back(&l->kept);
    l->t[l->box].ob_x = l->was_x, l->t[l->box].ob_y = l->was_y;
}

static int in_box(const struct level *l, short x, short y)
{
    return x >= l->x && y >= l->y && x < l->x + l->w && y < l->y + l->h;
}

static int can_have(const OBJECT *o)
{
    return !(o->ob_state & OS_DISABLED) && !(o->ob_flags & OF_HIDETREE);
}

static short item_at(const struct level *l, short x, short y)
{
    if (!in_box(l, x, y))
        return NIL;
    const OBJECT *b = &l->t[l->box];
    short bx, by;
    objc_offset(l->t, l->box, &bx, &by);
    for (short o = b->ob_head; o != NIL && o != l->box; o = l->t[o].ob_next) {
        const OBJECT *i = &l->t[o];
        if (x >= bx + i->ob_x && y >= by + i->ob_y && x < bx + i->ob_x + i->ob_width &&
            y < by + i->ob_y + i->ob_height)
            return can_have(i) ? o : NIL;
    }
    return NIL;
}

static void light(struct level *l, short item)
{
    if (item == l->hit)
        return;
    short on[2] = { l->hit, item };
    l->hit = item;
    for (int k = 0; k < 2; k++)
        if (on[k] != NIL)
            tos_objc_change(l->t, on[k], 0, l->x, l->y, l->w, l->h,
                            (short)(k ? l->t[on[k]].ob_state | OS_SELECTED : l->t[on[k]].ob_state & ~OS_SELECTED), 1);
}

/* the next item that can be had, down (1) or up (-1) from HIT, round */
static short step_item(const struct level *l, int dir)
{
    short first = NIL, last = NIL, before = NIL, after = NIL;
    int past = 0;
    for (short o = l->t[l->box].ob_head; o != NIL && o != l->box; o = l->t[o].ob_next) {
        if (o == l->hit) {
            past = 1;
            continue;
        }
        if (!can_have(&l->t[o]))
            continue;
        if (first == NIL)
            first = o;
        last = o;
        if (!past)
            before = o;
        else if (after == NIL)
            after = o;
    }
    return dir > 0 ? (past && after != NIL ? after : first) : (past && before != NIL ? before : last);
}

/* a box taller than the screen: the pointer at its first or last line moves it on, an item at a time */
static void roll(struct level *l, short y)
{
    OBJECT *b = &l->t[l->box];
    short bx, by, ih = l->t[b->ob_head].ob_height;
    if (b->ob_height <= l->h || ih <= 0)
        return;
    objc_offset(l->t, l->box, &bx, &by);
    int up = y < l->y + ih / 2 && by < l->y, down = y >= l->y + l->h - ih / 2 && by + b->ob_height > l->y + l->h;
    if (!up && !down)
        return;
    light(l, NIL);
    b->ob_y += up ? ih : -ih;
    draw(l);
}

/* the menu followed: the item chosen in *CHOSEN, or 0 */
static short follow(const MENU *m, int x, int y, MENU *chosen)
{
    struct level at[LEVELS];
    int n = 0, done = 0, pick;
    short px, py, mb, ks, ox, oy, msg[8], key, clicks, r, item = NIL;
    tos_graf_mkstate(&px, &py, &mb, &ks);
    ox = px, oy = py;
    int down = mb & 1, first = down;        /* (the press that opened it: its release chooses only after a move) */
    long held = 0;
    wind_update(BEG_UPDATE);
    wind_update(BEG_MCTRL);
    if (open_box(&at[0], m, x, y))
        n = 1;
    while (n && !done) {
        struct level *top = &at[n - 1];
        r = tos_evnt_multi(MU_BUTTON | MU_KEYBD | MU_TIMER, 1, 1, (short)!down, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg, 25,
                           &px, &py, &mb, &ks, &key, &clicks);
        held++;
        pick = tos_inject_pick();
        if (pick != -1) {                   /* (a test's: the N-th item of the first box, or the script's end) */
            short o = at[0].t[at[0].box].ob_head;
            for (int i = 0; i < pick && o != NIL && o != at[0].box; i++)
                o = at[0].t[o].ob_next;
            if (pick >= 0 && o != NIL && o != at[0].box)
                item = o, top = &at[0];
            goto end;
        }
        if (r & MU_KEYBD) {
            unsigned char scan = (unsigned char)((unsigned short)key >> 8), c = (unsigned char)key;
            struct sub *s = top->hit != NIL ? sub_of(top->t, top->hit) : NULL;
            if (c == 27) {
                break;
            } else if (scan == 0x48 || scan == 0x50) {
                light(top, step_item(top, scan == 0x50 ? 1 : -1));
            } else if (scan == 0x4B && n > 1) {
                close_box(&at[--n]);
            } else if ((scan == 0x4D || c == 13) && s && n < LEVELS) {
                short sx, sy;
                objc_offset(top->t, top->hit, &sx, &sy);
                if (open_box(&at[n], &s->menu, sx + top->t[top->hit].ob_width, sy)) {
                    n++;
                    light(&at[n - 1], step_item(&at[n - 1], 1));
                }
            } else if (c == 13 && top->hit != NIL && !s) {
                item = top->hit;
                break;
            }
            ox = px, oy = py;               /* (the keyboard's item stays till the mouse moves) */
            continue;
        }
        int k = n - 1;
        while (k >= 0 && !in_box(&at[k], px, py))
            k--;
        int moved = abs(px - ox) > 3 || abs(py - oy) > 3;
        if (moved)
            ox = oy = -100;
        if (k >= 0 && (moved || !first)) {
            short hit = item_at(&at[k], px, py);
            if (hit != at[k].hit) {
                while (n > k + 1)
                    close_box(&at[--n]);
                light(&at[k], hit);
                struct sub *s = hit != NIL ? sub_of(at[k].t, hit) : NULL;
                short sx, sy;
                if (s && n < LEVELS) {
                    objc_offset(at[k].t, hit, &sx, &sy);
                    if (open_box(&at[n], &s->menu, sx + at[k].t[hit].ob_width, sy))
                        n++;
                }
            }
            roll(&at[k], py);
        }
        int now = r & MU_BUTTON ? !down : down;
        if (now && !down && k < 0) {
            done = 1;                       /* (a press beside it) */
        } else if (!now && down) {
            short hit = k >= 0 ? item_at(&at[k], px, py) : NIL;
            if (hit != NIL && !sub_of(at[k].t, hit) && !(first && !moved && ox != -100 && held < 16)) {
                item = hit, top = &at[k];
                goto end;
            }
            if (k < 0 && !first)
                done = 1;
            first = 0;
        }
        down = now;
        continue;
    end:
        if (item != NIL)
            *chosen = (MENU){ top->t, top->box, item, 0, ks };
        done = 2;
    }
    if (item != NIL && done != 2)           /* (by Return) */
        *chosen = (MENU){ at[n - 1].t, at[n - 1].box, item, 0, ks };
    while (n)
        close_box(&at[--n]);
    while (done == 1 && down)               /* (the press beside it: its release eaten too) */
        if (tos_evnt_multi(MU_BUTTON | MU_TIMER, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg, 1000, &px, &py, &mb, &ks,
                           &key, &clicks))
            down = 0;
    wind_update(END_MCTRL);
    wind_update(END_UPDATE);
    return item != NIL;
}

int tos_menu_own(void)
{
    return !aes_has(0x0330);
}

short tos_menu_follow(MENU *m, short x, short y, MENU *chosen)
{
    return follow(m, x, y, chosen);
}

/* the bar's MN_SELECTED for an item with a submenu, which this AES knows nothing of: the submenu opened beside it, the
 * item chosen there told instead; 0 none was (the bar's title put back) */
int tos_menu_told(OBJECT *bar, short *msg)
{
    struct sub *s = bar && tos_menu_own() ? sub_of(bar, msg[4]) : NULL;
    if (!s)
        return 1;
    short x, y;
    MENU got;
    objc_offset(bar, msg[4], &x, &y);
    if (follow(&s->menu, x + 16, y, &got) && got.mn_tree == bar) {
        msg[4] = got.mn_item;
        *(OBJECT **)&msg[5] = bar;
        msg[7] = got.mn_menu;
        return 1;
    }
    mt_menu_tnormal(bar, msg[3], 1, aes_global);
    return 0;
}
