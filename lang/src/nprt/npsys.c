/*
 * AES-X
 * nprt: SysUtils' C part: errors as exceptions, Format, numbers as text and
 * back (in the locale's way, as gxrt's), files and folders, the environment
 */

#include "nprt.h"
#include "../gxrt/gxrt.inl"
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#include <direct.h>
#else
#include <unistd.h>
#endif

typedef void *(*NPExcHook)(int32_t code, GxStr msg);
static NPExcHook i_hook = NULL;
static _Thread_local int i_inhook = 0;

/*---------------------------------------------------------------------------*/

void np_set_exchook(void *hook)
{
    i_hook = (NPExcHook)hook;
}

/*---------------------------------------------------------------------------*/

int32_t np_utcoffset(void)
{
#if defined(_WIN32)
    TIME_ZONE_INFORMATION z;
    DWORD r = GetTimeZoneInformation(&z);
    if (r == TIME_ZONE_ID_INVALID)
        return 0;
    return (int32_t)(z.Bias + (r == TIME_ZONE_ID_DAYLIGHT ? z.DaylightBias : r == TIME_ZONE_ID_STANDARD ? z.StandardBias : 0));
#else
    /* now, taken apart as UTC and as the local time: at most a day between them */
    time_t now = time(NULL);
    struct tm u, l;
    int32_t days;
    gmtime_r(&now, &u);
    localtime_r(&now, &l);
    days = u.tm_year != l.tm_year ? (u.tm_year > l.tm_year ? 1 : -1) : u.tm_yday - l.tm_yday;
    return days * 1440 + (u.tm_hour - l.tm_hour) * 60 + u.tm_min - l.tm_min;
#endif
}

/*---------------------------------------------------------------------------*/

/* Delphi's messages for the run-time errors */
static const char *i_errtext(int32_t code)
{
    switch (code)
    {
    case 2:
        return "File not found";
    case 3:
        return "Path not found";
    case 4:
        return "Too many open files";
    case 5:
        return "Access denied";
    case 100:
        return "Disk read error";
    case 101:
        return "Disk write error";
    case 102:
        return "File not assigned";
    case 103:
        return "File not open";
    case 104:
        return "File not open for input";
    case 105:
        return "File not open for output";
    case 106:
        return "Invalid numeric input";
    case 200:
        return "Division by zero";
    case 201:
        return "Range check error";
    case 205:
        return "Floating point overflow";
    case 207:
        return "Invalid floating point operation";
    case 208:
        return "Floating point division by zero";
    case 203:
        return "Out of memory";
    case 204:
        return "Invalid pointer operation";
    case 210:
        return "Object not initialized";
    case 211:
        return "Abstract Error";
    case 215:
        return "Integer overflow";
    case 216:
        return "Access violation";
    case 219:
        return "Invalid class typecast";
    case 228:
        return "Interface not supported";
    default:
        return "Error";
    }
}

/*---------------------------------------------------------------------------*/

static int32_t i_fpumask;

void np_fpumask(int32_t mask)
{
    i_fpumask = mask;
}

double np_sqrt(double x)
{
    if (x < 0.0 && !(i_fpumask & 1))
        np_runerror(207);
    return sqrt(x);
}

double np_ln(double x)
{
    if (x < 0.0 && !(i_fpumask & 1))
        np_runerror(207);
    if (x == 0.0 && !(i_fpumask & 4))
        np_runerror(208);
    return log(x);
}

void np_fdivzero(double a)
{
    int invalid = a == 0.0 || a != a;
    if (!(i_fpumask & (invalid ? 1 : 4)))
        np_runerror(invalid ? 207 : 208);
}

/*---------------------------------------------------------------------------*/

void np_throw(int32_t code, GxStr msg)
{
    if (i_hook != NULL && !i_inhook)
    {
        void *exc;
        GxStr m = msg != NULL ? msg : gx_snew(i_errtext(code), (int32_t)strlen(i_errtext(code)));
        i_inhook = 1;
        exc = i_hook(code, m);
        i_inhook = 0;
        if (msg == NULL)
            gx_sfree(&m);
        np_raise_at(exc, NULL);
    }
    np_error_halt(code, msg != NULL ? gx_cstr(msg) : NULL);
}

/*---------------------------------------------------------------------------*/

void np_throwc(int32_t code, const char *msg)
{
    GxStr m = msg != NULL ? gx_snew(msg, (int32_t)strlen(msg)) : NULL;
    if (i_hook != NULL && !i_inhook)
    {
        void *exc;
        if (m == NULL)
            m = gx_snew(i_errtext(code), (int32_t)strlen(i_errtext(code)));
        i_inhook = 1;
        exc = i_hook(code, m);
        i_inhook = 0;
        gx_sfree(&m);
        np_raise_at(exc, NULL);
    }
    np_throw(code, m);
}

/*---------------------------------------------------------------------------*/
/* Numbers as text */

/* SysUtils' FormatSettings (its first two fields) and its old DecimalSeparator and
   ThousandSeparator, as np_formatsettings hands them over: what a program sets in them
   is what numbers' text has (the old ones when changed) */
static const uint8_t *i_fs, *i_olddec, *i_oldthou;

void np_formatsettings(void *fs, uint8_t *dec, uint8_t *thou)
{
    i_fs = fs;
    i_olddec = dec;
    i_oldthou = thou;
}

static char i_locdec(void)
{
    i_locale();
    return i_loc.dec[0] != '\0' ? i_loc.dec[0] : '.';
}

static char i_locthou(void)
{
    i_locale();
    return i_loc.thou[0];
}

/* A call's own FormatSettings (the overloads with that parameter): numbers' text has these
   until the old ones (what this returns) are given back */
static _Thread_local const uint8_t *i_usefs;

void *np_usesettings(void *fs)
{
    void *old = (void *)i_usefs;
    i_usefs = fs;
    return old;
}

static char i_dec(void)
{
    char d = i_locdec();
    if (i_usefs != NULL)
        return (char)i_usefs[0];
    if (i_olddec != NULL && (char)*i_olddec != d)
        return (char)*i_olddec;
    return i_fs != NULL ? (char)i_fs[0] : d;
}

static char i_thou(void)
{
    char t = i_locthou();
    if (i_usefs != NULL)
        return (char)i_usefs[1];
    if (i_oldthou != NULL && (char)*i_oldthou != t)
        return (char)*i_oldthou;
    return i_fs != NULL ? (char)i_fs[1] : t;
}

uint8_t np_locchar(int32_t which)
{
    return (uint8_t)(which == 0 ? i_locdec() : i_locthou());
}

/*---------------------------------------------------------------------------*/

/* Digits with the locale's decimal separator */
static void i_putdec(char *s)
{
    char d = i_dec();
    for (; *s; s++)
    {
        if (*s == '.')
            *s = d;
    }
}

/*---------------------------------------------------------------------------*/

/* Delphi's general format: fixed when the exponent is from -5 to precision-1, else d.dddE[-]x */
static void i_general(char *out, size_t size, double v, int precision)
{
    char m[64];
    int ex;
    if (v != v)
    {
        snprintf(out, size, "NAN");
        return;
    }
    if (v == INFINITY || v == -INFINITY)
    {
        snprintf(out, size, v < 0 ? "-INF" : "INF");
        return;
    }
    if (precision < 1 || precision > 17)
        precision = 15;
    if (v == 0)
    {
        snprintf(out, size, "0");
        return;
    }
    snprintf(m, sizeof(m), "%.*e", precision - 1, v);
    ex = atoi(strchr(m, 'e') + 1);
    if (ex >= -5 && ex < precision)
    {
        char *q;
        snprintf(out, size, "%.*f", precision - 1 - ex > 0 ? precision - 1 - ex : 0, v);
        if (strchr(out, '.') != NULL)
        {
            q = out + strlen(out) - 1;
            while (*q == '0')
                *q-- = '\0';
            if (*q == '.')
                *q = '\0';
        }
    }
    else
    {
        char *e = strchr(m, 'e'), *q;
        *e = '\0';
        if (strchr(m, '.') != NULL)
        {
            q = m + strlen(m) - 1;
            while (*q == '0')
                *q-- = '\0';
            if (*q == '.')
                *q = '\0';
        }
        snprintf(out, size, "%sE%d", m, ex);
    }
}

/*---------------------------------------------------------------------------*/

GxStr np_floattostr(double v)
{
    char b[96];
    i_general(b, sizeof(b), v, 15);
    i_putdec(b);
    return gx_snew(b, (int32_t)strlen(b));
}

/*---------------------------------------------------------------------------*/

/* Thousands separators in the integer part of a number's text (its decimal separator the locale's already) */
static void i_group(char *b, size_t size)
{
    char tmp[160], t = i_thou();
    char *dot = strchr(b, i_dec());
    char *start = b + (b[0] == '-' ? 1 : 0);
    size_t ilen = (size_t)((dot != NULL ? dot : b + strlen(b)) - start);
    size_t i, j = 0;
    if (t == '\0' || ilen <= 3)
        return;
    for (i = 0; i < (size_t)(start - b); i++)
        tmp[j++] = b[i];
    for (i = 0; i < ilen; i++)
    {
        if (i > 0 && (ilen - i) % 3 == 0)
            tmp[j++] = t;
        tmp[j++] = start[i];
    }
    snprintf(tmp + j, sizeof(tmp) - j, "%s", dot != NULL ? dot : "");
    snprintf(b, size, "%s", tmp);
}

/*---------------------------------------------------------------------------*/

/* Delphi's exponent: E, sign, at least digits digits */
static void i_exponent(char *b, size_t size, double v, int precision, int digits, int plus)
{
    char m[96], *e;
    int ex;
    if (precision < 1)
        precision = 1;
    snprintf(m, sizeof(m), "%.*E", precision - 1, v);
    e = strchr(m, 'E');
    ex = atoi(e + 1);
    *e = '\0';
    snprintf(b, size, "%sE%s%0*d", m, ex < 0 ? "-" : plus ? "+" : "", digits, ex < 0 ? -ex : ex);
}

/*---------------------------------------------------------------------------*/

GxStr np_floattostrf(double v, int32_t fmt, int32_t precision, int32_t digits)
{
    char b[160];
    switch (fmt)
    {
    case 1: /* ffExponent */
        i_exponent(b, sizeof(b), v, precision, digits, 1);
        break;
    case 2: /* ffFixed */
        snprintf(b, sizeof(b), "%.*f", digits < 0 ? 0 : digits > 18 ? 18 : digits, v);
        break;
    case 3: /* ffNumber */
        snprintf(b, sizeof(b), "%.*f", digits < 0 ? 0 : digits > 18 ? 18 : digits, v);
        i_putdec(b);
        i_group(b, sizeof(b));
        return gx_snew(b, (int32_t)strlen(b));
    default: /* ffGeneral */
        i_general(b, sizeof(b), v, precision);
        break;
    }
    i_putdec(b);
    return gx_snew(b, (int32_t)strlen(b));
}

/*---------------------------------------------------------------------------*/

/* FormatFloat: the format's part number k (from 0), which a ; outside quotes ends; 0: it has none, or it is empty */
static int i_ffpart(const char *f, int32_t n, int k, int32_t *from, int32_t *to)
{
    int32_t i;
    char q = 0;
    *from = 0;
    for (i = 0; i <= n; i++)
        if (i == n || (q == 0 && f[i] == ';'))
        {
            *to = i;
            if (k-- == 0)
                return *to > *from;
            *from = i + 1;
        }
        else if (q != 0 && f[i] == q)
            q = 0;
        else if (q == 0 && (f[i] == '"' || f[i] == '\''))
            q = f[i];
    return 0;
}

/* rounds d's n digits, a half up, to its first k; the number of digits before the point, one more if it grew */
static int i_ffround(char *d, int *n, int k, int point)
{
    if (k < *n)
    {
        int up = k >= 0 && d[k] >= '5';
        *n = k < 0 ? 0 : k;
        for (k = *n - 1; up && k >= 0; k--)
            if (d[k] == '9')
                d[k] = '0';
            else
            {
                d[k]++;
                up = 0;
            }
        if (up)
        {
            memmove(d + 1, d, (size_t)*n);
            d[0] = '1';
            (*n)++;
            point++;
        }
    }
    while (*n > 0 && d[*n - 1] == '0')
        (*n)--;
    return point;
}

GxStr np_formatfloat(GxStr fmt, double v)
{
    const char *f = gx_cstr(fmt);
    int32_t len = np_slen(fmt), from, to, i;
    int ints = 0, zints = 0, decs = 0, zdecs = 0, point = 0, group = 0, ex = 0, exmin = 0, afterpoint = 0;
    int n = 0, before, shown, place = 0, neg = v < 0;
    char d[24], q = 0, *b, *o;
    GxStr r;

    if (v != v || v - v != 0)
        return np_floattostrf(v, 0, 15, 0);
    if (i_ffpart(f, len, v < 0 ? 1 : v == 0 ? 2 : 0, &from, &to))
        neg = 0;
    else if (!i_ffpart(f, len, 0, &from, &to))
        return np_floattostrf(v, 0, 15, 0);

    /* the places before the point, after it, and how many of them always have a digit */
    for (i = from; i < to; i++)
    {
        char c = f[i];
        if (q != 0)
            q = c == q ? 0 : q;
        else if (c == '"' || c == '\'')
            q = c;
        else if (c == ',')
            group = 1;
        else if (c == '.')
            afterpoint = 1;
        else if (c == '0' || c == '#')
        {
            if (afterpoint)
            {
                decs++;
                if (c == '0')
                    zdecs = decs;
            }
            else
            {
                ints++;
                if (c == '0' || zints > 0)
                    zints++;
            }
        }
        else if ((c == 'E' || c == 'e') && i + 1 < to && (f[i + 1] == '+' || f[i + 1] == '-'))
        {
            ex = 1;
            for (i++; i + 1 < to && f[i + 1] == '0'; i++)
                exmin++;
        }
    }

    /* its digits, at most 15 of them, and where the point is among them */
    if (!ex && (v >= 1e18 || v <= -1e18))
        return np_floattostrf(v, 0, 15, 0);
    if (v != 0)
    {
        char m[40], *p;
        int k;
        snprintf(m, sizeof(m), "%.16E", v < 0 ? -v : v);
        for (p = m; *p != 'E'; p++)
            if (*p >= '0' && *p <= '9')
                d[n++] = *p;
        point = atoi(p + 1) + 1;
        k = ex ? ints + decs : point + decs;
        point = i_ffround(d, &n, k < 15 ? k : 15, point);
    }
    if (ex)
    {
        ex = n > 0 ? point - ints : 0;
        point = n > 0 ? ints : 0;
        if (ints > 0 && zints == 0)
            zints = 1;
        afterpoint = 2; /* E is to be written */
    }
    if (n == 0)
        point = 0;
    before = point > zints ? point : zints;
    shown = n - point > zdecs ? n - point : zdecs;

    b = o = malloc((size_t)(to - from) + (size_t)(before > 0 ? before : 0) * 2 + 32);
    if (neg)
        *o++ = '-';
    q = 0;
    decs = 0;
    for (i = from; i < to; i++)
    {
        char c = f[i];
        int stop = -1; /* the digits down to this one, counted from the point, are to come */
        if (q != 0)
        {
            if (c == q)
                q = 0;
            else
                *o++ = c;
            continue;
        }
        if (c == '"' || c == '\'')
        {
            q = c;
            continue;
        }
        if (c == ',')
            continue;
        if (c == '.')
        {
            if (decs != 0)
                continue;
            decs = 1;
            stop = ints == 0 ? 0 : -1;
        }
        else if ((c == '0' || c == '#') && decs == 0)
            stop = ints - ++place;
        else if (c == '0' || c == '#')
        {
            int k = point + decs - 1;
            if (decs++ <= shown)
                *o++ = k >= 0 && k < n ? d[k] : '0';
            continue;
        }
        else if (afterpoint == 2 && (c == 'E' || c == 'e') && i + 1 < to && (f[i + 1] == '+' || f[i + 1] == '-'))
        {
            *o++ = c;
            if (ex < 0 || f[i + 1] == '+')
                *o++ = ex < 0 ? '-' : '+';
            o += snprintf(o, 12, "%0*d", exmin, ex < 0 ? -ex : ex);
            i += 1 + exmin;
            continue;
        }
        else
        {
            *o++ = c;
            continue;
        }
        while (stop >= 0 && before > stop)
        {
            int k = point - before--;
            *o++ = k >= 0 && k < n ? d[k] : '0';
            if (group && before > 0 && before % 3 == 0 && i_thou() != '\0')
                *o++ = i_thou();
        }
        if (c == '.' && shown > 0)
            *o++ = i_dec();
    }
    r = gx_snew(b, (int32_t)(o - b));
    free(b);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr np_formatdatetime(GxStr fmt, double d)
{
    /* Delphi drops the milliseconds (VB6's Format rounds to the second). Before 1899-12-30 the time still
       counts forward: -1.25 is 06:00 of the day before */
    double days = trunc(d), t;
    long long ms = llround(fabs(d - days) * 86400000.0);
    const char *f = gx_cstr(fmt);
    int32_t n = np_slen(fmt), i, z = 0;
    if (ms >= 86400000)
    {
        ms = 0;
        days += 1;
    }
    t = (double)(ms / 1000) / 86400.0;
    t = d < 0 && days <= 0 ? days - t : days + t;
    for (i = 0; i < n; i++)
        if (f[i] == 'z' || f[i] == 'Z')
            z = 1;
    if (z)
    {
        /* z and zzz, Delphi's milliseconds (VB6 has none): written in, as quoted text, outside quotes */
        size_t cap = (size_t)n * 4 + 16, len = 0;
        char *b = malloc(cap);
        char q = 0;
        GxStr nf, r;
        for (i = 0; i < n; i++)
        {
            char c = f[i];
            if (q == 0 && (c == 'z' || c == 'Z'))
            {
                int k = 1;
                while (i + k < n && (f[i + k] == 'z' || f[i + k] == 'Z'))
                    k++;
                len += (size_t)snprintf(b + len, cap - len, k >= 3 ? "\"%03d\"" : "\"%d\"", (int)(ms % 1000));
                i += (k >= 3 ? 3 : 1) - 1;
                continue;
            }
            if (q == 0 && (c == '"' || c == '\''))
                q = c;
            else if (q != 0 && c == q)
                q = 0;
            b[len++] = c;
        }
        nf = gx_snew(b, (int32_t)len);
        free(b);
        r = gx_date_picture(t, nf);
        gx_sfree(&nf);
        return r;
    }
    return gx_date_picture(t, fmt);
}

/*---------------------------------------------------------------------------*/

int np_trystrtoint64(GxStr s, int64_t *v)
{
    int32_t code;
    np_val_int(s, v, &code);
    return code == 0 && np_slen(s) > 0;
}

/*---------------------------------------------------------------------------*/

int np_trystrtofloat(GxStr s, double *v)
{
    char b[128], d = i_dec();
    const char *p = gx_cstr(s);
    char *end;
    int32_t i, n = np_slen(s);
    if (n == 0 || n >= (int32_t)sizeof(b))
        return 0;
    for (i = 0; i < n; i++)
    {
        char c = p[i];
        if (c == d)
            b[i] = '.';
        else if (c == '.' && d != '.')
            return 0;
        else
            b[i] = c;
    }
    b[n] = '\0';
    {
        const char *q = b;
        while (*q == ' ' || *q == '\t')
            q++;
        *v = strtod(q, &end);
        if (end == q)
            return 0;
        while (*end == ' ' || *end == '\t')
            end++;
        return *end == '\0';
    }
}

/*---------------------------------------------------------------------------*/

GxStr np_inttohex(int64_t v, int32_t digits)
{
    char b[40];
    int n = snprintf(b, sizeof(b), "%0*llX", digits < 0 ? 0 : digits > 32 ? 32 : (int)digits, (unsigned long long)v);
    return gx_snew(b, n);
}

/*---------------------------------------------------------------------------*/

/* Trim (0), TrimLeft (1), TrimRight (2): characters up to the space */
GxStr np_trim(GxStr s, int32_t how)
{
    int32_t a = 0, b = np_slen(s);
    const char *p = gx_cstr(s);
    if (how != 2)
    {
        while (a < b && (unsigned char)p[a] <= ' ')
            a++;
    }
    if (how != 1)
    {
        while (b > a && (unsigned char)p[b - 1] <= ' ')
            b--;
    }
    if (a == 0 && b == np_slen(s))
        return gx_sref(s);
    return gx_snew(p + a, b - a);
}

/*---------------------------------------------------------------------------*/

int32_t np_comparetext(GxStr a, GxStr b)
{
    int32_t la = np_slen(a), lb = np_slen(b), i, n = la < lb ? la : lb;
    const char *pa = gx_cstr(a), *pb = gx_cstr(b);
    for (i = 0; i < n; i++)
    {
        int ca = tolower((unsigned char)pa[i]), cb = tolower((unsigned char)pb[i]);
        if (ca != cb)
            return ca - cb;
    }
    return la - lb;
}

/*---------------------------------------------------------------------------*/

GxStr np_stringreplace(GxStr s, GxStr from, GxStr to, int32_t all, int32_t ignorecase)
{
    int32_t n = np_slen(s), lf = np_slen(from), lt = np_slen(to), i = 0;
    const char *p = gx_cstr(s), *f = gx_cstr(from), *t = gx_cstr(to);
    char *out;
    size_t cap, len = 0;
    int done = 0;
    GxStr r;
    if (lf == 0 || n == 0)
        return gx_sref(s);
    cap = (size_t)n + 16;
    out = malloc(cap);
    while (i < n)
    {
        int match = 0;
        if (!done && i + lf <= n)
        {
            int32_t k;
            match = 1;
            for (k = 0; k < lf && match; k++)
            {
                char a = p[i + k], b = f[k];
                match = ignorecase ? tolower((unsigned char)a) == tolower((unsigned char)b) : a == b;
            }
        }
        if (match)
        {
            if (len + (size_t)lt + 1 > cap)
            {
                cap = (len + (size_t)lt + 1) * 2;
                out = realloc(out, cap);
            }
            memcpy(out + len, t, (size_t)lt);
            len += (size_t)lt;
            i += lf;
            if (!all)
                done = 1;
        }
        else
        {
            if (len + 2 > cap)
            {
                cap *= 2;
                out = realloc(out, cap);
            }
            out[len++] = p[i++];
        }
    }
    r = gx_snew(out, (int32_t)len);
    free(out);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr np_shortdateformat(void)
{
    char b[80];
    size_t i;
    i_locale();
    snprintf(b, sizeof(b), "%s", i_loc.shortdate);
    /* Windows' pictures: M is the month; Delphi's are lower case */
    for (i = 0; b[i]; i++)
        b[i] = (char)tolower((unsigned char)b[i]);
    return gx_snew(b, (int32_t)strlen(b));
}

/*---------------------------------------------------------------------------*/
/* Format */

static void i_add(char **out, size_t *len, size_t *cap, const char *s, size_t n)
{
    if (*len + n + 1 > *cap)
    {
        *cap = (*len + n + 1) * 2;
        *out = realloc(*out, *cap);
    }
    memcpy(*out + *len, s, n);
    *len += n;
}

/*---------------------------------------------------------------------------*/

static void (*i_varstr)(const void *v, GxStr *r);

void np_setvarstr(void *f)
{
    i_varstr = (void (*)(const void *, GxStr *))f;
}

/*---------------------------------------------------------------------------*/

GxStr np_format(GxStr fmt, NPVarRec *args, intptr_t args__high)
{
    const char *f = gx_cstr(fmt);
    int32_t n = np_slen(fmt), i = 0;
    intptr_t argi = 0, nargs = args__high + 1;
    size_t cap = (size_t)n + 64, len = 0;
    char *out = malloc(cap);
    GxStr r, held = NULL;
#define FERR()                                                                                          \
    do                                                                                                  \
    {                                                                                                   \
        char msg[256];                                                                                  \
        free(out);                                                                                      \
        gx_sfree(&held);                                                                                \
        snprintf(msg, sizeof(msg), "Format '%s' invalid or incompatible with argument", f);             \
        np_throwc(1000, msg);                                                                           \
    } while (0)
    while (i < n)
    {
        char c = f[i];
        int left = 0, width = -1, prec = -1;
        char type, b[512];
        NPVarRec *a;
        size_t blen;
        if (c != '%')
        {
            i_add(&out, &len, &cap, &c, 1);
            i++;
            continue;
        }
        i++;
        if (i < n && f[i] == '%')
        {
            i_add(&out, &len, &cap, "%", 1);
            i++;
            continue;
        }
        /* [index:] */
        {
            int j = i, v = 0, digits = 0;
            while (j < n && isdigit((unsigned char)f[j]))
                v = v * 10 + (f[j++] - '0'), digits++;
            if (j < n && f[j] == ':' && digits > 0)
            {
                argi = v;
                i = j + 1;
            }
            else if (j < n && f[j] == ':' && f[i] == '*')
                ;
        }
        if (i < n && f[i] == '-')
            left = 1, i++;
        if (i < n && f[i] == '*')
        {
            if (argi >= nargs || args[argi].VType != 0)
                FERR();
            width = args[argi++].VInteger;
            i++;
        }
        else if (i < n && isdigit((unsigned char)f[i]))
        {
            width = 0;
            while (i < n && isdigit((unsigned char)f[i]))
                width = width * 10 + (f[i++] - '0');
        }
        if (i < n && f[i] == '.')
        {
            i++;
            if (i < n && f[i] == '*')
            {
                if (argi >= nargs || args[argi].VType != 0)
                    FERR();
                prec = args[argi++].VInteger;
                i++;
            }
            else
            {
                prec = 0;
                while (i < n && isdigit((unsigned char)f[i]))
                    prec = prec * 10 + (f[i++] - '0');
            }
        }
        if (i >= n)
            FERR();
        type = (char)tolower((unsigned char)f[i++]);
        if (argi >= nargs)
            FERR();
        a = &args[argi++];
        b[0] = '\0';
        switch (type)
        {
        case 'd':
        case 'u':
        case 'x':
        {
            int64_t v;
            char digits[64];
            int neg = 0;
            if (a->VType == 0)
                v = a->VInteger;
            else if (a->VType == 16)
                v = a->VInt64;
            else
                FERR();
            if (type == 'x')
                snprintf(digits, sizeof(digits), "%llX", (unsigned long long)(a->VType == 0 ? (uint32_t)v : (uint64_t)v));
            else if (type == 'u')
                snprintf(digits, sizeof(digits), "%llu", (unsigned long long)(a->VType == 0 ? (uint32_t)v : (uint64_t)v));
            else
            {
                neg = v < 0;
                snprintf(digits, sizeof(digits), "%llu", (unsigned long long)(neg ? -(uint64_t)v : (uint64_t)v));
            }
            {
                /* the precision: at least that many digits */
                int zeros = prec > (int)strlen(digits) ? prec - (int)strlen(digits) : 0, k = 0;
                if (neg)
                    b[k++] = '-';
                while (zeros-- > 0 && k < 200)
                    b[k++] = '0';
                snprintf(b + k, sizeof(b) - (size_t)k, "%s", digits);
            }
            break;
        }
        case 'e':
        case 'f':
        case 'g':
        case 'n':
        case 'm':
        {
            double v;
            if (a->VType == 3)
                v = a->VExtended;
            else
                FERR();
            if (type == 'e')
                i_exponent(b, sizeof(b), v, prec < 0 ? 15 : prec, 3, 1);
            else if (type == 'f')
                snprintf(b, sizeof(b), "%.*f", prec < 0 ? 2 : prec > 18 ? 18 : prec, v);
            else if (type == 'g')
                i_general(b, sizeof(b), v, prec < 0 ? 15 : prec);
            else
                snprintf(b, sizeof(b), "%.*f", prec < 0 ? 2 : prec > 18 ? 18 : prec, v);
            i_putdec(b);
            if (type == 'n' || type == 'm')
                i_group(b, sizeof(b));
            if (type == 'm')
            {
                char cur[200];
                i_locale();
                snprintf(cur, sizeof(cur), "%s%s", i_loc.cur, b);
                snprintf(b, sizeof(b), "%s", cur);
            }
            break;
        }
        case 'p':
            if (a->VType != 5)
                FERR();
            snprintf(b, sizeof(b), "%0*llX", (int)(sizeof(void *) * 2), (unsigned long long)(uintptr_t)a->VPointer);
            break;
        case 's':
        {
            const char *s = "";
            int32_t sl = 0;
            char ch;
            NPVarRec vs;
            GxStr hs = NULL;
            if (a->VType == 13 && i_varstr != NULL)
            {
                /* a Variant: its string, held like any other argument's */
                gx_sfree(&held);
                i_varstr(a->VVariant, &held);
                vs = np_vr_str(held);
                hs = held;
                a = &vs;
            }
            switch (a->VType)
            {
            case 11:
                if (hs == NULL)
                    hs = np_ptr2s(a->VAnsiString);
                s = gx_cstr(hs);
                sl = np_slen(hs);
                break;
            case 4:
                s = (const char *)a->VString + 1;
                sl = a->VString[0];
                break;
            case 6:
                s = a->VPChar != NULL ? (const char *)a->VPChar : "";
                sl = (int32_t)strlen(s);
                break;
            case 2:
                ch = (char)a->VChar;
                s = &ch;
                sl = 1;
                break;
            default:
                FERR();
            }
            if (prec >= 0 && sl > prec)
                sl = prec;
            /* a long string goes in as it is */
            if (width < 0 || sl >= width)
            {
                i_add(&out, &len, &cap, s, (size_t)sl);
                continue;
            }
            if (left)
            {
                i_add(&out, &len, &cap, s, (size_t)sl);
                while (sl < width)
                    i_add(&out, &len, &cap, " ", 1), sl++;
            }
            else
            {
                int32_t pad = width - sl;
                while (pad-- > 0)
                    i_add(&out, &len, &cap, " ", 1);
                i_add(&out, &len, &cap, s, (size_t)sl);
            }
            continue;
        }
        default:
            FERR();
        }
        blen = strlen(b);
        if (width > (int)blen && !left)
        {
            size_t pad = (size_t)width - blen;
            while (pad-- > 0)
                i_add(&out, &len, &cap, " ", 1);
        }
        i_add(&out, &len, &cap, b, blen);
        if (width > (int)blen && left)
        {
            size_t pad = (size_t)width - blen;
            while (pad-- > 0)
                i_add(&out, &len, &cap, " ", 1);
        }
    }
#undef FERR
    r = gx_snew(out, (int32_t)len);
    free(out);
    gx_sfree(&held);
    return r;
}

/*---------------------------------------------------------------------------*/
/* Files, folders, the environment */

#if defined(_WIN32)
static wchar_t *i_wide(GxStr s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, gx_cstr(s), -1, NULL, 0);
    wchar_t *w = malloc(sizeof(wchar_t) * (size_t)(n > 0 ? n : 1));
    if (n <= 0)
        w[0] = 0;
    else
        MultiByteToWideChar(CP_UTF8, 0, gx_cstr(s), -1, w, n);
    return w;
}
#endif

/*---------------------------------------------------------------------------*/

int np_fileexists(GxStr name, int32_t dir)
{
#if defined(_WIN32)
    wchar_t *w = i_wide(name);
    DWORD a = GetFileAttributesW(w);
    free(w);
    if (a == INVALID_FILE_ATTRIBUTES)
        return 0;
    return dir ? (a & FILE_ATTRIBUTE_DIRECTORY) != 0 : (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
#else
    struct stat st;
    if (stat(gx_cstr(name), &st) != 0)
        return 0;
    return dir ? S_ISDIR(st.st_mode) : !S_ISDIR(st.st_mode);
#endif
}

/*---------------------------------------------------------------------------*/

int np_deletefile(GxStr name)
{
#if defined(_WIN32)
    wchar_t *w = i_wide(name);
    int ok = DeleteFileW(w) != 0;
    free(w);
    return ok;
#else
    return unlink(gx_cstr(name)) == 0;
#endif
}

/*---------------------------------------------------------------------------*/

int np_renamefile(GxStr from, GxStr to)
{
#if defined(_WIN32)
    wchar_t *a = i_wide(from), *b = i_wide(to);
    int ok = MoveFileW(a, b) != 0;
    free(a);
    free(b);
    return ok;
#else
    return rename(gx_cstr(from), gx_cstr(to)) == 0;
#endif
}

/*---------------------------------------------------------------------------*/

int np_createdir(GxStr name)
{
#if defined(_WIN32)
    wchar_t *w = i_wide(name);
    int ok = CreateDirectoryW(w, NULL) != 0;
    free(w);
    return ok;
#else
    return mkdir(gx_cstr(name), 0777) == 0;
#endif
}

/*---------------------------------------------------------------------------*/

int np_removedir(GxStr name)
{
#if defined(_WIN32)
    wchar_t *w = i_wide(name);
    int ok = RemoveDirectoryW(w) != 0;
    free(w);
    return ok;
#else
    return rmdir(gx_cstr(name)) == 0;
#endif
}

/*---------------------------------------------------------------------------*/

GxStr np_getcurrentdir(void)
{
#if defined(_WIN32)
    wchar_t w[4096];
    char u[8192];
    DWORD n = GetCurrentDirectoryW(4096, w);
    int len;
    if (n == 0 || n >= 4096)
        return NULL;
    len = WideCharToMultiByte(CP_UTF8, 0, w, (int)n, u, (int)sizeof(u), NULL, NULL);
    return gx_snew(u, len);
#else
    char b[4096];
    if (getcwd(b, sizeof(b)) == NULL)
        return NULL;
    return gx_snew(b, (int32_t)strlen(b));
#endif
}

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
static GxStr i_env(int32_t index, int32_t *count)
{
    wchar_t *all = GetEnvironmentStringsW(), *p = all;
    GxStr r = NULL;
    int32_t n = 0;
    for (; p != NULL && *p; p += wcslen(p) + 1)
    {
        if (++n == index)
        {
            int len = WideCharToMultiByte(CP_UTF8, 0, p, -1, NULL, 0, NULL, NULL);
            char *u = malloc((size_t)(len > 0 ? len : 1));
            if (u != NULL && len > 0)
            {
                WideCharToMultiByte(CP_UTF8, 0, p, -1, u, len, NULL, NULL);
                r = gx_snew(u, len - 1);
            }
            free(u);
        }
    }
    if (all != NULL)
        FreeEnvironmentStringsW(all);
    *count = n;
    return r;
}
#else
extern char **environ;
static GxStr i_env(int32_t index, int32_t *count)
{
    GxStr r = NULL;
    int32_t n = 0;
    for (; environ != NULL && environ[n] != NULL; n++)
    {
        if (n + 1 == index)
            r = gx_snew(environ[n], (int32_t)strlen(environ[n]));
    }
    *count = n;
    return r;
}
#endif

int32_t np_envcount(void)
{
    int32_t n;
    (void)i_env(0, &n);
    return n;
}

GxStr np_envstr(int32_t index)
{
    int32_t n;
    return i_env(index, &n);
}

/*---------------------------------------------------------------------------*/

GxStr np_getenv(GxStr name)
{
#if defined(_WIN32)
    wchar_t *w = i_wide(name);
    wchar_t v[32768];
    char u[65536];
    DWORD n = GetEnvironmentVariableW(w, v, 32768);
    int len;
    free(w);
    if (n == 0 || n >= 32768)
        return NULL;
    len = WideCharToMultiByte(CP_UTF8, 0, v, (int)n, u, (int)sizeof(u), NULL, NULL);
    return gx_snew(u, len);
#else
    const char *v = getenv(gx_cstr(name));
    return v != NULL ? gx_snew(v, (int32_t)strlen(v)) : NULL;
#endif
}

/*---------------------------------------------------------------------------*/

void np_sleep(int32_t ms)
{
#if defined(_WIN32)
    Sleep((DWORD)(ms < 0 ? 0 : ms));
#else
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
#endif
}

/*---------------------------------------------------------------------------*/

int64_t np_tickcount(void)
{
#if defined(_WIN32)
    return (int64_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
}

/*---------------------------------------------------------------------------*/

GxStr np_syserrormessage(int32_t code)
{
    const char *s = strerror(code);
    return gx_snew(s, (int32_t)strlen(s));
}

/*---------------------------------------------------------------------------*/
/* (dynlibs) A shared library loaded while the program runs: LoadLibraryW, dlopen. The web page and the Atari load
   none. The last failure's text for GetLoadErrorStr */

#if defined(__wasm__) || defined(__EMSCRIPTEN__) || defined(__MINT__) || defined(__mc68000__)
#define NP_NO_DL 1
#elif !defined(_WIN32)
#include <dlfcn.h>
#endif

static _Thread_local char i_dlerr[512];

void *np_dl_open(GxStr name)
{
    const char *n = name != NULL ? name->s : "";
#if defined(NP_NO_DL)
    (void)n;
    snprintf(i_dlerr, sizeof(i_dlerr), "%s", "Dynamic libraries are not available on this platform");
    return NULL;
#elif defined(_WIN32)
    int len = MultiByteToWideChar(CP_UTF8, 0, n, -1, NULL, 0);
    wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (size_t)(len > 0 ? len : 1));
    HMODULE h;
    if (w == NULL)
        return NULL;
    w[0] = 0;
    if (len > 0)
        MultiByteToWideChar(CP_UTF8, 0, n, -1, w, len);
    /* with its whole path, what it needs itself is looked for beside it, not beside the program */
    h = wcschr(w, L':') != NULL || wcsncmp(w, L"\\\\", 2) == 0 ? LoadLibraryExW(w, NULL, LOAD_WITH_ALTERED_SEARCH_PATH) : LoadLibraryW(w);
    free(w);
    i_dlerr[0] = 0;
    if (h == NULL)
    {
        DWORD code = GetLastError();
        wchar_t msg[256];
        DWORD k = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, code, 0, msg, 256, NULL);
        while (k > 0 && (msg[k - 1] == L'\r' || msg[k - 1] == L'\n' || msg[k - 1] == L' ' || msg[k - 1] == L'.'))
            msg[--k] = 0;
        if (k == 0 || WideCharToMultiByte(CP_UTF8, 0, msg, -1, i_dlerr, (int)sizeof(i_dlerr), NULL, NULL) == 0)
            snprintf(i_dlerr, sizeof(i_dlerr), "error %lu", (unsigned long)code);
    }
    return (void *)h;
#else
    void *h = dlopen(n, RTLD_LAZY);
    i_dlerr[0] = 0;
    if (h == NULL)
    {
        const char *e = dlerror();
        snprintf(i_dlerr, sizeof(i_dlerr), "%s", e != NULL ? e : "dlopen failed");
    }
    return h;
#endif
}

void *np_dl_sym(void *lib, GxStr name)
{
    if (lib == NULL)
        return NULL;
#if defined(NP_NO_DL)
    (void)name;
    return NULL;
#elif defined(_WIN32)
    return (void *)GetProcAddress((HMODULE)lib, name != NULL ? name->s : "");
#else
    return dlsym(lib, name != NULL ? name->s : "");
#endif
}

/* Windows: by its number in the library's exports */
void *np_dl_ordinal(void *lib, uintptr_t ordinal)
{
#if defined(_WIN32)
    return lib != NULL ? (void *)GetProcAddress((HMODULE)lib, (LPCSTR)ordinal) : NULL;
#else
    (void)lib;
    (void)ordinal;
    return NULL;
#endif
}

int np_dl_close(void *lib)
{
    if (lib == NULL)
        return 0;
#if defined(NP_NO_DL)
    return 0;
#elif defined(_WIN32)
    return FreeLibrary((HMODULE)lib) ? 1 : 0;
#else
    return dlclose(lib) == 0;
#endif
}

/* external 'foo.dll' name 'x' (or index n) where the linker has no import library for foo: found at the
   first call; without it the program ends as with a missing file */
void *np_extproc(const char *lib, const char *name, int index)
{
    GxStr l = gx_snew(lib, (int32_t)strlen(lib)), n = gx_snew(name, (int32_t)strlen(name));
    void *h = np_dl_open(l), *p = h == NULL ? NULL : index != 0 ? np_dl_ordinal(h, (uintptr_t)index) : np_dl_sym(h, n);
    gx_sfree(&l);
    gx_sfree(&n);
    if (p == NULL)
    {
        fprintf(stderr, h == NULL ? "%s: %s\n" : "%s has no %s\n", lib, h == NULL ? i_dlerr : name);
        np_runerror(2);
    }
    return p;
}

GxStr np_dl_error(void)
{
    return gx_snew(i_dlerr, (int32_t)strlen(i_dlerr));
}

/*---------------------------------------------------------------------------*/

/* HInstance: the module the program's code is in (a DLL's own); MainInstance: the .exe's; CmdShow: how the one
   who started the program wants its window.  Elsewhere there is one module: 0 */
#ifdef _WIN32

extern IMAGE_DOS_HEADER __ImageBase;

NPUPtr np_hinstance(void)
{
    return (uintptr_t)&__ImageBase;
}

NPUPtr np_maininstance(void)
{
    return (uintptr_t)GetModuleHandleW(NULL);
}

int32_t np_cmdshow(void)
{
    STARTUPINFOW si;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    GetStartupInfoW(&si);
    return (si.dwFlags & STARTF_USESHOWWINDOW) != 0 ? si.wShowWindow : SW_SHOWNORMAL;
}

#else

NPUPtr np_hinstance(void)
{
    return 0;
}

NPUPtr np_maininstance(void)
{
    return 0;
}

int32_t np_cmdshow(void)
{
    return 1;
}

#endif
