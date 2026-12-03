/*
 * AES Everywhere
 * nbrt: Variant and Currency
 *
 * VB6's rules: Null goes through arithmetic (and & takes it as ""), Empty is 0 or "",
 * + of two strings joins them, Integer arithmetic that overflows gives a Long and Long
 * one a Double, and a number is less than a string when both are Variants.
 * Comparisons give a Boolean here (Null compares False), not a Null Variant.
 */

#include "nbrt.h"
#include "nbrt.inl"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define i_MISSING 0x80020004LL

/*===========================================================================*/
/* Currency                                                                  */
/*===========================================================================*/

int64_t nb_ll2cur(int64_t n)
{
    int64_t r;
    if (__builtin_mul_overflow(n, (int64_t)10000, &r))
        nb_err(6);
    return r;
}

/*---------------------------------------------------------------------------*/

/* Four decimals, the last rounded half to even */
int64_t nb_d2cur(double d)
{
    double r = nearbyint(d * 10000.0);
    if (r < -9223372036854775808.0 || r >= 9223372036854775808.0)
        nb_err(6);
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
        nb_err(6);
    {
        uint64_t u = (q[2] << 32) | q[3];
        if (neg)
        {
            if (u > (uint64_t)INT64_MAX + 1)
                nb_err(6);
            return u == (uint64_t)INT64_MAX + 1 ? INT64_MIN : -(int64_t)u;
        }
        if (u > (uint64_t)INT64_MAX)
            nb_err(6);
        return (int64_t)u;
    }
}

/*---------------------------------------------------------------------------*/

static uint64_t i_mag(int64_t a)
{
    return a < 0 ? (uint64_t)0 - (uint64_t)a : (uint64_t)a;
}

/*---------------------------------------------------------------------------*/

int64_t nb_curmul(int64_t a, int64_t b)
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

int64_t nb_cur2ll(int64_t c)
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
NBStr nb_curstr(int64_t c)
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
    return i_locnum(nb_snew(b, n));
}

/*===========================================================================*/
/* Making and freeing                                                        */
/*===========================================================================*/

NBVar nb_vfromi(int64_t n, int32_t vt)
{
    NBVar v;
    v.vt = vt;
    v.pad = 0;
    v.u.i = n;
    return v;
}

/*---------------------------------------------------------------------------*/

NBVar nb_vfromd(double d, int32_t vt)
{
    NBVar v;
    v.vt = vt;
    v.pad = 0;
    v.u.d = d;
    return v;
}

/*---------------------------------------------------------------------------*/

NBVar nb_vfroms(NBStr s)
{
    NBVar v;
    v.vt = NBV_STRING;
    v.pad = 0;
    v.u.s = nb_sref(s);
    return v;
}

/*---------------------------------------------------------------------------*/

NBVar nb_vfromb(nbbool b)
{
    return nb_vfromi(b != 0 ? -1 : 0, NBV_BOOLEAN);
}

/*---------------------------------------------------------------------------*/

static int32_t i_vt_of(int32_t type)
{
    switch (type)
    {
    case NBT_BYTE:
        return NBV_BYTE;
    case NBT_INTEGER:
        return NBV_INTEGER;
    case NBT_LONG:
        return NBV_LONG;
    case NBT_LONGLONG:
        return NBV_LONGLONG;
    case NBT_SINGLE:
        return NBV_SINGLE;
    case NBT_DOUBLE:
        return NBV_DOUBLE;
    case NBT_CURRENCY:
        return NBV_CURRENCY;
    case NBT_DATE:
        return NBV_DATE;
    case NBT_STRING:
        return NBV_STRING;
    case NBT_BOOLEAN:
        return NBV_BOOLEAN;
    case NBT_VARIANT:
        return NBV_VARIANT;
    case NBT_OBJECT:
        return NBV_OBJECT;
    default:
        return 36; /* vbUserDefinedType */
    }
}

/*---------------------------------------------------------------------------*/

/* A copy of the array goes into the Variant */
NBVar nb_vfroma(NBArray *a)
{
    NBVar v;
    memset(&v, 0, sizeof(v));
    if (a == NULL)
    {
        v.vt = NBV_ARRAY | NBV_VARIANT;
        return v;
    }
    v.vt = NBV_ARRAY | i_vt_of(a->type);
    nb_acopyx(&v.u.a, a);
    v.u.a->fixed = 0;
    return v;
}

/*---------------------------------------------------------------------------*/

NBVar nb_vnull(void)
{
    return nb_vfromi(0, NBV_NULL);
}

/*---------------------------------------------------------------------------*/

NBVar nb_vmissing(void)
{
    return nb_vfromi(i_MISSING, NBV_ERROR);
}

/*---------------------------------------------------------------------------*/

void nb_vfree(NBVar *v)
{
    if (v->vt == NBV_STRING)
        nb_sfree(&v->u.s);
    else if (v->vt == NBV_OBJECT)
        nb_ofree((NBObj **)&v->u.o);
    else if (v->vt & NBV_ARRAY)
        nb_afree(&v->u.a);
    memset(v, 0, sizeof(NBVar));
}

/*---------------------------------------------------------------------------*/

NBVar nb_vchoose(double index, int32_t n, const NBVar *v)
{
    NBVar r = nb_vnull();
    int64_t i = (int64_t)floor(index);
    if (i >= 1 && i <= n)
        nb_vset(&r, v[i - 1]);
    return r;
}

/*---------------------------------------------------------------------------*/

NBVar nb_vswitch(int32_t n, const NBVar *cv)
{
    NBVar r = nb_vnull();
    int32_t i;
    for (i = 0; i + 1 < n; i += 2)
    {
        if (nb_v2b(cv[i]))
        {
            nb_vset(&r, cv[i + 1]);
            break;
        }
    }
    return r;
}

/*---------------------------------------------------------------------------*/

void nb_vset(NBVar *dst, NBVar src)
{
    NBVar n = src;
    if (src.vt == NBV_STRING)
        nb_sref(src.u.s);
    else if (src.vt == NBV_OBJECT)
        nb_oref((NBObj *)src.u.o);
    else if (src.vt & NBV_ARRAY)
    {
        n.u.a = NULL;
        nb_acopyx(&n.u.a, src.u.a);
    }
    nb_vfree(dst);
    *dst = n;
}

/*---------------------------------------------------------------------------*/

void nb_vmove(NBVar *dst, NBVar *src)
{
    nb_vfree(dst);
    *dst = *src;
    memset(src, 0, sizeof(NBVar));
}

/*===========================================================================*/
/* Conversions                                                               */
/*===========================================================================*/

NB_NORETURN static void i_null(void)
{
    nb_err(94);
}

/*---------------------------------------------------------------------------*/

static int i_isint(int32_t vt)
{
    return vt == NBV_BYTE || vt == NBV_INTEGER || vt == NBV_LONG || vt == NBV_LONGLONG || vt == NBV_BOOLEAN || vt == NBV_EMPTY;
}

/*---------------------------------------------------------------------------*/

double nb_v2d(NBVar v)
{
    switch (v.vt)
    {
    case NBV_EMPTY:
        return 0;
    case NBV_NULL:
        i_null();
    case NBV_SINGLE:
    case NBV_DOUBLE:
    case NBV_DATE:
        return v.u.d;
    case NBV_CURRENCY:
        return (double)v.u.i / 10000.0;
    case NBV_STRING:
        return nb_s2d(v.u.s);
    default:
        if (i_isint(v.vt))
            return (double)v.u.i;
        nb_err(13);
    }
}

/*---------------------------------------------------------------------------*/

int64_t nb_v2ll(NBVar v)
{
    switch (v.vt)
    {
    case NBV_EMPTY:
        return 0;
    case NBV_NULL:
        i_null();
    case NBV_SINGLE:
    case NBV_DOUBLE:
    case NBV_DATE:
        return nb_d2ll(v.u.d);
    case NBV_CURRENCY:
        return nb_cur2ll(v.u.i);
    case NBV_STRING:
        return nb_d2ll(nb_s2d(v.u.s));
    default:
        if (i_isint(v.vt))
            return v.u.i;
        nb_err(13);
    }
}

/*---------------------------------------------------------------------------*/

int64_t nb_v2cur(NBVar v)
{
    if (v.vt == NBV_CURRENCY)
        return v.u.i;
    if (i_isint(v.vt) && v.vt != NBV_EMPTY)
        return nb_ll2cur(v.u.i);
    return nb_d2cur(nb_v2d(v));
}

/*---------------------------------------------------------------------------*/

double nb_v2date(NBVar v)
{
    if (v.vt == NBV_STRING)
        return nb_s2date(v.u.s);
    return nb_d2date(nb_v2d(v));
}

/*---------------------------------------------------------------------------*/

NBStr nb_v2s(NBVar v)
{
    switch (v.vt)
    {
    case NBV_EMPTY:
        return NULL;
    case NBV_NULL:
        i_null();
    case NBV_STRING:
        return nb_sref(v.u.s);
    case NBV_SINGLE:
        return nb_fstr((float)v.u.d);
    case NBV_DOUBLE:
        return nb_dstr(v.u.d);
    case NBV_DATE:
        return nb_datestr(v.u.d);
    case NBV_CURRENCY:
        return nb_curstr(v.u.i);
    case NBV_BOOLEAN:
        return nb_bstr((nbbool)v.u.i);
    case NBV_ERROR:
        return nb_snew("Error", 5);
    default:
        if (i_isint(v.vt))
            return nb_istr(v.u.i);
        nb_err(13);
    }
}

/*---------------------------------------------------------------------------*/

nbbool nb_v2b(NBVar v)
{
    switch (v.vt)
    {
    case NBV_EMPTY:
        return 0;
    case NBV_NULL:
        i_null();
    case NBV_STRING:
        return nb_s2bool(v.u.s);
    case NBV_SINGLE:
    case NBV_DOUBLE:
    case NBV_DATE:
        return NB_B(v.u.d != 0);
    default:
        if (i_isint(v.vt) || v.vt == NBV_CURRENCY)
            return NB_B(v.u.i != 0);
        nb_err(13);
    }
}

/*---------------------------------------------------------------------------*/

/* If v: Null is not true */
nbbool nb_vtrue(NBVar v)
{
    if (v.vt == NBV_NULL)
        return 0;
    return nb_v2b(v);
}

/*---------------------------------------------------------------------------*/

NBArray *nb_varr(NBVar v)
{
    if (!(v.vt & NBV_ARRAY))
        nb_err(13);
    if (v.u.a == NULL)
        nb_err(9);
    return v.u.a;
}

/*---------------------------------------------------------------------------*/

/* arr = v: the array of the Variant, a copy, if its elements are those of arr */
NBArray *nb_v2a(NBVar v, int32_t type)
{
    NBArray *a = NULL;
    if (!(v.vt & NBV_ARRAY) || (v.u.a != NULL && v.u.a->type != type))
        nb_err(13);
    nb_acopyx(&a, v.u.a);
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
    case NBV_BYTE:
        return 1;
    case NBV_EMPTY:
    case NBV_BOOLEAN:
    case NBV_INTEGER:
        return 2;
    case NBV_LONG:
        return 3;
    case NBV_LONGLONG:
        return 4;
    case NBV_CURRENCY:
        return 5;
    case NBV_SINGLE:
        return 6;
    case NBV_DOUBLE:
    case NBV_STRING:
        return 7;
    case NBV_DATE:
        return 8;
    default:
        nb_err(13);
    }
}

/*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/

/* An integer result in the smallest of byte, Integer, Long that holds it, from rank r up */
static NBVar i_intres(int64_t v, int r, int overflow)
{
    if (!overflow)
    {
        if (r <= 1 && v >= 0 && v <= 255)
            return nb_vfromi(v, NBV_BYTE);
        if (r <= 2 && v >= INT16_MIN && v <= INT16_MAX)
            return nb_vfromi(v, NBV_INTEGER);
        if (r <= 3 && v >= INT32_MIN && v <= INT32_MAX)
            return nb_vfromi(v, NBV_LONG);
        if (r == 4)
            return nb_vfromi(v, NBV_LONGLONG);
    }
    if (r == 4)
        nb_err(6);
    return nb_vfromd((double)v, NBV_DOUBLE);
}

/*---------------------------------------------------------------------------*/

static NBVar i_cat(NBVar a, NBVar b)
{
    NBVar r;
    NBStr sa, sb, s;
    if (a.vt == NBV_NULL && b.vt == NBV_NULL)
        return nb_vnull();
    sa = a.vt == NBV_NULL ? NULL : nb_v2s(a);
    sb = b.vt == NBV_NULL ? NULL : nb_v2s(b);
    s = nb_cat(sa, sb);
    r = nb_vfroms(s);
    nb_sfree(&s);
    nb_sfree(&sa);
    nb_sfree(&sb);
    return r;
}

/*---------------------------------------------------------------------------*/

static NBVar i_logic(int32_t op, NBVar a, NBVar b)
{
    int64_t x, y, r;
    int both_bool = (a.vt == NBV_BOOLEAN || a.vt == NBV_NULL) && (b.vt == NBV_BOOLEAN || b.vt == NBV_NULL);
    /* Null And False is False, Null Or True is True, otherwise Null */
    if (a.vt == NBV_NULL || b.vt == NBV_NULL)
    {
        NBVar other = a.vt == NBV_NULL ? b : a;
        if (other.vt != NBV_NULL)
        {
            int64_t o = nb_v2ll(other);
            if (op == NBOP_AND && o == 0)
                return both_bool ? nb_vfromb(0) : nb_vfromi(0, NBV_LONG);
            if (op == NBOP_OR && o == -1)
                return nb_vfromb(-1);
        }
        return nb_vnull();
    }
    x = nb_v2ll(a);
    y = nb_v2ll(b);
    switch (op)
    {
    case NBOP_AND:
        r = x & y;
        break;
    case NBOP_OR:
        r = x | y;
        break;
    case NBOP_XOR:
        r = x ^ y;
        break;
    case NBOP_EQV:
        r = ~(x ^ y);
        break;
    default:
        r = ~x | y;
        break;
    }
    if (both_bool)
        return nb_vfromb((nbbool)(r != 0 ? -1 : 0));
    {
        int ra = i_isint(a.vt) ? i_rank(a.vt) : 3, rb = i_isint(b.vt) ? i_rank(b.vt) : 3, rk = ra > rb ? ra : rb;
        if (rk == 1)
            return nb_vfromi((uint8_t)r, NBV_BYTE);
        if (rk == 2)
            return nb_vfromi((int16_t)r, NBV_INTEGER);
        if (rk == 3)
            return nb_vfromi((int32_t)r, NBV_LONG);
        return nb_vfromi(r, NBV_LONGLONG);
    }
}

/*---------------------------------------------------------------------------*/

NBVar nb_vop(int32_t op, NBVar a, NBVar b)
{
    int ra, rb, rk;
    if (op == NBOP_CAT)
        return i_cat(a, b);
    if (op >= NBOP_AND && op <= NBOP_IMP)
        return i_logic(op, a, b);
    if (a.vt == NBV_NULL || b.vt == NBV_NULL)
        return nb_vnull();
    if ((a.vt & NBV_ARRAY) || (b.vt & NBV_ARRAY) || a.vt == NBV_ERROR || b.vt == NBV_ERROR)
        nb_err(13);
    /* + of strings (Empty with a string is "") joins */
    if (op == NBOP_ADD && (a.vt == NBV_STRING || a.vt == NBV_EMPTY) && (b.vt == NBV_STRING || b.vt == NBV_EMPTY) && (a.vt == NBV_STRING || b.vt == NBV_STRING))
        return i_cat(a, b);

    ra = i_rank(a.vt);
    rb = i_rank(b.vt);
    rk = ra > rb ? ra : rb;

    switch (op)
    {
    case NBOP_ADD:
    case NBOP_SUB:
    case NBOP_MUL:
        if (rk == 8)
        {
            /* Dates: Date - Date is days, Date + days a Date */
            double r = op == NBOP_ADD ? nb_v2d(a) + nb_v2d(b) : (op == NBOP_SUB ? nb_v2d(a) - nb_v2d(b) : nb_v2d(a) * nb_v2d(b));
            if (op == NBOP_MUL || (op == NBOP_SUB && ra == 8 && rb == 8))
                return nb_vfromd(nb_fd(r), NBV_DOUBLE);
            return nb_vfromd(nb_d2date(r), NBV_DATE);
        }
        if (rk == 5 && ra != 6 && ra != 7 && rb != 6 && rb != 7)
        {
            int64_t x = nb_v2cur(a), y = nb_v2cur(b), r;
            if (op == NBOP_MUL)
                return nb_vfromi(nb_curmul(x, y), NBV_CURRENCY);
            if (op == NBOP_ADD ? __builtin_add_overflow(x, y, &r) : __builtin_sub_overflow(x, y, &r))
                nb_err(6);
            return nb_vfromi(r, NBV_CURRENCY);
        }
        if (rk <= 4)
        {
            int64_t x = nb_v2ll(a), y = nb_v2ll(b), r;
            int over = op == NBOP_ADD ? __builtin_add_overflow(x, y, &r) : (op == NBOP_SUB ? __builtin_sub_overflow(x, y, &r) : __builtin_mul_overflow(x, y, &r));
            return i_intres(r, rk, over);
        }
        {
            double r = op == NBOP_ADD ? nb_v2d(a) + nb_v2d(b) : (op == NBOP_SUB ? nb_v2d(a) - nb_v2d(b) : nb_v2d(a) * nb_v2d(b));
            /* Single stays Single unless a Long or a Currency is in it, or it overflows */
            if (rk == 6 && ra != 3 && rb != 3 && ra != 4 && rb != 4 && ra != 5 && rb != 5 && fabs(r) <= 3.402823466e38)
                return nb_vfromd((float)r, NBV_SINGLE);
            return nb_vfromd(nb_fd(r), NBV_DOUBLE);
        }
    case NBOP_DIV:
    {
        double x = nb_v2d(a), y = nb_v2d(b);
        if (y == 0)
            nb_err(x == 0 ? 6 : 11);
        if (rk <= 2 || (rk == 6 && ra != 3 && rb != 3 && ra != 4 && rb != 4 && ra != 5 && rb != 5))
        {
            if (rk == 6 || (ra == 6 || rb == 6))
                return nb_vfromd((float)(x / y), NBV_SINGLE);
        }
        return nb_vfromd(nb_fd(x / y), NBV_DOUBLE);
    }
    case NBOP_IDIV:
    case NBOP_MOD:
    {
        int ia = ra <= 4 ? ra : 3, ib = rb <= 4 ? rb : 3, ik = ia > ib ? ia : ib;
        int64_t x = nb_v2ll(a), y = nb_v2ll(b);
        int64_t r = op == NBOP_IDIV ? nb_idiv(x, y) : nb_mod(x, y);
        return i_intres(r, ik, 0);
    }
    default:
        return nb_vfromd(nb_pow(nb_v2d(a), nb_v2d(b)), NBV_DOUBLE);
    }
}

/*---------------------------------------------------------------------------*/

static int i_numeric(int32_t vt)
{
    return i_isint(vt) || vt == NBV_SINGLE || vt == NBV_DOUBLE || vt == NBV_CURRENCY || vt == NBV_DATE;
}

/*---------------------------------------------------------------------------*/

nbbool nb_vcmp(int32_t op, NBVar a, NBVar b, int32_t text)
{
    int c;
    if (a.vt == NBV_NULL || b.vt == NBV_NULL)
        return 0;
    if ((a.vt & NBV_ARRAY) || (b.vt & NBV_ARRAY))
        nb_err(13);
    if ((a.vt == NBV_STRING || a.vt == NBV_EMPTY) && (b.vt == NBV_STRING || b.vt == NBV_EMPTY) && (a.vt == NBV_STRING || b.vt == NBV_STRING))
    {
        c = nb_scmp(a.vt == NBV_STRING ? a.u.s : NULL, b.vt == NBV_STRING ? b.u.s : NULL, text);
    }
    else if (a.vt == NBV_STRING || b.vt == NBV_STRING)
    {
        /* a number is less than a string */
        c = a.vt == NBV_STRING ? 1 : -1;
    }
    else if (i_isint(a.vt) && i_isint(b.vt))
    {
        c = a.u.i < b.u.i ? -1 : (a.u.i > b.u.i ? 1 : 0);
    }
    else if (a.vt == NBV_CURRENCY && b.vt == NBV_CURRENCY)
    {
        c = a.u.i < b.u.i ? -1 : (a.u.i > b.u.i ? 1 : 0);
    }
    else
    {
        double x = nb_v2d(a), y = nb_v2d(b);
        if (!i_numeric(a.vt) || !i_numeric(b.vt))
            nb_err(13);
        c = x < y ? -1 : (x > y ? 1 : 0);
    }
    switch (op)
    {
    case NBOP_EQ:
        return NB_B(c == 0);
    case NBOP_NE:
        return NB_B(c != 0);
    case NBOP_LT:
        return NB_B(c < 0);
    case NBOP_GT:
        return NB_B(c > 0);
    case NBOP_LE:
        return NB_B(c <= 0);
    default:
        return NB_B(c >= 0);
    }
}

/*---------------------------------------------------------------------------*/

NBVar nb_vneg(NBVar a)
{
    NBVar zero = nb_vfromi(0, NBV_INTEGER);
    if (a.vt == NBV_NULL)
        return nb_vnull();
    if (a.vt == NBV_DATE)
        return nb_vfromd(-a.u.d, NBV_DOUBLE);
    if (a.vt == NBV_BYTE || a.vt == NBV_BOOLEAN || a.vt == NBV_EMPTY)
        return i_intres(-a.u.i, 2, 0);
    return nb_vop(NBOP_SUB, zero, a);
}

/*---------------------------------------------------------------------------*/

NBVar nb_vnot(NBVar a)
{
    if (a.vt == NBV_NULL)
        return nb_vnull();
    if (a.vt == NBV_BOOLEAN)
        return nb_vfromb((nbbool)~a.u.i);
    if (a.vt == NBV_BYTE)
        return nb_vfromi((uint8_t)~a.u.i, NBV_BYTE);
    if (a.vt == NBV_INTEGER || a.vt == NBV_EMPTY)
        return nb_vfromi((int16_t)~a.u.i, NBV_INTEGER);
    if (a.vt == NBV_LONGLONG)
        return nb_vfromi(~a.u.i, NBV_LONGLONG);
    return nb_vfromi((int32_t)~nb_v2ll(a), NBV_LONG);
}

/*===========================================================================*/
/* Arrays in Variants                                                        */
/*===========================================================================*/

static void *i_elem(NBVar v, int32_t n, const int32_t *idx)
{
    NBArray *a = nb_varr(v);
    if (n == 1)
        return nb_ai1(a, idx[0]);
    if (n == 2)
        return nb_ai2(a, idx[0], idx[1]);
    return nb_ain(a, n, idx);
}

/*---------------------------------------------------------------------------*/

/* An element as a Variant of its own */
static NBVar i_from_elem(const NBArray *a, const void *p)
{
    NBVar r;
    memset(&r, 0, sizeof(r));
    switch (a->type)
    {
    case NBT_BYTE:
        return nb_vfromi(*(const uint8_t *)p, NBV_BYTE);
    case NBT_INTEGER:
        return nb_vfromi(*(const int16_t *)p, NBV_INTEGER);
    case NBT_BOOLEAN:
        return nb_vfromi(*(const int16_t *)p, NBV_BOOLEAN);
    case NBT_LONG:
        return nb_vfromi(*(const int32_t *)p, NBV_LONG);
    case NBT_LONGLONG:
        return nb_vfromi(*(const int64_t *)p, NBV_LONGLONG);
    case NBT_CURRENCY:
        return nb_vfromi(*(const int64_t *)p, NBV_CURRENCY);
    case NBT_SINGLE:
        return nb_vfromd(*(const float *)p, NBV_SINGLE);
    case NBT_DOUBLE:
        return nb_vfromd(*(const double *)p, NBV_DOUBLE);
    case NBT_DATE:
        return nb_vfromd(*(const double *)p, NBV_DATE);
    case NBT_STRING:
        return nb_vfroms(*(NBStr const *)p);
    case NBT_VARIANT:
        nb_vset(&r, *(const NBVar *)p);
        return r;
    case NBT_OBJECT:
        return nb_vfromo(*(NBObj *const *)p);
    default:
        nb_err(13);
    }
}

/*---------------------------------------------------------------------------*/

/* For Each over an array a Variant holds: element k (storage order) as a Variant */
NBVar nb_velem(NBArray *a, int64_t k)
{
    return i_from_elem(a, nb_aelem(a, k));
}

/*---------------------------------------------------------------------------*/

NBVar nb_vget(NBVar v, int32_t n, const int32_t *idx)
{
    void *p = i_elem(v, n, idx);
    return i_from_elem(v.u.a, p);
}

/*---------------------------------------------------------------------------*/

void nb_vput(NBVar *v, int32_t n, const int32_t *idx, NBVar x)
{
    void *p = i_elem(*v, n, idx);
    switch (v->u.a->type)
    {
    case NBT_BYTE:
        *(uint8_t *)p = nb_ll2b(nb_v2ll(x));
        break;
    case NBT_INTEGER:
        *(int16_t *)p = nb_ll2i(nb_v2ll(x));
        break;
    case NBT_BOOLEAN:
        *(int16_t *)p = nb_v2b(x);
        break;
    case NBT_LONG:
        *(int32_t *)p = nb_ll2l(nb_v2ll(x));
        break;
    case NBT_LONGLONG:
        *(int64_t *)p = nb_v2ll(x);
        break;
    case NBT_CURRENCY:
        *(int64_t *)p = nb_v2cur(x);
        break;
    case NBT_SINGLE:
        *(float *)p = nb_d2f(nb_v2d(x));
        break;
    case NBT_DOUBLE:
        *(double *)p = nb_v2d(x);
        break;
    case NBT_DATE:
        *(double *)p = nb_v2date(x);
        break;
    case NBT_STRING:
    {
        NBStr s = nb_v2s(x);
        nb_smove((NBStr *)p, &s);
        break;
    }
    case NBT_VARIANT:
        nb_vset((NBVar *)p, x);
        break;
    case NBT_OBJECT:
    {
        NBObj *o = nb_v2o(x);
        nb_omove((NBObj **)p, &o);
        break;
    }
    default:
        nb_err(13);
    }
}

/*---------------------------------------------------------------------------*/

/* Array(...) and a ParamArray: from 0, UBound -1 when there are none */
NBArray *nb_varray(int32_t n, const NBVar *items)
{
    NBArray *a = i_anew(NBT_VARIANT, sizeof(NBVar), 0, n);
    int32_t i;
    for (i = 0; i < n; ++i)
        nb_vset((NBVar *)a->data + i, items[i]);
    return a;
}

/*---------------------------------------------------------------------------*/

int64_t nb_acount(NBArray *a)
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

void *nb_aelem(NBArray *a, int64_t k)
{
    return a->data + k * a->elsize;
}

/*===========================================================================*/
/* What a Variant is                                                         */
/*===========================================================================*/

int16_t nb_vartype(NBVar v)
{
    return (int16_t)v.vt;
}

/*---------------------------------------------------------------------------*/

static const char *i_name(int32_t vt)
{
    switch (vt)
    {
    case NBV_EMPTY:
        return "Empty";
    case NBV_NULL:
        return "Null";
    case NBV_INTEGER:
        return "Integer";
    case NBV_LONG:
        return "Long";
    case NBV_SINGLE:
        return "Single";
    case NBV_DOUBLE:
        return "Double";
    case NBV_CURRENCY:
        return "Currency";
    case NBV_DATE:
        return "Date";
    case NBV_STRING:
        return "String";
    case NBV_OBJECT:
        return "Object";
    case NBV_ERROR:
        return "Error";
    case NBV_BOOLEAN:
        return "Boolean";
    case NBV_VARIANT:
        return "Variant";
    case NBV_BYTE:
        return "Byte";
    case NBV_LONGLONG:
        return "LongLong";
    default:
        return "Unknown";
    }
}

/*---------------------------------------------------------------------------*/

NBStr nb_typename(NBVar v)
{
    char b[96];
    const char *n = i_name(v.vt & ~NBV_ARRAY);
    if (v.vt == NBV_OBJECT)
        n = v.u.o != NULL ? ((NBObj *)v.u.o)->cls->name : "Nothing";
    int len = snprintf(b, sizeof(b), "%s%s", n, (v.vt & NBV_ARRAY) ? "()" : "");
    return nb_snew(b, len);
}

/*---------------------------------------------------------------------------*/

nbbool nb_isempty(NBVar v)
{
    return NB_B(v.vt == NBV_EMPTY);
}

/*---------------------------------------------------------------------------*/

nbbool nb_isnull(NBVar v)
{
    return NB_B(v.vt == NBV_NULL);
}

/*---------------------------------------------------------------------------*/

nbbool nb_isarray(NBVar v)
{
    return NB_B((v.vt & NBV_ARRAY) != 0);
}

/*---------------------------------------------------------------------------*/

nbbool nb_ismissing(NBVar v)
{
    return NB_B(v.vt == NBV_ERROR && v.u.i == i_MISSING);
}

/*---------------------------------------------------------------------------*/

nbbool nb_visnumeric(NBVar v)
{
    if (v.vt == NBV_STRING)
        return nb_isnumeric(v.u.s);
    return NB_B(i_numeric(v.vt) && v.vt != NBV_DATE);
}

/*---------------------------------------------------------------------------*/

nbbool nb_visdate(NBVar v)
{
    if (v.vt == NBV_STRING)
        return nb_isdate(v.u.s);
    return NB_B(v.vt == NBV_DATE);
}

/*---------------------------------------------------------------------------*/

NBStr nb_format_v(NBVar v, NBStr fmt)
{
    switch (v.vt)
    {
    case NBV_EMPTY:
    case NBV_NULL:
        return NULL;
    case NBV_STRING:
        return nb_format_s(v.u.s, fmt);
    case NBV_DATE:
        return nb_format_date(v.u.d, fmt);
    case NBV_BOOLEAN:
        return nb_format_b((nbbool)v.u.i, fmt);
    default:
        if (fmt == NULL)
            return nb_v2s(v);
        return nb_format_n(nb_v2d(v), fmt);
    }
}
