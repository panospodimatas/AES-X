/* AESXCL (A3b): TTrackBar, TProgressBar, TUpDown, TStatusBar, TSplitter and TBevel -- self-drawn (G_USERDEF),
 * their parts in the system's look (axlook.h).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "look.h"
#ifdef _WIN32
#include "ax_nat.h"
#endif

/* ---- the numbers: Min, Max, Position ---------------------------------------------------------------------- */

struct ax_range *ax_range_of(const AxControl *c)
{
    return c && (c->kind == AX_TRACKBAR || c->kind == AX_PROGRESSBAR || c->kind == AX_UPDOWN) ? c->ud : NULL;
}

static void range_init(AxControl *c)
{
    struct ax_range *r = calloc(1, sizeof(*r));
    r->max = c->kind == AX_TRACKBAR ? 10 : 100;
    r->page = 2, r->line = 1, r->step = 10, r->freq = 1, r->inc = 1;
    c->ud = r;
    switch (c->kind) {
    case AX_TRACKBAR:
        c->width = 150, c->height = 45, c->tab_stop = 1;
        break;
    case AX_PROGRESSBAR:
        c->width = 150, c->height = 17;
        break;
    case AX_UPDOWN:
        r->vert = 1;
        c->width = 17, c->height = 23;
        break;
    }
}

static void range_fini(AxControl *c)
{
    struct ax_range *r = c->ud;
    if (r->associate)
        r->associate->buddy = NULL;
    free(r->ticks);
    free(r);
}

static int clamp(const struct ax_range *r, int v)
{
    return v < r->min ? r->min : v > r->max ? r->max : v;
}

static char g_thousands = ',';

void ax_set_thousands_separator(char c) { g_thousands = c; }

/* its number in its edit: Thousands: 1,234 */
static void ud_show(AxControl *c)
{
    struct ax_range *r = c->ud;
    char d[16], t[32];
    int n = snprintf(d, sizeof(d), "%d", r->pos), at = 0;
    for (int i = 0; i < n; i++) {
        t[at++] = d[i];
        if (d[i] != '-' && i < n - 1 && (n - 1 - i) % 3 == 0 && ax_more(c, AM_THOUSANDS) && g_thousands)
            t[at++] = g_thousands;
    }
    t[at] = 0;
    if (strcmp(t, ax_text(r->associate)))
        ax_set_text(r->associate, t);
}

/* what the user typed into its edit is its number too */
static void ud_read(AxControl *c)
{
    struct ax_range *r = c->ud;
    char d[16];
    size_t n = 0;
    if (!r->associate)
        return;
    for (const char *s = ax_text(r->associate); *s && n < sizeof(d) - 1; s++)
        if (*s != g_thousands || !g_thousands)
            d[n++] = *s;
    d[n] = 0;
    char *end;
    long v = strtol(d, &end, 10);
    if (n && !*end)
        r->pos = clamp(r, (int)v);
}

int ax_updown_pos(AxControl *c)            /* (what the user typed counts) */
{
    ud_read(c);
    return ((struct ax_range *)c->ud)->pos;
}

void ax_range_moved(AxControl *c)
{
    struct ax_range *r = c->ud;
    if (r->associate) {                     /* the up-down's edit shows its number */
        ud_show(c);
    }
    ax_invalidate(c);
    ax_fire(c, EV_CHANGE);
}

/* ---- the track bar ------------------------------------------------------------------------------------------ */

/* its channel and its thumb's size, control-relative */
static void tb_geometry(AxControl *c, int *c0, int *clen, short *tw, short *th)
{
    struct ax_range *r = c->ud;
    if (!ax_look_size(AXP_TRACK_THUMB, r->vert ? AXS_VERT : 0, tw, th) || *tw <= 0) {
        *tw = 11, *th = 21;
        if (r->vert)
            *tw = 21, *th = 11;
    }
    int len = r->vert ? c->height : c->width, tlen = r->vert ? *th : *tw;
    *c0 = tlen / 2 + 4;
    *clen = len - 2 * *c0;
    if (*clen < 1)
        *clen = 1;
}

static int tb_at(AxControl *c, int v)       /* a value's place along the channel */
{
    struct ax_range *r = c->ud;
    int c0, clen;
    short tw, th;
    tb_geometry(c, &c0, &clen, &tw, &th);
    int span = r->max - r->min;
    return c0 + (span > 0 ? (int)((long long)(v - r->min) * clen / span) : 0);
}

/* a tick at v, on the sides TickMarks says: off from the channel's middle */
static void tb_tick(AxControl *c, short x, short y, int mid, int off, int v, short ink)
{
    int at = tb_at(c, v), marks = ax_more(c, AM_TICKMARKS), vert = ((struct ax_range *)c->ud)->vert;
    for (int side = 0; side < 2; side++) {
        if (side ? marks == 0 : marks == 1)
            continue;
        int p = side ? mid - off - 3 : mid + off;
        if (vert)
            ax_fill((short)p, (short)(y + at), 4, 1, ink);
        else
            ax_fill((short)(x + at), (short)p, 1, 4, ink);
    }
}

static void tb_ticks(AxControl *c, short x, short y, int mid, int off, int dis)
{
    struct ax_range *r = c->ud;
    int style = ax_more(c, AM_TICKSTYLE), c0, clen;
    short ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK), tw, th;
    tb_geometry(c, &c0, &clen, &tw, &th);
    if (style == 0)
        return;
    if (style == 1) {
        long long step = r->freq;           /* (no closer than two pixels) */
        if (step > 0 && (long long)clen * step < 2LL * (r->max - r->min))
            step *= (2LL * (r->max - r->min) + clen * step - 1) / (clen * step);
        for (long long v = r->min; step > 0 && v <= r->max; v += step)
            tb_tick(c, x, y, mid, off, (int)v, ink);
        return;
    }
    tb_tick(c, x, y, mid, off, r->min, ink), tb_tick(c, x, y, mid, off, r->max, ink);
    for (int i = 0; i < r->nticks; i++)
        if (r->ticks[i] > r->min && r->ticks[i] < r->max)
            tb_tick(c, x, y, mid, off, r->ticks[i], ink);
}

void ax_set_tick(AxControl *c, int v)
{
    struct ax_range *r = ax_range_of(c);
    if (!r || c->kind != AX_TRACKBAR)
        return;
    r->ticks = realloc(r->ticks, (size_t)(r->nticks + 1) * sizeof(int));
    r->ticks[r->nticks++] = v;
    ax_invalidate(c);
}

static void tb_draw(AxControl *c, short x, short y, short w, short h)
{
    if (ax_nat_shows(c))
        return;                             /* (its ground is seen through Windows's) */
    struct ax_range *r = c->ud;
    int c0, clen, dis = !ax_effectively_enabled(c), foc = ax_has_keys(c);
    short tw, th;
    tb_geometry(c, &c0, &clen, &tw, &th);
    int at = tb_at(c, r->pos);
    int st = (dis ? AXS_DISABLED : 0) | (ax_is_hot(c) ? AXS_HOT : 0) | (r->grab ? AXS_PRESSED : 0) |
             (foc ? AXS_FOCUSED : 0) | (r->vert ? AXS_VERT : 0);
    int s0 = ax_more(c, AM_SELSTART), s1 = ax_more(c, AM_SELEND), other = ax_more(c, AM_TICKMARKS) ? 8 : 0;
    s0 = tb_at(c, clamp(r, s0)), s1 = s1 > ax_more(c, AM_SELSTART) ? tb_at(c, clamp(r, s1)) : s0;
    if (r->vert) {
        short cx = (short)(x + 4 + other + tw / 2);
        ax_part(AXP_TRACK, AXS_VERT, (short)(cx - 2), (short)(y + c0), 4, (short)clen);
        if (s1 > s0)
            ax_fill((short)(cx - 1), (short)(y + s0), 2, (short)(s1 - s0), ax_pen(TC_SELECTED));
        tb_ticks(c, x, y, cx, tw / 2 + 3, dis);
        ax_part(AXP_TRACK_THUMB, st, (short)(cx - tw / 2), (short)(y + at - th / 2), tw, th);
    } else {
        short cy = (short)(y + 4 + other + th / 2);
        ax_part(AXP_TRACK, 0, (short)(x + c0), (short)(cy - 2), (short)clen, 4);
        if (s1 > s0)
            ax_fill((short)(x + s0), (short)(cy - 1), (short)(s1 - s0), 2, ax_pen(TC_SELECTED));
        tb_ticks(c, x, y, cy, th / 2 + 3, dis);
        ax_part(AXP_TRACK_THUMB, st, (short)(x + at - tw / 2), (short)(cy - th / 2), tw, th);
    }
    if (foc)
        ax_focus_rect(x, y, w, h);
}

static void tb_set(AxControl *c, int v)
{
    struct ax_range *r = c->ud;
    v = clamp(r, v);
    if (v != r->pos) {
        r->pos = v;
        ax_range_moved(c);
    }
}

static int tb_value_at(AxControl *c, int p)
{
    struct ax_range *r = c->ud;
    int c0, clen;
    short tw, th;
    tb_geometry(c, &c0, &clen, &tw, &th);
    int span = r->max - r->min;
    return r->min + (span > 0 ? (int)(((long long)(p - c0) * span + clen / 2) / clen) : 0);
}

static void tb_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct ax_range *r = c->ud;
    if (ax_nat_pointed(c, ev == AXM_UP))
        return;
    int p = r->vert ? y : x, at = tb_at(c, r->pos);
    short tw, th;
    int c0, clen;
    tb_geometry(c, &c0, &clen, &tw, &th);
    int half = (r->vert ? th : tw) / 2 + 2;
    if (ev == AXM_DOWN) {
        if (p >= at - half && p <= at + half) {     /* the thumb: dragged */
            r->grab = 1;
            ax_invalidate(c);
        } else {                                    /* the channel: a page towards the mouse */
            tb_set(c, r->pos + (p < at ? -r->page : r->page));
        }
        return;
    }
    if (ev == AXM_HOLD && r->grab) {
        int was = r->pos;
        tb_set(c, tb_value_at(c, p));
        if (r->pos != was)
            ax_fire(c, EV_SCROLL);         /* (A13: as its thumb is dragged, VB6's scroll bar's Scroll) */
        return;
    }
    if (ev == AXM_UP && r->grab) {
        r->grab = 0;
        ax_invalidate(c);
    }
}

static int tb_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)ks, (void)ch;
    struct ax_range *r = c->ud;
    switch (key >> 8) {
    case 0x48: case 0x4B: tb_set(c, r->pos - r->line); return 1;
    case 0x50: case 0x4D: tb_set(c, r->pos + r->line); return 1;
    case 0x49: tb_set(c, r->pos - r->page); return 1;
    case 0x51: tb_set(c, r->pos + r->page); return 1;
    case 0x47: tb_set(c, r->min); return 1;
    case 0x4F: tb_set(c, r->max); return 1;
    }
    return 0;
}

static void tb_wheel(AxControl *c, int lines, int ks)
{
    (void)ks;
    struct ax_range *r = c->ud;
    tb_set(c, r->pos + (lines > 0 ? r->line : -r->line));
}

static void range_focus(AxControl *c, int on)
{
    (void)on;
    ax_invalidate(c);
}

const struct ax_class ax_trackbar_class = { range_init, range_fini, tb_draw, tb_mouse, tb_key, tb_wheel, range_focus, 1 };

/* ---- the progress bar ------------------------------------------------------------------------------------- */

static void pb_draw(AxControl *c, short x, short y, short w, short h)
{
    struct ax_range *r = c->ud;
    int v = r->vert ? AXS_VERT : 0, span = r->max - r->min, state = ax_more(c, AM_PBSTATE);
    ax_part(AXP_PROGRESS, v, x, y, w, h);
    long long done = span > 0 ? (long long)(clamp(r, r->pos) - r->min) : 0;
    if (r->vert) {
        short fh = (short)(span > 0 ? done * (h - 2) / span : 0);
        ax_part(AXP_PROGRESS_FILL, v, (short)(x + 1), (short)(y + h - 1 - fh), (short)(w - 2), fh);
        if (state)
            ax_fill((short)(x + 1), (short)(y + h - 1 - fh), (short)(w - 2), fh, ax_rgb_pen(state == 1 ? 0xDA2626 : 0xDACB26));
    } else {
        short fw = (short)(span > 0 ? done * (w - 2) / span : 0);
        ax_part(AXP_PROGRESS_FILL, v, (short)(x + 1), (short)(y + 1), fw, (short)(h - 2));
        if (state)
            ax_fill((short)(x + 1), (short)(y + 1), fw, (short)(h - 2), ax_rgb_pen(state == 1 ? 0xDA2626 : 0xDACB26));
    }
}

const struct ax_class ax_progress_class = { range_init, range_fini, pb_draw, NULL, NULL, NULL, NULL, 0 };

void ax_set_step(AxControl *c, int n)
{
    struct ax_range *r = ax_range_of(c);
    if (r)
        r->step = n;
}

void ax_step_by(AxControl *c, int n)
{
    struct ax_range *r = ax_range_of(c);
    if (!r)
        return;
    int v = r->pos + n;
    if (v > r->max)                         /* (the VCL's: StepIt past Max starts again from Min) */
        v = r->min + (v - r->max) - 1;
    r->pos = clamp(r, v);
    ax_range_moved(c);
}

void ax_step_it(AxControl *c)
{
    struct ax_range *r = ax_range_of(c);
    if (r)
        ax_step_by(c, r->step);
}

/* ---- the up-down ----------------------------------------------------------------------------------------- */

static void ud_draw(AxControl *c, short x, short y, short w, short h)
{
    struct ax_range *r = c->ud;
    int dis = !ax_effectively_enabled(c) ? AXS_DISABLED : 0;
    int up = r->pressed > 0 ? AXS_PRESSED : 0, dn = r->pressed < 0 ? AXS_PRESSED : 0;
    if (r->vert) {
        short h1 = (short)(h / 2);
        ax_part(AXP_SPIN, AXS_UP | dis | up, x, y, w, h1);
        ax_part(AXP_SPIN, AXS_DOWN | dis | dn, x, (short)(y + h1), w, (short)(h - h1));
    } else {
        short w1 = (short)(w / 2);
        ax_part(AXP_SPIN, AXS_LEFT | dis | dn, x, y, w1, h);
        ax_part(AXP_SPIN, AXS_RIGHT | dis | up, (short)(x + w1), y, (short)(w - w1), h);
    }
}

static void ud_step(AxControl *c, int dir)
{
    struct ax_range *r = c->ud;
    ud_read(c);
    r->dir = dir;
    AxChangingEvent ask = (AxChangingEvent)c->ev[EV_CHANGING].fn;
    if (ask && !ask(c, c->ev[EV_CHANGING].data))
        return;
    int v = r->pos + dir * r->inc;
    if (v > r->max)
        v = r->wrap ? r->min : r->max;
    if (v < r->min)
        v = r->wrap ? r->max : r->min;
    if (v != r->pos) {
        r->pos = v;
        ax_range_moved(c);
    }
    ax_fire(c, EV_CLICK);
}

static void ud_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    static long long next;
    struct ax_range *r = c->ud;
    if (ax_nat_pointed(c, ev == AXM_UP))
        return;
    int dir = r->vert ? (y < c->height / 2 ? 1 : -1) : (x >= c->width / 2 ? 1 : -1);
    if (ev == AXM_DOWN) {
        r->pressed = dir;
        ud_step(c, dir);
        next = ax_now_ms() + 400;
        ax_invalidate(c);
    } else if (ev == AXM_HOLD && r->pressed == dir && ax_now_ms() >= next) {   /* held: it repeats */
        ud_step(c, dir);
        next = ax_now_ms() + 80;
    } else if (ev == AXM_UP) {
        r->pressed = 0;
        ax_invalidate(c);
    }
}

const struct ax_class ax_updown_class = { range_init, range_fini, ud_draw, ud_mouse, NULL, NULL, NULL, 0 };

/* ---- the data bar: VB6's Data control ----------------------------------------------------------------------- *
 * First and previous, its caption, next and last.  A button clicks as it is let go, the mouse still on it. */

struct databar {
    int pressed, over;                      /* AX_DB...: the button held, whether the mouse is on it */
    int clicked;                            /* its OnClick's */
    int shown, enabled;                     /* (A13) a TDBNavigator's: 1 << AX_DB...; shown 0 VB6's four */
};

static void db_init(AxControl *c)
{
    c->ud = calloc(1, sizeof(struct databar));
}

static void db_fini(AxControl *c)
{
    free(c->ud);
    c->ud = NULL;
}

static short db_width(const AxControl *c)
{
    int w = ax_sb_size() + 2, most = c->width / 4;
    return (short)(w > most ? most : w);
}

/* where a TDBNavigator's button is: 0 it is not shown */
static int nav_place(const AxControl *c, int b, int *from, int *to)
{
    const struct databar *d = c->ud;
    int n = 0, at = 0;
    for (int i = AX_DBFIRST; i <= AX_DBREFRESH; i++) {
        at += i < b && (d->shown & 1 << i);
        n += (d->shown & 1 << i) != 0;
    }
    if (!(d->shown & 1 << b))
        return 0;
    *from = at * c->width / n, *to = (at + 1) * c->width / n;
    return 1;
}

/* a line two pixels thick */
static void nav_line(int x1, int y1, int x2, int y2, short ink)
{
    int dx = x2 - x1, dy = y2 - y1, n = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    for (int i = 0; i <= n; i++)
        ax_fill((short)(x1 + (n ? dx * i / n : 0)), (short)(y1 + (n ? dy * i / n : 0)), 2, 2, ink);
}

static void nav_glyph(int b, int cx, int cy, int s, short ink)
{
    int left = b == AX_DBFIRST || b == AX_DBPRIOR;
    switch (b) {
    case AX_DBFIRST: case AX_DBPRIOR: case AX_DBNEXT: case AX_DBLAST:
        if (b == AX_DBFIRST)
            ax_fill((short)(cx - s / 2 - 2), (short)(cy - s), 2, (short)(2 * s + 1), ink);
        if (b == AX_DBLAST)
            ax_fill((short)(cx + s / 2 + 2), (short)(cy - s), 2, (short)(2 * s + 1), ink);
        for (int i = 0; i <= s; i++) {
            int x = left ? cx - s / 2 + i : cx + s / 2 - i;
            ax_fill((short)x, (short)(cy - i), 1, (short)(2 * i + 1), ink);
        }
        break;
    case AX_DBINSERT:
        ax_fill((short)(cx - 1), (short)(cy - s), 2, (short)(2 * s), ink);  /* and the line across */
    case AX_DBDELETE:
        ax_fill((short)(cx - s), (short)(cy - 1), (short)(2 * s), 2, ink);
        break;
    case AX_DBEDIT:
        for (int i = 0; i <= s; i++)
            ax_fill((short)(cx - i), (short)(cy - s / 2 + i), (short)(2 * i + 1), 1, ink);
        break;
    case AX_DBPOST:
        nav_line(cx - s, cy, cx - s / 3, cy + s * 2 / 3, ink), nav_line(cx - s / 3, cy + s * 2 / 3, cx + s, cy - s, ink);
        break;
    case AX_DBCANCEL:
        nav_line(cx - s + 1, cy - s + 1, cx + s - 1, cy + s - 1, ink), nav_line(cx + s - 1, cy - s + 1, cx - s + 1, cy + s - 1, ink);
        break;
    case AX_DBREFRESH:                      /* a ring open at its top right, an arrow head there */
        for (int i = -s; i <= s; i++)
            for (int j = -s; j <= s; j++) {
                int r = i * i + j * j;
                if (r <= s * s + 1 && r >= (s - 2) * (s - 2) && !(i > 0 && j < 0))
                    ax_fill((short)(cx + i), (short)(cy + j), 1, 1, ink);
            }
        for (int i = 0; i <= s / 2 + 1; i++)
            ax_fill((short)(cx + i), (short)(cy - s - s / 2 + 1 + i), 1, (short)(2 * (s / 2 + 1 - i) + 1), ink);
        break;
    }
}

static int db_at(const AxControl *c, int x, int y)
{
    const struct databar *d = c->ud;
    int bw = db_width(c);
    if (y < 0 || y >= c->height || x < 0 || x >= c->width)
        return 0;
    for (int b = AX_DBFIRST; d->shown && b <= AX_DBREFRESH; b++) {
        int from, to;
        if (nav_place(c, b, &from, &to) && x >= from && x < to)
            return d->enabled & 1 << b ? b : 0;
    }
    if (d->shown)
        return 0;
    return x < bw ? AX_DBFIRST : x < 2 * bw ? AX_DBPRIOR : x >= c->width - bw ? AX_DBLAST : x >= c->width - 2 * bw ? AX_DBNEXT : 0;
}

static void db_draw(AxControl *c, short x, short y, short w, short h)
{
    const struct databar *d = c->ud;
    int on = ax_effectively_enabled(c);
    short bw = db_width(c), ink = ax_pen(on ? TC_INK : TC_MENU_DISABLED), at[5];
    if (d->shown) {
        for (int b = AX_DBFIRST; b <= AX_DBREFRESH; b++) {
            int from, to, can = on && (d->enabled & 1 << b);
            if (!nav_place(c, b, &from, &to))
                continue;
            int s = (to - from < h ? to - from : h) / 4;
            ax_part(AXP_PUSHBUTTON, (can ? 0 : AXS_DISABLED) | (d->pressed == b && d->over ? AXS_PRESSED : 0), (short)(x + from), y,
                    (short)(to - from), h);
            nav_glyph(b, x + (from + to) / 2, y + h / 2, s < 3 ? 3 : s, ax_pen(can ? TC_INK : TC_MENU_DISABLED));
        }
        return;
    }
    at[AX_DBFIRST] = x, at[AX_DBPRIOR] = (short)(x + bw), at[AX_DBNEXT] = (short)(x + w - 2 * bw), at[AX_DBLAST] = (short)(x + w - bw);
    ax_part(AXP_STATUS_PANE, 0, x, y, w, h);
    ax_clip_push((short)(x + 2 * bw + 4), y, (short)(w - 4 * bw - 8), h);
    ax_draw_text_in((short)(x + 2 * bw + 4), y, (short)(w - 4 * bw - 8), h, c->shown ? c->shown : "", ink, AX_TALEFTJUSTIFY);
    ax_clip_pop();
    for (int b = AX_DBFIRST; b <= AX_DBLAST; b++) {
        int st = (on ? 0 : AXS_DISABLED) | (d->pressed == b && d->over ? AXS_PRESSED : 0);
        short s = (short)((bw < h ? bw : h) / 4 + 1), cx = (short)(at[b] + bw / 2), cy = (short)(y + h / 2);
        ax_part(AXP_SPIN, st | (b <= AX_DBPRIOR ? AXS_LEFT : AXS_RIGHT), at[b], y, bw, h);
        if (b == AX_DBFIRST)                /* the bar its arrow comes to */
            ax_fill((short)(cx - s / 2 - 3), (short)(cy - s), 2, (short)(2 * s + 1), ink);
        else if (b == AX_DBLAST)
            ax_fill((short)(cx + s / 2 + 3), (short)(cy - s), 2, (short)(2 * s + 1), ink);
    }
}

int ax_data_button(const AxControl *c)
{
    return c && c->cls == &ax_databar_class ? ((const struct databar *)c->ud)->clicked : 0;
}

void ax_set_data_buttons(AxControl *c, int shown, int enabled)
{
    struct databar *d = c && c->cls == &ax_databar_class ? c->ud : NULL;
    if (!d || (d->shown == shown && d->enabled == enabled))
        return;
    d->shown = shown, d->enabled = enabled;
    ax_invalidate(c);
}

void ax_data_click(AxControl *c, int button)
{
    if (!c || c->cls != &ax_databar_class || button < AX_DBFIRST ||
        button > (((struct databar *)c->ud)->shown ? AX_DBREFRESH : AX_DBLAST))
        return;
    ((struct databar *)c->ud)->clicked = button;
    ax_fire(c, EV_CLICK);                   /* (it may be freed there) */
}

static void db_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct databar *d = c->ud;
    int b = db_at(c, x, y), was = d->pressed && d->over;
    if (ev == AXM_DOWN)
        d->pressed = b;
    d->over = d->pressed && b == d->pressed;
    if (ev == AXM_UP) {
        int hit = d->over ? d->pressed : 0;
        d->pressed = d->over = 0;
        ax_invalidate(c);
        ax_data_click(c, hit);
        return;
    }
    if (was != (d->pressed && d->over))
        ax_invalidate(c);
}

const struct ax_class ax_databar_class = { db_init, db_fini, db_draw, db_mouse, NULL, NULL, NULL, 0 };

/* ---- (A13) an edit field's buttons -------------------------------------------------------------------------- *
 * Siblings of the edit the program does not see: placed with it (ax_obj_sync), gone with it. */

struct ax_edges {
    AxControl *b[2];                        /* AX_EBLEFT, AX_EBRIGHT; NULL none */
    AxEditButtonEvent fn;
    void *data;
    int spin, min, max, inc, typing;
};

struct edgebtn {
    AxControl *edit;                        /* NULL: it goes */
    int side, glyph, pressed, over, off;    /* pressed: 1, a spin's lower arrow -1 */
    AxControl *images;
    int image;
};

static void eb_init(AxControl *c)
{
    c->ud = calloc(1, sizeof(struct edgebtn));
}

static void eb_fini(AxControl *c)
{
    struct edgebtn *d = c->ud;
    if (d->edit && d->edit->edges)
        d->edit->edges->b[d->side] = NULL;
    free(d);
    c->ud = NULL;
}

static void eb_draw(AxControl *c, short x, short y, short w, short h)
{
    struct edgebtn *d = c->ud;
    int dis = ax_effectively_enabled(c) ? 0 : AXS_DISABLED;
    if (d->glyph == AX_EBSPIN) {
        short h1 = (short)(h / 2);
        ax_part(AXP_SPIN, AXS_UP | dis | (d->pressed > 0 && d->over ? AXS_PRESSED : 0), x, y, w, h1);
        ax_part(AXP_SPIN, AXS_DOWN | dis | (d->pressed < 0 && d->over ? AXS_PRESSED : 0), x, (short)(y + h1), w, (short)(h - h1));
        return;
    }
    ax_part(AXP_PUSHBUTTON, dis | (d->pressed && d->over ? AXS_PRESSED : 0), x, y, w, h);
    int cx = x + w / 2, cy = y + h / 2, s = (w < h ? w : h) / 4;
    short ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK);
    if (s < 3)
        s = 3;
    switch (d->glyph) {
    case AX_EBSEARCH:                       /* a glass: a ring and its handle */
        for (int i = -s; i <= s; i++)
            for (int j = -s; j <= s; j++) {
                int r = i * i + j * j;
                if (r <= s * s + 1 && r > (s - 1) * (s - 1) - (s > 4))
                    ax_fill((short)(cx - 1 + i), (short)(cy - 1 + j), 1, 1, ink);
            }
        nav_line(cx - 1 + s * 3 / 4, cy - 1 + s * 3 / 4, cx + s + 1, cy + s + 1, ink);
        break;
    case AX_EBCLEAR:
        nav_glyph(AX_DBCANCEL, cx, cy, s, ink);
        break;
    case AX_EBDOTS:
        for (int i = -1; i <= 1; i++)
            ax_fill((short)(cx - 1 + i * 4), (short)(cy + s / 2), 2, 2, ink);
        break;
    case AX_EBIMAGE:
        if (d->images) {
            int iw, ih;
            ax_images_size(d->images, &iw, &ih);
            ax_images_draw(d->images, d->image, (short)(cx - iw / 2),
                           (short)(cy - ih / 2), dis != 0);
        }
        break;
    }
}

int ax_spin_value(const AxControl *e)
{
    const struct ax_edges *d = e ? e->edges : NULL;
    char *end;
    long v = strtol(e ? ax_text(e) : "", &end, 10);
    if (*end || end == ax_text(e))
        v = d ? d->min : 0;
    return (int)v;
}

static int eb_limit(const struct ax_edges *d, long long v)
{
    if (d->min != d->max)
        v = v < d->min ? d->min : v > d->max ? d->max : v;
    return (int)(v < -2147483647LL - 1 ? -2147483647LL - 1 : v > 2147483647LL ? 2147483647LL : v);
}

void ax_set_spin_value(AxControl *e, int value)
{
    char t[16];
    if (!e || !e->edges)
        return;
    snprintf(t, sizeof(t), "%d", eb_limit(e->edges, value));
    if (strcmp(t, ax_text(e)))
        ax_set_text(e, t);
}

static void eb_step(AxControl *e, int dir)
{
    char t[16];
    const struct ax_edges *d = e->edges;
    if (e->read_only && d->typing)
        return;
    snprintf(t, sizeof(t), "%d", eb_limit(d, (long long)ax_spin_value(e) + (long long)dir * d->inc));
    if (strcmp(t, ax_text(e))) {
        ax_set_text(e, t);
        ax_set_sel_start(e, (int)strlen(t));
    }
}

static void eb_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    static long long next;
    struct edgebtn *d = c->ud;
    AxControl *e = d->edit;
    int in = x >= 0 && x < c->width && y >= 0 && y < c->height, was = d->over;
    int dir = d->glyph == AX_EBSPIN && y >= c->height / 2 ? -1 : 1;
    if (!e)
        return;
    if (ev == AXM_DOWN) {
        d->pressed = dir, d->over = 1;
        ax_invalidate(c);
        if (ax_can_focus(e))
            ax_set_focus(e);
        if (d->glyph == AX_EBSPIN) {
            next = ax_now_ms() + 400;
            eb_step(e, dir);
        }
        return;
    }
    d->over = d->pressed && in && dir == d->pressed;
    if (was != d->over)
        ax_invalidate(c);
    if (ev == AXM_HOLD && d->glyph == AX_EBSPIN && d->over && ax_now_ms() >= next) {        /* held: it repeats */
        next = ax_now_ms() + 80;
        eb_step(e, dir);
    } else if (ev == AXM_UP) {
        int hit = d->over;
        d->pressed = d->over = 0;
        ax_invalidate(c);
        if (hit && e->edges->fn)
            e->edges->fn(e, d->side, e->edges->data);       /* (it may be freed there) */
    }
}

static const struct ax_class ax_edge_class = { eb_init, eb_fini, eb_draw, eb_mouse, NULL, NULL, NULL, 0 };

int ax_is_edge(const AxControl *c)
{
    return c && c->cls == &ax_edge_class;
}

static struct ax_edges *edges_of(AxControl *e)
{
    if (!e || e->kind != AX_EDIT)
        return NULL;
    if (!e->edges) {
        e->edges = calloc(1, sizeof(*e->edges));
        e->edges->inc = 1, e->edges->typing = 1;
    }
    return e->edges;
}

void ax_set_edit_button(AxControl *e, int side, int glyph)
{
    struct ax_edges *d = edges_of(e);
    if (!d || side < 0 || side > 1 || glyph == ax_edit_button(e, side))
        return;
    AxControl *b = d->b[side];
    if (glyph == AX_EBNONE) {
        ax_free(b);
    } else {
        if (!b) {
            b = ax_create(AX_PANEL, e->parent, "");
            if (!b)
                return;
            b->cls = &ax_edge_class;
            b->cls->init(b);
            b->bevel_outer = AX_BVNONE;
            b->tab_stop = 0;
            struct edgebtn *n = b->ud;
            n->edit = e, n->side = side;
            d->b[side] = b;
            b->left = e->left, b->top = e->top, b->width = b->height = 1;
        }
        ((struct edgebtn *)b->ud)->glyph = glyph;
    }
    ax_changed(e);
}

int ax_edit_button(const AxControl *e, int side)
{
    const AxControl *b = e && e->edges && side >= 0 && side <= 1 ? e->edges->b[side] : NULL;
    return b ? ((const struct edgebtn *)b->ud)->glyph : AX_EBNONE;
}

void ax_set_edit_button_image(AxControl *e, int side, AxControl *images, int index)
{
    AxControl *b = e && e->edges && side >= 0 && side <= 1 ? e->edges->b[side] : NULL;
    if (!b)
        return;
    ((struct edgebtn *)b->ud)->images = images, ((struct edgebtn *)b->ud)->image = index;
    ax_invalidate(b);
}

void ax_set_edit_button_enabled(AxControl *e, int side, int on)
{
    AxControl *b = e && e->edges && side >= 0 && side <= 1 ? e->edges->b[side] : NULL;
    if (!b)
        return;
    ((struct edgebtn *)b->ud)->off = !on;
    ax_changed(e);
}

void ax_on_edit_button(AxControl *e, AxEditButtonEvent fn, void *data)
{
    struct ax_edges *d = edges_of(e);
    if (d)
        d->fn = fn, d->data = data;
}

void ax_set_spin(AxControl *e, int min, int max, int increment)
{
    struct ax_edges *d = edges_of(e);
    if (!d)
        return;
    d->spin = 1, d->min = min, d->max = max, d->inc = increment;
    ax_set_edit_button(e, AX_EBRIGHT, AX_EBSPIN);
}

void ax_set_spin_typing(AxControl *e, int on)
{
    struct ax_edges *d = edges_of(e);
    if (d) {
        d->typing = on != 0;
        ax_set_read_only(e, !on);
    }
}

void ax_edges_place(AxControl *e, OBJECT *o)
{
    struct ax_edges *d = e->edges;
    for (int i = 0; i < 2; i++) {
        AxControl *b = d->b[i];
        if (!b)
            continue;
        const struct edgebtn *k = b->ud;
        int w = k->glyph == AX_EBSPIN ? ax_sb_size() + 2 : e->height, most = e->width / 3;
        if (w > most)
            w = most;
        b->left = i == AX_EBLEFT ? e->left : e->left + e->width - w;
        b->top = e->top, b->width = w, b->height = e->height;
        b->visible = e->visible, b->enabled = e->enabled && !k->off;
        o->ob_width = (short)(o->ob_width - w);
        if (i == AX_EBLEFT)
            o->ob_x = (short)(o->ob_x + w);
        ax_obj_sync(b);
    }
}

void ax_edges_parent(AxControl *e)
{
    for (int i = 0; e->edges && i < 2; i++)
        if (e->edges->b[i])
            ax_set_parent(e->edges->b[i], e->parent);
}

void ax_edges_drop(AxControl *e)
{
    for (int i = 0; e->edges && i < 2; i++)
        ax_free(e->edges->b[i]);            /* (eb_fini: b[i] NULL) */
}

void ax_edges_free(AxControl *e)
{
    for (int i = 0; e->edges && i < 2; i++)
        if (e->edges->b[i])                 /* (it goes with their form) */
            ((struct edgebtn *)e->edges->b[i]->ud)->edit = NULL;
    free(e->edges);
    e->edges = NULL;
}

void ax_edges_leave(AxControl *e)
{
    if (e->edges->spin)
        ax_set_spin_value(e, ax_spin_value(e));
}

int ax_edges_char(const AxControl *e, uint32_t ch)
{
    return !e->edges->spin || (ch >= '0' && ch <= '9') || ch == '-' || ch == '+';
}

int ax_updown_key(AxControl *edit, uint16_t key)
{
    AxControl *u = edit ? edit->buddy : NULL;
    int scan = key >> 8;
    if (edit && edit->edges && edit->edges->spin && (scan == 0x48 || scan == 0x50)) {
        eb_step(edit, scan == 0x48 ? 1 : -1);
        return 1;
    }
    if (!u || (scan != 0x48 && scan != 0x50) || !ax_effectively_enabled(u) || !ax_more(u, AM_ARROWKEYS))
        return 0;
    ud_step(u, scan == 0x48 ? 1 : -1);
    ax_set_sel_start(edit, (int)strlen(ax_text(edit)));
    return 1;
}

void ax_set_associate(AxControl *u, AxControl *edit)
{
    struct ax_range *r = u && u->kind == AX_UPDOWN ? u->ud : NULL;
    if (!r)
        return;
    if (r->associate)
        r->associate->buddy = NULL;
    r->associate = edit;
    if (!edit)
        return;
    edit->buddy = u;
    ax_updown_place(u);
    ud_show(u);
}

void ax_updown_show(AxControl *u)
{
    if (ax_associate(u))
        ud_show(u);
}

/* beside its edit, its height, as the VCL places it (AlignButton) */
void ax_updown_place(AxControl *u)
{
    struct ax_range *r = u->ud;
    if (r->associate)
        ax_set_bounds(u, ax_more(u, AM_ALIGNLEFT) ? r->associate->left - u->width : r->associate->left + r->associate->width,
                      r->associate->top, u->width, r->associate->height);
}

AxControl *ax_associate(const AxControl *u)
{
    return u && u->kind == AX_UPDOWN ? ((struct ax_range *)u->ud)->associate : NULL;
}

/* 1: its last step was up, -1 down */
int ax_updown_dir(const AxControl *u)
{
    return u && u->kind == AX_UPDOWN ? ((struct ax_range *)u->ud)->dir : 0;
}

/* ---- the status bar --------------------------------------------------------------------------------------- */

struct statusdata {
    struct ax_strings panels;               /* their texts */
    struct sbpanel { int width, align, flat, own; } *p;
    int simple, grip;
    int drawn, dx, dy, dw, dh;              /* the panel OnDrawPanel draws now, 1 the first; 0 none */
    char *simple_text;
};

static void sb_init(AxControl *c)
{
    struct statusdata *d = calloc(1, sizeof(*d));
    d->grip = 1;
    d->simple_text = ax_strdup("");
    c->ud = d;
    c->align = AX_ALBOTTOM;
    c->width = 300, c->height = ax_line_height() + 7;
}

static void sb_fini(AxControl *c)
{
    struct statusdata *d = c->ud;
    ax_strings_clear(&d->panels);
    free(d->panels.s), free(d->panels.fl), free(d->panels.obj), free(d->p), free(d->simple_text);
    free(d);
}

struct ax_strings *ax_status_items(const AxControl *c)
{
    return c && c->kind == AX_STATUSBAR ? &((struct statusdata *)c->ud)->panels : NULL;
}

/* a panel the program draws: 1 it did */
static int panel_own(AxControl *c, struct statusdata *d, int i, short sx, short sy, int cx, int cy, int w, int h)
{
    if (!d->p[i].own || !c->ev[EV_DRAWPANEL].fn || w < 1 || h < 1)
        return 0;
    AxCanvas *cv = ax_canvas(c);
    ax_cv_paint_part(cv, cx, cy, w, h, AX_CLNONE);
    d->drawn = i + 1, d->dx = cx, d->dy = cy, d->dw = w, d->dh = h;
    ((AxDrawPanelEvent)c->ev[EV_DRAWPANEL].fn)(c, i, cx, cy, cx + w, cy + h, c->ev[EV_DRAWPANEL].data);
    d->drawn = 0;
    int pw, ph;
    uint32_t *px = ax_cv_paint_end(cv, &pw, &ph);
    if (px) {
        ax_look_image(px, pw, ph, sx, sy, 0);
        free(px);
    }
    return 1;
}

static void sb_draw(AxControl *c, short x, short y, short w, short h)
{
    struct statusdata *d = c->ud;
    short ink = ax_pen(ax_effectively_enabled(c) ? TC_INK : TC_MENU_DISABLED);
    ax_part(AXP_STATUS, 0, x, y, w, h);
    int grip = d->grip && ax_foot_grip(c);  /* (no dots where nothing can be dragged by them) */
    short gw = grip ? (short)ax_sb_size() : 0;
    if (d->simple || !d->panels.n) {
        ax_clip_push((short)(x + 4), y, (short)(w - 8 - gw), h);
        ax_draw_text_in((short)(x + 4), y, (short)(w - 8 - gw), h, d->simple ? d->simple_text : "", ink, AX_TALEFTJUSTIFY);
        ax_clip_pop();
    } else {
        short px = x;
        for (int i = 0; i < d->panels.n; i++) {
            short pw = (short)(i == d->panels.n - 1 ? x + w - px : d->p[i].width);
            if (!d->p[i].flat)
                ax_part(AXP_STATUS_PANE, 0, px, y, pw, h);
            if (panel_own(c, d, i, (short)(px + 1), (short)(y + 1), px + 1 - x, 1, pw - 2, h - 2)) {
                px = (short)(px + pw);
                continue;
            }
            ax_clip_push((short)(px + 4), y, (short)(pw - 8), h);
            ax_draw_text_in((short)(px + 4), y, (short)(pw - 8 - (i == d->panels.n - 1 && d->p[i].align ? gw : 0)), h, d->panels.s[i],
                            ink, d->p[i].align);
            ax_clip_pop();
            px = (short)(px + pw);
        }
    }
    if (grip)
        ax_part(AXP_STATUS_GRIPPER, 0, (short)(x + w - gw), y, gw, h);
}

const struct ax_class ax_statusbar_class = { sb_init, sb_fini, sb_draw, NULL, NULL, NULL, NULL, 0 };

static struct statusdata *sd(const AxControl *c)
{
    return c && c->kind == AX_STATUSBAR ? c->ud : NULL;
}

int ax_panels_add(AxControl *c, int width)
{
    return ax_panels_insert(c, ax_panels_count(c), width);
}

int ax_panels_insert(AxControl *c, int i, int width)
{
    struct statusdata *d = sd(c);
    if (!d || i < 0 || i > d->panels.n)
        return -1;
    ax_strings_insert(&d->panels, i, "");
    d->p = realloc(d->p, (size_t)d->panels.n * sizeof(*d->p));
    memmove(d->p + i + 1, d->p + i, (size_t)(d->panels.n - 1 - i) * sizeof(*d->p));
    d->p[i] = (struct sbpanel){ width > 0 ? width : 50, AX_TALEFTJUSTIFY, 0, 0 };
    ax_invalidate(c);
    return i;
}

void ax_panels_delete(AxControl *c, int i)
{
    struct statusdata *d = sd(c);
    if (!d || i < 0 || i >= d->panels.n)
        return;
    ax_strings_delete(&d->panels, i);
    memmove(d->p + i, d->p + i + 1, (size_t)(d->panels.n - i) * sizeof(*d->p));
    ax_invalidate(c);
}

void ax_panels_clear(AxControl *c)
{
    while (ax_panels_count(c))
        ax_panels_delete(c, ax_panels_count(c) - 1);
}

static struct sbpanel *panel_of(const AxControl *c, int i)
{
    struct statusdata *d = sd(c);
    return d && i >= 0 && i < d->panels.n ? &d->p[i] : NULL;
}

int ax_panel_width(const AxControl *c, int i) { struct sbpanel *p = panel_of(c, i); return p ? p->width : 0; }
int ax_panel_alignment(const AxControl *c, int i) { struct sbpanel *p = panel_of(c, i); return p ? p->align : 0; }
int ax_panel_bevel(const AxControl *c, int i) { struct sbpanel *p = panel_of(c, i); return p && !p->flat; }
int ax_simple_panel(const AxControl *c) { struct statusdata *d = sd(c); return d && d->simple; }
int ax_size_grip(const AxControl *c) { struct statusdata *d = sd(c); return d && d->grip; }

void ax_set_panel_alignment(AxControl *c, int i, int align)
{
    struct sbpanel *p = panel_of(c, i);
    if (p) {
        p->align = align;
        ax_invalidate(c);
    }
}

void ax_set_panel_bevel(AxControl *c, int i, int on)
{
    struct sbpanel *p = panel_of(c, i);
    if (p) {
        p->flat = !on;
        ax_invalidate(c);
    }
}

void ax_set_panel_owner_draw(AxControl *c, int i, int on)
{
    struct sbpanel *p = panel_of(c, i);
    if (p) {
        p->own = on != 0;
        ax_invalidate(c);
    }
}

int ax_panel_owner_draw(const AxControl *c, int i) { struct sbpanel *p = panel_of(c, i); return p && p->own; }

void ax_on_draw_panel(AxControl *c, AxDrawPanelEvent fn, void *data)
{
    if (sd(c)) {
        ax_set_ev(c, EV_DRAWPANEL, (void (*)(void))fn, data);
        ax_invalidate(c);
    }
}

int ax_drawing_panel(const AxControl *c, int *i, int *x1, int *y1, int *x2, int *y2)
{
    const struct statusdata *d = sd(c);
    if (!d || !d->drawn)
        return 0;
    *i = d->drawn - 1, *x1 = d->dx, *y1 = d->dy, *x2 = d->dx + d->dw, *y2 = d->dy + d->dh;
    return 1;
}

int ax_panels_count(const AxControl *c)
{
    struct statusdata *d = sd(c);
    return d ? d->panels.n : 0;
}

void ax_set_panel_text(AxControl *c, int i, const char *s)
{
    struct statusdata *d = sd(c);
    if (!d || i < 0 || i >= d->panels.n)
        return;
    free(d->panels.s[i]);
    d->panels.s[i] = ax_strdup(s);
    ax_invalidate(c);
}

const char *ax_panel_text(const AxControl *c, int i)
{
    struct statusdata *d = sd(c);
    return d && i >= 0 && i < d->panels.n ? d->panels.s[i] : "";
}

void ax_set_panel_width(AxControl *c, int i, int width)
{
    struct statusdata *d = sd(c);
    if (d && i >= 0 && i < d->panels.n) {
        d->p[i].width = width;
        ax_invalidate(c);
    }
}

void ax_set_simple_panel(AxControl *c, int on)
{
    struct statusdata *d = sd(c);
    if (d) {
        d->simple = on != 0;
        ax_invalidate(c);
    }
}

const char *ax_simple_text(const AxControl *c)
{
    struct statusdata *d = c && c->kind == AX_STATUSBAR ? c->ud : NULL;
    return d ? d->simple_text : "";
}

void ax_set_simple_text(AxControl *c, const char *s)
{
    struct statusdata *d = sd(c);
    if (d) {
        free(d->simple_text);
        d->simple_text = ax_strdup(s);
        ax_invalidate(c);
    }
}

void ax_set_size_grip(AxControl *c, int on)
{
    struct statusdata *d = sd(c);
    if (d) {
        d->grip = on != 0;
        ax_invalidate(c);
    }
}

/* ---- the splitter: it resizes the control aligned before it ---------------------------------------------- */

struct splitdata {
    int min, grab_at, size0, moved, to;
    AxControl *target;
};

static void sp_init(AxControl *c)
{
    struct splitdata *d = calloc(1, sizeof(*d));
    d->min = 30;
    c->ud = d;
    c->align = AX_ALLEFT;
    c->width = 3, c->height = 100;
}

static void sp_fini(AxControl *c)
{
    free(c->ud);
}

/* the face, and in its middle a grip: five raised dots along it (each a light pixel above and left of a dark 2x2
 * one), so it can be found by eye; its size is kept (a 3 or 5 pixel strip stays one) */
static void sp_draw(AxControl *c, short x, short y, short w, short h)
{
    ax_fill(x, y, w, h, ax_pen(TC_PAPER));
    int horz = c->align != AX_ALTOP && c->align != AX_ALBOTTOM, len = horz ? h : w, thick = horz ? w : h;
    if (thick < 3 || len < 24)
        return;
    short light = ax_pen(TC_LIGHT), dark = ax_pen(TC_DARK);
    if (ax_more(c, AM_BEVELED)) {           /* its two long edges raised */
        ax_fill(x, y, (short)(horz ? 1 : w), (short)(horz ? h : 1), light);
        ax_fill((short)(horz ? x + w - 1 : x), (short)(horz ? y : y + h - 1), (short)(horz ? 1 : w), (short)(horz ? h : 1), dark);
    }
    int across = (thick - 3) / 2;           /* the dot's light pixels; its dark ones one right and one down */
    for (int i = -2; i <= 2; i++) {
        int along = len / 2 + i * 4 - 1;
        short px = (short)(x + (horz ? across : along)), py = (short)(y + (horz ? along : across));
        ax_fill(px, py, 2, 2, light);
        ax_fill((short)(px + 1), (short)(py + 1), 2, 2, dark);
    }
}

/* the control it resizes: the one aligned the same way whose edge touches it (the VCL's FindControl) */
AxControl *ax_splitter_target(AxControl *c)
{
    AxControl *p = c->parent;
    for (int i = 0; i < p->nkids; i++) {
        AxControl *k = p->kids[i];
        if (k == c || k->align != c->align || !k->visible)
            continue;
        switch (c->align) {
        case AX_ALLEFT: if (k->left + k->width == c->left) return k; break;
        case AX_ALRIGHT: if (c->left + c->width == k->left) return k; break;
        case AX_ALTOP: if (k->top + k->height == c->top) return k; break;
        case AX_ALBOTTOM: if (c->top + c->height == k->top) return k; break;
        }
    }
    return NULL;
}

static void sp_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct splitdata *d = c->ud;
    int horz = c->align == AX_ALLEFT || c->align == AX_ALRIGHT;
    short ax, ay;
    ax_abs_xy(c, &ax, &ay);
    int at = horz ? ax + x : ay + y;          /* the screen's: the splitter moves under the mouse */
    if (ev == AXM_DOWN) {
        d->target = ax_splitter_target(c);
        d->grab_at = at, d->moved = 0, d->to = -1;
        if (d->target)
            d->size0 = horz ? d->target->width : d->target->height;
        return;
    }
    if (!d->target)
        return;
    if (ev == AXM_HOLD) {
        int delta = at - d->grab_at;
        if (c->align == AX_ALRIGHT || c->align == AX_ALBOTTOM)
            delta = -delta;
        int size = d->size0 + delta, room = horz ? ax_client_width(c->parent) : ax_client_height(c->parent);
        if (size > room - d->min)
            size = room - d->min;
        if (size < d->min)                  /* (AutoSnap: made smaller than that it closes) */
            size = ax_more(c, AM_AUTOSNAP) > 0 ? 0 : d->min;
        int now = d->to >= 0 ? d->to : d->size0;
        if (size != now) {
            AxCanResizeEvent fn = (AxCanResizeEvent)c->ev[EV_CANRESIZE].fn;
            if (fn && !fn(c, &size, c->ev[EV_CANRESIZE].data))
                return;
            d->to = size;
            if (ax_more(c, AM_LIVE) == 0)   /* (rsNone: as it is let go) */
                return;
            if (horz)
                d->target->width = size;
            else
                d->target->height = size;
            d->moved = 1;
            ax_changed(c->parent);
        }
        return;
    }
    if (ev == AXM_UP) {
        if (!d->moved && d->to >= 0 && d->to != d->size0) {
            horz ? (d->target->width = d->to) : (d->target->height = d->to);
            d->moved = 1;
            ax_changed(c->parent);
        }
        if (d->moved)
            ax_fire(c, EV_MOVED);
        d->target = NULL;
    }
}

const struct ax_class ax_splitter_class = { sp_init, sp_fini, sp_draw, sp_mouse, NULL, NULL, NULL, 0 };

void ax_set_min_size(AxControl *c, int n)
{
    if (c && c->kind == AX_SPLITTER)
        ((struct splitdata *)c->ud)->min = n;
}

int ax_min_size(const AxControl *c) { return c && c->kind == AX_SPLITTER ? ((struct splitdata *)c->ud)->min : 0; }

/* ---- the bevel ---------------------------------------------------------------------------------------------- */

struct beveldata {
    int shape, raised;
};

static void bv_init(AxControl *c)
{
    c->ud = calloc(1, sizeof(struct beveldata));
    c->width = 50, c->height = 50;
}

static void bv_fini(AxControl *c)
{
    free(c->ud);
}

static void bv_draw(AxControl *c, short x, short y, short w, short h)
{
    struct beveldata *d = c->ud;
    short a = ax_pen(d->raised ? TC_LIGHT : TC_DARK), b = ax_pen(d->raised ? TC_DARK : TC_LIGHT);
    switch (d->shape) {
    case AX_SHBOX:
        ax_fill(x, y, w, 1, a), ax_fill(x, y, 1, h, a);
        ax_fill(x, (short)(y + h - 1), w, 1, b), ax_fill((short)(x + w - 1), y, 1, h, b);
        break;
    case AX_SHFRAME:                        /* an etched frame: two lines */
        ax_frame(x, y, (short)(w - 1), (short)(h - 1), a);
        ax_frame((short)(x + 1), (short)(y + 1), (short)(w - 1), (short)(h - 1), b);
        break;
    case AX_SHTOPLINE:
        ax_fill(x, y, w, 1, a), ax_fill(x, (short)(y + 1), w, 1, b);
        break;
    case AX_SHBOTTOMLINE:
        ax_fill(x, (short)(y + h - 2), w, 1, a), ax_fill(x, (short)(y + h - 1), w, 1, b);
        break;
    case AX_SHLEFTLINE:
        ax_fill(x, y, 1, h, a), ax_fill((short)(x + 1), y, 1, h, b);
        break;
    case AX_SHRIGHTLINE:
        ax_fill((short)(x + w - 2), y, 1, h, a), ax_fill((short)(x + w - 1), y, 1, h, b);
        break;
    }
}

const struct ax_class ax_bevel_class = { bv_init, bv_fini, bv_draw, NULL, NULL, NULL, NULL, 0 };

void ax_set_shape(AxControl *c, int shape)
{
    if (c && c->kind == AX_BEVEL) {
        ((struct beveldata *)c->ud)->shape = shape;
        ax_invalidate(c);
    }
}

void ax_set_bevel_style(AxControl *c, int style)
{
    if (c && c->kind == AX_BEVEL) {
        ((struct beveldata *)c->ud)->raised = style == AX_BVRAISED;
        ax_invalidate(c);
    }
}

/* ---- the common numbers' calls (a scroll bar's are in ax_ud.c) ---------------------------------------------- */

void ax_set_orientation(AxControl *c, int o)
{
    struct ax_range *r = ax_range_of(c);
    if (c && c->kind == AX_SCROLLBAR)
        ax_set_sb_kind(c, o == AX_VERTICAL ? AX_SBVERTICAL : AX_SBHORIZONTAL);
    if (!r || r->vert == (o == AX_VERTICAL))
        return;
    r->vert = o == AX_VERTICAL;
    if (c->kind != AX_UPDOWN) {             /* turned, as the VCL turns it */
        int w = c->width;
        c->width = c->height, c->height = w;
    }
    ax_changed(c);
}

int ax_orientation(const AxControl *c)
{
    struct ax_range *r = ax_range_of(c);
    if (c && c->kind == AX_SCROLLBAR)
        return ((const struct ax_sb *)c->ud)->vert ? AX_VERTICAL : AX_HORIZONTAL;
    return r && r->vert ? AX_VERTICAL : AX_HORIZONTAL;
}

void ax_set_frequency(AxControl *c, int n)
{
    struct ax_range *r = ax_range_of(c);
    if (r) {
        r->freq = n;
        ax_invalidate(c);
    }
}

int ax_frequency(const AxControl *c) { struct ax_range *r = ax_range_of(c); return r ? r->freq : 0; }
int ax_line_size(const AxControl *c) { struct ax_range *r = ax_range_of(c); return r ? r->line : 0; }
int ax_increment(const AxControl *c) { struct ax_range *r = ax_range_of(c); return r ? r->inc : 0; }
int ax_wrap(const AxControl *c) { struct ax_range *r = ax_range_of(c); return r ? r->wrap : 0; }
int ax_step(const AxControl *c) { struct ax_range *r = ax_range_of(c); return r ? r->step : 0; }

void ax_set_line_size(AxControl *c, int n)
{
    struct ax_range *r = ax_range_of(c);
    if (r)
        r->line = n;
}

void ax_set_increment(AxControl *c, int n)
{
    struct ax_range *r = ax_range_of(c);
    if (r)
        r->inc = n;
}

void ax_set_wrap(AxControl *c, int on)
{
    struct ax_range *r = ax_range_of(c);
    if (r)
        r->wrap = on != 0;
}

#ifdef _WIN32
/* ---- what Windows's own controls ask for (ax_nat.h) ---- */

void ax_updown_step(AxControl *c, int dir) { ud_step(c, dir); }

void ax_bars_facts(AxControl *c, struct nat_bar *b)
{
    struct ax_range *r = ax_range_of(c);
    if (c->kind == AX_STATUSBAR) {
        struct statusdata *d = c->ud;
        b->items = d->panels.n, b->simple = d->simple, b->grip = d->grip && ax_foot_grip(c);
        return;
    }
    if (!r)
        return;
    b->lo = r->min, b->hi = r->max, b->pos = clamp(r, r->pos), b->page = r->page, b->line = r->line, b->vert = r->vert;
    if (c->kind == AX_PROGRESSBAR)
        b->state = ax_more(c, AM_PBSTATE);
    if (c->kind != AX_TRACKBAR)
        return;
    b->tick_style = ax_more(c, AM_TICKSTYLE), b->tick_marks = ax_more(c, AM_TICKMARKS);
    b->s0 = clamp(r, ax_more(c, AM_SELSTART)), b->s1 = clamp(r, ax_more(c, AM_SELEND));
    b->nticks = r->nticks, b->ticks = r->ticks;
    long long step = r->freq > 0 ? r->freq : 1, span = (long long)r->max - r->min, len = (r->vert ? c->height : c->width) - 24;
    if (len < 1)
        len = 1;
    if (len * step < 2 * span)              /* (no closer than two pixels) */
        step *= (2 * span + len * step - 1) / (len * step);
    b->freq = (int)step;
}

void axg_bar_told(AxControl *c, int pos)
{
    struct ax_range *r = ax_range_of(c);
    if (r)
        r->pos = clamp(r, pos);
}

void ax_panel_item(AxControl *c, int i, struct nat_item *t)
{
    struct statusdata *d = c->ud;
    if (i < 0) {
        t->text = d->simple ? d->simple_text : "";
        return;
    }
    if (i >= d->panels.n)
        return;
    t->text = d->panels.s[i], t->width = d->p[i].width, t->align = d->p[i].align, t->flat = d->p[i].flat;
    t->own = d->p[i].own && c->ev[EV_DRAWPANEL].fn;
}

uint32_t *axg_panel_image(AxControl *c, int i, int x, int y, int w, int h, int *pw, int *ph)
{
    struct statusdata *d = sd(c);
    if (!d || i < 0 || i >= d->panels.n || !c->ev[EV_DRAWPANEL].fn)
        return NULL;
    AxCanvas *cv = ax_canvas(c);
    ax_cv_paint_part(cv, x, y, w, h, AX_CLNONE);
    d->drawn = i + 1, d->dx = x, d->dy = y, d->dw = w, d->dh = h;
    ((AxDrawPanelEvent)c->ev[EV_DRAWPANEL].fn)(c, i, x, y, x + w, y + h, c->ev[EV_DRAWPANEL].data);
    d->drawn = 0;
    return ax_cv_paint_end(cv, pw, ph);
}
#endif
