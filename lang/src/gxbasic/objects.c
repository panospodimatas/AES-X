/*
 * AES-X
 * gxBasic: objects (Set, members of objects, late binding)
 */

#include "emit.inl"
#include <string.h>

/*---------------------------------------------------------------------------*/

/* An object temporary: a reference the statement owns */
X em_oowned(Ctx *ctx, const char *call, Ty ty)
{
    const char *t;
    X x;
    ctx->to++;
    if (ctx->to > ctx->to_max)
        ctx->to_max = ctx->to;
    t = ar_printf(ctx->nb, "_o%d", ctx->to);
    x = em_value(TY_OBJECT, ar_printf(ctx->nb, "((%s)(%s = (GxObj *)(%s)))", em_ct(ty), t, call));
    x.ty = ty;
    x.tmp = t;
    return x;
}

/*---------------------------------------------------------------------------*/

static int i_isobj(X x)
{
    return x.ok && x.ty.k == TY_OBJECT && !x.ty.arr;
}

/*---------------------------------------------------------------------------*/

/* x as an object of type to: a class's, or any (Object) */
X em_objconv(Ctx *ctx, X x, Ty to, int line, int col)
{
    if (!x.ok)
        return x;
    if (x.ty.k == TY_VARIANT && !x.ty.arr)
    {
        X o = em_oowned(ctx, ar_printf(ctx->nb, "gx_v2o(%s)", x.c), to);
        if (to.cls != NULL)
            o.c = ar_printf(ctx->nb, "((%s)gx_ocast((GxObj *)%s, &%s__class))", em_ct(to), o.c, to.cls->name);
        return o;
    }
    if (!i_isobj(x))
    {
        em_err(ctx, line, col, "an object goes here");
        return em_bad();
    }
    if (to.cls == NULL || x.ty.cls == to.cls)
    {
        if (to.cls == NULL && x.ty.cls != NULL)
            x.c = ar_printf(ctx->nb, "((GxObj *)(%s))", x.c);   /* (a class's as any: its C type is its own) */
        x.ty = to;
        return x;
    }
    if (x.ty.cls != NULL && em_implements(x.ty.cls, to.cls))
    {
        /* a class as an interface it implements */
        x.ty = to;
        x.c = ar_printf(ctx->nb, "((%s)(%s))", em_ct(to), x.c);
        return x;
    }
    if (x.ty.cls != NULL && !em_implements(to.cls, x.ty.cls))
    {
        em_err(ctx, line, col, "type mismatch: a %s is not a %s", x.ty.cls->name, to.cls->name);
        return em_bad();
    }
    /* Object (or Nothing) as a class: looked at when it runs */
    {
        const char *tmp = x.tmp;
        x.c = ar_printf(ctx->nb, "((%s)gx_ocast((GxObj *)(%s), &%s__class))", em_ct(to), x.c, to.cls->name);
        x.ty = to;
        x.tmp = tmp;
        return x;
    }
}

/*---------------------------------------------------------------------------*/

/* Set lhs = rhs */
void em_setx(Ctx *ctx, X lhs, X rhs, int line, int col)
{
    if (!lhs.ok || !rhs.ok)
        return;
    if (lhs.ty.k == TY_VARIANT && !lhs.ty.arr)
    {
        X v;
        if (!i_isobj(rhs) && !(rhs.ty.k == TY_VARIANT && !rhs.ty.arr))
        {
            em_err(ctx, line, col, "Set takes an object");
            return;
        }
        v = em_conv(ctx, rhs, TY_VARIANT, line, col);
        if (v.tmp != NULL)
        {
            em_out(ctx, "%s;", v.c);
            em_out(ctx, "gx_vmove(&%s, &%s);", lhs.c, v.tmp);
        }
        else
        {
            em_out(ctx, "gx_vset(&%s, %s);", lhs.c, v.c);
        }
        return;
    }
    if (!i_isobj(lhs) || !lhs.lv)
    {
        em_err(ctx, line, col, "Set takes an object variable");
        return;
    }
    rhs = em_objconv(ctx, rhs, lhs.ty, line, col);
    if (!rhs.ok)
        return;
    if (lhs.sym != NULL && lhs.sym->withevents)
    {
        /* its handlers go with the object */
        em_out(ctx, "%s__wire_%s((GxObj **)&%s, (GxObj *)(%s));", lhs.sym->mod->name, lhs.sym->name, lhs.c, rhs.c);
        return;
    }
    if (rhs.tmp != NULL)
    {
        em_out(ctx, "(void)%s;", rhs.c);
        em_out(ctx, "gx_omove((GxObj **)&%s, &%s);", lhs.c, rhs.tmp);
    }
    else
    {
        em_out(ctx, "gx_oset((GxObj **)&%s, (GxObj *)(%s));", lhs.c, rhs.c);
    }
}

/*---------------------------------------------------------------------------*/

/* Arguments as an array of Variants: "(GxVar[]){a, b}" or "NULL" */
static const char *i_vargs(Ctx *ctx, Vec *args, Expr *extra, int kind, int *n, int *ok)
{
    Buf b = {NULL, 0, 0};
    const char *r;
    int i, count = args != NULL ? args->n : 0;
    *n = 0;
    for (i = 0; i < count + (extra != NULL ? 1 : 0); ++i)
    {
        Expr *e = i < count ? args->p[i] : extra;
        X v;
        if (e->kind == EX_MISSING)
            v = em_value(TY_VARIANT, "gx_vmissing()");
        else
        {
            /* (o.x = v: a value; Set o.x = v and Append's: the object) */
            X a = i == count && kind == 4 ? em_default(ctx, em_ex(ctx, e)) : i == count ? em_objectx(ctx, e) : em_ex(ctx, e);
            v = em_conv(ctx, a, TY_VARIANT, e->line, e->col);
        }
        if (!v.ok)
        {
            *ok = 0;
            buf_free(&b);
            return "NULL";
        }
        buf_printf(&b, "%s%s", i > 0 ? ", " : "", v.c);
        (*n)++;
    }
    r = *n > 0 ? ar_printf(ctx->nb, "(GxVar[]){%s}", b.p) : "NULL";
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* base.name(args) with no class known: the object's invoke */
static X i_late(Ctx *ctx, X base, const char *name, Vec *args, Expr *extra, int kind, int line, int col)
{
    int n, ok = 1;
    const char *va = i_vargs(ctx, args, extra, kind, &n, &ok);
    (void)line;
    (void)col;
    if (!ok)
        return em_bad();
    if (base.ty.k == TY_VARIANT)
        return em_vowned(ctx, ar_printf(ctx->nb, "gx_vcall(%s, \"%s\", %d, %d, %s)", base.c, name, kind, n, va));
    return em_vowned(ctx, ar_printf(ctx->nb, "gx_ocall((GxObj *)(%s), \"%s\", %d, %d, %s)", base.c, name, kind, n, va));
}

/*---------------------------------------------------------------------------*/

/* The member of a class, NULL (with an error) when there is none outside could use */
static Sym *i_member_sym(Ctx *ctx, Module *cls, const char *name, int line, int col)
{
    Sym *m = scope_find(cls->scope, name);
    if (m == NULL || (m->kind != SY_VAR && m->kind != SY_PROC) || (!m->pub && ctx->mod != cls))
    {
        em_err(ctx, line, col, "%s has no public '%s'", cls->name, name);
        return NULL;
    }
    return m;
}

/*---------------------------------------------------------------------------*/

/* Is name one of a form's code's?  Else the form's own, asked by name as the program runs.  A user control's private
 * ones are in nobody's way outside it: Meter1.Width is its Width, whatever its code calls so */
static int i_formhas(Ctx *ctx, Module *cls, const char *name)
{
    Sym *m = scope_find(cls->scope, name);
    return m != NULL && (!cls->uc || ctx->mod == cls || m->pub);
}

/*---------------------------------------------------------------------------*/

static const char *i_me(Ctx *ctx, X base)
{
    return ar_printf(ctx->nb, "((%s)gx_ochk((GxObj *)(%s)))", base.ty.cls->cptr, base.c);
}

/*---------------------------------------------------------------------------*/

int em_isgiven(const Proc *p, const Vec *args, int want)
{
    return want && p != NULL && args != NULL && args->n > 0 && p->params.n == 0 && !p->ret.arr && (p->ret.k == TY_OBJECT || p->ret.k == TY_VARIANT);
}

X em_ofgiven(Ctx *ctx, X r, Vec *args, int line, int col)
{
    if (!r.ok)
        return r;
    return r.ty.k == TY_VARIANT ? em_index(ctx, r, args, line, col) : em_objcall(ctx, r, "Item", args, 3, 1, line, col);
}

/*---------------------------------------------------------------------------*/

/* base.name or base.name(args): kind is GX_METHOD (a statement) or GX_GET | GX_METHOD (a value) */
X em_objcall(Ctx *ctx, X base, const char *name, Vec *args, int kind, int want, int line, int col)
{
    Sym *m;
    if (!base.ok)
        return base;
    if (base.ty.k == TY_VARIANT || base.ty.cls == NULL)
        return i_late(ctx, base, name, args, NULL, kind, line, col);
    if (base.ty.cls->is_form && !i_formhas(ctx, base.ty.cls, name))
        return i_late(ctx, base, name, args, NULL, kind, line, col);
    m = i_member_sym(ctx, base.ty.cls, name, line, col);
    if (m == NULL)
        return em_bad();
    if (base.ty.cls->is_iface)
    {
        /* An interface: its object may be any class that implements it, so by name, then typed */
        Ty t = m->kind == SY_VAR ? m->ty : (m->pget != NULL ? m->pget->ret : m->proc->ret);
        X r = i_late(ctx, base, ar_printf(ctx->nb, "%s.%s", base.ty.cls->name, m->name), args, NULL, kind, line, col);
        if (!r.ok || t.k == TY_NONE || t.k == TY_VARIANT || t.arr)
            return r;
        if (t.k == TY_OBJECT)
            return em_objconv(ctx, r, t, line, col);
        return em_conv(ctx, r, t.k, line, col);
    }
    if (m->kind == SY_VAR)
    {
        X f = em_value(m->ty.k, ar_printf(ctx->nb, "(%s->%s)", i_me(ctx, base), m->cname));
        f.ty = m->ty;
        f.lv = 1;
        f.sym = m;
        f = em_autonew(ctx, f, m);          /* (Public x As New C, used from outside its class) */
        if (args != NULL && args->n > 0)
        {
            if (f.ty.k == TY_VARIANT && !f.ty.arr)
                return em_index(ctx, f, args, line, col);
            /* An object's default member: Form1.opt(1) is opt's Item(1), a Collection's too */
            if (f.ty.k == TY_OBJECT && !f.ty.arr)
                return em_objcall(ctx, f, "Item", args, kind, want, line, col);
            if (!f.ty.arr)
            {
                em_err(ctx, line, col, "'%s' is not an array", name);
                return em_bad();
            }
            return em_index(ctx, f, args, line, col);
        }
        return f;
    }
    {
        Proc *p = m->proc;
        if (m->pget != NULL || m->plet != NULL || m->pset != NULL)
        {
            p = m->pget;
            if (p == NULL)
            {
                em_err(ctx, line, col, "the property '%s' has no Get", name);
                return em_bad();
            }
        }
        if (em_isgiven(p, args, want))
            return em_ofgiven(ctx, em_call(ctx, m, p, i_me(ctx, base), NULL, line, col, 1), args, line, col);
        return em_call(ctx, m, p, i_me(ctx, base), args, line, col, want);
    }
}

/*---------------------------------------------------------------------------*/

/* The object and member a target names, 0 when it is no member of an object */
static int i_target(Ctx *ctx, Expr *lhs, X *base, const char **name, Vec **args)
{
    Expr *m = lhs->kind == EX_CALL ? lhs->a : lhs;
    int err = 0;
    if (m->kind != EX_MEMBER)
        return 0;
    if (m->a->kind == EX_NAME && (gx_eq(m->a->s, "Err") || gx_eq(m->a->s, "Debug")) && em_lookup(ctx, m->a->s) == NULL)
        return 0;
    if (em_qualified(ctx, m, &err) != NULL || err)
        return 0;
    *base = em_object(ctx, m->a);
    if (!base->ok || !((base->ty.k == TY_OBJECT || base->ty.k == TY_VARIANT) && !base->ty.arr))
        return 0;
    *name = m->s;
    *args = lhs->kind == EX_CALL ? &lhs->args : NULL;
    return 1;
}

/*---------------------------------------------------------------------------*/

static int i_memberset(Ctx *ctx, X base, const char *name, Vec *args, Expr *rhs, int isset, int line, int col);

/* v(args) = rhs, v an object (its Item) or a Variant: 1 it was one */
static int i_itemset(Ctx *ctx, X v, Vec *args, Expr *rhs, int isset, int line, int col)
{
    if (!v.ok || v.ty.arr)
        return 0;
    if (v.ty.k == TY_VARIANT && v.lv)
    {
        em_vindexset(ctx, v, args, rhs, isset, line, col);
        return 1;
    }
    if (v.ty.k == TY_VARIANT || v.ty.k == TY_OBJECT)
        return i_memberset(ctx, v, "Item", args, rhs, isset, line, col);
    return 0;
}

/*---------------------------------------------------------------------------*/

/* x(args) = rhs where x is no member of an object: d("k") = 1, a(1)("k") = 1, t.d("k") = 1, !k = 1 in a With */
static int i_itemtarget(Ctx *ctx, Expr *lhs, Expr *rhs, int isset, int line, int col)
{
    Expr *f = lhs->a;
    int err = 0;
    if (lhs->kind != EX_CALL || lhs->args.n == 0)
        return 0;
    if (f->kind == EX_NAME)
    {
        Sym *s = em_self(ctx, f->s) ? NULL : em_lookup(ctx, f->s);
        if (s == NULL || s->kind != SY_VAR || s->ty.arr || (s->ty.k != TY_OBJECT && s->ty.k != TY_VARIANT))
            return 0;
        return i_itemset(ctx, em_var(ctx, s), &lhs->args, rhs, isset, line, col);
    }
    if (f->kind == EX_MEMBER)
    {
        Sym *s = em_qualified(ctx, f, &err);
        if (err)
            return 0;
        if (s == NULL)
        {
            /* a Type's member */
            X b = f->a->kind == EX_NAME && em_lookup(ctx, f->a->s) == NULL ? em_bad() : em_ex(ctx, f->a);
            if (!b.ok || b.ty.k != TY_UDT || b.ty.arr)
                return 0;
        }
        else if (s->kind != SY_VAR || s->ty.arr)
            return 0;
        return i_itemset(ctx, em_ex(ctx, f), &lhs->args, rhs, isset, line, col);
    }
    if (f->kind == EX_CALL || f->kind == EX_WITHREF)
        return i_itemset(ctx, em_ex(ctx, f), &lhs->args, rhs, isset, line, col);
    return 0;
}

/*---------------------------------------------------------------------------*/

/* obj.name(args) = rhs, Set obj.name = rhs, obj(args) = rhs: 1 when it was one */
int em_objassign(Ctx *ctx, Expr *lhs, Expr *rhs, int isset, int line, int col)
{
    X base;
    const char *name;
    Vec *args;
    if (!i_target(ctx, lhs, &base, &name, &args))
        return i_itemtarget(ctx, lhs, rhs, isset, line, col);
    return i_memberset(ctx, base, name, args, rhs, isset, line, col);
}

/*---------------------------------------------------------------------------*/

static int i_memberset(Ctx *ctx, X base, const char *name, Vec *args, Expr *rhs, int isset, int line, int col)
{
    Sym *m;
    if (base.ty.k == TY_VARIANT || base.ty.cls == NULL || base.ty.cls->is_iface || (base.ty.cls->is_form && !i_formhas(ctx, base.ty.cls, name)))
    {
        const char *n = base.ty.k == TY_OBJECT && base.ty.cls != NULL && base.ty.cls->is_iface ? ar_printf(ctx->nb, "%s.%s", base.ty.cls->name, name) : name;
        X r = i_late(ctx, base, n, args, rhs, isset ? 8 : 4, line, col);
        if (r.ok)
            em_out(ctx, "%s;", r.c);
        return 1;
    }
    m = i_member_sym(ctx, base.ty.cls, name, line, col);
    if (m == NULL)
        return 1;
    if (m->kind == SY_VAR)
    {
        /* (As New: the variable itself, not the object it makes; x.List(1) = its List's Item) */
        int autonew = m->autonew;
        X f, r;
        if (args != NULL && args->n > 0 && !m->ty.arr && (m->ty.k == TY_OBJECT || m->ty.k == TY_VARIANT))
            return i_itemset(ctx, em_objcall(ctx, base, name, NULL, 2, 1, line, col), args, rhs, isset, line, col);
        m->autonew = autonew && !(isset && (args == NULL || args->n == 0));
        f = em_objcall(ctx, base, name, args, 2, 1, line, col);
        m->autonew = autonew;
        r = isset ? em_objectx(ctx, rhs) : em_ex(ctx, rhs);
        if (isset)
            em_setx(ctx, f, r, line, col);
        else
            em_assign(ctx, f, r, line, col);
        return 1;
    }
    {
        Proc *p = isset ? m->pset : m->plet;
        Vec all = {NULL, 0, 0};
        int i;
        X c;
        if (p == NULL && args != NULL && args->n > 0 && (m->pget != NULL ? m->pget : m->proc) != NULL)
        {
            /* x.Dict("a") = 1: the Item of what the property gives */
            Proc *g = m->pget != NULL ? m->pget : m->proc;
            if (g->params.n == 0 && !g->ret.arr && (g->ret.k == TY_OBJECT || g->ret.k == TY_VARIANT))
                return i_itemset(ctx, em_call(ctx, m, g, i_me(ctx, base), NULL, line, col, 1), args, rhs, isset, line, col);
        }
        if (p == NULL)
        {
            em_err(ctx, line, col, "'%s' has no Property %s", name, isset ? "Set" : "Let");
            return 1;
        }
        for (i = 0; args != NULL && i < args->n; ++i)
            vec_push(ctx->nb, &all, args->p[i]);
        vec_push(ctx->nb, &all, rhs);
        c = em_call(ctx, m, p, i_me(ctx, base), &all, line, col, 0);
        if (c.ok)
            em_out(ctx, "%s;", c.c);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/* Set a = b */
void em_set(Ctx *ctx, Stmt *st)
{
    X lhs, rhs;
    if (st->b == NULL)
        return;
    em_formself(ctx, st->a, 0);
    if (em_objassign(ctx, st->a, st->b, 1, st->line, st->col))
        return;
    if (st->a->kind == EX_NAME)
    {
        /* As New: the variable itself, not the object it makes */
        Sym *s = em_self(ctx, st->a->s) ? scope_find(ctx->locals, st->a->s) : em_lookup(ctx, st->a->s);
        if (s != NULL && s->kind == SY_VAR)
        {
            int autonew = s->autonew;
            s->autonew = 0;
            lhs = em_var(ctx, s);
            s->autonew = autonew;
        }
        else if (s != NULL && s->kind == SY_PROC && s->pset != NULL)
        {
            /* Set Prop = x in the class itself */
            Vec all = {NULL, 0, 0};
            X c;
            vec_push(ctx->nb, &all, st->b);
            c = em_call(ctx, s, s->pset, "Me", &all, st->line, st->col, 0);
            if (c.ok)
                em_out(ctx, "%s;", c.c);
            return;
        }
        else if (s == NULL && st->a->suffix == 0 && gx_eq(st->a->s, "Printer"))
        {
            /* (A13 V6) Set Printer = another of Printers */
            Ty t;
            memset(&t, 0, sizeof(t));
            t.k = TY_OBJECT;
            t.tname = "Printer";
            rhs = em_objconv(ctx, em_objectx(ctx, st->b), t, st->b->line, st->b->col);
            if (rhs.ok)
                em_out(ctx, "gx_setprinter(%s);", rhs.c);
            return;
        }
        else if (s != NULL || !em_formvar(ctx, st->a->s, &lhs))
        {
            lhs = em_ex(ctx, st->a);
        }
    }
    else
    {
        lhs = em_ex(ctx, st->a);
    }
    rhs = em_objectx(ctx, st->b);
    em_setx(ctx, lhs, rhs, st->line, st->col);
}
