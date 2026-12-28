/*
 * AES-X
 * gxrt: Decimal, what CDec gives a Variant (A13 V5)
 *
 * VB6's (OLE's) Decimal: a whole number of 96 bits and a sign over a power of ten, 0 to
 * 28 places. The Variant holds it itself: the low 64 bits in u.i, the high 32 in pad, the
 * scale and the sign in the upper half of vt (GXV_ISDEC looks at the lower). Its
 * arithmetic keeps 28 or 29 digits, the last rounded half to even; one with any other
 * number but a Date is a Decimal. No 128-bit integers: 32-bit machines have none.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define i_LIMBS 7 /* 96 bits aligned by up to 28 places: 190 bits, and one more limb */

typedef struct _dec_t i_Dec;
struct _dec_t
{
    uint32_t w[i_LIMBS]; /* the lowest first */
    int scale;
    int neg;
};

/*---------------------------------------------------------------------------*/

static int i_zero(const uint32_t *w)
{
    int i;
    for (i = 0; i < i_LIMBS; ++i)
    {
        if (w[i] != 0)
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/* w = w * m + a */
static void i_muladd(uint32_t *w, uint32_t m, uint32_t a)
{
    uint64_t c = a;
    int i;
    for (i = 0; i < i_LIMBS; ++i)
    {
        c += (uint64_t)w[i] * m;
        w[i] = (uint32_t)c;
        c >>= 32;
    }
}

/*---------------------------------------------------------------------------*/

/* w = w / 10, the remainder */
static uint32_t i_div10(uint32_t *w)
{
    uint64_t r = 0;
    int i;
    for (i = i_LIMBS - 1; i >= 0; --i)
    {
        r = (r << 32) | w[i];
        w[i] = (uint32_t)(r / 10);
        r %= 10;
    }
    return (uint32_t)r;
}

/*---------------------------------------------------------------------------*/

static int i_cmpw(const uint32_t *a, const uint32_t *b)
{
    int i;
    for (i = i_LIMBS - 1; i >= 0; --i)
    {
        if (a[i] != b[i])
            return a[i] < b[i] ? -1 : 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static void i_addw(uint32_t *a, const uint32_t *b)
{
    uint64_t c = 0;
    int i;
    for (i = 0; i < i_LIMBS; ++i)
    {
        c += (uint64_t)a[i] + b[i];
        a[i] = (uint32_t)c;
        c >>= 32;
    }
}

/*---------------------------------------------------------------------------*/

/* a - b, a the larger */
static void i_subw(uint32_t *a, const uint32_t *b)
{
    int64_t c = 0;
    int i;
    for (i = 0; i < i_LIMBS; ++i)
    {
        c += (int64_t)a[i] - b[i];
        a[i] = (uint32_t)c;
        c >>= 32;
    }
}

/*---------------------------------------------------------------------------*/

/* Places dropped until no more than places of them are left and the number has 96 bits, the last rounded half to
 * even; more: what was lost before, not 0 */
static void i_fit(i_Dec *d, int places, int more)
{
    for (;;)
    {
        uint32_t last = 0;
        int cut = 0;
        while (d->scale > places || (d->w[3] | d->w[4] | d->w[5] | d->w[6]) != 0)
        {
            if (d->scale == 0)
                gx_err(6);
            more |= cut && last != 0;
            last = i_div10(d->w);
            d->scale--;
            cut = 1;
        }
        if (!cut)
            break;
        if (last > 5 || (last == 5 && (more || (d->w[0] & 1))))
            i_muladd(d->w, 1, 1); /* (a 97th bit: once more round) */
        more = 0;
    }
    if (i_zero(d->w))
        d->neg = 0;
}

/*---------------------------------------------------------------------------*/

static GxVar i_pack(i_Dec *d)
{
    GxVar v;
    i_fit(d, 28, 0);
    v.vt = GXV_DECIMAL | (d->scale << 16) | (d->neg ? 1 << 24 : 0);
    v.pad = (int32_t)d->w[2];
    v.u.i = (int64_t)(((uint64_t)d->w[1] << 32) | d->w[0]);
    return v;
}

/*---------------------------------------------------------------------------*/

static i_Dec i_unpack(GxVar v)
{
    i_Dec d;
    memset(&d, 0, sizeof(d));
    d.w[0] = (uint32_t)(uint64_t)v.u.i;
    d.w[1] = (uint32_t)((uint64_t)v.u.i >> 32);
    d.w[2] = (uint32_t)v.pad;
    d.scale = (v.vt >> 16) & 0xFF;
    d.neg = (v.vt >> 24) & 1;
    return d;
}

/*---------------------------------------------------------------------------*/

/* A number as C writes it ("-12.5E+3"); 0 when it is none */
static int i_parse(const char *s, i_Dec *d)
{
    int digits = 0, point = 0, exp = 0, lost = 0, more = 0;
    uint32_t first = 0;
    memset(d, 0, sizeof(*d));
    if (*s == '+' || *s == '-')
        d->neg = *s++ == '-';
    for (; (*s >= '0' && *s <= '9') || (*s == '.' && !point); ++s)
    {
        if (*s == '.')
        {
            point = 1;
            continue;
        }
        digits++;
        /* 30 digits are kept (99 bits), those past them only rounded by */
        if (d->w[3] >= 4)
        {
            if (lost++ == 0)
                first = (uint32_t)(*s - '0');
            else
                more |= *s != '0';
            exp += !point;
            continue;
        }
        i_muladd(d->w, 10, (uint32_t)(*s - '0'));
        d->scale += point;
    }
    if (digits == 0)
        return 0;
    if (*s == 'E' || *s == 'e')
    {
        char *end;
        long e = strtol(s + 1, &end, 10);
        if (end == s + 1)
            return 0;
        s = end;
        exp += (int)(e > 9999 ? 9999 : (e < -9999 ? -9999 : e));
    }
    if (*s != '\0')
        return 0;
    if (i_zero(d->w))
    {
        d->scale = 0;
        d->neg = 0;
        return 1;
    }
    d->scale -= exp;
    if (d->scale > 60)
    {
        memset(d, 0, sizeof(*d));
        return 1;
    }
    while (d->scale < 0)
    {
        if (d->w[4] != 0)
            gx_err(6);
        i_muladd(d->w, 10, 0);
        d->scale++;
    }
    i_fit(d, 28, more || first != 0);
    return 1;
}

/*---------------------------------------------------------------------------*/

static i_Dec i_ofll(int64_t n, int scale)
{
    i_Dec d;
    uint64_t u = n < 0 ? (uint64_t)0 - (uint64_t)n : (uint64_t)n;
    memset(&d, 0, sizeof(d));
    d.w[0] = (uint32_t)u;
    d.w[1] = (uint32_t)(u >> 32);
    d.neg = n < 0;
    d.scale = scale;
    return d;
}

/*---------------------------------------------------------------------------*/

/* A Double's 15 digits, a Single's 7, as VB6 takes them */
static i_Dec i_ofd(double v, int digits)
{
    char b[48];
    i_Dec d;
    snprintf(b, sizeof(b), "%.*E", digits - 1, v);
    if (!i_parse(b, &d))
        gx_err(6);
    return d;
}

/*---------------------------------------------------------------------------*/

static i_Dec i_of(GxVar v)
{
    i_Dec d;
    if (GXV_ISDEC(v.vt))
        return i_unpack(v);
    switch (v.vt)
    {
    case GXV_NULL:
        gx_err(94);
    case GXV_SINGLE:
        return i_ofd(v.u.d, 7);
    case GXV_DOUBLE:
    case GXV_DATE:
        return i_ofd(v.u.d, 15);
    case GXV_CURRENCY:
        return i_ofll(v.u.i, 4);
    case GXV_STRING:
    {
        /* all its digits, when it is a plain number in the locale's way; else what CDbl makes of it (&HFF) */
        char b[128];
        int32_t from = 0, to = v.u.s != NULL ? v.u.s->len : 0;
        while (from < to && v.u.s->s[from] == ' ')
            ++from;
        while (to > from && v.u.s->s[to - 1] == ' ')
            --to;
        if (from < to && i_cnum(v.u.s->s + from, to - from, b, sizeof(b)) && i_parse(b, &d))
            return d;
        return i_ofd(gx_s2d(v.u.s), 15);
    }
    case GXV_EMPTY:
        return i_ofll(0, 0);
    default:
        return i_ofll(gx_v2ll(v), 0);
    }
}

/*---------------------------------------------------------------------------*/

/* CDec */
GxVar gx_vdec(GxVar v)
{
    i_Dec d = i_of(v);
    return i_pack(&d);
}

/*---------------------------------------------------------------------------*/

/* Its digits with a '.', no zeros after the last one that counts */
static int i_text(GxVar v, char *out)
{
    i_Dec d = i_unpack(v);
    char b[40];
    int n = 0, k = 0, i;
    while (!i_zero(d.w))
        b[n++] = (char)('0' + i_div10(d.w));
    while (n <= d.scale)
        b[n++] = '0';
    while (k < d.scale && b[k] == '0')
        ++k;
    i = 0;
    if (d.neg)
        out[i++] = '-';
    while (n > k)
    {
        --n;
        out[i++] = b[n];
        if (n == d.scale && n > k)
            out[i++] = '.';
    }
    out[i] = '\0';
    return i;
}

/*---------------------------------------------------------------------------*/

GxStr i_decstr(GxVar v)
{
    char b[48];
    int n = i_text(v, b);
    return gx_snew(b, n);
}

/*---------------------------------------------------------------------------*/

double i_dec2d(GxVar v)
{
    char b[48];
    i_text(v, b);
    return strtod(b, NULL);
}

/*---------------------------------------------------------------------------*/

/* times 10 ^ places, a whole number (0: a LongLong's, 4: a Currency's) */
int64_t i_dec2ll(GxVar v, int places)
{
    i_Dec d = i_unpack(v);
    uint64_t u;
    i_fit(&d, places, 0);
    for (; d.scale < places; ++d.scale)
        i_muladd(d.w, 10, 0);
    u = ((uint64_t)d.w[1] << 32) | d.w[0];
    if (d.w[2] != 0 || d.w[3] != 0 || u > (uint64_t)INT64_MAX + (d.neg ? 1 : 0))
        gx_err(6);
    return d.neg ? (int64_t)((uint64_t)0 - u) : (int64_t)u;
}

/*---------------------------------------------------------------------------*/

static void i_align(i_Dec *a, i_Dec *b)
{
    for (; a->scale < b->scale; ++a->scale)
        i_muladd(a->w, 10, 0);
    for (; b->scale < a->scale; ++b->scale)
        i_muladd(b->w, 10, 0);
}

/*---------------------------------------------------------------------------*/

int i_deccmp(GxVar x, GxVar y)
{
    i_Dec a = i_of(x), b = i_of(y);
    int c;
    if (a.neg != b.neg)
        return a.neg ? -1 : 1;
    i_align(&a, &b);
    c = i_cmpw(a.w, b.w);
    return a.neg ? -c : c;
}

/*---------------------------------------------------------------------------*/

static i_Dec i_quotient(i_Dec a, i_Dec b)
{
    static const uint32_t TENTH[i_LIMBS] = {0x99999999u, 0x99999999u, 0x19999999u}; /* 2 ^ 96 / 10 */
    i_Dec q;
    int i, k;
    if (i_zero(b.w))
        gx_err(11);
    memset(&q, 0, sizeof(q));
    q.neg = a.neg != b.neg;
    q.scale = a.scale - b.scale;
    for (; q.scale < 0; ++q.scale)
        i_muladd(a.w, 10, 0);
    /* a / b, bit by bit; a.w gets the remainder */
    {
        uint32_t r[i_LIMBS] = {0};
        for (i = i_LIMBS * 32 - 1; i >= 0; --i)
        {
            i_addw(r, r);
            r[0] |= (a.w[i / 32] >> (i % 32)) & 1;
            i_addw(q.w, q.w);
            if (i_cmpw(r, b.w) >= 0)
            {
                i_subw(r, b.w);
                q.w[0] |= 1;
            }
        }
        /* more digits, while there are any and there is place for them */
        while (!i_zero(r) && q.scale < 28 && i_cmpw(q.w, TENTH) < 0)
        {
            i_muladd(r, 10, 0);
            for (k = 0; i_cmpw(r, b.w) >= 0; ++k)
                i_subw(r, b.w);
            i_muladd(q.w, 10, (uint32_t)k);
            q.scale++;
        }
        i_addw(r, r);
        k = i_cmpw(r, b.w);
        if (k > 0 || (k == 0 && (q.w[0] & 1)))
            i_muladd(q.w, 1, 1);
    }
    return q;
}

/*---------------------------------------------------------------------------*/

/* GXOP_ADD, SUB, MUL, DIV */
GxVar i_decop(int32_t op, GxVar x, GxVar y)
{
    i_Dec a = i_of(x), b = i_of(y), r;
    int i, j;
    if (op == GXOP_DIV)
    {
        r = i_quotient(a, b);
        return i_pack(&r);
    }
    if (op == GXOP_MUL)
    {
        memset(&r, 0, sizeof(r));
        r.scale = a.scale + b.scale;
        r.neg = a.neg != b.neg;
        for (i = 0; i < 3; ++i)
        {
            uint64_t c = 0;
            for (j = 0; j < 3; ++j)
            {
                c += (uint64_t)a.w[i] * b.w[j] + r.w[i + j];
                r.w[i + j] = (uint32_t)c;
                c >>= 32;
            }
            r.w[i + 3] = (uint32_t)c;
        }
        return i_pack(&r);
    }
    if (op == GXOP_SUB)
        b.neg = !b.neg;
    i_align(&a, &b);
    if (a.neg == b.neg)
    {
        i_addw(a.w, b.w);
        return i_pack(&a);
    }
    if (i_cmpw(a.w, b.w) < 0)
    {
        r = a;
        a = b;
        b = r;
    }
    i_subw(a.w, b.w);
    return i_pack(&a);
}
