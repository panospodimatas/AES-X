/* AESXCL: TMemo -- the AES's editor object (G_EDIT, many lines) in a tree of its own, drawn inside the memo's
 * own drawing (a list's frame, a scroll bar) and given the keys while the memo has the focus.  Lines are the
 * text's lines.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"

struct memodata {
    OBJECT pt[1];
    int ready, ss, want_tabs, want_returns, sb_drag, sb_on;
    int mode_set, h_set;                    /* (A10 W7) the mode and height the editor was given last, -1 none */
    long maxlen_set;
    struct ax_sb sb;
    char *line;
};

static struct memodata *md(const AxControl *c)
{
    return c && c->kind == AX_MEMO ? c->ud : NULL;
}

static void memo_init(AxControl *c)
{
    struct memodata *d = calloc(1, sizeof(*d));
    d->want_returns = 1;
    d->sb.vert = 1, d->sb.small = 1;
    d->mode_set = d->h_set = -1;
    c->ud = d;
    c->tab_stop = 1, c->word_wrap = 1;
    c->width = 185, c->height = 89;
    c->ebuf = calloc(1, AX_MEMO_ROOM);
    c->xe = edit_create();
}

static void memo_fini(AxControl *c)
{
    struct memodata *d = c->ud;
    if (d) {
        free(d->line);
        free(d);
    }
    /* (c->xe and c->ebuf are freed with the control) */
}

/* the editor object's tree, at the memo's inside on the screen */
static void place(AxControl *c, struct memodata *d)
{
    if (!d->ready) {
        memset(d->pt, 0, sizeof(d->pt));
        d->pt[0].ob_next = d->pt[0].ob_head = d->pt[0].ob_tail = NIL;
        d->pt[0].ob_type = G_EDIT;
        d->pt[0].ob_flags = OF_LASTOB;
        d->pt[0].ob_spec.indirect = c->xe;
        edit_set_buf(d->pt, 0, c->ebuf, AX_MEMO_ROOM);
        ax_edit_font(d->pt, 0, c);
        edit_x_set_text(d->pt, 0, NULL);
        edit_x_select(d->pt, 0, 0, 0);
        c->changes = edit_x_changes(d->pt, 0);
        d->ready = 1;
        if (c->want_sel || c->want_len)
            ax_sel_apply(c, d->pt, 0);
    } else
        ax_edit_font(d->pt, 0, c);          /* (A6b: its Font, Color as they are now) */
    edit_x_hint(d->pt, 0, c->hint_text);    /* (A6b: TextHint) */
    short ax, ay;
    ax_abs_xy(c, &ax, &ay);
    d->sb_on = d->ss == AX_SSVERTICAL || d->ss == AX_SSBOTH;
    short sw = d->sb_on ? ax_sb_size() : 0;
    d->pt[0].ob_x = (short)(ax + 2), d->pt[0].ob_y = (short)(ay + 2);
    d->pt[0].ob_width = (short)(c->width - 4 - sw), d->pt[0].ob_height = (short)(c->height - 4);
    short mode = 0;
    if (c->read_only)
        mode |= EDIT_X_READONLY;
    if (!ax_effectively_enabled(c))
        mode |= EDIT_X_DISABLED;
    /* (A10 W7) only when the mode or the height changes: edit_x_mode brings the cursor into view, which undid the
     * wheel's and the scroll bar's scrolling at the next painting */
    if (mode != d->mode_set || c->max_length != d->maxlen_set || d->pt[0].ob_height != d->h_set) {
        edit_x_mode(d->pt, 0, mode, 0, c->max_length);
        d->mode_set = mode, d->maxlen_set = c->max_length, d->h_set = d->pt[0].ob_height;
    }
    if (d->sb_on) {
        long lines = 0, first = 0;
        short shown = 0;
        edit_get_scrollinfo(d->pt, 0, &lines, &first, &shown, NULL, NULL, NULL, NULL);
        d->sb.x = (short)(c->width - 2 - sw), d->sb.y = 2, d->sb.w = sw, d->sb.h = (short)(c->height - 4);
        d->sb.disabled = !ax_effectively_enabled(c);
        d->sb.hover = ax_is_hot(c);
        ax_sb_set(&d->sb, 0, (int)lines - 1, shown, (int)first);
        d->sb.large = shown > 1 ? shown - 1 : 1;
    }
}

static void memo_draw(AxControl *c, short x, short y, short w, short h)
{
    struct memodata *d = c->ud;
    int st = (ax_has_keys(c) ? AXS_FOCUSED : 0) | (ax_effectively_enabled(c) ? 0 : AXS_DISABLED);
    if (ax_more(c, AM_BORDER))              /* (A13: BorderStyle) */
        ax_part(AXP_FIELD, st, x, y, w, h);
    else
        ax_fill(x, y, w, h, ax_pen(TC_WINDOW));
    place(c, d);
    short cx, cy, cw, ch;
    aes_objc_clip(&cx, &cy, &cw, &ch);
    objc_draw(d->pt, 0, 0, cx, cy, cw, ch);
    if (d->sb_on)
        ax_sb_draw(&d->sb, x, y);
}

/* the editor shows from the scroll bar's line */
static void follow_sb(AxControl *c, struct memodata *d)
{
    long lines = 0, first = 0;
    short shown = 0;
    edit_get_scrollinfo(d->pt, 0, &lines, &first, &shown, NULL, NULL, NULL, NULL);
    if (d->sb.pos != first)
        edit_scroll(d->pt, 0, 0, d->sb.pos - first, 0);
    ax_invalidate(c);
}

static void memo_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    struct memodata *d = c->ud;
    if (ax_nat_pointed(c, ev == AXM_UP))
        return;                             /* (Windows's own control: it selects) */
    place(c, d);
    if (ev == AXM_DOWN && d->sb_on && ax_sb_hit(&d->sb, x, y))
        d->sb_drag = 1;
    if (d->sb_drag) {
        if (ax_sb_mouse(&d->sb, ev, x, y) || ev == AXM_DOWN || ev == AXM_UP)
            follow_sb(c, d);
        if (ev == AXM_UP)
            d->sb_drag = 0;
        return;
    }
    if (ev == AXM_UP)
        return;
    short ax, ay;
    ax_abs_xy(c, &ax, &ay);
    edit_x_point(d->pt, 0, c->form->f->whandle, (short)(ax + x), (short)(ay + y),
                 (short)(ev == AXM_HOLD || (ks & AX_SSSHIFT)), (short)(ev == AXM_DOWN && clicks >= 2));
    ax_nat_push(c);
    if (d->sb_on)
        ax_invalidate(c);                   /* (the scroll bar follows a drag past the edge) */
}

static int memo_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)ch;
    struct memodata *d = c->ud;
    int scan = key >> 8;
    if (scan == 0x0F && (!d->want_tabs || (ks & AX_SSCTRL)))
        return 0;                           /* Tab: the next control */
    if ((scan == 0x1C || scan == 0x72) && !d->want_returns && !(ks & AX_SSCTRL))
        return 0;                           /* Return: the default button (Ctrl+Return a new line) */
    if (scan == 0x01)
        return 0;
    place(c, d);
    if (ax_nat_nav(c, key, ks) || ax_undo_key(c, key, ks))
        return 1;
    EVNT ev;
    memset(&ev, 0, sizeof(ev));
    ev.mwhich = MU_KEYBD, ev.key = (short)key, ev.kstate = (short)ks;
    if ((scan == 0x1C || scan == 0x72) && (ks & AX_SSCTRL))
        ev.kstate = (short)(ks & ~AX_SSCTRL);
    long err = 0;
    int took = edit_evnt(d->pt, 0, c->form->f->whandle, &ev, &err);
    if (!took)
        return 0;
    long n = edit_x_changes(d->pt, 0);
    if (n != c->changes) {
        c->changes = n;
        ax_case_fix(c);
        ax_undo_after(c);
        ax_nat_push(c);
        ax_fire(c, EV_CHANGE);
    } else
        ax_nat_push(c);
    if (d->sb_on)
        ax_invalidate(c);
    return 1;
}

static void memo_wheel(AxControl *c, int lines, int ks)
{
    (void)ks;
    struct memodata *d = c->ud;
    if (ax_nat_scroll(c, lines))
        return;
    place(c, d);
    edit_scroll(d->pt, 0, 0, lines, 0);
    ax_invalidate(c);
}

static void memo_focus(AxControl *c, int on)
{
    struct memodata *d = c->ud;
    place(c, d);
    if (on)
        edit_open(d->pt, 0);
    else
        edit_close(d->pt, 0);
    ax_invalidate(c);
}

const struct ax_class ax_memo_class = { memo_init, memo_fini, memo_draw, memo_mouse, memo_key, memo_wheel,
                                        memo_focus, 1 };

/* its editor's tree (object 0), once it has one: the selection calls (ax_core.c) */
OBJECT *ax_memo_tree(AxControl *c)
{
    struct memodata *d = md(c);
    return d && d->ready ? d->pt : NULL;
}

/* ---- its text and Lines ---------------------------------------------------------------------------------- */

void ax_memo_set_text(AxControl *c, const char *s)
{
    struct memodata *d = md(c);
    if (!d)
        return;
    c->want_sel = c->want_len = 0;
    ax_undo_drop(c);
    if (d->ready) {
        edit_x_set_text(d->pt, 0, s ? s : "");
        c->changes = edit_x_changes(d->pt, 0);
    } else {
        size_t n = s ? strlen(s) : 0;
        if (n >= AX_MEMO_ROOM)
            n = AX_MEMO_ROOM - 1;
        memcpy(c->ebuf, s ? s : "", n);
        c->ebuf[n] = 0;
    }
    /* CR LF as LF: the editor's lines end with LF */
    char *w = c->ebuf;
    for (const char *r = c->ebuf; *r; r++)
        if (*r != '\r')
            *w++ = *r;
    *w = 0;
    if (d->ready) {
        edit_x_set_text(d->pt, 0, NULL);
        edit_x_select(d->pt, 0, 0, 0);     /* the VCL's: the text shown from its start */
    }
    ax_invalidate(c);
    ax_fire(c, EV_CHANGE);
}

/* text added at the end, the cursor after it and shown (a transcript's way); no OnChange */
void ax_append_text(AxControl *c, const char *s)
{
    struct memodata *d = md(c);
    if (!s || !*s)
        return;
    if (!d) {                               /* an edit field: its text and s */
        if (c->kind == AX_EDIT) {
            size_t n = strlen(c->ebuf), k = strlen(s);
            char *t = malloc(n + k + 1);
            memcpy(t, c->ebuf, n), memcpy(t + n, s, k + 1);
            ax_set_text(c, t);
            free(t);
        }
        return;
    }
    ax_undo_drop(c);
    size_t n = strlen(c->ebuf), k = strlen(s);
    if (n + k >= AX_MEMO_ROOM) {            /* full: the oldest lines go */
        size_t drop = n + k - AX_MEMO_ROOM + AX_MEMO_ROOM / 4;
        char *nl = drop < n ? strchr(c->ebuf + drop, '\n') : NULL;
        size_t from = nl ? (size_t)(nl + 1 - c->ebuf) : n;
        memmove(c->ebuf, c->ebuf + from, n - from + 1);
        n -= from;
        if (k >= AX_MEMO_ROOM)
            s += k - (AX_MEMO_ROOM - 1), k = AX_MEMO_ROOM - 1;
    }
    char *w = c->ebuf + n;
    for (; *s; s++)                         /* (CR LF as LF) */
        if (*s != '\r')
            *w++ = *s;
    *w = 0;
    if (d->ready) {
        edit_x_set_text(d->pt, 0, NULL);    /* the cursor at the end, shown */
        c->changes = edit_x_changes(d->pt, 0);
    }
    ax_invalidate(c);
}

int ax_memo_add(AxControl *c, const char *s)
{
    if (!md(c))
        return -1;
    int at = ax_memo_line_count(c);
    size_t n = strlen(c->ebuf), k = strlen(s ? s : "");
    char *t = malloc(k + 3), *p = t;
    if (n && c->ebuf[n - 1] != '\n')
        *p++ = '\n';
    memcpy(p, s ? s : "", k), p += k;
    if (!k)                                 /* (an empty last line: its end alone says it is there) */
        *p++ = '\n';
    *p = 0;
    ax_append_text(c, t);
    free(t);
    ax_fire(c, EV_CHANGE);
    return at;
}

int ax_memo_line_count(AxControl *c)
{
    if (!md(c) || !c->ebuf[0])
        return 0;
    int n = 1;
    for (const char *p = c->ebuf; *p; p++)
        n += *p == '\n';
    if (c->ebuf[strlen(c->ebuf) - 1] == '\n')
        n--;                                /* (the VCL's: a last line ended counts once) */
    return n;
}

const char *ax_memo_line(AxControl *c, int i)
{
    struct memodata *d = md(c);
    if (!d)
        return "";
    const char *p = c->ebuf;
    for (int k = 0; k < i && p; k++) {
        p = strchr(p, '\n');
        if (p)
            p++;
    }
    if (!p)
        return "";
    const char *e = strchr(p, '\n');
    size_t n = e ? (size_t)(e - p) : strlen(p);
    free(d->line);
    d->line = malloc(n + 1);
    memcpy(d->line, p, n);
    d->line[n] = 0;
    return d->line;
}

void ax_memo_set_lines(AxControl *c, struct ax_strings *l)
{
    size_t n = 1;
    for (int i = 0; i < l->n; i++)
        n += strlen(l->s[i]) + 1;
    char *t = malloc(n), *p = t;
    for (int i = 0; i < l->n; i++) {
        size_t k = strlen(l->s[i]);
        memcpy(p, l->s[i], k);
        p += k;
        if (i + 1 < l->n)
            *p++ = '\n';
    }
    *p = 0;
    ax_memo_set_text(c, t);
    free(t);
}

void ax_memo_lines_changed(AxControl *c)
{
    ax_invalidate(c);
}

void ax_set_scroll_bars(AxControl *c, int ss)
{
    struct memodata *d = md(c);
    if (d) {
        d->ss = ss;
        ax_invalidate(c);
    }
}

int ax_want_tabs(const AxControl *c) { struct memodata *d = md(c); return d && d->want_tabs; }
int ax_want_returns(const AxControl *c) { struct memodata *d = md(c); return d && d->want_returns; }
int ax_scroll_bars(const AxControl *c) { struct memodata *d = md(c); return d ? d->ss : 0; }

void ax_set_want_tabs(AxControl *c, int on)
{
    struct memodata *d = md(c);
    if (d)
        d->want_tabs = on != 0;
}

void ax_set_want_returns(AxControl *c, int on)
{
    struct memodata *d = md(c);
    if (d)
        d->want_returns = on != 0;
}
