/* AESXCL on Windows: Windows's own month calendar and date picker over the components' (ax_nat.h).  They do their own
 * keys and presses (the form has had them first); a date the user gives comes back to the component.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef _WIN32
#include "ax_natw.h"

const wchar_t *axd_class(int what) { return what == AXN_CALENDAR ? MONTHCAL_CLASSW : DATETIMEPICK_CLASSW; }

DWORD axd_style(const struct ax_nat *n, DWORD *ex)
{
    struct nat_date d;
    DWORD s = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS;
    *ex = 0;
    axg_date(n->c, &d);
    if (n->what == AXN_CALENDAR)
        return s | (d.multi ? MCS_MULTISELECT : 0) | (d.week_numbers ? MCS_WEEKNUMBERS : 0) | (d.no_today ? MCS_NOTODAY : 0) |
               (d.no_circle ? MCS_NOTODAYCIRCLE : 0);
    return s | (d.is_time ? DTS_TIMEFORMAT : DTS_SHORTDATECENTURYFORMAT) | (d.updown && !d.is_time ? DTS_UPDOWN : 0) |
           (d.check ? DTS_SHOWNONE : 0);
}

static void to_system(SYSTEMTIME *t, int date, int time)
{
    ZeroMemory(t, sizeof(*t));
    t->wYear = (WORD)(date / 10000), t->wMonth = (WORD)(date / 100 % 100), t->wDay = (WORD)(date % 100);
    t->wHour = (WORD)(time / 10000), t->wMinute = (WORD)(time / 100 % 100), t->wSecond = (WORD)(time % 100);
}

static int date_of(const SYSTEMTIME *t) { return t->wYear * 10000 + t->wMonth * 100 + t->wDay; }

void axd_push(struct ax_nat *n)
{
    struct nat_date d, *has = &n->date;
    axg_date(n->c, &d);
    int cal = n->what == AXN_CALENDAR, first = !has->date;
    if (d.lo != has->lo || d.hi != has->hi) {
        SYSTEMTIME r[2];
        to_system(&r[0], d.lo ? d.lo : 17530101, 0), to_system(&r[1], d.hi ? d.hi : 99991231, 235959);
        SendMessageW(n->hw, cal ? MCM_SETRANGE : DTM_SETRANGE, (d.lo ? GDTR_MIN : 0) | (d.hi ? GDTR_MAX : 0), (LPARAM)r);
    }
    if (cal) {
        if (first || d.firstdow != has->firstdow)
            SendMessageW(n->hw, MCM_SETFIRSTDAYOFWEEK, 0, d.firstdow);
        if (d.multi && (first || d.many != has->many))
            SendMessageW(n->hw, MCM_SETMAXSELCOUNT, (WPARAM)(d.many > 0 ? d.many : 31), 0);
        if (d.date != has->date || d.last != has->last) {
            SYSTEMTIME r[2];
            to_system(&r[0], d.date, 0), to_system(&r[1], d.last > d.date ? d.last : d.date, 0);
            if (d.multi)
                SendMessageW(n->hw, MCM_SETSELRANGE, 0, (LPARAM)r);
            else
                SendMessageW(n->hw, MCM_SETCURSEL, 0, (LPARAM)r);
        }
    } else {
        const char *f = d.format ? d.format : "";
        if (!n->format || strcmp(n->format, f)) {
            wchar_t *w = *f ? axn_wide(f, (long)strlen(f), 0) : NULL;
            SendMessageW(n->hw, DTM_SETFORMATW, 0, (LPARAM)w);
            free(w);
            free(n->format);
            n->format = _strdup(f);
        }
        if (first || d.date != has->date || d.time != has->time || d.unchecked != has->unchecked) {
            SYSTEMTIME t;
            to_system(&t, d.date, d.time);
            SendMessageW(n->hw, DTM_SETSYSTEMTIME, GDT_VALID, (LPARAM)&t);
            if (d.check && d.unchecked)
                SendMessageW(n->hw, DTM_SETSYSTEMTIME, GDT_NONE, (LPARAM)&t);
        }
    }
    *has = d;
    has->format = NULL;
}

int axd_notify(struct ax_nat *n, NMHDR *h, LRESULT *r)
{
    *r = 0;
    if (n->pushing)
        return 0;
    switch (h->code) {
    case MCN_SELCHANGE: {
        NMSELCHANGE *s = (NMSELCHANGE *)h;
        int a = date_of(&s->stSelStart), b = n->date.multi ? date_of(&s->stSelEnd) : 0;
        if (a == n->date.date && b == n->date.last)
            break;                          /* (told again now and then, of itself) */
        n->date.date = a, n->date.last = b;
        axg_date_told(n->c, a, b, -1, 0);
        axg_later(n->c, AXG_DATE);
        break;
    }
    case MCN_SELECT:
        axg_later(n->c, AXG_LIST);          /* (chosen with the mouse: a click) */
        break;
    case DTN_DATETIMECHANGE: {
        NMDATETIMECHANGE *s = (NMDATETIMECHANGE *)h;
        int none = s->dwFlags == GDT_NONE, date = none ? n->date.date : date_of(&s->st);
        int time = none ? n->date.time : s->st.wHour * 10000 + s->st.wMinute * 100 + s->st.wSecond;
        if (date == n->date.date && time == n->date.time && none == n->date.unchecked)
            break;                          /* (it tells each twice) */
        n->date.date = date, n->date.time = time, n->date.unchecked = none;
        axg_date_told(n->c, date, 0, time, none);
        axg_later(n->c, AXG_DATE);
        break;
    }
    case DTN_DROPDOWN:
        axg_later(n->c, AXG_DATEDROP);
        break;
    case DTN_CLOSEUP:
        axg_later(n->c, AXG_CLOSEUP);
        break;
    }
    return 0;
}
#endif
