/*
 * AES-X
 * gxrt: Format and Format$
 *
 * The named formats (Currency, Fixed, Standard, Long Date...), number patterns
 * (0 # . , % E+ E- \x "text" and up to three sections), date patterns (d m y h n s
 * w q AM/PM ttttt c) and string patterns (@ & < > !). Rounding is half away from
 * zero on the decimal digits, as VB6's: Format(2.5, "0") is 3, Format(1.005, "0.00")
 * 1.01. The locale is en-US for now.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct _out_t Out;
struct _out_t
{
    char *p;
    int32_t len;
    int32_t cap;
};

/*---------------------------------------------------------------------------*/

static void i_add(Out *o, const char *s, int32_t n)
{
    if (o->len + n + 1 > o->cap)
    {
        o->cap = (o->len + n + 1) * 2 + 32;
        o->p = realloc(o->p, (size_t)o->cap);
        if (o->p == NULL)
            gx_err(7);
    }
    memcpy(o->p + o->len, s, (size_t)n);
    o->len += n;
}

/*---------------------------------------------------------------------------*/

static void i_addc(Out *o, char c)
{
    i_add(o, &c, 1);
}

/*---------------------------------------------------------------------------*/

static GxStr i_done(Out *o)
{
    GxStr s = gx_snew(o->p, o->len);
    free(o->p);
    return s;
}

/*---------------------------------------------------------------------------*/

static int i_named(GxStr fmt, const char *name)
{
    return fmt != NULL && fmt->len == (int32_t)strlen(name) && gx_scmp(fmt, &(gxstr_t)GX_LIT(name, (int32_t)strlen(name), (int32_t)strlen(name)), 1) == 0;
}

/*---------------------------------------------------------------------------*/

static GxStr i_lit(const char *s)
{
    return gx_snew(s, (int32_t)strlen(s));
}

/*---------------------------------------------------------------------------*/

/* A length of a section of fmt, ';' inside quotes or after \ aside */
static int32_t i_section_end(const char *s, int32_t from, int32_t len)
{
    int32_t i;
    for (i = from; i < len; ++i)
    {
        if (s[i] == '\\')
            ++i;
        else if (s[i] == '"')
        {
            for (++i; i < len && s[i] != '"'; ++i)
                ;
        }
        else if (s[i] == ';')
            return i;
    }
    return len;
}

/*===========================================================================*/
/* Numbers                                                                   */
/*===========================================================================*/

/*
 * The decimal digits of v (>= 0), rounded half up to frac decimals: whole part in ip
 * (no leading zeros, "" for 0), fraction in fp (frac digits).
 */
static void i_digits(double v, int frac, char *ip, char *fp)
{
    char buf[64], d[40];
    int e, n = 0, keep, i, ni = 0;
    char *x;
    snprintf(buf, sizeof(buf), "%.14e", v);
    for (x = buf; *x != 'e'; ++x)
    {
        if (*x >= '0' && *x <= '9')
            d[n++] = *x;
    }
    e = atoi(x + 1);
    d[n] = '\0';
    /* round at the digit that stands for 10^-(frac+1) */
    keep = e + 1 + frac;
    if (keep < 0)
    {
        n = 0;
    }
    else if (keep < n)
    {
        int up = d[keep] >= '5';
        n = keep;
        for (i = n - 1; up && i >= 0; --i)
        {
            if (d[i] == '9')
                d[i] = '0';
            else
            {
                d[i]++;
                up = 0;
            }
        }
        if (up)
        {
            memmove(d + 1, d, (size_t)n);
            d[0] = '1';
            n++;
            e++;
        }
    }
    /* whole part */
    for (i = 0; i <= e; ++i)
    {
        char c = i < n ? d[i] : '0';
        if (ni == 0 && c == '0')
            continue;
        ip[ni++] = c;
    }
    ip[ni] = '\0';
    /* fraction */
    for (i = 0; i < frac; ++i)
    {
        int at = e + 1 + i;
        fp[i] = at >= 0 && at < n ? d[at] : '0';
    }
    fp[frac] = '\0';
}

/*---------------------------------------------------------------------------*/

typedef struct _numfmt_t NumFmt;
struct _numfmt_t
{
    int intph;    /* digit places before the point */
    int intzeros; /* of them, from the first 0 on */
    int fracmin;
    int fracmax;
    int point;
    int thousands;
    int scale;    /* , before the point: thousands off */
    int percent;
    int sci;      /* E+ or E- */
    int expsign;  /* E+: always */
    int expzeros;
};

/*---------------------------------------------------------------------------*/

static void i_analyse(const char *s, int32_t len, NumFmt *nf)
{
    int32_t i;
    int seen0 = 0, inexp = 0, infrac = 0;
    memset(nf, 0, sizeof(NumFmt));
    for (i = 0; i < len; ++i)
    {
        char c = s[i];
        if (c == '\\')
        {
            ++i;
        }
        else if (c == '"')
        {
            for (++i; i < len && s[i] != '"'; ++i)
                ;
        }
        else if (inexp)
        {
            if (c == '0' || c == '#')
                nf->expzeros++;
        }
        else if ((c == 'E' || c == 'e') && i + 1 < len && (s[i + 1] == '+' || s[i + 1] == '-'))
        {
            nf->sci = 1;
            nf->expsign = s[i + 1] == '+';
            inexp = 1;
            ++i;
        }
        else if (c == '0' || c == '#')
        {
            if (infrac)
            {
                nf->fracmax++;
                if (c == '0')
                    nf->fracmin = nf->fracmax;
            }
            else
            {
                nf->intph++;
                if (c == '0')
                    seen0 = 1;
                if (seen0)
                    nf->intzeros++;
            }
        }
        else if (c == '.' && !infrac)
        {
            infrac = 1;
            nf->point = 1;
        }
        else if (c == ',' && !infrac)
        {
            /* between digit places: thousands; just before the point or the end: scaling */
            int32_t j = i + 1;
            while (j < len && s[j] == ',')
                ++j;
            if (j < len && (s[j] == '0' || s[j] == '#') && nf->intph > 0)
                nf->thousands = 1;
            else if (nf->intph > 0)
                nf->scale += j - i, i = j - 1;
        }
        else if (c == '%')
        {
            nf->percent = 1;
        }
    }
}

/*---------------------------------------------------------------------------*/

/* Thousands, with the locale's separator */
static void i_group(const char *ip, char *out)
{
    int n = (int)strlen(ip), i, o = 0, tl = (int)strlen(i_loc.thou);
    for (i = 0; i < n; ++i)
    {
        out[o++] = ip[i];
        if ((n - 1 - i) % 3 == 0 && i < n - 1)
        {
            memcpy(out + o, i_loc.thou, (size_t)tl);
            o += tl;
        }
    }
    out[o] = '\0';
}

/*---------------------------------------------------------------------------*/

static void i_number(Out *o, double v, const char *s, int32_t len, int neg)
{
    NumFmt nf;
    char ip[400], fp[64], grouped[1200], ex[16];
    int exponent = 0, i, digit = 0, nint, frac;
    i_locale();
    i_analyse(s, len, &nf);
    if (nf.percent)
        v *= 100;
    for (i = 0; i < nf.scale; ++i)
        v /= 1000;
    frac = nf.fracmax > 30 ? 30 : nf.fracmax;
    if (nf.sci && v != 0)
    {
        int places = nf.intph > 0 ? nf.intph : 1;
        exponent = (int)floor(log10(v)) - (places - 1);
        v /= pow(10, exponent);
        i_digits(v, frac, ip, fp);
        /* rounding up to 10.0 */
        if ((int)strlen(ip) > places)
        {
            exponent++;
            v /= 10;
            i_digits(v, frac, ip, fp);
        }
    }
    else
    {
        i_digits(fabs(v) < 1e300 ? v : 0, frac, ip, fp);
    }
    /* trailing # of the fraction go */
    for (i = frac; i > nf.fracmin && fp[i - 1] == '0'; --i)
        fp[i - 1] = '\0';
    /* leading 0 places */
    nint = (int)strlen(ip);
    if (nint < nf.intzeros)
    {
        memmove(ip + (nf.intzeros - nint), ip, (size_t)nint + 1);
        memset(ip, '0', (size_t)(nf.intzeros - nint));
        nint = nf.intzeros;
    }
    if (nf.thousands)
    {
        i_group(ip, grouped);
        strcpy(ip, grouped);
        nint = (int)strlen(ip);
    }
    if (nf.sci)
        snprintf(ex, sizeof(ex), "%0*d", nf.expzeros > 0 ? nf.expzeros : 1, exponent < 0 ? -exponent : exponent);

    if (neg)
        i_addc(o, '-');

    /* Whole digits go right to left into the places; more than the places all go into the first */
    {
        int place = 0, infrac = 0, fi = 0, inexp = 0;
        int32_t k;
        for (k = 0; k < len; ++k)
        {
            char c = s[k];
            if (c == '\\')
            {
                if (k + 1 < len)
                    i_addc(o, s[++k]);
            }
            else if (c == '"')
            {
                int32_t b = ++k;
                while (k < len && s[k] != '"')
                    ++k;
                i_add(o, s + b, k - b);
            }
            else if (inexp)
            {
                if (c == '0' || c == '#')
                {
                    if (!digit)
                        i_add(o, ex, (int32_t)strlen(ex));
                    digit = 1;
                }
                else
                {
                    i_addc(o, c);
                }
            }
            else if ((c == 'E' || c == 'e') && nf.sci && k + 1 < len && (s[k + 1] == '+' || s[k + 1] == '-'))
            {
                i_addc(o, c);
                if (exponent < 0)
                    i_addc(o, '-');
                else if (nf.expsign)
                    i_addc(o, '+');
                ++k;
                inexp = 1;
                digit = 0;
            }
            else if ((c == '0' || c == '#') && !infrac)
            {
                /* this place takes the digit counted from the right; the first also those beyond */
                int idx = nint - 1 - (nf.intph - place - 1);
                if (place == 0 && idx >= 0)
                    i_add(o, ip, idx + 1);
                else if (idx >= 0)
                    i_addc(o, ip[idx]);
                place++;
            }
            else if ((c == '0' || c == '#') && infrac)
            {
                if (fp[fi] != '\0')
                    i_addc(o, fp[fi]);
                fi++;
            }
            else if (c == '.' && !infrac)
            {
                /* the locale's point */
                i_add(o, i_loc.dec, (int32_t)strlen(i_loc.dec));
                infrac = 1;
            }
            else if (c == ',' && !infrac)
            {
                /* thousands and scaling commas print nothing */
            }
            else
            {
                i_addc(o, c);
            }
        }
        /* no places before the point: the whole part still shows */
        if (nf.intph == 0 && nint > 0)
        {
            /* put it in front of what was written */
            Out t = {NULL, 0, 0};
            if (neg)
                i_addc(&t, '-');
            i_add(&t, ip, nint);
            i_add(&t, o->p + (neg ? 1 : 0), o->len - (neg ? 1 : 0));
            free(o->p);
            *o = t;
        }
    }
}

/*---------------------------------------------------------------------------*/

static int i_ampm_at(const char *s, int32_t i, int32_t len);

/* Date tokens outside quotes make a pattern a date's */
static int i_is_datefmt(const char *s, int32_t len)
{
    int32_t i;
    for (i = 0; i < len; ++i)
    {
        char c = s[i];
        if (c == '\\')
            ++i;
        else if (c == '"')
        {
            for (++i; i < len && s[i] != '"'; ++i)
                ;
        }
        else if (strchr("dDmMyYhHnNsSwWqQcC", c) != NULL || i_ampm_at(s, i, len))
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

GxStr gx_format_n(double v, GxStr fmt)
{
    Out o = {NULL, 0, 0};
    const char *s;
    int32_t len, e1, e2, from, to;
    int neg = 0;
    if (fmt == NULL || i_named(fmt, "General Number"))
        return gx_dstr(v);
    if (i_named(fmt, "Currency"))
    {
        /* The locale's: LOCALE_ICURRENCY and LOCALE_INEGCURR */
        static const char *pos[] = {"$n", "n$", "$ n", "n $"};
        static const char *neg[] = {"($n)", "-$n", "$-n", "$n-", "(n$)", "-n$", "n-$", "n$-", "-n $", "-$ n", "n $-", "$ n-", "$ -n", "n- $", "($ n)", "(n $)"};
        char num[40], pat[200], *p = pat;
        const char *x;
        int k;
        GxStr f, r;
        i_locale();
        snprintf(num, sizeof(num), "#,##0%s", i_loc.curdigits > 0 ? "." : "");
        for (k = 0; k < i_loc.curdigits && k < 10; ++k)
            strcat(num, "0");
        for (k = 0; k < 2; ++k)
        {
            x = k == 0 ? pos[i_loc.curpos & 3] : neg[i_loc.curneg & 15];
            for (; *x != '\0'; ++x)
            {
                if (*x == '$')
                    p += snprintf(p, sizeof(pat) - (size_t)(p - pat), "\"%s\"", i_loc.cur);
                else if (*x == 'n')
                    p += snprintf(p, sizeof(pat) - (size_t)(p - pat), "%s", num);
                else
                    *p++ = *x;
            }
            if (k == 0)
                *p++ = ';';
        }
        *p = '\0';
        f = gx_snew(pat, (int32_t)strlen(pat));
        r = gx_format_n(v, f);
        gx_sfree(&f);
        return r;
    }
    if (i_named(fmt, "Fixed"))
        return gx_format_n(v, &(gxstr_t)GX_LIT("0.00", 4, 4));
    if (i_named(fmt, "Standard"))
        return gx_format_n(v, &(gxstr_t)GX_LIT("#,##0.00", 8, 8));
    if (i_named(fmt, "Percent"))
        return gx_format_n(v, &(gxstr_t)GX_LIT("0.00%", 5, 5));
    if (i_named(fmt, "Scientific"))
        return gx_format_n(v, &(gxstr_t)GX_LIT("0.00E+00", 8, 8));
    if (i_named(fmt, "Yes/No"))
        return i_lit(v != 0 ? "Yes" : "No");
    if (i_named(fmt, "True/False"))
        return i_lit(v != 0 ? "True" : "False");
    if (i_named(fmt, "On/Off"))
        return i_lit(v != 0 ? "On" : "Off");
    s = fmt->s;
    len = fmt->len;
    if (i_is_datefmt(s, len))
        return gx_format_date(gx_d2date(v), fmt);

    /* Sections: positive;negative;zero */
    e1 = i_section_end(s, 0, len);
    e2 = e1 < len ? i_section_end(s, e1 + 1, len) : len;
    from = 0;
    to = e1;
    if (v < 0 && e1 < len && e2 > e1 + 1)
    {
        from = e1 + 1, to = e2;
        v = -v;
    }
    else if (v == 0 && e2 < len && i_section_end(s, e2 + 1, len) > e2 + 1)
    {
        from = e2 + 1, to = i_section_end(s, e2 + 1, len);
    }
    else if (v < 0)
    {
        neg = 1;
        v = -v;
    }
    i_number(&o, v, s + from, to - from, neg);
    return i_done(&o);
}

/*===========================================================================*/
/* Dates                                                                     */
/*===========================================================================*/

static int i_run(const char *s, int32_t i, int32_t len, char c)
{
    int n = 0;
    while (i + n < len && (s[i + n] | 0x20) == (c | 0x20))
        n++;
    return n;
}

/*---------------------------------------------------------------------------*/

static void i_num(Out *o, long v, int width)
{
    char b[24];
    int n = snprintf(b, sizeof(b), "%0*ld", width, v);
    i_add(o, b, n);
}

/*---------------------------------------------------------------------------*/

/* AM/PM, am/pm (5), A/P, a/p (3), AMPM (4) at i */
static int i_ampm_at(const char *s, int32_t i, int32_t len)
{
    if (i + 5 <= len && (s[i] | 0x20) == 'a' && (s[i + 1] | 0x20) == 'm' && s[i + 2] == '/' && (s[i + 3] | 0x20) == 'p' && (s[i + 4] | 0x20) == 'm')
        return 5;
    if (i + 3 <= len && (s[i] | 0x20) == 'a' && s[i + 1] == '/' && (s[i + 2] | 0x20) == 'p')
        return 3;
    if (i + 4 <= len && strncmp(s + i, "AMPM", 4) == 0)
        return 4;
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_has_ampm(const char *s, int32_t len)
{
    int32_t i;
    for (i = 0; i < len; ++i)
    {
        if (s[i] == '\\')
            ++i;
        else if (s[i] == '"')
        {
            for (++i; i < len && s[i] != '"'; ++i)
                ;
        }
        else if (i_ampm_at(s, i, len))
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* The separator a Windows picture uses where VB6 writes c ('/' or ':') */
static const char *i_sep(const char *pic, char c)
{
    static char sep[8];
    const char *p;
    for (p = pic; *p != '\0'; ++p)
    {
        if (*p == '\'')
        {
            for (++p; *p != '\0' && *p != '\''; ++p)
                ;
            if (*p == '\0')
                break;
            continue;
        }
        if (!((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) && *p != ' ')
        {
            int n = 0;
            while (p[n] != '\0' && p[n] != ' ' && !((p[n] >= 'A' && p[n] <= 'Z') || (p[n] >= 'a' && p[n] <= 'z')) && n < 7)
                n++;
            memcpy(sep, p, (size_t)n);
            sep[n] = '\0';
            return sep;
        }
    }
    sep[0] = c;
    sep[1] = '\0';
    return sep;
}

/*---------------------------------------------------------------------------*/

/* A Windows date or time picture: d dd ddd dddd M MM MMM MMMM y yy yyyy h hh H HH m mm s ss t tt 'text' */
static void i_picture(Out *o, const char *pic, double v)
{
    long y = gx_year(v);
    int m = gx_month(v), d = gx_day(v), h = gx_hour(v), mi = gx_minute(v), se = gx_second(v), w = gx_weekday(v, 1);
    int genitive = 0;
    const char *p;
    /* MMMM beside a day number is genitive (31 Οκτωβρίου) */
    for (p = pic; *p != '\0'; ++p)
    {
        if (*p == 'd' && p[1] != 'd' && (p == pic || p[-1] != 'd'))
            genitive = 1;
        if (*p == 'd' && p[1] == 'd' && p[2] != 'd' && (p == pic || p[-1] != 'd'))
            genitive = 1;
    }
    for (p = pic; *p != '\0';)
    {
        char c = *p;
        int n = 1;
        if (c == '\'')
        {
            const char *b = ++p;
            while (*p != '\0' && *p != '\'')
                ++p;
            i_add(o, b, (int32_t)(p - b));
            if (*p == '\'')
                ++p;
            continue;
        }
        while (p[n] == c)
            n++;
        switch (c)
        {
        case 'd':
            if (n <= 2)
                i_num(o, d, n);
            else
            {
                const char *t = n == 3 ? i_loc.adays[w - 1] : i_loc.days[w - 1];
                i_add(o, t, (int32_t)strlen(t));
            }
            break;
        case 'M':
            if (n <= 2)
                i_num(o, m, n);
            else
            {
                const char *t = n == 3 ? i_loc.amonths[m - 1] : (genitive ? i_loc.gmonths[m - 1] : i_loc.months[m - 1]);
                i_add(o, t, (int32_t)strlen(t));
            }
            break;
        case 'y':
            if (n <= 2)
                i_num(o, n == 1 ? y % 100 : y % 100, n);
            else
                i_num(o, y, 4);
            break;
        case 'g':
            break;
        case 'h':
            i_num(o, h % 12 == 0 ? 12 : h % 12, n > 2 ? 2 : n);
            break;
        case 'H':
            i_num(o, h, n > 2 ? 2 : n);
            break;
        case 'm':
            i_num(o, mi, n > 2 ? 2 : n);
            break;
        case 's':
            i_num(o, se, n > 2 ? 2 : n);
            break;
        case 't':
        {
            const char *t = h < 12 ? i_loc.am : i_loc.pm;
            if (n == 1)
            {
                /* the first character */
                int32_t k = 1;
                while (t[k] != '\0' && ((unsigned char)t[k] & 0xC0) == 0x80)
                    k++;
                i_add(o, t, t[0] != '\0' ? k : 0);
            }
            else
            {
                i_add(o, t, (int32_t)strlen(t));
            }
            break;
        }
        default:
            i_add(o, p, n);
            break;
        }
        p += n;
    }
}

/*---------------------------------------------------------------------------*/

GxStr i_locdate(double d, int what)
{
    Out o = {NULL, 0, 0};
    i_locale();
    if (what == 0)
    {
        /* As CStr: no date part, the time alone; no time, the date alone */
        int hastime = gx_hour(d) != 0 || gx_minute(d) != 0 || gx_second(d) != 0;
        int hasdate = (long)d != 0 || !hastime;
        if (hasdate)
            i_picture(&o, i_loc.shortdate, d);
        if (hasdate && hastime)
            i_addc(&o, ' ');
        if (hastime)
            i_picture(&o, i_loc.timefmt, d);
    }
    else
    {
        i_picture(&o, what == 1 ? i_loc.shortdate : (what == 2 ? i_loc.longdate : i_loc.timefmt), d);
    }
    return i_done(&o);
}

/*---------------------------------------------------------------------------*/

/* Format's firstdayofweek and firstweekofyear, which only w and ww ask for */
static int32_t i_FIRST = 1, i_FIRSTWEEK = 1;

static void i_date(Out *o, double v, const char *s, int32_t len)
{
    long y = gx_year(v);
    int m = gx_month(v), d = gx_day(v), h = gx_hour(v), mi = gx_minute(v), se = gx_second(v);
    int twelve = i_has_ampm(s, len), last_h = 0;
    int32_t i;
    for (i = 0; i < len; ++i)
    {
        char c = s[i], lc = (char)(c | 0x20);
        int n, ap;
        if (c == '\\')
        {
            if (i + 1 < len)
                i_addc(o, s[++i]);
            continue;
        }
        if (c == '"')
        {
            int32_t b = ++i;
            while (i < len && s[i] != '"')
                ++i;
            i_add(o, s + b, i - b);
            continue;
        }
        if ((ap = i_ampm_at(s, i, len)) != 0)
        {
            const char *t;
            if (ap == 5)
                t = h < 12 ? (c == 'A' ? "AM" : "am") : (c == 'A' ? "PM" : "pm");
            else if (ap == 3)
                t = h < 12 ? (c == 'A' ? "A" : "a") : (c == 'A' ? "P" : "p");
            else
                t = h < 12 ? i_loc.am : i_loc.pm; /* AMPM: the locale's */
            i_add(o, t, (int32_t)strlen(t));
            i += ap - 1;
            continue;
        }
        if (c == '/' || c == ':')
        {
            /* the locale's date and time separators */
            const char *sep = i_sep(c == '/' ? i_loc.shortdate : i_loc.timefmt, c);
            i_add(o, sep, (int32_t)strlen(sep));
            continue;
        }
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')))
        {
            i_addc(o, c);
            continue;
        }
        n = i_run(s, i, len, c);
        switch (lc)
        {
        case 'c':
        {
            GxStr t = gx_datestr(v);
            i_add(o, t->s, t->len);
            gx_sfree(&t);
            n = 1;
            break;
        }
        case 'd':
            if (n == 1 || n == 2)
                i_num(o, d, n);
            else if (n == 3 || n == 4)
            {
                GxStr t = gx_weekdayname(gx_weekday(v, 1), GX_B(n == 3), 1);
                i_add(o, t->s, t->len);
                gx_sfree(&t);
            }
            else
            {
                /* ddddd and dddddd: the locale's short and long dates */
                GxStr t = i_locdate(v, n == 5 ? 1 : 2);
                i_add(o, t->s, t->len);
                gx_sfree(&t);
                n = n > 6 ? 6 : n;
            }
            break;
        case 'w':
            if (n == 1)
                i_num(o, gx_weekday(v, i_FIRST), 1);
            else
            {
                i_num(o, gx_datepart(&(gxstr_t)GX_LIT("ww", 2, 2), v, i_FIRST, i_FIRSTWEEK), 1);
                n = 2;
            }
            break;
        case 'm':
        {
            /* after an hour or before seconds: minutes */
            int32_t j = i + n;
            while (j < len && (s[j] == ':' || s[j] == ' '))
                ++j;
            if (n <= 2 && (last_h || (j < len && (s[j] | 0x20) == 's')))
                i_num(o, mi, n);
            else if (n <= 2)
                i_num(o, m, n);
            else
            {
                GxStr t = gx_monthname(m, GX_B(n == 3));
                i_add(o, t->s, t->len);
                gx_sfree(&t);
                n = n > 4 ? 4 : n;
            }
            break;
        }
        case 'q':
            i_num(o, (m - 1) / 3 + 1, 1);
            n = 1;
            break;
        case 'y':
            if (n == 1)
                i_num(o, gx_datepart(&(gxstr_t)GX_LIT("y", 1, 1), v, 1, 1), 1);
            else if (n == 2 || n == 3)
                i_num(o, y % 100, 2), n = 2;
            else
                i_num(o, y, 4), n = 4;
            break;
        case 'h':
        {
            int hh = twelve ? (h % 12 == 0 ? 12 : h % 12) : h;
            n = n > 2 ? 2 : n;
            i_num(o, hh, n);
            break;
        }
        case 'n':
            n = n > 2 ? 2 : n;
            i_num(o, mi, n);
            break;
        case 's':
            n = n > 2 ? 2 : n;
            i_num(o, se, n);
            break;
        case 't':
            if (n >= 5)
            {
                GxStr t = i_locdate(v, 3);
                i_add(o, t->s, t->len);
                gx_sfree(&t);
                n = 5;
                break;
            }
            i_add(o, s + i, n);
            break;
        default:
            i_add(o, s + i, n);
            break;
        }
        last_h = lc == 'h';
        if (lc != 'h' && lc != 'm' && lc != 'n' && lc != 's')
            last_h = 0;
        i += n - 1;
    }
}

/*---------------------------------------------------------------------------*/

/*
 * FormatNumber, FormatCurrency, FormatPercent: a Format pattern of digits after
 * the point, a 0 before it (lead), (n) for negatives (parens), thousands (group);
 * -1 True, 0 False, -2 the locale's (digits -1)
 */
GxStr gx_formatnum(double v, int32_t digits, int32_t lead, int32_t parens, int32_t group, int32_t kind)
{
    static const char *cpos[] = {"$n", "n$", "$ n", "n $"};
    static const char *cneg[] = {"($n)", "-$n", "$-n", "$n-", "(n$)", "-n$", "n-$", "n$-", "-n $", "-$ n", "n $-", "$ n-", "$ -n", "n- $", "($ n)", "(n $)"};
    char num[64], pat[256], *p = pat;
    int k;
    GxStr f, r;
    i_locale();
    if (digits < -1 || digits > 30)
        gx_err(5);
    if (digits == -1)
        digits = kind == 1 ? i_loc.curdigits : 2;
    snprintf(num, sizeof(num), "%s%s%s", group != 0 ? "#,##" : "", group != 0 ? (lead != 0 ? "0" : "#") : (lead != 0 ? "0" : "#"), digits > 0 ? "." : "");
    for (k = 0; k < digits; ++k)
        strcat(num, "0");
    if (kind == 2)
        strcat(num, "%");
    if (kind == 1)
    {
        int negi = parens == -1 ? 0 : (parens == 0 && (i_loc.curneg == 0 || i_loc.curneg == 4 || i_loc.curneg >= 14) ? 1 : i_loc.curneg & 15);
        for (k = 0; k < 2; ++k)
        {
            const char *x = k == 0 ? cpos[i_loc.curpos & 3] : cneg[negi];
            for (; *x != '\0'; ++x)
            {
                if (*x == '$')
                    p += snprintf(p, sizeof(pat) - (size_t)(p - pat), "\"%s\"", i_loc.cur);
                else if (*x == 'n')
                    p += snprintf(p, sizeof(pat) - (size_t)(p - pat), "%s", num);
                else
                    *p++ = *x;
            }
            if (k == 0)
                *p++ = ';';
        }
        *p = '\0';
    }
    else if (parens == -1)
        snprintf(pat, sizeof(pat), "%s;(%s)", num, num);
    else
        snprintf(pat, sizeof(pat), "%s", num);
    f = gx_snew(pat, (int32_t)strlen(pat));
    r = gx_format_n(v, f);
    gx_sfree(&f);
    return r;
}

/*---------------------------------------------------------------------------*/

/* FormatDateTime: vbGeneralDate 0, vbLongDate 1, vbShortDate 2, vbLongTime 3, vbShortTime 4 */
GxStr gx_formatdt(double d, int32_t named)
{
    static const char *names[] = {"General Date", "Long Date", "Short Date", "Long Time", "Short Time"};
    GxStr f, r;
    if (named < 0 || named > 4)
        gx_err(5);
    f = gx_snew(names[named], (int32_t)strlen(names[named]));
    r = gx_format_date(d, f);
    gx_sfree(&f);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr gx_format_date(double v, GxStr fmt)
{
    Out o = {NULL, 0, 0};
    i_locale();
    if (fmt == NULL || i_named(fmt, "General Date"))
        return gx_datestr(v);
    if (i_named(fmt, "Long Date"))
        return i_locdate(v, 2);
    if (i_named(fmt, "Medium Date"))
        return gx_format_date(v, &(gxstr_t)GX_LIT("dd-mmm-yy", 9, 9));
    if (i_named(fmt, "Short Date"))
        return i_locdate(v, 1);
    if (i_named(fmt, "Long Time"))
        return i_locdate(v, 3);
    if (i_named(fmt, "Medium Time"))
        return gx_format_date(v, &(gxstr_t)GX_LIT("hh:mm AM/PM", 11, 11));
    if (i_named(fmt, "Short Time"))
        return gx_format_date(v, &(gxstr_t)GX_LIT("hh:mm", 5, 5));
    if (!i_is_datefmt(fmt->s, fmt->len))
        return gx_format_n(v, fmt);
    i_date(&o, v, fmt->s, fmt->len);
    return i_done(&o);
}

/*---------------------------------------------------------------------------*/

/* Delphi's: always a date's format, also one that is nothing but text, and no names */
GxStr gx_date_picture(double v, GxStr fmt)
{
    Out o = {NULL, 0, 0};
    i_locale();
    if (fmt == NULL || fmt->len == 0)
        return gx_datestr(v);
    i_date(&o, v, fmt->s, fmt->len);
    return i_done(&o);
}

/*===========================================================================*/
/* Strings and Booleans                                                      */
/*===========================================================================*/

static int i_strnum(GxStr s, double *v)
{
    char buf[64], *end;
    int32_t b = 0, e;
    if (s == NULL || s->len >= (int32_t)sizeof(buf))
        return 0;
    e = s->len;
    while (b < e && s->s[b] == ' ')
        ++b;
    while (e > b && s->s[e - 1] == ' ')
        --e;
    if (b == e)
        return 0;
    memcpy(buf, s->s + b, (size_t)(e - b));
    buf[e - b] = '\0';
    if (strpbrk(buf, "xXnNiI") != NULL)
        return 0;
    *v = strtod(buf, &end);
    return *end == '\0';
}

/*---------------------------------------------------------------------------*/

GxStr gx_format_s(GxStr s, GxStr fmt)
{
    Out o = {NULL, 0, 0};
    const char *f;
    int32_t len, i, places = 0, used = 0, nch = gx_len(s), skip;
    int lower = 0, upper = 0, left = 0;
    double v;
    if (fmt == NULL)
        return gx_sref(s);
    f = fmt->s;
    len = fmt->len;
    /* A number in a string, a number's pattern: formatted as the number */
    for (i = 0; i < len && strchr("@&<>!", f[i]) == NULL; ++i)
        ;
    if (i == len && i_strnum(s, &v))
        return gx_format_n(v, fmt);
    if (i == len && gx_isdate(s))
        return gx_format_date(gx_s2date(s), fmt);

    for (i = 0; i < len; ++i)
    {
        if (f[i] == '@' || f[i] == '&')
            places++;
        else if (f[i] == '<')
            lower = 1;
        else if (f[i] == '>')
            upper = 1;
        else if (f[i] == '!')
            left = 1;
    }
    {
        GxStr t = upper ? gx_ucase(s) : (lower ? gx_lcase(s) : gx_sref(s));
        int32_t pos = 0; /* next character of t */
        /* Right to left: the characters past the places go first; ! fills from the left */
        skip = places - nch;
        if (places == 0)
        {
            free(o.p);
            return t;
        }
        if (!left && nch > places)
        {
            int32_t b = 0, e = i_offset(t, nch - places);
            i_add(&o, t->s + b, e - b);
            pos = nch - places;
        }
        for (i = 0; i < len; ++i)
        {
            char c = f[i];
            if (c == '@' || c == '&')
            {
                int has = left ? used < nch : (skip > 0 ? (skip--, 0) : 1);
                if (left && used >= nch)
                    has = 0;
                if (has && pos < nch)
                {
                    int32_t b = i_offset(t, pos), e = i_offset(t, pos + 1);
                    i_add(&o, t->s + b, e - b);
                    pos++;
                }
                else if (c == '@')
                {
                    i_addc(&o, ' ');
                }
                used++;
            }
            else if (c == '<' || c == '>' || c == '!')
            {
            }
            else if (c == '\\' && i + 1 < len)
            {
                i_addc(&o, f[++i]);
            }
            else
            {
                i_addc(&o, c);
            }
        }
        gx_sfree(&t);
    }
    return i_done(&o);
}

/*---------------------------------------------------------------------------*/

GxStr gx_format_b(gxbool b, GxStr fmt)
{
    if (fmt == NULL)
        return gx_bstr(b);
    if (i_named(fmt, "Yes/No") || i_named(fmt, "True/False") || i_named(fmt, "On/Off"))
        return gx_format_n(b != 0 ? -1 : 0, fmt);
    return gx_format_n((double)b, fmt);
}

/*---------------------------------------------------------------------------*/

/* Format(v, fmt, firstdayofweek, firstweekofyear) */
GxStr gx_format_w(GxVar v, GxStr fmt, int32_t first, int32_t firstweek)
{
    GxStr s;
    if (first < 0 || first > 7 || firstweek < 0 || firstweek > 3)
        gx_err(5);
    if ((v.vt & GXV_ARRAY) || v.vt == GXV_OBJECT)
        gx_err(13);
    i_FIRST = first;
    i_FIRSTWEEK = firstweek;
    s = gx_format_v(v, fmt);
    i_FIRST = i_FIRSTWEEK = 1;
    return s;
}
