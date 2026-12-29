/*
 * AES-X
 * gxBasic: what the C generator and the built-in functions share
 */

#include "gxbasic.inl"

/* A compiled expression */
typedef struct _x_t X;
struct _x_t
{
    const char *c;   /* C */
    Ty ty;
    int ok;
    int lv;          /* a variable or an element: c is an lvalue */
    const char *tmp; /* c is "(tmp = ...)": a reference the temporary owns */
    int isconst;
    Val cv;
    Sym *sym; /* a whole variable */
};

typedef struct _ctx_t Ctx;
struct _ctx_t
{
    NBasic *nb;
    Module *mod;
    Proc *proc;
    Scope *locals;
    Buf *lits; /* the module's string literals */
    int *nlits;
    Vec *litkeys;
    Buf decls;
    Buf prologue;
    Buf epilogue;
    Buf body;
    int ts; /* string temporaries in use */
    int tv; /* Variant temporaries */
    int tv_max;
    int to; /* object temporaries */
    int to_max;
    Vec withs;          /* X: what each With around names, innermost last */
    Proc *callproc;     /* the next i_call: this procedure (a property's Get, Let or Set) */
    const char *callme; /* and this object */
    int ts_max;
    int ta;
    int ta_max;
    int nnum;
    int nlabel;
    int indent;
    int need_b;
    int volatile_; /* On Error: locals live through longjmp */
    int onerr;     /* the procedure has On Error: statements are numbered */
    int line;      /* the BASIC line the C being written comes from (#line), 0 none */
    int fresh;     /* no C line written since its #line */
    int nst;
    Vec handlers;  /* labels of On Error GoTo */
    int gosubs;
    int gosubs_pending; /* a Return before any GoSub */
    int norder; /* names of arguments (order.c) */
    int nu;     /* temporaries of user-defined types, each its own */
    Vec utemps; /* those of this statement: Udt, then the name */
    Vec loops;
    Vec labels_used;
    Vec labels_defined;
    int anyok; /* resolving a Declare's parameters: As Any is right */
    const Expr *wanto; /* (A13 V6) this expression's object is wanted, not its value (a database's Field): em_objectx */
};

X em_bad(void);

X em_ex(Ctx *ctx, Expr *e);

X em_conv(Ctx *ctx, X x, int to, int line, int col);

X em_int(Ctx *ctx, int64_t i, int k);

X em_dbl(Ctx *ctx, double d, int k);

X em_str(Ctx *ctx, const char *s, int len);

const char *em_stemp(Ctx *ctx);

const char *em_atemp(Ctx *ctx);

X em_owned(Ctx *ctx, const char *call);

X em_vowned(Ctx *ctx, const char *call);

X em_value(int k, const char *c);

int em_numeric(int k);

int em_integer(int k);

void em_err(Ctx *ctx, int line, int col, const char *fmt, ...);

X em_builtin(Ctx *ctx, const char *name, char suffix, Vec *args, int line, int col, int *found);

/* Err.Number, Err.Raise...: args NULL in an expression */
X em_errobj(Ctx *ctx, const char *member, Vec *args, int line, int col);
/* Err.member = rhs (A13 V5) */
X em_errset(Ctx *ctx, const char *member, Expr *rhs, int line, int col);
/* App, Clipboard, Screen: obj.member(args); rhs: obj.member = rhs */
X em_vbobj(Ctx *ctx, const char *obj, const char *member, Vec *args, Expr *rhs, int line, int col);

const char *em_ctype(int k);

/* Open, Close, Print #, Write #, Input #, Line Input #, Get, Put, Seek, Name (fileio.c); 0 when st is none */
int gx_file_statement(Ctx *ctx, Stmt *st);

void em_out(Ctx *ctx, const char *fmt, ...);

void em_assign(Ctx *ctx, X lhs, X rhs, int line, int col);

const char *em_ct(Ty t);

X em_var(Ctx *ctx, Sym *s);

X em_index(Ctx *ctx, X arr, Vec *args, int line, int col);
/* v(args) = rhs, Set v(args) = rhs: v a Variant variable that holds an array or an object */
void em_vindexset(Ctx *ctx, X v, Vec *args, Expr *rhs, int isset, int line, int col);

X em_call(Ctx *ctx, Sym *s, Proc *p, const char *me, Vec *args, int line, int col, int want);

int em_self(Ctx *ctx, const char *name);
int em_formvar(Ctx *ctx, const char *name, X *x);
int em_formself(Ctx *ctx, Expr *e, int args);
X em_object(Ctx *ctx, Expr *e);
X em_objectx(Ctx *ctx, Expr *e);
X em_default(Ctx *ctx, X x);
X em_autonew(Ctx *ctx, X x, Sym *s);

Sym *em_lookup(Ctx *ctx, const char *name);

Sym *em_qualified(Ctx *ctx, Expr *e, int *err);

/* objects.c */
X em_oowned(Ctx *ctx, const char *call, Ty ty);

X em_objconv(Ctx *ctx, X x, Ty to, int line, int col);

void em_setx(Ctx *ctx, X lhs, X rhs, int line, int col);

void em_set(Ctx *ctx, Stmt *st);

/* f(args) with f's own parameters none: an element, or the Item, of what it gives; em_isgiven: it is so */
int em_isgiven(const Proc *p, const Vec *args, int want);
X em_ofgiven(Ctx *ctx, X r, Vec *args, int line, int col);

X em_objcall(Ctx *ctx, X base, const char *name, Vec *args, int kind, int want, int line, int col);
int em_loadctl(Ctx *ctx, Expr *e, X *x);

int em_objassign(Ctx *ctx, Expr *lhs, Expr *rhs, int isset, int line, int col);

int em_implements(Module *cls, Module *iface);
