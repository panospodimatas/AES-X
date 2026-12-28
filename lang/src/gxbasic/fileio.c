/*
 * AES-X
 * gxBasic: the file statements (Open, Close, Write #, Input #, Line Input #, Get, Put, Seek, Name, Lock, Unlock,
 * Width #)
 */

#include "emit.inl"

/*---------------------------------------------------------------------------*/

static const char *i_long(Ctx *ctx, Expr *e, int *ok)
{
    X x = em_conv(ctx, em_ex(ctx, e), TY_LONG, e->line, e->col);
    if (!x.ok)
        *ok = 0;
    return x.c;
}

/*---------------------------------------------------------------------------*/

static const char *i_string(Ctx *ctx, Expr *e, int *ok)
{
    X x = em_conv(ctx, em_ex(ctx, e), TY_STRING, e->line, e->col);
    if (!x.ok)
        *ok = 0;
    return x.c;
}

/*---------------------------------------------------------------------------*/

static void i_write(Ctx *ctx, Stmt *st, const char *ch)
{
    int i;
    for (i = 0; i < st->items.n; ++i)
    {
        Expr *e = st->items.p[i];
        X x = em_ex(ctx, e);
        if (!x.ok)
            return;
        if (i > 0)
            em_out(ctx, "gx_wr_sep(%s);", ch);
        if (x.ty.arr || x.ty.k == TY_NONE || x.ty.k == TY_UDT)
        {
            em_conv(ctx, x, TY_STRING, e->line, e->col);
            return;
        }
        switch (x.ty.k)
        {
        case TY_STRING:
            em_out(ctx, "gx_wr_s(%s, %s);", ch, x.c);
            break;
        case TY_SINGLE:
        case TY_DOUBLE:
            em_out(ctx, "gx_wr_d(%s, (double)%s);", ch, x.c);
            break;
        case TY_BOOLEAN:
            em_out(ctx, "gx_wr_b(%s, %s);", ch, x.c);
            break;
        case TY_DATE:
            em_out(ctx, "gx_wr_date(%s, %s);", ch, x.c);
            break;
        case TY_VARIANT:
            em_out(ctx, "gx_wr_v(%s, %s);", ch, x.c);
            break;
        case TY_CURRENCY:
            em_out(ctx, "gx_wr_d(%s, (double)(%s) / 10000.0);", ch, x.c);
            break;
        default:
            em_out(ctx, "gx_wr_i(%s, (int64_t)%s);", ch, x.c);
            break;
        }
    }
    em_out(ctx, "gx_wr_nl(%s);", ch);
}

/*---------------------------------------------------------------------------*/

static void i_input(Ctx *ctx, Stmt *st, const char *ch)
{
    int i;
    for (i = 0; i < st->items.n; ++i)
    {
        Expr *e = st->items.p[i];
        X v = em_ex(ctx, e), r;
        if (!v.ok)
            return;
        if (!v.lv || v.ty.arr || v.ty.k == TY_UDT)
        {
            em_err(ctx, e->line, e->col, "Input # reads into variables");
            return;
        }
        if (v.ty.k == TY_STRING)
            r = em_owned(ctx, ar_printf(ctx->nb, "gx_in_field(%s)", ch));
        else if (v.ty.k == TY_BOOLEAN)
            r = em_value(TY_BOOLEAN, ar_printf(ctx->nb, "gx_in_b(%s)", ch));
        else if (v.ty.k == TY_DATE)
            r = em_value(TY_DATE, ar_printf(ctx->nb, "gx_in_date(%s)", ch));
        else if (v.ty.k == TY_VARIANT)
            r = em_vowned(ctx, ar_printf(ctx->nb, "gx_in_v(%s)", ch));
        else
            r = em_value(TY_DOUBLE, ar_printf(ctx->nb, "gx_in_d(%s)", ch));
        em_assign(ctx, v, r, e->line, e->col);
    }
}

/*---------------------------------------------------------------------------*/

static void i_getput(Ctx *ctx, Stmt *st, const char *ch, int put)
{
    int ok = 1;
    const char *pos = st->b != NULL ? i_long(ctx, st->b, &ok) : "0";
    X v = em_ex(ctx, st->c);
    if (!ok || !v.ok)
        return;
    if (!v.lv)
    {
        em_err(ctx, st->c->line, st->c->col, "%s takes a variable", put ? "Put" : "Get");
        return;
    }
    if (v.ty.arr)
        em_out(ctx, "gx_%sa(%s, %s, %s);", put ? "put" : "get", ch, pos, v.c);
    else if (v.ty.k == TY_UDT)
        em_out(ctx, "%s__f%s(%s, %s, &%s);", v.ty.udt->cname, put ? "put" : "get", ch, pos, v.c);
    else if (v.ty.k == TY_STRING && v.ty.fixlen > 0)
        em_out(ctx, put ? "gx_putfix(%s, %s, %s, %d);" : "gx_getfix(%s, %s, &%s, %d);", ch, pos, v.c, v.ty.fixlen);
    else if (v.ty.k == TY_VARIANT || v.ty.k == TY_OBJECT)
        em_err(ctx, st->c->line, st->c->col, "%s takes numbers, Strings, Types and arrays of numbers", put ? "Put" : "Get");
    else if (v.ty.k == TY_STRING)
        em_out(ctx, put ? "gx_puts(%s, %s, %s);" : "gx_gets(%s, %s, &%s);", ch, pos, v.c);
    else
        em_out(ctx, "gx_%s(%s, %s, &%s, sizeof(%s));", put ? "put" : "get", ch, pos, v.c, v.c);
}

/*---------------------------------------------------------------------------*/

int gx_file_statement(Ctx *ctx, Stmt *st)
{
    int ok = 1, i;
    const char *ch;
    switch (st->kind)
    {
    case ST_OPEN:
    {
        const char *path = i_string(ctx, st->a, &ok), *n = i_long(ctx, st->b, &ok), *len = st->c != NULL ? i_long(ctx, st->c, &ok) : "0";
        if (ok && st->flag != 0)
            em_out(ctx, "gx_open(%s, %d, %s, %s);", path, st->flag, n, len);
        return 1;
    }
    case ST_CLOSE:
        if (st->items.n == 0)
            em_out(ctx, "gx_closeall();");
        for (i = 0; i < st->items.n; ++i)
        {
            const char *n = i_long(ctx, st->items.p[i], &ok);
            if (ok)
                em_out(ctx, "gx_close(%s);", n);
        }
        return 1;
    case ST_NAME:
    {
        const char *a = i_string(ctx, st->a, &ok), *b = i_string(ctx, st->b, &ok);
        if (ok)
            em_out(ctx, "gx_name(%s, %s);", a, b);
        return 1;
    }
    default:
        break;
    }

    if (st->kind != ST_WRITE && st->kind != ST_INPUT && st->kind != ST_LINEINPUT && st->kind != ST_GET && st->kind != ST_PUT && st->kind != ST_SEEK &&
        st->kind != ST_LOCK && st->kind != ST_WIDTH)
        return 0;
    ch = i_long(ctx, st->a, &ok);
    if (!ok)
        return 1;
    switch (st->kind)
    {
    case ST_WRITE:
        i_write(ctx, st, ch);
        break;
    case ST_INPUT:
        i_input(ctx, st, ch);
        break;
    case ST_LINEINPUT:
    {
        X v = em_ex(ctx, st->b);
        if (!v.ok)
            break;
        if (!v.lv || v.ty.arr || v.ty.k != TY_STRING)
        {
            em_err(ctx, st->b->line, st->b->col, "Line Input # reads into a String variable");
            break;
        }
        em_assign(ctx, v, em_owned(ctx, ar_printf(ctx->nb, "gx_lineinput(%s)", ch)), st->line, st->col);
        break;
    }
    case ST_GET:
    case ST_PUT:
        i_getput(ctx, st, ch, st->kind == ST_PUT);
        break;
    case ST_LOCK:
    {
        /* the whole file (0, 0), a record or byte, or those from one to another; To alone: from the first */
        const char *from = st->b != NULL ? i_long(ctx, st->b, &ok) : (st->c != NULL ? "1" : "0");
        const char *to = st->c != NULL ? i_long(ctx, st->c, &ok) : (st->b != NULL ? from : "0");
        if (ok)
            em_out(ctx, "gx_lock(%s, %d, %s, %s, %d);", ch, st->b != NULL || st->c != NULL, from, to, st->flag == 0);
        break;
    }
    case ST_WIDTH:
    {
        const char *w = i_long(ctx, st->b, &ok);
        if (ok)
            em_out(ctx, "gx_width(%s, %s);", ch, w);
        break;
    }
    default:
    {
        const char *pos = i_long(ctx, st->b, &ok);
        if (ok)
            em_out(ctx, "gx_seek(%s, %s);", ch, pos);
        break;
    }
    }
    return 1;
}
