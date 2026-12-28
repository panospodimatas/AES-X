/*
 * AES-X
 * gxrt: VB6's financial functions (A13 V5)
 *
 * Money paid is negative, money received positive; due is 0 for payments at a period's
 * end, 1 at its start. What cannot be worked out is error 5, as in VB6.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <math.h>
#include <stdlib.h>

/*---------------------------------------------------------------------------*/

/* (1 + rate) ^ n */
static double i_grow(double rate, double n)
{
    return pow(1.0 + rate, n);
}

/*---------------------------------------------------------------------------*/

static double i_ok(double d)
{
    if (!isfinite(d))
        gx_err(5);
    return d;
}

/*---------------------------------------------------------------------------*/

double gx_pmt(double rate, double nper, double pv, double fv, double due)
{
    double g;
    if (nper == 0)
        gx_err(5);
    if (rate == 0)
        return i_ok((-fv - pv) / nper);
    g = i_grow(rate, nper);
    return i_ok((-fv - pv * g) / ((due != 0 ? 1 + rate : 1) * (g - 1)) * rate);
}

/*---------------------------------------------------------------------------*/

double gx_fv(double rate, double nper, double pmt, double pv, double due)
{
    double g;
    if (rate == 0)
        return -pv - pmt * nper;
    g = i_grow(rate, nper);
    return i_ok(-pv * g - pmt * (due != 0 ? 1 + rate : 1) * (g - 1) / rate);
}

/*---------------------------------------------------------------------------*/

double gx_pv(double rate, double nper, double pmt, double fv, double due)
{
    double g;
    if (rate == 0)
        return -fv - pmt * nper;
    g = i_grow(rate, nper);
    return i_ok(-(fv + pmt * (due != 0 ? 1 + rate : 1) * (g - 1) / rate) / g);
}

/*---------------------------------------------------------------------------*/

double gx_nper(double rate, double pmt, double pv, double fv, double due)
{
    double k, a, b;
    if (rate <= -1)
        gx_err(5);
    if (rate == 0)
    {
        if (pmt == 0)
            gx_err(5);
        return -(pv + fv) / pmt;
    }
    k = pmt * (due != 0 ? 1 + rate : 1) / rate;
    a = k - fv;
    b = k + pv;
    if (a < 0 && b < 0)
    {
        a = -a;
        b = -b;
    }
    if (a <= 0 || b <= 0)
        gx_err(5);
    return i_ok((log(a) - log(b)) / log(1 + rate));
}

/*---------------------------------------------------------------------------*/

/* The interest in payment per: what was still owed before it, times the rate */
double gx_ipmt(double rate, double per, double nper, double pv, double fv, double due)
{
    double pmt;
    if (per <= 0 || per >= nper + 1)
        gx_err(5);
    if (due != 0 && per == 1)
        return 0;
    pmt = gx_pmt(rate, nper, pv, fv, due);
    if (due != 0)
        return i_ok(gx_fv(rate, per - 2, pmt, pv + pmt, 0) * rate);
    return i_ok(gx_fv(rate, per - 1, pmt, pv, 0) * rate);
}

/*---------------------------------------------------------------------------*/

double gx_ppmt(double rate, double per, double nper, double pv, double fv, double due)
{
    if (per <= 0 || per >= nper + 1)
        gx_err(5);
    return gx_pmt(rate, nper, pv, fv, due) - gx_ipmt(rate, per, nper, pv, fv, due);
}

/*---------------------------------------------------------------------------*/

typedef struct _flow_t i_Flow;
struct _flow_t
{
    double nper, pmt, pv, fv, due; /* Rate's */
    const double *v;               /* IRR's */
    int64_t n;
};

/* What is left at the end at this rate: 0 at the one looked for */
static double i_left(const i_Flow *f, double rate)
{
    double g, s = 0;
    int64_t i;
    if (f->v != NULL)
    {
        for (i = f->n - 1; i >= 0; --i)
            s = s / (1 + rate) + f->v[i];
        return s;
    }
    if (rate == 0)
        return f->pv + f->pmt * f->nper + f->fv;
    g = i_grow(rate, f->nper);
    return f->pv * g + f->pmt * (f->due != 0 ? 1 + rate : 1) * (g - 1) / rate + f->fv;
}

/*---------------------------------------------------------------------------*/

/* From a guess, by secants: no answer near enough after 40 of them is error 5 */
static double i_solve(const i_Flow *f, double guess, double near)
{
    double r0 = guess, y0 = i_left(f, r0), r1, y1;
    int i;
    r1 = y0 > 0 ? r0 / 2 : r0 * 2;
    if (r1 == r0)
        r1 = r0 + 0.00001;
    y1 = i_left(f, r1);
    for (i = 0; i < 40; ++i)
    {
        double r;
        if (y1 == y0)
        {
            r0 += r1 > r0 ? -0.00001 : 0.00001;
            y0 = i_left(f, r0);
            if (y1 == y0)
                break;
        }
        r = r1 - (r1 - r0) * y1 / (y1 - y0);
        if (r <= -1)
            r = (r1 - 1) / 2;
        r0 = r1;
        y0 = y1;
        r1 = r;
        y1 = i_left(f, r1);
        if (!isfinite(y1))
            break;
        if (fabs(y1) < near && fabs(r1 - r0) < 1e-9)
            return r1;
    }
    gx_err(5);
}

/*---------------------------------------------------------------------------*/

double gx_rate(double nper, double pmt, double pv, double fv, double due, double guess)
{
    i_Flow f = {nper, pmt, pv, fv, due, NULL, 0};
    double most = fmax(fabs(pmt), fmax(fabs(pv), fabs(fv)));
    if (nper <= 0 || guess <= -1)
        gx_err(5);
    return i_solve(&f, guess, 1e-7 * fmax(most, 1));
}

/*---------------------------------------------------------------------------*/

/* An array's numbers (malloc'd) */
static double *i_flow(GxArray *a, int64_t *n)
{
    double *v;
    int64_t i;
    if (a == NULL || a->ndims != 1)
        gx_err(13);
    if (a->type == GXT_STRING || a->type == GXT_UDT || a->type == GXT_OBJECT)
        gx_err(13);
    *n = gx_acount(a);
    if (*n < 1)
        gx_err(5);
    v = i_alloc(sizeof(double) * (size_t)*n);
    for (i = 0; i < *n; ++i)
    {
        GxVar x = gx_velem(a, i);
        v[i] = gx_v2d(x);
        gx_vfree(&x);
    }
    return v;
}

/*---------------------------------------------------------------------------*/

/* sign: -1 only the payments, 1 only the receipts, 0 all */
static double i_npv(double rate, const double *v, int64_t n, int sign)
{
    double s = 0;
    int64_t i;
    for (i = n - 1; i >= 0; --i)
        s = (s + (sign == 0 || (sign < 0 ? v[i] < 0 : v[i] > 0) ? v[i] : 0)) / (1 + rate);
    return s;
}

/*---------------------------------------------------------------------------*/

double gx_npv(double rate, GxArray *a)
{
    int64_t n;
    double *v = i_flow(a, &n), r;
    if (rate == -1)
    {
        free(v);
        gx_err(5);
    }
    r = i_npv(rate, v, n, 0);
    free(v);
    return i_ok(r);
}

/*---------------------------------------------------------------------------*/

double gx_irr(GxArray *a, double guess)
{
    int64_t n, i;
    static double *v = NULL; /* (kept when no answer is an error: freed the next time) */
    i_Flow f = {0, 0, 0, 0, 0, NULL, 0};
    double most = 0, r;
    int in = 0, out = 0;
    free(v);
    v = NULL;
    v = i_flow(a, &n);
    for (i = 0; i < n; ++i)
    {
        in |= v[i] > 0;
        out |= v[i] < 0;
        most = fmax(most, fabs(v[i]));
    }
    if (!in || !out || guess <= -1)
        gx_err(5);
    f.v = v;
    f.n = n;
    r = i_solve(&f, guess, 1e-7 * most);
    free(v);
    v = NULL;
    return r;
}

/*---------------------------------------------------------------------------*/

double gx_mirr(GxArray *a, double finance, double reinvest)
{
    int64_t n;
    double *v, paid, got;
    if (finance == -1 || reinvest == -1)
        gx_err(5);
    v = i_flow(a, &n);
    paid = i_npv(finance, v, n, -1);
    got = i_npv(reinvest, v, n, 1);
    free(v);
    if (n < 2)
        gx_err(5);
    if (paid == 0)
        gx_err(11);
    return i_ok(pow(-got * i_grow(reinvest, (double)n) / (paid * (1 + finance)), 1.0 / (double)(n - 1)) - 1);
}

/*---------------------------------------------------------------------------*/

double gx_sln(double cost, double salvage, double life)
{
    if (life == 0)
        gx_err(5);
    return (cost - salvage) / life;
}

/*---------------------------------------------------------------------------*/

double gx_syd(double cost, double salvage, double life, double period)
{
    if (salvage < 0 || period <= 0 || period > life)
        gx_err(5);
    return (cost - salvage) * (life + 1 - period) * 2 / (life * (life + 1));
}

/*---------------------------------------------------------------------------*/

/* The declining balance: factor / life of what is left, never below the salvage value */
double gx_ddb(double cost, double salvage, double life, double period, double factor)
{
    double keep, dep, over;
    if (factor <= 0 || salvage < 0 || period <= 0 || period > life)
        gx_err(5);
    if (cost <= 0)
        return 0;
    if (life < 2)
        return cost - salvage;
    if (life == 2)
        return period > 1 ? 0 : cost - salvage;
    if (period <= 1)
        return fmax(0, fmin(cost * factor / life, cost - salvage));
    keep = (life - factor) / life;
    dep = cost * factor / life * pow(keep, period - 1);
    over = cost * (1 - pow(keep, period)) - cost + salvage;
    if (over > 0)
        dep -= over;
    return i_ok(dep < 0 ? 0 : dep);
}
