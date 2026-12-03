/*
 * AES Everywhere
 * gxrt: conversions between numbers, strings and booleans
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

static int i_blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/*---------------------------------------------------------------------------*/

/* &H and &O numbers wrap like the literals: up to 4 hex digits Integer, up to 8 Long */
static int i_radix(const char *s, int32_t len, double *d)
{
    int shift = (s[1] == 'H' || s[1] == 'h') ? 4 : 3;
    uint64_t u = 0;
    int32_t i, digits = 0;
    for (i = 2; i < len; ++i)
    {
        char c = s[i];
        int v;
        if (c >= '0' && c <= '9')
            v = c - '0';
        else if (shift == 4 && c >= 'a' && c <= 'f')
            v = c - 'a' + 10;
        else if (shift == 4 && c >= 'A' && c <= 'F')
            v = c - 'A' + 10;
        else
            break;
        if (v >= (1 << shift))
            break;
        u = (u << shift) | (uint64_t)v;
        digits++;
    }

    if (digits == 0)
        return -1;
    if (shift == 4 ? digits <= 4 : u <= 0xFFFF)
        *d = (double)(int16_t)(uint16_t)u;
    else if (shift == 4 ? digits <= 8 : u <= 0xFFFFFFFF)
        *d = (double)(int32_t)(uint32_t)u;
    else
        *d = (double)(int64_t)u;
    return i;
}

/*---------------------------------------------------------------------------*/

/* A string as a number, as CDbl takes it: anything else is Type mismatch */
double gx_s2d(GxStr s)
{
    const char *p;
    int32_t b = 0, e;
    double d = 0;
    if (s == NULL)
        gx_err(13);
    p = s->s;
    e = s->len;
    while (b < e && i_blank(p[b]))
        ++b;
    while (e > b && i_blank(p[e - 1]))
        --e;
    if (b == e)
        gx_err(13);

    if (e - b > 2 && p[b] == '&')
    {
        if (i_radix(p + b, e - b, &d) != e - b)
            gx_err(13);
        return d;
    }
    else
    {
        char buf[96];
        char *end, *q;
        /* The locale's point and thousands separators */
        if (!i_cnum(p + b, e - b, buf, sizeof(buf)))
            gx_err(13);
        /* digits, a sign, a point, an exponent: strtod's hex and inf are not BASIC */
        for (q = buf; *q != '\0'; ++q)
        {
            if (!((*q >= '0' && *q <= '9') || *q == '+' || *q == '-' || *q == '.' || *q == 'e' || *q == 'E'))
                gx_err(13);
        }
        d = strtod(buf, &end);
        if (*end != '\0' || end == buf)
            gx_err(13);
        return gx_fd(d);
    }
}

/*---------------------------------------------------------------------------*/

/* Val: the number at the start, blanks ignored, 0 when there is none */
double gx_val(GxStr s)
{
    char buf[64];
    int32_t i, n = 0;
    double d = 0;
    if (s == NULL)
        return 0;
    for (i = 0; i < s->len && n < (int32_t)sizeof(buf) - 1; ++i)
    {
        if (!i_blank(s->s[i]))
            buf[n++] = s->s[i];
    }
    buf[n] = '\0';

    if (n > 2 && buf[0] == '&')
    {
        if (i_radix(buf, n, &d) < 0)
            return 0;
        return d;
    }
    else
    {
        int32_t k = 0;
        if (buf[k] == '+' || buf[k] == '-')
            ++k;
        while (buf[k] >= '0' && buf[k] <= '9')
            ++k;
        if (buf[k] == '.')
        {
            ++k;
            while (buf[k] >= '0' && buf[k] <= '9')
                ++k;
        }
        if (buf[k] == 'e' || buf[k] == 'E' || buf[k] == 'd' || buf[k] == 'D')
        {
            int32_t m = k + 1;
            if (buf[m] == '+' || buf[m] == '-')
                ++m;
            if (buf[m] >= '0' && buf[m] <= '9')
            {
                buf[k] = 'E';
                k = m;
                while (buf[k] >= '0' && buf[k] <= '9')
                    ++k;
            }
        }
        buf[k] = '\0';
        d = strtod(buf, NULL);
        return gx_fd(d);
    }
}

/*---------------------------------------------------------------------------*/

gxbool gx_s2bool(GxStr s)
{
    GxStr t = gx_trim(s);
    gxbool b;
    if (t != NULL && t->len == 4 && gx_scmp(t, &(gxstr_t)GX_LIT("true", 4, 4), 1) == 0)
        b = -1;
    else if (t != NULL && t->len == 5 && gx_scmp(t, &(gxstr_t)GX_LIT("false", 5, 5), 1) == 0)
        b = 0;
    else
        b = GX_B(gx_s2d(s) != 0);
    gx_sfree(&t);
    return b;
}

/*---------------------------------------------------------------------------*/

GxStr gx_istr(int64_t n)
{
    char b[32];
    int len = snprintf(b, sizeof(b), "%lld", (long long)n);
    return gx_snew(b, len);
}

/*---------------------------------------------------------------------------*/

/* VB6's way: the shortest of the given digits, an exponent from E+15 or below E-5, E+15 not E+015 */
static GxStr i_fmt(double d, int digits)
{
    char b[48];
    char *e;
    int len;
    if (d == 0)
        return gx_snew("0", 1);
    len = snprintf(b, sizeof(b), "%.*G", digits, d);
    e = strchr(b, 'E');
    if (e != NULL)
    {
        char *x = e + 2;
        while (x[0] == '0' && x[1] != '\0' && x[2] != '\0')
            memmove(x, x + 1, strlen(x));
        len = (int)strlen(b);
    }
    return gx_snew(b, len);
}

/*---------------------------------------------------------------------------*/

/* Write #: the point is always '.' */
GxStr i_dinv(double d)
{
    return i_fmt(d, 15);
}

/*---------------------------------------------------------------------------*/

/* CStr: the locale's point */
GxStr gx_dstr(double d)
{
    return i_locnum(i_fmt(d, 15));
}

/*---------------------------------------------------------------------------*/

GxStr gx_fstr(float f)
{
    return i_locnum(i_fmt((double)f, 7));
}

/*---------------------------------------------------------------------------*/

GxStr gx_bstr(gxbool b)
{
    return b != 0 ? gx_snew("True", 4) : gx_snew("False", 5);
}

/*---------------------------------------------------------------------------*/

/* Str and Print: no 0 before the point (.5, -.5), a space where a positive number's sign would be */
GxStr i_numout(GxStr s)
{
    const char *p = s->s;
    int neg = p[0] == '-';
    char b[48];
    int n = 0;
    GxStr r;
    if (s->len >= (int32_t)sizeof(b) - 2)
        return s;
    b[n++] = neg ? '-' : ' ';
    i_locale();
    if (p[neg] == '0' && (p[neg + 1] == '.' || strncmp(p + neg + 1, i_loc.dec, strlen(i_loc.dec)) == 0) && p[neg + 1] != '\0')
        neg++;
    memcpy(b + n, p + neg, (size_t)(s->len - neg));
    n += s->len - neg;
    r = gx_snew(b, n);
    gx_sfree(&s);
    return r;
}

/*---------------------------------------------------------------------------*/

static GxStr i_signed(GxStr s)
{
    return i_numout(s);
}

/*---------------------------------------------------------------------------*/

GxStr gx_str_i(int64_t n)
{
    return i_signed(gx_istr(n));
}

/*---------------------------------------------------------------------------*/

/* Str knows only the point, as in VB6 */
GxStr gx_str_d(double d)
{
    return i_signed(i_fmt(d, 15));
}

/*---------------------------------------------------------------------------*/

GxStr gx_str_f(float f)
{
    return i_signed(i_fmt((double)f, 7));
}

/*---------------------------------------------------------------------------*/

uint8_t gx_d2b(double d)
{
    double r = nearbyint(d);
    if (r < 0 || r > 255)
        gx_err(6);
    return (uint8_t)r;
}

/*---------------------------------------------------------------------------*/

int16_t gx_d2i(double d)
{
    double r = nearbyint(d);
    if (r < INT16_MIN || r > INT16_MAX)
        gx_err(6);
    return (int16_t)r;
}

/*---------------------------------------------------------------------------*/

int32_t gx_d2l(double d)
{
    double r = nearbyint(d);
    if (r < INT32_MIN || r > INT32_MAX)
        gx_err(6);
    return (int32_t)r;
}

/*---------------------------------------------------------------------------*/

int64_t gx_d2ll(double d)
{
    double r = nearbyint(d);
    if (r < -9223372036854775808.0 || r >= 9223372036854775808.0)
        gx_err(6);
    return (int64_t)r;
}

/*---------------------------------------------------------------------------*/

float gx_d2f(double d)
{
    if (d > FLT_MAX || d < -FLT_MAX)
        gx_err(6);
    return (float)d;
}

/*---------------------------------------------------------------------------*/

uint8_t gx_ll2b(int64_t n)
{
    if (n < 0 || n > 255)
        gx_err(6);
    return (uint8_t)n;
}

/*---------------------------------------------------------------------------*/

int16_t gx_ll2i(int64_t n)
{
    if (n < INT16_MIN || n > INT16_MAX)
        gx_err(6);
    return (int16_t)n;
}

/*---------------------------------------------------------------------------*/

int32_t gx_ll2l(int64_t n)
{
    if (n < INT32_MIN || n > INT32_MAX)
        gx_err(6);
    return (int32_t)n;
}

/*---------------------------------------------------------------------------*/

double gx_round(double d, int32_t digits)
{
    double m;
    if (digits < 0 || digits > 22)
        gx_err(5);
    m = pow(10.0, digits);
    return nearbyint(d * m) / m;
}

/*---------------------------------------------------------------------------*/

double gx_int(double d)
{
    return floor(d);
}

/*---------------------------------------------------------------------------*/

double gx_fix(double d)
{
    return trunc(d);
}
