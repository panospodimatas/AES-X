/*
 * AES-X
 * gxBasic: types, names and the C of expressions
 */

#include "emit.inl"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct _lit_t Lit;
struct _lit_t
{
    const char *s;
    int len;
    int index;
};

/*---------------------------------------------------------------------------*/

void em_err(Ctx *ctx, int line, int col, const char *fmt, ...)
{
    char text[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    gx_error(ctx->nb, ctx->mod, line, col, "%s", text);
}

/*---------------------------------------------------------------------------*/

X em_bad(void)
{
    X x;
    memset(&x, 0, sizeof(x));
    x.c = "0";
    x.ty.k = TY_LONG;
    return x;
}

/*---------------------------------------------------------------------------*/

X em_value(int k, const char *c)
{
    X x;
    memset(&x, 0, sizeof(x));
    x.c = c;
    x.ty.k = (uint8_t)k;
    x.ok = 1;
    return x;
}

/*---------------------------------------------------------------------------*/

const char *em_ctype(int k)
{
    switch (k)
    {
    case TY_BYTE:
        return "uint8_t";
    case TY_INTEGER:
        return "int16_t";
    case TY_LONG:
        return "int32_t";
    case TY_LONGLONG:
        return "int64_t";
    case TY_SINGLE:
        return "float";
    case TY_DOUBLE:
        return "double";
    case TY_DATE:
        return "nbdate";
    case TY_STRING:
        return "GxStr";
    case TY_BOOLEAN:
        return "gxbool";
    case TY_CURRENCY:
        return "nbcur";
    case TY_VARIANT:
        return "GxVar";
    case TY_OBJECT:
        return "GxObj *";
    default:
        return "void";
    }
}

/*---------------------------------------------------------------------------*/

static const char *i_tyname(int k)
{
    static const char *names[] = {"(none)", "Byte", "Integer", "Long", "LongLong", "Single", "Double", "Currency", "Date", "String", "Boolean", "Variant", "Object", "a Type"};
    return k >= 0 && k <= TY_UDT ? names[k] : "?";
}

/*---------------------------------------------------------------------------*/

static const char *i_nbtype(int k)
{
    static const char *names[] = {"0", "GXT_BYTE", "GXT_INTEGER", "GXT_LONG", "GXT_LONGLONG", "GXT_SINGLE", "GXT_DOUBLE", "GXT_CURRENCY", "GXT_DATE", "GXT_STRING", "GXT_BOOLEAN"};
    if (k == TY_UDT)
        return "GXT_UDT";
    if (k == TY_OBJECT)
        return "GXT_OBJECT";
    if (k == TY_VARIANT)
        return "GXT_VARIANT";
    return k >= 0 && k <= TY_BOOLEAN ? names[k] : "0";
}

/*---------------------------------------------------------------------------*/

/* The C type of a value (not of an array) */
static const char *i_ct(Ty t)
{
    if (t.k == TY_UDT && t.udt != NULL)
        return t.udt->cname;
    if (t.k == TY_OBJECT && t.cls != NULL)
        return t.cls->cptr;
    return em_ctype(t.k);
}

/*---------------------------------------------------------------------------*/

const char *em_ct(Ty t)
{
    return i_ct(t);
}

/*---------------------------------------------------------------------------*/

static const char *i_ops(NBasic *nb, Ty t)
{
    if (t.k == TY_UDT && t.udt != NULL)
        return ar_printf(nb, "&%s__ops", t.udt->cname);
    return "NULL";
}

/*---------------------------------------------------------------------------*/

static int i_same_ty(Ty a, Ty b)
{
    return a.k == b.k && (a.k != TY_UDT || a.udt == b.udt) && (a.k != TY_OBJECT || a.cls == b.cls);
}

/*---------------------------------------------------------------------------*/

int em_numeric(int k)
{
    return k == TY_BYTE || k == TY_INTEGER || k == TY_LONG || k == TY_LONGLONG || k == TY_SINGLE || k == TY_DOUBLE || k == TY_BOOLEAN ||
           k == TY_CURRENCY;
}

/*---------------------------------------------------------------------------*/

int em_integer(int k)
{
    return k == TY_BYTE || k == TY_INTEGER || k == TY_LONG || k == TY_LONGLONG;
}

/*---------------------------------------------------------------------------*/

static int i_rank(int k)
{
    switch (k)
    {
    case TY_BYTE:
        return 1;
    case TY_INTEGER:
    case TY_BOOLEAN:
        return 2;
    case TY_LONG:
        return 3;
    case TY_LONGLONG:
        return 4;
    case TY_CURRENCY:
        return 5;
    case TY_SINGLE:
        return 6;
    case TY_DOUBLE:
        return 7;
    default:
        return 8;
    }
}

/*---------------------------------------------------------------------------*/

/* The type of a + b, a - b, a * b */
static int i_arith(int a, int b)
{
    if (a == TY_DATE || b == TY_DATE)
        return TY_DATE;
    if (a == TY_CURRENCY || b == TY_CURRENCY)
    {
        /* Currency with whole numbers stays Currency; with fractions it is Double */
        int o = a == TY_CURRENCY ? b : a;
        return o == TY_SINGLE || o == TY_DOUBLE || o == TY_STRING ? TY_DOUBLE : TY_CURRENCY;
    }
    if (a == TY_STRING || b == TY_STRING)
        return TY_DOUBLE;
    if (a == TY_BOOLEAN)
        a = TY_INTEGER;
    if (b == TY_BOOLEAN)
        b = TY_INTEGER;
    if ((a == TY_SINGLE && (b == TY_LONG || b == TY_LONGLONG)) || (b == TY_SINGLE && (a == TY_LONG || a == TY_LONGLONG)))
        return TY_DOUBLE;
    return i_rank(a) >= i_rank(b) ? a : b;
}

/*---------------------------------------------------------------------------*/

/* \, Mod, And...: whole numbers; fractions become Long */
static int i_intk(int k)
{
    if (em_integer(k))
        return k;
    if (k == TY_BOOLEAN)
        return TY_INTEGER;
    return TY_LONG;
}

/*---------------------------------------------------------------------------*/

static const char *i_op(int k)
{
    switch (k)
    {
    case TY_BYTE:
        return "b";
    case TY_INTEGER:
        return "i";
    case TY_LONG:
        return "l";
    default:
        return "ll";
    }
}

/*---------------------------------------------------------------------------*/

static int64_t i_wrap(int64_t v, int k)
{
    switch (k)
    {
    case TY_BYTE:
        return (uint8_t)v;
    case TY_INTEGER:
    case TY_BOOLEAN:
        return (int16_t)v;
    case TY_LONG:
        return (int32_t)v;
    default:
        return v;
    }
}

/*---------------------------------------------------------------------------*/

X em_int(Ctx *ctx, int64_t i, int k)
{
    X x = em_value(k, NULL);
    x.isconst = 1;
    x.cv.k = (uint8_t)k;
    x.cv.i = i;
    x.cv.d = (double)i;
    switch (k)
    {
    case TY_BYTE:
        x.c = ar_printf(ctx->nb, "((uint8_t)%d)", (int)i);
        break;
    case TY_INTEGER:
        x.c = ar_printf(ctx->nb, "((int16_t)%d)", (int)i);
        break;
    case TY_BOOLEAN:
        x.c = ar_printf(ctx->nb, "((gxbool)%d)", (int)i);
        break;
    case TY_LONG:
        x.c = i == INT32_MIN ? "((int32_t)(-2147483647 - 1))" : ar_printf(ctx->nb, "((int32_t)%lld)", (long long)i);
        break;
    default:
        x.c = i == INT64_MIN ? "(-INT64_C(9223372036854775807) - 1)" : ar_printf(ctx->nb, "INT64_C(%lld)", (long long)i);
        break;
    }
    return x;
}

/*---------------------------------------------------------------------------*/

X em_dbl(Ctx *ctx, double d, int k)
{
    X x = em_value(k, NULL);
    char b[64];
    if (k == TY_DATE)
    {
        x.isconst = 1;
        x.cv.k = TY_DATE;
        x.cv.d = d;
        snprintf(b, sizeof(b), "%.17g", d);
        if (strchr(b, '.') == NULL && strchr(b, 'e') == NULL)
            strcat(b, ".0");
        x.c = ar_printf(ctx->nb, "((double)%s)", b);
        return x;
    }
    x.isconst = 1;
    x.cv.k = (uint8_t)k;
    x.cv.d = d;
    if (k == TY_SINGLE)
        snprintf(b, sizeof(b), "%.9g", (double)(float)d);
    else
        snprintf(b, sizeof(b), "%.17g", d);
    if (strchr(b, '.') == NULL && strchr(b, 'e') == NULL)
        strcat(b, ".0");
    if (k == TY_SINGLE)
        strcat(b, "f");
    x.c = ar_printf(ctx->nb, "(%s)", b);
    return x;
}

/*---------------------------------------------------------------------------*/

static int i_nchars(const char *s, int len)
{
    int i, n = 0;
    for (i = 0; i < len; ++i)
    {
        if (((unsigned char)s[i] & 0xC0) != 0x80)
            n++;
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* Bytes from 128 up as octal escapes, so compilers read the same whatever encoding they assume */
static void i_cstring(Buf *b, const char *s, int len)
{
    int i;
    buf_add(b, "\"");
    for (i = 0; i < len; ++i)
    {
        unsigned char c = (unsigned char)s[i];
        if (c == '"' || c == '\\' || c == '?')
            buf_printf(b, "\\%c", c);
        else if (c == '\n')
            buf_add(b, "\\n");
        else if (c == '\r')
            buf_add(b, "\\r");
        else if (c == '\t')
            buf_add(b, "\\t");
        else if (c < 32 || c >= 127)
            buf_printf(b, "\\%03o", c);
        else
            buf_addn(b, (const char *)&c, 1);
    }
    buf_add(b, "\"");
}

/*---------------------------------------------------------------------------*/

X em_str(Ctx *ctx, const char *s, int len)
{
    X x = em_value(TY_STRING, "((GxStr)NULL)");
    int i;
    x.isconst = 1;
    x.cv.k = TY_STRING;
    x.cv.s = s;
    x.cv.slen = len;
    if (len == 0)
        return x;
    for (i = 0; i < ctx->litkeys->n; ++i)
    {
        Lit *l = ctx->litkeys->p[i];
        if (l->len == len && memcmp(l->s, s, (size_t)len) == 0)
        {
            x.c = ar_printf(ctx->nb, "(&_L%d)", l->index);
            return x;
        }
    }
    {
        Lit *l = ar_alloc(ctx->nb, sizeof(Lit));
        l->s = s;
        l->len = len;
        l->index = ++(*ctx->nlits);
        vec_push(ctx->nb, ctx->litkeys, l);
        buf_printf(ctx->lits, "static gxstr_t _L%d = GX_LIT(", l->index);
        i_cstring(ctx->lits, s, len);
        buf_printf(ctx->lits, ", %d, %d);\n", len, i_nchars(s, len));
        x.c = ar_printf(ctx->nb, "(&_L%d)", l->index);
    }
    return x;
}

/*---------------------------------------------------------------------------*/

/* A constant again, in this module */
static X i_from_val(Ctx *ctx, const Val *v)
{
    if (v->k == TY_STRING)
        return em_str(ctx, v->s, v->slen);
    if (v->k == TY_SINGLE || v->k == TY_DOUBLE || v->k == TY_DATE)
        return em_dbl(ctx, v->d, v->k);
    return em_int(ctx, v->i, v->k);
}

/*---------------------------------------------------------------------------*/

const char *em_stemp(Ctx *ctx)
{
    ctx->ts++;
    if (ctx->ts > ctx->ts_max)
        ctx->ts_max = ctx->ts;
    return ar_printf(ctx->nb, "_t%d", ctx->ts);
}

/*---------------------------------------------------------------------------*/

const char *em_atemp(Ctx *ctx)
{
    ctx->ta++;
    if (ctx->ta > ctx->ta_max)
        ctx->ta_max = ctx->ta;
    return ar_printf(ctx->nb, "_a%d", ctx->ta);
}

/*---------------------------------------------------------------------------*/

X em_vowned(Ctx *ctx, const char *call)
{
    const char *t;
    X x;
    ctx->tv++;
    if (ctx->tv > ctx->tv_max)
        ctx->tv_max = ctx->tv;
    t = ar_printf(ctx->nb, "_v%d", ctx->tv);
    x = em_value(TY_VARIANT, ar_printf(ctx->nb, "(%s = %s)", t, call));
    x.tmp = t;
    return x;
}

/*---------------------------------------------------------------------------*/

X em_owned(Ctx *ctx, const char *call)
{
    const char *t = em_stemp(ctx);
    X x = em_value(TY_STRING, ar_printf(ctx->nb, "(%s = %s)", t, call));
    x.tmp = t;
    return x;
}

/*---------------------------------------------------------------------------*/

/* VB6's text for numbers: 15 digits for Double, 7 for Single, E+15 not E+015 */
static const char *i_numtext(NBasic *nb, double d, int digits)
{
    char b[48];
    char *e;
    if (d == 0)
        return "0";
    snprintf(b, sizeof(b), "%.*G", digits, d);
    e = strchr(b, 'E');
    if (e != NULL)
    {
        char *x = e + 2;
        while (x[0] == '0' && x[1] != '\0' && x[2] != '\0')
            memmove(x, x + 1, strlen(x));
    }
    return ar_printf(nb, "%s", b);
}

/*---------------------------------------------------------------------------*/

static const char *i_valtext(NBasic *nb, const Val *v, int *len)
{
    const char *s;
    switch (v->k)
    {
    case TY_STRING:
        *len = v->slen;
        return v->s;
    case TY_BOOLEAN:
        s = v->i != 0 ? "True" : "False";
        break;
    case TY_SINGLE:
        s = i_numtext(nb, v->d, 7);
        break;
    case TY_DOUBLE:
        s = i_numtext(nb, v->d, 15);
        break;
    default:
        s = ar_printf(nb, "%lld", (long long)v->i);
        break;
    }
    *len = (int)strlen(s);
    return s;
}

/*---------------------------------------------------------------------------*/

/* A string constant as a number, as CDbl takes it */
static int i_strnum(const char *s, int len, double *d)
{
    char buf[64];
    char *end;
    int b = 0, e = len, i;
    while (b < e && (s[b] == ' ' || s[b] == '\t'))
        ++b;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t'))
        --e;
    if (b == e || e - b >= (int)sizeof(buf))
        return 0;
    for (i = b; i < e; ++i)
    {
        char c = s[i];
        if (!((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E'))
            return 0;
        buf[i - b] = c;
    }
    buf[e - b] = '\0';
    *d = strtod(buf, &end);
    return *end == '\0';
}

/*---------------------------------------------------------------------------*/

/* Conversion of a constant: errors now, not when the program runs */
static X i_conv_const(Ctx *ctx, X x, int to, int line, int col)
{
    const Val *v = &x.cv;
    double d = 0;
    int isint = em_integer(v->k) || v->k == TY_BOOLEAN;
    if (to == TY_STRING)
    {
        int len;
        const char *s = i_valtext(ctx->nb, v, &len);
        return em_str(ctx, s, len);
    }

    if (v->k == TY_STRING)
    {
        if (to == TY_BOOLEAN && (gx_eq(v->s, "True") || gx_eq(v->s, "False")) && (v->slen == 4 || v->slen == 5))
            return em_int(ctx, gx_eq(v->s, "True") ? -1 : 0, TY_BOOLEAN);
        if (!i_strnum(v->s, v->slen, &d))
        {
            em_err(ctx, line, col, "type mismatch: \"%.*s\" is not a number", v->slen, v->s);
            return em_bad();
        }
        isint = 0;
    }
    else
    {
        d = isint ? (double)v->i : v->d;
    }

    switch (to)
    {
    case TY_BOOLEAN:
        return em_int(ctx, d != 0 ? -1 : 0, TY_BOOLEAN);
    case TY_SINGLE:
        if (fabs(d) > 3.402823466e38)
        {
            em_err(ctx, line, col, "overflow");
            return em_bad();
        }
        return em_dbl(ctx, (double)(float)d, TY_SINGLE);
    case TY_DOUBLE:
        return em_dbl(ctx, d, TY_DOUBLE);
    default:
    {
        int64_t i;
        double r = isint ? d : nearbyint(d);
        int ok;
        if (isint)
            i = v->i;
        else if (r < -9223372036854775808.0 || r >= 9223372036854775808.0)
            i = 0, r = 1e300;
        else
            i = (int64_t)r;
        switch (to)
        {
        case TY_BYTE:
            ok = i >= 0 && i <= 255;
            break;
        case TY_INTEGER:
            ok = i >= INT16_MIN && i <= INT16_MAX;
            break;
        case TY_LONG:
            ok = i >= INT32_MIN && i <= INT32_MAX;
            break;
        default:
            ok = r != 1e300;
            break;
        }
        if (!ok)
        {
            em_err(ctx, line, col, "overflow");
            return em_bad();
        }
        return em_int(ctx, i, to);
    }
    }
}

/*---------------------------------------------------------------------------*/

/* A Variant of a value; NULL when there is none */
static const char *i_tovariant(NBasic *nb, int from, const char *c)
{
    switch (from)
    {
    case TY_BOOLEAN:
        return ar_printf(nb, "gx_vfromb(%s)", c);
    case TY_SINGLE:
        return ar_printf(nb, "gx_vfromd((double)(%s), GXV_SINGLE)", c);
    case TY_DOUBLE:
        return ar_printf(nb, "gx_vfromd(%s, GXV_DOUBLE)", c);
    case TY_DATE:
        return ar_printf(nb, "gx_vfromd(%s, GXV_DATE)", c);
    case TY_CURRENCY:
        return ar_printf(nb, "gx_vfromi(%s, GXV_CURRENCY)", c);
    case TY_STRING:
        return ar_printf(nb, "gx_vfroms(%s)", c);
    case TY_BYTE:
        return ar_printf(nb, "gx_vfromi((int64_t)(%s), GXV_BYTE)", c);
    case TY_INTEGER:
        return ar_printf(nb, "gx_vfromi((int64_t)(%s), GXV_INTEGER)", c);
    case TY_LONG:
        return ar_printf(nb, "gx_vfromi((int64_t)(%s), GXV_LONG)", c);
    case TY_LONGLONG:
        return ar_printf(nb, "gx_vfromi(%s, GXV_LONGLONG)", c);
    default:
        return NULL;
    }
}

/*---------------------------------------------------------------------------*/

X em_conv(Ctx *ctx, X x, int to, int line, int col)
{
    int from = x.ty.k;
    NBasic *nb = ctx->nb;
    if (!x.ok)
        return x;
    if (x.ty.k == TY_OBJECT && !x.ty.arr && to != TY_VARIANT && to != TY_OBJECT)
    {
        x = em_default(ctx, x);
        from = x.ty.k;
    }
    if (x.ty.k == TY_OBJECT && !x.ty.arr)
    {
        if (to == TY_VARIANT)
            return em_vowned(ctx, ar_printf(nb, "gx_vfromo((GxObj *)(%s))", x.c));
        em_err(ctx, line, col, "an object has no value here (default properties are not part of gxBasic)");
        return em_bad();
    }
    if (to == TY_OBJECT)
    {
        em_err(ctx, line, col, "an object goes here");
        return em_bad();
    }
    /* An array goes into a Variant as a copy */
    if (x.ty.arr && to == TY_VARIANT && x.ty.k != TY_UDT)
        return em_vowned(ctx, ar_printf(nb, "gx_vfroma(%s)", x.c));
    if (x.ty.arr)
    {
        em_err(ctx, line, col, "an array where a value goes");
        return em_bad();
    }
    if (from == TY_UDT || to == TY_UDT)
    {
        em_err(ctx, line, col, "type mismatch: %s goes only where the same Type goes", from == TY_UDT && x.ty.udt != NULL ? x.ty.udt->name : "a Type");
        return em_bad();
    }
    if (from == TY_NONE)
    {
        em_err(ctx, line, col, "a Sub has no value");
        return em_bad();
    }
    if (from == to)
        return x;
    if (to == TY_VARIANT)
    {
        const char *v = i_tovariant(nb, from, x.c);
        if (v != NULL)
            return em_vowned(ctx, v);
    }
    if (from == TY_VARIANT)
    {
        switch (to)
        {
        case TY_BYTE:
        case TY_INTEGER:
        case TY_LONG:
            return em_value(to, ar_printf(nb, "gx_ll2%s(gx_v2ll(%s))", i_op(to), x.c));
        case TY_LONGLONG:
            return em_value(to, ar_printf(nb, "gx_v2ll(%s)", x.c));
        case TY_SINGLE:
            return em_value(to, ar_printf(nb, "gx_d2f(gx_v2d(%s))", x.c));
        case TY_DOUBLE:
            return em_value(to, ar_printf(nb, "gx_v2d(%s)", x.c));
        case TY_DATE:
            return em_value(to, ar_printf(nb, "gx_v2date(%s)", x.c));
        case TY_CURRENCY:
            return em_value(to, ar_printf(nb, "gx_v2cur(%s)", x.c));
        case TY_STRING:
            return em_owned(ctx, ar_printf(nb, "gx_v2s(%s)", x.c));
        case TY_BOOLEAN:
            return em_value(to, ar_printf(nb, "gx_v2b(%s)", x.c));
        default:
            break;
        }
    }
    if (to == TY_CURRENCY)
    {
        if (em_integer(from) || from == TY_BOOLEAN)
            return em_value(to, ar_printf(nb, "gx_ll2cur((int64_t)(%s))", x.c));
        if (from == TY_SINGLE || from == TY_DOUBLE || from == TY_DATE)
            return em_value(to, ar_printf(nb, "gx_d2cur((double)(%s))", x.c));
        if (from == TY_STRING)
            return em_value(to, ar_printf(nb, "gx_d2cur(gx_s2d(%s))", x.c));
    }
    if (from == TY_CURRENCY)
    {
        switch (to)
        {
        case TY_BYTE:
        case TY_INTEGER:
        case TY_LONG:
            return em_value(to, ar_printf(nb, "gx_ll2%s(gx_cur2ll(%s))", i_op(to), x.c));
        case TY_LONGLONG:
            return em_value(to, ar_printf(nb, "gx_cur2ll(%s)", x.c));
        case TY_SINGLE:
            return em_value(to, ar_printf(nb, "gx_d2f((double)(%s) / 10000.0)", x.c));
        case TY_DOUBLE:
            return em_value(to, ar_printf(nb, "((double)(%s) / 10000.0)", x.c));
        case TY_DATE:
            return em_value(to, ar_printf(nb, "gx_d2date((double)(%s) / 10000.0)", x.c));
        case TY_STRING:
            return em_owned(ctx, ar_printf(nb, "gx_curstr(%s)", x.c));
        case TY_BOOLEAN:
            return em_value(to, ar_printf(nb, "GX_B((%s) != 0)", x.c));
        default:
            break;
        }
    }
    /* A Date is a Double to numbers; to and from text it is the runtime's */
    if (from == TY_DATE && to != TY_STRING)
    {
        x.ty.k = TY_DOUBLE;
        x.cv.k = TY_DOUBLE;
        from = TY_DOUBLE;
        if (to == TY_DOUBLE)
            return x;
    }
    if (to == TY_DATE)
    {
        if (from == TY_STRING)
            return em_value(TY_DATE, ar_printf(ctx->nb, "gx_s2date(%s)", x.c));
        if (from == TY_BOOLEAN || em_numeric(from))
        {
            X d = em_conv(ctx, x, TY_DOUBLE, line, col);
            if (!d.ok)
                return d;
            if (d.isconst && d.cv.d >= -657434.0 && d.cv.d < 2958466.0)
                return em_dbl(ctx, d.cv.d, TY_DATE);
            return em_value(TY_DATE, ar_printf(ctx->nb, "gx_d2date(%s)", d.c));
        }
    }
    if (from == TY_DATE && to == TY_STRING)
        return em_owned(ctx, ar_printf(ctx->nb, "gx_datestr(%s)", x.c));
    /* Fractions as text and text as numbers follow the locale of the machine that runs the program */
    if (x.isconst && !((to == TY_STRING && (from == TY_SINGLE || from == TY_DOUBLE)) || (from == TY_STRING && to != TY_BOOLEAN)))
        return i_conv_const(ctx, x, to, line, col);
    if (x.isconst && from == TY_STRING && to == TY_BOOLEAN && (x.cv.slen == 4 || x.cv.slen == 5) && (gx_eq(x.cv.s, "True") || gx_eq(x.cv.s, "False")))
        return i_conv_const(ctx, x, to, line, col);

    switch (to)
    {
    case TY_BYTE:
    case TY_INTEGER:
    case TY_LONG:
    case TY_LONGLONG:
        if (em_integer(from) || from == TY_BOOLEAN)
        {
            if (to == TY_LONGLONG || (i_rank(from) < i_rank(to) && from != TY_BOOLEAN) || (from == TY_BOOLEAN && to != TY_BYTE))
                return em_value(to, ar_printf(nb, "((%s)(%s))", em_ctype(to), x.c));
            return em_value(to, ar_printf(nb, "gx_ll2%s((int64_t)(%s))", i_op(to), x.c));
        }
        if (from == TY_SINGLE || from == TY_DOUBLE)
            return em_value(to, ar_printf(nb, "gx_d2%s((double)(%s))", i_op(to), x.c));
        if (from == TY_STRING)
            return em_value(to, ar_printf(nb, "gx_d2%s(gx_s2d(%s))", i_op(to), x.c));
        break;
    case TY_SINGLE:
        if (from == TY_DOUBLE)
            return em_value(to, ar_printf(nb, "gx_d2f(%s)", x.c));
        if (from == TY_STRING)
            return em_value(to, ar_printf(nb, "gx_d2f(gx_s2d(%s))", x.c));
        if (em_numeric(from))
            return em_value(to, ar_printf(nb, "((float)(%s))", x.c));
        break;
    case TY_DOUBLE:
        if (from == TY_STRING)
            return em_value(to, ar_printf(nb, "gx_s2d(%s)", x.c));
        if (em_numeric(from))
            return em_value(to, ar_printf(nb, "((double)(%s))", x.c));
        break;
    case TY_BOOLEAN:
        if (from == TY_STRING)
            return em_value(to, ar_printf(nb, "gx_s2bool(%s)", x.c));
        if (em_numeric(from))
            return em_value(to, ar_printf(nb, "GX_B((%s) != 0)", x.c));
        break;
    case TY_STRING:
        if (em_integer(from))
            return em_owned(ctx, ar_printf(nb, "gx_istr((int64_t)(%s))", x.c));
        if (from == TY_SINGLE)
            return em_owned(ctx, ar_printf(nb, "gx_fstr(%s)", x.c));
        if (from == TY_DOUBLE)
            return em_owned(ctx, ar_printf(nb, "gx_dstr(%s)", x.c));
        if (from == TY_BOOLEAN)
            return em_owned(ctx, ar_printf(nb, "gx_bstr(%s)", x.c));
        break;
    default:
        break;
    }

    em_err(ctx, line, col, "cannot convert %s to %s", i_tyname(from), i_tyname(to));
    return em_bad();
}

/*---------------------------------------------------------------------------*/

static const char *i_cond(Ctx *ctx, X x, int line, int col)
{
    /* If Null is not an error: it is not true */
    if (x.ok && x.ty.k == TY_VARIANT && !x.ty.arr)
        return ar_printf(ctx->nb, "gx_vtrue(%s) != 0", x.c);
    x = em_conv(ctx, x, TY_BOOLEAN, line, col);
    return ar_printf(ctx->nb, "(%s) != 0", x.c);
}

/*---------------------------------------------------------------------------*/

/* Names that C or gxrt have */
static const char *i_cname(NBasic *nb, const char *name)
{
    static const char *reserved[] = {"auto", "break", "case", "char", "const", "continue", "default", "do", "double", "else", "enum",
                                     "extern", "float", "for", "goto", "if", "inline", "int", "long", "register", "restrict", "return",
                                     "short", "signed", "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned", "void",
                                     "volatile", "while", "main", "errno", "stdin", "stdout", "stderr", "NULL", "EOF", "bool", "true",
                                     "false", "asm", "typeof", "alignof", "offsetof", NULL};
    int i;
    for (i = 0; reserved[i] != NULL; ++i)
    {
        if (strcmp(reserved[i], name) == 0)
            return ar_printf(nb, "%s_", name);
    }
    if (strncmp(name, "gx_", 3) == 0 || strncmp(name, "GX_", 3) == 0 || strncmp(name, "nbstr", 5) == 0 || strncmp(name, "int", 3) == 0 ||
        strncmp(name, "uint", 4) == 0)
        return ar_printf(nb, "%s_", name);
    return name;
}

/*---------------------------------------------------------------------------*/

static int i_type_ok(Ctx *ctx, int k, int line, int col, const char *name)
{
    switch (k)
    {
    case TY_NONE:
        (void)name;
        return 1;
    default:
        return 1;
    }
}

/*---------------------------------------------------------------------------*/

static Sym *i_newsym(Ctx *ctx, int kind, const char *name, int line, int col)
{
    Sym *s = ar_alloc(ctx->nb, sizeof(Sym));
    s->kind = kind;
    s->name = name;
    s->line = line;
    s->col = col;
    s->mod = ctx->mod;
    s->ndims = -1;
    return s;
}

/*---------------------------------------------------------------------------*/

static X i_constval(Ctx *ctx, Sym *s, int line, int col);

/* A module's Ctx for constants: no procedure, no output */
static void i_constctx(Ctx *c, NBasic *nb, Module *mod)
{
    static Buf lits;
    static int nlits;
    static Vec keys;
    memset(c, 0, sizeof(Ctx));
    c->nb = nb;
    c->mod = mod;
    c->lits = &lits;
    c->nlits = &nlits;
    c->litkeys = &keys;
}

/*---------------------------------------------------------------------------*/

/* A public name of the program, NULL when there is none or (with an error) several */
static Sym *i_global(Ctx *ctx, const char *name, int line, int col, int modules)
{
    Sym *s = scope_find(&ctx->nb->globals, name), *found = NULL;
    for (; s != NULL; s = scope_next(s, name))
    {
        if ((s->kind == SY_MODULE) != (modules != 0))
            continue;
        if (found != NULL && line > 0)
        {
            em_err(ctx, line, col, "'%s' is in modules %s and %s: say which, as %s.%s", name, found->alias->mod->name, s->alias->mod->name,
                   found->alias->mod->name, name);
            return NULL;
        }
        found = s;
    }
    if (found != NULL && found->alias != NULL)
        return found->alias;
    return found;
}

/*---------------------------------------------------------------------------*/

static Sym *i_lookup(Ctx *ctx, const char *name, int line, int col)
{
    Sym *s = NULL;
    if (ctx->locals != NULL)
        s = scope_find(ctx->locals, name);
    if (s == NULL)
        s = scope_find(ctx->mod->scope, name);
    if (s == NULL)
        s = i_global(ctx, name, line, col, 0);
    return s;
}

/*---------------------------------------------------------------------------*/

static int i_resolve(Ctx *ctx, Ty *ty, int line, int col, const char *name);

static int i_dll_udt(const Udt *u);

/* A Type's members, worked out once; its C struct comes after those of its members */
static int i_udt_ready(Ctx *ctx, Udt *u, int line, int col)
{
    Ctx cc;
    int i, j, ok = 1;
    if (u->state == 2)
        return 1;
    if (u->state == 1)
    {
        em_err(ctx, line, col, "the Type %s contains itself", u->name);
        return 0;
    }
    u->state = 1;
    i_constctx(&cc, ctx->nb, u->mod);
    for (i = 0; i < u->members.n; ++i)
    {
        Decl *d = u->members.p[i];
        for (j = 0; j < i; ++j)
        {
            if (gx_eq(((Decl *)u->members.p[j])->name, d->name))
            {
                em_err(&cc, d->line, d->col, "'%s' is twice in the Type %s", d->name, u->name);
                ok = 0;
            }
        }
        if (!i_resolve(&cc, &d->ty, d->line, d->col, d->name))
        {
            ok = 0;
            continue;
        }
        if (d->ndims > 0)
        {
            for (j = 0; j < d->ndims; ++j)
            {
                X lo = d->bounds[j].lo != NULL ? em_conv(&cc, em_ex(&cc, d->bounds[j].lo), TY_LONG, d->line, d->col) : em_int(&cc, u->mod->option_base, TY_LONG);
                X hi = em_conv(&cc, em_ex(&cc, d->bounds[j].hi), TY_LONG, d->line, d->col);
                if (lo.ok && hi.ok && (!lo.isconst || !hi.isconst))
                {
                    em_err(&cc, d->line, d->col, "the bounds of a member must be constants");
                    ok = 0;
                }
            }
            u->has_init = 1;
        }
        if (d->ty.k == TY_UDT && d->ndims < 0 && d->ty.udt != NULL && d->ty.udt->has_init)
            u->has_init = 1;
        if (d->ty.k == TY_STRING && d->ty.fixlen > 0 && d->ndims < 0)
            u->has_init = 1;
    }
    u->state = 2;
    if (ok)
    {
        /* What a DLL can get as a copy: numbers, Strings, fixed arrays of numbers or plain Types, Types of these */
        u->dll = !i_dll_udt(u);
        for (i = 0; i < u->members.n && u->dll; ++i)
        {
            Decl *d = u->members.p[i];
            if (d->ty.k == TY_VARIANT || d->ty.k == TY_OBJECT || d->ndims == 0 || (d->ty.arr && d->ndims < 0))
                u->dll = 0;
            else if (d->ndims > 0 && (d->ty.k == TY_STRING || (d->ty.k == TY_UDT && !i_dll_udt(d->ty.udt))))
                u->dll = 0;
            else if (d->ty.k == TY_UDT && !i_dll_udt(d->ty.udt) && !d->ty.udt->dll)
                u->dll = 0;
        }
        vec_push(ctx->nb, &ctx->nb->udts, u);
    }
    return ok;
}

/*---------------------------------------------------------------------------*/

static int i_type_ok(Ctx *ctx, int k, int line, int col, const char *name);

/* (A13 V6) The Scripting Runtime's and VBScript's; from: what gives one, NULL New does */
static const struct
{
    const char *name;
    const char *cls;
    const char *from;
} i_LIBS[] = {{"Dictionary", "gx_dictionary_class", NULL}, {"FileSystemObject", "gx_filesystemobject_class", NULL}, {"RegExp", "gx_regexp_class", NULL},
              {"IDictionary", "gx_dictionary_class", "New Dictionary"}, {"IFileSystem", "gx_filesystemobject_class", "New FileSystemObject"},
              {"IFileSystem3", "gx_filesystemobject_class", "New FileSystemObject"}, {"IRegExp2", "gx_regexp_class", "New RegExp"},
              {"TextStream", "gx_textstream_class", "a FileSystemObject's OpenTextFile"}, {"ITextStream", "gx_textstream_class", "a FileSystemObject's OpenTextFile"},
              {"File", "gx_file_class", "a FileSystemObject's GetFile"}, {"Folder", "gx_folder_class", "a FileSystemObject's GetFolder"},
              {"Files", "gx_files_class", "a Folder's Files"}, {"Folders", "gx_folders_class", "a Folder's SubFolders"},
              {"Drive", "gx_drive_class", "a FileSystemObject's GetDrive"}, {"Drives", "gx_drives_class", "a FileSystemObject's Drives"},
              {"MatchCollection", "gx_matches_class", "a RegExp's Execute"}, {"IMatchCollection2", "gx_matches_class", "a RegExp's Execute"},
              {"Match", "gx_match_class", "a RegExp's Execute"}, {"IMatch2", "gx_match_class", "a RegExp's Execute"},
              {"SubMatches", "gx_submatches_class", "a Match's SubMatches"}, {"ISubMatches", "gx_submatches_class", "a Match's SubMatches"},
              {"JSON", "gx_json_class", NULL}, {"PropertyBag", "gx_propertybag_class", NULL},
              {"Winsock", "gx_winsock_class", NULL}, {"Socket", "gx_winsock_class", NULL},
              {"XMLHTTP", "gx_http_class", NULL}, {"XMLHTTP30", "gx_http_class", NULL}, {"XMLHTTP60", "gx_http_class", NULL}, {"ServerXMLHTTP", "gx_http_class", NULL},
              {"ServerXMLHTTP30", "gx_http_class", NULL}, {"ServerXMLHTTP60", "gx_http_class", NULL}, {"WinHttpRequest", "gx_http_class", NULL},
              {"DOMDocument", "gx_domdocument_class", NULL}, {"DOMDocument26", "gx_domdocument_class", NULL}, {"DOMDocument30", "gx_domdocument_class", NULL},
              {"DOMDocument40", "gx_domdocument_class", NULL}, {"DOMDocument60", "gx_domdocument_class", NULL},
              {"FreeThreadedDOMDocument", "gx_domdocument_class", NULL}, {"FreeThreadedDOMDocument60", "gx_domdocument_class", NULL},
              {"IXMLDOMDocument", "gx_domdocument_class", "New DOMDocument"}, {"IXMLDOMDocument2", "gx_domdocument_class", "New DOMDocument"},
              {"IXMLDOMNode", "gx_domnode_class", "a DOMDocument"}, {"IXMLDOMElement", "gx_domelement_class", "a DOMDocument's createElement"},
              {"IXMLDOMAttribute", "gx_domattribute_class", "a DOMDocument's createAttribute"},
              {"IXMLDOMText", "gx_domtext_class", "a DOMDocument's createTextNode"}, {"IXMLDOMCDATASection", "gx_domcdata_class", "a DOMDocument's createCDATASection"},
              {"IXMLDOMComment", "gx_domcomment_class", "a DOMDocument's createComment"},
              {"IXMLDOMProcessingInstruction", "gx_dompi_class", "a DOMDocument's createProcessingInstruction"},
              {"IXMLDOMDocumentType", "gx_domdoctype_class", "a DOMDocument's doctype"},
              {"IXMLDOMDocumentFragment", "gx_domfragment_class", "a DOMDocument's createDocumentFragment"},
              {"IXMLDOMNodeList", "gx_domnodelist_class", "a node's childNodes or selectNodes"}, {"IXMLDOMSelection", "gx_domselection_class", "a node's selectNodes"},
              {"IXMLDOMNamedNodeMap", "gx_domnamednodemap_class", "an element's attributes"},
              {"IXMLDOMParseError", "gx_domparseerror_class", "a DOMDocument's parseError"},
              {"Printer", "gx_printer_class", "Printers(i)"}, {"Printers", "gx_printers_class", "Printers"},
              {"DBEngine", "gx_dbengine_class", NULL}, {"Workspace", "gx_workspace_class", "DBEngine.Workspaces(0)"}, {"Workspaces", "gx_workspaces_class", "DBEngine.Workspaces"},
              {"Errors", "gx_dberrors_class", "DBEngine.Errors"}, {"Error", "gx_dberror_class", "DBEngine.Errors"},
              {"Database", "gx_database_class", "OpenDatabase or CreateDatabase"}, {"Databases", "gx_databases_class", "a Workspace's Databases"},
              {"Recordset", "gx_recordset_class", "a Database's OpenRecordset"}, {"Field", "gx_dbfield_class", "a Recordset's Fields or a TableDef's CreateField"},
              {"Fields", "gx_dbfields_class", "a Recordset's Fields"}, {"TableDef", "gx_tabledef_class", "a Database's TableDefs or CreateTableDef"},
              {"TableDefs", "gx_tabledefs_class", "a Database's TableDefs"}, {"QueryDef", "gx_querydef_class", "a Database's CreateQueryDef"},
              {"QueryDefs", "gx_querydefs_class", "a Database's QueryDefs"}, {"Index", "gx_dbindex_class", "a TableDef's CreateIndex"},
              {"Indexes", "gx_dbindexes_class", "a TableDef's Indexes"}, {"Parameter", "gx_dbparameter_class", "a QueryDef's Parameters"},
              {"Parameters", "gx_dbparameters_class", "a QueryDef's Parameters"},
              {NULL, NULL, NULL}};

/* The runtime's classes (New makes them, members go by name): their GxClass, or NULL */
static const char *i_rtclass(const char *name)
{
    int i;
    if (name == NULL)
        return NULL;
    if (gx_eq(name, "Collection"))
        return "gx_collection_class";
    if (gx_eq(name, "CommonDialog"))
        return "gx_commondialog_class";
    if (gx_eq(name, "StdFont") || gx_eq(name, "IFontDisp") || gx_eq(name, "Font"))
        return "gx_font_class";
    for (i = 0; i_LIBS[i].name != NULL; ++i)
        if (gx_eq(name, i_LIBS[i].name))
            return i_LIBS[i].cls;
    return NULL;
}

/* (A13 V6) The run-time classes' events, numbered from 0 for each class as its C file has them */
static const struct
{
    const char *cls;
    const char *name;
    int nargs;
    const char *args;
} i_LIB_EVENTS[] = {
    {"gx_winsock_class", "Connect", 0, ""},
    {"gx_winsock_class", "ConnectionRequest", 1, "ByVal requestID As Long"},
    {"gx_winsock_class", "DataArrival", 1, "ByVal bytesTotal As Long"},
    {"gx_winsock_class", "SendComplete", 0, ""},
    {"gx_winsock_class", "SendProgress", 2, "ByVal bytesSent As Long, ByVal bytesRemaining As Long"},
    {"gx_winsock_class", "Close", 0, ""},
    {"gx_winsock_class", "Error", 7,
     "ByVal Number As Integer, Description As String, ByVal Scode As Long, ByVal Source As String, ByVal HelpFile As String, ByVal HelpContext As Long, CancelDisplay As Boolean"},
};

/* Event k of the class cls: 0 it has no more */
static int i_libevent(const char *cls, int k, const char **name, int *nargs, const char **args)
{
    size_t i;
    for (i = 0; i < sizeof(i_LIB_EVENTS) / sizeof(*i_LIB_EVENTS); ++i)
    {
        if (strcmp(i_LIB_EVENTS[i].cls, cls) != 0 || k-- > 0)
            continue;
        *name = i_LIB_EVENTS[i].name;
        *nargs = i_LIB_EVENTS[i].nargs;
        *args = i_LIB_EVENTS[i].args;
        return 1;
    }
    return 0;
}

/* WithEvents x As that: its class; NULL it has no events */
static const char *i_eventlib(const char *name)
{
    const char *cls = i_rtclass(name), *s;
    int n;
    return cls != NULL && i_libevent(cls, 0, &s, &n, &s) ? cls : NULL;
}

/* The program has a class of that name: it is meant then (a module's or a variable's name is no class) */
static int i_ownclass(Ctx *ctx, const char *name)
{
    Sym *m = i_global(ctx, name, 0, 0, 1);
    return m != NULL && m->mod != NULL && m->mod->is_class;
}

/* One that New does not make: another object gives it */
static int i_rtgiven(const char *name)
{
    int i;
    for (i = 0; i_LIBS[i].name != NULL; ++i)
        if (gx_eq(name, i_LIBS[i].name))
            return i_LIBS[i].from != NULL;
    return 0;
}

static X i_nonew(Ctx *ctx, const char *name, int line, int col)
{
    int i;
    for (i = 0; i_LIBS[i].name != NULL && !gx_eq(name, i_LIBS[i].name); ++i)
        ;
    em_err(ctx, line, col, "New does not make a %s: %s gives one", name, i_LIBS[i].from);
    return em_bad();
}

/*---------------------------------------------------------------------------*/

/* (A13 V4) WithEvents x As CommandButton: a control of that kind, for its events (i_takes); NULL when the type is none */
static FCtl *i_eventctl(NBasic *nb, const Decl *d)
{
    const char *type = d->ty.tname;
    const NComp *comp = type != NULL ? ncomp_vb6(type) : NULL;
    FCtl *c;
    if (comp == NULL && !(type != NULL && gx_eq(type, "Menu")))
        return NULL;
    c = ar_alloc(nb, sizeof(FCtl));
    memset(c, 0, sizeof(*c));
    c->name = type;
    c->line = d->line;
    c->kind = comp != NULL ? (int)comp->kind : NC_KIND_MENUITEM;
    c->comp = comp != NULL && comp->kind != NC_KIND_TIMER ? comp : NULL;
    return c;
}

/* A declared type: the ones of later phases refused, As Name found */
static int i_resolve(Ctx *ctx, Ty *ty, int line, int col, const char *name)
{
    if (ty->fixname != NULL && ty->fixlen == 0)
    {
        /* String * NAME */
        Sym *s = i_lookup(ctx, ty->fixname, line, col);
        X v;
        if (s == NULL)
            return 0;
        if (s->kind != SY_CONST)
        {
            em_err(ctx, line, col, "String * takes a number or a constant: '%s' is neither", ty->fixname);
            return 0;
        }
        v = em_conv(ctx, i_constval(ctx, s, line, col), TY_LONG, line, col);
        if (!v.ok || !v.isconst || v.cv.i < 1 || v.cv.i > 65526)
        {
            if (v.ok)
                em_err(ctx, line, col, "String * takes a length from 1 to 65526");
            return 0;
        }
        ty->fixlen = (int32_t)v.cv.i;
    }
    if (ty->any && !ctx->anyok)
    {
        em_err(ctx, line, col, "As Any goes in a Declare's parameters");
        return 0;
    }
    if (ty->k == TY_UDT)
    {
        Sym *s;
        if (ty->udt != NULL)
            return 1;
        s = i_lookup(ctx, ty->tname, line, col);
        if (s != NULL && s->kind == SY_ENUM)
        {
            /* An Enum's values are Longs */
            ty->k = TY_LONG;
            return 1;
        }
        if (s == NULL || s->kind != SY_TYPE)
        {
            /* VB6's Enums and OLE_COLOR are Longs; Form, Control ... objects late bound */
            static const char *longs[] = {"OLE_COLOR", "OLE_HANDLE", "OLE_OPTEXCLUSIVE", "OLE_TRISTATE", "VbVarType", "VbMsgBoxResult", "VbMsgBoxStyle",
                                          "VbCompareMethod", "VbTriState", "VbStrConv", "VbDayOfWeek", "VbFirstWeekOfYear", "VbAppWinStyle",
                                          "VbFileAttribute", "VbCallType", "VbDateTimeFormat", "VbIMEStatus", "KeyCodeConstants", "ShiftConstants",
                                          "MouseButtonConstants", "ColorConstants", "SystemColorConstants", "MousePointerConstants",
                                          "ScaleModeConstants", "FormWindowStateConstants", "AlignmentConstants", "QueryUnloadConstants",
                                          "LoadResConstants", "ClipBoardConstants", "DrawModeConstants", "DrawStyleConstants", "FillStyleConstants",
                                          "RasterOpConstants", "MenuControlConstants", "ZOrderConstants", "FormBorderStyleConstants", "ShapeConstants", "FormArrangeConstants",
                                          "MultiSelectConstants", "ComboBoxConstants", "ListBoxConstants", "ListViewConstants", "ListSortOrderConstants",
                                          "ListColumnAlignmentConstants", "ListFindItemWhereConstants", "ListFindItemHowConstants", "CompareMethod", "IOMode",
                                          "Tristate", "FileAttribute", "SpecialFolderConst", "DriveTypeConst", "StandardStreamTypes", "DataTypeEnum", "RecordsetTypeEnum", "RecordsetOptionEnum",
                                          "EditModeEnum", "FieldAttributeEnum", "LockTypeEnum", "DataValidateConstants", "DataErrorConstants",
                                          "DataBOFconstants", "DataEOFConstants", "EditModeConstants", "RecordsetTypeConstants", NULL};
            static const char *objs[] = {"Form", "MDIForm", "Control", "Menu", "Timer", "CommandButton", "TextBox", "Label", "CheckBox", "OptionButton",
                                         "ComboBox", "ListBox", "Frame", "PictureBox", "Image", "HScrollBar", "VScrollBar", "Shape", "Line", "DriveListBox",
                                         "Picture", "StdPicture", "IPictureDisp", "DirListBox", "FileListBox", "ListView", "ListItem", "ListItems", "ListSubItem",
                                         "ListSubItems", "ColumnHeader", "ColumnHeaders", "TabStrip", "Tab", "Tabs", "ProgressBar", "Slider", "Data", NULL};
            static const char *com[] = {"IUnknown", "IDispatch", "IPicture", "DataObject", NULL};
            int i;
            /* A class */
            Sym *m = i_global(ctx, ty->tname, 0, 0, 1);
            if (m != NULL && m->mod != NULL && m->mod->is_class)
            {
                ty->k = TY_OBJECT;
                ty->cls = m->mod;
                return 1;
            }
            if (i_rtclass(ty->tname) != NULL)
            {
                /* the runtime's: its members go by name */
                ty->k = TY_OBJECT;
                ty->cls = NULL;
                return 1;
            }
            for (i = 0; longs[i] != NULL; ++i)
            {
                if (gx_eq(ty->tname, longs[i]))
                {
                    ty->k = TY_LONG;
                    return 1;
                }
            }
            for (i = 0; objs[i] != NULL; ++i)
            {
                if (gx_eq(ty->tname, objs[i]))
                {
                    ty->k = TY_OBJECT;
                    ty->cls = NULL;
                    return 1;
                }
            }
            for (i = 0; com[i] != NULL; ++i)
            {
                if (gx_eq(ty->tname, com[i]))
                {
                    em_err(ctx, line, col, "'%s' is a COM type: gxBasic has no COM", ty->tname);
                    return 0;
                }
            }
            em_err(ctx, line, col, "'%s' is not a type or a class", ty->tname);
            return 0;
        }
        if (!i_udt_ready(ctx, s->udt, line, col))
            return 0;
        ty->udt = s->udt;
        return 1;
    }
    return i_type_ok(ctx, ty->k, line, col, name);
}

/*---------------------------------------------------------------------------*/

static int i_suffix_type(char suffix)
{
    switch (suffix)
    {
    case '%':
        return TY_INTEGER;
    case '&':
        return TY_LONG;
    case '^':
        return TY_LONGLONG;
    case '!':
        return TY_SINGLE;
    case '#':
        return TY_DOUBLE;
    case '@':
        return TY_CURRENCY;
    case '$':
        return TY_STRING;
    default:
        return TY_VARIANT;
    }
}

/*---------------------------------------------------------------------------*/

/* What New makes for a type: a class, or one of the runtime's (Collection, CommonDialog) */
static int i_newable(Ty t)
{
    return t.k == TY_OBJECT && !t.arr && ((t.cls != NULL && !t.cls->uc) || (i_rtclass(t.tname) != NULL && !i_rtgiven(t.tname)));
}

/*---------------------------------------------------------------------------*/

static const char *i_classof(NBasic *nb, Ty t)
{
    if (t.cls != NULL)
        return ar_printf(nb, "&%s__class", t.cls->name);
    return ar_printf(nb, "&%s", i_rtclass(t.tname) != NULL ? i_rtclass(t.tname) : "gx_collection_class");
}

/*---------------------------------------------------------------------------*/

/* A variable x of the declaration s, as it is used: Dim x As New C is made then */
X em_autonew(Ctx *ctx, X x, Sym *s)
{
    if (s->autonew && i_newable(s->ty))
    {
        if (s->withevents)
            x.c = ar_printf(ctx->nb, "((%s)gx_oautow((GxObj **)&%s, %s, %s__wire_%s))", i_ct(s->ty), x.c, i_classof(ctx->nb, s->ty), s->mod->name, s->name);
        else
            x.c = ar_printf(ctx->nb, "((%s)gx_oauto((GxObj **)&%s, %s))", i_ct(s->ty), x.c, i_classof(ctx->nb, s->ty));
        x.lv = 0;
    }
    return x;
}

/*---------------------------------------------------------------------------*/

static X i_var(Ctx *ctx, Sym *s)
{
    X x = em_value(s->ty.k, NULL);
    x.ty = s->ty;
    x.lv = 1;
    x.sym = s;
    if (s->storage == SV_BYREF)
        x.c = ar_printf(ctx->nb, "(*%s)", s->cname);
    else if (s->storage == SV_FIELD)
        x.c = ar_printf(ctx->nb, "Me->%s", s->cname);
    else
        x.c = s->cname;
    return em_autonew(ctx, x, s);
}

/*---------------------------------------------------------------------------*/

X em_var(Ctx *ctx, Sym *s)
{
    return i_var(ctx, s);
}

/*---------------------------------------------------------------------------*/

static X i_index(Ctx *ctx, X arr, Vec *args, int line, int col)
{
    Buf b = {NULL, 0, 0};
    X x;
    int i;
    if (arr.sym != NULL && arr.sym->ndims > 0 && arr.sym->ndims != args->n)
    {
        em_err(ctx, line, col, "'%s' has %d dimensions", arr.sym->name, arr.sym->ndims);
        return em_bad();
    }
    if (args->n == 1)
        buf_printf(&b, "gx_ai1(%s, ", arr.c);
    else if (args->n == 2)
        buf_printf(&b, "gx_ai2(%s, ", arr.c);
    else
        buf_printf(&b, "gx_ain(%s, %d, (const int32_t[]){", arr.c, args->n);
    for (i = 0; i < args->n; ++i)
    {
        Expr *a = args->p[i];
        X ix;
        if (a->kind == EX_MISSING)
        {
            em_err(ctx, line, col, "an index is missing");
            buf_free(&b);
            return em_bad();
        }
        ix = em_conv(ctx, em_ex(ctx, a), TY_LONG, a->line, a->col);
        if (!ix.ok)
        {
            buf_free(&b);
            return em_bad();
        }
        buf_printf(&b, "%s%s", i > 0 ? ", " : "", ix.c);
    }
    buf_add(&b, args->n > 2 ? "})" : ")");
    x = em_value(arr.ty.k, ar_printf(ctx->nb, "(*(%s *)%s)", i_ct(arr.ty), b.p));
    x.ty = arr.ty;
    x.ty.arr = 0;
    x.lv = 1;
    buf_free(&b);
    return x;
}

/*---------------------------------------------------------------------------*/

/* Locals of a procedure with On Error live through longjmp ("volatile" after the type: before a pointer's it would be
 * what it points at) */
static const char *i_vq(const Ctx *ctx)
{
    return ctx->volatile_ ? "volatile " : "";
}

/*---------------------------------------------------------------------------*/

/* A temporary of a user-defined type, freed when the statement ends */
static const char *i_utemp(Ctx *ctx, Udt *u)
{
    const char *t = ar_printf(ctx->nb, "_u%d", ++ctx->nu);
    buf_printf(&ctx->decls, "    %s%s %s = {0};\n", i_vq(ctx), u->cname, t);
    vec_push(ctx->nb, &ctx->utemps, u);
    vec_push(ctx->nb, &ctx->utemps, (void *)t);
    buf_printf(&ctx->epilogue, "    %s__free(&%s);\n", u->cname, t);  /* (again, for an error between) */
    return t;
}

/*---------------------------------------------------------------------------*/

/* v(args) of a Variant (rhs NULL), or v(args) = rhs, v a variable: whole numbers index the array it holds; anything
 * else may also be the key of an object it holds */
static X i_vindex(Ctx *ctx, X v, Vec *args, Expr *rhs, int isset, int line, int col)
{
    X *a = ar_alloc(ctx->nb, sizeof(X) * (size_t)(args->n + 1)), r = em_bad();
    Buf b = {NULL, 0, 0};
    const char *list;
    int i, plain = !isset;
    for (i = 0; i < args->n; ++i)
    {
        Expr *e = args->p[i];
        if (e->kind == EX_MISSING)
        {
            em_err(ctx, line, col, "an index is missing");
            return em_bad();
        }
        a[i] = em_ex(ctx, e);
        if (!a[i].ok)
            return em_bad();
        plain = plain && !a[i].ty.arr && em_integer(a[i].ty.k);
    }
    for (i = 0; i < args->n; ++i)
    {
        Expr *e = args->p[i];
        X x = em_conv(ctx, a[i], plain ? TY_LONG : TY_VARIANT, e->line, e->col);
        if (!x.ok)
        {
            buf_free(&b);
            return em_bad();
        }
        buf_printf(&b, "%s%s", i > 0 ? ", " : "", x.c);
    }
    if (rhs != NULL)
        r = em_conv(ctx, em_ex(ctx, rhs), TY_VARIANT, rhs->line, rhs->col);
    list = ar_printf(ctx->nb, "%s", b.p != NULL ? b.p : "0");
    buf_free(&b);
    if (rhs == NULL)
        return em_vowned(ctx, ar_printf(ctx->nb, plain ? "gx_vget(%s, %d, (const int32_t[]){%s})" : "gx_vgetv(%s, %d, (GxVar[]){%s})", v.c, args->n, list));
    if (r.ok && plain)
        em_out(ctx, "gx_vput(&%s, %d, (const int32_t[]){%s}, %s);", v.c, args->n, list, r.c);
    else if (r.ok)
        em_out(ctx, "gx_vputv(&%s, %d, %d, (GxVar[]){%s, %s});", v.c, isset ? 8 : 4, args->n + 1, list, r.c);
    return r;
}

/*---------------------------------------------------------------------------*/

X em_index(Ctx *ctx, X arr, Vec *args, int line, int col)
{
    if (arr.ty.k == TY_VARIANT && !arr.ty.arr)
        return i_vindex(ctx, arr, args, NULL, 0, line, col);
    return i_index(ctx, arr, args, line, col);
}

/*---------------------------------------------------------------------------*/

void em_vindexset(Ctx *ctx, X v, Vec *args, Expr *rhs, int isset, int line, int col)
{
    i_vindex(ctx, v, args, rhs, isset, line, col);
}

/*---------------------------------------------------------------------------*/

/* A procedure's call; want: its value is used */
static int i_dll_udt(const Udt *u);

/*
 * An argument of a Declare that the parameter's type alone does not tell:
 * to As Any, an GxAny (a String's ANSI bytes, a variable's address, ByVal
 * a value); ByVal to a ByRef parameter, the value as the address (ByVal 0& a NULL)
 */
static const char *i_dllarg(Ctx *ctx, Param *pm, Expr *a)
{
    NBasic *nb = ctx->nb;
    int byval = a->kind == EX_BYVAL;
    Expr *v = byval ? a->a : a;
    X ax = em_ex(ctx, v);
    if (!ax.ok)
        return NULL;
    if (!pm->ty.any)
    {
        if (pm->byval && !pm->ansi)
        {
            ax = em_conv(ctx, ax, pm->ty.k, a->line, a->col);
            return ax.ok ? ax.c : NULL;
        }
        if (pm->ansi && ax.ty.k == TY_STRING && !ax.ty.arr)
        {
            /* a String ByVal, as declared */
            if (ax.lv)
                return ar_printf(nb, "&%s", ax.c);
            if (ax.tmp != NULL)
                return ar_printf(nb, "(%s, &%s)", ax.c, ax.tmp);
            {
                const char *t = em_stemp(ctx);
                return ar_printf(nb, "(%s = gx_sref(%s), &%s)", t, ax.c, t);
            }
        }
        if (ax.ty.arr || !(em_numeric(ax.ty.k) || ax.ty.k == TY_BOOLEAN || ax.ty.k == TY_VARIANT))
        {
            em_err(ctx, a->line, a->col, "ByVal gives '%s' a number for its address (ByVal 0& is none)", pm->name);
            return NULL;
        }
        ax = em_conv(ctx, ax, TY_LONGLONG, a->line, a->col);
        if (!ax.ok)
            return NULL;
        return ar_printf(nb, "(%s *)(intptr_t)(%s)", pm->ansi ? "GxStr" : i_ct(pm->ty), ax.c);
    }

    if (ax.ty.arr)
    {
        em_err(ctx, a->line, a->col, "an array goes to As Any as its first element: a(0)");
        return NULL;
    }
    if (ax.ty.k == TY_STRING)
    {
        if (!byval && !pm->byval)
        {
            em_err(ctx, a->line, a->col, "a String goes to As Any ByVal (its bytes): ByVal s");
            return NULL;
        }
        if (ax.lv)
            return ar_printf(nb, "&(GxAny){NULL, &%s}", ax.c);
        if (ax.tmp != NULL)
            return ar_printf(nb, "(%s, &(GxAny){NULL, &%s})", ax.c, ax.tmp);
        {
            const char *t = em_stemp(ctx);
            return ar_printf(nb, "(%s = gx_sref(%s), &(GxAny){NULL, &%s})", t, ax.c, t);
        }
    }
    if (ax.ty.k == TY_OBJECT || ax.ty.k == TY_NONE)
    {
        em_err(ctx, a->line, a->col, "As Any takes numbers, Strings and Types: ObjPtr(o) for an object's address");
        return NULL;
    }
    if (byval || pm->byval)
    {
        ax = em_conv(ctx, ax, TY_LONGLONG, a->line, a->col);
        if (!ax.ok)
            return NULL;
        return ar_printf(nb, "&(GxAny){(void *)(intptr_t)(%s), NULL}", ax.c);
    }
    if (ax.ty.k == TY_UDT && !i_dll_udt(ax.ty.udt))
    {
        em_err(ctx, a->line, a->col, "a Type for a DLL holds numbers only: not %s", ax.ty.udt->name);
        return NULL;
    }
    if (ax.lv)
        return ar_printf(nb, "&(GxAny){(void *)&%s, NULL}", ax.c);
    if (ax.ty.k == TY_UDT)
    {
        if (ax.tmp != NULL)
            return ar_printf(nb, "(%s, &(GxAny){(void *)&%s, NULL})", ax.c, ax.tmp);
        {
            const char *t = i_utemp(ctx, ax.ty.udt);
            return ar_printf(nb, "(%s__copy(&%s, &(%s)), &(GxAny){(void *)&%s, NULL})", ax.ty.udt->cname, t, ax.c, t);
        }
    }
    if (ax.ty.k == TY_VARIANT)
    {
        em_err(ctx, a->line, a->col, "a Variant to As Any: CLng(v), CDbl(v) ... first");
        return NULL;
    }
    {
        /* an expression's value, in a variable of its own */
        int n = ++ctx->nnum;
        buf_printf(&ctx->decls, "    %s%s _n%d;\n", i_vq(ctx), em_ctype(ax.ty.k), n);
        return ar_printf(nb, "(_n%d = %s, &(GxAny){(void *)&_n%d, NULL})", n, ax.c, n);
    }
}

/*---------------------------------------------------------------------------*/

/* May e be worked out twice: names, members and elements of arrays, no call */
static int i_twice(Ctx *ctx, const Expr *e)
{
    int i;
    switch (e->kind)
    {
    case EX_INT:
    case EX_NAME:
    case EX_WITHREF:
        return e->kind != EX_NAME || ((i_lookup(ctx, e->s, 0, 0) != NULL) && i_lookup(ctx, e->s, 0, 0)->kind != SY_PROC);
    case EX_MEMBER:
    case EX_UNARY:
    case EX_PAREN:
        return i_twice(ctx, e->a);
    case EX_BINARY:
        return i_twice(ctx, e->a) && i_twice(ctx, e->b);
    case EX_CALL:
        for (i = 0; i < e->args.n; ++i)
            if (!i_twice(ctx, e->args.p[i]))
                return 0;
        return i_twice(ctx, e->a);
    default:
        return 0;
    }
}

/* (A13 V6) A variable of another type for a ByRef Variant parameter: a Variant that has its value goes there (b), and
 * what the procedure leaves in it comes back to the variable after the call (back) */
static int i_asvariant(Ctx *ctx, Expr *a, X ax, Buf *b, Buf *back)
{
    X v = em_conv(ctx, ax, TY_VARIANT, a->line, a->col), t, w;
    if (!v.ok)
        return 0;
    t = em_vowned(ctx, "gx_vfromi(0, GXV_EMPTY)");
    if (v.tmp != NULL)
        buf_printf(b, "(%s, gx_vmove(&%s, &%s), &%s)", v.c, t.tmp, v.tmp, t.tmp);
    else
        buf_printf(b, "(%s, gx_vset(&%s, %s), &%s)", t.c, t.tmp, v.c, t.tmp);
    if (!i_twice(ctx, a) || (ax.ty.arr && (ax.sym == NULL || ax.sym->fixed)))
        return 1; /* (a fixed array keeps its own) */
    if (ax.ty.arr)
    {
        const char *m = em_atemp(ctx);
        buf_printf(back, ", %s = gx_v2a(%s, %s), gx_amove(&%s, &%s)", m, t.tmp, i_nbtype(ax.ty.k), ax.c, m);
        return 1;
    }
    if (ax.ty.k == TY_OBJECT)
    {
        w = em_objconv(ctx, em_value(TY_VARIANT, t.tmp), ax.ty, a->line, a->col);
        if (w.ok)
            buf_printf(back, ", gx_oset((GxObj **)&%s, (GxObj *)(%s))", ax.c, w.c);
        return w.ok;
    }
    w = em_conv(ctx, em_value(TY_VARIANT, t.tmp), ax.ty.k, a->line, a->col);
    if (!w.ok)
        return 0;
    if (ax.ty.k != TY_STRING)
        buf_printf(back, ", %s = %s", ax.c, w.c);
    else if (w.tmp != NULL)
        buf_printf(back, ", %s, gx_smove(&%s, &%s)", w.c, ax.c, w.tmp);
    else
        buf_printf(back, ", gx_sset(&%s, %s)", ax.c, w.c);
    return 1;
}

static X i_call(Ctx *ctx, Sym *ps, Vec *args, int line, int col, int want)
{
    Proc *p = ctx->callproc != NULL ? ctx->callproc : ps->proc;
    const char *me = ctx->callme;
    Buf b = {NULL, 0, 0}, back = {NULL, 0, 0};
    int i, nargs = args != NULL ? args->n : 0;
    X x;
    Vec named = {NULL, 0, 0};
    ctx->callproc = NULL;
    ctx->callme = NULL;
    for (i = 0; i < nargs && ((Expr *)args->p[i])->kind != EX_NAMED; ++i)
        ;
    if (i < nargs)
    {
        /* name:=value: each argument in its parameter's place, Optional ones left missing */
        int j, last = -1;
        for (j = 0; j < p->params.n; ++j)
            vec_push(ctx->nb, &named, j < i ? args->p[j] : NULL);
        for (; i < nargs; ++i)
        {
            Expr *a = args->p[i];
            if (a->kind != EX_NAMED)
            {
                em_err(ctx, a->line, a->col, "an argument by position after one by name");
                return em_bad();
            }
            for (j = 0; j < p->params.n && !gx_eq(((Param *)p->params.p[j])->name, a->s); ++j)
                ;
            if (j == p->params.n || ((Param *)p->params.p[j])->paramarray)
            {
                em_err(ctx, a->line, a->col, "'%s' has no parameter %s", p->name, a->s);
                return em_bad();
            }
            if (named.p[j] != NULL)
            {
                em_err(ctx, a->line, a->col, "the parameter %s is given twice", a->s);
                return em_bad();
            }
            named.p[j] = a->a;
            if (j > last)
                last = j;
        }
        for (j = 0; j <= last; ++j)
        {
            if (named.p[j] == NULL)
            {
                Expr *m = ar_alloc(ctx->nb, sizeof(Expr));
                m->kind = EX_MISSING;
                m->line = line;
                m->col = col;
                named.p[j] = m;
            }
        }
        named.n = last + 1;
        args = &named;
        nargs = named.n;
    }
    if (p->mod->is_class && me == NULL)
    {
        /* A member of the class, called in the class: on Me */
        if (ctx->mod == p->mod && ctx->proc != NULL)
            me = "Me";
        else
        {
            em_err(ctx, line, col, "'%s' is a member of %s: call it on an object", p->name, p->mod->name);
            return em_bad();
        }
    }
    if (want && !p->is_func)
    {
        em_err(ctx, line, col, "'%s' is a Sub: it has no value", p->name);
        return em_bad();
    }
    if (nargs > p->params.n && !(p->params.n > 0 && ((Param *)p->params.p[p->params.n - 1])->paramarray))
    {
        em_err(ctx, line, col, "'%s' takes %d arguments, not %d", p->name, p->params.n, nargs);
        return em_bad();
    }

    buf_printf(&b, "%s(", p->cname);
    if (me != NULL)
        buf_printf(&b, "%s%s", me, p->params.n > 0 ? ", " : "");
    for (i = 0; i < p->params.n; ++i)
    {
        Param *pm = p->params.p[i];
        Expr *a = i < nargs ? args->p[i] : NULL;
        X ax;
        if (i > 0)
            buf_add(&b, ", ");
        if (pm->paramarray)
        {
            /* The arguments left, as an array of Variants */
            Buf items = {NULL, 0, 0};
            const char *t;
            int k;
            for (k = i; k < nargs; ++k)
            {
                Expr *e = args->p[k];
                X v;
                if (e->kind == EX_MISSING)
                    v = em_value(TY_VARIANT, "gx_vmissing()");
                else
                    v = em_conv(ctx, em_ex(ctx, e), TY_VARIANT, e->line, e->col);
                if (!v.ok)
                {
                    buf_free(&items);
                    buf_free(&b);
                    return em_bad();
                }
                buf_printf(&items, "%s%s", k > i ? ", " : "", v.c);
            }
            t = em_atemp(ctx);
            if (nargs > i)
                buf_printf(&b, "(%s = gx_varray(%d, (const GxVar[]){%s}), &%s)", t, nargs - i, items.p, t);
            else
                buf_printf(&b, "(%s = gx_varray(0, NULL), &%s)", t, t);
            buf_free(&items);
            break;
        }
        if (a == NULL || a->kind == EX_MISSING)
        {
            if (pm->ty.k == TY_VARIANT && !pm->ty.arr && pm->optional && pm->def == NULL)
            {
                /* IsMissing tells */
                if (pm->byval)
                    buf_add(&b, "gx_vmissing()");
                else
                {
                    X m = em_vowned(ctx, "gx_vmissing()");
                    buf_printf(&b, "(%s, &%s)", m.c, m.tmp);
                }
                continue;
            }
            if (!pm->optional || pm->ty.k == TY_UDT || pm->ty.arr)
            {
                em_err(ctx, line, col, "'%s' is not optional", pm->name);
                buf_free(&b);
                return em_bad();
            }
            if (pm->def != NULL)
            {
                Ctx cc;
                X d;
                i_constctx(&cc, ctx->nb, p->mod);
                d = em_ex(&cc, pm->def);
                if (!d.ok || !d.isconst)
                {
                    if (d.ok)
                        em_err(&cc, pm->def->line, pm->def->col, "a default value must be a constant");
                    buf_free(&b);
                    return em_bad();
                }
                ax = em_conv(ctx, i_from_val(ctx, &d.cv), pm->ty.k, line, col);
            }
            else if (pm->ty.k == TY_STRING)
            {
                ax = em_str(ctx, "", 0);
            }
            else
            {
                ax = em_int(ctx, 0, pm->ty.k == TY_SINGLE || pm->ty.k == TY_DOUBLE ? TY_LONG : pm->ty.k);
                ax = em_conv(ctx, ax, pm->ty.k, line, col);
            }
            if (!pm->byval && !pm->ty.arr)
            {
                if (pm->ty.k == TY_STRING)
                {
                    const char *t = em_stemp(ctx);
                    buf_printf(&b, "(%s = gx_sref(%s), &%s)", t, ax.c, t);
                }
                else if (pm->ty.k == TY_VARIANT)
                {
                    buf_printf(&b, "(%s, &%s)", ax.c, ax.tmp != NULL ? ax.tmp : "_v0");
                }
                else
                {
                    int n = ++ctx->nnum;
                    buf_printf(&ctx->decls, "    %s%s _n%d;\n", i_vq(ctx), em_ctype(pm->ty.k), n);
                    buf_printf(&b, "(_n%d = %s, &_n%d)", n, ax.c, n);
                }
            }
            else
            {
                buf_add(&b, ax.c);
            }
            continue;
        }

        if (p->lib != NULL && (pm->ty.any || a->kind == EX_BYVAL))
        {
            /* As Any, or ByVal where a Declare takes an address */
            const char *c = i_dllarg(ctx, pm, a);
            if (c == NULL)
            {
                buf_free(&b);
                return em_bad();
            }
            buf_add(&b, c);
            continue;
        }
        if (a->kind == EX_BYVAL)
        {
            em_err(ctx, a->line, a->col, "ByVal in a call goes to a Declare's parameter");
            buf_free(&b);
            return em_bad();
        }
        ax = pm->ty.k == TY_OBJECT && !pm->ty.arr ? em_objectx(ctx, a) : em_ex(ctx, a);
        if (!ax.ok)
        {
            buf_free(&b);
            return em_bad();
        }
        if (pm->ty.arr)
        {
            if (!ax.ty.arr || !i_same_ty(ax.ty, pm->ty))
            {
                em_err(ctx, a->line, a->col, "'%s' takes an array of %s", pm->name, i_tyname(pm->ty.k));
                buf_free(&b);
                return em_bad();
            }
            if (ax.tmp != NULL)
                buf_printf(&b, "(%s, &%s)", ax.c, ax.tmp);
            else
                buf_printf(&b, "&%s", ax.c);
        }
        else if (pm->ty.k == TY_OBJECT)
        {
            X r;
            if (!pm->byval && ax.lv && i_same_ty(ax.ty, pm->ty))
            {
                buf_printf(&b, "&%s", ax.c);
                continue;
            }
            r = em_objconv(ctx, ax, pm->ty, a->line, a->col);
            if (!r.ok)
            {
                buf_free(&b);
                return em_bad();
            }
            if (pm->byval)
                buf_add(&b, r.c);
            else if (r.tmp != NULL)
                buf_printf(&b, "(%s, (%s *)&%s)", r.c, i_ct(pm->ty), r.tmp);
            else
            {
                /* an expression ByRef: a reference of its own */
                X t = em_oowned(ctx, ar_printf(ctx->nb, "gx_oref((GxObj *)(%s))", r.c), pm->ty);
                buf_printf(&b, "(%s, (%s *)&%s)", t.c, i_ct(pm->ty), t.tmp);
            }
        }
        else if (pm->byval)
        {
            ax = em_conv(ctx, ax, pm->ty.k, a->line, a->col);
            buf_add(&b, ax.c);
        }
        else if (ax.lv)
        {
            if (pm->ty.k == TY_VARIANT && p->lib == NULL && (ax.ty.k != TY_VARIANT || ax.ty.arr) && ax.ty.k != TY_UDT && ax.ty.fixlen == 0)
            {
                if (i_asvariant(ctx, a, ax, &b, &back))
                    continue;
                buf_free(&b);
                buf_free(&back);
                return em_bad();
            }
            if (!i_same_ty(ax.ty, pm->ty) || ax.ty.arr)
            {
                em_err(ctx, a->line, a->col, "ByRef argument type mismatch: '%s' is %s, the argument %s", pm->name, i_tyname(pm->ty.k),
                       ax.ty.arr ? "an array" : i_tyname(ax.ty.k));
                buf_free(&b);
                return em_bad();
            }
            buf_printf(&b, "&%s", ax.c);
        }
        else if (pm->ty.k == TY_UDT)
        {
            if (!i_same_ty(ax.ty, pm->ty) || ax.ty.arr)
            {
                em_err(ctx, a->line, a->col, "'%s' takes a %s", pm->name, pm->ty.udt->name);
                buf_free(&b);
                return em_bad();
            }
            if (ax.tmp != NULL)
            {
                buf_printf(&b, "(%s, &%s)", ax.c, ax.tmp);
            }
            else
            {
                const char *t = i_utemp(ctx, pm->ty.udt);
                buf_printf(&b, "(%s__copy(&%s, &(%s)), &%s)", pm->ty.udt->cname, t, ax.c, t);
            }
        }
        else
        {
            /* An expression ByRef: a copy the procedure may change */
            ax = em_conv(ctx, ax, pm->ty.k, a->line, a->col);
            if (!ax.ok)
            {
                buf_free(&b);
                return em_bad();
            }
            if (pm->ty.k == TY_STRING)
            {
                if (ax.tmp != NULL)
                {
                    buf_printf(&b, "(%s, &%s)", ax.c, ax.tmp);
                }
                else
                {
                    const char *t = em_stemp(ctx);
                    buf_printf(&b, "(%s = gx_sref(%s), &%s)", t, ax.c, t);
                }
            }
            else if (pm->ty.k == TY_VARIANT)
            {
                if (ax.tmp != NULL)
                {
                    buf_printf(&b, "(%s, &%s)", ax.c, ax.tmp);
                }
                else
                {
                    X c = em_vowned(ctx, "gx_vfromi(0, GXV_EMPTY)");
                    buf_printf(&b, "(%s, gx_vset(&%s, %s), &%s)", c.c, c.tmp, ax.c, c.tmp);
                }
            }
            else
            {
                int n = ++ctx->nnum;
                buf_printf(&ctx->decls, "    %s%s _n%d;\n", i_vq(ctx), em_ctype(pm->ty.k), n);
                buf_printf(&b, "(_n%d = %s, &_n%d)", n, ax.c, n);
            }
        }
    }
    buf_add(&b, ")");
    if (back.p != NULL)
    {
        const char *call = ar_printf(ctx->nb, "%s", b.p);
        buf_free(&b);
        if (p->ret.k == TY_NONE)
            buf_printf(&b, "(%s%s)", call, back.p);
        else
        {
            int n = ++ctx->nnum;
            buf_printf(&ctx->decls, "    %s %s_n%d;\n", p->ret.arr ? "GxArray *" : i_ct(p->ret), i_vq(ctx), n);
            buf_printf(&b, "(_n%d = %s%s, _n%d)", n, call, back.p, n);
        }
        buf_free(&back);
    }

    if (p->ret.arr)
    {
        const char *t = em_atemp(ctx);
        x = em_value(p->ret.k, ar_printf(ctx->nb, "(%s = %s)", t, b.p));
        x.ty.arr = 1;
        x.tmp = t;
    }
    else if (p->ret.k == TY_STRING)
    {
        x = em_owned(ctx, b.p);
    }
    else if (p->ret.k == TY_UDT)
    {
        const char *t = i_utemp(ctx, p->ret.udt);
        x = em_value(TY_UDT, ar_printf(ctx->nb, "(%s = %s)", t, b.p));
        x.ty = p->ret;
        x.tmp = t;
    }
    else if (p->ret.k == TY_VARIANT)
    {
        x = em_vowned(ctx, b.p);
    }
    else if (p->ret.k == TY_OBJECT)
    {
        x = em_oowned(ctx, b.p, p->ret);
    }
    else
    {
        x = em_value(p->ret.k, ar_printf(ctx->nb, "%s", b.p));
    }
    buf_free(&b);
    return x;
}

/*---------------------------------------------------------------------------*/

X em_call(Ctx *ctx, Sym *s, Proc *p, const char *me, Vec *args, int line, int col, int want)
{
    ctx->callproc = p;
    ctx->callme = me;
    return i_call(ctx, s, args, line, col, want);
}

/*---------------------------------------------------------------------------*/

static int i_is_self(Ctx *ctx, const char *name)
{
    return ctx->proc != NULL && ctx->proc->is_func && gx_eq(ctx->proc->name, name);
}

/*---------------------------------------------------------------------------*/

int em_self(Ctx *ctx, const char *name)
{
    return i_is_self(ctx, name);
}

/*---------------------------------------------------------------------------*/

static Sym *i_qualified(Ctx *ctx, Expr *e, int *err);

Sym *em_qualified(Ctx *ctx, Expr *e, int *err)
{
    return i_qualified(ctx, e, err);
}

/*---------------------------------------------------------------------------*/

Sym *em_lookup(Ctx *ctx, const char *name)
{
    return i_lookup(ctx, name, 0, 0);
}

/*---------------------------------------------------------------------------*/

/* Module.Name and Enum.Member; NULL for a member of a variable (*err when it was an error) */
static Sym *i_qualified(Ctx *ctx, Expr *e, int *err)
{
    Expr *q = e->a;
    Sym *m, *s;
    *err = 0;
    if (q->kind != EX_NAME)
        return NULL;
    m = i_lookup(ctx, q->s, 0, 0);
    if (m != NULL && m->kind == SY_ENUM)
    {
        Sym *mem = scope_find(m->mod->scope, e->s);
        if (mem != NULL && mem->kind == SY_ENUMMEM && mem->en == m->en)
            return mem;
        em_err(ctx, e->line, e->col, "'%s' is not in Enum %s", e->s, m->name);
        *err = 1;
        return NULL;
    }
    if (m != NULL && m->kind != SY_MODULE)
        return NULL;
    if (m == NULL)
        m = i_global(ctx, q->s, 0, 0, 1);
    if (m == NULL || m->kind != SY_MODULE || m->mod->is_form)
        return NULL;
    s = scope_find(m->mod->scope, e->s);
    if (s == NULL || (!s->pub && m->mod != ctx->mod))
    {
        em_err(ctx, e->line, e->col, "module %s has no public '%s'", m->mod->name, e->s);
        *err = 1;
        return NULL;
    }
    return s;
}

/*---------------------------------------------------------------------------*/

/* A name that nothing declares */
static Sym *i_implicit(Ctx *ctx, Expr *e)
{
    Sym *s;
    if (ctx->proc == NULL || ctx->mod->option_explicit)
    {
        if (ctx->mod->option_explicit)
            em_err(ctx, e->line, e->col, "variable not defined: '%s'", e->s);
        else
            em_err(ctx, e->line, e->col, "'%s' is not declared (Variant variables come in a later phase of gxBasic)", e->s);
        return NULL;
    }
    /* x$ = ... declares a String, as VB6 does; DefInt A-Z ... gives the type of the others */
    s = i_newsym(ctx, SY_VAR, e->s, e->line, e->col);
    s->ty.k = (uint8_t)i_suffix_type(e->suffix);
    if (e->suffix == 0 && ((e->s[0] | 0x20) >= 'a' && (e->s[0] | 0x20) <= 'z') && ctx->mod->deftype[(e->s[0] | 0x20) - 'a'] != 0)
        s->ty.k = ctx->mod->deftype[(e->s[0] | 0x20) - 'a'];
    s->storage = SV_LOCAL;
    s->cname = i_cname(ctx->nb, e->s);
    scope_add(ctx->locals, s);
    if (s->ty.k == TY_OBJECT)
    {
        buf_printf(&ctx->decls, "    %s %s%s = NULL;\n", i_ct(s->ty), i_vq(ctx), s->cname);
        buf_printf(&ctx->epilogue, "    gx_ofree((GxObj **)&%s);\n", s->cname);
        return s;
    }
    buf_printf(&ctx->decls, "    %s%s %s = %s;\n", i_vq(ctx), em_ctype(s->ty.k), s->cname, s->ty.k == TY_VARIANT ? "{0}" : "0");
    if (s->ty.k == TY_STRING)
        buf_printf(&ctx->epilogue, "    gx_sfree(&%s);\n", s->cname);
    if (s->ty.k == TY_VARIANT)
        buf_printf(&ctx->epilogue, "    gx_vfree(&%s);\n", s->cname);
    return s;
}

/*---------------------------------------------------------------------------*/

static X i_sym(Ctx *ctx, Sym *s, Expr *e)
{
    switch (s->kind)
    {
    case SY_VAR:
        if (e->suffix != 0 && i_suffix_type(e->suffix) != s->ty.k)
        {
            em_err(ctx, e->line, e->col, "the type character does not match '%s' (%s)", s->name, i_tyname(s->ty.k));
            return em_bad();
        }
        return i_var(ctx, s);
    case SY_CONST:
    case SY_ENUMMEM:
        return i_constval(ctx, s, e->line, e->col);
    case SY_PROC:
        if (s->pget != NULL || s->plet != NULL || s->pset != NULL)
        {
            if (s->pget == NULL)
            {
                em_err(ctx, e->line, e->col, "the property '%s' has no Get", s->name);
                return em_bad();
            }
            return em_call(ctx, s, s->pget, NULL, NULL, e->line, e->col, 1);
        }
        return i_call(ctx, s, NULL, e->line, e->col, 1);
    default:
        em_err(ctx, e->line, e->col, "'%s' is not a value", s->name);
        return em_bad();
    }
}

/*---------------------------------------------------------------------------*/

/* (A13 V3) Set Form1 = Nothing: the variable of the form's default instance, not the one it makes; 0 no form's name */
int em_formvar(Ctx *ctx, const char *name, X *x)
{
    Sym *s = i_lookup(ctx, name, 0, 0) != NULL ? NULL : i_global(ctx, name, 0, 0, 1);
    if (s == NULL || s->mod == NULL || !s->mod->is_form || s->mod->uc)
        return 0;
    *x = em_value(TY_OBJECT, ar_printf(ctx->nb, "%s__default", s->mod->name));
    x->ty.cls = s->mod;
    x->lv = 1;
    return 1;
}

/*---------------------------------------------------------------------------*/

/*
 * (A13 V3) In a form's code a name nothing declares that is one of the form's own members is Me's: Caption = "x",
 * Move 0, 0, x = ScaleWidth. It becomes Me.name; 1 when it was one. args: written with arguments -- Left(s, 2) is
 * the function then, as in VB6
 */
static const char *const i_FORM_OWN[] = {
    "ActiveControl", "AutoRedraw", "BackColor", "Caption", "Circle", "Cls", "Controls", "CurrentX", "CurrentY", "DrawMode", "DrawStyle",
    "DrawWidth", "Enabled", "FillColor", "FillStyle", "Font", "FontBold", "FontItalic", "FontName", "FontSize", "FontStrikethru",
    "FontUnderline", "ForeColor", "Height", "Hide", "hWnd", "Icon", "Image", "KeyPreview", "Left", "Line", "MDIChild", "MousePointer", "Move",
    "Name", "PaintPicture", "Picture", "Point", "PopupMenu", "PrintForm", "PSet", "Refresh", "Scale", "ScaleHeight", "ScaleLeft", "ScaleMode",
    "ScaleTop", "ScaleWidth", "ScaleX", "ScaleY", "SetFocus", "Show", "Tag", "TextHeight", "TextWidth", "Top", "Visible", "Width",
    "WindowState", "ZOrder", NULL};

/* (A13 V7) and an MDI form's */
static const char *const i_MDI_OWN[] = {"ActiveForm", "Arrange", "AutoShowChildren", NULL};

/* (A13 V7) a user control's (.ctl), beyond a form's; and a form's that it has not */
static const char *const i_UC_OWN[] = {"Ambient", "Extender", "Parent", "PropertyChanged", "Size", NULL};
static const char *const i_UC_NOT[] = {"Caption", "Hide", "Icon", "KeyPreview", "MDIChild", "PrintForm", "Show", "WindowState", NULL};

static int i_among(const char *const *list, const char *name)
{
    int i;
    for (i = 0; list[i] != NULL; ++i)
        if (gx_eq(list[i], name))
            return 1;
    return 0;
}

int em_ownname(const Module *mod, const char *name)
{
    if (mod->uc)
        return i_among(i_UC_OWN, name) || (i_among(i_FORM_OWN, name) && !i_among(i_UC_NOT, name));
    return i_among(i_FORM_OWN, name) || (mod->mdi == 2 && i_among(i_MDI_OWN, name));
}

const char *const *em_ucown(void)
{
    return i_UC_OWN;
}

const char *const *em_mdiown(void)
{
    return i_MDI_OWN;
}

const char *const *em_formown(void)
{
    return i_FORM_OWN;
}

int em_formself(Ctx *ctx, Expr *e, int args)
{
    Expr *me;
    if (e->kind != EX_NAME || e->suffix != 0 || ctx->mod == NULL || !ctx->mod->is_form || i_is_self(ctx, e->s) || (args && gx_eq(e->s, "Left")))
        return 0;
    if (!em_ownname(ctx->mod, e->s) || i_lookup(ctx, e->s, 0, 0) != NULL || i_global(ctx, e->s, 0, 0, 1) != NULL || i_lookup(ctx, "Me", 0, 0) == NULL)
        return 0;
    me = ar_alloc(ctx->nb, sizeof(Expr));
    me->kind = EX_NAME;
    me->s = "Me";
    me->line = e->line;
    me->col = e->col;
    e->kind = EX_MEMBER;
    e->a = me;
    return 1;
}

/*---------------------------------------------------------------------------*/

/* What something is asked of (a.b.c's a.b): a tab strip's Tabs, which alone is how many it has, is then its tabs */
X em_object(Ctx *ctx, Expr *e)
{
    int err;
    if (e->kind == EX_MEMBER && gx_eq(e->s, "Tabs") && i_qualified(ctx, e, &err) == NULL && !err)
    {
        X ob = em_ex(ctx, e->a);
        if (!ob.ok || ob.ty.arr || (ob.ty.k != TY_VARIANT && (ob.ty.k != TY_OBJECT || ob.ty.cls != NULL)))
            return em_ex(ctx, e);
        return em_objcall(ctx, ob, "_Tabs", NULL, 3, 1, e->line, e->col);
    }
    return em_objectx(ctx, e);
}

/* (A13 V6) An expression whose object is meant: a Recordset's rs!name is its value, but the Field itself in
 * rs!name.Size, Set f = rs!name, rs!name Is Nothing and for a parameter As Object */
X em_objectx(Ctx *ctx, Expr *e)
{
    const Expr *was = ctx->wanto;
    X x;
    ctx->wanto = e;
    while (ctx->wanto->kind == EX_PAREN)
        ctx->wanto = ctx->wanto->a;
    x = em_ex(ctx, e);
    ctx->wanto = was;
    return x;
}

/* gx_ocall's GX_OBJ when it is */
#define i_WANTO(e) (ctx->wanto == (e) ? 16 : 0)

/* The value of an object whose default member is Value: a Field, a Parameter; any other x is as it was */
X em_default(Ctx *ctx, X x)
{
    if (!x.ok || x.ty.k != TY_OBJECT || x.ty.arr || x.ty.cls != NULL || x.ty.tname == NULL || (!gx_eq(x.ty.tname, "Field") && !gx_eq(x.ty.tname, "Parameter")))
        return x;
    return em_vowned(ctx, ar_printf(ctx->nb, "gx_ocall((GxObj *)(%s), \"Value\", 2, 0, NULL)", x.c));
}

/*---------------------------------------------------------------------------*/

static X i_member(Ctx *ctx, Expr *e);

static X i_name(Ctx *ctx, Expr *e)
{
    Sym *s;
    int found = 0;
    X x;
    if (em_formself(ctx, e, 0))
        return i_member(ctx, e);
    s = i_lookup(ctx, e->s, e->line, e->col);
    if (s != NULL)
        return i_sym(ctx, s, e);
    if (e->suffix == 0 && ctx->mod != NULL && ctx->mod->uc && gx_eq(e->s, "UserControl") && i_lookup(ctx, "Me", 0, 0) != NULL)
        return em_value(TY_OBJECT, "gx_uc_self((GxForm *)Me)");     /* (A13 V7) what is its own, not its class's */
    s = i_global(ctx, e->s, 0, 0, 1);
    if (s != NULL && s->mod != NULL && s->mod->uc)
    {
        em_err(ctx, e->line, e->col, "'%s' is a user control's class: its controls on a form have names of their own", e->s);
        return em_bad();
    }
    if (s != NULL && s->mod != NULL && s->mod->is_form)
    {
        /* A form's name is its default instance, made when first used, as in VB6 */
        x = em_value(TY_OBJECT, ar_printf(ctx->nb, "((%s)gx_fauto((GxObj **)&%s__default, &%s__class))", s->mod->cptr, s->mod->name, s->mod->name));
        x.ty.cls = s->mod;
        return x;
    }
    x = em_builtin(ctx, e->s, e->suffix, NULL, e->line, e->col, &found);
    if (found)
        return x;
    s = i_implicit(ctx, e);
    return s != NULL ? i_var(ctx, s) : em_bad();
}

/*---------------------------------------------------------------------------*/

static int i_vbobj(Ctx *ctx, const Expr *e);

/* (A13 V4) Load cmd(3), Load Form2.cmd(3): the array itself is asked, the element is not there yet. 0: e is no
 * element of an object (a form, an array of forms) */
int em_loadctl(Ctx *ctx, Expr *e, X *x)
{
    X base;
    Expr *f;
    int err = 0;
    while (e->kind == EX_PAREN)
        e = e->a;
    f = e->a;
    if (e->kind != EX_CALL || e->args.n != 1)
        return 0;
    if (f->kind == EX_NAME)
    {
        Sym *s = i_lookup(ctx, f->s, 0, 0);
        if (s == NULL || s->kind != SY_VAR || s->ty.arr || s->ty.k != TY_OBJECT || s->ty.cls != NULL)
            return 0;
        base = em_ex(ctx, f);
    }
    else if (f->kind == EX_MEMBER && i_qualified(ctx, f, &err) == NULL && !err && !i_vbobj(ctx, f->a))
    {
        X ob = em_object(ctx, f->a);
        if (ob.ok && ob.ty.k == TY_OBJECT && ob.ty.cls != NULL)
        {
            Sym *m = scope_find(ob.ty.cls->scope, f->s);
            if (m == NULL || m->kind != SY_VAR || m->ty.arr || m->ty.k != TY_OBJECT || m->ty.cls != NULL)
                return 0;
        }
        else if (!ob.ok || ob.ty.arr || (ob.ty.k != TY_OBJECT && ob.ty.k != TY_VARIANT))
            return 0;
        base = em_objcall(ctx, ob, f->s, NULL, 3, 1, f->line, f->col);
    }
    else
        return 0;
    *x = base.ok ? em_objcall(ctx, base, "_Load", &e->args, 1, 0, e->line, e->col) : base;
    return 1;
}

/* (A13 V4) Controls.Add, Controls.Remove of a form whose class is known: the form's own _ControlsAdd and
 * _ControlsRemove, with no Controls object that an error would leave behind; f: what is called; NULL it is not */
static const char *i_controls(Ctx *ctx, Expr *f, X *form)
{
    const char *name = NULL;
    Expr *c;
    if (f->kind != EX_MEMBER)
        return NULL;
    if (gx_eq(f->s, "Add"))
        name = "_ControlsAdd";
    else if (gx_eq(f->s, "Remove"))
        name = "_ControlsRemove";
    c = f->a;
    if (name == NULL || (c->kind != EX_NAME && c->kind != EX_MEMBER) || !gx_eq(c->s, "Controls"))
        return NULL;
    em_formself(ctx, c, 0);
    if (c->kind != EX_MEMBER || (c->a->kind != EX_NAME && c->a->kind != EX_WITHREF))
        return NULL;
    *form = em_ex(ctx, c->a);
    if (!form->ok || form->ty.k != TY_OBJECT || form->ty.arr || form->ty.cls == NULL || !form->ty.cls->is_form || scope_find(form->ty.cls->scope, "Controls") != NULL)
        return NULL;
    return name;
}

static X i_callexpr(Ctx *ctx, Expr *e, int want)
{
    Expr *f = e->a;
    Sym *s = NULL;
    em_formself(ctx, f, 1);
    if (f->kind == EX_MEMBER && i_vbobj(ctx, f->a))
        return em_vbobj(ctx, f->a->s, f->s, &e->args, NULL, f->line, f->col);
    if (f->kind == EX_NAME)
    {
        int found = 0;
        X x;
        if (i_is_self(ctx, f->s))
            s = scope_find(ctx->mod->scope, f->s);
        else
            s = i_lookup(ctx, f->s, f->line, f->col);
        if (s == NULL)
        {
            x = em_builtin(ctx, f->s, f->suffix, &e->args, f->line, f->col, &found);
            if (found)
                return x;
            em_err(ctx, f->line, f->col, "'%s' is not defined", f->s);
            return em_bad();
        }
    }
    else if (f->kind == EX_MEMBER)
    {
        int err;
        X form;
        const char *own;
        s = i_qualified(ctx, f, &err);
        if (err)
            return em_bad();
        own = s == NULL ? i_controls(ctx, f, &form) : NULL;
        if (own != NULL)
            return em_objcall(ctx, form, own, &e->args, want ? 3 : 1, want, e->line, e->col);
        if (s == NULL && !(f->a->kind == EX_NAME && gx_eq(f->a->s, "Err") && i_lookup(ctx, "Err", 0, 0) == NULL))
        {
            X ob = em_object(ctx, f->a);
            if (ob.ok && (ob.ty.k == TY_OBJECT || ob.ty.k == TY_VARIANT) && !ob.ty.arr)
                return em_objcall(ctx, ob, f->s, &e->args, (want ? 3 : 1) | i_WANTO(e), want, e->line, e->col);
        }
    }

    if (s != NULL && s->kind == SY_PROC && (s->pget != NULL || s->plet != NULL || s->pset != NULL))
    {
        if (s->pget == NULL)
        {
            em_err(ctx, e->line, e->col, "the property '%s' has no Get", s->name);
            return em_bad();
        }
        if (em_isgiven(s->pget, &e->args, want))
            return em_ofgiven(ctx, em_call(ctx, s, s->pget, NULL, NULL, e->line, e->col, 1), &e->args, e->line, e->col);
        return em_call(ctx, s, s->pget, NULL, &e->args, e->line, e->col, want);
    }
    if (s != NULL && s->kind == SY_PROC && em_isgiven(s->proc, &e->args, want))
        return em_ofgiven(ctx, i_call(ctx, s, NULL, e->line, e->col, 1), &e->args, e->line, e->col);
    if (s != NULL && s->kind == SY_PROC)
        return i_call(ctx, s, &e->args, e->line, e->col, want);

    {
        X base = s != NULL ? i_sym(ctx, s, f) : em_ex(ctx, f);
        if (!base.ok)
            return base;
        if (base.ty.k == TY_VARIANT && !base.ty.arr)
            return i_vindex(ctx, base, &e->args, NULL, 0, e->line, e->col);
        if (base.ty.k == TY_OBJECT && !base.ty.arr)
            return em_objcall(ctx, base, "Item", &e->args, 3 | i_WANTO(e), want, e->line, e->col);
        if (!base.ty.arr)
        {
            em_err(ctx, e->line, e->col, "'%s' is not an array or a procedure", f->kind == EX_NAME ? f->s : "this");
            return em_bad();
        }
        return i_index(ctx, base, &e->args, e->line, e->col);
    }
}

/*---------------------------------------------------------------------------*/

/* p.x: a member of a user-defined type */
/* App, Clipboard or Screen, VB6's objects, unless the program has that name */
static int i_vbobj(Ctx *ctx, const Expr *e)
{
    return e->kind == EX_NAME && e->suffix == 0 && (gx_eq(e->s, "App") || gx_eq(e->s, "Clipboard") || gx_eq(e->s, "Screen")) && i_lookup(ctx, e->s, 0, 0) == NULL;
}

/*---------------------------------------------------------------------------*/

static X i_member(Ctx *ctx, Expr *e)
{
    X base;
    Udt *u;
    int i;
    if (e->a->kind == EX_NAME && gx_eq(e->a->s, "Err") && i_lookup(ctx, "Err", 0, 0) == NULL)
        return em_errobj(ctx, e->s, NULL, e->line, e->col);
    if (i_vbobj(ctx, e->a))
        return em_vbobj(ctx, e->a->s, e->s, NULL, NULL, e->line, e->col);
    base = em_object(ctx, e->a);
    if (!base.ok)
        return base;
    if ((base.ty.k == TY_OBJECT || base.ty.k == TY_VARIANT) && !base.ty.arr)
        return em_objcall(ctx, base, e->s, NULL, 3 | i_WANTO(e), 1, e->line, e->col);
    if (base.ty.k != TY_UDT || base.ty.arr || base.ty.udt == NULL)
    {
        em_err(ctx, e->line, e->col, "'.%s': %s has no members", e->s, i_tyname(base.ty.k));
        return em_bad();
    }
    u = base.ty.udt;
    for (i = 0; i < u->members.n; ++i)
    {
        Decl *d = u->members.p[i];
        if (gx_eq(d->name, e->s))
        {
            X x = em_value(d->ty.k, ar_printf(ctx->nb, "(%s).%s", base.c, i_cname(ctx->nb, d->name)));
            x.ty = d->ty;
            x.lv = base.lv;
            return x;
        }
    }
    em_err(ctx, e->line, e->col, "'%s' is not a member of %s", e->s, u->name);
    return em_bad();
}

/*---------------------------------------------------------------------------*/

static int i_fold_cmp(int op, int c)
{
    switch (op)
    {
    case TK_EQ:
        return c == 0;
    case TK_NE:
        return c != 0;
    case TK_LT:
        return c < 0;
    case TK_GT:
        return c > 0;
    case TK_LE:
        return c <= 0;
    default:
        return c >= 0;
    }
}

/*---------------------------------------------------------------------------*/

static const char *i_nbop(int op)
{
    switch (op)
    {
    case TK_PLUS:
        return "GXOP_ADD";
    case TK_MINUS:
        return "GXOP_SUB";
    case TK_STAR:
        return "GXOP_MUL";
    case TK_SLASH:
        return "GXOP_DIV";
    case TK_BSLASH:
        return "GXOP_IDIV";
    case KW_MOD:
        return "GXOP_MOD";
    case TK_CARET:
        return "GXOP_POW";
    case TK_AMP:
        return "GXOP_CAT";
    case KW_AND:
        return "GXOP_AND";
    case KW_OR:
        return "GXOP_OR";
    case KW_XOR:
        return "GXOP_XOR";
    case KW_EQV:
        return "GXOP_EQV";
    case KW_IMP:
        return "GXOP_IMP";
    case TK_EQ:
        return "GXOP_EQ";
    case TK_NE:
        return "GXOP_NE";
    case TK_LT:
        return "GXOP_LT";
    case TK_GT:
        return "GXOP_GT";
    case TK_LE:
        return "GXOP_LE";
    default:
        return "GXOP_GE";
    }
}

/*---------------------------------------------------------------------------*/

/* An operator with a Variant: the runtime's rules */
static X i_vbinop(Ctx *ctx, int op, X a, X b, int line, int col)
{
    a = em_conv(ctx, a, TY_VARIANT, line, col);
    b = em_conv(ctx, b, TY_VARIANT, line, col);
    if (!a.ok || !b.ok)
        return em_bad();
    if (op >= TK_EQ && op <= TK_GE)
        return em_value(TY_BOOLEAN, ar_printf(ctx->nb, "gx_vcmp(%s, %s, %s, %d)", i_nbop(op), a.c, b.c, ctx->mod->compare_text));
    return em_vowned(ctx, ar_printf(ctx->nb, "gx_vop(%s, %s, %s)", i_nbop(op), a.c, b.c));
}

/*---------------------------------------------------------------------------*/

static const char *i_cop(int op)
{
    switch (op)
    {
    case TK_EQ:
        return "==";
    case TK_NE:
        return "!=";
    case TK_LT:
        return "<";
    case TK_GT:
        return ">";
    case TK_LE:
        return "<=";
    default:
        return ">=";
    }
}

/*---------------------------------------------------------------------------*/

static X i_concat(Ctx *ctx, X a, X b, int line, int col)
{
    a = em_conv(ctx, a, TY_STRING, line, col);
    b = em_conv(ctx, b, TY_STRING, line, col);
    if (!a.ok || !b.ok)
        return em_bad();
    if (a.isconst && b.isconst)
    {
        char *s = ar_alloc(ctx->nb, (size_t)a.cv.slen + (size_t)b.cv.slen + 1);
        memcpy(s, a.cv.s, (size_t)a.cv.slen);
        memcpy(s + a.cv.slen, b.cv.s, (size_t)b.cv.slen);
        return em_str(ctx, s, a.cv.slen + b.cv.slen);
    }
    return em_owned(ctx, ar_printf(ctx->nb, "gx_cat(%s, %s)", a.c, b.c));
}

/*---------------------------------------------------------------------------*/

static X i_compare(Ctx *ctx, int op, X a, X b, int line, int col)
{
    int k;
    if ((a.ty.k == TY_VARIANT && !a.ty.arr) || (b.ty.k == TY_VARIANT && !b.ty.arr))
        return i_vbinop(ctx, op, a, b, line, col);
    if (a.ty.k == TY_STRING && b.ty.k == TY_STRING)
    {
        if (a.isconst && b.isconst)
        {
            int n = a.cv.slen < b.cv.slen ? a.cv.slen : b.cv.slen, c = 0;
            if (!ctx->mod->compare_text)
            {
                c = memcmp(a.cv.s, b.cv.s, (size_t)n);
                if (c == 0)
                    c = a.cv.slen - b.cv.slen;
                return em_int(ctx, i_fold_cmp(op, c) ? -1 : 0, TY_BOOLEAN);
            }
        }
        return em_value(TY_BOOLEAN, ar_printf(ctx->nb, "GX_B(gx_scmp(%s, %s, %d) %s 0)", a.c, b.c, ctx->mod->compare_text, i_cop(op)));
    }

    k = i_arith(a.ty.k, b.ty.k);
    a = em_conv(ctx, a, k, line, col);
    b = em_conv(ctx, b, k, line, col);
    if (!a.ok || !b.ok)
        return em_bad();
    if (a.isconst && b.isconst)
    {
        int c;
        if (em_integer(k))
            c = a.cv.i < b.cv.i ? -1 : (a.cv.i > b.cv.i ? 1 : 0);
        else
            c = a.cv.d < b.cv.d ? -1 : (a.cv.d > b.cv.d ? 1 : 0);
        return em_int(ctx, i_fold_cmp(op, c) ? -1 : 0, TY_BOOLEAN);
    }
    return em_value(TY_BOOLEAN, ar_printf(ctx->nb, "GX_B((%s) %s (%s))", a.c, i_cop(op), b.c));
}

/*---------------------------------------------------------------------------*/

/* + - * between constants */
static X i_fold_arith(Ctx *ctx, int op, int k, X a, X b, int line, int col)
{
    if (em_integer(k))
    {
        int64_t r;
        int over;
        if (op == TK_PLUS)
            over = __builtin_add_overflow(a.cv.i, b.cv.i, &r);
        else if (op == TK_MINUS)
            over = __builtin_sub_overflow(a.cv.i, b.cv.i, &r);
        else
            over = __builtin_mul_overflow(a.cv.i, b.cv.i, &r);
        if (over)
        {
            em_err(ctx, line, col, "overflow");
            return em_bad();
        }
        return em_conv(ctx, em_int(ctx, r, TY_LONGLONG), k, line, col);
    }
    else
    {
        double r = op == TK_PLUS ? a.cv.d + b.cv.d : (op == TK_MINUS ? a.cv.d - b.cv.d : a.cv.d * b.cv.d);
        if (!isfinite(r) || (k == TY_SINGLE && fabs(r) > 3.402823466e38))
        {
            em_err(ctx, line, col, "overflow");
            return em_bad();
        }
        return em_dbl(ctx, r, k);
    }
}

/*---------------------------------------------------------------------------*/

/* The object a value holds, for Is */
static const char *i_objptr(Ctx *ctx, X x, int line, int col)
{
    if (x.ty.k == TY_OBJECT && !x.ty.arr)
        return ar_printf(ctx->nb, "(GxObj *)(%s)", x.c);
    if (x.ty.k == TY_VARIANT && !x.ty.arr)
        return ar_printf(ctx->nb, "gx_vobj(%s)", x.c);
    em_err(ctx, line, col, "Is compares objects");
    return NULL;
}

/*---------------------------------------------------------------------------*/

static X i_binop(Ctx *ctx, int op, X a, X b, int line, int col)
{
    NBasic *nb = ctx->nb;
    int k;
    if (!a.ok || !b.ok)
        return em_bad();
    if (op == KW_IS)
    {
        const char *pa = i_objptr(ctx, a, line, col), *pb = i_objptr(ctx, b, line, col);
        if (pa == NULL || pb == NULL)
            return em_bad();
        return em_value(TY_BOOLEAN, ar_printf(nb, "GX_B(%s == %s)", pa, pb));
    }
    if (op == KW_LIKE)
    {
        /* s Like pattern: ? * # [abc] [!a-z], Option Compare Text ignores case */
        a = em_conv(ctx, a, TY_STRING, line, col);
        b = em_conv(ctx, b, TY_STRING, line, col);
        if (!a.ok || !b.ok)
            return em_bad();
        return em_value(TY_BOOLEAN, ar_printf(nb, "GX_B(gx_like(%s, %s, %d))", a.c, b.c, ctx->mod->compare_text));
    }
    if (a.ty.arr || b.ty.arr)
    {
        em_err(ctx, line, col, "an array where a value goes");
        return em_bad();
    }
    if (a.ty.k == TY_NONE || b.ty.k == TY_NONE)
    {
        em_err(ctx, line, col, "a Sub has no value");
        return em_bad();
    }

    if ((a.ty.k == TY_VARIANT && !a.ty.arr) || (b.ty.k == TY_VARIANT && !b.ty.arr))
        return i_vbinop(ctx, op, a, b, line, col);

    switch (op)
    {
    case TK_AMP:
        return i_concat(ctx, a, b, line, col);

    case TK_PLUS:
    case TK_MINUS:
    case TK_STAR:
        if (op == TK_PLUS && a.ty.k == TY_STRING && b.ty.k == TY_STRING)
            return i_concat(ctx, a, b, line, col);
        k = i_arith(a.ty.k, b.ty.k);
        if (k == TY_DATE)
        {
            /* Date - Date is days (Double); Date + days a Date */
            int both = a.ty.k == TY_DATE && b.ty.k == TY_DATE;
            a = em_conv(ctx, a, TY_DOUBLE, line, col);
            b = em_conv(ctx, b, TY_DOUBLE, line, col);
            if (!a.ok || !b.ok)
                return em_bad();
            if (op == TK_STAR || (op == TK_MINUS && both))
                return em_value(TY_DOUBLE, ar_printf(nb, "gx_fd((%s) %c (%s))", a.c, op == TK_STAR ? '*' : '-', b.c));
            return em_value(TY_DATE, ar_printf(nb, "gx_d2date((%s) %c (%s))", a.c, op == TK_PLUS ? '+' : '-', b.c));
        }
        if (k == TY_CURRENCY)
        {
            a = em_conv(ctx, a, TY_CURRENCY, line, col);
            b = em_conv(ctx, b, TY_CURRENCY, line, col);
            if (!a.ok || !b.ok)
                return em_bad();
            return em_value(k, ar_printf(nb, "%s(%s, %s)", op == TK_STAR ? "gx_curmul" : (op == TK_PLUS ? "gx_addll" : "gx_subll"), a.c, b.c));
        }
        a = em_conv(ctx, a, k, line, col);
        b = em_conv(ctx, b, k, line, col);
        if (!a.ok || !b.ok)
            return em_bad();
        if (a.isconst && b.isconst)
            return i_fold_arith(ctx, op, k, a, b, line, col);
        if (em_integer(k))
            return em_value(k, ar_printf(nb, "gx_%s%s(%s, %s)", op == TK_PLUS ? "add" : (op == TK_MINUS ? "sub" : "mul"), i_op(k), a.c, b.c));
        return em_value(k, ar_printf(nb, "gx_f%s((%s) %c (%s))", k == TY_SINGLE ? "f" : "d", a.c, op == TK_PLUS ? '+' : (op == TK_MINUS ? '-' : '*'), b.c));

    case TK_SLASH:
    {
        int ka = a.ty.k == TY_BOOLEAN ? TY_INTEGER : a.ty.k, kb = b.ty.k == TY_BOOLEAN ? TY_INTEGER : b.ty.k;
        int small = (ka == TY_SINGLE || ka == TY_BYTE || ka == TY_INTEGER) && (kb == TY_SINGLE || kb == TY_BYTE || kb == TY_INTEGER);
        k = small && (ka == TY_SINGLE || kb == TY_SINGLE) ? TY_SINGLE : TY_DOUBLE;
        a = em_conv(ctx, a, k, line, col);
        b = em_conv(ctx, b, k, line, col);
        if (!a.ok || !b.ok)
            return em_bad();
        if (a.isconst && b.isconst)
        {
            if (b.cv.d == 0)
            {
                em_err(ctx, line, col, "division by zero");
                return em_bad();
            }
            return em_dbl(ctx, a.cv.d / b.cv.d, k);
        }
        return em_value(k, ar_printf(nb, "gx_div%s(%s, %s)", k == TY_SINGLE ? "f" : "d", a.c, b.c));
    }

    case TK_BSLASH:
    case KW_MOD:
    {
        int ka = i_intk(a.ty.k), kb = i_intk(b.ty.k);
        k = i_rank(ka) >= i_rank(kb) ? ka : kb;
        a = em_conv(ctx, a, k, line, col);
        b = em_conv(ctx, b, k, line, col);
        if (!a.ok || !b.ok)
            return em_bad();
        if (a.isconst && b.isconst)
        {
            if (b.cv.i == 0)
            {
                em_err(ctx, line, col, "division by zero");
                return em_bad();
            }
            return em_conv(ctx, em_int(ctx, op == KW_MOD ? (b.cv.i == -1 ? 0 : a.cv.i % b.cv.i) : a.cv.i / b.cv.i, TY_LONGLONG), k, line, col);
        }
        if (k == TY_LONGLONG)
            return em_value(k, ar_printf(nb, "gx_%s(%s, %s)", op == KW_MOD ? "mod" : "idiv", a.c, b.c));
        return em_value(k, ar_printf(nb, "gx_ll2%s(gx_%s(%s, %s))", i_op(k), op == KW_MOD ? "mod" : "idiv", a.c, b.c));
    }

    case TK_CARET:
        a = em_conv(ctx, a, TY_DOUBLE, line, col);
        b = em_conv(ctx, b, TY_DOUBLE, line, col);
        if (!a.ok || !b.ok)
            return em_bad();
        if (a.isconst && b.isconst && !(a.cv.d < 0 && b.cv.d != floor(b.cv.d)) && !(a.cv.d == 0 && b.cv.d < 0))
        {
            double r = pow(a.cv.d, b.cv.d);
            if (isfinite(r))
                return em_dbl(ctx, r, TY_DOUBLE);
        }
        return em_value(TY_DOUBLE, ar_printf(nb, "gx_pow(%s, %s)", a.c, b.c));

    case TK_EQ:
    case TK_NE:
    case TK_LT:
    case TK_GT:
    case TK_LE:
    case TK_GE:
        return i_compare(ctx, op, a, b, line, col);

    case KW_AND:
    case KW_OR:
    case KW_XOR:
    case KW_EQV:
    case KW_IMP:
    {
        if (a.ty.k == TY_BOOLEAN && b.ty.k == TY_BOOLEAN)
        {
            k = TY_BOOLEAN;
        }
        else
        {
            int ka = i_intk(a.ty.k), kb = i_intk(b.ty.k);
            k = i_rank(ka) >= i_rank(kb) ? ka : kb;
        }
        a = em_conv(ctx, a, k, line, col);
        b = em_conv(ctx, b, k, line, col);
        if (!a.ok || !b.ok)
            return em_bad();
        if (a.isconst && b.isconst)
        {
            int64_t x = a.cv.i, y = b.cv.i, r;
            switch (op)
            {
            case KW_AND:
                r = x & y;
                break;
            case KW_OR:
                r = x | y;
                break;
            case KW_XOR:
                r = x ^ y;
                break;
            case KW_EQV:
                r = ~(x ^ y);
                break;
            default:
                r = ~x | y;
                break;
            }
            return em_int(ctx, i_wrap(r, k), k);
        }
        switch (op)
        {
        case KW_AND:
            return em_value(k, ar_printf(nb, "((%s)((%s) & (%s)))", em_ctype(k), a.c, b.c));
        case KW_OR:
            return em_value(k, ar_printf(nb, "((%s)((%s) | (%s)))", em_ctype(k), a.c, b.c));
        case KW_XOR:
            return em_value(k, ar_printf(nb, "((%s)((%s) ^ (%s)))", em_ctype(k), a.c, b.c));
        case KW_EQV:
            return em_value(k, ar_printf(nb, "((%s)~((%s) ^ (%s)))", em_ctype(k), a.c, b.c));
        default:
            return em_value(k, ar_printf(nb, "((%s)(~(%s) | (%s)))", em_ctype(k), a.c, b.c));
        }
    }

    default:
        em_err(ctx, line, col, "this operator comes in a later phase of gxBasic");
        return em_bad();
    }
}

/*---------------------------------------------------------------------------*/

static X i_unop(Ctx *ctx, int op, X a, int line, int col)
{
    int k;
    if (!a.ok)
        return a;
    if (a.ty.k == TY_VARIANT && !a.ty.arr)
        return em_vowned(ctx, ar_printf(ctx->nb, "%s(%s)", op == KW_NOT ? "gx_vnot" : "gx_vneg", a.c));
    if (a.ty.arr || a.ty.k == TY_NONE)
        return em_conv(ctx, a, TY_LONG, line, col);
    if (op == KW_NOT)
    {
        k = a.ty.k == TY_BOOLEAN ? TY_BOOLEAN : i_intk(a.ty.k);
        a = em_conv(ctx, a, k, line, col);
        if (!a.ok)
            return a;
        if (a.isconst)
            return em_int(ctx, i_wrap(~a.cv.i, k), k);
        return em_value(k, ar_printf(ctx->nb, "((%s)~(%s))", em_ctype(k), a.c));
    }

    /* Minus: of a Byte or Boolean is an Integer, of a String a Double */
    k = a.ty.k;
    if (k == TY_BYTE || k == TY_BOOLEAN)
        k = TY_INTEGER;
    else if (k == TY_STRING || k == TY_DATE)
        k = TY_DOUBLE;
    a = em_conv(ctx, a, k, line, col);
    if (!a.ok)
        return a;
    if (a.isconst)
    {
        if (em_integer(k))
            return i_fold_arith(ctx, TK_MINUS, k, em_int(ctx, 0, k), a, line, col);
        return em_dbl(ctx, -a.cv.d, k);
    }
    if (em_integer(k))
        return em_value(k, ar_printf(ctx->nb, "gx_sub%s(0, %s)", i_op(k), a.c));
    return em_value(k, ar_printf(ctx->nb, "(-(%s))", a.c));
}

/*---------------------------------------------------------------------------*/

/* The C head of AddressOf's function for p, in mod: names 1 with its parameters' names */
static const char *i_thunk_head(NBasic *nb, Module *mod, const Proc *p, int names)
{
    Buf b = {NULL, 0, 0};
    const char *r;
    int i;
    buf_printf(&b, "%s GX_STDCALL nbcb_%s_%s(", !p->is_func ? "void" : (p->ret.ptr ? "intptr_t" : i_ct(p->ret)), mod->name, p->cname);
    for (i = 0; i < p->params.n; ++i)
    {
        const Param *pm = p->params.p[i];
        const char *t = !pm->byval ? ar_printf(nb, "%s *", i_ct(pm->ty)) : (pm->ty.ptr ? "intptr_t " : ar_printf(nb, "%s ", i_ct(pm->ty)));
        buf_printf(&b, "%s%s", i > 0 ? ", " : "", t);
        if (names)
            buf_printf(&b, "a%d", i);
    }
    buf_add(&b, p->params.n == 0 ? "void)" : ")");
    r = ar_printf(nb, "%s", b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* AddressOf's functions of the module: each calls its procedure */
static void i_thunks(NBasic *nb, Module *mod, Buf *out)
{
    int i, j;
    for (i = 0; i < mod->thunks.n; ++i)
    {
        const Proc *p = mod->thunks.p[i];
        buf_printf(out, "\n/* AddressOf %s */\n%s\n{\n    ", p->name, i_thunk_head(nb, mod, p, 1));
        if (p->is_func)
            buf_printf(out, "return (%s)", p->ret.ptr ? "intptr_t" : i_ct(p->ret));
        buf_printf(out, "%s(", p->cname);
        for (j = 0; j < p->params.n; ++j)
        {
            const Param *pm = p->params.p[j];
            buf_printf(out, "%s%sa%d", j > 0 ? ", " : "", pm->byval && pm->ty.ptr ? "(int64_t)" : "", j);
        }
        buf_add(out, ");\n}\n");
    }
}

/*---------------------------------------------------------------------------*/

/*
 * AddressOf Proc: a stdcall function of the module that calls Proc, so a DLL
 * can call it back (EnumWindows, SetTimer, window procedures); its address is
 * a LongPtr. Proc is in a module (.bas), its parameters numbers or Types of numbers.
 */
static X i_addrof(Ctx *ctx, Expr *e)
{
    Sym *s = i_lookup(ctx, e->s, e->line, e->col);
    Proc *p;
    X x;
    int i;
    if (s == NULL)
        return em_bad();
    p = s->kind == SY_PROC ? s->proc : NULL;
    if (p == NULL || p->prop != 0 || p->lib != NULL || p->mod->is_class)
    {
        em_err(ctx, e->line, e->col, "AddressOf takes a Sub or Function of a module (.bas): not '%s'", e->s);
        return em_bad();
    }
    if (p->is_func && (p->ret.arr || !(em_numeric(p->ret.k) || p->ret.k == TY_BOOLEAN) || p->ret.k == TY_SINGLE || p->ret.k == TY_DOUBLE || p->ret.k == TY_CURRENCY ||
                       p->ret.k == TY_DATE))
    {
        em_err(ctx, e->line, e->col, "a procedure for AddressOf returns an integer, a LongPtr or a Boolean");
        return em_bad();
    }
    for (i = 0; i < p->params.n; ++i)
    {
        Param *pm = p->params.p[i];
        int num = em_numeric(pm->ty.k) || pm->ty.k == TY_BOOLEAN;
        if (pm->ty.arr || pm->optional || pm->paramarray || !(num || (pm->ty.k == TY_UDT && !pm->byval && i_dll_udt(pm->ty.udt))))
        {
            em_err(ctx, e->line, e->col, "a procedure for AddressOf takes numbers, Booleans and Types of numbers: not '%s'", pm->name);
            return em_bad();
        }
    }
    for (i = 0; i < ctx->mod->thunks.n && ctx->mod->thunks.p[i] != p; ++i)
        ;
    if (i == ctx->mod->thunks.n)
        vec_push(ctx->nb, &ctx->mod->thunks, p);
    buf_printf(&ctx->decls, "    extern %s;\n", i_thunk_head(ctx->nb, ctx->mod, p, 0));
    x = em_value(TY_LONGLONG, ar_printf(ctx->nb, "((int64_t)(intptr_t)&nbcb_%s_%s)", ctx->mod->name, p->cname));
    x.ty.ptr = 1;
    return x;
}

/*---------------------------------------------------------------------------*/

X em_ex(Ctx *ctx, Expr *e)
{
    switch (e->kind)
    {
    case EX_INT:
        return em_int(ctx, e->i, e->ty);
    case EX_FLOAT:
        if (e->ty == TY_CURRENCY)
            return em_value(TY_CURRENCY, ar_printf(ctx->nb, "INT64_C(%lld)", (long long)nearbyint(e->d * 10000.0)));
        return em_dbl(ctx, e->d, e->ty);
    case EX_STR:
        return em_str(ctx, e->s, e->slen);
    case EX_BOOL:
        return em_int(ctx, e->i, TY_BOOLEAN);
    case EX_PAREN:
    {
        X x = em_ex(ctx, e->a);
        x.lv = 0;
        return x;
    }
    case EX_NAME:
        return i_name(ctx, e);
    case EX_CALL:
        return i_callexpr(ctx, e, 1);
    case EX_MEMBER:
    {
        int err;
        Sym *s = i_qualified(ctx, e, &err);
        if (err)
            return em_bad();
        if (s == NULL)
            return i_member(ctx, e);
        return i_sym(ctx, s, e);
    }
    case EX_NEW:
    {
        Ty t;
        memset(&t, 0, sizeof(t));
        t.k = TY_UDT;
        t.tname = e->s;
        if (i_rtclass(e->s) != NULL && !i_ownclass(ctx, e->s))
        {
            if (i_rtgiven(e->s))
                return i_nonew(ctx, e->s, e->line, e->col);
            t.k = TY_OBJECT;
            return em_oowned(ctx, ar_printf(ctx->nb, "gx_onew(&%s)", i_rtclass(e->s)), t);
        }
        if (!i_resolve(ctx, &t, e->line, e->col, NULL))
            return em_bad();
        if (t.k != TY_OBJECT || t.cls == NULL)
        {
            em_err(ctx, e->line, e->col, "New makes objects of classes: '%s' is not one", e->s);
            return em_bad();
        }
        if (t.cls->uc)
        {
            em_err(ctx, e->line, e->col, "'%s' is a user control: it is made on a form, or by its Controls.Add", e->s);
            return em_bad();
        }
        return em_oowned(ctx, ar_printf(ctx->nb, "gx_onew(&%s__class)", t.cls->name), t);
    }
    case EX_NOTHING:
        return em_value(TY_OBJECT, "((GxObj *)NULL)");
    case EX_WITHREF:
        if (ctx->withs.n == 0)
        {
            em_err(ctx, e->line, e->col, "'.' outside a With");
            return em_bad();
        }
        return *(X *)ctx->withs.p[ctx->withs.n - 1];
    case EX_TYPEOF:
    {
        X a = em_objectx(ctx, e->a);
        const char *p;
        Ty t;
        if (!a.ok)
            return a;
        p = i_objptr(ctx, a, e->line, e->col);
        if (p == NULL)
            return em_bad();
        if (gx_eq(e->s, "Object"))
            return em_value(TY_BOOLEAN, ar_printf(ctx->nb, "GX_B(%s != NULL)", p));
        if (i_rtclass(e->s) != NULL && !i_ownclass(ctx, e->s))
            return em_value(TY_BOOLEAN, ar_printf(ctx->nb, "gx_typeof(%s, &%s)", p, i_rtclass(e->s)));
        memset(&t, 0, sizeof(t));
        t.k = TY_UDT;
        t.tname = e->s;
        if (!i_resolve(ctx, &t, e->line, e->col, NULL) || t.k != TY_OBJECT)
            return em_bad();
        if (t.cls == NULL)                  /* VB6's own: a TextBox, a Timer, a Form ... */
            return em_value(TY_BOOLEAN, ar_printf(ctx->nb, "gx_typeofs(%s, \"%s\")", p, e->s));
        return em_value(TY_BOOLEAN, ar_printf(ctx->nb, "gx_typeof(%s, &%s__class)", p, t.cls->name));
    }
    case EX_UNARY:
        return i_unop(ctx, e->op, em_default(ctx, em_ex(ctx, e->a)), e->line, e->col);
    case EX_BINARY:
    {
        X a = e->op == KW_IS ? em_objectx(ctx, e->a) : em_default(ctx, em_ex(ctx, e->a));
        X b = e->op == KW_IS ? em_objectx(ctx, e->b) : em_default(ctx, em_ex(ctx, e->b));
        return i_binop(ctx, e->op, a, b, e->line, e->col);
    }
    case EX_BYVAL:
    {
        /* ByVal where the value is passed anyway (a built-in function's argument) */
        X x = em_ex(ctx, e->a);
        x.lv = 0;
        return x;
    }
    case EX_NAMED:
        em_err(ctx, e->line, e->col, "%s:= names a parameter of a procedure of the program", e->s);
        return em_bad();
    case EX_ADDROF:
        return i_addrof(ctx, e);
    case EX_MISSING:
    default:
        em_err(ctx, e->line, e->col, "an argument is missing");
        return em_bad();
    }
}

/*---------------------------------------------------------------------------*/

/* Enum members count on from the one before */
static void i_enum_values(Ctx *ctx, EnumDef *en)
{
    Ctx cc;
    int64_t next = 0;
    int i;
    i_constctx(&cc, ctx->nb, ctx->mod);
    for (i = 0; i < en->members.n; ++i)
    {
        Decl *d = en->members.p[i];
        Sym *s = scope_find(cc.mod->scope, d->name);
        while (s != NULL && !(s->kind == SY_ENUMMEM && s->decl == d))
            s = scope_next(s, d->name);
        if (s == NULL)
            continue;
        s->state = 1;
        if (d->init != NULL)
        {
            X x = em_ex(&cc, d->init);
            if (x.ok && !x.isconst)
                em_err(&cc, d->line, d->col, "an Enum value must be a constant");
            x = em_conv(&cc, x, TY_LONG, d->line, d->col);
            if (x.ok && x.isconst)
                next = x.cv.i;
        }
        s->cv.k = TY_LONG;
        s->cv.i = next;
        s->cv.d = (double)next;
        s->state = 2;
        next++;
    }
}

/*---------------------------------------------------------------------------*/

static X i_constval(Ctx *ctx, Sym *s, int line, int col)
{
    if (s->state == 1)
    {
        em_err(ctx, line, col, "'%s' is defined by itself", s->name);
        return em_bad();
    }
    if (s->state == 0)
    {
        if (s->kind == SY_ENUMMEM)
        {
            Ctx cc;
            i_constctx(&cc, ctx->nb, s->mod);
            i_enum_values(&cc, s->en);
        }
        else
        {
            Ctx cc;
            X x;
            Decl *d = s->decl;
            i_constctx(&cc, ctx->nb, s->mod);
            cc.locals = s->storage == SV_LOCAL ? ctx->locals : NULL;
            s->state = 1;
            x = em_ex(&cc, d->init);
            if (x.ok && !x.isconst)
            {
                em_err(&cc, d->line, d->col, "'%s' needs a constant value", d->name);
                x = em_bad();
            }
            if (x.ok && (d->has_as || d->suffix != 0))
            {
                if (i_type_ok(&cc, d->ty.k, d->line, d->col, NULL))
                    x = em_conv(&cc, x, d->ty.k, d->line, d->col);
                else
                    x = em_bad();
            }
            s->state = 2;
            if (!x.ok)
                return em_bad();
            s->cv = x.cv;
            s->ty.k = x.ty.k;
        }
    }
    if (s->state != 2)
        return em_bad();
    return i_from_val(ctx, &s->cv);
}

/*===========================================================================*/
/* Statements                                                                */
/*===========================================================================*/

typedef struct _loop_t Loop;
struct _loop_t
{
    int kind; /* KW_FOR or KW_DO */
    int label;
};

/*---------------------------------------------------------------------------*/

static void i_line(Ctx *ctx, int line)
{
    buf_printf(&ctx->body, "#line %d \"%s\"\n", line, ctx->mod->file);
    ctx->line = line;
    ctx->fresh = 1;
}

/*---------------------------------------------------------------------------*/

/* What out has from from on, each C line after a #line of line: all of it on that BASIC line */
static void i_relines(Buf *out, size_t from, int line, const char *file)
{
    char *text = malloc(out->len - from + 1), *c, *end;
    memcpy(text, out->p + from, out->len - from);
    text[out->len - from] = '\0';
    out->len = from;
    out->p[from] = '\0';
    for (c = text; *c != '\0'; c = end)
    {
        end = strchr(c, '\n');
        end = end != NULL ? end + 1 : c + strlen(c);
        if (*c != '#')
            buf_printf(out, "#line %d \"%s\"\n", line, file);
        buf_addn(out, c, (size_t)(end - c));
    }
    free(text);
}

/*---------------------------------------------------------------------------*/

static void i_out(Ctx *ctx, const char *fmt, ...)
{
    char small[1024];
    va_list ap;
    int i, n;
    /* Every C line of a statement on its BASIC line: the debugger stops there, not on the next ones */
    if (ctx->line > 0 && !ctx->fresh)
        buf_printf(&ctx->body, "#line %d \"%s\"\n", ctx->line, ctx->mod->file);
    ctx->fresh = 0;
    for (i = 0; i < ctx->indent + 1; ++i)
        buf_add(&ctx->body, "    ");
    va_start(ap, fmt);
    n = vsnprintf(small, sizeof(small), fmt, ap);
    va_end(ap);
    if (n < (int)sizeof(small))
    {
        gx_order(&ctx->body, small, &ctx->norder);
    }
    else
    {
        char *big = malloc((size_t)n + 1);
        va_start(ap, fmt);
        vsnprintf(big, (size_t)n + 1, fmt, ap);
        va_end(ap);
        gx_order(&ctx->body, big, &ctx->norder);
        free(big);
    }
    buf_add(&ctx->body, "\n");
}

/*---------------------------------------------------------------------------*/

static const char *i_indent(const Ctx *ctx)
{
    static const char *spaces = "                                                                ";
    int n = (ctx->indent + 1) * 4;
    return spaces + (n < 64 ? 64 - n : 0);
}

/*---------------------------------------------------------------------------*/

/* The temporaries of a statement go when it ends */
static void i_release(Ctx *ctx)
{
    int i;
    for (i = 1; i <= ctx->ts; ++i)
        i_out(ctx, "gx_sfree(&_t%d);", i);
    for (i = 1; i <= ctx->ta; ++i)
        i_out(ctx, "gx_afree(&_a%d);", i);
    for (i = 0; i + 1 < ctx->utemps.n; i += 2)
        i_out(ctx, "%s__free(&%s);", ((Udt *)ctx->utemps.p[i])->cname, (const char *)ctx->utemps.p[i + 1]);
    for (i = 1; i <= ctx->tv; ++i)
        i_out(ctx, "gx_vfree(&_v%d);", i);
    for (i = 1; i <= ctx->to; ++i)
        i_out(ctx, "gx_ofree(&_o%d);", i);
    ctx->ts = 0;
    ctx->ta = 0;
    ctx->tv = 0;
    ctx->to = 0;
    ctx->utemps.n = 0;
}

/*---------------------------------------------------------------------------*/

/* A condition, its temporaries released before what depends on it */
static const char *i_condition(Ctx *ctx, Expr *e)
{
    X x = em_ex(ctx, e);
    const char *c = i_cond(ctx, x, e->line, e->col);
    if (ctx->ts == 0 && ctx->ta == 0 && ctx->utemps.n == 0 && ctx->tv == 0 && ctx->to == 0)
        return c;
    ctx->need_b = 1;
    i_out(ctx, "_b = %s;", c);
    i_release(ctx);
    return "_b";
}

/*---------------------------------------------------------------------------*/

static void i_block(Ctx *ctx, Vec *body);

/*---------------------------------------------------------------------------*/

static void i_assign_to(Ctx *ctx, X lhs, X rhs, int line, int col)
{
    if (!lhs.ok || !rhs.ok)
        return;
    rhs = em_default(ctx, rhs);
    if (em_default(ctx, lhs).ty.k != lhs.ty.k)
    {
        /* f = 5, f a Field: its Value */
        rhs = em_conv(ctx, rhs, TY_VARIANT, line, col);
        if (rhs.ok)
            i_out(ctx, "gx_ocall((GxObj *)(%s), \"Value\", 4, 1, (GxVar[]){%s});", lhs.c, rhs.c);
        return;
    }
    if ((lhs.ty.k == TY_OBJECT && !lhs.ty.arr) || (rhs.ty.k == TY_OBJECT && !rhs.ty.arr && lhs.ty.k == TY_VARIANT))
    {
        em_err(ctx, line, col, "objects are assigned with Set");
        return;
    }
    if (lhs.ty.arr)
    {
        if (lhs.sym != NULL && lhs.sym->fixed)
        {
            em_err(ctx, line, col, "can't assign to the fixed array '%s'", lhs.sym->name);
            return;
        }
        if (rhs.ty.k == TY_VARIANT && !rhs.ty.arr && lhs.ty.k != TY_UDT)
        {
            /* the array a Variant holds, if its elements are these */
            const char *t = em_atemp(ctx);
            i_out(ctx, "%s = gx_v2a(%s, %s);", t, rhs.c, i_nbtype(lhs.ty.k));
            i_out(ctx, "gx_amove(&%s, &%s);", lhs.c, t);
            return;
        }
        if (!rhs.ty.arr || !i_same_ty(rhs.ty, lhs.ty))
        {
            em_err(ctx, line, col, "an array of %s goes there", lhs.ty.k == TY_UDT ? lhs.ty.udt->name : i_tyname(lhs.ty.k));
            return;
        }
        if (rhs.tmp != NULL)
        {
            i_out(ctx, "%s;", rhs.c);
            i_out(ctx, "gx_amove(&%s, &%s);", lhs.c, rhs.tmp);
        }
        else
            i_out(ctx, "gx_acopy(&%s, %s);", lhs.c, rhs.c);
        return;
    }

    if (lhs.ty.k == TY_UDT)
    {
        /* A Type is copied, what it holds too */
        if (!i_same_ty(rhs.ty, lhs.ty) || rhs.ty.arr)
        {
            em_err(ctx, line, col, "type mismatch: a %s goes there", lhs.ty.udt->name);
            return;
        }
        if (rhs.tmp != NULL)
        {
            i_out(ctx, "%s;", rhs.c);
            i_out(ctx, "%s__copy(&%s, &%s);", lhs.ty.udt->cname, lhs.c, rhs.tmp);
        }
        else
        {
            i_out(ctx, "%s__copy(&%s, &%s);", lhs.ty.udt->cname, lhs.c, rhs.c);
        }
        return;
    }

    rhs = em_conv(ctx, rhs, lhs.ty.k, line, col);
    if (!rhs.ok)
        return;
    if (lhs.ty.k == TY_VARIANT)
    {
        if (rhs.tmp != NULL)
        {
            i_out(ctx, "%s;", rhs.c);
            i_out(ctx, "gx_vmove(&%s, &%s);", lhs.c, rhs.tmp);
        }
        else
        {
            i_out(ctx, "gx_vset(&%s, %s);", lhs.c, rhs.c);
        }
        return;
    }
    if (lhs.ty.k == TY_STRING)
    {
        if (rhs.tmp != NULL)
        {
            i_out(ctx, "%s;", rhs.c);
            i_out(ctx, "gx_smove(&%s, &%s);", lhs.c, rhs.tmp);
        }
        else
            i_out(ctx, "gx_sset(&%s, %s);", lhs.c, rhs.c);
        /* String * n: cut or filled with spaces */
        if (lhs.ty.fixlen > 0)
            i_out(ctx, "gx_sfixed(&%s, %d);", lhs.c, lhs.ty.fixlen);
    }
    else
    {
        i_out(ctx, "%s = %s;", lhs.c, rhs.c);
    }
}

/*---------------------------------------------------------------------------*/

void em_assign(Ctx *ctx, X lhs, X rhs, int line, int col)
{
    i_assign_to(ctx, lhs, rhs, line, col);
}

/*---------------------------------------------------------------------------*/

/* Mid$(s, start[, n]) = text */
static void i_midstmt(Ctx *ctx, Expr *e, Expr *rhs)
{
    X s, st, n, r;
    if (e->args.n < 2 || e->args.n > 3)
    {
        em_err(ctx, e->line, e->col, "Mid takes 2 or 3 arguments");
        return;
    }
    s = em_ex(ctx, e->args.p[0]);
    if (!s.ok)
        return;
    if (!s.lv || s.ty.k != TY_STRING || s.ty.arr)
    {
        em_err(ctx, e->line, e->col, "the Mid statement changes a String variable");
        return;
    }
    st = em_conv(ctx, em_ex(ctx, e->args.p[1]), TY_LONG, e->line, e->col);
    n = e->args.n == 3 && ((Expr *)e->args.p[2])->kind != EX_MISSING ? em_conv(ctx, em_ex(ctx, e->args.p[2]), TY_LONG, e->line, e->col) : em_int(ctx, -1, TY_LONG);
    r = em_conv(ctx, em_ex(ctx, rhs), TY_STRING, rhs->line, rhs->col);
    if (st.ok && n.ok && r.ok)
        i_out(ctx, "gx_midset(&%s, %s, %s, %s);", s.c, st.c, n.c, r.c);
}

/*---------------------------------------------------------------------------*/

static X i_lvalue(Ctx *ctx, Expr *e)
{
    X x;
    if (e->kind == EX_NAME && i_is_self(ctx, e->s))
    {
        Sym *ret = scope_find(ctx->locals, e->s);
        return i_var(ctx, ret);
    }
    x = em_ex(ctx, e);
    if (x.ok && !x.lv)
    {
        em_err(ctx, e->line, e->col, "can't assign to this");
        return em_bad();
    }
    return x;
}

/*---------------------------------------------------------------------------*/

/* Constant bounds of a Dim: "lo, hi, lo, hi" */
static const char *i_fixed_bounds(Ctx *ctx, Decl *d)
{
    Buf b = {NULL, 0, 0};
    const char *r;
    int i;
    for (i = 0; i < d->ndims; ++i)
    {
        X lo, hi;
        if (d->bounds[i].lo != NULL)
            lo = em_conv(ctx, em_ex(ctx, d->bounds[i].lo), TY_LONG, d->line, d->col);
        else
            lo = em_int(ctx, ctx->mod->option_base, TY_LONG);
        hi = em_conv(ctx, em_ex(ctx, d->bounds[i].hi), TY_LONG, d->line, d->col);
        if (!lo.ok || !hi.ok)
        {
            buf_free(&b);
            return NULL;
        }
        if (!lo.isconst || !hi.isconst)
        {
            em_err(ctx, d->line, d->col, "Dim takes constant bounds: ReDim a dynamic array for others");
            buf_free(&b);
            return NULL;
        }
        if (hi.cv.i < lo.cv.i)
        {
            em_err(ctx, d->line, d->col, "subscript out of range");
            buf_free(&b);
            return NULL;
        }
        buf_printf(&b, "%s%lld, %lld", i > 0 ? ", " : "", (long long)lo.cv.i, (long long)hi.cv.i);
    }
    r = ar_printf(ctx->nb, "%s", b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* gx_adim(...) of a fixed array */
static const char *i_adim(Ctx *ctx, const char *var, Decl *d)
{
    const char *bounds = i_fixed_bounds(ctx, d);
    if (bounds == NULL)
        return NULL;
    return ar_printf(ctx->nb, "gx_adim(&%s, %s, sizeof(%s), %s, %d, (const int32_t[]){%s});", var, i_nbtype(d->ty.k), i_ct(d->ty), i_ops(ctx->nb, d->ty), d->ndims, bounds);
}

/*---------------------------------------------------------------------------*/

static void i_local_decl(Ctx *ctx, Decl *d, int is_static)
{
    Sym *s;
    const char *st = is_static || ctx->proc->is_static ? "static " : "";
    const char *vq = ctx->volatile_ && !*st ? "volatile " : "";
    if (scope_find(ctx->locals, d->name) != NULL)
    {
        em_err(ctx, d->line, d->col, "'%s' is declared twice", d->name);
        return;
    }
    if (!i_resolve(ctx, &d->ty, d->line, d->col, d->name))
        return;
    if (d->withevents)
        em_err(ctx, d->line, d->col, "WithEvents goes at the top of a module, not in a procedure");
    s = i_newsym(ctx, SY_VAR, d->name, d->line, d->col);
    s->ty = d->ty;
    s->decl = d;
    s->storage = *st ? SV_STATIC : SV_LOCAL;
    s->cname = i_cname(ctx->nb, d->name);
    s->ndims = d->ndims > 0 ? d->ndims : -1;
    scope_add(ctx->locals, s);

    if (d->ty.arr)
    {
        buf_printf(&ctx->decls, "    %sGxArray *%s%s = NULL;\n", st, vq, s->cname);
        if (d->ndims > 0)
        {
            const char *dim = i_adim(ctx, s->cname, d);
            if (dim == NULL)
                return;
            s->fixed = 1;
            buf_printf(&ctx->prologue, "    %s%s\n", *st ? ar_printf(ctx->nb, "if (%s == NULL) ", s->cname) : "", dim);
        }
        if (!*st)
            buf_printf(&ctx->epilogue, "    gx_afree(&%s);\n", s->cname);
    }
    else if (d->ty.k == TY_OBJECT)
    {
        buf_printf(&ctx->decls, "    %s%s %s%s = NULL;\n", st, i_ct(d->ty), vq, s->cname);
        if (!*st)
            buf_printf(&ctx->epilogue, "    gx_ofree((GxObj **)&%s);\n", s->cname);
        if (d->isnew)
        {
            if (!i_newable(d->ty))
                em_err(ctx, d->line, d->col, "As New takes a class");
            s->autonew = 1;
        }
    }
    else if (d->ty.k == TY_UDT)
    {
        Udt *u = d->ty.udt;
        buf_printf(&ctx->decls, "    %s%s%s %s = {0};\n", st, vq, u->cname, s->cname);
        if (u->has_init && *st)
            buf_printf(&ctx->prologue, "    {\n        static int _ready;\n        if (!_ready)\n            %s__init(&%s), _ready = 1;\n    }\n", u->cname, s->cname);
        else if (u->has_init)
            buf_printf(&ctx->prologue, "    %s__init(&%s);\n", u->cname, s->cname);
        if (!*st)
            buf_printf(&ctx->epilogue, "    %s__free(&%s);\n", u->cname, s->cname);
    }
    else
    {
        buf_printf(&ctx->decls, "    %s%s%s %s = %s;\n", st, vq, em_ctype(d->ty.k), s->cname, d->ty.k == TY_VARIANT ? "{0}" : "0");
        if (d->ty.k == TY_STRING && d->ty.fixlen > 0)
            buf_printf(&ctx->prologue, "    %sgx_sfixinit(&%s, %d);\n", *st ? ar_printf(ctx->nb, "if (%s == NULL) ", s->cname) : "", s->cname, d->ty.fixlen);
        if (d->ty.k == TY_STRING && !*st)
            buf_printf(&ctx->epilogue, "    gx_sfree(&%s);\n", s->cname);
        if (d->ty.k == TY_VARIANT && !*st)
            buf_printf(&ctx->epilogue, "    gx_vfree(&%s);\n", s->cname);
    }
}

/*---------------------------------------------------------------------------*/

static void i_local_const(Ctx *ctx, Decl *d)
{
    Sym *s;
    if (scope_find(ctx->locals, d->name) != NULL)
    {
        em_err(ctx, d->line, d->col, "'%s' is declared twice", d->name);
        return;
    }
    s = i_newsym(ctx, SY_CONST, d->name, d->line, d->col);
    s->decl = d;
    s->storage = SV_LOCAL;
    /* Worked out now: it may use the constants before it */
    i_constval(ctx, s, d->line, d->col);
    scope_add(ctx->locals, s);
}

/*---------------------------------------------------------------------------*/

static void i_redim(Ctx *ctx, Stmt *st)
{
    int i, j;
    for (i = 0; i < st->decls.n; ++i)
    {
        Decl *d = st->decls.p[i];
        Sym *s;
        Buf b = {NULL, 0, 0};
        X arr;
        if (d->ndims <= 0)
            continue;
        if (d->target != NULL)
        {
            /* ReDim x.a(...): a dynamic array of a Type's or an object's */
            arr = em_ex(ctx, d->target);
            if (!arr.ok)
                continue;
            if (!arr.lv || !arr.ty.arr)
            {
                em_err(ctx, d->line, d->col, "'%s' is not an array to ReDim", d->name);
                continue;
            }
            for (j = 0; j < d->ndims; ++j)
            {
                X lo = d->bounds[j].lo != NULL ? em_conv(ctx, em_ex(ctx, d->bounds[j].lo), TY_LONG, d->line, d->col) : em_int(ctx, ctx->mod->option_base, TY_LONG);
                X hi = em_conv(ctx, em_ex(ctx, d->bounds[j].hi), TY_LONG, d->line, d->col);
                buf_printf(&b, "%s%s, %s", j > 0 ? ", " : "", lo.c, hi.c);
            }
            i_out(ctx, "gx_redim(&%s, %s, sizeof(%s), %s, %d, %d, (const int32_t[]){%s});", arr.c, i_nbtype(arr.ty.k), i_ct(arr.ty), i_ops(ctx->nb, arr.ty), st->flag,
                  d->ndims, b.p);
            buf_free(&b);
            continue;
        }
        s = i_lookup(ctx, d->name, d->line, d->col);
        if (s == NULL)
        {
            /* ReDim declares a dynamic array */
            Decl *nd = ar_alloc(ctx->nb, sizeof(Decl));
            *nd = *d;
            nd->ndims = 0;
            i_local_decl(ctx, nd, 0);
            s = scope_find(ctx->locals, d->name);
            if (s == NULL)
                continue;
        }
        if (s->kind != SY_VAR || !s->ty.arr)
        {
            em_err(ctx, d->line, d->col, "'%s' is not an array", d->name);
            continue;
        }
        if (s->fixed)
        {
            em_err(ctx, d->line, d->col, "'%s' is a fixed array: declare it with () to ReDim it", d->name);
            continue;
        }
        if ((d->has_as || d->suffix) && (!i_resolve(ctx, &d->ty, d->line, d->col, d->name) || !i_same_ty(d->ty, s->ty)))
        {
            em_err(ctx, d->line, d->col, "'%s' is an array of %s", d->name, s->ty.k == TY_UDT ? s->ty.udt->name : i_tyname(s->ty.k));
            continue;
        }
        arr = i_var(ctx, s);
        for (j = 0; j < d->ndims; ++j)
        {
            X lo = d->bounds[j].lo != NULL ? em_conv(ctx, em_ex(ctx, d->bounds[j].lo), TY_LONG, d->line, d->col) : em_int(ctx, ctx->mod->option_base, TY_LONG);
            X hi = em_conv(ctx, em_ex(ctx, d->bounds[j].hi), TY_LONG, d->line, d->col);
            buf_printf(&b, "%s%s, %s", j > 0 ? ", " : "", lo.c, hi.c);
        }
        i_out(ctx, "gx_redim(&%s, %s, sizeof(%s), %s, %d, %d, (const int32_t[]){%s});", arr.c, i_nbtype(s->ty.k), i_ct(s->ty), i_ops(ctx->nb, s->ty), st->flag,
              d->ndims, b.p);
        buf_free(&b);
    }
}

/*---------------------------------------------------------------------------*/

void em_out(Ctx *ctx, const char *fmt, ...)
{
    char text[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    i_out(ctx, "%s", text);
}

/*---------------------------------------------------------------------------*/

/* Debug.Print (channel 0, the console), Print #n and obj.Print (channel -1, then to obj) */
static void i_print(Ctx *ctx, Stmt *st)
{
    const char *ch = "0", *obj = NULL;
    int i, nl = 1;
    if (st->d != NULL)
    {
        Ty t;
        X o;
        memset(&t, 0, sizeof(t));
        t.k = TY_OBJECT;
        o = em_objconv(ctx, em_ex(ctx, st->d), t, st->d->line, st->d->col);
        if (!o.ok)
            return;
        obj = o.c;
        ch = "-1";
    }
    if (st->c != NULL)
    {
        X n = em_conv(ctx, em_ex(ctx, st->c), TY_LONG, st->c->line, st->c->col);
        if (!n.ok)
            return;
        ch = n.c;
    }
    for (i = 0; i < st->items.n; ++i)
    {
        PItem *it = st->items.p[i];
        if (it->kind == 0)
        {
            X x = em_default(ctx, em_ex(ctx, it->e));
            if (!x.ok)
                return;
            if (x.ty.arr || x.ty.k == TY_NONE || x.ty.k == TY_UDT)
            {
                em_conv(ctx, x, TY_STRING, it->e->line, it->e->col);
                return;
            }
            switch (x.ty.k)
            {
            case TY_STRING:
                i_out(ctx, "gx_pr_s(%s, %s);", ch, x.c);
                break;
            case TY_SINGLE:
                i_out(ctx, "gx_pr_f(%s, %s);", ch, x.c);
                break;
            case TY_DOUBLE:
                i_out(ctx, "gx_pr_d(%s, %s);", ch, x.c);
                break;
            case TY_DATE:
                i_out(ctx, "gx_pr_date(%s, %s);", ch, x.c);
                break;
            case TY_BOOLEAN:
                i_out(ctx, "gx_pr_b(%s, %s);", ch, x.c);
                break;
            case TY_CURRENCY:
                i_out(ctx, "gx_pr_cur(%s, %s);", ch, x.c);
                break;
            case TY_VARIANT:
                i_out(ctx, "gx_pr_v(%s, %s);", ch, x.c);
                break;
            default:
                i_out(ctx, "gx_pr_i(%s, (int64_t)%s);", ch, x.c);
                break;
            }
        }
        else if (it->kind == 1 || it->kind == 2)
        {
            X x = em_conv(ctx, em_ex(ctx, it->e), TY_LONG, it->e->line, it->e->col);
            if (!x.ok)
                return;
            i_out(ctx, "gx_pr_%s(%s, %s);", it->kind == 1 ? "spc" : "tab", ch, x.c);
        }
        if (it->sep == TK_COMMA)
            i_out(ctx, "gx_pr_comma(%s);", ch);
        nl = it->sep == 0;
    }
    if (obj != NULL)
        i_out(ctx, "gx_pr_to((GxObj *)(%s), %d);", obj, nl);
    else if (nl)
        i_out(ctx, "gx_pr_nl(%s);", ch);
}

/*---------------------------------------------------------------------------*/

static void i_if(Ctx *ctx, Stmt *st)
{
    const char *c = i_condition(ctx, st->a);
    i_out(ctx, "if (%s)", c);
    i_out(ctx, "{");
    ctx->indent++;
    i_block(ctx, &st->body);
    ctx->indent--;
    i_out(ctx, "}");
    if (st->els.n > 0)
    {
        i_out(ctx, "else");
        i_out(ctx, "{");
        ctx->indent++;
        if (st->els.n == 1 && ((Stmt *)st->els.p[0])->elseif)
        {
            Stmt *ei = st->els.p[0];
            i_line(ctx, ei->line);
            i_if(ctx, ei);
        }
        else
        {
            i_block(ctx, &st->els);
        }
        ctx->indent--;
        i_out(ctx, "}");
    }
}

/*---------------------------------------------------------------------------*/

static void i_select(Ctx *ctx, Stmt *st)
{
    X test = em_ex(ctx, st->a), sel;
    int n = ++ctx->nlabel, i, j, opened = 0;
    if (test.ok && test.ty.k == TY_OBJECT && !test.ty.arr)
        test = em_default(ctx, test); /* (a Field's Value) */
    if (!test.ok)
        return;
    if (test.ty.arr || test.ty.k == TY_NONE || test.ty.k == TY_OBJECT)
    {
        em_conv(ctx, test, TY_LONG, st->a->line, st->a->col);
        return;
    }
    if (test.ty.k == TY_STRING)
    {
        buf_printf(&ctx->decls, "    %sGxStr _sel%d = NULL;\n", i_vq(ctx), n);
        buf_printf(&ctx->epilogue, "    gx_sfree(&_sel%d);\n", n);
        i_out(ctx, "gx_sset(&_sel%d, %s);", n, test.c);
    }
    else if (test.ty.k == TY_VARIANT)
    {
        /* (its own: what gave it -- a function, an object's member -- is let go before the cases) */
        buf_printf(&ctx->decls, "    %sGxVar _sel%d = {0};\n", i_vq(ctx), n);
        buf_printf(&ctx->epilogue, "    gx_vfree(&_sel%d);\n", n);
        i_out(ctx, "gx_vset(&_sel%d, %s);", n, test.c);
    }
    else
    {
        buf_printf(&ctx->decls, "    %s%s _sel%d;\n", i_vq(ctx), em_ctype(test.ty.k), n);
        i_out(ctx, "_sel%d = %s;", n, test.c);
    }
    i_release(ctx);
    sel = em_value(test.ty.k, ar_printf(ctx->nb, "_sel%d", n));

    for (i = 0; i < st->cases.n; ++i)
    {
        Case *cs = st->cases.p[i];
        i_line(ctx, cs->line);
        if (cs->is_else)
        {
            i_out(ctx, "{");
            ctx->indent++;
            i_block(ctx, &cs->body);
            ctx->indent--;
            i_out(ctx, "}");
            break;
        }
        else
        {
            Buf b = {NULL, 0, 0};
            const char *c;
            for (j = 0; j < cs->items.n; ++j)
            {
                CaseItem *it = cs->items.p[j];
                X r;
                if (it->kind == 1)
                {
                    X lo = i_compare(ctx, TK_GE, sel, em_ex(ctx, it->a), it->a->line, it->a->col);
                    X hi = i_compare(ctx, TK_LE, sel, em_ex(ctx, it->b), it->b->line, it->b->col);
                    r = em_value(TY_BOOLEAN, ar_printf(ctx->nb, "GX_B((%s) && (%s))", lo.c, hi.c));
                    r.ok = lo.ok && hi.ok;
                }
                else
                {
                    r = i_compare(ctx, it->kind == 2 ? it->op : TK_EQ, sel, em_ex(ctx, it->a), it->a->line, it->a->col);
                }
                if (!r.ok)
                {
                    buf_free(&b);
                    return;
                }
                buf_printf(&b, "%s(%s)", j > 0 ? " || " : "", r.c);
            }
            if (ctx->ts > 0 || ctx->ta > 0)
            {
                ctx->need_b = 1;
                i_out(ctx, "_b = GX_B(%s);", b.p);
                i_release(ctx);
                c = "_b";
            }
            else
            {
                c = ar_printf(ctx->nb, "%s", b.p);
            }
            buf_free(&b);
            i_out(ctx, "if (%s)", c);
            i_out(ctx, "{");
            ctx->indent++;
            i_block(ctx, &cs->body);
            ctx->indent--;
            i_out(ctx, "}");
            if (i + 1 < st->cases.n)
            {
                i_out(ctx, "else");
                i_out(ctx, "{");
                ctx->indent++;
                opened++;
            }
        }
    }
    while (opened-- > 0)
    {
        ctx->indent--;
        i_out(ctx, "}");
    }
    if (test.ty.k == TY_STRING)
    {
        i_line(ctx, st->endline);
        i_out(ctx, "gx_sfree(&_sel%d);", n);
    }
}

/*---------------------------------------------------------------------------*/

static void i_for_variant(Ctx *ctx, Stmt *st, X v)
{
    X start = em_ex(ctx, st->b), end = em_ex(ctx, st->c), step = st->d != NULL ? em_ex(ctx, st->d) : em_int(ctx, 1, TY_INTEGER);
    int n = ++ctx->nlabel, whole, small;
    const char *vt, *k;
    Loop *lp;
    if (!start.ok || !end.ok || !step.ok)
        return;
    /* Whole numbers count as Integer (or Long); anything else as Double */
    whole = (em_integer(start.ty.k) || start.ty.k == TY_BOOLEAN) && (em_integer(end.ty.k) || end.ty.k == TY_BOOLEAN) && (em_integer(step.ty.k) || step.ty.k == TY_BOOLEAN);
    small = whole && start.ty.k != TY_LONG && start.ty.k != TY_LONGLONG && end.ty.k != TY_LONG && end.ty.k != TY_LONGLONG;
    vt = !whole ? "GXV_DOUBLE" : (small ? "GXV_INTEGER" : "GXV_LONG");
    k = whole ? "int64_t" : "double";
    start = em_conv(ctx, start, whole ? TY_LONGLONG : TY_DOUBLE, st->b->line, st->b->col);
    end = em_conv(ctx, end, whole ? TY_LONGLONG : TY_DOUBLE, st->c->line, st->c->col);
    step = em_conv(ctx, step, whole ? TY_LONGLONG : TY_DOUBLE, st->line, st->col);
    if (!start.ok || !end.ok || !step.ok)
        return;
    buf_printf(&ctx->decls, "    %s%s _fv%d, _fe%d, _fs%d;\n", i_vq(ctx), k, n, n, n);
    i_out(ctx, "_fe%d = %s;", n, end.c);
    i_out(ctx, "_fs%d = %s;", n, step.c);
    i_out(ctx, "_fv%d = %s;", n, start.c);
    i_release(ctx);
    i_out(ctx, "for (;;)");
    i_out(ctx, "{");
    ctx->indent++;
    i_out(ctx, "gx_vfree(&%s);", v.c);
    i_out(ctx, "%s = gx_vfrom%s(_fv%d, %s);", v.c, whole ? "i" : "d", n, vt);
    i_out(ctx, "if (_fs%d >= 0 ? _fv%d > _fe%d : _fv%d < _fe%d)", n, n, n, n, n);
    i_out(ctx, "    goto _end%d;", n);
    lp = ar_alloc(ctx->nb, sizeof(Loop));
    lp->kind = KW_FOR;
    lp->label = n;
    vec_push(ctx->nb, &ctx->loops, lp);
    i_block(ctx, &st->body);
    ctx->loops.n--;
    i_line(ctx, st->endline);
    i_out(ctx, whole ? "_fv%d = gx_addll(_fv%d, _fs%d);" : "_fv%d = gx_fd(_fv%d + _fs%d);", n, n, n);
    ctx->indent--;
    i_out(ctx, "}");
    i_out(ctx, "_end%d:;", n);
}

/*---------------------------------------------------------------------------*/

static void i_for(Ctx *ctx, Stmt *st)
{
    X v = em_ex(ctx, st->a), start, end, step;
    Loop *lp;
    int n = ++ctx->nlabel, k;
    const char *wide;
    if (!v.ok)
        return;
    if (v.ok && v.lv && !v.ty.arr && v.ty.k == TY_VARIANT)
    {
        i_for_variant(ctx, st, v);
        return;
    }
    if (!v.lv || v.ty.arr || !em_numeric(v.ty.k) || v.ty.k == TY_BOOLEAN)
    {
        em_err(ctx, st->a->line, st->a->col, "the counter of a For must be a numeric variable");
        return;
    }
    k = v.ty.k;
    /* The limit and step in a wider type, so the step may be negative for a Byte */
    wide = em_integer(k) ? "int64_t" : em_ctype(k);
    end = em_conv(ctx, em_ex(ctx, st->c), em_integer(k) ? TY_LONGLONG : k, st->c->line, st->c->col);
    step = st->d != NULL ? em_conv(ctx, em_ex(ctx, st->d), em_integer(k) ? TY_LONGLONG : k, st->d->line, st->d->col) : em_int(ctx, 1, TY_LONGLONG);
    if (st->d == NULL && !em_integer(k))
        step = em_conv(ctx, step, k, st->line, st->col);
    start = em_conv(ctx, em_ex(ctx, st->b), k, st->b->line, st->b->col);
    if (!end.ok || !step.ok || !start.ok)
        return;
    buf_printf(&ctx->decls, "    %s%s _fe%d, _fs%d;\n", i_vq(ctx), wide, n, n);
    i_out(ctx, "_fe%d = %s;", n, end.c);
    i_out(ctx, "_fs%d = %s;", n, step.c);
    i_out(ctx, "%s = %s;", v.c, start.c);
    i_release(ctx);
    i_out(ctx, "for (;;)");
    i_out(ctx, "{");
    ctx->indent++;
    i_out(ctx, "if (_fs%d >= 0 ? %s > _fe%d : %s < _fe%d)", n, v.c, n, v.c, n);
    i_out(ctx, "    goto _end%d;", n);
    lp = ar_alloc(ctx->nb, sizeof(Loop));
    lp->kind = KW_FOR;
    lp->label = n;
    vec_push(ctx->nb, &ctx->loops, lp);
    i_block(ctx, &st->body);
    ctx->loops.n--;
    i_line(ctx, st->endline);
    if (em_integer(k))
    {
        if (k == TY_LONGLONG)
            i_out(ctx, "%s = gx_addll(%s, _fs%d);", v.c, v.c, n);
        else
            i_out(ctx, "%s = gx_ll2%s((int64_t)%s + _fs%d);", v.c, i_op(k), v.c, n);
    }
    else
    {
        i_out(ctx, "%s = gx_f%s(%s + _fs%d);", v.c, k == TY_SINGLE ? "f" : "d", v.c, n);
    }
    ctx->indent--;
    i_out(ctx, "}");
    i_out(ctx, "_end%d:;", n);
}

/*---------------------------------------------------------------------------*/

/* For Each x In a: over a copy of the array, in storage order */
static void i_foreach(Ctx *ctx, Stmt *st)
{
    X v = em_ex(ctx, st->a), coll = em_object(ctx, st->b), el;
    int n = ++ctx->nlabel, fromvar;
    Loop *lp;
    if (!v.ok || !coll.ok)
        return;
    if (!v.lv || v.ty.arr)
    {
        em_err(ctx, st->a->line, st->a->col, "the element of For Each must be a variable");
        return;
    }
    fromvar = (coll.ty.k == TY_VARIANT || coll.ty.k == TY_OBJECT) && !coll.ty.arr;
    if (!coll.ty.arr && !fromvar)
    {
        em_err(ctx, st->b->line, st->b->col, "For Each takes an array or a Collection");
        return;
    }
    buf_printf(&ctx->decls, "    GxArray *%s_fa%d = NULL;\n    %sint64_t _fk%d;\n", i_vq(ctx), n, i_vq(ctx), n);
    buf_printf(&ctx->epilogue, "    gx_afree(&_fa%d);\n", n);
    if (coll.ty.k == TY_OBJECT && !coll.ty.arr)
        i_out(ctx, "_fa%d = gx_oitems((GxObj *)(%s));", n, coll.c);
    else if (fromvar)
        i_out(ctx, "_fa%d = gx_vitems(%s);", n, coll.c);
    else
        i_out(ctx, "gx_acopy(&_fa%d, %s);", n, coll.c);
    i_release(ctx);
    i_out(ctx, "for (_fk%d = 0; _fk%d < gx_acount(_fa%d); ++_fk%d)", n, n, n, n);
    i_out(ctx, "{");
    ctx->indent++;
    if (fromvar)
    {
        el = em_vowned(ctx, ar_printf(ctx->nb, "gx_velem(_fa%d, _fk%d)", n, n));
    }
    else
    {
        Ty et = coll.ty;
        et.arr = 0;
        el = em_value(et.k, ar_printf(ctx->nb, "(*(%s *)gx_aelem(_fa%d, _fk%d))", i_ct(et), n, n));
        el.ty = et;
        el.lv = 1;
    }
    if ((el.ty.k == TY_OBJECT && !el.ty.arr) || (v.ty.k == TY_OBJECT && !v.ty.arr) ||
        (fromvar && v.ty.k == TY_VARIANT))
        em_setx(ctx, v, el, st->line, st->col);
    else
        i_assign_to(ctx, v, el, st->line, st->col);
    i_release(ctx);
    lp = ar_alloc(ctx->nb, sizeof(Loop));
    lp->kind = KW_FOR;
    lp->label = n;
    vec_push(ctx->nb, &ctx->loops, lp);
    i_block(ctx, &st->body);
    ctx->loops.n--;
    i_line(ctx, st->endline);
    ctx->indent--;
    i_out(ctx, "}");
    i_out(ctx, "_end%d:;", n);
    i_out(ctx, "gx_afree(&_fa%d);", n);
}

/*---------------------------------------------------------------------------*/

static int i_event_index(Module *mod, Proc *ev);

/* RaiseEvent E(args): the arguments as Variants to every handler; ByRef ones come back */
static void i_raise(Ctx *ctx, Stmt *st)
{
    Proc *ev = NULL;
    int i, n = ++ctx->nlabel;
    for (i = 0; i < ctx->mod->events.n && ev == NULL; ++i)
    {
        if (gx_eq(((Proc *)ctx->mod->events.p[i])->name, st->label))
            ev = ctx->mod->events.p[i];
    }
    if (!ctx->mod->is_class || ev == NULL)
    {
        em_err(ctx, st->line, st->col, "'%s' is not an Event of this class", st->label);
        return;
    }
    if (st->items.n != ev->params.n)
    {
        em_err(ctx, st->line, st->col, "the Event %s takes %d arguments", ev->name, ev->params.n);
        return;
    }
    if (ev->params.n > 0)
        buf_printf(&ctx->decls, "    %sGxVar _ev%d[%d] = {0};\n", i_vq(ctx), n, ev->params.n);
    for (i = 0; i < st->items.n; ++i)
    {
        Expr *a = st->items.p[i];
        X v = em_conv(ctx, em_ex(ctx, a), TY_VARIANT, a->line, a->col);
        if (!v.ok)
            return;
        if (v.tmp != NULL)
        {
            i_out(ctx, "%s;", v.c);
            i_out(ctx, "gx_vmove(&_ev%d[%d], &%s);", n, i, v.tmp);
        }
        else
        {
            i_out(ctx, "gx_vset(&_ev%d[%d], %s);", n, i, v.c);
        }
    }
    i_out(ctx, ctx->mod->uc ? "gx_uc_raise((GxObj *)Me, %d, %d, %s);" : "gx_raiseevent((GxObj *)Me, %d, %d, %s);", i_event_index(ctx->mod, ev), ev->params.n,
          ev->params.n > 0 ? ar_printf(ctx->nb, "_ev%d", n) : "NULL");
    for (i = 0; i < st->items.n; ++i)
    {
        Param *pm = ev->params.p[i];
        Expr *a = st->items.p[i];
        if (!pm->byval)
        {
            X back = em_ex(ctx, a);
            if (back.ok && back.lv && back.ty.k != TY_OBJECT && !back.ty.arr)
                i_assign_to(ctx, back, em_value(TY_VARIANT, ar_printf(ctx->nb, "_ev%d[%d]", n, i)), a->line, a->col);
        }
        i_out(ctx, "gx_vfree(&_ev%d[%d]);", n, i);
    }
}

/*---------------------------------------------------------------------------*/

/* With x: x once, its members as .name */
static void i_with(Ctx *ctx, Stmt *st)
{
    X w = em_object(ctx, st->a), *ref;
    int n = ++ctx->nlabel, kind;
    if (!w.ok)
        return;
    ref = ar_alloc(ctx->nb, sizeof(X));
    if (w.ty.k == TY_OBJECT && !w.ty.arr)
    {
        X t = em_value(TY_OBJECT, ar_printf(ctx->nb, "_w%d", n));
        t.ty = w.ty;
        t.lv = 1;
        buf_printf(&ctx->decls, "    %s%s _w%d = NULL;\n", i_vq(ctx), i_ct(w.ty), n);
        buf_printf(&ctx->epilogue, "    gx_ofree((GxObj **)&_w%d);\n", n);
        em_setx(ctx, t, w, st->line, st->col);
        *ref = t;
        ref->lv = 0;
        kind = 1;
    }
    else if (w.ty.k == TY_VARIANT && !w.ty.arr)
    {
        X t = em_value(TY_VARIANT, ar_printf(ctx->nb, "_w%d", n));
        buf_printf(&ctx->decls, "    %sGxVar _w%d = {0};\n", i_vq(ctx), n);
        buf_printf(&ctx->epilogue, "    gx_vfree(&_w%d);\n", n);
        if (w.tmp != NULL)
        {
            i_out(ctx, "%s;", w.c);
            i_out(ctx, "gx_vmove(&_w%d, &%s);", n, w.tmp);
        }
        else
        {
            i_out(ctx, "gx_vset(&_w%d, %s);", n, w.c);
        }
        *ref = t;
        kind = 2;
    }
    else if (w.ty.k == TY_UDT && !w.ty.arr && w.lv)
    {
        buf_printf(&ctx->decls, "    %s%s *_w%d;\n", i_vq(ctx), i_ct(w.ty), n);
        i_out(ctx, "_w%d = &%s;", n, w.c);
        *ref = em_value(TY_UDT, ar_printf(ctx->nb, "(*_w%d)", n));
        ref->ty = w.ty;
        ref->lv = 1;
        kind = 3;
    }
    else
    {
        em_err(ctx, st->a->line, st->a->col, "With takes an object or a variable of a Type");
        return;
    }
    i_release(ctx);
    vec_push(ctx->nb, &ctx->withs, ref);
    i_block(ctx, &st->body);
    ctx->withs.n--;
    i_line(ctx, st->endline);
    if (kind == 1)
        i_out(ctx, "gx_ofree((GxObj **)&_w%d);", n);
    else if (kind == 2)
        i_out(ctx, "gx_vfree(&_w%d);", n);
}

/*---------------------------------------------------------------------------*/

static void i_do(Ctx *ctx, Stmt *st)
{
    int n = ++ctx->nlabel;
    Loop *lp = ar_alloc(ctx->nb, sizeof(Loop));
    lp->kind = KW_DO;
    lp->label = n;
    i_out(ctx, "for (;;)");
    i_out(ctx, "{");
    ctx->indent++;
    if (st->flag == DO_WHILE || st->flag == DO_UNTIL)
    {
        const char *c = i_condition(ctx, st->a);
        i_out(ctx, "if (%s(%s))", st->flag == DO_WHILE ? "!" : "", c);
        i_out(ctx, "    goto _end%d;", n);
    }
    vec_push(ctx->nb, &ctx->loops, lp);
    i_block(ctx, &st->body);
    ctx->loops.n--;
    if (st->flag == DO_LOOP_WHILE || st->flag == DO_LOOP_UNTIL)
    {
        const char *c;
        i_line(ctx, st->endline);
        c = i_condition(ctx, st->a);
        i_out(ctx, "if (%s(%s))", st->flag == DO_LOOP_WHILE ? "!" : "", c);
        i_out(ctx, "    goto _end%d;", n);
    }
    else
    {
        i_line(ctx, st->endline);
    }
    ctx->indent--;
    i_out(ctx, "}");
    i_out(ctx, "_end%d:;", n);
}

/*---------------------------------------------------------------------------*/

static const char *i_label(Ctx *ctx, const char *label)
{
    char *l = ar_printf(ctx->nb, "L_%s", label), *p;
    for (p = l; *p != '\0'; ++p)
    {
        if (*p >= 'A' && *p <= 'Z')
            *p = (char)(*p - 'A' + 'a');
    }
    return l;
}

/*---------------------------------------------------------------------------*/

/* (A13 V6) ws.GetData v[, type[, max]], ws.PeekData: the run time gives the value, v gets it. 1 it was one */
static int i_getdata(Ctx *ctx, Expr *e, X ob, const char *name)
{
    static const struct
    {
        int k;
        int vt;
    } vts[] = {{TY_STRING, 8}, {TY_VARIANT, 8192 + 17}, {TY_BYTE, 17}, {TY_INTEGER, 2}, {TY_LONG, 3}, {TY_LONGLONG, 20}, {TY_SINGLE, 4}, {TY_DOUBLE, 5}, {TY_DATE, 7}, {TY_BOOLEAN, 11}};
    X lhs, v;
    Buf b = {NULL, 0, 0};
    int i, vt = 0;
    const char *cls = ob.ty.k == TY_OBJECT && ob.ty.cls == NULL ? i_rtclass(ob.ty.tname) : NULL;
    if (cls == NULL || strcmp(cls, "gx_winsock_class") != 0)
        return 0;
    if (e->args.n > 3 || ((Expr *)e->args.p[0])->kind == EX_MISSING)
    {
        em_err(ctx, e->line, e->col, "%s takes a variable, then perhaps its type (vbString ...) and the most bytes", name);
        return 1;
    }
    lhs = i_lvalue(ctx, e->args.p[0]);
    if (!lhs.ok)
        return 1;
    for (i = 0; i < (int)(sizeof(vts) / sizeof(*vts)); ++i)
        if (vts[i].k == (int)lhs.ty.k)
            vt = vts[i].vt;
    if (lhs.ty.arr)
        vt = lhs.ty.k == TY_BYTE ? 8192 + 17 : 0;
    if (vt == 0)
    {
        em_err(ctx, e->line, e->col, "%s gives a String, a Byte array or a number", name);
        return 1;
    }
    buf_printf(&b, "gx_vfromi(%d, GXV_LONG)", vt);
    for (i = 1; i < e->args.n; ++i)
    {
        Expr *a = e->args.p[i];
        v = a->kind == EX_MISSING ? em_value(TY_VARIANT, "gx_vmissing()") : em_conv(ctx, em_ex(ctx, a), TY_VARIANT, a->line, a->col);
        if (!v.ok)
        {
            buf_free(&b);
            return 1;
        }
        buf_printf(&b, ", %s", v.c);
    }
    v = em_vowned(ctx, ar_printf(ctx->nb, "gx_ocall((GxObj *)(%s), \"%s\", 1, %d, (GxVar[]){%s})", ob.c, name, e->args.n, b.p));
    buf_free(&b);
    i_assign_to(ctx, lhs, v, e->line, e->col);
    return 1;
}

static void i_call_stmt(Ctx *ctx, Stmt *st)
{
    Expr *e = st->a;
    Expr *f = e->kind == EX_CALL ? e->a : e;
    X x;
    int err = 0;
    em_formself(ctx, f, e->kind == EX_CALL);
    /* Err.Raise, Err.Clear */
    if (f->kind == EX_MEMBER && f->a->kind == EX_NAME && gx_eq(f->a->s, "Err") && i_lookup(ctx, "Err", 0, 0) == NULL)
    {
        static Vec none;
        x = em_errobj(ctx, f->s, e->kind == EX_CALL ? &e->args : &none, f->line, f->col);
        if (x.ok)
            i_out(ctx, "%s;", x.c);
        return;
    }
    /* Clipboard.SetText s, Clipboard.Clear */
    if (f->kind == EX_MEMBER && i_vbobj(ctx, f->a))
    {
        static Vec none;
        x = em_vbobj(ctx, f->a->s, f->s, e->kind == EX_CALL ? &e->args : &none, NULL, f->line, f->col);
        if (x.ok)
            i_out(ctx, "%s;", x.c);
        return;
    }
    /* Error n raises error n */
    if (e->kind == EX_CALL && f->kind == EX_NAME && f->suffix == 0 && gx_eq(f->s, "Error") && i_lookup(ctx, "Error", 0, 0) == NULL)
    {
        Expr *a = e->args.n == 1 ? e->args.p[0] : NULL;
        X n;
        if (a == NULL || a->kind == EX_MISSING)
        {
            em_err(ctx, e->line, e->col, "Error takes the error's number");
            return;
        }
        n = em_conv(ctx, em_ex(ctx, a), TY_LONG, a->line, a->col);
        if (n.ok)
            i_out(ctx, "gx_raise(%s, NULL, NULL);", n.c);
        return;
    }
    if (e->kind == EX_MEMBER)
    {
        Sym *q = i_qualified(ctx, e, &err);
        if (err)
            return;
        if (q == NULL)
        {
            X ob = em_object(ctx, e->a);
            if (ob.ok && (ob.ty.k == TY_OBJECT || ob.ty.k == TY_VARIANT) && !ob.ty.arr)
            {
                x = em_objcall(ctx, ob, e->s, NULL, 1, 0, e->line, e->col);
                if (x.ok && x.lv)
                    em_err(ctx, e->line, e->col, "expected a procedure, not a field");
                else if (x.ok)
                    i_out(ctx, "%s%s;", x.ty.k == TY_NONE ? "" : "(void)", x.c);
                return;
            }
        }
    }
    if (e->kind == EX_CALL && f->kind == EX_MEMBER && (gx_eq(f->s, "GetData") || gx_eq(f->s, "PeekData")) && e->args.n > 0 && i_qualified(ctx, f, &err) == NULL && !err)
    {
        X ob = em_object(ctx, f->a);
        if (ob.ok && ob.ty.k == TY_OBJECT && !ob.ty.arr && i_getdata(ctx, e, ob, f->s))
            return;
        x = ob.ok && (ob.ty.k == TY_OBJECT || ob.ty.k == TY_VARIANT) && !ob.ty.arr ? em_objcall(ctx, ob, f->s, &e->args, 1, 0, e->line, e->col) : ob.ok ? i_callexpr(ctx, e, 0) : ob;
    }
    else if (e->kind == EX_CALL)
    {
        x = i_callexpr(ctx, e, 0);
    }
    else if (e->kind == EX_NAME || e->kind == EX_MEMBER)
    {
        Sym *s = e->kind == EX_NAME ? i_lookup(ctx, e->s, e->line, e->col) : i_qualified(ctx, e, &err);
        if (err)
            return;
        if (s != NULL && s->kind == SY_PROC)
        {
            x = i_call(ctx, s, NULL, e->line, e->col, 0);
        }
        else if (s == NULL && e->kind == EX_NAME)
        {
            int found = 0;
            x = em_builtin(ctx, e->s, e->suffix, NULL, e->line, e->col, &found);
            if (!found)
            {
                em_err(ctx, e->line, e->col, "'%s' is not defined", e->s);
                return;
            }
        }
        else
        {
            em_err(ctx, e->line, e->col, "expected a procedure");
            return;
        }
    }
    else
    {
        em_err(ctx, e->line, e->col, "expected a procedure");
        return;
    }
    if (!x.ok)
        return;
    if (x.lv)
    {
        em_err(ctx, e->line, e->col, "expected a procedure, not an array");
        return;
    }
    i_out(ctx, "%s%s;", x.ty.k == TY_NONE ? "" : "(void)", x.c);
}

/*---------------------------------------------------------------------------*/

/* (A13 V5) Date = d, Time = t (the system's clock), Err = n, Err.Number = n ...: 1 when it was one */
static int i_sysassign(Ctx *ctx, Stmt *st)
{
    Expr *l = st->a;
    if (l->kind == EX_MEMBER && l->a->kind == EX_NAME && gx_eq(l->a->s, "Err") && i_lookup(ctx, "Err", 0, 0) == NULL)
    {
        X c = em_errset(ctx, l->s, st->b, l->line, l->col);
        if (c.ok)
            i_out(ctx, "%s;", c.c);
        return 1;
    }
    if (l->kind != EX_NAME || i_is_self(ctx, l->s) || i_lookup(ctx, l->s, 0, 0) != NULL)
        return 0;
    if (gx_eq(l->s, "Err") && l->suffix == 0)
    {
        X c = em_errset(ctx, "Number", st->b, l->line, l->col);
        if (c.ok)
            i_out(ctx, "%s;", c.c);
        return 1;
    }
    if ((gx_eq(l->s, "Date") || gx_eq(l->s, "Time")) && (l->suffix == 0 || l->suffix == '$'))
    {
        X d = em_conv(ctx, em_ex(ctx, st->b), TY_DATE, st->b->line, st->b->col);
        if (d.ok)
            i_out(ctx, "gx_set%s(%s);", gx_eq(l->s, "Date") ? "date" : "time", d.c);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* (A13 V5) On n GoTo a, b, c and On n GoSub a, b, c: the n-th; 0 and past the last go on */
static void i_ongoto(Ctx *ctx, Stmt *st)
{
    X x = em_conv(ctx, em_ex(ctx, st->a), TY_DOUBLE, st->a->line, st->a->col);
    int i, k = st->flag && st->items.n > 0 ? ++ctx->gosubs : 0;
    if (!x.ok)
        return;
    i_out(ctx, "switch (gx_onindex(%s))", x.c);
    i_out(ctx, "{");
    for (i = 0; i < st->items.n; ++i)
    {
        Stmt *g = st->items.p[i];
        vec_push(ctx->nb, &ctx->labels_used, g);
        i_out(ctx, "case %d:", i + 1);
        if (k > 0)
        {
            i_out(ctx, "    if (_gsp == 64)");
            i_out(ctx, "        gx_err(28);");
            i_out(ctx, "    _gs[_gsp++] = %d;", k);
        }
        i_out(ctx, "    goto %s;", i_label(ctx, g->label));
    }
    i_out(ctx, "}");
    if (k > 0)
        buf_printf(&ctx->body, "_gs%d:;\n", k);
}

/*---------------------------------------------------------------------------*/

/* A Type whose record is always as long: numbers, Strings * n, fixed arrays of numbers, Types of those */
static int i_plain(const Udt *u)
{
    int i;
    for (i = 0; i < u->members.n; ++i)
    {
        const Decl *d = u->members.p[i];
        if (d->ty.k == TY_VARIANT || d->ty.k == TY_OBJECT || (d->ty.arr && (d->ndims < 1 || d->ty.k == TY_STRING || d->ty.k == TY_UDT)) ||
            (d->ty.k == TY_STRING && d->ty.fixlen == 0) || (d->ty.k == TY_UDT && (d->ty.udt == NULL || !i_plain(d->ty.udt))))
            return 0;
    }
    return 1;
}

/* (A13 V5) LSet s = t, RSet s = t: t at the left or the right of as many characters as s has; LSet a = b of two
 * Types: b's record, as a file has it, over a's */
static void i_lset(Ctx *ctx, Stmt *st)
{
    X v = i_lvalue(ctx, st->a), x;
    if (!v.ok || st->b == NULL)
        return;
    if (v.ty.k == TY_UDT && !v.ty.arr && st->flag == 0)
    {
        x = em_ex(ctx, st->b);
        if (!x.ok)
            return;
        if (x.ty.k != TY_UDT || x.ty.arr || !x.lv)
            em_err(ctx, st->b->line, st->b->col, "LSet copies one Type's variable to another's");
        else if (!i_plain(v.ty.udt) || !i_plain(x.ty.udt))
            em_err(ctx, st->line, st->col, "LSet copies Types of numbers, Strings * n and fixed arrays of numbers (not of Strings, Variants or objects)");
        else
        {
            i_out(ctx, "gx_rec(0);");
            i_out(ctx, "%s__fput(-2, 0, &%s);", v.ty.udt->cname, v.c);
            i_out(ctx, "gx_rec(1);");
            i_out(ctx, "%s__fput(-2, 0, &%s);", x.ty.udt->cname, x.c);
            i_out(ctx, "gx_rec(1);");
            i_out(ctx, "%s__fget(-2, 0, &%s);", v.ty.udt->cname, v.c);
        }
        return;
    }
    if (!v.lv || v.ty.arr || (v.ty.k != TY_STRING && v.ty.k != TY_VARIANT))
    {
        em_err(ctx, st->a->line, st->a->col, "%s takes a String variable%s", st->flag ? "RSet" : "LSet", st->flag ? "" : ", or a Type's");
        return;
    }
    x = em_conv(ctx, em_ex(ctx, st->b), TY_STRING, st->b->line, st->b->col);
    if (x.ok)
    {
        X now = em_conv(ctx, v, TY_STRING, st->a->line, st->a->col);
        if (now.ok)
            i_assign_to(ctx, v, em_owned(ctx, ar_printf(ctx->nb, "gx_lset(%s, %s, %d)", now.c, x.c, st->flag)), st->line, st->col);
    }
}

/*---------------------------------------------------------------------------*/

static void i_statement(Ctx *ctx, Stmt *st)
{
    int i, num = 0;
    if (st->kind != ST_LABEL && st->kind != ST_DIM && st->kind != ST_CONST)
    {
        i_line(ctx, st->line);
        if (ctx->onerr)
        {
            /* Resume goes back to _s<n>, Resume Next to _e<n> */
            num = ++ctx->nst;
            buf_printf(&ctx->body, "_s%d:;\n", num);
            i_out(ctx, "_st = %d;", num);
        }
    }
    switch (st->kind)
    {
    case ST_DIM:
        for (i = 0; i < st->decls.n; ++i)
            i_local_decl(ctx, st->decls.p[i], st->flag == SC_STATIC);
        break;
    case ST_CONST:
        for (i = 0; i < st->decls.n; ++i)
            i_local_const(ctx, st->decls.p[i]);
        break;
    case ST_ASSIGN:
    {
        X lhs, rhs;
        em_formself(ctx, st->a->kind == EX_CALL ? st->a->a : st->a, st->a->kind == EX_CALL);
        if (st->a->kind == EX_MEMBER && i_vbobj(ctx, st->a->a))
        {
            /* App.Title = ..., Screen.MousePointer = ... */
            X c = em_vbobj(ctx, st->a->a->s, st->a->s, NULL, st->b, st->line, st->col);
            if (c.ok)
                i_out(ctx, "%s;", c.c);
            break;
        }
        if (em_objassign(ctx, st->a, st->b, 0, st->line, st->col))
            break;
        if (st->a->kind == EX_NAME && !i_is_self(ctx, st->a->s))
        {
            Sym *ps = i_lookup(ctx, st->a->s, 0, 0);
            if (ps != NULL && ps->kind == SY_PROC && ps->plet != NULL)
            {
                /* Prop = v in the class itself: its Property Let */
                Vec all = {NULL, 0, 0};
                X c;
                vec_push(ctx->nb, &all, st->b);
                c = em_call(ctx, ps, ps->plet, NULL, &all, st->line, st->col, 0);
                if (c.ok)
                    i_out(ctx, "%s;", c.c);
                break;
            }
        }
        if (st->a->kind == EX_CALL && st->a->a->kind == EX_NAME && (gx_eq(st->a->a->s, "Mid") || gx_eq(st->a->a->s, "Mid$")) &&
            i_lookup(ctx, st->a->a->s, 0, 0) == NULL)
        {
            i_midstmt(ctx, st->a, st->b);
            break;
        }
        if (i_sysassign(ctx, st))
            break;
        lhs = i_lvalue(ctx, st->a);
        rhs = em_ex(ctx, st->b);
        i_assign_to(ctx, lhs, rhs, st->line, st->col);
        break;
    }
    case ST_ONGOTO:
        i_ongoto(ctx, st);
        break;
    case ST_LSET:
        i_lset(ctx, st);
        break;
    case ST_CALL:
        i_call_stmt(ctx, st);
        break;
    case ST_IF:
        i_if(ctx, st);
        break;
    case ST_SELECT:
        i_select(ctx, st);
        break;
    case ST_FOR:
        i_for(ctx, st);
        break;
    case ST_FOREACH:
        i_foreach(ctx, st);
        break;
    case ST_SET:
        em_set(ctx, st);
        break;
    case ST_WITH:
        i_with(ctx, st);
        break;
    case ST_RAISE:
        i_raise(ctx, st);
        break;
    case ST_DO:
        i_do(ctx, st);
        break;
    case ST_EXIT:
        if (st->flag == KW_SUB || st->flag == KW_FUNCTION)
        {
            if ((st->flag == KW_FUNCTION) != (ctx->proc->is_func != 0) || ctx->proc->prop != 0)
                em_err(ctx, st->line, st->col, "Exit %s in a %s", gx_kwname(st->flag), ctx->proc->is_func ? "Function" : "Sub");
            /* Leaving an error handler clears Err */
            if (ctx->onerr)
                i_out(ctx, "if (_fr.inhandler)\n%s        gx_errclear();", i_indent(ctx));
            i_out(ctx, "goto _exit;");
        }
        else if (st->flag == KW_FOR || st->flag == KW_DO)
        {
            int j;
            for (j = ctx->loops.n - 1; j >= 0; --j)
            {
                Loop *lp = ctx->loops.p[j];
                if (lp->kind == st->flag)
                {
                    i_out(ctx, "goto _end%d;", lp->label);
                    break;
                }
            }
            if (j < 0)
                em_err(ctx, st->line, st->col, "Exit %s outside a %s loop", gx_kwname(st->flag), gx_kwname(st->flag));
        }
        else
        {
            if (ctx->proc->prop == 0)
                em_err(ctx, st->line, st->col, "Exit Property outside a Property");
            i_out(ctx, "goto _exit;");
        }
        break;
    case ST_GOTO:
        if (st->label != NULL)
        {
            vec_push(ctx->nb, &ctx->labels_used, st);
            i_out(ctx, "goto %s;", i_label(ctx, st->label));
        }
        break;
    case ST_LABEL:
    {
        int j;
        for (j = 0; j < ctx->labels_defined.n; ++j)
        {
            Stmt *o = ctx->labels_defined.p[j];
            if (gx_eq(o->label, st->label))
                em_err(ctx, st->line, st->col, "label '%s' twice", st->label);
        }
        vec_push(ctx->nb, &ctx->labels_defined, st);
        buf_printf(&ctx->body, "%s:;\n", i_label(ctx, st->label));
        if (ctx->onerr && st->label[0] >= '0' && st->label[0] <= '9')
            i_out(ctx, "_fr.line = %s;", st->label);        /* (A13 V5) Erl's */
        break;
    }
    case ST_PRINT:
        i_print(ctx, st);
        break;
    case ST_REDIM:
        i_redim(ctx, st);
        break;
    case ST_ERASE:
        for (i = 0; i < st->items.n; ++i)
        {
            Expr *e = st->items.p[i];
            X a = em_ex(ctx, e);
            if (a.ok && (!a.ty.arr || !a.lv))
                em_err(ctx, e->line, e->col, "Erase takes arrays");
            else if (a.ok)
                i_out(ctx, "gx_aerase(&%s);", a.c);
        }
        break;
    case ST_END:
        i_out(ctx, "gx_end(0);");
        break;
    case ST_STOP:
        if (st->a != NULL)
        {
            /* Debug.Assert */
            const char *c = i_condition(ctx, st->a);
            if (c != NULL)
                i_out(ctx, "if (!(%s)) gx_stop();", c);
            break;
        }
        i_out(ctx, "gx_stop();");
        break;
    case ST_RANDOMIZE:
        if (st->a != NULL)
        {
            X x = em_conv(ctx, em_ex(ctx, st->a), TY_DOUBLE, st->a->line, st->a->col);
            if (x.ok)
                i_out(ctx, "gx_randomize(%s);", x.c);
        }
        else
        {
            i_out(ctx, "gx_randomize0();");
        }
        break;
    case ST_ONERROR:
        i_out(ctx, "gx_errclear();");
        if (st->flag == OE_MINUS1)
        {
            /* (A13 V5) the error is over, as after Resume: the handler, still on, takes the next one */
            i_out(ctx, "_fr.inhandler = 0;");
            break;
        }
        if (st->flag == OE_GOTO)
        {
            int k;
            for (k = 0; k < ctx->handlers.n && !gx_eq(ctx->handlers.p[k], st->label); ++k)
                ;
            if (k == ctx->handlers.n)
                vec_push(ctx->nb, &ctx->handlers, (void *)st->label);
            vec_push(ctx->nb, &ctx->labels_used, st);
            i_out(ctx, "_fr.mode = 1;");
            i_out(ctx, "_fr.handler = %d;", k + 1);
        }
        else
        {
            i_out(ctx, "_fr.mode = %d;", st->flag == OE_NEXT ? 2 : 0);
        }
        break;
    case ST_RESUME:
        i_out(ctx, "if (!_fr.inhandler)");
        i_out(ctx, "    gx_err(20);");
        i_out(ctx, "_fr.inhandler = 0;");
        i_out(ctx, "gx_errclear();");
        if (st->flag == OE_GOTO)
        {
            vec_push(ctx->nb, &ctx->labels_used, st);
            i_out(ctx, "goto %s;", i_label(ctx, st->label));
        }
        else
        {
            i_out(ctx, "goto %s;", st->flag == OE_NEXT ? "_rnext" : "_rhere");
        }
        break;
    case ST_GOSUB:
        if (st->label != NULL)
        {
            int k = ++ctx->gosubs;
            vec_push(ctx->nb, &ctx->labels_used, st);
            i_out(ctx, "if (_gsp == 64)");
            i_out(ctx, "    gx_err(28);");
            i_out(ctx, "_gs[_gsp++] = %d;", k);
            i_out(ctx, "goto %s;", i_label(ctx, st->label));
            buf_printf(&ctx->body, "_gs%d:;\n", k);
        }
        break;
    case ST_RETURN:
        if (ctx->gosubs == 0)
            ctx->gosubs_pending = 1;
        i_out(ctx, "goto _return;");
        break;
    default:
        if (!gx_file_statement(ctx, st))
            em_err(ctx, st->line, st->col, "this statement comes in a later phase of gxBasic");
        break;
    }
    i_release(ctx);
    if (num > 0)
        buf_printf(&ctx->body, "_e%d:;\n", num);
}

/*---------------------------------------------------------------------------*/

static void i_block(Ctx *ctx, Vec *body)
{
    int i;
    for (i = 0; i < body->n; ++i)
        i_statement(ctx, body->p[i]);
}

/*===========================================================================*/
/* Procedures, modules, the program                                          */
/*===========================================================================*/

static void i_handlers(NBasic *nb, Module *mod, Buf *header, Buf *out, Buf *lits, int *nlits, Vec *litkeys);

/*---------------------------------------------------------------------------*/

static const char *i_rettype(NBasic *nb, const Proc *p)
{
    if (p->ret.arr)
        return "GxArray *";
    if (!p->is_func)
        return "void ";
    if (p->ret.k == TY_OBJECT)
        return ar_printf(nb, "%s", i_ct(p->ret));
    return ar_printf(nb, "%s ", i_ct(p->ret));
}

/*---------------------------------------------------------------------------*/

/* vol: the definition of a procedure with On Error (its ByVal parameters live through longjmp) */
static void i_signature(NBasic *nb, Buf *b, const Proc *p, Scope *locals, int vol)
{
    int i;
    buf_printf(b, "%s%s(", i_rettype(nb, p), p->cname);
    if (p->mod->is_class)
        buf_printf(b, "%s Me%s", p->mod->cptr, p->params.n > 0 ? ", " : "");
    for (i = 0; i < p->params.n; ++i)
    {
        Param *pm = p->params.p[i];
        const char *cn = i_cname(nb, pm->name);
        if (locals != NULL)
        {
            Sym *s = scope_find(locals, pm->name);
            if (s != NULL)
                cn = s->cname;
        }
        if (i > 0)
            buf_add(b, ", ");
        if (pm->ty.arr)
            buf_printf(b, "GxArray **%s", cn);
        else if (pm->ty.any)
            buf_printf(b, "GxAny *%s", cn);
        else if (pm->byval)
            buf_printf(b, "%s %s%s", i_ct(pm->ty), vol ? "volatile " : "", cn);
        else
            buf_printf(b, "%s *%s", i_ct(pm->ty), cn);
    }
    if (p->params.n == 0 && !p->mod->is_class)
        buf_add(b, "void");
    buf_add(b, ")");
}

/*---------------------------------------------------------------------------*/

static int i_has_onerror(Vec *body)
{
    int i, j;
    for (i = 0; i < body->n; ++i)
    {
        Stmt *st = body->p[i];
        if (st->kind == ST_ONERROR || st->kind == ST_RESUME)
            return 1;
        if (i_has_onerror(&st->body) || i_has_onerror(&st->els))
            return 1;
        for (j = 0; j < st->cases.n; ++j)
        {
            if (i_has_onerror(&((Case *)st->cases.p[j])->body))
                return 1;
        }
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* What is released as text says, "FREE(&NAME);" each: said to the run time (gx_enter), for an error that leaves the
 * procedure.  0 when there is nothing */
static int i_enter(Buf *out, const char *text, const char *indent)
{
    Buf fn = {NULL, 0, 0}, at = {NULL, 0, 0};
    int n = 0;
    const char *s = text;
    while (s != NULL && *s != '\0')
    {
        const char *open, *end = strchr(s, ';');
        if (end == NULL)
            break;
        while (*s == ' ' || *s == '\n')
            ++s;
        open = strchr(s, '(');
        if (open != NULL && open < end)
        {
            buf_add(&fn, n > 0 ? ", (GxLeaveFn)" : "(GxLeaveFn)");
            buf_addn(&fn, s, (int)(open - s));
            buf_add(&at, n > 0 ? ", (void *)" : "(void *)");
            buf_addn(&at, open + 1, (int)(end - open) - 2);
            ++n;
        }
        s = end + 1;
        while (*s == '\n')
            ++s;
    }
    if (n > 0)
        buf_printf(out, "%sstatic const GxLeaveFn _lf[] = {%s};\n%svoid *const _lv[] = {%s};\n%sGxLeave _l;\n%sgx_enter(&_l, _lf, _lv, %d);\n", indent, fn.p, indent, at.p,
                   indent, indent, n);
    buf_free(&fn);
    buf_free(&at);
    return n > 0;
}

/* And the arguments _iFIRST ... that a call through a name or an event made for procedure p */
static int i_enter_args(Buf *out, const Proc *p, int first, const char *indent)
{
    Buf b = {NULL, 0, 0};
    int k, entered;
    for (k = 0; k < p->params.n; ++k)
    {
        const Param *pm = p->params.p[k];
        if (pm->ty.k == TY_STRING || pm->ty.k == TY_VARIANT || pm->ty.k == TY_OBJECT)
            buf_printf(&b, "%s(&_i%d);\n", pm->ty.k == TY_STRING ? "gx_sfree" : pm->ty.k == TY_VARIANT ? "gx_vfree" : "gx_ofree", first + k);
    }
    entered = i_enter(out, b.p, indent);
    buf_free(&b);
    return entered;
}

/* After the body: where an error goes, and where Resume and Resume Next go back to */
static void i_onerr_dispatch(Ctx *ctx, Buf *out)
{
    int i;
    buf_add(out, "    goto _exit;\n_onerr:\n    _fr.err_st = _st;\n");
    /* The failed statement's temporaries: the handler and Resume Next go past where it releases them */
    for (i = 1; i <= ctx->ts_max; ++i)
        buf_printf(out, "    gx_sfree(&_t%d);\n", i);
    for (i = 1; i <= ctx->ta_max; ++i)
        buf_printf(out, "    gx_afree(&_a%d);\n", i);
    for (i = 1; i <= ctx->tv_max; ++i)
        buf_printf(out, "    gx_vfree(&_v%d);\n", i);
    for (i = 1; i <= ctx->to_max; ++i)
        buf_printf(out, "    gx_ofree(&_o%d);\n", i);
    buf_add(out, "    if (_fr.mode == 2)\n        goto _rnext;\n    _fr.inhandler = 1;\n    switch (_fr.handler)\n    {\n");
    for (i = 0; i < ctx->handlers.n; ++i)
        buf_printf(out, "    case %d:\n        goto %s;\n", i + 1, i_label(ctx, ctx->handlers.p[i]));
    buf_add(out, "    }\n    goto _exit;\n_rnext:\n    switch (_fr.err_st)\n    {\n");
    for (i = 1; i <= ctx->nst; ++i)
        buf_printf(out, "    case %d:\n        goto _e%d;\n", i, i);
    buf_add(out, "    }\n    goto _exit;\n_rhere:\n    switch (_fr.err_st)\n    {\n");
    for (i = 1; i <= ctx->nst; ++i)
        buf_printf(out, "    case %d:\n        goto _s%d;\n", i, i);
    buf_add(out, "    }\n    goto _exit;\n");
}

/*---------------------------------------------------------------------------*/

/* text as a C string literal's inside */
static const char *i_cquote(NBasic *nb, const char *text)
{
    Buf b = {NULL, 0, 0};
    const char *c;
    char *s;
    for (c = text; *c != '\0'; ++c)
    {
        if (*c == '\\' || *c == '"')
            buf_addn(&b, "\\", 1);
        buf_addn(&b, c, 1);
    }
    s = ar_strndup(nb, b.p != NULL ? b.p : "", b.len);
    buf_free(&b);
    return s;
}

/*---------------------------------------------------------------------------*/

/* A Type a DLL can take as it is: numbers only, no Strings, arrays, objects or LongPtrs */
static int i_dll_udt(const Udt *u)
{
    int i;
    for (i = 0; u != NULL && i < u->members.n; ++i)
    {
        const Decl *d = u->members.p[i];
        if (d->ndims >= 0 || d->ty.arr || d->ty.k == TY_STRING || d->ty.k == TY_VARIANT || d->ty.k == TY_OBJECT || d->ty.ptr)
            return 0;
        if (d->ty.k == TY_UDT && !i_dll_udt(d->ty.udt))
            return 0;
    }
    return u != NULL;
}

/*---------------------------------------------------------------------------*/

/*
 * A Declare: its procedure finds the DLL's function on the first call and
 * calls it with the C types VB6 sends: numbers ByVal or their address ByRef,
 * a Type's address, a String's ANSI bytes (copied back after the call)
 */
static void i_dllproc(NBasic *nb, Module *mod, Proc *p, Buf *out)
{
    Ctx cc;
    Buf ftypes = {NULL, 0, 0}, args = {NULL, 0, 0}, pre = {NULL, 0, 0}, post = {NULL, 0, 0};
    const char *rtype = "void";
    int i, ok = 1;
    i_constctx(&cc, nb, mod);
    if (mod->is_class && !p->is_private)
    {
        em_err(&cc, p->line, p->col, "a Declare in a class is Private");
        ok = 0;
    }
    if (p->is_func)
    {
        if (p->ret.arr || p->ret.k == TY_STRING || p->ret.k == TY_VARIANT || p->ret.k == TY_OBJECT || p->ret.k == TY_UDT)
        {
            em_err(&cc, p->line, p->col, "a Declare Function returns a number, a Boolean or a Date");
            ok = 0;
        }
        rtype = p->ret.ptr ? "intptr_t" : i_ct(p->ret);
    }
    for (i = 0; i < p->params.n; ++i)
    {
        Param *pm = p->params.p[i];
        const char *cn = i_cname(nb, pm->name), *ft = NULL, *arg = cn;
        if (pm->ty.arr)
        {
            em_err(&cc, pm->line, pm->col, "an array goes to a DLL as its first element: ByRef '%s' As <type>, called with a(0)", pm->name);
            ok = 0;
            continue;
        }
        if (pm->optional || pm->paramarray)
        {
            em_err(&cc, pm->line, pm->col, "a Declare has no Optional or ParamArray parameters");
            ok = 0;
            continue;
        }
        if (pm->ty.k == TY_VARIANT || pm->ty.k == TY_OBJECT || (pm->ty.k == TY_UDT && !i_dll_udt(pm->ty.udt) && !pm->ty.udt->dll))
        {
            em_err(&cc, pm->line, pm->col, "a Declare takes numbers, Booleans, Dates, Strings and Types of numbers: not '%s'", pm->name);
            ok = 0;
            continue;
        }
        if (pm->ty.k == TY_UDT && !pm->ty.arr && pm->ty.udt->dll)
        {
            /* the copy C's way, and back after the call; ByVal 0& sends NULL */
            const char *u = pm->ty.udt->cname;
            ft = ar_printf(nb, "struct %s__dll *", u);
            arg = ar_printf(nb, "_p%d", i);
            buf_printf(&pre, "    struct %s__dll _u%d, *_p%d = NULL;\n    if (%s != NULL)\n        %s__todll(%s, &_u%d), _p%d = &_u%d;\n", u, i, i, cn, u, cn, i, i, i);
            buf_printf(&post, "    if (%s != NULL)\n        %s__fromdll(%s, &_u%d);\n", cn, u, cn, i);
        }
        else if (pm->ty.any)
        {
            /* the caller's GxAny: a String's ANSI bytes (copied back), an address or a value */
            ft = pm->byval ? "intptr_t" : "void *";
            arg = ar_printf(nb, pm->byval ? "(intptr_t)_a%d" : "_a%d", i);
            buf_printf(&pre, "    void *_a%d = %s->s != NULL ? (void *)gx_ansi(*%s->s) : %s->p;\n", i, cn, cn, cn);
            buf_printf(&post, "    if (%s->s != NULL)\n        gx_unansi(%s->s, (char *)_a%d);\n", cn, cn, i);
        }
        else if (pm->ansi)
        {
            /* ByVal 0& sends NULL */
            ft = "char *";
            arg = ar_printf(nb, "_a%d", i);
            buf_printf(&pre, "    char *_a%d = %s != NULL ? gx_ansi(*%s) : NULL;\n", i, cn, cn);
            buf_printf(&post, "    if (%s != NULL)\n        gx_unansi(%s, _a%d);\n", cn, cn, i);
        }
        else if (!pm->byval)
        {
            ft = ar_printf(nb, "%s *", i_ct(pm->ty));
        }
        else if (pm->ty.ptr)
        {
            ft = "intptr_t";
            arg = ar_printf(nb, "(intptr_t)%s", cn);
        }
        else
        {
            ft = i_ct(pm->ty);
        }
        buf_printf(&ftypes, "%s%s", i > 0 ? ", " : "", ft);
        buf_printf(&args, "%s%s", i > 0 ? ", " : "", arg);
    }

    if (ok)
    {
        buf_printf(out, "\nstatic void *%s__dll;\n\n#line %d \"%s\"\n", p->cname, p->line, mod->file);
        i_signature(nb, out, p, NULL, 0);
        buf_printf(out, "\n{\n    typedef %s(%s *_F)(%s);\n", rtype, p->cdecl ? "GX_CDECL" : "GX_STDCALL", ftypes.p != NULL ? ftypes.p : "void");
        buf_printf(out, "    _F _f = (_F)gx_dllproc(&%s__dll, \"%s\", \"%s\");\n", p->cname, i_cquote(nb, p->lib), i_cquote(nb, p->alias != NULL ? p->alias : p->name));
        if (mod->is_class)
            buf_add(out, "    (void)Me;\n");
        if (pre.p != NULL)
            buf_add(out, pre.p);
        buf_printf(out, "    %s_f(%s);\n", p->is_func ? ar_printf(nb, "%s _r = ", rtype) : "", args.p != NULL ? args.p : "");
        buf_add(out, "    gx_dllerr();\n");
        if (post.p != NULL)
            buf_add(out, post.p);
        if (p->is_func && p->ret.k == TY_BOOLEAN)
            buf_add(out, "    return GX_B(_r);\n");
        else if (p->is_func)
            buf_printf(out, "    return (%s)_r;\n", i_ct(p->ret));
        buf_add(out, "}\n");
    }
    buf_free(&ftypes);
    buf_free(&args);
    buf_free(&pre);
    buf_free(&post);
}

/*---------------------------------------------------------------------------*/

static void i_proc(NBasic *nb, Module *mod, Proc *p, Buf *out, Buf *lits, int *nlits, Vec *litkeys)
{
    Ctx ctx;
    const char *vq;
    int i, ok = 1, entered;
    size_t head = 0, tail = 0;
    if (p->lib != NULL)
    {
        i_dllproc(nb, mod, p, out);
        return;
    }
    memset(&ctx, 0, sizeof(ctx));
    ctx.nb = nb;
    ctx.mod = mod;
    ctx.proc = p;
    ctx.locals = ar_alloc(nb, sizeof(Scope));
    ctx.lits = lits;
    ctx.nlits = nlits;
    ctx.litkeys = litkeys;
    ctx.onerr = i_has_onerror(&p->body);
    ctx.volatile_ = ctx.onerr;
    vq = ctx.volatile_ ? "volatile " : "";
    if (mod->is_class)
    {
        Sym *me = i_newsym(&ctx, SY_VAR, "Me", p->line, p->col);
        me->ty.k = TY_OBJECT;
        me->ty.cls = mod;
        me->storage = SV_BYVAL;
        me->cname = "Me";
        scope_add(ctx.locals, me);
    }

    for (i = 0; i < p->params.n; ++i)
    {
        Param *pm = p->params.p[i];
        Sym *s;
        if (scope_find(ctx.locals, pm->name) != NULL || gx_eq(pm->name, p->name))
        {
            em_err(&ctx, pm->line, pm->col, "'%s' is declared twice", pm->name);
            ok = 0;
            continue;
        }
        if (pm->ty.k == TY_UDT && pm->ty.udt == NULL)
        {
            ok = 0;
            continue;
        }
        s = i_newsym(&ctx, SY_VAR, pm->name, pm->line, pm->col);
        s->ty = pm->ty;
        s->storage = pm->ty.arr ? SV_BYREF : (pm->byval ? SV_BYVAL : SV_BYREF);
        s->cname = i_cname(nb, pm->name);
        scope_add(ctx.locals, s);
        if (pm->byval && pm->ty.k == TY_STRING)
        {
            buf_printf(&ctx.prologue, "    %s = gx_sref(%s);\n", s->cname, s->cname);
            buf_printf(&ctx.epilogue, "    gx_sfree(&%s);\n", s->cname);
        }
        if (pm->byval && pm->ty.k == TY_OBJECT && !pm->ty.arr)
        {
            buf_printf(&ctx.prologue, "    gx_oref((GxObj *)%s);\n", s->cname);
            buf_printf(&ctx.epilogue, "    gx_ofree((GxObj **)&%s);\n", s->cname);
        }
        if (pm->byval && pm->ty.k == TY_VARIANT && !pm->ty.arr)
        {
            buf_printf(&ctx.prologue, "    {\n        GxVar _c = {0};\n        gx_vset(&_c, %s);\n        %s = _c;\n    }\n", s->cname, s->cname);
            buf_printf(&ctx.epilogue, "    gx_vfree(&%s);\n", s->cname);
        }
    }

    if (p->is_func)
    {
        Sym *s = i_newsym(&ctx, SY_VAR, p->name, p->line, p->col);
        s->ty = p->ret;
        s->storage = SV_RET;
        s->cname = i_cname(nb, p->name);
        scope_add(ctx.locals, s);
        if (p->ret.arr)
        {
            buf_printf(&ctx.decls, "    GxArray *%s%s = NULL;\n", vq, s->cname);
        }
        else if (p->ret.k == TY_OBJECT)
        {
            buf_printf(&ctx.decls, "    %s %s%s = NULL;\n", i_ct(p->ret), vq, s->cname);
        }
        else if (p->ret.k == TY_UDT)
        {
            if (p->ret.udt == NULL)
                return;
            buf_printf(&ctx.decls, "    %s%s %s = {0};\n", vq, p->ret.udt->cname, s->cname);
            if (p->ret.udt->has_init)
                buf_printf(&ctx.prologue, "    %s__init(&%s);\n", p->ret.udt->cname, s->cname);
        }
        else
        {
            buf_printf(&ctx.decls, "    %s%s %s = %s;\n", vq, em_ctype(p->ret.k), s->cname, p->ret.k == TY_VARIANT ? "{0}" : "0");
        }
    }

    if (!ok)
        return;
    i_block(&ctx, &p->body);

    for (i = 0; i < ctx.labels_used.n; ++i)
    {
        Stmt *g = ctx.labels_used.p[i];
        int j, found = 0;
        for (j = 0; j < ctx.labels_defined.n && !found; ++j)
            found = gx_eq(((Stmt *)ctx.labels_defined.p[j])->label, g->label);
        if (!found)
            em_err(&ctx, g->line, g->col, "label not defined: '%s'", g->label);
    }

    buf_printf(out, "\n#line %d \"%s\"\n", p->line, mod->file);
    head = out->len;
    i_signature(nb, out, p, ctx.locals, ctx.volatile_);
    buf_add(out, "\n{\n");
    if (ctx.decls.p != NULL)
        buf_add(out, ctx.decls.p);
    if (ctx.need_b)
        buf_printf(out, "    %sint _b;\n", vq);
    for (i = 1; i <= ctx.ts_max; ++i)
        buf_printf(out, "    %sGxStr _t%d = NULL;\n", vq, i);
    for (i = 1; i <= ctx.ta_max; ++i)
        buf_printf(out, "    GxArray *%s_a%d = NULL;\n", vq, i);
    for (i = 1; i <= ctx.tv_max; ++i)
        buf_printf(out, "    %sGxVar _v%d = {0};\n", vq, i);
    for (i = 1; i <= ctx.to_max; ++i)
        buf_printf(out, "    GxObj *%s_o%d = NULL;\n", vq, i);
    if (ctx.gosubs > 0 || ctx.gosubs_pending)
        buf_add(out, "    int _gs[64];\n    volatile int _gsp = 0;\n");
    if (ctx.onerr)
        buf_add(out, "    GxFrame _fr;\n    volatile int _st = 0;\n");
    if (ctx.prologue.p != NULL)
        buf_add(out, ctx.prologue.p);
    for (i = 1; i <= ctx.ts_max; ++i)
        buf_printf(&ctx.epilogue, "    gx_sfree(&_t%d);\n", i);
    for (i = 1; i <= ctx.ta_max; ++i)
        buf_printf(&ctx.epilogue, "    gx_afree(&_a%d);\n", i);
    for (i = 1; i <= ctx.tv_max; ++i)
        buf_printf(&ctx.epilogue, "    gx_vfree(&_v%d);\n", i);
    for (i = 1; i <= ctx.to_max; ++i)
        buf_printf(&ctx.epilogue, "    gx_ofree(&_o%d);\n", i);
    {
        /* (its result too, which its own end gives back) */
        Buf all = {NULL, 0, 0};
        const char *ret = i_cname(nb, p->name);
        if (ctx.epilogue.p != NULL)
            buf_add(&all, ctx.epilogue.p);
        if (p->is_func && p->ret.arr)
            buf_printf(&all, "    gx_afree(&%s);\n", ret);
        else if (p->is_func && p->ret.k == TY_STRING)
            buf_printf(&all, "    gx_sfree(&%s);\n", ret);
        else if (p->is_func && p->ret.k == TY_VARIANT)
            buf_printf(&all, "    gx_vfree(&%s);\n", ret);
        else if (p->is_func && p->ret.k == TY_OBJECT)
            buf_printf(&all, "    gx_ofree(&%s);\n", ret);
        else if (p->is_func && p->ret.k == TY_UDT)
            buf_printf(&all, "    %s__free(&%s);\n", p->ret.udt->cname, ret);
        entered = i_enter(out, all.p, "    ");
        buf_free(&all);
    }
    if (ctx.onerr)
        buf_add(out, "    gx_try(&_fr);\n    if (setjmp(_fr.jb) != 0)\n        goto _onerr;\n");
    /* The function's start on the Sub's line, its end on End Sub's */
    i_relines(out, head, p->line, mod->file);
    if (ctx.body.p != NULL)
        buf_add(out, ctx.body.p);
    buf_printf(out, "#line %d \"%s\"\n", p->endline, mod->file);
    tail = out->len;
    if (ctx.gosubs > 0 || ctx.gosubs_pending)
    {
        buf_add(out, "    goto _exit;\n_return:\n    if (_gsp == 0)\n        gx_err(3);\n    switch (_gs[--_gsp])\n    {\n");
        for (i = 1; i <= ctx.gosubs; ++i)
            buf_printf(out, "    case %d:\n        goto _gs%d;\n", i, i);
        buf_add(out, "    }\n");
    }
    if (ctx.onerr)
        i_onerr_dispatch(&ctx, out);
    buf_add(out, "_exit:;\n");
    if (ctx.onerr)
        buf_add(out, "    gx_untry(&_fr);\n");
    if (entered)
        buf_add(out, "    gx_leave(&_l);\n");
    if (ctx.epilogue.p != NULL)
        buf_add(out, ctx.epilogue.p);
    if (p->is_func)
        buf_printf(out, "    return %s;\n", i_cname(nb, p->name));
    buf_add(out, "}\n");
    i_relines(out, tail, p->endline, mod->file);

    buf_free(&ctx.decls);
    buf_free(&ctx.prologue);
    buf_free(&ctx.epilogue);
    buf_free(&ctx.body);
}

/*---------------------------------------------------------------------------*/

static int i_declare(NBasic *nb, Module *mod, Sym *s, int pub)
{
    Ctx cc;
    Sym *o = scope_find(mod->scope, s->name);
    i_constctx(&cc, nb, mod);
    if (o != NULL)
    {
        em_err(&cc, s->line, s->col, "'%s' is declared twice in module %s", s->name, mod->name);
        return 0;
    }
    s->pub = pub;
    scope_add(mod->scope, s);
    if (pub)
    {
        Sym *g = ar_alloc(nb, sizeof(Sym));
        *g = *s;
        g->alias = s;
        g->next = NULL;
        scope_add(&nb->globals, g);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/* Every module's names, before any type is worked out */
/* The first of a form's controls named name (a control array's first element) */
static FCtl *i_first_ctl(Module *mod, const char *name)
{
    int i;
    for (i = 0; i < mod->fctls.n; ++i)
    {
        FCtl *c = mod->fctls.p[i];
        if (gx_eq(c->name, name))
            return c;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* (A13 V7) The user control a control of a form's is one of */
static Module *i_ucmod(NBasic *nb, const char *name)
{
    int i;
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *m = nb->modules.p[i];
        if (m->uc && gx_eq(m->name, name))
            return m;
    }
    return NULL;
}

/* Is one of of's in mod, or in one that is in mod? */
static int i_uc_inside(NBasic *nb, const Module *mod, const Module *of, int depth)
{
    int i;
    for (i = 0; i < mod->fctls.n && depth < 64; ++i)
    {
        const FCtl *c = mod->fctls.p[i];
        const Module *m = c->uctl != NULL ? i_ucmod(nb, c->uctl) : NULL;
        if (m != NULL && (m == of || i_uc_inside(nb, m, of, depth + 1)))
            return 1;
    }
    return 0;
}

static void i_symbols(NBasic *nb, Module *mod)
{
    Ctx cc;
    int i, j;
    i_constctx(&cc, nb, mod);

    for (i = 0; i < mod->fctls.n; ++i)
    {
        FCtl *c = mod->fctls.p[i];
        Sym *s = NULL;
        if (c->uctl != NULL)
        {
            c->uc = i_ucmod(nb, c->uctl);
            if (c->uc == NULL)
                em_err(&cc, 1, 1, "'%s' on %s is a user control %s, which the program has not (%s.ctl)", c->name, mod->name, c->uctl, c->uctl);
            else if (mod->uc && (c->uc == mod || i_uc_inside(nb, c->uc, mod, 0)))
                em_err(&cc, 1, 1, "the user control %s would be in itself ('%s')", mod->name, c->name);
        }
        /* A control array: one name */
        if (i_first_ctl(mod, c->name) != c)
            continue;
        s = i_newsym(&cc, SY_VAR, c->name, c->line, 1);
        s->ty.k = TY_OBJECT;
        s->storage = SV_FIELD;
        s->cname = ar_printf(nb, "c_%s", c->name);
        if (c->uc != NULL && c->index == 0)
        {
            /* (what the program has of a user control is its class's object; an array gives those by itself) */
            s->ty.cls = c->uc;
            s->cname = ar_printf(nb, "u_%s", c->name);
        }
        if (i_declare(nb, mod, s, 0))
            s->pub = !mod->uc;
    }

    for (i = 0; i < mod->types.n; ++i)
    {
        Udt *u = mod->types.p[i];
        Sym *s = i_newsym(&cc, SY_TYPE, u->name, u->line, u->col);
        s->udt = u;
        u->cname = ar_printf(nb, "%s__%s", mod->name, u->name);
        i_declare(nb, mod, s, !u->is_private);
    }

    for (i = 0; i < mod->enums.n; ++i)
    {
        EnumDef *en = mod->enums.p[i];
        Sym *s = i_newsym(&cc, SY_ENUM, en->name, en->line, en->col);
        s->en = en;
        i_declare(nb, mod, s, !en->is_private);
        for (j = 0; j < en->members.n; ++j)
        {
            Decl *d = en->members.p[j];
            Sym *m = i_newsym(&cc, SY_ENUMMEM, d->name, d->line, d->col);
            m->en = en;
            m->decl = d;
            m->ty.k = TY_LONG;
            i_declare(nb, mod, m, !en->is_private);
        }
    }

    for (i = 0; i < mod->decls.n; ++i)
    {
        Stmt *st = mod->decls.p[i];
        for (j = 0; j < st->decls.n; ++j)
        {
            Decl *d = st->decls.p[j];
            Sym *s = i_newsym(&cc, st->kind == ST_CONST ? SY_CONST : SY_VAR, d->name, d->line, d->col);
            int pub = st->flag == SC_PUBLIC;
            s->decl = d;
            if (st->kind == ST_DIM)
            {
                s->ty = d->ty;
                s->storage = mod->is_class ? SV_FIELD : (pub ? SV_GLOBAL : SV_MODULE);
                s->cname = mod->is_class ? i_cname(nb, d->name) : ar_printf(nb, "%s_%s", mod->name, d->name);
                s->ndims = d->ndims > 0 ? d->ndims : -1;
                s->fixed = d->ndims > 0;
                s->autonew = d->isnew;
            }
            else
            {
                s->storage = SV_MODULE;
            }
            /* A class's names belong to its objects, not to the program */
            if (i_declare(nb, mod, s, pub && !mod->is_class))
                s->pub = pub;
        }
    }

    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        Sym *s;
        static const char *kinds[] = {"", "get", "let", "set"};
        p->cname = p->prop ? ar_printf(nb, "%s__%s_%s", mod->name, kinds[p->prop], p->name) : ar_printf(nb, "%s_%s", mod->name, p->name);
        if (p->prop)
        {
            /* Get, Let and Set of a property share its name */
            Sym *o = scope_find(mod->scope, p->name);
            if (o != NULL && o->kind == SY_PROC && (o->pget != NULL || o->plet != NULL || o->pset != NULL))
            {
                Proc **slot = p->prop == 1 ? &o->pget : (p->prop == 2 ? &o->plet : &o->pset);
                if (*slot != NULL)
                    em_err(&cc, p->line, p->col, "Property %s %s twice", kinds[p->prop], p->name);
                *slot = p;
                p->sym = o;
                if (p->prop == 1)
                    o->ty = p->ret;
                if (!p->is_private)
                    o->pub = 1;
                continue;
            }
        }
        s = i_newsym(&cc, SY_PROC, p->name, p->line, p->col);
        s->proc = p;
        s->cname = p->cname;
        s->ty = p->ret;
        if (p->prop == 1)
            s->pget = p;
        else if (p->prop == 2)
            s->plet = p;
        else if (p->prop == 3)
            s->pset = p;
        p->sym = s;
        if (i_declare(nb, mod, s, !p->is_private && !mod->is_class))
            s->pub = !p->is_private;
    }
}

/*---------------------------------------------------------------------------*/

/* The types every name of a module was given */
static void i_types(NBasic *nb, Module *mod)
{
    Ctx cc;
    int i, j;
    i_constctx(&cc, nb, mod);
    for (i = 0; i < mod->implements.n; ++i)
    {
        Tok *t = mod->implements.p[i];
        Sym *m = i_global(&cc, t->text, 0, 0, 1);
        if (!mod->is_class)
            em_err(&cc, t->line, t->col, "Implements goes in a class");
        else if (m == NULL || m->mod == NULL || !m->mod->is_class || m->mod == mod)
            em_err(&cc, t->line, t->col, "'%s' is not a class to implement", t->text);
        else
        {
            m->mod->is_iface = 1;
            vec_push(nb, &mod->ifaces, m->mod);
        }
    }
    for (i = 0; i < mod->types.n; ++i)
    {
        Udt *u = mod->types.p[i];
        i_udt_ready(&cc, u, u->line, u->col);
    }

    for (i = 0; i < mod->decls.n; ++i)
    {
        Stmt *st = mod->decls.p[i];
        if (st->kind != ST_DIM)
            continue;
        for (j = 0; j < st->decls.n; ++j)
        {
            Decl *d = st->decls.p[j];
            Sym *s = scope_find(mod->scope, d->name);
            if (i_resolve(&cc, &d->ty, d->line, d->col, d->name) && s != NULL && s->decl == d)
            {
                s->ty = d->ty;
                if (d->isnew && !i_newable(d->ty))
                    em_err(&cc, d->line, d->col, "As New takes a class");
                if (d->withevents)
                {
                    if (d->ty.k == TY_OBJECT && d->ty.cls == NULL && !d->ty.arr)
                    {
                        s->wctl = i_eventctl(nb, d);    /* (A13 V4) a control's: As CommandButton */
                        s->wlib = s->wctl == NULL ? i_eventlib(d->ty.tname) : NULL;
                    }
                    if (d->ty.k != TY_OBJECT || d->ty.arr || (d->ty.cls == NULL && s->wctl == NULL && s->wlib == NULL))
                        em_err(&cc, d->line, d->col, "WithEvents takes a class or a control's type");
                    else
                        s->withevents = 1;
                }
            }
        }
    }

    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        if (p->is_func)
            i_resolve(&cc, &p->ret, p->line, p->col, p->name);
        if (p->prop == 1 && p->sym->pget == p)
            p->sym->ty = p->ret;
        cc.anyok = p->lib != NULL;
        for (j = 0; j < p->params.n; ++j)
        {
            Param *pm = p->params.p[j];
            if (i_resolve(&cc, &pm->ty, pm->line, pm->col, pm->name) && pm->ty.k == TY_UDT && pm->byval && !pm->ty.arr)
                em_err(&cc, pm->line, pm->col, "a Type is passed ByRef: '%s' can't be ByVal", pm->name);
        }
        cc.anyok = 0;
        if (p->sym->proc == p)
            p->sym->ty = p->sym->pget != NULL ? p->sym->pget->ret : p->ret;
    }
}

/*---------------------------------------------------------------------------*/

/* The elements of a fixed array member (constant bounds, checked by i_udt_ready) */
static int64_t i_dll_count(NBasic *nb, Udt *u, Decl *d)
{
    Ctx cc;
    int64_t n = 1;
    int j;
    i_constctx(&cc, nb, u->mod);
    for (j = 0; j < d->ndims; ++j)
    {
        X lo = d->bounds[j].lo != NULL ? em_conv(&cc, em_ex(&cc, d->bounds[j].lo), TY_LONG, d->line, d->col) : em_int(&cc, u->mod->option_base, TY_LONG);
        X hi = em_conv(&cc, em_ex(&cc, d->bounds[j].hi), TY_LONG, d->line, d->col);
        if (lo.ok && hi.ok && lo.isconst && hi.isconst && hi.cv.i >= lo.cv.i)
            n *= hi.cv.i - lo.cv.i + 1;
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* The copy a DLL gets of a Type, and back: Name__todll, Name__fromdll */
static void i_udt_dll_functions(NBasic *nb, Buf *out, Udt *u)
{
    Buf to = {NULL, 0, 0}, from = {NULL, 0, 0};
    int i;
    for (i = 0; i < u->members.n; ++i)
    {
        Decl *d = u->members.p[i];
        const char *m = i_cname(nb, d->name);
        if (d->ndims > 0)
        {
            buf_printf(&to, "    if (s->%s != NULL)\n        memcpy(d->%s, s->%s->data, sizeof(d->%s));\n", m, m, m, m);
            buf_printf(&from, "    if (s->%s != NULL)\n        memcpy(s->%s->data, d->%s, sizeof(d->%s));\n", m, m, m, m);
        }
        else if (d->ty.k == TY_STRING && d->ty.fixlen > 0)
        {
            buf_printf(&to, "    gx_ansifix(d->%s, s->%s, %d);\n", m, m, d->ty.fixlen);
            buf_printf(&from, "    gx_unansifix(&s->%s, d->%s, %d);\n", m, m, d->ty.fixlen);
        }
        else if (d->ty.k == TY_STRING)
        {
            buf_printf(&to, "    d->%s = gx_ansi(s->%s);\n", m, m);
            buf_printf(&from, "    gx_unansi(&s->%s, d->%s);\n", m, m);
        }
        else if (d->ty.k == TY_UDT && d->ty.udt->dll)
        {
            buf_printf(&to, "    %s__todll(&s->%s, &d->%s);\n", d->ty.udt->cname, m, m);
            buf_printf(&from, "    %s__fromdll(&s->%s, &d->%s);\n", d->ty.udt->cname, m, m);
        }
        else
        {
            buf_printf(&to, "    d->%s = %ss->%s;\n", m, d->ty.ptr ? "(intptr_t)" : "", m);
            buf_printf(&from, "    s->%s = %sd->%s;\n", m, d->ty.ptr ? "(int64_t)" : "", m);
        }
    }
    buf_printf(out, "\nvoid %s__todll(const %s *s, struct %s__dll *d)\n{\n    memset(d, 0, sizeof(*d));\n%s}\n", u->cname, u->cname, u->cname, to.p != NULL ? to.p : "");
    buf_printf(out, "\nvoid %s__fromdll(%s *s, struct %s__dll *d)\n{\n%s}\n", u->cname, u->cname, u->cname, from.p != NULL ? from.p : "");
    buf_free(&to);
    buf_free(&from);
}

/*---------------------------------------------------------------------------*/

/* A Type's struct, in the header */
static void i_udt_struct(NBasic *nb, Buf *header, Udt *u)
{
    int i;
    buf_add(header, "typedef struct\n{\n");
    for (i = 0; i < u->members.n; ++i)
    {
        Decl *d = u->members.p[i];
        if (d->ty.arr)
            buf_printf(header, "    GxArray *%s;\n", i_cname(nb, d->name));
        else
            buf_printf(header, "    %s %s;\n", i_ct(d->ty), i_cname(nb, d->name));
    }
    buf_printf(header, "} %s;\n", u->cname);
    buf_printf(header, "void %s__init(%s *p);\nvoid %s__free(%s *p);\nvoid %s__copy(%s *d, const %s *s);\nextern const GxOps %s__ops;\n", u->cname, u->cname, u->cname,
               u->cname, u->cname, u->cname, u->cname, u->cname);
    buf_printf(header, "void %s__fput(int32_t ch, int32_t pos, const %s *p);\nvoid %s__fget(int32_t ch, int32_t pos, %s *p);\n\n", u->cname, u->cname, u->cname, u->cname);
    if (u->dll)
    {
        /* For a DLL: String * n as n ANSI bytes, a String as ANSI bytes' address, fixed arrays inside, LongPtr pointer-sized */
        buf_printf(header, "struct %s__dll\n{\n", u->cname);
        for (i = 0; i < u->members.n; ++i)
        {
            Decl *d = u->members.p[i];
            const char *m = i_cname(nb, d->name);
            const char *t = d->ty.k == TY_STRING ? (d->ty.fixlen > 0 ? "char" : "char *")
                                                 : (d->ty.k == TY_UDT ? (d->ty.udt->dll && d->ndims < 0 ? ar_printf(nb, "struct %s__dll", d->ty.udt->cname) : d->ty.udt->cname)
                                                                      : (d->ty.ptr ? "intptr_t" : em_ctype(d->ty.k)));
            if (d->ty.k == TY_STRING && d->ty.fixlen > 0)
                buf_printf(header, "    char %s[%d];\n", m, d->ty.fixlen);
            else if (d->ndims > 0)
                buf_printf(header, "    %s %s[%lld];\n", t, m, (long long)i_dll_count(nb, u, d));
            else
                buf_printf(header, "    %s %s;\n", t, m);
        }
        buf_printf(header, "};\nvoid %s__todll(const %s *s, struct %s__dll *d);\nvoid %s__fromdll(%s *s, struct %s__dll *d);\n\n", u->cname, u->cname, u->cname, u->cname,
                   u->cname, u->cname);
    }
}

/*---------------------------------------------------------------------------*/

/* What a Type's values need: fixed arrays made, things held released, deep copies */
static void i_udt_functions(Ctx *cc, Buf *out, Udt *u)
{
    NBasic *nb = cc->nb;
    Buf init = {NULL, 0, 0}, fr = {NULL, 0, 0}, cp = {NULL, 0, 0}, fput = {NULL, 0, 0}, fget = {NULL, 0, 0};
    int i;
    for (i = 0; i < u->members.n; ++i)
    {
        Decl *d = u->members.p[i];
        const char *m = i_cname(nb, d->name);
        /* Put and Get of the record: the members one after the other, as VB6 writes them */
        const char *pos = i == 0 ? "pos" : "0";
        if (d->ty.arr)
        {
            buf_printf(&fput, "    gx_puta(ch, %s, p->%s);\n", pos, m);
            buf_printf(&fget, "    gx_geta(ch, %s, p->%s);\n", pos, m);
        }
        else if (d->ty.k == TY_UDT)
        {
            buf_printf(&fput, "    %s__fput(ch, %s, &p->%s);\n", d->ty.udt->cname, pos, m);
            buf_printf(&fget, "    %s__fget(ch, %s, &p->%s);\n", d->ty.udt->cname, pos, m);
        }
        else if (d->ty.k == TY_STRING && d->ty.fixlen > 0)
        {
            buf_printf(&fput, "    gx_putfix(ch, %s, p->%s, %d);\n", pos, m, d->ty.fixlen);
            buf_printf(&fget, "    gx_getfix(ch, %s, &p->%s, %d);\n", pos, m, d->ty.fixlen);
            buf_printf(&init, "    gx_sfixinit(&p->%s, %d);\n", m, d->ty.fixlen);
        }
        else if (d->ty.k == TY_STRING)
        {
            buf_printf(&fput, "    gx_putvs(ch, %s, p->%s);\n", pos, m);
            buf_printf(&fget, "    gx_getvs(ch, %s, &p->%s);\n", pos, m);
        }
        else if (d->ty.k == TY_VARIANT || d->ty.k == TY_OBJECT)
        {
            buf_add(&fput, "    gx_err(458);\n");
            buf_add(&fget, "    gx_err(458);\n");
        }
        else
        {
            buf_printf(&fput, "    gx_put(ch, %s, &p->%s, sizeof(p->%s));\n", pos, m, m);
            buf_printf(&fget, "    gx_get(ch, %s, &p->%s, sizeof(p->%s));\n", pos, m, m);
        }
        if (d->ty.arr)
        {
            if (d->ndims > 0)
            {
                const char *dim = i_adim(cc, ar_printf(nb, "p->%s", m), d);
                if (dim != NULL)
                    buf_printf(&init, "    %s\n", dim);
            }
            buf_printf(&fr, "    gx_afree(&p->%s);\n", m);
            buf_printf(&cp, "    gx_acopyx(&d->%s, s->%s);\n", m, m);
        }
        else if (d->ty.k == TY_UDT)
        {
            if (d->ty.udt->has_init)
                buf_printf(&init, "    %s__init(&p->%s);\n", d->ty.udt->cname, m);
            buf_printf(&fr, "    %s__free(&p->%s);\n", d->ty.udt->cname, m);
            buf_printf(&cp, "    %s__copy(&d->%s, &s->%s);\n", d->ty.udt->cname, m, m);
        }
        else if (d->ty.k == TY_STRING)
        {
            buf_printf(&fr, "    gx_sfree(&p->%s);\n", m);
            buf_printf(&cp, "    gx_sset(&d->%s, s->%s);\n", m, m);
        }
        else if (d->ty.k == TY_VARIANT)
        {
            buf_printf(&fr, "    gx_vfree(&p->%s);\n", m);
            buf_printf(&cp, "    gx_vset(&d->%s, s->%s);\n", m, m);
        }
        else if (d->ty.k == TY_OBJECT)
        {
            buf_printf(&fr, "    gx_ofree((GxObj **)&p->%s);\n", m);
            buf_printf(&cp, "    gx_oset((GxObj **)&d->%s, (GxObj *)s->%s);\n", m, m);
        }
        else
        {
            buf_printf(&cp, "    d->%s = s->%s;\n", m, m);
        }
    }
    buf_printf(out, "\nvoid %s__init(%s *p)\n{\n    (void)p;\n%s}\n", u->cname, u->cname, init.p != NULL ? init.p : "");
    buf_printf(out, "\nvoid %s__free(%s *p)\n{\n    (void)p;\n%s}\n", u->cname, u->cname, fr.p != NULL ? fr.p : "");
    buf_printf(out, "\nvoid %s__copy(%s *d, const %s *s)\n{\n    if (d == s)\n        return;\n%s}\n", u->cname, u->cname, u->cname, cp.p != NULL ? cp.p : "");
    buf_printf(out, "\nconst GxOps %s__ops = {(void (*)(void *))%s__init, (void (*)(void *))%s__free, (void (*)(void *, const void *))%s__copy};\n", u->cname, u->cname,
               u->cname, u->cname);
    buf_printf(out, "\nvoid %s__fput(int32_t ch, int32_t pos, const %s *p)\n{\n%s}\n", u->cname, u->cname, fput.p != NULL ? fput.p : "");
    buf_printf(out, "\nvoid %s__fget(int32_t ch, int32_t pos, %s *p)\n{\n%s}\n", u->cname, u->cname, fget.p != NULL ? fget.p : "");
    if (u->dll)
        i_udt_dll_functions(nb, out, u);
    buf_free(&init);
    buf_free(&fr);
    buf_free(&cp);
    buf_free(&fput);
    buf_free(&fget);
}

/*---------------------------------------------------------------------------*/

static void i_module(NBasic *nb, Module *mod, Buf *header)
{
    Buf out = {NULL, 0, 0}, procs = {NULL, 0, 0}, lits = {NULL, 0, 0}, vars = {NULL, 0, 0}, init = {NULL, 0, 0}, term = {NULL, 0, 0}, types = {NULL, 0, 0},
        hand = {NULL, 0, 0};
    Vec keys = {NULL, 0, 0};
    int nlits = 0, i, j;
    Ctx cc;
    i_constctx(&cc, nb, mod);
    cc.lits = &lits;
    cc.nlits = &nlits;
    cc.litkeys = &keys;

    for (i = 0; i < mod->types.n; ++i)
    {
        Udt *u = mod->types.p[i];
        if (u->state == 2)
            i_udt_functions(&cc, &types, u);
    }

    for (i = 0; i < mod->decls.n; ++i)
    {
        Stmt *st = mod->decls.p[i];
        for (j = 0; j < st->decls.n; ++j)
        {
            Decl *d = st->decls.p[j];
            Sym *s = scope_find(mod->scope, d->name);
            if (s == NULL || s->decl != d)
                continue;
            if (st->kind == ST_CONST)
            {
                i_constval(&cc, s, d->line, d->col);
                continue;
            }
            if (s->ty.k == TY_UDT && s->ty.udt == NULL)
                continue;
            if (s->ty.arr)
            {
                buf_printf(&vars, "GxArray *%s = NULL;\n", s->cname);
                buf_printf(header, "extern GxArray *%s;\n", s->cname);
                buf_printf(&term, "    gx_afree(&%s);\n", s->cname);
                if (d->ndims > 0)
                {
                    const char *dim = i_adim(&cc, s->cname, d);
                    if (dim != NULL)
                        buf_printf(&init, "    %s\n", dim);
                }
            }
            else if (s->ty.k == TY_OBJECT)
            {
                buf_printf(&vars, "%s %s = NULL;\n", i_ct(s->ty), s->cname);
                buf_printf(header, "extern %s %s;\n", i_ct(s->ty), s->cname);
                if (s->withevents)
                    buf_printf(&term, "    gx_wire((GxObj **)&%s, NULL, NULL, NULL, 0);\n", s->cname);
                else
                    buf_printf(&term, "    gx_ofree((GxObj **)&%s);\n", s->cname);
            }
            else if (s->ty.k == TY_UDT)
            {
                Udt *u = s->ty.udt;
                buf_printf(&vars, "%s %s = {0};\n", u->cname, s->cname);
                buf_printf(header, "extern %s %s;\n", u->cname, s->cname);
                if (u->has_init)
                    buf_printf(&init, "    %s__init(&%s);\n", u->cname, s->cname);
                buf_printf(&term, "    %s__free(&%s);\n", u->cname, s->cname);
            }
            else
            {
                buf_printf(&vars, "%s %s = %s;\n", em_ctype(s->ty.k), s->cname, s->ty.k == TY_VARIANT ? "{0}" : "0");
                buf_printf(header, "extern %s %s;\n", em_ctype(s->ty.k), s->cname);
                if (s->ty.k == TY_STRING && s->ty.fixlen > 0)
                    buf_printf(&init, "    gx_sfixinit(&%s, %d);\n", s->cname, s->ty.fixlen);
                if (s->ty.k == TY_STRING)
                    buf_printf(&term, "    gx_sfree(&%s);\n", s->cname);
                if (s->ty.k == TY_VARIANT)
                    buf_printf(&term, "    gx_vfree(&%s);\n", s->cname);
            }
        }
    }

    i_handlers(nb, mod, header, &hand, &lits, &nlits, &keys);
    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        i_signature(nb, header, p, NULL, 0);
        buf_add(header, ";\n");
        i_proc(nb, mod, p, &procs, &lits, &nlits, &keys);
    }
    buf_printf(header, "void %s__init(void);\nvoid %s__term(void);\n", mod->name, mod->name);
    i_thunks(nb, mod, &procs);

    buf_printf(&out, "/* Made by gxBasic from %s: changes here are lost */\n\n#include \"gxprog.h\"\n\n", mod->file);
    if (lits.p != NULL)
        buf_printf(&out, "%s\n", lits.p);
    if (vars.p != NULL)
        buf_printf(&out, "%s", vars.p);
    if (types.p != NULL)
        buf_add(&out, types.p);
    if (hand.p != NULL)
        buf_add(&out, hand.p);
    buf_printf(&out, "\nvoid %s__init(void)\n{\n%s}\n", mod->name, init.p != NULL ? init.p : "");
    buf_printf(&out, "\n/* At the end, so GXRT_LEAKS=1 counts only what was lost */\nvoid %s__term(void)\n{\n%s}\n", mod->name, term.p != NULL ? term.p : "");
    if (procs.p != NULL)
        buf_add(&out, procs.p);
    gx_output(nb, ar_printf(nb, "%s.c", mod->name), &out);
    buf_free(&out);
    buf_free(&procs);
    buf_free(&lits);
    buf_free(&vars);
    buf_free(&init);
    buf_free(&term);
    buf_free(&types);
    buf_free(&hand);
}

/*---------------------------------------------------------------------------*/

/* (A13 V4) A control's events (i_CTL_EVENTS, below), for WithEvents x As CommandButton: how many there are; event k's
 * name and arguments, 0 when c has it not */
static int i_ctlevents(void);
static int i_ctlevent(const FCtl *c, int k, const char **name, int *nargs, const char **args);
static int i_handler_fits(const Proc *p, int want, int object);
static int i_is_vb_event(const char *name);

static int i_event_index(Module *mod, Proc *ev)
{
    int i;
    for (i = 0; i < mod->events.n; ++i)
    {
        if (mod->events.p[i] == ev)
            return i;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

/* An Event's handler h as a GxHandler: a function that turns the Variants into its parameters, and back what is ByRef */
static void i_handler_fn(NBasic *nb, Module *mod, const Proc *h, const char *hname, Buf *out, Buf *lits, int *nlits, Vec *litkeys)
{
    Ctx ctx;
    Buf call = {NULL, 0, 0};
    int m, x;
    memset(&ctx, 0, sizeof(ctx));
    ctx.nb = nb;
    ctx.mod = mod;
    ctx.locals = ar_alloc(nb, sizeof(Scope));
    ctx.lits = lits;
    ctx.nlits = nlits;
    ctx.litkeys = litkeys;
    buf_printf(&call, "%s(%s", h->cname, mod->is_class ? "Me" : "");
    for (m = 0; m < h->params.n; ++m)
    {
        Param *pm = h->params.p[m];
        const char *init = pm->ty.k == TY_VARIANT ? "{0}" : (pm->ty.k == TY_OBJECT || pm->ty.k == TY_STRING ? "NULL" : "0");
        X loc = em_value(pm->ty.k, ar_printf(nb, "_i%d", m));
        loc.ty = pm->ty;
        loc.lv = 1;
        buf_printf(&ctx.decls, "    %s _i%d = %s;\n", i_ct(pm->ty), m, init);
        if (pm->ty.k == TY_OBJECT)
            em_setx(&ctx, loc, em_value(TY_VARIANT, ar_printf(nb, "args[%d]", m)), h->line, h->col);
        else if (pm->ty.k == TY_VARIANT)
            i_out(&ctx, "gx_vset(&_i%d, args[%d]);", m, m);
        else
            i_assign_to(&ctx, loc, em_value(TY_VARIANT, ar_printf(nb, "args[%d]", m)), h->line, h->col);
        i_release(&ctx);
        buf_printf(&call, "%s%s_i%d", (m > 0 || mod->is_class) ? ", " : "", pm->byval ? "" : "&", m);
    }
    buf_add(&call, ")");
    i_out(&ctx, "%s;", call.p);
    for (m = 0; m < h->params.n; ++m)
    {
        Param *pm = h->params.p[m];
        if (!pm->byval && pm->ty.k != TY_OBJECT)
        {
            X loc = em_value(pm->ty.k, ar_printf(nb, "_i%d", m)), bv;
            loc.ty = pm->ty;
            bv = em_conv(&ctx, loc, TY_VARIANT, h->line, h->col);
            if (bv.tmp != NULL)
            {
                i_out(&ctx, "%s;", bv.c);
                i_out(&ctx, "gx_vmove(&args[%d], &%s);", m, bv.tmp);
            }
            else
            {
                i_out(&ctx, "gx_vset(&args[%d], %s);", m, bv.c);
            }
            i_release(&ctx);
        }
        if (pm->ty.k == TY_STRING)
            i_out(&ctx, "gx_sfree(&_i%d);", m);
        else if (pm->ty.k == TY_VARIANT)
            i_out(&ctx, "gx_vfree(&_i%d);", m);
        else if (pm->ty.k == TY_OBJECT)
            i_out(&ctx, "gx_ofree((GxObj **)&_i%d);", m);
    }
    buf_printf(out, "\nstatic void %s__h_%s(void *owner, int32_t nargs, GxVar *args)\n{\n", mod->name, hname);
    if (mod->is_class)
        buf_printf(out, "    %s Me = (%s)owner;\n", mod->cptr, mod->cptr);
    else
        buf_add(out, "    (void)owner;\n");
    buf_add(out, "    (void)nargs;\n    (void)args;\n");
    if (ctx.decls.p != NULL)
        buf_add(out, ctx.decls.p);
    for (x = 1; x <= ctx.ts_max; ++x)
        buf_printf(out, "    GxStr _t%d = NULL;\n", x);
    for (x = 1; x <= ctx.tv_max; ++x)
        buf_printf(out, "    GxVar _v%d = {0};\n", x);
    for (x = 1; x <= ctx.to_max; ++x)
        buf_printf(out, "    GxObj *_o%d = NULL;\n", x);
    for (x = 1; x <= ctx.ta_max; ++x)
        buf_printf(out, "    GxArray *_a%d = NULL;\n", x);
    x = i_enter_args(out, h, 0, "    ");
    if (ctx.body.p != NULL)
        buf_add(out, ctx.body.p);
    buf_add(out, x ? "    gx_leave(&_l);\n}\n" : "}\n");
    buf_free(&call);
    buf_free(&ctx.decls);
    buf_free(&ctx.body);
}

/*---------------------------------------------------------------------------*/

/*
 * The handlers of a module's WithEvents variables: for each, a wrapper per Event that turns
 * the Variants into the handler's parameters (and back, ByRef), and its GxSinkDef table
 */
static void i_handlers(NBasic *nb, Module *mod, Buf *header, Buf *out, Buf *lits, int *nlits, Vec *litkeys)
{
    int i, j, k, nev;
    for (i = 0; i < mod->decls.n; ++i)
    {
        Stmt *st = mod->decls.p[i];
        if (st->kind != ST_DIM)
            continue;
        for (j = 0; j < st->decls.n; ++j)
        {
            Decl *d = st->decls.p[j];
            Sym *v = scope_find(mod->scope, d->name);
            Buf table = {NULL, 0, 0};
            Module *src;
            int count = 0;
            if (v == NULL || v->decl != d || !v->withevents)
                continue;
            src = v->ty.cls;
            nev = v->wctl != NULL ? i_ctlevents() : v->wlib != NULL ? (int)(sizeof(i_LIB_EVENTS) / sizeof(*i_LIB_EVENTS)) : src->events.n;
            for (k = 0; k < nev; ++k)
            {
                const char *evname, *evargs = NULL;
                int evn = 0;
                const char *hname;
                Sym *hs;
                if (v->wlib != NULL)
                {
                    if (!i_libevent(v->wlib, k, &evname, &evn, &evargs))
                        break;
                }
                else if (v->wctl == NULL)
                {
                    evname = ((Proc *)src->events.p[k])->name;
                    evn = ((Proc *)src->events.p[k])->params.n;
                }
                else if (!i_ctlevent(v->wctl, k, &evname, &evn, &evargs))
                    continue;
                hname = ar_printf(nb, "%s_%s", d->name, evname);
                hs = scope_find(mod->scope, hname);
                Proc *h;
                if (hs == NULL || hs->kind != SY_PROC)
                    continue;
                h = hs->proc;
                if (v->wctl != NULL && !i_handler_fits(h, evn, evn == 1 && strncmp(evargs, "Key", 3) != 0))
                {
                    Ctx cc;
                    i_constctx(&cc, nb, mod);
                    em_err(&cc, h->line, h->col, "%s takes %s", hname, evn == 0 ? "no parameters" : ar_printf(nb, "(%s)", evargs));
                    continue;
                }
                if (h->params.n != evn || h->is_func)
                {
                    Ctx cc;
                    i_constctx(&cc, nb, mod);
                    if (v->wlib != NULL)
                    {
                        em_err(&cc, h->line, h->col, "%s takes %s", hname, evn == 0 ? "no parameters" : ar_printf(nb, "(%s)", evargs));
                        continue;
                    }
                    em_err(&cc, h->line, h->col, "the handler %s must be a Sub with the %d parameters of the Event", hname, evn);
                    continue;
                }
                i_handler_fn(nb, mod, h, hname, out, lits, nlits, litkeys);
                buf_printf(&table, "%s{%d, %s__h_%s}", count > 0 ? ", " : "", k, mod->name, hname);
                count++;
            }
            if (count > 0)
                buf_printf(out, "\nstatic const GxSinkDef %s__s_%s[] = {%s};\n", mod->name, v->name, table.p);
            /* Set x = obj, here or in another module (a class's Public WithEvents): the handlers' owner is the object the
             * variable is in */
            buf_printf(header, "void %s__wire_%s(GxObj **var, GxObj *obj);\n", mod->name, v->name);
            buf_printf(out, "\nvoid %s__wire_%s(GxObj **var, GxObj *obj)\n{\n    gx_wire(var, obj, ", mod->name, v->name);
            if (v->storage == SV_FIELD)
                buf_printf(out, "(char *)var - offsetof(struct %s_s, %s), ", mod->name, v->cname);
            else
                buf_add(out, "NULL, ");
            if (count > 0)
                buf_printf(out, "%s__s_%s, %d);\n}\n", mod->name, v->name, count);
            else
                buf_add(out, "NULL, 0);\n}\n");
            buf_free(&table);
            /* (A13 V4) VB6's events this control has not got here: never called */
            for (k = 0; v->wctl != NULL && k < mod->procs.n; ++k)
            {
                Proc *p = mod->procs.p[k];
                size_t n = strlen(d->name);
                const char *event, *evname, *evargs;
                int e, evn;
                if (p->name == NULL || p->prop != 0 || p->lib != NULL || strlen(p->name) < n + 2 || p->name[n] != '_' || !gx_eq(ar_strndup(nb, p->name, n), d->name))
                    continue;
                event = p->name + n + 1;
                for (e = 0; e < nev && !(i_ctlevent(v->wctl, e, &evname, &evn, &evargs) && gx_eq(evname, event)); ++e)
                    ;
                if (e == nev && i_is_vb_event(event))
                    gx_warning(nb, mod, p->line, p->col, "%s is not called: '%s' (%s) has no %s event in gxBasic", p->name, d->name, v->wctl->name, event);
            }
        }
    }
}

/*---------------------------------------------------------------------------*/

/* (A13 V7) A form's handlers of its user controls' Events: Meter1_Changed(...), an array's with its Index first */
static void i_uc_handlers(NBasic *nb, Module *mod, Buf *out, Buf *lits, int *nlits, Vec *litkeys)
{
    Buf table = {NULL, 0, 0}, decl = {NULL, 0, 0};
    Ctx cc;
    int i, k;
    i_constctx(&cc, nb, mod);
    for (i = 0; i < mod->fctls.n; ++i)
    {
        FCtl *c = mod->fctls.p[i];
        int first = i_first_ctl(mod, c->name) == c, array = c->index > 0;
        for (k = 0; c->uc != NULL && k < c->uc->events.n; ++k)
        {
            const Proc *ev = c->uc->events.p[k];
            const char *hname = ar_printf(nb, "%s_%s", c->name, ev->name);
            Sym *hs = scope_find(mod->scope, hname);
            if (hs == NULL || hs->kind != SY_PROC || hs->proc->prop != 0)
                continue;
            if (first)
            {
                vec_push(nb, &mod->ucseen, hs->proc);
                if (hs->proc->is_func || hs->proc->params.n != ev->params.n + array)
                {
                    em_err(&cc, hs->line, hs->col, "the handler %s must be a Sub with %sthe %d parameters of %s's Event", hname, array ? "Index As Integer and " : "",
                           ev->params.n, c->uc->name);
                    continue;
                }
                i_handler_fn(nb, mod, hs->proc, hname, out, lits, nlits, litkeys);
                buf_printf(&decl, "static void %s__h_%s(void *owner, int32_t nargs, GxVar *args);\n", mod->name, hname);
            }
            buf_printf(&table, "%s    {%d, %d, %s__h_%s}", mod->nucevt > 0 ? ",\n" : "", i, k, mod->name, hname);
            mod->nucevt++;
        }
    }
    if (mod->nucevt > 0)
    {
        mod->ucevt = ar_printf(nb, "%s", table.p);
        mod->ucdecl = ar_printf(nb, "%s", decl.p != NULL ? decl.p : "");
    }
    buf_free(&table);
    buf_free(&decl);
}

/*---------------------------------------------------------------------------*/

/* The procedure of cls that implements Iface.member, NULL when there is none */
static int i_implements(Module *cls, Module *iface)
{
    int i;
    if (cls == NULL || iface == NULL)
        return 0;
    for (i = 0; i < cls->ifaces.n; ++i)
    {
        if (cls->ifaces.p[i] == iface)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

int em_implements(Module *cls, Module *iface)
{
    return i_implements(cls, iface);
}

/*---------------------------------------------------------------------------*/

/* Each public member of each interface: Iface_Member in cls */
static void i_check_ifaces(NBasic *nb, Module *mod)
{
    Ctx cc;
    int i, j;
    i_constctx(&cc, nb, mod);
    for (i = 0; i < mod->ifaces.n; ++i)
    {
        Module *in = mod->ifaces.p[i];
        for (j = 0; j < in->procs.n; ++j)
        {
            Proc *p = in->procs.p[j];
            Sym *s;
            if (p->is_private || gx_eq(p->name, "Class_Initialize") || gx_eq(p->name, "Class_Terminate"))
                continue;
            s = scope_find(mod->scope, ar_printf(nb, "%s_%s", in->name, p->name));
            if (s == NULL || s->kind != SY_PROC)
                em_err(&cc, 1, 1, "%s implements %s: %s_%s is missing", mod->name, in->name, in->name, p->name);
        }
    }
}

/*---------------------------------------------------------------------------*/

/* The names invoke takes for a member: its own, Iface.Member for an implementation, Class.Member of an interface */
static const char *i_names(NBasic *nb, Module *mod, const char *name)
{
    const char *c = ar_printf(nb, "gx_ieq(name, \"%s\")", name);
    int i;
    for (i = 0; i < mod->ifaces.n; ++i)
    {
        Module *in = mod->ifaces.p[i];
        size_t n = strlen(in->name);
        if (strlen(name) > n + 1 && name[n] == '_' && gx_eq(ar_strndup(nb, name, n), in->name))
            c = ar_printf(nb, "(%s || gx_ieq(name, \"%s.%s\"))", c, in->name, name + n + 1);
    }
    if (mod->is_iface)
        c = ar_printf(nb, "(%s || gx_ieq(name, \"%s.%s\"))", c, mod->name, name);
    return c;
}

/*---------------------------------------------------------------------------*/

static int i_is_impl(NBasic *nb, Module *mod, const char *name)
{
    int i;
    for (i = 0; i < mod->ifaces.n; ++i)
    {
        Module *in = mod->ifaces.p[i];
        size_t n = strlen(in->name);
        if (strlen(name) > n + 1 && name[n] == '_' && gx_eq(ar_strndup(nb, name, n), in->name))
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* The late binding of a class: its public members by name, Variants in and out */
static void i_invoke(NBasic *nb, Module *mod, Buf *out, Buf *lits, int *nlits, Vec *litkeys)
{
    Ctx ctx;
    int i, j, nloc = 0;
    memset(&ctx, 0, sizeof(ctx));
    ctx.nb = nb;
    ctx.mod = mod;
    ctx.locals = ar_alloc(nb, sizeof(Scope));
    ctx.lits = lits;
    ctx.nlits = nlits;
    ctx.litkeys = litkeys;

    /* Fields */
    for (i = 0; i < mod->decls.n; ++i)
    {
        Stmt *st = mod->decls.p[i];
        if (st->kind != ST_DIM || st->flag != SC_PUBLIC)
            continue;
        for (j = 0; j < st->decls.n; ++j)
        {
            Decl *d = st->decls.p[j];
            Sym *m = scope_find(mod->scope, d->name);
            X fx, a, v;
            if (m == NULL || m->decl != d || m->ty.arr || m->ty.k == TY_UDT)
                continue;
            fx = em_value(m->ty.k, ar_printf(nb, "Me->%s", m->cname));
            fx.ty = m->ty;
            fx.lv = 1;
            fx.sym = m;                     /* (Set of a WithEvents one: its handlers) */
            i_out(&ctx, "if (%s)", i_names(nb, mod, m->name));
            i_out(&ctx, "{");
            ctx.indent++;
            i_out(&ctx, "if ((kind & GX_GET) && nargs == 0)");
            i_out(&ctx, "{");
            ctx.indent++;
            v = em_conv(&ctx, em_autonew(&ctx, fx, m), TY_VARIANT, d->line, d->col);
            if (v.tmp != NULL)
            {
                i_out(&ctx, "%s;", v.c);
                i_out(&ctx, "gx_vmove(result, &%s);", v.tmp);
            }
            else
            {
                i_out(&ctx, "gx_vset(result, %s);", v.c);
            }
            i_release(&ctx);
            i_out(&ctx, "return 1;");
            ctx.indent--;
            i_out(&ctx, "}");
            i_out(&ctx, "if ((kind & (GX_LET | GX_SET)) && nargs == 1)");
            i_out(&ctx, "{");
            ctx.indent++;
            a = em_value(TY_VARIANT, "args[0]");
            if (m->ty.k == TY_OBJECT || m->ty.k == TY_VARIANT)
            {
                if (m->ty.k == TY_OBJECT)
                    em_setx(&ctx, fx, a, d->line, d->col);
                else
                    i_out(&ctx, "gx_vset(&%s, args[0]);", fx.c);
            }
            else
            {
                i_assign_to(&ctx, fx, a, d->line, d->col);
            }
            i_release(&ctx);
            i_out(&ctx, "return 1;");
            ctx.indent--;
            i_out(&ctx, "}");
            ctx.indent--;
            i_out(&ctx, "}");
        }
    }

    /* Methods and properties */
    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        Buf call = {NULL, 0, 0};
        int mask, required = 0, ok = 1, k, entered;
        int first = nloc;
        if (p->is_private && !i_is_impl(nb, mod, p->name))
            continue;
        for (k = 0; k < p->params.n; ++k)
        {
            Param *pm = p->params.p[k];
            if (pm->ty.arr || pm->ty.k == TY_UDT || pm->paramarray)
                ok = 0;
            if (!pm->optional)
                required = k + 1;
        }
        if (!ok || p->ret.arr || p->ret.k == TY_UDT)
            continue;
        mask = p->prop == 1 ? 3 : (p->prop == 2 ? 4 : (p->prop == 3 ? 8 : (p->is_func ? 3 : 1)));
        i_out(&ctx, "if (%s && (kind & %d) && nargs >= %d && nargs <= %d)", i_names(nb, mod, p->name), mask, required, p->params.n);
        i_out(&ctx, "{");
        ctx.indent++;
        entered = i_enter_args(&ctx.body, p, first + 1, "        ");
        buf_printf(&call, "%s(Me", p->cname);
        for (k = 0; k < p->params.n; ++k)
        {
            Param *pm = p->params.p[k];
            int n = ++nloc;
            const char *init = pm->ty.k == TY_VARIANT ? "{0}" : (pm->ty.k == TY_OBJECT || pm->ty.k == TY_STRING ? "NULL" : "0");
            X loc = em_value(pm->ty.k, ar_printf(nb, "_i%d", n));
            loc.ty = pm->ty;
            loc.lv = 1;
            buf_printf(&ctx.decls, "    %s _i%d = %s;\n", i_ct(pm->ty), n, init);
            i_out(&ctx, "if (nargs > %d)", k);
            i_out(&ctx, "{");
            ctx.indent++;
            {
                X a = em_value(TY_VARIANT, ar_printf(nb, "args[%d]", k));
                if (pm->ty.k == TY_OBJECT)
                    em_setx(&ctx, loc, a, pm->line, pm->col);
                else if (pm->ty.k == TY_VARIANT)
                    i_out(&ctx, "gx_vset(&_i%d, args[%d]);", n, k);
                else
                    i_assign_to(&ctx, loc, a, pm->line, pm->col);
            }
            i_release(&ctx);
            ctx.indent--;
            i_out(&ctx, "}");
            if (pm->optional)
            {
                i_out(&ctx, "else");
                i_out(&ctx, "{");
                ctx.indent++;
                if (pm->def != NULL)
                {
                    Ctx cc;
                    X d;
                    i_constctx(&cc, nb, mod);
                    d = em_ex(&cc, pm->def);
                    if (d.ok && d.isconst)
                        i_assign_to(&ctx, loc, i_from_val(&ctx, &d.cv), pm->line, pm->col);
                }
                else if (pm->ty.k == TY_VARIANT)
                {
                    i_out(&ctx, "_i%d = gx_vmissing();", n);
                }
                i_release(&ctx);
                ctx.indent--;
                i_out(&ctx, "}");
            }
            buf_printf(&call, pm->byval ? ", _i%d" : ", &_i%d", n);
        }
        buf_add(&call, ")");
        if (p->is_func)
        {
            X r, v;
            if (p->ret.k == TY_STRING)
                r = em_owned(&ctx, call.p);
            else if (p->ret.k == TY_VARIANT)
                r = em_vowned(&ctx, call.p);
            else if (p->ret.k == TY_OBJECT)
                r = em_oowned(&ctx, call.p, p->ret);
            else
                r = em_value(p->ret.k, ar_printf(nb, "%s", call.p));
            r.ty = p->ret;
            v = em_conv(&ctx, r, TY_VARIANT, p->line, p->col);
            if (v.tmp != NULL)
            {
                i_out(&ctx, "%s;", v.c);
                i_out(&ctx, "gx_vmove(result, &%s);", v.tmp);
            }
            else
            {
                i_out(&ctx, "gx_vset(result, %s);", v.c);
            }
        }
        else
        {
            i_out(&ctx, "%s;", call.p);
        }
        i_release(&ctx);
        if (entered)
            i_out(&ctx, "gx_leave(&_l);");
        for (k = 0; k < p->params.n; ++k)
        {
            Param *pm = p->params.p[k];
            if (pm->ty.k == TY_STRING)
                i_out(&ctx, "gx_sfree(&_i%d);", first + k + 1);
            else if (pm->ty.k == TY_VARIANT)
                i_out(&ctx, "gx_vfree(&_i%d);", first + k + 1);
            else if (pm->ty.k == TY_OBJECT)
                i_out(&ctx, "gx_ofree((GxObj **)&_i%d);", first + k + 1);
        }
        i_out(&ctx, "return 1;");
        ctx.indent--;
        i_out(&ctx, "}");
        buf_free(&call);
    }

    buf_printf(out, "\nstatic int %s__invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)\n{\n    %s Me = (%s)o;\n", mod->name,
               mod->cptr, mod->cptr);
    if (ctx.decls.p != NULL)
        buf_add(out, ctx.decls.p);
    for (i = 1; i <= ctx.ts_max; ++i)
        buf_printf(out, "    GxStr _t%d = NULL;\n", i);
    for (i = 1; i <= ctx.ta_max; ++i)
        buf_printf(out, "    GxArray *_a%d = NULL;\n", i);
    for (i = 1; i <= ctx.tv_max; ++i)
        buf_printf(out, "    GxVar _v%d = {0};\n", i);
    for (i = 1; i <= ctx.to_max; ++i)
        buf_printf(out, "    GxObj *_o%d = NULL;\n", i);
    buf_add(out, "    (void)Me;\n    (void)args;\n    (void)result;\n    (void)kind;\n    (void)nargs;\n    (void)name;\n");
    if (ctx.body.p != NULL)
        buf_add(out, ctx.body.p);
    if (mod->is_form)
        buf_add(out, "    return gx_form_invoke(o, name, kind, nargs, args, result);\n}\n");
    else
        buf_add(out, "    return 0;\n}\n");
    buf_free(&ctx.decls);
    buf_free(&ctx.body);
}

/*---------------------------------------------------------------------------*/

/* s as a C string literal */
static const char *i_cquoted(NBasic *nb, const char *s)
{
    Buf b = {NULL, 0, 0};
    const char *r;
    buf_add(&b, "\"");
    for (; *s != '\0'; ++s)
    {
        if (*s == '\n')
            buf_add(&b, "\\n");
        else if (*s == '\r')
            buf_add(&b, "\\r");
        else if (*s == '\t')
            buf_add(&b, "\\t");
        else
        {
            if (*s == '"' || *s == '\\')
                buf_addn(&b, "\\", 1);
            buf_addn(&b, s, 1);
        }
    }
    buf_add(&b, "\"");
    r = ar_printf(nb, "%s", b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* A handler's event: its name, its arguments (VB6's, after a control array's Index), which of them it may change
 * (bits: KeyAscii, KeyCode, Cancel) -- a control's by gxevent_t number (gxrt.h), a form's by gxformevent_t */
typedef struct
{
    const char *name;
    int nargs;
    int changes;
    const char *args;
} i_Event;

static const i_Event i_CTL_EVENTS[] = {
    {"Click", 0, 0, ""}, {"Change", 0, 0, ""}, {"Timer", 0, 0, ""}, {"GotFocus", 0, 0, ""}, {"LostFocus", 0, 0, ""},
    {"KeyPress", 1, 1, "KeyAscii As Integer"}, {"DblClick", 0, 0, ""}, {"Paint", 0, 0, ""}, {"PathChange", 0, 0, ""},
    {"PatternChange", 0, 0, ""}, {"Find", 0, 0, ""}, {"Replace", 0, 0, ""}, {"Execute", 0, 0, ""}, {"DrawCell", 0, 0, ""},
    {"MouseDown", 4, 0, "Button As Integer, Shift As Integer, X As Single, Y As Single"},
    {"MouseMove", 4, 0, "Button As Integer, Shift As Integer, X As Single, Y As Single"},
    {"MouseUp", 4, 0, "Button As Integer, Shift As Integer, X As Single, Y As Single"},
    {"KeyDown", 2, 1, "KeyCode As Integer, Shift As Integer"}, {"KeyUp", 2, 1, "KeyCode As Integer, Shift As Integer"},
    {"Scroll", 0, 0, ""}, {"ItemClick", 1, 0, "Item As ListItem"},
    {"ColumnClick", 1, 0, "ColumnHeader As ColumnHeader"},
    {"Validate", 2, 3, "Action As Integer, Save As Integer"}, {"Reposition", 0, 0, ""},
    {"Error", 2, 3, "DataErr As Integer, Response As Integer"}};

#define i_ITEMCLICK 20
#define i_COLUMNCLICK 21
#define i_VALIDATE 22 /* (A13 V7) a Data control's */
#define i_ERROR 24
#define i_FIRST_A13 14 /* (MouseDown on: A13's, a control without them a warning, not an error as before) */

static const i_Event i_FORM_EVENTS[] = {
    {"Click", 0, 0, ""}, {"DblClick", 0, 0, ""}, {"KeyDown", 2, 1, "KeyCode As Integer, Shift As Integer"},
    {"KeyUp", 2, 1, "KeyCode As Integer, Shift As Integer"}, {"KeyPress", 1, 1, "KeyAscii As Integer"},
    {"MouseDown", 4, 0, "Button As Integer, Shift As Integer, X As Single, Y As Single"},
    {"MouseMove", 4, 0, "Button As Integer, Shift As Integer, X As Single, Y As Single"},
    {"MouseUp", 4, 0, "Button As Integer, Shift As Integer, X As Single, Y As Single"},
    {"Activate", 0, 0, ""}, {"Deactivate", 0, 0, ""}, {"QueryUnload", 2, 1, "Cancel As Integer, UnloadMode As Integer"},
    {"Paint", 0, 0, ""}};

/* VB6's events (and gxBasic's own): a Sub <control>_<one of them> that nothing calls is warned about */
static const char *const i_VB_EVENTS[] = {
    "Activate", "AfterColEdit", "AfterColUpdate", "AfterDelete", "AfterInsert", "AfterLabelEdit", "AfterUpdate",
    "BeforeClick", "BeforeColEdit", "BeforeLabelEdit", "BeforeUpdate", "ButtonClick", "ButtonDropDown",
    "ButtonMenuClick", "Change", "Click", "ColumnClick", "Collapse", "DblClick", "Deactivate", "DownClick", "DragDrop",
    "DragOver", "DrawCell", "DropDown", "Execute", "Expand", "Find", "GotFocus", "Initialize", "ItemCheck", "ItemClick",
    "KeyDown", "KeyPress", "KeyUp", "LanguageChange", "LinkClose", "LinkError", "LinkExecute", "LinkNotify", "LinkOpen",
    "Load", "LostFocus", "MouseDown", "MouseMove", "MouseUp", "NodeCheck", "NodeClick", "OLECompleteDrag",
    "OLEDragDrop", "OLEDragOver", "OLEGiveFeedback", "OLESetData", "OLEStartDrag", "PanelClick", "PanelDblClick",
    "Paint", "PathChange", "PatternChange", "QueryUnload", "Replace", "Reposition", "Resize", "RowColChange", "Scroll",
    "SelChange", "Terminate", "Timer", "Unload", "UpClick", "Validate", NULL};

/* Handlers a control can have: its component's events (a drawn one's are its own), or its kind's (menu items,
 * timers); (A13) the keys where it takes the focus, the mouse where it is drawn, a slider's Scroll, a table view's
 * Click and ItemClick, a page control's (TabStrip's) Click */
static int i_takes(const FCtl *c, int event)
{
    uint32_t events = c->comp != NULL ? ncomp_events(c->comp) : nbasic_form_events((uint32_t)c->kind);
    const char *word = c->comp != NULL ? c->comp->nform : "";
    int k = c->kind;
    if (strcmp(word, "usercontrol") == 0)
        return event == 3 || event == 4;    /* (GotFocus and LostFocus, as any's; the others: its class's Events) */
    if (strcmp(word, "data") == 0 && event == 0)
        return 0; /* (its clicks are its own) */
    if (event >= i_VALIDATE && event <= i_ERROR)
        return strcmp(word, "data") == 0;
    if (event < i_FIRST_A13 && ((events >> event) & 1))
        return 1;
    switch (event)
    {
    case 0:
        return strcmp(word, "tableview") == 0 || strcmp(word, "pagecontrol") == 0;
    case 14:
    case 15:
    case 16:
        return ((events >> event) & 1) || (k != NC_KIND_MENUITEM && k != NC_KIND_TIMER && k != NC_KIND_NONVISUAL && k != NC_KIND_HLINE &&
                                           k != NC_KIND_VLINE && k != NC_KIND_WEBVIEW);
    case 17:
    case 18:
        return k == NC_KIND_BUTTON || k == NC_KIND_CHECK || k == NC_KIND_CHECK3 || k == NC_KIND_RADIO || k == NC_KIND_EDIT || k == NC_KIND_POPUP ||
               k == NC_KIND_COMBO || k == NC_KIND_LISTBOX || k == NC_KIND_SLIDER || k == NC_KIND_UPDOWN || k == NC_KIND_TEXTVIEW ||
               k == NC_KIND_TABLEVIEW || k == NC_KIND_PICTURE || k == NC_KIND_VIEW || k == NC_KIND_DRIVELIST || k == NC_KIND_DIRLIST ||
               k == NC_KIND_FILELIST;
    case 19:
        return k == NC_KIND_SLIDER;
    case i_ITEMCLICK:
    case i_COLUMNCLICK:
        return k == NC_KIND_TABLEVIEW;
    default:
        return 0;
    }
}

/* Its parameters as the event has them: Integer, Long, Single or Double each, no array, optional or ParamArray;
 * object: the last may be the row or the column itself (VB6's Item As ListItem), or its number */
static int i_handler_fits(const Proc *p, int want, int object)
{
    int n;
    if (p->is_func || p->params.n != want)
        return 0;
    for (n = 0; n < want; ++n)
    {
        const Param *pm = p->params.p[n];
        int k = pm->ty.k;
        if (object && n == want - 1 && k == TY_OBJECT && pm->ty.cls == NULL && !pm->ty.arr && !pm->optional && !pm->paramarray)
            continue;
        if (pm->ty.arr || pm->optional || pm->paramarray || (k != TY_INTEGER && k != TY_LONG && k != TY_SINGLE && k != TY_DOUBLE))
            return 0;
    }
    return 1;
}

/* The call of handler P: a control array's Index first, then the event's arguments from args[]; what it may change
 * put back.  pre, call, post: the C before, the arguments, after.  A row or a column as an object is the control's
 * (ctl) */
static void i_handler_call(NBasic *nb, const Proc *p, const i_Event *ev, int array, Buf *pre, Buf *call, Buf *post)
{
    int n, first = array ? 1 : 0;
    for (n = 0; n < p->params.n; ++n)
    {
        const Param *pm = p->params.p[n];
        const char *ct = em_ctype(pm->ty.k);
        int a = n - first;
        if (pm->ty.k == TY_OBJECT)
        {
            buf_printf(pre, "    GxObj *_a%d = gx_ctl_eventobj(ctl, %d, args[%d]);\n", n, (int)(ev - i_CTL_EVENTS), a);
            buf_printf(call, pm->byval ? ", _a%d" : ", &_a%d", n);
            buf_printf(post, "    gx_ofree(&_a%d);\n", n);
            continue;
        }
        /* (a mouse event's X and Y are Singles, behind the whole pixels) */
        const char *value = a < 0 ? "index" : ar_printf(nb, ev->nargs == 4 && a >= 2 ? "gx_evt_xy(args, %d)" : "args[%d]", ev->nargs == 4 && a >= 2 ? a - 2 : a);
        if (pm->byval)
        {
            buf_printf(call, ", (%s)%s", ct, value);
            continue;
        }
        buf_printf(pre, "    %s _a%d = (%s)%s;\n", ct, n, ct, value);
        buf_printf(call, ", &_a%d", n);
        if (a >= 0 && ((ev->changes >> a) & 1))
            buf_printf(post, "    args[%d] = (int16_t)_a%d;\n", a, n);
    }
}

/* (A13 V7) A form with a Data control: the program has the binding (gx_data_init), and SQLite with it */
static int i_has_data(const Module *mod)
{
    int i;
    for (i = 0; i < mod->fctls.n; ++i)
    {
        const FCtl *c = mod->fctls.p[i];
        if (c->comp != NULL && strcmp(c->comp->nform, "data") == 0)
            return 1;
    }
    return 0;
}

static int i_ctlevents(void)
{
    return (int)(sizeof(i_CTL_EVENTS) / sizeof(i_CTL_EVENTS[0]));
}

static int i_ctlevent(const FCtl *c, int k, const char **name, int *nargs, const char **args)
{
    *name = i_CTL_EVENTS[k].name;
    *nargs = i_CTL_EVENTS[k].nargs;
    *args = i_CTL_EVENTS[k].args;
    return i_takes(c, k);
}

static int i_is_vb_event(const char *name)
{
    int i;
    for (i = 0; i_VB_EVENTS[i] != NULL; ++i)
        if (gx_eq(i_VB_EVENTS[i], name))
            return 1;
    return 0;
}

/*---------------------------------------------------------------------------*/

/* A form's own event's Sub: Form_Load; (A13 V7) an MDI form's is VB6's MDIForm_Load, a user control's UserControl_Resize */
static const char *i_formword(const Module *mod)
{
    return mod->uc ? "UserControl" : "Form";
}

static Sym *i_formproc(NBasic *nb, Module *mod, const char *event)
{
    if (mod->uc)
        return scope_find(mod->scope, ar_printf(nb, "UserControl_%s", event));
    Sym *s = mod->mdi == 2 ? scope_find(mod->scope, ar_printf(nb, "MDIForm_%s", event)) : NULL;
    return s != NULL ? s : scope_find(mod->scope, ar_printf(nb, "Form_%s", event));
}

/* (A13 V7) What a user control handles beyond a form's: gxrt.h's gxucproc_t */
static const char *const i_UC_PROCS[] = {"InitProperties", "ReadProperties", "WriteProperties", "Show", "Hide", "GotFocus", "LostFocus", "EnterFocus", "ExitFocus", NULL};

static uint32_t i_ucprocs(NBasic *nb, Module *mod, Buf *out, Vec *seen)
{
    Buf b = {NULL, 0, 0};
    uint32_t mask = 0;
    Ctx cc;
    int k;
    i_constctx(&cc, nb, mod);
    for (k = 0; mod->uc && i_UC_PROCS[k] != NULL; ++k)
    {
        Sym *s = i_formproc(nb, mod, i_UC_PROCS[k]);
        int bag = k == 1 || k == 2;
        const Param *pm;
        if (s == NULL || s->kind != SY_PROC)
            continue;
        vec_push(nb, seen, s->proc);
        pm = s->proc->params.n == 1 ? s->proc->params.p[0] : NULL;
        if (s->proc->is_func || s->proc->params.n != bag || (bag && (pm->ty.k != TY_OBJECT || pm->ty.cls != NULL || pm->ty.arr)))
        {
            em_err(&cc, s->line, s->col, "UserControl_%s takes %s", i_UC_PROCS[k], bag ? "(PropBag As PropertyBag)" : "no parameters");
            continue;
        }
        buf_printf(&b, "    case %d:\n        %s((%s)f%s);\n        break;\n", k, s->proc->cname, mod->cptr, !bag ? "" : pm->byval ? ", arg" : ", &arg");
        mask |= 1u << k;
    }
    if (mask != 0)
        buf_printf(out, "static void %s__ucproc(GxForm *f, int32_t which, GxObj *arg)\n{\n    (void)arg;\n    switch (which)\n    {\n%s    default:\n        break;\n    }\n}\n",
                   mod->name, b.p);
    buf_free(&b);
    return mask;
}

/*---------------------------------------------------------------------------*/

/* A form's GxFormDef: its .xfm (the form AESXCL makes), its controls by their names, handlers by their names */
static void i_formdef(NBasic *nb, Module *mod, Buf *out)
{
    Buf ctl = {NULL, 0, 0}, evt = {NULL, 0, 0}, fev = {NULL, 0, 0};
    int i, k, nevt = 0;
    uint32_t fevents = 0, ucprocs;
    Ctx cc;
    Sym *un, *rs, *lc;
    Vec seen = {NULL, 0, 0};                /* (A13) the handlers wired, or wrong: not warned about */
    i_constctx(&cc, nb, mod);
    for (i = 0; i < mod->ucseen.n; ++i)
        vec_push(nb, &seen, mod->ucseen.p[i]);
    /* The form: its .xfm's text, which AESXCL makes into the form (its menus too) */
    {
        const char *p = mod->formtext != NULL ? mod->formtext : "";
        buf_printf(out, "\nstatic const char %s__xfm[] =", mod->name);
        while (*p != '\0')
        {
            const char *e = strchr(p, '\n');
            size_t n = e != NULL ? (size_t)(e - p) + 1 : strlen(p);
            buf_printf(out, "\n    %s", i_cquoted(nb, ar_strndup(nb, p, n)));
            p += n;
        }
        buf_printf(out, "%s;\n", *(mod->formtext != NULL ? mod->formtext : "") == '\0' ? " \"\"" : "");
    }
    buf_printf(out, "\nstatic void *%s__layout(GxForm *f)\n{\n    (void)f;\n    return gx_form_xfm(%s__xfm);\n}\n", mod->name, mod->name);
    for (i = 0; i < mod->fctls.n; ++i)
    {
        FCtl *c = mod->fctls.p[i];
        int first = i_first_ctl(mod, c->name) == c;
        const char *field = c->index > 0 ? ar_printf(nb, "c_%s__%d", c->name, c->index - 1) : ar_printf(nb, "c_%s", c->name);
        const char *array = c->index > 0 ? ar_printf(nb, "offsetof(struct %s_s, c_%s)", mod->name, c->name) : "0";
        /* Its name, kind, object, where Enabled starts, a timer's Interval, its array; the run time finds it by its
         * name in the form the .xfm made (no path, no picture: the .xfm has them) */
        buf_printf(&ctl, "%s    {\"%s\", %d, 0, NULL, offsetof(struct %s_s, %s), %d, 0, %d, %d, %s, NULL, NULL, 0, 0u, 0u, 0u, (float)0, 0, NULL, %s, 0, NULL, %s, %s}", i > 0 ? ",\n" : "",
                   c->name, c->kind, mod->name, field, !c->disabled, c->interval, c->index - 1, array, c->comp != NULL ? i_cquoted(nb, c->comp->nform) : "NULL",
                   c->uc != NULL ? ar_printf(nb, "&%s__class", c->uc->name) : "NULL",
                   c->uc != NULL && c->index == 0 ? ar_printf(nb, "offsetof(struct %s_s, u_%s)", mod->name, c->name) : "0");
        for (k = 0; k < (int)(sizeof(i_CTL_EVENTS) / sizeof(i_CTL_EVENTS[0])); ++k)
        {
            const i_Event *ev = &i_CTL_EVENTS[k];
            Sym *h = scope_find(mod->scope, ar_printf(nb, "%s_%s", c->name, ev->name));
            Proc *p;
            int want, one;
            Buf call = {NULL, 0, 0}, pre = {NULL, 0, 0}, post = {NULL, 0, 0};
            if (h == NULL || h->kind != SY_PROC)
                continue;
            p = h->proc;
            for (one = 0; one < mod->ucseen.n && mod->ucseen.p[one] != p; ++one)
                ;
            if (c->uc != NULL && one < mod->ucseen.n)
                continue;                   /* (its class's Event of that name) */
            if (!i_takes(c, k))
            {
                if (first && k < i_FIRST_A13 && c->uc == NULL)
                {
                    em_err(&cc, h->line, h->col, "'%s' has no %s event", c->name, ev->name);
                    vec_push(nb, &seen, p);
                }
                continue;                   /* (A13's: the warning below) */
            }
            if (first)
                vec_push(nb, &seen, p);
            want = (c->index > 0) + ev->nargs;
            if (!i_handler_fits(p, want, k == i_ITEMCLICK || k == i_COLUMNCLICK))
            {
                if (first)
                    em_err(&cc, h->line, h->col, "%s_%s takes %s", c->name, ev->name,
                           want == 0 ? "no parameters" : ar_printf(nb, "(%s%s%s)", c->index > 0 ? "Index As Integer" : "", c->index > 0 && ev->nargs > 0 ? ", " : "", ev->args));
                continue;
            }
            /* A control array's elements have one, whose index is said as it is called (those Load makes too) */
            for (one = 0; one < i; ++one)
                if (c->index > 0 && gx_eq(((FCtl *)mod->fctls.p[one])->name, c->name) && i_takes(mod->fctls.p[one], k))
                    break;
            if (one == i)
            {
                i_handler_call(nb, p, ev, c->index > 0, &pre, &call, &post);
                buf_printf(out, "static void %s__e%d_%s(GxForm *f, GxObj *ctl, int32_t index, int16_t *args)\n{\n    (void)ctl;\n    (void)index;\n    (void)args;\n%s    %s((%s)f%s);\n%s}\n",
                           mod->name, i, ev->name, pre.p != NULL ? pre.p : "", p->cname, mod->cptr, call.p != NULL ? call.p : "", post.p != NULL ? post.p : "");
            }
            buf_printf(&evt, "%s    {%d, %d, %s__e%d_%s}", nevt > 0 ? ",\n" : "", i, k, mod->name, one, ev->name);
            nevt++;
            buf_free(&call);
            buf_free(&pre);
            buf_free(&post);
        }
    }
    /* (A13) The form's own events: Form_Click ... Form_Paint, one handler of them all by gxformevent_t */
    for (k = 0; k < (int)(sizeof(i_FORM_EVENTS) / sizeof(i_FORM_EVENTS[0])); ++k)
    {
        const i_Event *ev = &i_FORM_EVENTS[k];
        Sym *h = i_formproc(nb, mod, ev->name);
        Buf call = {NULL, 0, 0}, pre = {NULL, 0, 0}, post = {NULL, 0, 0};
        if (h == NULL || h->kind != SY_PROC || (mod->uc && (gx_eq(ev->name, "Activate") || gx_eq(ev->name, "Deactivate") || gx_eq(ev->name, "QueryUnload"))))
            continue;
        vec_push(nb, &seen, h->proc);
        if (!i_handler_fits(h->proc, ev->nargs, 0))
        {
            em_err(&cc, h->line, h->col, "%s_%s takes %s", i_formword(mod), ev->name, ev->nargs == 0 ? "no parameters" : ar_printf(nb, "(%s)", ev->args));
            continue;
        }
        i_handler_call(nb, h->proc, ev, 0, &pre, &call, &post);
        buf_printf(&fev, "    case %d: /* Form_%s */\n    {\n%s    %s((%s)f%s);\n%s        break;\n    }\n", k, ev->name, pre.p != NULL ? pre.p : "",
                   h->proc->cname, mod->cptr, call.p != NULL ? call.p : "", post.p != NULL ? post.p : "");
        fevents |= 1u << k;
        buf_free(&call);
        buf_free(&pre);
        buf_free(&post);
    }
    if (fevents != 0)
        buf_printf(out, "static void %s__event(GxForm *f, int32_t event, int16_t *args)\n{\n    (void)args;\n    switch (event)\n    {\n%s    default:\n        break;\n    }\n}\n", mod->name, fev.p);
    buf_free(&fev);
    rs = i_formproc(nb, mod, "Resize");
    if (rs != NULL && rs->kind == SY_PROC)
    {
        if (rs->proc->is_func || rs->proc->params.n > 0)
        {
            em_err(&cc, rs->proc->line, rs->proc->col, "%s_Resize is a Sub without parameters", i_formword(mod));
            rs = NULL;
        }
        else
        {
            buf_printf(out, "static void %s__resize(GxForm *f, int16_t *key)\n{\n    (void)key;\n    %s((%s)f);\n}\n", mod->name, rs->proc->cname, mod->cptr);
        }
    }
    lc = i_formproc(nb, mod, "LanguageChange");    /* (A6d: the program's language changed) */
    if (lc != NULL && lc->kind == SY_PROC)
    {
        if (lc->proc->is_func || lc->proc->params.n > 0)
        {
            em_err(&cc, lc->proc->line, lc->proc->col, "%s_LanguageChange is a Sub without parameters", i_formword(mod));
            lc = NULL;
        }
        else
        {
            buf_printf(out, "static void %s__language(GxForm *f, int16_t *key)\n{\n    (void)key;\n    %s((%s)f);\n}\n", mod->name, lc->proc->cname, mod->cptr);
        }
    }
    else
        lc = NULL;
    un = mod->uc ? NULL : i_formproc(nb, mod, "Unload");
    if (un != NULL && un->kind == SY_PROC)
    {
        Proc *p = un->proc;
        Param *pm = p->params.n == 1 ? p->params.p[0] : NULL;
        if (p->is_func || p->params.n > 1 || (pm != NULL && (pm->byval || pm->ty.arr || (pm->ty.k != TY_INTEGER && pm->ty.k != TY_BOOLEAN))))
        {
            em_err(&cc, p->line, p->col, "Form_Unload takes Cancel As Integer (ByRef), or nothing");
            un = NULL;
        }
        else if (pm != NULL)
            buf_printf(out, "static void %s__unload(GxForm *f, int16_t *cancel)\n{\n    %s((%s)f, cancel);\n}\n", mod->name, p->cname, mod->cptr);
        else
            buf_printf(out, "static void %s__unload(GxForm *f, int16_t *cancel)\n{\n    (void)cancel;\n    %s((%s)f);\n}\n", mod->name, p->cname, mod->cptr);
    }
    ucprocs = i_ucprocs(nb, mod, out, &seen);
    /* (A13) A Sub <control>_<event> or Form_<event> that nothing calls: VB6's event, or gxBasic's, that this
     * control or a form has not got here (the others -- Load, Initialize, Resize, Unload, LanguageChange,
     * Terminate -- are the module's to call) */
    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        const char *bar = p->name != NULL ? strrchr(p->name, '_') : NULL, *event;
        const char *who;
        FCtl *c;
        int n;
        if (bar == NULL || bar == p->name || p->prop != 0 || p->lib != NULL)
            continue;
        event = bar + 1;
        who = ar_strndup(nb, p->name, (size_t)(bar - p->name));
        if (!i_is_vb_event(event))
            continue;
        for (n = 0; n < seen.n && seen.p[n] != p; ++n)
            ;
        if (n < seen.n)
            continue;
        if (mod->uc && gx_eq(who, "UserControl"))
        {
            if (!gx_eq(event, "Initialize") && !gx_eq(event, "Resize") && !gx_eq(event, "LanguageChange") && !gx_eq(event, "Terminate"))
                gx_warning(nb, mod, p->line, p->col, "%s is not called: a user control has no %s event in gxBasic", p->name, event);
            continue;
        }
        if (gx_eq(who, "Form") || (mod->mdi == 2 && gx_eq(who, "MDIForm")))
        {
            static const char *const own[] = {"Load", "Initialize", "Resize", "Unload", "LanguageChange", "Terminate", NULL};
            for (n = 0; own[n] != NULL && !gx_eq(own[n], event); ++n)
                ;
            if (own[n] == NULL)
                gx_warning(nb, mod, p->line, p->col, "%s is not called: a form has no %s event in gxBasic", p->name, event);
            continue;
        }
        c = i_first_ctl(mod, who);
        if (c != NULL && c->uc != NULL)
            gx_warning(nb, mod, p->line, p->col, "%s is not called: %s declares no Event %s", p->name, c->uc->name, event);
        else if (c != NULL)
            gx_warning(nb, mod, p->line, p->col, "%s is not called: '%s' (%s) has no %s event in gxBasic", p->name, c->name,
                       c->comp != NULL ? c->comp->basic : c->kind == NC_KIND_MENUITEM ? "Menu" : c->kind == NC_KIND_TIMER ? "Timer" : "control", event);
    }
    if (mod->fctls.n > 0)
        buf_printf(out, "static const GxCtlDef %s__ctl[] = {\n%s};\n", mod->name, ctl.p);
    if (nevt > 0)
        buf_printf(out, "static const GxEvtDef %s__evt[] = {\n%s};\n", mod->name, evt.p);
    if (mod->nucevt > 0)
        buf_printf(out, "%sstatic const GxUcEvt %s__ucevt[] = {\n%s};\n", mod->ucdecl, mod->name, mod->ucevt);
    buf_printf(out, "static const GxFormDef %s__formdef = {", mod->name);
    if (mod->formtitle != NULL)
    {
        Buf t = {NULL, 0, 0};
        i_cstring(&t, mod->formtitle, (int)strlen(mod->formtitle));
        buf_add(out, t.p);
        buf_free(&t);
    }
    else
    {
        buf_add(out, "NULL");
    }
    buf_printf(out, ", %s__layout, %d, %s, %d, %s, NULL, %s, %s, %s, %s, %uu, %s, %d, %uu, %s, %d, %s};\n", mod->name, mod->fctls.n, mod->fctls.n > 0 ? ar_printf(nb, "%s__ctl", mod->name) : "NULL", nevt,
               nevt > 0 ? ar_printf(nb, "%s__evt", mod->name) : "NULL", un != NULL ? ar_printf(nb, "%s__unload", mod->name) : "NULL",
               "NULL", rs != NULL ? ar_printf(nb, "%s__resize", mod->name) : "NULL", lc != NULL ? ar_printf(nb, "%s__language", mod->name) : "NULL",
               fevents, fevents != 0 ? ar_printf(nb, "%s__event", mod->name) : "NULL", mod->uc, ucprocs,
               ucprocs != 0 ? ar_printf(nb, "%s__ucproc", mod->name) : "NULL", mod->nucevt, mod->nucevt > 0 ? ar_printf(nb, "%s__ucevt", mod->name) : "NULL");
    buf_free(&ctl);
    buf_free(&evt);
}

/*---------------------------------------------------------------------------*/

/* A .cls file: its object's struct, Class_Initialize and Class_Terminate, its methods */
static void i_class_module(NBasic *nb, Module *mod, Buf *header, Buf *structs)
{
    Buf out = {NULL, 0, 0}, procs = {NULL, 0, 0}, lits = {NULL, 0, 0}, fields = {NULL, 0, 0}, oinit = {NULL, 0, 0}, ofree = {NULL, 0, 0}, types = {NULL, 0, 0},
        inv = {NULL, 0, 0}, hand = {NULL, 0, 0};
    Vec keys = {NULL, 0, 0};
    int nlits = 0, i, j;
    Sym *ini, *ter;
    Ctx cc;
    i_constctx(&cc, nb, mod);
    cc.lits = &lits;
    cc.nlits = &nlits;
    cc.litkeys = &keys;

    for (i = 0; i < mod->types.n; ++i)
    {
        Udt *u = mod->types.p[i];
        if (u->state == 2)
            i_udt_functions(&cc, &types, u);
    }

    for (i = 0; i < mod->decls.n; ++i)
    {
        Stmt *st = mod->decls.p[i];
        for (j = 0; j < st->decls.n; ++j)
        {
            Decl *d = st->decls.p[j];
            Sym *s = scope_find(mod->scope, d->name);
            if (s == NULL || s->decl != d)
                continue;
            if (st->kind == ST_CONST)
            {
                i_constval(&cc, s, d->line, d->col);
                continue;
            }
            if (s->ty.k == TY_UDT && s->ty.udt == NULL)
                continue;
            if (s->ty.arr)
            {
                buf_printf(&fields, "    GxArray *%s;\n", s->cname);
                if (d->ndims > 0)
                {
                    const char *dim = i_adim(&cc, ar_printf(nb, "p->%s", s->cname), d);
                    if (dim != NULL)
                        buf_printf(&oinit, "    %s\n", dim);
                }
                buf_printf(&ofree, "    gx_afree(&p->%s);\n", s->cname);
            }
            else if (s->ty.k == TY_UDT)
            {
                buf_printf(&fields, "    %s %s;\n", s->ty.udt->cname, s->cname);
                if (s->ty.udt->has_init)
                    buf_printf(&oinit, "    %s__init(&p->%s);\n", s->ty.udt->cname, s->cname);
                buf_printf(&ofree, "    %s__free(&p->%s);\n", s->ty.udt->cname, s->cname);
            }
            else
            {
                buf_printf(&fields, "    %s %s;\n", i_ct(s->ty), s->cname);
                if (s->ty.k == TY_STRING && s->ty.fixlen > 0)
                    buf_printf(&oinit, "    gx_sfixinit(&p->%s, %d);\n", s->cname, s->ty.fixlen);
                if (s->ty.k == TY_STRING)
                    buf_printf(&ofree, "    gx_sfree(&p->%s);\n", s->cname);
                else if (s->ty.k == TY_VARIANT)
                    buf_printf(&ofree, "    gx_vfree(&p->%s);\n", s->cname);
                else if (s->ty.k == TY_OBJECT && d->withevents)
                    buf_printf(&ofree, "    gx_wire((GxObj **)&p->%s, NULL, p, NULL, 0);\n", s->cname);
                else if (s->ty.k == TY_OBJECT)
                    buf_printf(&ofree, "    gx_ofree((GxObj **)&p->%s);\n", s->cname);
            }
        }
    }
    if (mod->is_form)
    {
        Buf ctl = {NULL, 0, 0};
        for (i = 0; i < mod->fctls.n; ++i)
        {
            FCtl *c = mod->fctls.p[i];
            /* A control array: its object, then each element's */
            if (i_first_ctl(mod, c->name) == c)
            {
                if (c->uc != NULL && c->index == 0)
                {
                    buf_printf(&ctl, "    %s_t *u_%s;\n", c->uc->name, c->name);
                    buf_printf(&ofree, "    gx_ofree((GxObj **)&p->u_%s);\n", c->name);
                }
                buf_printf(&ctl, "    GxObj *c_%s;\n", c->name);
                buf_printf(&ofree, "    gx_ofree(&p->c_%s);\n", c->name);
            }
            if (c->index > 0)
            {
                buf_printf(&ctl, "    GxObj *c_%s__%d;\n", c->name, c->index - 1);
                buf_printf(&ofree, "    gx_ofree(&p->c_%s__%d);\n", c->name, c->index - 1);
            }
        }
        buf_printf(structs, "struct %s_s\n{\n    GxForm base;\n%s%s};\nextern const GxClass %s__class;\nextern %s %s__default;\n\n", mod->name,
                   ctl.p != NULL ? ctl.p : "", fields.p != NULL ? fields.p : "", mod->name, mod->cptr, mod->name);
        buf_add(&ofree, "    gx_form_fini((GxForm *)o);\n");
        buf_free(&ctl);
    }
    else
    {
        buf_printf(structs, "struct %s_s\n{\n    GxObj base;\n%s};\nextern const GxClass %s__class;\n\n", mod->name, fields.p != NULL ? fields.p : "", mod->name);
    }
    i_check_ifaces(nb, mod);
    i_handlers(nb, mod, header, &hand, &lits, &nlits, &keys);
    i_uc_handlers(nb, mod, &hand, &lits, &nlits, &keys);

    for (i = 0; i < mod->procs.n; ++i)
    {
        Proc *p = mod->procs.p[i];
        i_signature(nb, header, p, NULL, 0);
        buf_add(header, ";\n");
        i_proc(nb, mod, p, &procs, &lits, &nlits, &keys);
    }
    i_thunks(nb, mod, &procs);
    i_invoke(nb, mod, &inv, &lits, &nlits, &keys);

    ini = scope_find(mod->scope, "Class_Initialize");
    ter = scope_find(mod->scope, "Class_Terminate");
    if (ini != NULL && (ini->kind != SY_PROC || ini->proc->is_func || ini->proc->params.n > 0))
        em_err(&cc, ini->line, ini->col, "Class_Initialize is a Sub without parameters");
    if (ter != NULL && (ter->kind != SY_PROC || ter->proc->is_func || ter->proc->params.n > 0))
        em_err(&cc, ter->line, ter->col, "Class_Terminate is a Sub without parameters");

    buf_printf(&out, "/* Made by gxBasic from %s: changes here are lost */\n\n#include \"gxprog.h\"\n\n", mod->file);
    if (lits.p != NULL)
        buf_printf(&out, "%s\n", lits.p);
    if (types.p != NULL)
        buf_add(&out, types.p);
    if (mod->is_form)
    {
        Sym *fi = i_formproc(nb, mod, "Initialize"), *ld = mod->uc ? NULL : i_formproc(nb, mod, "Load"), *ft = i_formproc(nb, mod, "Terminate");
        /* (A13: a Form_Load, Form_Initialize or Form_Terminate with parameters was skipped without a word) */
        if (fi != NULL && fi->kind == SY_PROC && (fi->proc->is_func || fi->proc->params.n > 0))
            em_err(&cc, fi->line, fi->col, "%s_Initialize is a Sub without parameters", i_formword(mod));
        else if (ini == NULL && fi != NULL && fi->kind == SY_PROC)
            ini = fi;
        if (ld != NULL && ld->kind == SY_PROC && (ld->proc->is_func || ld->proc->params.n > 0))
            em_err(&cc, ld->line, ld->col, "Form_Load is a Sub without parameters");
        if (ft != NULL && ft->kind == SY_PROC && (ft->proc->is_func || ft->proc->params.n > 0))
            em_err(&cc, ft->line, ft->col, "%s_Terminate is a Sub without parameters", i_formword(mod));
        else if (ter == NULL && ft != NULL && ft->kind == SY_PROC)
            ter = ft;                       /* (A13: as the form's object goes, VB6's Terminate) */
        i_formdef(nb, mod, &out);
        buf_printf(&out, "\n%s %s__default = NULL;\n", mod->cptr, mod->name);
    }
    buf_printf(&out, "\nstatic void %s__oinit(GxObj *o)\n{\n    %s p = (%s)o;\n    (void)p;\n", mod->name, mod->cptr, mod->cptr);
    if (mod->is_form)
        buf_printf(&out, "    gx_form_init((GxForm *)o, &%s__formdef);\n", mod->name);
    if (oinit.p != NULL)
        buf_add(&out, oinit.p);
    if (ini != NULL && ini->kind == SY_PROC)
        buf_printf(&out, "    %s(p);\n", ini->proc->cname);
    if (mod->is_form)
    {
        Sym *ld = mod->uc ? NULL : i_formproc(nb, mod, "Load");
        if (ld != NULL && ld->kind == SY_PROC && !ld->proc->is_func && ld->proc->params.n == 0)
            buf_printf(&out, "    %s(p);\n", ld->proc->cname);
    }
    buf_add(&out, "}\n");
    buf_printf(&out, "\nstatic void %s__oterm(GxObj *o)\n{\n", mod->name);
    if (ter != NULL && ter->kind == SY_PROC)
        buf_printf(&out, "    %s((%s)o);\n", ter->proc->cname, mod->cptr);
    else
        buf_add(&out, "    (void)o;\n");
    buf_add(&out, "}\n");
    buf_printf(&out, "\nstatic void %s__ofields(GxObj *o)\n{\n    %s p = (%s)o;\n    (void)p;\n%s}\n", mod->name, mod->cptr, mod->cptr, ofree.p != NULL ? ofree.p : "");
    if (hand.p != NULL)
        buf_add(&out, hand.p);
    buf_add(&out, inv.p);
    if (mod->ifaces.n > 0)
    {
        buf_printf(&out, "\nstatic const GxClass *const %s__impl[] = {", mod->name);
        for (i = 0; i < mod->ifaces.n; ++i)
            buf_printf(&out, "&%s__class, ", ((Module *)mod->ifaces.p[i])->name);
        buf_add(&out, "NULL};\n");
    }
    buf_printf(&out, "\nconst GxClass %s__class = {\"%s\", sizeof(struct %s_s), %s__oinit, %s__oterm, %s__ofields, %s__invoke, %s};\n", mod->name, mod->name,
               mod->name, mod->name, mod->name, mod->name, mod->name, mod->ifaces.n > 0 ? ar_printf(nb, "%s__impl", mod->name) : "NULL");
    if (procs.p != NULL)
        buf_add(&out, procs.p);
    /* A form's: <name>_form.c, beside the program's other C files */
    gx_output(nb, ar_printf(nb, mod->is_form ? "%s_form.c" : "%s.c", mod->name), &out);
    buf_free(&out);
    buf_free(&procs);
    buf_free(&lits);
    buf_free(&fields);
    buf_free(&oinit);
    buf_free(&ofree);
    buf_free(&types);
    buf_free(&inv);
    buf_free(&hand);
}

/*---------------------------------------------------------------------------*/

void gx_emit(NBasic *nb)
{
    Buf header = {NULL, 0, 0}, main = {NULL, 0, 0}, structs = {NULL, 0, 0};
    Sym *entry = NULL;
    Module *first = NULL, *mdi = NULL;
    Ctx cc;
    int i;

    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        Sym *s;
        i_constctx(&cc, nb, mod);
        if (i_global(&cc, mod->name, 0, 0, 1) != NULL)
        {
            em_err(&cc, 1, 1, "two modules named %s", mod->name);
            continue;
        }
        s = i_newsym(&cc, SY_MODULE, mod->name, 1, 1);
        s->mod = mod;
        scope_add(&nb->globals, s);
        if (mod->is_class)
            mod->cptr = ar_printf(nb, "%s_t *", mod->name);
        if (mod->is_form && mod->formname == NULL)
            em_err(&cc, 1, 1, "the %s %s has no .xfm (%s.xfm beside its %s)", mod->uc ? "user control" : "form", mod->name, mod->name, mod->uc ? ".ctl" : ".frm");
    }
    for (i = 0; i < nb->modules.n; ++i)
        i_symbols(nb, nb->modules.p[i]);
    if (nb->errors != 0)
        return;
    for (i = 0; i < nb->modules.n; ++i)
        i_types(nb, nb->modules.p[i]);
    if (nb->errors != 0)
        return;

    buf_add(&header, "/* Made by gxBasic: changes here are lost */\n\n#ifndef GXPROG_H\n#define GXPROG_H\n\n#include <gxrt/gxrt.h>\n#include <math.h>\n#include <setjmp.h>\n#include <string.h>\n\n");
    buf_add(&header, "#if defined(__GNUC__) || defined(__clang__)\n#pragma GCC diagnostic ignored \"-Wunused-label\"\n#pragma GCC diagnostic ignored \"-Wunused-variable\"\n#pragma GCC diagnostic ignored \"-Wunused-but-set-variable\"\n#endif\n");
    buf_add(&header, "#if defined(__clang__)\n#pragma clang diagnostic ignored \"-Wliteral-range\"\n#pragma clang diagnostic ignored \"-Wparentheses-equality\"\n#pragma clang diagnostic ignored \"-Wtautological-constant-out-of-range-compare\"\n#pragma clang diagnostic ignored \"-Wincompatible-pointer-types-discards-qualifiers\"\n#endif\n");
    buf_add(&header, "#if defined(__GNUC__) && !defined(__clang__)\n#pragma GCC diagnostic ignored \"-Wdiscarded-qualifiers\"\n#endif\n\n");
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        if (mod->is_class)
            buf_printf(&header, "typedef struct %s_s %s_t;\n", mod->name, mod->name);
    }
    buf_add(&header, "\n");
    for (i = 0; i < nb->udts.n; ++i)
        i_udt_struct(nb, &header, nb->udts.p[i]);
    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        if (mod->is_class)
            i_class_module(nb, mod, &header, &structs);
        else
            i_module(nb, mod, &header);
    }
    if (structs.p != NULL)
        buf_printf(&header, "\n%s", structs.p);
    buf_add(&header, "\n#endif\n");

    for (i = 0; i < nb->modules.n; ++i)
    {
        Module *mod = nb->modules.p[i];
        Sym *s = scope_find(mod->scope, "Main");
        if (s != NULL && s->kind == SY_PROC && !mod->is_class)
        {
            i_constctx(&cc, nb, mod);
            if (entry != NULL)
                em_err(&cc, s->line, s->col, "Sub Main is in modules %s and %s", entry->mod->name, mod->name);
            else if (s->proc->is_func || s->proc->params.n > 0)
                em_err(&cc, s->line, s->col, "Main must be a Sub without parameters");
            entry = s;
        }
    }
    for (i = 0; i < nb->modules.n && first == NULL; ++i)
    {
        if (((Module *)nb->modules.p[i])->is_form && !((Module *)nb->modules.p[i])->uc)
            first = nb->modules.p[i];
    }
    if (entry == NULL && first == NULL)
    {
        i_constctx(&cc, nb, nb->modules.n > 0 ? nb->modules.p[0] : NULL);
        em_err(&cc, 1, 1, "the program has no Sub Main");
    }

    /* (user controls alone are forms' too) */
    for (i = 0; i < nb->modules.n && first == NULL; ++i)
    {
        if (((Module *)nb->modules.p[i])->is_form)
            first = nb->modules.p[i];
    }
    if (first != NULL)
    {
        /* With forms: NAppGUI's application; Sub Main, or the first form, starts it */
        buf_add(&main, "/* Made by gxBasic: changes here are lost */\n\n#include \"gxprog.h\"\n#include <osapp/osmain.h>\n\n");
        buf_add(&main, "typedef struct _gxapp_t GxApp;\n\nstruct _gxapp_t\n{\n    int unused;\n};\n\nstatic GxApp i_APP;\n\n");
        for (i = 0; i < nb->modules.n; ++i)
            if (((Module *)nb->modules.p[i])->mdi == 2)
            {
                const char *name = ((Module *)nb->modules.p[i])->name;
                buf_printf(&main, "static GxForm *i_mdi(void)\n{\n    return (GxForm *)gx_fauto((GxObj **)&%s__default, &%s__class);\n}\n\n", name, name);
                break;
            }
        buf_add(&main, "static GxApp *i_create(void)\n{\n    gx_init(0, NULL);\n    gx_gui_init();\n");
        for (i = 0; i < nb->modules.n; ++i)
        {
            Module *mod = nb->modules.p[i];
            if (mod->mdi == 2 && mdi != NULL)
            {
                i_constctx(&cc, nb, mod);
                em_err(&cc, 1, 1, "%s and %s are both MDI forms: a program has one", mdi->name, mod->name);
            }
            else if (mod->mdi == 2)
                mdi = mod;
        }
        if (mdi != NULL)
            buf_printf(&main, "    gx_gui_mdi(i_mdi);\n");
        for (i = 0; i < nb->modules.n; ++i)
            if (((Module *)nb->modules.p[i])->uc)
                buf_printf(&main, "    gx_uc_class(&%s__class);\n", ((Module *)nb->modules.p[i])->name);
        for (i = 0; i < nb->modules.n; ++i)
            if (i_has_data(nb->modules.p[i]))
            {
                buf_add(&main, "    gx_data_init();\n");
                break;
            }
        for (i = 0; i < nb->modules.n; ++i)
        {
            if (!((Module *)nb->modules.p[i])->is_class)
                buf_printf(&main, "    %s__init();\n", ((Module *)nb->modules.p[i])->name);
        }
        if (entry != NULL)
            buf_printf(&main, "    %s();\n", entry->cname);
        else
            buf_printf(&main, "    gx_form_show((GxForm *)gx_fauto((GxObj **)&%s__default, &%s__class), 0);\n", first->name, first->name);
        buf_add(&main, "    gx_gui_running();\n    return &i_APP;\n}\n\nstatic void i_destroy(GxApp **app)\n{\n    gx_gui_end();\n");
        for (i = 0; i < nb->modules.n; ++i)
        {
            Module *m = nb->modules.p[i];
            if (m->is_form)
                buf_printf(&main, "    gx_ofree((GxObj **)&%s__default);\n", m->name);
        }
        for (i = 0; i < nb->modules.n; ++i)
        {
            if (!((Module *)nb->modules.p[i])->is_class)
                buf_printf(&main, "    %s__term();\n", ((Module *)nb->modules.p[i])->name);
        }
        buf_add(&main, "    gx_finish();\n    *app = NULL;\n}\n\nosmain(i_create, i_destroy, \"\", GxApp)\n");
    }
    else
    {
        buf_add(&main, "/* Made by gxBasic: changes here are lost */\n\n#include \"gxprog.h\"\n\nint main(int argc, char **argv)\n{\n    gx_init(argc, argv);\n");
        for (i = 0; i < nb->modules.n; ++i)
        {
            if (!((Module *)nb->modules.p[i])->is_class)
                buf_printf(&main, "    %s__init();\n", ((Module *)nb->modules.p[i])->name);
        }
        if (entry != NULL)
            buf_printf(&main, "    %s();\n", entry->cname);
        for (i = 0; i < nb->modules.n; ++i)
        {
            if (!((Module *)nb->modules.p[i])->is_class)
                buf_printf(&main, "    %s__term();\n", ((Module *)nb->modules.p[i])->name);
        }
        buf_add(&main, "    gx_end(0);\n    return 0;\n}\n");
    }

    gx_output(nb, "gxprog.h", &header);
    gx_output(nb, "gxprog_main.c", &main);
    buf_free(&header);
    buf_free(&main);
    buf_free(&structs);
}
