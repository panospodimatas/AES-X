/*
 * AES-X
 * gxrt: Variant and Currency
 *
 * VB6's rules: Null goes through arithmetic (and & takes it as ""), Empty is 0 or "",
 * + of two strings joins them, Integer arithmetic that overflows gives a Long and Long
 * one a Double, and a number is less than a string when both are Variants.
 * Comparisons give a Boolean here (Null compares False), not a Null Variant.
 * A Decimal (CDec) with any number but a Date makes a Decimal: gxdec.c.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define i_MISSING 0x80020004LL

/*===========================================================================*/
/* Currency                                                                  */
/*===========================================================================*/

int64_t gx_ll2cur(int64_t n)
{
    int64_t r;
    if (__builtin_mul_overflow(n, (int64_t)10000, &r))
        gx_err(6);
    return r;
}

/*---------------------------------------------------------------------------*/

/* Four decimals, the last rounded half to even */
int64_t gx_d2cur(double d)
{
    double r = nearbyint(d * 10000.0);
    if (r < -9223372036854775808.0 || r >= 9223372036854775808.0)
        gx_err(6);
    return (int64_t)r;
}

/*---------------------------------------------------------------------------*/

/*
 * The magnitude p (four 32-bit limbs, most significant first) / 10000, the remainder
 * rounded half to even, with a sign; no 128-bit integers (32-bit x86 has none)
 */
static int64_t i_div10k(uint32_t limbs[4], int neg)
{
    uint64_t rem = 0, q[4];
    int i;
    for (i = 0; i < 4; ++i)
    {
        uint64_t cur = (rem << 32) | limbs[i];
        q[i] = cur / 10000;
        rem = cur % 10000;
    }
    if (rem > 5000 || (rem == 5000 && (q[3] & 1)))
    {
        /* one more, carried up */
        for (i = 3; i >= 0; --i)
        {
            q[i]++;
            if (q[i] <= 0xFFFFFFFFu)
                break;
            q[i] = 0;
        }
    }
    if (q[0] != 0 || q[1] != 0)
        gx_err(6);
    {
        uint64_t u = (q[2] << 32) | q[3];
        if (neg)
        {
            if (u > (uint64_t)INT64_MAX + 1)
                gx_err(6);
            return u == (uint64_t)INT64_MAX + 1 ? INT64_MIN : -(int64_t)u;
        }
        if (u > (uint64_t)INT64_MAX)
            gx_err(6);
        return (int64_t)u;
    }
}

/*---------------------------------------------------------------------------*/

static uint64_t i_mag(int64_t a)
{
    return a < 0 ? (uint64_t)0 - (uint64_t)a : (uint64_t)a;
}

/*---------------------------------------------------------------------------*/

int64_t gx_curmul(int64_t a, int64_t b)
{
    uint64_t ua = i_mag(a), ub = i_mag(b);
    uint64_t a0 = ua & 0xFFFFFFFFu, a1 = ua >> 32, b0 = ub & 0xFFFFFFFFu, b1 = ub >> 32;
    uint64_t p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
    uint64_t mid = (p00 >> 32) + (p01 & 0xFFFFFFFFu) + (p10 & 0xFFFFFFFFu);
    uint64_t hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
    uint32_t limbs[4];
    limbs[0] = (uint32_t)(hi >> 32);
    limbs[1] = (uint32_t)hi;
    limbs[2] = (uint32_t)mid;
    limbs[3] = (uint32_t)p00;
    return i_div10k(limbs, (a < 0) != (b < 0));
}

/*---------------------------------------------------------------------------*/

int64_t gx_cur2ll(int64_t c)
{
    uint64_t u = i_mag(c);
    uint32_t limbs[4];
    limbs[0] = 0;
    limbs[1] = 0;
    limbs[2] = (uint32_t)(u >> 32);
    limbs[3] = (uint32_t)u;
    return i_div10k(limbs, c < 0);
}

/*---------------------------------------------------------------------------*/

/* CStr: up to four decimals, the locale's point */
GxStr gx_curstr(int64_t c)
{
    char b[48];
    uint64_t u = c < 0 ? (uint64_t)0 - (uint64_t)c : (uint64_t)c;
    uint64_t ip = u / 10000, fp = u % 10000;
    int n = snprintf(b, sizeof(b), "%s%llu", c < 0 ? "-" : "", (unsigned long long)ip);
    if (fp != 0)
    {
        char f[8];
        int k;
        snprintf(f, sizeof(f), "%04llu", (unsigned long long)fp);
        for (k = 4; k > 0 && f[k - 1] == '0'; --k)
            ;
        f[k] = '\0';
        n += snprintf(b + n, sizeof(b) - (size_t)n, ".%s", f);
    }
    return i_locnum(gx_snew(b, n));
}

/*===========================================================================*/
/* Making and freeing                                                        */
/*===========================================================================*/

GxVar gx_vfromi(int64_t n, int32_t vt)
{
    GxVar v;
    v.vt = vt;
    v.pad = 0;
    v.u.i = n;
    return v;
}

/*---------------------------------------------------------------------------*/

GxVar gx_vfromd(double d, int32_t vt)
{
    GxVar v;
    v.vt = vt;
    v.pad = 0;
    v.u.d = d;
    return v;
}

/*---------------------------------------------------------------------------*/

GxVar gx_vfroms(GxStr s)
{
    GxVar v;
    v.vt = GXV_STRING;
    v.pad = 0;
    v.u.s = gx_sref(s);
    return v;
}

/*---------------------------------------------------------------------------*/

GxVar gx_vfromb(gxbool b)
{
    return gx_vfromi(b != 0 ? -1 : 0, GXV_BOOLEAN);
}

/*---------------------------------------------------------------------------*/

static int32_t i_vt_of(int32_t type)
{
    switch (type)
    {
    case GXT_BYTE:
        return GXV_BYTE;
    case GXT_INTEGER:
        return GXV_INTEGER;
    case GXT_LONG:
        return GXV_LONG;
    case GXT_LONGLONG:
        return GXV_LONGLONG;
    case GXT_SINGLE:
        return GXV_SINGLE;
    case GXT_DOUBLE:
        return GXV_DOUBLE;
    case GXT_CURRENCY:
        return GXV_CURRENCY;
    case GXT_DATE:
        return GXV_DATE;
    case GXT_STRING:
        return GXV_STRING;
    case GXT_BOOLEAN:
        return GXV_BOOLEAN;
    case GXT_VARIANT:
        return GXV_VARIANT;
    case GXT_OBJECT:
        return GXV_OBJECT;
    default:
        return 36; /* vbUserDefinedType */
    }
}

/*---------------------------------------------------------------------------*/

/* A copy of the array goes into the Variant */
GxVar gx_vfroma(GxArray *a)
{
    GxVar v;
    memset(&v, 0, sizeof(v));
    if (a == NULL)
    {
        v.vt = GXV_ARRAY | GXV_VARIANT;
        return v;
    }
    v.vt = GXV_ARRAY | i_vt_of(a->type);
    gx_acopyx(&v.u.a, a);
    v.u.a->fixed = 0;
    return v;
}

/*---------------------------------------------------------------------------*/

GxVar gx_vnull(void)
{
    return gx_vfromi(0, GXV_NULL);
}

/*---------------------------------------------------------------------------*/

GxVar gx_vmissing(void)
{
    return gx_vfromi(i_MISSING, GXV_ERROR);
}

/*---------------------------------------------------------------------------*/

void gx_vfree(GxVar *v)
{
    if (v->vt == GXV_STRING)
        gx_sfree(&v->u.s);
    else if (v->vt == GXV_OBJECT)
        gx_ofree((GxObj **)&v->u.o);
    else if (v->vt & GXV_ARRAY)
        gx_afree(&v->u.a);
    memset(v, 0, sizeof(GxVar));
}

/*---------------------------------------------------------------------------*/

GxVar gx_vchoose(double index, int32_t n, const GxVar *v)
{
    GxVar r = gx_vnull();
    int64_t i = (int64_t)floor(index);
    if (i >= 1 && i <= n)
        gx_vset(&r, v[i - 1]);
    return r;
}

/*---------------------------------------------------------------------------*/

GxVar gx_vswitch(int32_t n, const GxVar *cv)
{
    GxVar r = gx_vnull();
    int32_t i;
    for (i = 0; i + 1 < n; i += 2)
    {
        if (gx_v2b(cv[i]))
        {
            gx_vset(&r, cv[i + 1]);
            break;
        }
    }
    return r;
}

/*---------------------------------------------------------------------------*/

void gx_vset(GxVar *dst, GxVar src)
{
    GxVar n = src;
    if (src.vt == GXV_STRING)
        gx_sref(src.u.s);
    else if (src.vt == GXV_OBJECT)
        gx_oref((GxObj *)src.u.o);
    else if (src.vt & GXV_ARRAY)
    {
        n.u.a = NULL;
        gx_acopyx(&n.u.a, src.u.a);
    }
    gx_vfree(dst);
    *dst = n;
}

/*---------------------------------------------------------------------------*/

void gx_vmove(GxVar *dst, GxVar *src)
{
    gx_vfree(dst);
    *dst = *src;
    memset(src, 0, sizeof(GxVar));
}

/*===========================================================================*/
/* Conversions                                                               */
/*===========================================================================*/

GX_NORETURN static void i_null(void)
{
    gx_err(94);
}

/*---------------------------------------------------------------------------*/

static int i_isint(int32_t vt)
{
    return vt == GXV_BYTE || vt == GXV_INTEGER || vt == GXV_LONG || vt == GXV_LONGLONG || vt == GXV_BOOLEAN || vt == GXV_EMPTY;
}

/*---------------------------------------------------------------------------*/

double gx_v2d(GxVar v)
{
    switch (v.vt)
    {
    case GXV_EMPTY:
        return 0;
    case GXV_NULL:
        i_null();
    case GXV_SINGLE:
    case GXV_DOUBLE:
    case GXV_DATE:
        return v.u.d;
    case GXV_CURRENCY:
        return (double)v.u.i / 10000.0;
    case GXV_STRING:
        return gx_s2d(v.u.s);
    default:
        if (i_isint(v.vt))
            return (double)v.u.i;
        if (GXV_ISDEC(v.vt))
            return i_dec2d(v);
        gx_err(13);
    }
}

/*---------------------------------------------------------------------------*/

int64_t gx_v2ll(GxVar v)
{
    switch (v.vt)
    {
    case GXV_EMPTY:
        return 0;
    case GXV_NULL:
        i_null();
    case GXV_SINGLE:
    case GXV_DOUBLE:
    case GXV_DATE:
        return gx_d2ll(v.u.d);
    case GXV_CURRENCY:
        return gx_cur2ll(v.u.i);
    case GXV_STRING:
        return gx_d2ll(gx_s2d(v.u.s));
    default:
        if (i_isint(v.vt))
            return v.u.i;
        if (GXV_ISDEC(v.vt))
            return i_dec2ll(v, 0);
        gx_err(13);
    }
}

/*---------------------------------------------------------------------------*/

int64_t gx_v2cur(GxVar v)
{
    if (v.vt == GXV_CURRENCY)
        return v.u.i;
    if (i_isint(v.vt) && v.vt != GXV_EMPTY)
        return gx_ll2cur(v.u.i);
    if (GXV_ISDEC(v.vt))
        return i_dec2ll(v, 4);
    return gx_d2cur(gx_v2d(v));
}

/*---------------------------------------------------------------------------*/

double gx_v2date(GxVar v)
{
    if (v.vt == GXV_STRING)
        return gx_s2date(v.u.s);
    return gx_d2date(gx_v2d(v));
}

/*---------------------------------------------------------------------------*/

GxStr gx_v2s(GxVar v)
{
    switch (v.vt)
    {
    case GXV_EMPTY:
        return NULL;
    case GXV_NULL:
        i_null();
    case GXV_STRING:
        return gx_sref(v.u.s);
    case GXV_SINGLE:
        return gx_fstr((float)v.u.d);
    case GXV_DOUBLE:
        return gx_dstr(v.u.d);
    case GXV_DATE:
        return gx_datestr(v.u.d);
    case GXV_CURRENCY:
        return gx_curstr(v.u.i);
    case GXV_BOOLEAN:
        return gx_bstr((gxbool)v.u.i);
    case GXV_ERROR:
    {
        /* CVErr(2007): "Error 2007" */
        char b[24];
        return gx_snew(b, snprintf(b, sizeof(b), "Error %d", (int)gx_errcode(v)));
    }
    default:
        if (i_isint(v.vt))
            return gx_istr(v.u.i);
        if (GXV_ISDEC(v.vt))
            return i_locnum(i_decstr(v));
        gx_err(13);
    }
}

/*---------------------------------------------------------------------------*/

gxbool gx_v2b(GxVar v)
{
    switch (v.vt)
    {
    case GXV_EMPTY:
        return 0;
    case GXV_NULL:
        i_null();
    case GXV_STRING:
        return gx_s2bool(v.u.s);
    case GXV_SINGLE:
    case GXV_DOUBLE:
    case GXV_DATE:
        return GX_B(v.u.d != 0);
    default:
        if (i_isint(v.vt) || v.vt == GXV_CURRENCY)
            return GX_B(v.u.i != 0);
        if (GXV_ISDEC(v.vt))
            return GX_B(v.u.i != 0 || v.pad != 0);
        gx_err(13);
    }
}

/*---------------------------------------------------------------------------*/

/* If v: Null is not true */
gxbool gx_vtrue(GxVar v)
{
    if (v.vt == GXV_NULL)
        return 0;
    return gx_v2b(v);
}

/*---------------------------------------------------------------------------*/

GxArray *gx_varr(GxVar v)
{
    if (!(v.vt & GXV_ARRAY))
        gx_err(13);
    if (v.u.a == NULL)
        gx_err(9);
    return v.u.a;
}

/*---------------------------------------------------------------------------*/

/* arr = v: the array of the Variant, a copy, if its elements are those of arr */
GxArray *gx_v2a(GxVar v, int32_t type)
{
    GxArray *a = NULL;
    if (!(v.vt & GXV_ARRAY) || (v.u.a != NULL && v.u.a->type != type))
        gx_err(13);
    gx_acopyx(&a, v.u.a);
    if (a != NULL)
        a->fixed = 0;
    return a;
}

/*===========================================================================*/
/* Arithmetic                                                                */
/*===========================================================================*/

/* The numeric order of the types; strings are Doubles in arithmetic */
static int i_rank(int32_t vt)
{
    switch (vt)
    {
    case GXV_BYTE:
        return 1;
    case GXV_EMPTY:
    case GXV_BOOLEAN:
    case GXV_INTEGER:
        return 2;
    case GXV_LONG:
        return 3;
    case GXV_LONGLONG:
        return 4;
    case GXV_CURRENCY:
        return 5;
    case GXV_SINGLE:
        return 6;
    case GXV_DOUBLE:
    case GXV_STRING:
        return 7;
    case GXV_DATE:
        return 8;
    default:
        if (GXV_ISDEC(vt))
            return 5;
        gx_err(13);
    }
}

/*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/

/* An integer result in the smallest of byte, Integer, Long that holds it, from rank r up */
static GxVar i_intres(int64_t v, int r, int overflow)
{
    if (!overflow)
    {
        if (r <= 1 && v >= 0 && v <= 255)
            return gx_vfromi(v, GXV_BYTE);
        if (r <= 2 && v >= INT16_MIN && v <= INT16_MAX)
            return gx_vfromi(v, GXV_INTEGER);
        if (r <= 3 && v >= INT32_MIN && v <= INT32_MAX)
            return gx_vfromi(v, GXV_LONG);
        if (r == 4)
            return gx_vfromi(v, GXV_LONGLONG);
    }
    if (r == 4)
        gx_err(6);
    return gx_vfromd((double)v, GXV_DOUBLE);
}

/*---------------------------------------------------------------------------*/

static GxVar i_cat(GxVar a, GxVar b)
{
    GxVar r;
    GxStr sa, sb, s;
    if (a.vt == GXV_NULL && b.vt == GXV_NULL)
        return gx_vnull();
    sa = a.vt == GXV_NULL ? NULL : gx_v2s(a);
    sb = b.vt == GXV_NULL ? NULL : gx_v2s(b);
    s = gx_cat(sa, sb);
    r = gx_vfroms(s);
    gx_sfree(&s);
    gx_sfree(&sa);
    gx_sfree(&sb);
    return r;
}

/*---------------------------------------------------------------------------*/

static GxVar i_logic(int32_t op, GxVar a, GxVar b)
{
    int64_t x, y, r;
    int both_bool = (a.vt == GXV_BOOLEAN || a.vt == GXV_NULL) && (b.vt == GXV_BOOLEAN || b.vt == GXV_NULL);
    /* Null And False is False, Null Or True is True, otherwise Null */
    if (a.vt == GXV_NULL || b.vt == GXV_NULL)
    {
        GxVar other = a.vt == GXV_NULL ? b : a;
        if (other.vt != GXV_NULL)
        {
            int64_t o = gx_v2ll(other);
            if (op == GXOP_AND && o == 0)
                return both_bool ? gx_vfromb(0) : gx_vfromi(0, GXV_LONG);
            if (op == GXOP_OR && o == -1)
                return gx_vfromb(-1);
        }
        return gx_vnull();
    }
    x = gx_v2ll(a);
    y = gx_v2ll(b);
    switch (op)
    {
    case GXOP_AND:
        r = x & y;
        break;
    case GXOP_OR:
        r = x | y;
        break;
    case GXOP_XOR:
        r = x ^ y;
        break;
    case GXOP_EQV:
        r = ~(x ^ y);
        break;
    default:
        r = ~x | y;
        break;
    }
    if (both_bool)
        return gx_vfromb((gxbool)(r != 0 ? -1 : 0));
    {
        int ra = i_isint(a.vt) ? i_rank(a.vt) : 3, rb = i_isint(b.vt) ? i_rank(b.vt) : 3, rk = ra > rb ? ra : rb;
        if (rk == 1)
            return gx_vfromi((uint8_t)r, GXV_BYTE);
        if (rk == 2)
            return gx_vfromi((int16_t)r, GXV_INTEGER);
        if (rk == 3)
            return gx_vfromi((int32_t)r, GXV_LONG);
        return gx_vfromi(r, GXV_LONGLONG);
    }
}

/*---------------------------------------------------------------------------*/

GxVar gx_vop(int32_t op, GxVar a, GxVar b)
{
    int ra, rb, rk;
    if (op == GXOP_CAT)
        return i_cat(a, b);
    if (op >= GXOP_AND && op <= GXOP_IMP)
        return i_logic(op, a, b);
    if (a.vt == GXV_NULL || b.vt == GXV_NULL)
        return gx_vnull();
    if ((a.vt & GXV_ARRAY) || (b.vt & GXV_ARRAY) || a.vt == GXV_ERROR || b.vt == GXV_ERROR)
        gx_err(13);
    /* + of strings (Empty with a string is "") joins */
    if (op == GXOP_ADD && (a.vt == GXV_STRING || a.vt == GXV_EMPTY) && (b.vt == GXV_STRING || b.vt == GXV_EMPTY) && (a.vt == GXV_STRING || b.vt == GXV_STRING))
        return i_cat(a, b);

    ra = i_rank(a.vt);
    rb = i_rank(b.vt);
    rk = ra > rb ? ra : rb;
    if ((GXV_ISDEC(a.vt) || GXV_ISDEC(b.vt)) && rk != 8 && (op == GXOP_ADD || op == GXOP_SUB || op == GXOP_MUL || op == GXOP_DIV))
        return i_decop(op, a, b);

    switch (op)
    {
    case GXOP_ADD:
    case GXOP_SUB:
    case GXOP_MUL:
        if (rk == 8)
        {
            /* Dates: Date - Date is days, Date + days a Date */
            double r = op == GXOP_ADD ? gx_v2d(a) + gx_v2d(b) : (op == GXOP_SUB ? gx_v2d(a) - gx_v2d(b) : gx_v2d(a) * gx_v2d(b));
            if (op == GXOP_MUL || (op == GXOP_SUB && ra == 8 && rb == 8))
                return gx_vfromd(gx_fd(r), GXV_DOUBLE);
            return gx_vfromd(gx_d2date(r), GXV_DATE);
        }
        if (rk == 5 && ra != 6 && ra != 7 && rb != 6 && rb != 7)
        {
            int64_t x = gx_v2cur(a), y = gx_v2cur(b), r;
            if (op == GXOP_MUL)
                return gx_vfromi(gx_curmul(x, y), GXV_CURRENCY);
            if (op == GXOP_ADD ? __builtin_add_overflow(x, y, &r) : __builtin_sub_overflow(x, y, &r))
                gx_err(6);
            return gx_vfromi(r, GXV_CURRENCY);
        }
        if (rk <= 4)
        {
            int64_t x = gx_v2ll(a), y = gx_v2ll(b), r;
            int over = op == GXOP_ADD ? __builtin_add_overflow(x, y, &r) : (op == GXOP_SUB ? __builtin_sub_overflow(x, y, &r) : __builtin_mul_overflow(x, y, &r));
            return i_intres(r, rk, over);
        }
        {
            double r = op == GXOP_ADD ? gx_v2d(a) + gx_v2d(b) : (op == GXOP_SUB ? gx_v2d(a) - gx_v2d(b) : gx_v2d(a) * gx_v2d(b));
            /* Single stays Single unless a Long or a Currency is in it, or it overflows */
            if (rk == 6 && ra != 3 && rb != 3 && ra != 4 && rb != 4 && ra != 5 && rb != 5 && fabs(r) <= 3.402823466e38)
                return gx_vfromd((float)r, GXV_SINGLE);
            return gx_vfromd(gx_fd(r), GXV_DOUBLE);
        }
    case GXOP_DIV:
    {
        double x = gx_v2d(a), y = gx_v2d(b);
        if (y == 0)
            gx_err(x == 0 ? 6 : 11);
        if (rk <= 2 || (rk == 6 && ra != 3 && rb != 3 && ra != 4 && rb != 4 && ra != 5 && rb != 5))
        {
            if (rk == 6 || (ra == 6 || rb == 6))
                return gx_vfromd((float)(x / y), GXV_SINGLE);
        }
        return gx_vfromd(gx_fd(x / y), GXV_DOUBLE);
    }
    case GXOP_IDIV:
    case GXOP_MOD:
    {
        int ia = ra <= 4 ? ra : 3, ib = rb <= 4 ? rb : 3, ik = ia > ib ? ia : ib;
        int64_t x = gx_v2ll(a), y = gx_v2ll(b);
        int64_t r = op == GXOP_IDIV ? gx_idiv(x, y) : gx_mod(x, y);
        return i_intres(r, ik, 0);
    }
    default:
        return gx_vfromd(gx_pow(gx_v2d(a), gx_v2d(b)), GXV_DOUBLE);
    }
}

/*---------------------------------------------------------------------------*/

static int i_numeric(int32_t vt)
{
    return i_isint(vt) || vt == GXV_SINGLE || vt == GXV_DOUBLE || vt == GXV_CURRENCY || vt == GXV_DATE || GXV_ISDEC(vt);
}

/*---------------------------------------------------------------------------*/

gxbool gx_vcmp(int32_t op, GxVar a, GxVar b, int32_t text)
{
    int c;
    if (a.vt == GXV_NULL || b.vt == GXV_NULL)
        return 0;
    if ((a.vt & GXV_ARRAY) || (b.vt & GXV_ARRAY))
        gx_err(13);
    /* an error value only with another, and only = and <> (If r = CVErr(2007)) */
    if ((a.vt == GXV_ERROR) != (b.vt == GXV_ERROR) || (a.vt == GXV_ERROR && op != GXOP_EQ && op != GXOP_NE))
        gx_err(13);
    if ((a.vt == GXV_STRING || a.vt == GXV_EMPTY) && (b.vt == GXV_STRING || b.vt == GXV_EMPTY) && (a.vt == GXV_STRING || b.vt == GXV_STRING))
    {
        c = gx_scmp(a.vt == GXV_STRING ? a.u.s : NULL, b.vt == GXV_STRING ? b.u.s : NULL, text);
    }
    else if (a.vt == GXV_STRING || b.vt == GXV_STRING)
    {
        /* a number is less than a string */
        c = a.vt == GXV_STRING ? 1 : -1;
    }
    else if (i_isint(a.vt) && i_isint(b.vt))
    {
        c = a.u.i < b.u.i ? -1 : (a.u.i > b.u.i ? 1 : 0);
    }
    else if (a.vt == GXV_ERROR)
    {
        c = gx_errcode(a) != gx_errcode(b);
    }
    else if ((GXV_ISDEC(a.vt) || GXV_ISDEC(b.vt)) && i_numeric(a.vt) && i_numeric(b.vt) && fabs(gx_v2d(a)) < 7.9e28 && fabs(gx_v2d(b)) < 7.9e28)
    {
        c = i_deccmp(a, b);
    }
    else if (a.vt == GXV_CURRENCY && b.vt == GXV_CURRENCY)
    {
        c = a.u.i < b.u.i ? -1 : (a.u.i > b.u.i ? 1 : 0);
    }
    else
    {
        double x = gx_v2d(a), y = gx_v2d(b);
        if (!i_numeric(a.vt) || !i_numeric(b.vt))
            gx_err(13);
        c = x < y ? -1 : (x > y ? 1 : 0);
    }
    switch (op)
    {
    case GXOP_EQ:
        return GX_B(c == 0);
    case GXOP_NE:
        return GX_B(c != 0);
    case GXOP_LT:
        return GX_B(c < 0);
    case GXOP_GT:
        return GX_B(c > 0);
    case GXOP_LE:
        return GX_B(c <= 0);
    default:
        return GX_B(c >= 0);
    }
}

/*---------------------------------------------------------------------------*/

GxVar gx_vneg(GxVar a)
{
    GxVar zero = gx_vfromi(0, GXV_INTEGER);
    if (a.vt == GXV_NULL)
        return gx_vnull();
    if (a.vt == GXV_DATE)
        return gx_vfromd(-a.u.d, GXV_DOUBLE);
    if (a.vt == GXV_BYTE || a.vt == GXV_BOOLEAN || a.vt == GXV_EMPTY)
        return i_intres(-a.u.i, 2, 0);
    return gx_vop(GXOP_SUB, zero, a);
}

/*---------------------------------------------------------------------------*/

GxVar gx_vnot(GxVar a)
{
    if (a.vt == GXV_NULL)
        return gx_vnull();
    if (a.vt == GXV_BOOLEAN)
        return gx_vfromb((gxbool)~a.u.i);
    if (a.vt == GXV_BYTE)
        return gx_vfromi((uint8_t)~a.u.i, GXV_BYTE);
    if (a.vt == GXV_INTEGER || a.vt == GXV_EMPTY)
        return gx_vfromi((int16_t)~a.u.i, GXV_INTEGER);
    if (a.vt == GXV_LONGLONG)
        return gx_vfromi(~a.u.i, GXV_LONGLONG);
    return gx_vfromi((int32_t)~gx_v2ll(a), GXV_LONG);
}

/*===========================================================================*/
/* Arrays in Variants                                                        */
/*===========================================================================*/

static void *i_elem(GxVar v, int32_t n, const int32_t *idx)
{
    GxArray *a = gx_varr(v);
    if (n == 1)
        return gx_ai1(a, idx[0]);
    if (n == 2)
        return gx_ai2(a, idx[0], idx[1]);
    return gx_ain(a, n, idx);
}

/*---------------------------------------------------------------------------*/

/* An element as a Variant of its own */
static GxVar i_from_elem(const GxArray *a, const void *p)
{
    GxVar r;
    memset(&r, 0, sizeof(r));
    switch (a->type)
    {
    case GXT_BYTE:
        return gx_vfromi(*(const uint8_t *)p, GXV_BYTE);
    case GXT_INTEGER:
        return gx_vfromi(*(const int16_t *)p, GXV_INTEGER);
    case GXT_BOOLEAN:
        return gx_vfromi(*(const int16_t *)p, GXV_BOOLEAN);
    case GXT_LONG:
        return gx_vfromi(*(const int32_t *)p, GXV_LONG);
    case GXT_LONGLONG:
        return gx_vfromi(*(const int64_t *)p, GXV_LONGLONG);
    case GXT_CURRENCY:
        return gx_vfromi(*(const int64_t *)p, GXV_CURRENCY);
    case GXT_SINGLE:
        return gx_vfromd(*(const float *)p, GXV_SINGLE);
    case GXT_DOUBLE:
        return gx_vfromd(*(const double *)p, GXV_DOUBLE);
    case GXT_DATE:
        return gx_vfromd(*(const double *)p, GXV_DATE);
    case GXT_STRING:
        return gx_vfroms(*(GxStr const *)p);
    case GXT_VARIANT:
        gx_vset(&r, *(const GxVar *)p);
        return r;
    case GXT_OBJECT:
        return gx_vfromo(*(GxObj *const *)p);
    default:
        gx_err(13);
    }
}

/*---------------------------------------------------------------------------*/

/* For Each over an array a Variant holds: element k (storage order) as a Variant */
GxVar gx_velem(GxArray *a, int64_t k)
{
    return i_from_elem(a, gx_aelem(a, k));
}

/*---------------------------------------------------------------------------*/

/* An object's Item takes them as Variants */
#define i_KEYS 8

static void i_keys(int32_t n, const int32_t *idx, GxVar *a)
{
    int32_t i;
    for (i = 0; i < n; ++i)
        a[i] = gx_vfromi(idx[i], GXV_LONG);
}

GxVar gx_vget(GxVar v, int32_t n, const int32_t *idx)
{
    void *p;
    if (v.vt == GXV_OBJECT && n < i_KEYS)
    {
        GxVar a[i_KEYS];
        i_keys(n, idx, a);
        return gx_ocall((GxObj *)v.u.o, "Item", GX_GET | GX_METHOD, n, a);
    }
    p = i_elem(v, n, idx);
    return i_from_elem(v.u.a, p);
}

/*---------------------------------------------------------------------------*/

void gx_vput(GxVar *v, int32_t n, const int32_t *idx, GxVar x)
{
    void *p;
    if (v->vt == GXV_OBJECT && n < i_KEYS)
    {
        GxVar a[i_KEYS], r;
        i_keys(n, idx, a);
        a[n] = x;
        r = gx_ocall((GxObj *)v->u.o, "Item", GX_LET, n + 1, a);
        gx_vfree(&r);
        return;
    }
    p = i_elem(*v, n, idx);
    switch (v->u.a->type)
    {
    case GXT_BYTE:
        *(uint8_t *)p = gx_ll2b(gx_v2ll(x));
        break;
    case GXT_INTEGER:
        *(int16_t *)p = gx_ll2i(gx_v2ll(x));
        break;
    case GXT_BOOLEAN:
        *(int16_t *)p = gx_v2b(x);
        break;
    case GXT_LONG:
        *(int32_t *)p = gx_ll2l(gx_v2ll(x));
        break;
    case GXT_LONGLONG:
        *(int64_t *)p = gx_v2ll(x);
        break;
    case GXT_CURRENCY:
        *(int64_t *)p = gx_v2cur(x);
        break;
    case GXT_SINGLE:
        *(float *)p = gx_d2f(gx_v2d(x));
        break;
    case GXT_DOUBLE:
        *(double *)p = gx_v2d(x);
        break;
    case GXT_DATE:
        *(double *)p = gx_v2date(x);
        break;
    case GXT_STRING:
    {
        GxStr s = gx_v2s(x);
        gx_smove((GxStr *)p, &s);
        break;
    }
    case GXT_VARIANT:
        gx_vset((GxVar *)p, x);
        break;
    case GXT_OBJECT:
    {
        GxObj *o = gx_v2o(x);
        gx_omove((GxObj **)p, &o);
        break;
    }
    default:
        gx_err(13);
    }
}

/*---------------------------------------------------------------------------*/

/* The indexes as Longs */
static void i_longs(int32_t n, const GxVar *args, int32_t *idx)
{
    int32_t i;
    if (n > 60)
        gx_err(9);
    for (i = 0; i < n; ++i)
        idx[i] = gx_ll2l(gx_v2ll(args[i]));
}

GxVar gx_vgetv(GxVar v, int32_t n, GxVar *args)
{
    int32_t idx[60];
    if (v.vt == GXV_OBJECT)
        return gx_ocall((GxObj *)v.u.o, "Item", GX_GET | GX_METHOD, n, args);
    i_longs(n, args, idx);
    return gx_vget(v, n, idx);
}

/*---------------------------------------------------------------------------*/

void gx_vputv(GxVar *v, int32_t kind, int32_t n, GxVar *args)
{
    int32_t idx[60];
    if (v->vt == GXV_OBJECT)
    {
        GxVar r = gx_ocall((GxObj *)v->u.o, "Item", kind, n, args);
        gx_vfree(&r);
        return;
    }
    i_longs(n - 1, args, idx);
    gx_vput(v, n - 1, idx, args[n - 1]);
}

/*---------------------------------------------------------------------------*/

/* Array(...) and a ParamArray: from 0, UBound -1 when there are none */
GxArray *gx_varray(int32_t n, const GxVar *items)
{
    GxArray *a = i_anew(GXT_VARIANT, sizeof(GxVar), 0, n);
    int32_t i;
    for (i = 0; i < n; ++i)
        gx_vset((GxVar *)a->data + i, items[i]);
    return a;
}

/*---------------------------------------------------------------------------*/

int64_t gx_acount(GxArray *a)
{
    int64_t n = 1;
    int16_t i;
    if (a == NULL)
        return 0;
    for (i = 0; i < a->ndims; ++i)
        n *= a->dim[i].count;
    return n;
}

/*---------------------------------------------------------------------------*/

void *gx_aelem(GxArray *a, int64_t k)
{
    return a->data + k * a->elsize;
}

/*===========================================================================*/
/* What a Variant is                                                         */
/*===========================================================================*/

int16_t gx_vartype(GxVar v)
{
    return (int16_t)v.vt;
}

/*---------------------------------------------------------------------------*/

static const char *i_name(int32_t vt)
{
    switch (vt)
    {
    case GXV_EMPTY:
        return "Empty";
    case GXV_NULL:
        return "Null";
    case GXV_INTEGER:
        return "Integer";
    case GXV_LONG:
        return "Long";
    case GXV_SINGLE:
        return "Single";
    case GXV_DOUBLE:
        return "Double";
    case GXV_CURRENCY:
        return "Currency";
    case GXV_DATE:
        return "Date";
    case GXV_STRING:
        return "String";
    case GXV_OBJECT:
        return "Object";
    case GXV_ERROR:
        return "Error";
    case GXV_BOOLEAN:
        return "Boolean";
    case GXV_VARIANT:
        return "Variant";
    case GXV_BYTE:
        return "Byte";
    case GXV_LONGLONG:
        return "LongLong";
    default:
        return "Unknown";
    }
}

/*---------------------------------------------------------------------------*/

GxStr gx_typename(GxVar v)
{
    char b[96];
    const char *n = GXV_ISDEC(v.vt) ? "Decimal" : i_name(v.vt & ~GXV_ARRAY);
    if (v.vt == GXV_OBJECT && v.u.o != NULL)
        return gx_otypename((GxObj *)v.u.o);
    if (v.vt == GXV_OBJECT)
        n = "Nothing";
    int len = snprintf(b, sizeof(b), "%s%s", n, (v.vt & GXV_ARRAY) ? "()" : "");
    return gx_snew(b, len);
}

/*---------------------------------------------------------------------------*/

gxbool gx_isempty(GxVar v)
{
    return GX_B(v.vt == GXV_EMPTY);
}

/*---------------------------------------------------------------------------*/

gxbool gx_isnull(GxVar v)
{
    return GX_B(v.vt == GXV_NULL);
}

/*---------------------------------------------------------------------------*/

gxbool gx_isarray(GxVar v)
{
    return GX_B((v.vt & GXV_ARRAY) != 0);
}

/*---------------------------------------------------------------------------*/

gxbool gx_ismissing(GxVar v)
{
    return GX_B(v.vt == GXV_ERROR && v.u.i == i_MISSING);
}

/*---------------------------------------------------------------------------*/

gxbool gx_visnumeric(GxVar v)
{
    if (v.vt == GXV_STRING)
        return gx_isnumeric(v.u.s);
    return GX_B(i_numeric(v.vt) && v.vt != GXV_DATE);
}

/*---------------------------------------------------------------------------*/

gxbool gx_visdate(GxVar v)
{
    if (v.vt == GXV_STRING)
        return gx_isdate(v.u.s);
    return GX_B(v.vt == GXV_DATE);
}

/*---------------------------------------------------------------------------*/

GxStr gx_format_v(GxVar v, GxStr fmt)
{
    switch (v.vt)
    {
    case GXV_EMPTY:
    case GXV_NULL:
        return NULL;
    case GXV_STRING:
        return gx_format_s(v.u.s, fmt);
    case GXV_DATE:
        return gx_format_date(v.u.d, fmt);
    case GXV_BOOLEAN:
        return gx_format_b((gxbool)v.u.i, fmt);
    default:
        if (fmt == NULL)
            return gx_v2s(v);
        return gx_format_n(gx_v2d(v), fmt);
    }
}
