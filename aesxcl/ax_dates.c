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
#ifdef _WIN32
#include "ax_nat.h"
#endif

struct datedata {
    int y, m, d, hh, mi, ss;
    int kind, firstdow;                     /* firstdow: 0 Monday ... 6 Sunday */
    int vy, vm;                             /* the month a calendar shows */
    int part, typed, acc;                   /* a picker's focused part; digits typed into it so far, their number */
    AxControl *c;                           /* whose it is: its AM_* (ax_more.c) */
    char *format;                           /* a picker's Format; NULL: its kind's */
    int from;                               /* a calendar's MultiSelect: the day the mouse went down on */
};

#define YMD(y, m, d) ((y) * 10000 + (m) * 100 + (d))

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

/* a day the control's MinDate and MaxDate let in */
static int allowed(const struct datedata *t, int ymd)
{
    int lo = ax_more(t->c, AM_MINDATE), hi = ax_more(t->c, AM_MAXDATE);
    return !(lo && ymd < lo) && !(hi && ymd > hi);
}

static void keep_in(struct datedata *t)
{
    int ymd = YMD(t->y, t->m, t->d), lo = ax_more(t->c, AM_MINDATE), hi = ax_more(t->c, AM_MAXDATE);
    int to = lo && ymd < lo ? lo : hi && ymd > hi ? hi : ymd;
    if (to != ymd)
        t->y = to / 10000, t->m = to / 100 % 100, t->d = to % 100, t->vy = t->y, t->vm = t->m;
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
    int head, wd, foot, cw, ch, x0, weeks;  /* weeks: the week numbers' column, x0 the first day's */
};

static void cal_geometry(const struct datedata *t, short w, short h, struct calgeo *g)
{
    int lh = ax_line_height();
    g->head = lh + 12, g->wd = lh + 4, g->foot = ax_more(t->c, AM_NOTODAY) ? 4 : lh + 8;
    g->weeks = ax_more(t->c, AM_WEEKNUMBERS);
    g->cw = (w - 8) / (g->weeks ? 8 : 7);
    g->ch = (h - g->head - g->wd - g->foot - 4) / 6;
    if (g->ch < lh)
        g->ch = lh;
    g->x0 = g->weeks ? (w - g->cw * 8) / 2 + g->cw : (w - g->cw * 7) / 2;
}

/* ISO 8601's week of a day: its Thursday's */
static int week_of(int y, int m, int d)
{
    int n = 0;
    add_days(&y, &m, &d, 3 - weekday(y, m, d));
    for (int i = 1; i < m; i++)
        n += days_in(y, i);
    return (n + d - 1) / 7 + 1;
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
    cal_geometry(t, w, h, &g);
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
    int last = ax_more(t->c, AM_MULTISELECT) ? ax_more(t->c, AM_ENDDATE) : 0, first = YMD(t->y, t->m, t->d);
    for (int r = 0; r < 6; r++) {
        if (g.weeks) {
            snprintf(s, sizeof(s), "%d", week_of(dy, dm, dd));
            ax_draw_text_in((short)(x + g.x0 - g.cw), (short)(gy + g.wd + 2 + r * g.ch), (short)g.cw, (short)g.ch, s, grey, AX_TACENTER);
        }
        for (int k = 0; k < 7; k++) {
            short cx = (short)(x + g.x0 + k * g.cw), cy = (short)(gy + g.wd + 2 + r * g.ch);
            int ymd = YMD(dy, dm, dd), sel = ymd == first || (ymd > first && ymd <= last);
            short pen = dm == t->vm && allowed(t, ymd) ? ink : grey;
            if (sel) {
                ax_fill((short)(cx + 1), cy, (short)(g.cw - 2), (short)g.ch, ax_pen(foc ? TC_SELECTED : TC_BUTTON_SELECTED));
                pen = ax_pen(foc ? TC_SELECTED_TEXT : TC_INK);
            }
            if (dy == ty && dm == tm && dd == td && !ax_more(t->c, AM_NOTODAYCIRCLE))
                ax_frame((short)(cx + 1), cy, (short)(g.cw - 2), (short)g.ch, ax_pen(TC_ACCENT));
            snprintf(s, sizeof(s), "%d", dd);
            ax_draw_text_in(cx, cy, (short)g.cw, (short)g.ch, s, pen, AX_TACENTER);
            if (sel && foc)
                ax_focus_rect((short)(cx + 2), (short)(cy + 1), (short)(g.cw - 4), (short)(g.ch - 2));
            add_days(&dy, &dm, &dd, 1);
        }
    }
    if (ax_more(t->c, AM_NOTODAY))
        return;
    snprintf(s, sizeof(s), "Today: %04d-%02d-%02d", ty, tm, td);
    ax_draw_text_in(x, (short)(y + h - g.foot), w, (short)g.foot, s, ink, AX_TACENTER);
}

/* what is at (rx, ry): 1 the month before, 2 the month after, 3 today, 4 a day (*y, *m, *d), 0 nothing */
static int cal_hit(const struct datedata *t, short w, short h, int rx, int ry, int *y, int *m, int *d)
{
    struct calgeo g;
    cal_geometry(t, w, h, &g);
    if (ry < g.head)
        return rx < 30 ? 1 : rx >= w - 30 ? 2 : 0;
    if (ry >= h - g.foot)
        return ax_more(t->c, AM_NOTODAY) ? 0 : 3;
    int r = (ry - g.head - g.wd - 2) / g.ch, k = (rx - g.x0) / g.cw;
    if (ry < g.head + g.wd + 2 || r < 0 || r > 5 || k < 0 || k > 6)
        return 0;
    cal_first(t, y, m, d);
    add_days(y, m, d, r * 7 + k);
    return allowed(t, YMD(*y, *m, *d)) ? 4 : 0;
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
    keep_in(t);
    return 1;
}

/* ---- TMonthCalendar --------------------------------------------------------------------------------------- */

static void cal_init(AxControl *c)
{
    struct datedata *t = calloc(1, sizeof(*t));
    init_date(t);
    t->c = c;
    c->ud = t;
    c->tab_stop = 1;
    c->width = 240, c->height = 200;
}

static void free_ud(AxControl *c)
{
    free(((struct datedata *)c->ud)->format);
    free(c->ud);
}

static void mc_draw(AxControl *c, short x, short y, short w, short h)
{
    cal_draw(c->ud, x, y, w, h, ax_has_keys(c), !ax_effectively_enabled(c));
}

static void date_changed(AxControl *c)
{
    struct datedata *t = c->ud;
    if (t->m >= 1 && !t->typed)
        keep_in(t);
    if (c->kind == AX_DATETIMEPICKER)       /* (changed: it is a date again) */
        ax_more_put(c, AM_UNCHECKED, 0);
    ax_invalidate(c);
    ax_fire(c, EV_CHANGE);
}

static void mc_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct datedata *t = c->ud;
    int dy, dm, dd;
    if (ax_nat_pointed(c, ev == AXM_UP))
        return;                             /* (Windows's own does it) */
    if (ev == AXM_HOLD && t->from && ax_more(c, AM_MULTISELECT) &&
        cal_hit(t, (short)c->width, (short)c->height, x, y, &dy, &dm, &dd) == 4) {    /* the days from where it went down */
        int at = YMD(dy, dm, dd), a = at < t->from ? at : t->from, b = at < t->from ? t->from : at;
        if (a != YMD(t->y, t->m, t->d) || b != ax_more(c, AM_ENDDATE)) {
            t->y = a / 10000, t->m = a / 100 % 100, t->d = a % 100;
            ax_more_put(c, AM_ENDDATE, b);
            date_changed(c);
        }
        return;
    }
    if (ev != AXM_DOWN)
        return;
    t->from = 0;
    switch (cal_hit(t, (short)c->width, (short)c->height, x, y, &dy, &dm, &dd)) {
    case 1: add_months(&t->vy, &t->vm, NULL, -1); ax_invalidate(c); break;
    case 2: add_months(&t->vy, &t->vm, NULL, 1); ax_invalidate(c); break;
    case 3: today(&t->y, &t->m, &t->d); t->vy = t->y, t->vm = t->m; date_changed(c); break;
    case 4:
        t->y = dy, t->m = dm, t->d = dd, t->vy = dy, t->vm = dm;
        t->from = YMD(dy, dm, dd);
        ax_more_put(c, AM_ENDDATE, ax_more(c, AM_MULTISELECT) ? t->from : 0);
        date_changed(c);
        ax_fire(c, EV_CLICK);
        break;
    }
}

static int mc_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct datedata *t = c->ud;
    if (ax_nat_own_key(c, key, ks, ch))
        return 1;
    if (!cal_key(t, key >> 8, ks))
        return 0;
    if (ax_more(c, AM_MULTISELECT))
        ax_more_put(c, AM_ENDDATE, YMD(t->y, t->m, t->d));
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
    t->c = c;
    c->ud = t;
    c->tab_stop = 1;
    c->width = 186, c->height = 23;
}

/* a picker's text in parts, as its Format says (Windows's words: yyyy yy M MM MMM MMMM d dd ddd dddd h hh H HH m mm s ss
 * t tt, 'text' as it is): k the part's letter, 0 what is not changed */
struct dpart {
    char k, two;                            /* two: a year of two digits */
    char text[24];
};

static int dp_parts(const struct datedata *t, struct dpart *p, int room)
{
    const char *f = t->format ? t->format : t->kind == AX_DTKTIME ? "HH:mm:ss" : "yyyy-MM-dd";
    int n = 0, h12 = t->hh % 12 ? t->hh % 12 : 12;
    while (*f && n < room) {
        struct dpart *q = &p[n++];
        int len = 1;
        while (f[len] == *f)
            len++;
        q->k = *f, q->two = 0;
        size_t sz = sizeof(q->text);
        switch (*f) {
        case 'y':
            q->two = len < 3;
            len < 3 ? snprintf(q->text, sz, "%02d", t->y % 100) : snprintf(q->text, sz, "%04d", t->y);
            break;
        case 'M':
            if (len > 2)
                snprintf(q->text, sz, len > 3 ? "%s" : "%.3s", MONTHS[(t->m + 11) % 12]);
            else
                snprintf(q->text, sz, len > 1 ? "%02d" : "%d", t->m);
            break;
        case 'd':
            if (len > 2) {
                static const char *full[7] = { "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday" };
                q->k = 0;
                snprintf(q->text, sz, len > 3 ? "%s" : "%.3s", full[weekday(t->y, t->m < 1 ? 1 : t->m, t->d)]);
            } else
                snprintf(q->text, sz, len > 1 ? "%02d" : "%d", t->d);
            break;
        case 'H': snprintf(q->text, sz, len > 1 ? "%02d" : "%d", t->hh); break;
        case 'h': snprintf(q->text, sz, len > 1 ? "%02d" : "%d", h12); break;
        case 'm': snprintf(q->text, sz, len > 1 ? "%02d" : "%d", t->mi); break;
        case 's': snprintf(q->text, sz, len > 1 ? "%02d" : "%d", t->ss); break;
        case 't': snprintf(q->text, sz, "%.*s", len > 1 ? 2 : 1, t->hh < 12 ? "AM" : "PM"); break;
        default: {
            size_t at = 0;
            q->k = 0, len = 0;
            while (f[len] && !strchr("yMdHhmst", f[len]))
                if (f[len] == '\'') {
                    for (len++; f[len] && f[len] != '\''; len++)
                        if (at < sz - 1)
                            q->text[at++] = f[len];
                    len += f[len] != 0;
                } else {
                    if (at < sz - 1)
                        q->text[at++] = f[len];
                    len++;
                }
            q->text[at] = 0;
        }
        }
        f += len;
    }
    return n;
}

#define DPARTS  16

/* the k'th part that can be changed: its letter (0 none), *two */
static char dp_kind(const struct datedata *t, int k, int *two)
{
    struct dpart p[DPARTS];
    for (int i = 0, n = dp_parts(t, p, DPARTS); i < n; i++)
        if (p[i].k && k-- == 0) {
            if (two)
                *two = p[i].two;
            return p[i].k;
        }
    return 0;
}

static int dp_spin(const struct datedata *t) { return t->kind == AX_DTKTIME || ax_more(t->c, AM_UPDOWN); }
static int dp_left(const AxControl *c) { return ax_more(c, AM_SHOWCHECK) ? 5 + c->height - 6 + 4 : 5; }

static void dp_draw(AxControl *c, short x, short y, short w, short h)
{
    struct datedata *t = c->ud;
    int dis = !ax_effectively_enabled(c), foc = ax_has_keys(c), box = ax_more(c, AM_SHOWCHECK);
    int off = box && ax_more(c, AM_UNCHECKED);
    short bw = ax_sb_size();
    ax_part(AXP_COMBO_FRAME, (dis ? AXS_DISABLED : 0) | (foc ? AXS_FOCUSED : 0) | (ax_is_hot(c) ? AXS_HOT : 0), x, y, w, h);
    if (dp_spin(t)) {
        short h1 = (short)((h - 2) / 2);
        ax_part(AXP_SPIN, AXS_UP | (dis ? AXS_DISABLED : 0), (short)(x + w - bw - 1), (short)(y + 1), bw, h1);
        ax_part(AXP_SPIN, AXS_DOWN | (dis ? AXS_DISABLED : 0), (short)(x + w - bw - 1), (short)(y + 1 + h1), bw,
                (short)(h - 2 - h1));
    } else {
        ax_part(AXP_COMBO_BUTTON, dis ? AXS_DISABLED : 0, (short)(x + w - bw - 1), (short)(y + 1), bw, (short)(h - 2));
    }
    if (box)
        ax_check_mark(c, x + 5, y + 3, h - 6, !off);
    struct dpart p[DPARTS];
    int n = dp_parts(t, p, DPARTS), at = 0;
    short tx = (short)(x + dp_left(c)), ink = ax_pen(dis || off ? TC_MENU_DISABLED : TC_INK), th = (short)ax_line_height();
    short ty = (short)(y + (h - th) / 2);
    ax_clip_push(x, y, (short)(w - bw - 2), h);
    for (int k = 0; k < n; k++) {
        short pw = (short)ax_text_width(p[k].text), pen = ink;
        if (p[k].k && at++ == t->part && foc && !dis && !off) {
            ax_fill((short)(tx - 1), ty, (short)(pw + 2), th, ax_pen(TC_SELECTED));
            pen = ax_pen(TC_SELECTED_TEXT);
        }
        ax_draw_text(tx, ty, p[k].text, pen);
        tx = (short)(tx + pw + 1);
    }
    ax_clip_pop();
}

/* the part to be changed at rx (control-relative): the nearest one */
static int dp_part_at(const struct datedata *t, int rx)
{
    struct dpart p[DPARTS];
    int tx = dp_left(t->c), at = -1;
    for (int k = 0, n = dp_parts(t, p, DPARTS); k < n; k++) {
        int pw = ax_text_width(p[k].text);
        if (p[k].k)
            at++;
        if (at >= 0 && rx < tx + (p[k].k ? pw : pw / 2))
            return at;
        tx += pw + 1;
    }
    return at < 0 ? 0 : at;
}

/* the focused part moved by n (wrapping within its range) */
static void dp_step(AxControl *c, struct datedata *t, int n)
{
    int dm;
    switch (dp_kind(t, t->part, NULL)) {
    case 'H': case 'h': t->hh = ((t->hh + n) % 24 + 24) % 24; break;
    case 'm': t->mi = ((t->mi + n) % 60 + 60) % 60; break;
    case 's': t->ss = ((t->ss + n) % 60 + 60) % 60; break;
    case 't': t->hh = (t->hh + 12) % 24; break;
    case 'y': t->y += n; break;
    case 'M': t->m = ((t->m - 1 + n) % 12 + 12) % 12 + 1; break;
    case 'd':
        dm = days_in(t->y, t->m);
        t->d = ((t->d - 1 + n) % dm + dm) % dm + 1;
        break;
    default: return;
    }
    if (t->d > days_in(t->y, t->m))
        t->d = days_in(t->y, t->m);
    t->vy = t->y, t->vm = t->m;
    t->typed = 0;
    date_changed(c);
}

/* a digit typed into the focused part: the part as the digits make it, the next part when it is full */
static void dp_digit(AxControl *c, struct datedata *t, int digit)
{
    int two = 0, k = dp_kind(t, t->part, &two), full = k == 'y' && !two ? 4 : 2, min = 0, max;
    if (!k || k == 't')
        return;
    int nv = t->typed ? t->acc * 10 + digit : digit;
    t->typed++;
    switch (k) {
    case 'y': min = 1, max = two ? 99 : 9999; break;
    case 'M': min = 1, max = 12; break;
    case 'd': min = 1, max = days_in(t->y, t->m < 1 ? 1 : t->m); break;
    case 'H': max = 23; break;
    case 'h': min = 1, max = 12; break;
    default: max = 59; break;
    }
    if (nv > max)
        nv = digit, t->typed = 1;
    t->acc = nv;
    if (nv < min) {                         /* not a value yet ("0" of "05"): the part waits for the next digit */
        ax_invalidate(c);
        return;
    }
    switch (k) {
    case 'y': t->y = two ? 2000 + nv : nv; break;
    case 'M': t->m = nv; break;
    case 'd': t->d = nv; break;
    case 'H': t->hh = nv; break;
    case 'h': t->hh = nv % 12 + (t->hh >= 12 ? 12 : 0); break;
    case 'm': t->mi = nv; break;
    case 's': t->ss = nv; break;
    }
    if (t->d > days_in(t->y, t->m))
        t->d = days_in(t->y, t->m);
    if (t->typed >= full) {
        t->typed = 0;
        if (dp_kind(t, t->part + 1, NULL))
            t->part++;
    }
    t->vy = t->y, t->vm = t->m;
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
    if (dp_spin(t) || g_drop || !c->form->f->whandle)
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
                keep_in(&v);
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

/* its check box: no date while it is empty */
static void dp_check(AxControl *c)
{
    ax_more_put(c, AM_UNCHECKED, !ax_more(c, AM_UNCHECKED));
    ax_invalidate(c);
    ax_fire(c, EV_CHANGE);
}

static void dp_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct datedata *t = c->ud;
    if (ax_nat_pointed(c, ev == AXM_UP) || ev != AXM_DOWN)
        return;
    short bw = ax_sb_size();
    if (x >= c->width - bw - 1) {           /* the button: the calendar, or the time's up-down */
        if (dp_spin(t))
            dp_step(c, t, y < c->height / 2 ? 1 : -1);
        else
            dp_drop(c);
        return;
    }
    if (ax_more(c, AM_SHOWCHECK) && x < dp_left(c) - 2) {
        dp_check(c);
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
    if (scan != 0x1C && scan != 0x72 && scan != 0x01 && scan != 0x0F && ax_nat_own_key(c, key, ks, ch))
        return 1;
    if ((scan == 0x50 && (ks & AX_SSALT)) || scan == 0x3E) {    /* Alt+Down, F4: the calendar */
        dp_drop(c);
        return 1;
    }
    if (ks & AX_SSALT)
        return 0;
    switch (scan) {
    case 0x4B: if (t->part > 0) t->part--; t->typed = 0; ax_invalidate(c); return 1;
    case 0x4D: if (dp_kind(t, t->part + 1, NULL)) t->part++; t->typed = 0; ax_invalidate(c); return 1;
    case 0x48: dp_step(c, t, 1); return 1;
    case 0x50: dp_step(c, t, -1); return 1;
    }
    if (ch == ' ' && ax_more(c, AM_SHOWCHECK)) {
        dp_check(c);
        return 1;
    }
    if (ch >= '0' && ch <= '9') {
        dp_digit(c, t, (int)(ch - '0'));
        return 1;
    }
    if (ch == '-' || ch == ':' || ch == '/' || ch == '.') {     /* a separator: the next part */
        if (dp_kind(t, t->part + 1, NULL))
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
    keep_in(t);
    ax_invalidate(c);
}

void ax_set_date_format(AxControl *c, const char *format)
{
    struct datedata *t = dd(c);
    if (!t)
        return;
    free(t->format);
    t->format = format && *format ? ax_strdup(format) : NULL;
    t->part = 0;
    ax_invalidate(c);
}

const char *ax_date_format(const AxControl *c)
{
    struct datedata *t = dd(c);
    return t && t->format ? t->format : "";
}

/* MinDate or MaxDate was set: the date within them */
void ax_date_limits(AxControl *c)
{
    if (dd(c))
        keep_in(dd(c));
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

#ifdef _WIN32
/* ---- what Windows's own controls ask for and tell (ax_nat.h) ---- */

void axg_date(AxControl *c, struct nat_date *d)
{
    struct datedata *t = c->ud;
    memset(d, 0, sizeof(*d));
    d->date = YMD(t->y, t->m < 1 ? 1 : t->m, t->d), d->time = YMD(t->hh, t->mi, t->ss);
    d->lo = ax_more(c, AM_MINDATE), d->hi = ax_more(c, AM_MAXDATE), d->firstdow = t->firstdow;
    d->multi = ax_more(c, AM_MULTISELECT), d->last = d->multi ? ax_more(c, AM_ENDDATE) : 0;
    if (d->multi && d->last < d->date)
        d->last = d->date;
    d->week_numbers = ax_more(c, AM_WEEKNUMBERS), d->no_today = ax_more(c, AM_NOTODAY);
    d->no_circle = ax_more(c, AM_NOTODAYCIRCLE), d->is_time = t->kind == AX_DTKTIME, d->updown = ax_more(c, AM_UPDOWN);
    d->check = ax_more(c, AM_SHOWCHECK), d->unchecked = ax_more(c, AM_UNCHECKED), d->format = t->format;
}

void axg_date_told(AxControl *c, int date, int last, int time, int unchecked)
{
    struct datedata *t = c->ud;
    t->y = date / 10000, t->m = date / 100 % 100, t->d = date % 100, t->vy = t->y, t->vm = t->m, t->typed = 0;
    if (time >= 0)
        t->hh = time / 10000, t->mi = time / 100 % 100, t->ss = time % 100;
    if (c->kind == AX_MONTHCALENDAR)
        ax_more_put(c, AM_ENDDATE, ax_more(c, AM_MULTISELECT) ? last : 0);
    else
        ax_more_put(c, AM_UNCHECKED, unchecked);
}
#endif
