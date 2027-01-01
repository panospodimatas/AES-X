/*
 * AES-X
 * gxPascal: what the parser's two halves share (parse.c: units, declarations,
 * types, statements; expr.c: expressions, built-in routines, conversions)
 */

#include "np.inl"

typedef struct _parser_t P;
struct _parser_t
{
    NPascal *np;
    Unit *u;
    Lexer *lx;
    Scope *scope;
    Proc *proc;    /* the routine being parsed, NULL in a unit's or program's main part */
    Vec loops;     /* Node * of the loops around */
    int nloops;    /* numbers loops */
    int nwiths;
    Vec withs;     /* Node * (S_WITH) around */
    int nhandlers; /* except handlers around (raise; is allowed there) */
    int non;       /* numbers the handlers' exception variables */
    Scope *block;  /* the scope of the begin..end being parsed, once an inline declaration made it; NULL none */
    int ninline;   /* numbers the compiler's own variables (for..in's) */
    int anon;      /* the body being read is an anonymous method's: no ';' after it */
    int inaddr;    /* reading @'s operand: TObj.Method is the method's code */
    struct _gencons_t **gcons; /* the constraints of the generic parameters read last (NULL none) */
    Attr *pendattrs; /* the attributes before the member being read (i_member gives them to it) */
};

/* [Name(args), ...] [...]: the attributes before a declaration (NULL none) */
Attr *p_attributes(P *p);

/* A record or array made bitpacked (Free Pascal's) */
void p_bitpack(P *p, Type *t);

/* (expr.c) Is the expression an element of a bitpacked array or a bitpacked record's ordinal
 * field: no address of its own */
int p_bitpart(const Node *n);

#define TOK (p->lx->tok)

void p_next(P *p);

int p_accept(P *p, Tok k);

void p_expect(P *p, Tok k);

const char *p_ident(P *p);

Mode p_mode(const P *p);

Node *node_new(P *p, NKind k, Pos pos);

Sym *p_lookup(P *p, const char *key, int *withno);

/* At a dotted name (System.SysUtils.Format, Generics.Collections.TList<Integer>): the unit its first names say as one
 * name, the current token; a generic without its unit */
void p_dotted(P *p);

Sym *p_declare(P *p, Scope *s, SKind k, const char *name, Pos pos);

/* expr.c */
Node *p_expr(P *p);

Node *p_constexpr(P *p);

int64_t p_constint(P *p, Type **ty);

Node *p_convert(P *p, Node *e, Type *to, const char *what);

int p_assignable(P *p, Type *to, Node *e);

Type *p_type(P *p);

Node *p_designator(P *p, int statement);

/* A class's or record's body ends: the scope its nested types made goes (classes.c), what else
 * was declared in it (a nested enum's values) going to outer */
void p_nest_end(P *p, Scope *outer);

/* A generic routine's instance for a call's arguments, its types inferred (Max(1, 2)); NULL when
 * none fits (report: say why). cls: a class's generic methods (TArray.Sort(A)), else the scope's */
Sym *p_generic_infer(P *p, const char *key, Type *cls, Node **args, int nargs, Pos pos, int report);

/* expr.c's: the type a call argument gives a generic's parameter (a constant's: Integer, Double, string) */
Type *p_arg_type(P *p, Node *e);

Node *p_call_or_value(P *p, Node *e, int statement);

Type *p_string_type(P *p);

int type_same(Type *a, Type *b);

Type *p_int_common(P *p, Type *a, Type *b);

Node *p_const_node(P *p, Type *ty, Pos pos);

Node *p_typedconst(P *p, Type *ty);

Node *p_builtin(P *p, Sym *sym, Pos pos, int statement);

void p_check_lvalue(P *p, Node *e, const char *what);

/* Nodes the parser builds itself (for..in) */
Node *p_var_node(P *p, Sym *s, Pos pos);

Node *p_int_node(P *p, int64_t v, Type *ty, Pos pos);

Node *p_binop(P *p, int op, Node *a, Node *b, Pos pos);

Node *p_index(P *p, Node *e, Node *ix);

Node *p_length(P *p, Node *e, Pos pos);

/* obj.name read as the parser reads it (a method without arguments called, a property's value); NULL if there is none */
Node *p_member(P *p, Node *obj, const char *name, Pos pos);
Node *p_enumerator(P *p, Node *c, Pos pos);

/* The class or record helper for t the place sees (its unit's last, then the used units', the last first), or NULL */
Type *p_helper_for(P *p, Type *t);
Type *p_helper(P *p, Sym *s);
void p_rtti_thunks(P *p);
Sym *p_autouse(P *p, const char *key);
Sym *p_helper_member(P *p, Type *t, const char *key);

/* "reference to" a routine of these parameters and result: an interface with Invoke */
Type *p_ref_type(P *p, Param *params, int nparams, Type *result);

/* procedure/function (...) [: T] [declarations] begin ... end: the value it makes */
Node *p_anon(P *p);

/* A "reference to" value written as a statement: its call */
Node *p_ref_statement(P *p, Node *e);

/* A generic type of this name (lower case) the place sees, of any number of parameters */
int p_generic_named(P *p, const char *key);

/* Name<Args>, TOK at Name: the instance (the template, inside a generic's text read with placeholders) */
Type *p_generic_use(P *p);

/* The generics of this name: 0 none, 1 a type, 2 a routine */
int p_generic_kind(P *p, const char *key);

/* Max<Integer>(...), TOK at Max: the call of the instance */
Node *p_generic_call(P *p);

/* cls.Name<Args>(...), TOK at '<': a class's generic method's instance called; NULL if it has none */
Node *p_generic_member_call(P *p, Node *obj, Type *cls, const char *name, Pos pos);

/* A call of a generic routine's instances, its arguments still to read: a method's through obj
 * (NULL: Self) */
Node *p_generic_invoke(P *p, Node *obj, Sym *chain, Pos pos);

/* (expr.c) A method's call through obj (an object, a class, a record), its arguments still to
 * read; Self of the method being read (NULL outside one) */
Node *p_method_call(P *p, Node *obj, Sym *m, Pos pos);
Node *p_self_node(P *p, Pos pos);

/* (expr.c) A method's call through obj with its arguments read */
Node *p_method_call_args(P *p, Node *obj, Sym *m, Node **args, int nargs, int parens, Pos pos);

/* A class's generic method's header (TOK at '<' after its name): kept for its instances */
void p_generic_method_decl(P *p, Type *cls, Tok kind, int classmethod, const char *name, const char *start, Pos spos, int vis);

Node *p_args_call(P *p, Sym *proc, Node *procvar, Pos pos);

/* classes.c */
Type *p_class_type(P *p, Sym *tsym, Type *forward);

/* A record's member other than a field (method, property, class var, const, operator, a visibility word): 0 if none starts here */
int p_record_member(P *p, Type *t, int *vis);

/* Does TOK start a record's member other than a field? */
int p_record_word(P *p);

void p_class_body(P *p, Type *t);

/* expr.c: a property's value, a method's call through the virtual table */
Node *p_prop_read(P *p, Node *n);

Node *p_inherited(P *p, Pos pos, int statement);

Node *p_prop_write(P *p, Node *prop, Node *rhs, Pos pos);

/* x += y, -=, *=, /= at the operator token: the assignment x := x op y */
Node *p_op_assign(P *p, Node *e, int tok, Pos pos);

/* parse.c */
Node *p_statement(P *p);

void p_routine_params(P *p, Param **params, int *nparams, Type **result, int isfunc);
