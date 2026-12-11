/* AESXCL (A3d): TMonthCalendar and TDateTimePicker -- self-drawn (G_USERDEF).  The picker shows its date or time
 * in parts (year, month, day; hours, minutes, seconds) changed with the arrows or typed; a date picker's calendar
 * drops down where the AES shows what is drawn in no window (as a combo box's list), a time picker has an
 * up-down.  Dates are shown as ISO 8601 (2026-12-03) and the names are English until A6 brings the languages.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"

struct datedata {
    int y, m, d, hh, mi, ss;
    int kind, firstdow;                     /* firstdow: 0 Monday ... 6 Sunday */
    int vy, vm;                             /* the month a calendar shows */
    int part, typed, acc;                   /* a picker's focused part; digits typed into it so far, their number */
};

static const char *MONTHS[12] = { "January", "February", "March", "April", "May", "June", "July", "August",
                                  "September", "October", "November", "December" };
static const char *DAYS[7] = { "Mo", "Tu", "We", "Th", "Fr", "Sa", "Su" };

static int leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

static int days_in(int y, int m)
{
    static const int n[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return m == 2 && leap(y) ? 29 : n[(m - 1) % 12];
}

/* 0 Monday ... 6 Sunday */
static int weekday(int y, int m, int d)
{
    static const int t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3)
        y--;
    int s = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;     /* 0 Sunday */
    return (s + 6) % 7;
}

static void today(int *y, int *m, int *d)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    *y = t->tm_year + 1900, *m = t->tm_mon + 1, *d = t->tm_mday;
}

/* a day moved by n days */
static void add_days(int *y, int *m, int *d, int n)
{
    *d += n;
    while (*d < 1) {
        if (--*m < 1)
            *m = 12, --*y;
        *d += days_in(*y, *m);
    }
    while (*d > days_in(*y, *m)) {
        *d -= days_in(*y, *m);
        if (++*m > 12)
            *m = 1, ++*y;
    }
}

static void add_months(int *y, int *m, int *d, int n)
{
    int k = *y * 12 + (*m - 1) + n;
    *y = k / 12, *m = k % 12 + 1;
    if (d && *d > days_in(*y, *m))
        *d = days_in(*y, *m);
}

static void init_date(struct datedata *t)
{
    today(&t->y, &t->m, &t->d);
    t->vy = t->y, t->vm = t->m;
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    t->hh = lt->tm_hour, t->mi = lt->tm_min, t->ss = lt->tm_sec;
}

/* ---- the calendar (a month calendar's, a date picker's drop-down) ------------------------------------------ */

struct calgeo {
    int head, wd, foot, cw, ch, x0;
};

static void cal_geometry(short w, short h, struct calgeo *g)
{
    int lh = ax_line_height();
    g->head = lh + 12, g->wd = lh + 4, g->foot = lh + 8;
    g->cw = (w - 8) / 7;
    g->ch = (h - g->head - g->wd - g->foot - 4) / 6;
    if (g->ch < lh)
        g->ch = lh;
    g->x0 = (w - g->cw * 7) / 2;
}

/* the first day shown (the grid starts on the week's first day) */
static void cal_first(const struct datedata *t, int *y, int *m, int *d)
{
    *y = t->vy, *m = t->vm, *d = 1;
    int back = (weekday(*y, *m, 1) - t->firstdow + 7) % 7;
    if (!back)
        back = 7;                           /* (a whole week of the month before, as Windows's calendar) */
    add_days(y, m, d, -back);
}

static void cal_draw(const struct datedata *t, short x, short y, short w, short h, int foc, int dis)
{
    struct calgeo g;
    cal_geometry(w, h, &g);
    short ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK), grey = ax_pen(TC_MENU_DISABLED);
    ax_fill(x, y, w, h, ax_pen(TC_WINDOW));
    ax_frame(x, y, w, h, ax_pen(TC_SCROLL_LINE));
    char s[64];
    snprintf(s, sizeof(s), "%s %d", MONTHS[t->vm - 1], t->vy);
    ax_draw_text_in(x, (short)(y + 2), w, (short)g.head, s, ink, AX_TACENTER);
    ax_arrow((short)(x + 6), (short)(y + 2), 20, (short)g.head, AXS_LEFT, ink);
    ax_arrow((short)(x + w - 26), (short)(y + 2), 20, (short)g.head, AXS_RIGHT, ink);
    short gy = (short)(y + g.head);
    for (int k = 0; k < 7; k++)
        ax_draw_text_in((short)(x + g.x0 + k * g.cw), gy, (short)g.cw, (short)g.wd, DAYS[(t->firstdow + k) % 7], grey,
                        AX_TACENTER);
    ax_fill((short)(x + g.x0), (short)(gy + g.wd - 1), (short)(g.cw * 7), 1, ax_pen(TC_SCROLL_LINE));
    int dy, dm, dd, ty, tm, td;
    cal_first(t, &dy, &dm, &dd);
    today(&ty, &tm, &td);
    for (int r = 0; r < 6; r++)
        for (int k = 0; k < 7; k++) {
            short cx = (short)(x + g.x0 + k * g.cw), cy = (short)(gy + g.wd + 2 + r * g.ch);
            int sel = dy == t->y && dm == t->m && dd == t->d;
            short pen = dm == t->vm ? ink : grey;
            if (sel) {
                ax_fill((short)(cx + 1), cy, (short)(g.cw - 2), (short)g.ch, ax_pen(foc ? TC_SELECTED : TC_BUTTON_SELECTED));
                pen = ax_pen(foc ? TC_SELECTED_TEXT : TC_INK);
            }
            if (dy == ty && dm == tm && dd == td)
                ax_frame((short)(cx + 1), cy, (short)(g.cw - 2), (short)g.ch, ax_pen(TC_ACCENT));
            snprintf(s, sizeof(s), "%d", dd);
            ax_draw_text_in(cx, cy, (short)g.cw, (short)g.ch, s, pen, AX_TACENTER);
            if (sel && foc)
                ax_focus_rect((short)(cx + 2), (short)(cy + 1), (short)(g.cw - 4), (short)(g.ch - 2));
            add_days(&dy, &dm, &dd, 1);
        }
    snprintf(s, sizeof(s), "Today: %04d-%02d-%02d", ty, tm, td);
    ax_draw_text_in(x, (short)(y + h - g.foot), w, (short)g.foot, s, ink, AX_TACENTER);
}

/* what is at (rx, ry): 1 the month before, 2 the month after, 3 today, 4 a day (*y, *m, *d), 0 nothing */
static int cal_hit(const struct datedata *t, short w, short h, int rx, int ry, int *y, int *m, int *d)
{
    struct calgeo g;
    cal_geometry(w, h, &g);
    if (ry < g.head)
        return rx < 30 ? 1 : rx >= w - 30 ? 2 : 0;
    if (ry >= h - g.foot)
        return 3;
    int r = (ry - g.head - g.wd - 2) / g.ch, k = (rx - g.x0) / g.cw;
    if (ry < g.head + g.wd + 2 || r < 0 || r > 5 || k < 0 || k > 6)
        return 0;
    cal_first(t, y, m, d);
    add_days(y, m, d, r * 7 + k);
    return 4;
}

/* the calendar's keys: 1 the date moved */
static int cal_key(struct datedata *t, int scan, int ks)
{
    int y = t->y, m = t->m, d = t->d;
    switch (scan) {
    case 0x4B: add_days(&y, &m, &d, -1); break;
    case 0x4D: add_days(&y, &m, &d, 1); break;
    case 0x48: add_days(&y, &m, &d, -7); break;
    case 0x50: add_days(&y, &m, &d, 7); break;
    case 0x49: add_months(&y, &m, &d, (ks & AX_SSCTRL) ? -12 : -1); break;
    case 0x51: add_months(&y, &m, &d, (ks & AX_SSCTRL) ? 12 : 1); break;
    case 0x47: d = 1; break;
    case 0x4F: d = days_in(y, m); break;
    default: return 0;
    }
    t->y = y, t->m = m, t->d = d, t->vy = y, t->vm = m;
    return 1;
}

/* ---- TMonthCalendar --------------------------------------------------------------------------------------- */

static void cal_init(AxControl *c)
{
    struct datedata *t = calloc(1, sizeof(*t));
    init_date(t);
    c->ud = t;
    c->tab_stop = 1;
    c->width = 240, c->height = 200;
}

static void free_ud(AxControl *c)
{
    free(c->ud);
}

static void mc_draw(AxControl *c, short x, short y, short w, short h)
{
    cal_draw(c->ud, x, y, w, h, c->form->f->active == c, !ax_effectively_enabled(c));
}

static void date_changed(AxControl *c)
{
    ax_invalidate(c);
    ax_fire(c, EV_CHANGE);
}

static void mc_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct datedata *t = c->ud;
    if (ev != AXM_DOWN)
        return;
    int dy, dm, dd;
    switch (cal_hit(t, (short)c->width, (short)c->height, x, y, &dy, &dm, &dd)) {
    case 1: add_months(&t->vy, &t->vm, NULL, -1); ax_invalidate(c); break;
    case 2: add_months(&t->vy, &t->vm, NULL, 1); ax_invalidate(c); break;
    case 3: today(&t->y, &t->m, &t->d); t->vy = t->y, t->vm = t->m; date_changed(c); break;
    case 4:
        t->y = dy, t->m = dm, t->d = dd, t->vy = dy, t->vm = dm;
        date_changed(c);
        ax_fire(c, EV_CLICK);
        break;
    }
}

static int mc_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)ch;
    if (!cal_key(c->ud, key >> 8, ks))
        return 0;
    date_changed(c);
    return 1;
}

static void any_focus(AxControl *c, int on)
{
    (void)on;
    ax_invalidate(c);
}

const struct ax_class ax_calendar_class = { cal_init, free_ud, mc_draw, mc_mouse, mc_key, NULL, any_focus, 1 };

/* ---- TDateTimePicker -------------------------------------------------------------------------------------- */

static void dp_init(AxControl *c)
{
    struct datedata *t = calloc(1, sizeof(*t));
    init_date(t);
    c->ud = t;
    c->tab_stop = 1;
    c->width = 186, c->height = 23;
}

/* the parts' texts and their places (from x): 3 parts, separators between */
static void dp_parts(const struct datedata *t, char part[3][8], char *sep)
{
    if (t->kind == AX_DTKTIME) {
        snprintf(part[0], 8, "%02d", t->hh), snprintf(part[1], 8, "%02d", t->mi), snprintf(part[2], 8, "%02d", t->ss);
        *sep = ':';
    } else {
        snprintf(part[0], 8, "%04d", t->y), snprintf(part[1], 8, "%02d", t->m), snprintf(part[2], 8, "%02d", t->d);
        *sep = '-';
    }
}

static void dp_draw(AxControl *c, short x, short y, short w, short h)
{
    struct datedata *t = c->ud;
    int dis = !ax_effectively_enabled(c), foc = c->form->f->active == c;
    short bw = ax_sb_size();
    ax_part(AXP_COMBO_FRAME, (dis ? AXS_DISABLED : 0) | (foc ? AXS_FOCUSED : 0) | (ax_is_hot(c) ? AXS_HOT : 0), x, y, w, h);
    if (t->kind == AX_DTKTIME) {
        short h1 = (short)((h - 2) / 2);
        ax_part(AXP_SPIN, AXS_UP | (dis ? AXS_DISABLED : 0), (short)(x + w - bw - 1), (short)(y + 1), bw, h1);
        ax_part(AXP_SPIN, AXS_DOWN | (dis ? AXS_DISABLED : 0), (short)(x + w - bw - 1), (short)(y + 1 + h1), bw,
                (short)(h - 2 - h1));
    } else {
        ax_part(AXP_COMBO_BUTTON, dis ? AXS_DISABLED : 0, (short)(x + w - bw - 1), (short)(y + 1), bw, (short)(h - 2));
    }
    char part[3][8], sep, s[2];
    dp_parts(t, part, &sep);
    s[0] = sep, s[1] = 0;
    short tx = (short)(x + 5), ink = ax_pen(dis ? TC_MENU_DISABLED : TC_INK), th = (short)ax_line_height();
    short ty = (short)(y + (h - th) / 2);
    for (int k = 0; k < 3; k++) {
        short pw = (short)ax_text_width(part[k]);
        short pen = ink;
        if (foc && k == t->part && !dis) {
            ax_fill((short)(tx - 1), ty, (short)(pw + 2), th, ax_pen(TC_SELECTED));
            pen = ax_pen(TC_SELECTED_TEXT);
        }
        ax_draw_text(tx, ty, part[k], pen);
        tx = (short)(tx + pw + 1);
        if (k < 2) {
            ax_draw_text(tx, ty, s, ink);
            tx = (short)(tx + ax_text_width(s) + 1);
        }
    }
}

/* the part at rx (control-relative), -1 none */
static int dp_part_at(const struct datedata *t, int rx)
{
    char part[3][8], sep, s[2];
    dp_parts(t, part, &sep);
    s[0] = sep, s[1] = 0;
    int tx = 5;
    for (int k = 0; k < 3; k++) {
        int pw = ax_text_width(part[k]);
        if (rx < tx + pw + ax_text_width(s) / 2)
            return k;
        tx += pw + 1 + ax_text_width(s) + 1;
    }
    return 2;
}

/* the focused part moved by n (wrapping within its range) */
static void dp_step(AxControl *c, struct datedata *t, int n)
{
    if (t->kind == AX_DTKTIME) {
        int *v = t->part == 0 ? &t->hh : t->part == 1 ? &t->mi : &t->ss, mod = t->part == 0 ? 24 : 60;
        *v = ((*v + n) % mod + mod) % mod;
    } else if (t->part == 0) {
        t->y += n;
        if (t->d > days_in(t->y, t->m))
            t->d = days_in(t->y, t->m);
    } else if (t->part == 1) {
        t->m = ((t->m - 1 + n) % 12 + 12) % 12 + 1;
        if (t->d > days_in(t->y, t->m))
            t->d = days_in(t->y, t->m);
    } else {
        int dm = days_in(t->y, t->m);
        t->d = ((t->d - 1 + n) % dm + dm) % dm + 1;
    }
    t->vy = t->y, t->vm = t->m;
    t->typed = 0;
    date_changed(c);
}

/* a digit typed into the focused part: the part as the digits make it, the next part when it is full */
static void dp_digit(AxControl *c, struct datedata *t, int digit)
{
    int full = t->kind != AX_DTKTIME && t->part == 0 ? 4 : 2;
    int *v = t->kind == AX_DTKTIME ? (t->part == 0 ? &t->hh : t->part == 1 ? &t->mi : &t->ss)
           : t->part == 0 ? &t->y : t->part == 1 ? &t->m : &t->d;
    int nv = t->typed ? t->acc * 10 + digit : digit;
    t->typed++;
    int max = t->kind == AX_DTKTIME ? (t->part == 0 ? 23 : 59) : t->part == 0 ? 9999 : t->part == 1 ? 12
            : days_in(t->y, t->m);
    int min = t->kind == AX_DTKTIME ? 0 : 1;
    if (nv > max)
        nv = digit, t->typed = 1;
    t->acc = nv;
    if (nv < min) {                         /* not a value yet ("0" of "05"): the part waits for the next digit */
        ax_invalidate(c);
        return;
    }
    *v = nv;
    if (t->kind != AX_DTKTIME && t->d > days_in(t->y, t->m))
        t->d = days_in(t->y, t->m);
    if (t->typed >= full) {
        t->typed = 0;
        if (t->part < 2)
            t->part++;
    }
    if (t->kind != AX_DTKTIME && t->d < 1)
        t->d = 1;
    if (t->kind != AX_DTKTIME && t->m < 1 && !t->typed)
        t->m = 1;
    t->vy = t->y, t->vm = t->m < 1 ? 1 : t->m;
    date_changed(c);
}

/* the date picker's calendar, dropped down over the screen */
static struct datedata *g_drop;

static short drop_draw(PARMBLK *pb)
{
    if (g_drop)
        cal_draw(g_drop, pb->pb_x, pb->pb_y, pb->pb_w, pb->pb_h, 1, 0);
    return 0;
}

static void dp_drop(AxControl *c)
{
    struct datedata *t = c->ud;
    if (t->kind == AX_DTKTIME || g_drop || !c->form->f->whandle)
        return;
    struct datedata v = *t;
    v.vy = v.y, v.vm = v.m;
    short ax, ay, w = 240, h = 200;
    ax_abs_xy(c, &ax, &ay);
    short x = ax, y = (short)(ay + c->height);
    if (y + h > aes_screen_height())
        y = (short)(ay - h);
    OBJECT tr[1];
    USERBLK ub = { drop_draw, 0 };
    memset(tr, 0, sizeof(tr));
    tr[0].ob_next = tr[0].ob_head = tr[0].ob_tail = NIL;
    tr[0].ob_type = G_USERDEF, tr[0].ob_flags = OF_LASTOB, tr[0].ob_spec.userblk = &ub;
    tr[0].ob_x = x, tr[0].ob_y = y, tr[0].ob_width = w, tr[0].ob_height = h;
    g_drop = &v;
    ax_fire(c, EV_DROPDOWN);
    AX_SCREEN_KEEP(x, y, w, h, 1);
    objc_draw(tr, 0, 0, x, y, w, h);
    int chosen = 0;
    short mx, my, mb, ks, key, clk, msg[16];
    /* a press still held (the one that opened it, a month's arrow): its release first -- an AES answers "pressed" at
     * once while it is (GemX's) */
    graf_mkstate(&mx, &my, &mb, &ks);
    int held = mb & 1;
    for (;;) {
        short ev = evnt_multi(MU_BUTTON | MU_KEYBD, 1, 1, (short)(held ? 0 : 1), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg, 0,
                              &mx, &my, &mb, &ks, &key, &clk);
        if ((ev & MU_BUTTON) && held) {
            held = 0;
            ev &= ~MU_BUTTON;
        }
        if (ev & MU_KEYBD) {
            key = (short)ax_key_norm((uint16_t)key, ks);
            int scan = (key >> 8) & 0xFF;
            if (scan == 0x01)
                break;
            if (scan == 0x1C || scan == 0x72) {
                chosen = 1;
                break;
            }
            if (cal_key(&v, scan, ks))
                objc_draw(tr, 0, 0, x, y, w, h);
        }
        if (ev & MU_BUTTON) {
            if (mx < x || my < y || mx >= x + w || my >= y + h)
                break;
            int dy, dm, dd, hit = cal_hit(&v, w, h, mx - x, my - y, &dy, &dm, &dd);
            held = 1;
            if (hit == 1 || hit == 2) {
                add_months(&v.vy, &v.vm, NULL, hit == 1 ? -1 : 1);
                objc_draw(tr, 0, 0, x, y, w, h);
            } else if (hit == 3) {
                today(&v.y, &v.m, &v.d);
                chosen = 1;
                break;
            } else if (hit == 4) {
                v.y = dy, v.m = dm, v.d = dd;
                chosen = 1;
                break;
            }
        }
    }
    aes_screen_back();
    g_drop = NULL;
    ax_wait_release();                      /* (closed by a press: its release taken here) */
    if (chosen && (v.y != t->y || v.m != t->m || v.d != t->d)) {
        t->y = v.y, t->m = v.m, t->d = v.d, t->vy = v.y, t->vm = v.m;
        date_changed(c);
    }
    ax_fire(c, EV_CLOSEUP);
    ax_invalidate(c);
}

static void dp_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct datedata *t = c->ud;
    if (ev != AXM_DOWN)
        return;
    short bw = ax_sb_size();
    if (x >= c->width - bw - 1) {           /* the button: the calendar, or the time's up-down */
        if (t->kind == AX_DTKTIME)
            dp_step(c, t, y < c->height / 2 ? 1 : -1);
        else
            dp_drop(c);
        return;
    }
    t->part = dp_part_at(t, x);
    t->typed = 0;
    ax_invalidate(c);
}

static int dp_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct datedata *t = c->ud;
    int scan = key >> 8;
    if ((scan == 0x50 && (ks & AX_SSALT)) || scan == 0x3E) {    /* Alt+Down, F4: the calendar */
        dp_drop(c);
        return 1;
    }
    if (ks & AX_SSALT)
        return 0;
    switch (scan) {
    case 0x4B: if (t->part > 0) t->part--; t->typed = 0; ax_invalidate(c); return 1;
    case 0x4D: if (t->part < 2) t->part++; t->typed = 0; ax_invalidate(c); return 1;
    case 0x48: dp_step(c, t, 1); return 1;
    case 0x50: dp_step(c, t, -1); return 1;
    }
    if (ch >= '0' && ch <= '9') {
        dp_digit(c, t, (int)(ch - '0'));
        return 1;
    }
    if (ch == '-' || ch == ':' || ch == '/' || ch == '.') {     /* a separator: the next part */
        if (t->part < 2)
            t->part++;
        t->typed = 0;
        ax_invalidate(c);
        return 1;
    }
    return 0;
}

static void dp_focus(AxControl *c, int on)
{
    struct datedata *t = c->ud;
    if (on)
        t->part = 0;
    t->typed = 0;
    ax_invalidate(c);
}

const struct ax_class ax_picker_class = { dp_init, free_ud, dp_draw, dp_mouse, dp_key, NULL, dp_focus, 1 };

/* ---- the calls ------------------------------------------------------------------------------------------------ */

static struct datedata *dd(const AxControl *c)
{
    return c && (c->kind == AX_MONTHCALENDAR || c->kind == AX_DATETIMEPICKER) ? c->ud : NULL;
}

void ax_set_date(AxControl *c, int y, int m, int d)
{
    struct datedata *t = dd(c);
    if (!t || m < 1 || m > 12 || d < 1 || d > days_in(y, m))
        return;
    t->y = y, t->m = m, t->d = d, t->vy = y, t->vm = m;
    ax_invalidate(c);
}

void ax_date(const AxControl *c, int *y, int *m, int *d)
{
    struct datedata *t = dd(c);
    *y = t ? t->y : 0, *m = t ? t->m : 0, *d = t ? t->d : 0;
}

void ax_set_time(AxControl *c, int h, int m, int s)
{
    struct datedata *t = dd(c);
    if (!t || h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59)
        return;
    t->hh = h, t->mi = m, t->ss = s;
    ax_invalidate(c);
}

void ax_time(const AxControl *c, int *h, int *m, int *s)
{
    struct datedata *t = dd(c);
    *h = t ? t->hh : 0, *m = t ? t->mi : 0, *s = t ? t->ss : 0;
}

void ax_set_date_kind(AxControl *c, int kind)
{
    struct datedata *t = dd(c);
    if (t) {
        t->kind = kind;
        ax_invalidate(c);
    }
}

void ax_set_first_day_of_week(AxControl *c, int day)
{
    struct datedata *t = dd(c);
    if (t && day >= 0 && day < 7) {
        t->firstdow = day;
        ax_invalidate(c);
    }
}
