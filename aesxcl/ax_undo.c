/* ax_undo.c -- (A13) Undo of an edit field, a memo, a combo box: Ctrl+Z, TCustomEdit's Undo, CanUndo and ClearUndo
 *
 * As Windows' own fields: the last change the user made, letters typed one after the other (or deleted so) as one; it
 * undone is a change too: undone again, it is back.  Text the program sets leaves nothing to undo.  What is kept is
 * the part that changed, not the text. */

#include <stdlib.h>
#include <string.h>

#include "ax_int.h"

struct ax_undo {
    long at, len;                           /* what is there now, in bytes: what was typed, pasted */
    long nold;
    char *old;                              /* what was there instead */
    long total;                             /* the text's length: another one, and somebody else changed it */
    int undone;
};

static AxControl *g_of;                     /* the control whose user is about to change its text... */
static char *g_was;                         /* ...the text... */
static long g_from;                         /* ...and its selection's start */

static void forget(void)
{
    free(g_was);
    g_was = NULL, g_of = NULL;
}

void ax_undo_drop(AxControl *c)
{
    if (g_of == c)
        forget();
    if (c->undo) {
        free(c->undo->old);
        free(c->undo);
        c->undo = NULL;
    }
}

/* a key that only moves the cursor: nothing is kept for it */
static int moves(uint16_t key)
{
    switch (key & 0xFF ? 0 : key >> 8) {
    case 0x47: case 0x48: case 0x49: case 0x4B: case 0x4D: case 0x4F: case 0x50: case 0x51: case 0x73: case 0x74:
        return 1;
    }
    return 0;
}

int ax_undo_key(AxControl *c, uint16_t key, int ks)
{
    if ((ks & AX_SSCTRL) && !(ks & AX_SSALT) && ((key & 0xFF) == 26 || key == 0x2C00)) {
        ax_undo(c);
        return 1;
    }
    if (!moves(key))
        ax_undo_before(c);
    return 0;
}

void ax_undo_before(AxControl *c)
{
    short o;
    long e, at;
    OBJECT *t = ax_edit_object(c, &o);
    const char *s = ax_edit_chars(c);
    forget();
    if (!t || !s || c->read_only)
        return;
    size_t n = strlen(s) + 1;
    if ((g_was = malloc(n)) == NULL)
        return;
    memcpy(g_was, s, n);
    edit_x_get_select(t, o, &g_from, &e, &at);
    g_of = c;
}

#define INSIDE(ch)  (((unsigned char)(ch) & 0xC0) == 0x80)      /* not a character's first byte */

/* it has changed: what, and joined to the last change when it goes on from there */
void ax_undo_after(AxControl *c)
{
    short o;
    long b, e, at;
    OBJECT *t = ax_edit_object(c, &o);
    const char *now = ax_edit_chars(c), *was = g_was;
    if (g_of != c || !was || !t || !now) {
        ax_undo_drop(c);
        return;
    }
    long n0 = (long)strlen(was), n1 = (long)strlen(now), least = n0 < n1 ? n0 : n1, p = 0, s = 0;
    edit_x_get_select(t, o, &b, &e, &at);
    long to = g_from < b ? g_from : b;      /* (in "aaa" one more a is where the cursor was) */
    to = to < least ? to : least;
    while (p < to && was[p] == now[p])
        p++;
    while (p > 0 && (INSIDE(was[p]) || INSIDE(now[p])))
        p--;
    while (s < least - p && was[n0 - 1 - s] == now[n1 - 1 - s])
        s++;
    while (s > 0 && INSIDE(was[n0 - s]))
        s--;
    long gone = n0 - p - s, come = n1 - p - s;
    struct ax_undo *u = c->undo;
    int joins = u && !u->undone && u->total == n0;
    if (!gone && !come) {
        forget();
        return;
    }
    if (joins && !gone && u->len && p == u->at + u->len) {
        u->len += come, u->total = n1;
    } else if (joins && !come && !u->len && (p + gone == u->at || p == u->at)) {
        char *both = malloc((size_t)(u->nold + gone + 1));
        int before = p != u->at;            /* (Backspace; else Delete) */
        if (both) {
            memcpy(both + (before ? gone : 0), u->old, (size_t)u->nold);
            memcpy(both + (before ? 0 : u->nold), was + p, (size_t)gone);
            free(u->old);
            u->old = both, u->nold += gone, u->at = p, u->total = n1;
        } else {
            ax_undo_drop(c);
        }
    } else {
        char *old = malloc((size_t)gone + 1);
        if (!u)
            u = c->undo = calloc(1, sizeof(*u));
        if (old && u) {
            memcpy(old, was + p, (size_t)gone);
            free(u->old);
            u->old = old, u->nold = gone, u->at = p, u->len = come, u->total = n1, u->undone = 0;
        } else {
            free(old);
            ax_undo_drop(c);
        }
    }
    forget();
}

int ax_can_undo(const AxControl *c)
{
    if (AX_EDIT_OPS(c))
        return AX_EDIT_OPS(c)->edit((AxControl *)c, AXE_CANUNDO, 0);
    const char *s = c->undo && !c->read_only ? ax_edit_chars((AxControl *)c) : NULL;
    return s && (long)strlen(s) == c->undo->total;
}

void ax_clear_undo(AxControl *c)
{
    if (AX_EDIT_OPS(c))
        AX_EDIT_OPS(c)->edit(c, AXE_CLEARUNDO, 0);
    ax_undo_drop(c);
}

int ax_undo(AxControl *c)
{
    short o;
    if (AX_EDIT_OPS(c))
        return AX_EDIT_OPS(c)->edit(c, AXE_UNDO, 0);
    OBJECT *t = ax_can_undo(c) ? ax_edit_object(c, &o) : NULL;
    if (!t)
        return 0;
    struct ax_undo *u = c->undo;
    const char *s = ax_edit_chars(c);
    long n = u->total - u->len + u->nold;
    char *whole = malloc((size_t)n + 1), *now = malloc((size_t)u->len + 1);
    if (!whole || !now) {
        free(whole), free(now);
        return 0;
    }
    memcpy(now, s + u->at, (size_t)u->len);
    memcpy(whole, s, (size_t)u->at);
    memcpy(whole + u->at, u->old, (size_t)u->nold);
    strcpy(whole + u->at + u->nold, s + u->at + u->len);
    edit_x_set_text(t, o, whole);
    edit_x_select(t, o, u->at, u->at + u->nold);    /* (what is back is selected, as Windows does) */
    free(whole);
    free(u->old);
    long back = u->nold;
    u->old = now, u->nold = u->len, u->len = back, u->total = (long)strlen(ax_edit_chars(c)), u->undone = 1;
    ax_edit_seen(c);
    if (c->kind == AX_COMBOBOX)
        ax_combo_typed(c);
    ax_invalidate(c);
    ax_fire(c, EV_CHANGE);
    return 1;
}
