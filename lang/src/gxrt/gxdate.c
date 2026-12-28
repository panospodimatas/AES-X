/*
 * AES-X
 * gxrt: dates
 *
 * A Date is VB6's: days since 30 December 1899, the fraction the time of day.
 * Before 1899 the whole part is negative and the fraction still counts forward
 * (-1.25 is 29 December 1899, 6:00). Text and names are the locale's, as in VB6;
 * #date# literals and Write # are not.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#endif

static const char *i_MONTHS[12] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};

/*---------------------------------------------------------------------------*/

long i_days(long y, int m, int d)
{
    long era, yoe, doy, doe;
    y -= m <= 2;
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = y - era * 400;
    doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468 + 25569; /* from 30 December 1899 */
}

/*---------------------------------------------------------------------------*/

void i_civil(long days, long *y, int *m, int *d)
{
    long z = days - 25569 + 719468, era, doe, yoe, doy, mp;
    era = (z >= 0 ? z : z - 146096) / 146097;
    doe = z - era * 146097;
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp = (5 * doy + 2) / 153;
    *d = (int)(doy - (153 * mp + 2) / 5 + 1);
    *m = (int)(mp < 10 ? mp + 3 : mp - 9);
    *y = yoe + era * 400 + (*m <= 2);
}

/*---------------------------------------------------------------------------*/

static int i_mdays(long y, int m)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        return 29;
    return days[m - 1];
}

/*---------------------------------------------------------------------------*/

/* The day and the seconds of the day */
static void i_split(double d, long *day, long *secs)
{
    double whole = trunc(d), frac = fabs(d - whole);
    long s = (long)floor(frac * 86400.0 + 0.5);
    *day = (long)whole;
    if (s >= 86400)
    {
        s -= 86400;
        *day += d < 0 ? -1 : 1;
    }
    *secs = s;
}

/*---------------------------------------------------------------------------*/

static double i_join(long day, double frac)
{
    return day < 0 ? (double)day - frac : (double)day + frac;
}

/*---------------------------------------------------------------------------*/

/* Seconds on one line, whatever the sign of the day */
static double i_linear(double d)
{
    long day, secs;
    i_split(d, &day, &secs);
    return (double)day * 86400.0 + (double)secs;
}

/*---------------------------------------------------------------------------*/

static double i_unlinear(double s)
{
    double day = floor(s / 86400.0);
    double secs = s - day * 86400.0;
    return i_join((long)day, secs / 86400.0);
}

/*---------------------------------------------------------------------------*/

double gx_d2date(double d)
{
    if (d < -657434.0 || d >= 2958466.0)
        gx_err(6);
    return d;
}

/*---------------------------------------------------------------------------*/

double gx_now(void)
{
#if defined(_WIN32)
    SYSTEMTIME t;
    GetLocalTime(&t);
    return i_join(i_days(t.wYear, t.wMonth, t.wDay), (t.wHour * 3600 + t.wMinute * 60 + t.wSecond) / 86400.0);
#else
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    return i_join(i_days(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday), (tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec) / 86400.0);
#endif
}

/*---------------------------------------------------------------------------*/

double gx_today(void)
{
    return trunc(gx_now());
}

/*---------------------------------------------------------------------------*/

double gx_time(void)
{
    double n = gx_now();
    return n - trunc(n);
}

/*---------------------------------------------------------------------------*/

/* Months and days out of range carry over, as VB6's DateSerial does */
double gx_dateserial(int32_t y, int32_t m, int32_t d)
{
    long yy = y;
    int64_t mm;
    if (yy >= 0 && yy < 30)
        yy += 2000;
    else if (yy >= 30 && yy < 100)
        yy += 1900;
    mm = (int64_t)yy * 12 + (m - 1);
    yy = (long)(mm >= 0 ? mm / 12 : -((-mm + 11) / 12));
    m = (int32_t)(mm - (int64_t)yy * 12) + 1;
    if (yy < 100 || yy > 9999)
        gx_err(5);
    return gx_d2date((double)(i_days(yy, m, 1) + (d - 1)));
}

/*---------------------------------------------------------------------------*/

double gx_timeserial(int32_t h, int32_t m, int32_t s)
{
    double secs = (double)h * 3600.0 + (double)m * 60.0 + (double)s;
    return i_unlinear(secs);
}

/*---------------------------------------------------------------------------*/

static void i_parts(double d, long *y, int *m, int *dd, int *h, int *n, int *s)
{
    long day, secs;
    i_split(d, &day, &secs);
    i_civil(day, y, m, dd);
    *h = (int)(secs / 3600);
    *n = (int)(secs / 60 % 60);
    *s = (int)(secs % 60);
}

/*---------------------------------------------------------------------------*/

int16_t gx_year(double d)
{
    long y;
    int m, dd, h, n, s;
    i_parts(d, &y, &m, &dd, &h, &n, &s);
    return (int16_t)y;
}

/*---------------------------------------------------------------------------*/

int16_t gx_month(double d)
{
    long y;
    int m, dd, h, n, s;
    i_parts(d, &y, &m, &dd, &h, &n, &s);
    return (int16_t)m;
}

/*---------------------------------------------------------------------------*/

int16_t gx_day(double d)
{
    long y;
    int m, dd, h, n, s;
    i_parts(d, &y, &m, &dd, &h, &n, &s);
    return (int16_t)dd;
}

/*---------------------------------------------------------------------------*/

int16_t gx_hour(double d)
{
    long y;
    int m, dd, h, n, s;
    i_parts(d, &y, &m, &dd, &h, &n, &s);
    return (int16_t)h;
}

/*---------------------------------------------------------------------------*/

int16_t gx_minute(double d)
{
    long y;
    int m, dd, h, n, s;
    i_parts(d, &y, &m, &dd, &h, &n, &s);
    return (int16_t)n;
}

/*---------------------------------------------------------------------------*/

int16_t gx_second(double d)
{
    long y;
    int m, dd, h, n, s;
    i_parts(d, &y, &m, &dd, &h, &n, &s);
    return (int16_t)s;
}

/*---------------------------------------------------------------------------*/

/* 1 for the first day of the week (vbSunday 1 ... vbSaturday 7; 0 is Sunday here) */
static int i_weekday(long day, int32_t first)
{
    int w = (int)(((day % 7) + 7 + 6) % 7) + 1; /* 1899-12-30 was a Saturday */
    if (first < 0 || first > 7)
        gx_err(5);
    if (first == 0)
        first = 1;
    return (w - first + 7) % 7 + 1;
}

/*---------------------------------------------------------------------------*/

int16_t gx_weekday(double d, int32_t first)
{
    long day, secs;
    i_split(d, &day, &secs);
    return (int16_t)i_weekday(day, first);
}

/*---------------------------------------------------------------------------*/

/* "yyyy", "q", "m", "y", "d", "w", "ww", "h", "n", "s" */
static int i_interval(GxStr s)
{
    static const char *names[] = {"yyyy", "q", "m", "y", "d", "w", "ww", "h", "n", "s", NULL};
    char lower[8];
    int i;
    if (s == NULL || s->len > 4)
        gx_err(5);
    for (i = 0; i < s->len; ++i)
        lower[i] = (char)(s->s[i] >= 'A' && s->s[i] <= 'Z' ? s->s[i] - 'A' + 'a' : s->s[i]);
    lower[s->len] = '\0';
    for (i = 0; names[i] != NULL; ++i)
    {
        if (strcmp(lower, names[i]) == 0)
            return i;
    }
    gx_err(5);
}

/*---------------------------------------------------------------------------*/

static double i_add_months(double d, int64_t months)
{
    long y, day, secs;
    int m, dd, last;
    int64_t mm;
    i_split(d, &day, &secs);
    i_civil(day, &y, &m, &dd);
    mm = (int64_t)y * 12 + (m - 1) + months;
    if (mm < 100 * 12 || mm > 9999 * 12 + 11)
        gx_err(5);
    y = (long)(mm / 12);
    m = (int)(mm % 12) + 1;
    last = i_mdays(y, m);
    if (dd > last)
        dd = last;
    return gx_d2date(i_join(i_days(y, m, dd), (double)secs / 86400.0));
}

/*---------------------------------------------------------------------------*/

double gx_dateadd(GxStr interval, double n, double d)
{
    int64_t k = (int64_t)trunc(n);
    switch (i_interval(interval))
    {
    case 0:
        return i_add_months(d, k * 12);
    case 1:
        return i_add_months(d, k * 3);
    case 2:
        return i_add_months(d, k);
    case 3:
    case 4:
    case 5:
        return gx_d2date(i_unlinear(i_linear(d) + (double)k * 86400.0));
    case 6:
        return gx_d2date(i_unlinear(i_linear(d) + (double)k * 7 * 86400.0));
    case 7:
        return gx_d2date(i_unlinear(i_linear(d) + (double)k * 3600.0));
    case 8:
        return gx_d2date(i_unlinear(i_linear(d) + (double)k * 60.0));
    default:
        return gx_d2date(i_unlinear(i_linear(d) + (double)k));
    }
}

/*---------------------------------------------------------------------------*/

/* The week a day is in, weeks starting on first */
static long i_week(long day, int32_t first)
{
    long w = day - (i_weekday(day, first) - 1);
    return w >= 0 ? w / 7 : -((-w + 6) / 7);
}

/*---------------------------------------------------------------------------*/

int64_t gx_datediff(GxStr interval, double d1, double d2, int32_t first, int32_t firstweek)
{
    long y1, y2, day1, day2, s1, s2;
    int m1, m2, dd1, dd2;
    (void)firstweek;
    i_split(d1, &day1, &s1);
    i_split(d2, &day2, &s2);
    i_civil(day1, &y1, &m1, &dd1);
    i_civil(day2, &y2, &m2, &dd2);
    switch (i_interval(interval))
    {
    case 0:
        return y2 - y1;
    case 1:
        return (y2 * 4 + (m2 - 1) / 3) - (y1 * 4 + (m1 - 1) / 3);
    case 2:
        return (y2 * 12 + m2) - (y1 * 12 + m1);
    case 3:
    case 4:
        return day2 - day1;
    case 5:
        return (day2 - day1) / 7;
    case 6:
        return i_week(day2, first) - i_week(day1, first);
    case 7:
        return (int64_t)floor(i_linear(d2) / 3600.0) - (int64_t)floor(i_linear(d1) / 3600.0);
    case 8:
        return (int64_t)floor(i_linear(d2) / 60.0) - (int64_t)floor(i_linear(d1) / 60.0);
    default:
        return (int64_t)(i_linear(d2) - i_linear(d1));
    }
}

/*---------------------------------------------------------------------------*/

/* The day a year's first week begins: vbFirstJan1 1 the week with 1 January, vbFirstFourDays 2 the first with four
 * days in the year (ISO's, from Monday), vbFirstFullWeek 3 the first whole one */
static long i_week1(long y, int32_t first, int32_t firstweek)
{
    long jan1 = i_days(y, 1, 1), before = i_weekday(jan1, first) - 1;
    if ((firstweek == 2 && before > 3) || (firstweek == 3 && before > 0))
        return jan1 - before + 7;
    return jan1 - before;
}

/*---------------------------------------------------------------------------*/

static int32_t i_weekofyear(long day, long y, int32_t first, int32_t firstweek)
{
    if (firstweek == 2 && day >= i_week1(y + 1, first, firstweek))
        ++y;
    else if (day < i_week1(y, first, firstweek))
        --y;
    return (int32_t)((day - i_week1(y, first, firstweek)) / 7 + 1);
}

/*---------------------------------------------------------------------------*/

int32_t gx_datepart(GxStr interval, double d, int32_t first, int32_t firstweek)
{
    long y, day, secs;
    int m, dd;
    i_split(d, &day, &secs);
    i_civil(day, &y, &m, &dd);
    if (firstweek < 0 || firstweek > 3)
        gx_err(5);
    switch (i_interval(interval))
    {
    case 0:
        return (int32_t)y;
    case 1:
        return (m - 1) / 3 + 1;
    case 2:
        return m;
    case 3:
        return (int32_t)(day - i_days(y, 1, 1) + 1);
    case 4:
        return dd;
    case 5:
        return i_weekday(day, first);
    case 6:
        return i_weekofyear(day, y, first, firstweek);
    case 7:
        return (int32_t)(secs / 3600);
    case 8:
        return (int32_t)(secs / 60 % 60);
    default:
        return (int32_t)(secs % 60);
    }
}

/*---------------------------------------------------------------------------*/

static int i_word_is(const char *w, int len, const char *name)
{
    int nl = (int)strlen(name);
    GxStr a, b;
    int same;
    while (nl > 0 && name[nl - 1] == '.')
        nl--;
    if (nl != len || len == 0)
        return 0;
    a = gx_snew(w, len);
    b = gx_snew(name, nl);
    same = gx_scmp(a, b, 1) == 0;
    gx_sfree(&a);
    gx_sfree(&b);
    return same;
}

/*---------------------------------------------------------------------------*/

/* A month by the locale's names (as they stand and in dates, and short) or the English ones */
static int i_month_word(const char *s, int len)
{
    int i;
    char en3[4];
    i_locale();
    for (i = 0; i < 12; ++i)
    {
        snprintf(en3, sizeof(en3), "%.3s", i_MONTHS[i]);
        if (i_word_is(s, len, i_loc.months[i]) || i_word_is(s, len, i_loc.gmonths[i]) || i_word_is(s, len, i_loc.amonths[i]) ||
            i_word_is(s, len, i_MONTHS[i]) || i_word_is(s, len, en3))
            return i + 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_starts(const char *s, const char *e, const char *word)
{
    size_t n = strlen(word), i;
    if (n == 0 || (size_t)(e - s) < n)
        return 0;
    for (i = 0; i < n; ++i)
    {
        char a = s[i], b = word[i];
        if (a >= 'a' && a <= 'z')
            a = (char)(a - 'a' + 'A');
        if (b >= 'a' && b <= 'z')
            b = (char)(b - 'a' + 'A');
        if (a != b)
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/*
 * 10/31/2026, 2026-10-31, 31 Oct 2026, October 31, 2026, and a time (14:30, 2:30:15 PM),
 * either or both.
 */
int i_parse_date(const char *s, int32_t len, double *out, int *has_date, int *has_time)
{
    long n[3] = {0, 0, 0}, t[3] = {0, 0, 0};
    int nd = 0, nt = 0, ndig0 = 0, pm = -1, month = 0, monthpos = -1;
    const char *e = s + len;
    double v = 0;
    i_locale();
    while (s < e)
    {
        char c = *s;
        if (c == ' ' || c == ',' || c == '\t')
        {
            ++s;
        }
        else if (c >= '0' && c <= '9')
        {
            long x = 0;
            int digits = 0;
            while (s < e && *s >= '0' && *s <= '9')
                x = x * 10 + (*s++ - '0'), digits++;
            if (s < e && *s == ':')
            {
                if (nt != 0)
                    return 0;
                t[nt++] = x;
                while (s < e && *s == ':')
                {
                    ++s;
                    x = 0;
                    if (s >= e || *s < '0' || *s > '9' || nt == 3)
                        return 0;
                    while (s < e && *s >= '0' && *s <= '9')
                        x = x * 10 + (*s++ - '0');
                    t[nt++] = x;
                }
            }
            else
            {
                if (nd == 3 || nt != 0)
                    return 0;
                if (nd == 0)
                    ndig0 = digits;
                n[nd++] = x;
                if (s < e && (*s == '/' || *s == '-' || *s == '.'))
                    ++s;
            }
        }
        else if (nt > 0 && (i_starts(s, e, i_loc.am) || i_starts(s, e, i_loc.pm) || i_starts(s, e, "AM") || i_starts(s, e, "PM")))
        {
            /* the locale's AM and PM (π.μ., μ.μ.) or the English ones */
            const char *w = i_starts(s, e, i_loc.am) ? i_loc.am : (i_starts(s, e, i_loc.pm) ? i_loc.pm : (i_starts(s, e, "AM") ? "AM" : "PM"));
            pm = w == i_loc.pm || strcmp(w, "PM") == 0;
            s += strlen(w);
        }
        else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (unsigned char)c >= 0x80)
        {
            const char *w = s;
            while (s < e && ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z') || (unsigned char)*s >= 0x80))
                ++s;
            if (month != 0 || (month = i_month_word(w, (int)(s - w))) == 0)
                return 0;
            monthpos = nd;
            if (s < e && (*s == '.' || *s == '-' || *s == '/'))
                ++s;
        }
        else
        {
            return 0;
        }
    }

    *has_date = nd > 0 || month != 0;
    *has_time = nt > 0;
    if (*has_date)
    {
        long y, m, d;
        if (month != 0)
        {
            /* Oct 31 2026, 31 Oct 2026, October 31 */
            if (nd < 1 || nd > 2)
                return 0;
            m = month;
            if (nd == 1)
            {
                d = n[0];
                y = gx_year(gx_now());
            }
            else if (monthpos == 0)
                d = n[0], y = n[1];
            else
                d = n[0], y = n[1];
        }
        else if (nd == 2)
        {
            /* in the locale's order */
            if (i_loc.order == 1)
                d = n[0], m = n[1];
            else
                m = n[0], d = n[1];
            y = gx_year(gx_now());
        }
        else if (nd == 3 && (ndig0 >= 3 || n[0] > 31))
        {
            y = n[0], m = n[1], d = n[2];
        }
        else if (nd == 3)
        {
            if (i_loc.order == 1)
                d = n[0], m = n[1], y = n[2];
            else
                m = n[0], d = n[1], y = n[2];
            /* 31/10/2026: the only way it is a date */
            if (m > 12 && d <= 12)
            {
                long sw = m;
                m = d;
                d = sw;
            }
        }
        else
        {
            return 0;
        }
        if (y < 30)
            y += 2000;
        else if (y < 100)
            y += 1900;
        if (m < 1 || m > 12 || d < 1 || y < 100 || y > 9999 || d > i_mdays(y, (int)m))
            return 0;
        v = (double)i_days(y, (int)m, (int)d);
    }
    if (*has_time)
    {
        double frac;
        if (pm >= 0)
        {
            if (t[0] < 1 || t[0] > 12)
                return 0;
            t[0] = t[0] % 12 + (pm ? 12 : 0);
        }
        if (nt == 1 || t[0] > 23 || t[1] > 59 || t[2] > 59)
            return 0;
        frac = (double)(t[0] * 3600 + t[1] * 60 + t[2]) / 86400.0;
        v = i_join((long)v, frac);
    }
    if (!*has_date && !*has_time)
        return 0;
    *out = v;
    return 1;
}

/*---------------------------------------------------------------------------*/

double gx_s2date(GxStr s)
{
    double d;
    int hd, ht;
    if (s == NULL || !i_parse_date(s->s, s->len, &d, &hd, &ht))
        gx_err(13);
    return d;
}

/*---------------------------------------------------------------------------*/

double gx_datevalue(GxStr s)
{
    return trunc(gx_s2date(s));
}

/*---------------------------------------------------------------------------*/

double gx_timevalue(GxStr s)
{
    double d = gx_s2date(s);
    return fabs(d - trunc(d));
}

/*---------------------------------------------------------------------------*/

gxbool gx_isdate(GxStr s)
{
    double d;
    int hd, ht;
    return GX_B(s != NULL && i_parse_date(s->s, s->len, &d, &hd, &ht));
}

/*---------------------------------------------------------------------------*/

/* CStr: 10/31/2026, 2:30:00 PM or both; iso (Write #): 2026-10-31 14:30:00 */
GxStr i_datetext(double d, int iso)
{
    long y, day, secs;
    int m, dd;
    char b[64];
    int n = 0;
    i_split(d, &day, &secs);
    i_civil(day, &y, &m, &dd);
    if (day != 0 || secs == 0)
        n += iso ? snprintf(b, sizeof(b), "%04ld-%02d-%02d", y, m, dd) : snprintf(b, sizeof(b), "%d/%d/%ld", m, dd, y);
    if (secs != 0)
    {
        int h = (int)(secs / 3600), mi = (int)(secs / 60 % 60), s = (int)(secs % 60);
        if (n > 0)
            b[n++] = ' ';
        if (iso)
            n += snprintf(b + n, sizeof(b) - (size_t)n, "%02d:%02d:%02d", h, mi, s);
        else
            n += snprintf(b + n, sizeof(b) - (size_t)n, "%d:%02d:%02d %s", h % 12 == 0 ? 12 : h % 12, mi, s, h < 12 ? "AM" : "PM");
    }
    return gx_snew(b, n);
}

/*---------------------------------------------------------------------------*/

/* CStr: the locale's short date and time */
GxStr gx_datestr(double d)
{
    return i_locdate(d, 0);
}

/*---------------------------------------------------------------------------*/

GxStr gx_monthname(int32_t m, gxbool abbrev)
{
    const char *s;
    if (m < 1 || m > 12)
        gx_err(5);
    i_locale();
    s = abbrev ? i_loc.amonths[m - 1] : i_loc.months[m - 1];
    return gx_snew(s, (int32_t)strlen(s));
}

/*---------------------------------------------------------------------------*/

GxStr gx_weekdayname(int32_t w, gxbool abbrev, int32_t first)
{
    const char *s;
    if (w < 1 || w > 7 || first < 0 || first > 7)
        gx_err(5);
    if (first == 0)
        first = 1;
    i_locale();
    s = abbrev ? i_loc.adays[(w - 1 + first - 1) % 7] : i_loc.days[(w - 1 + first - 1) % 7];
    return gx_snew(s, (int32_t)strlen(s));
}
