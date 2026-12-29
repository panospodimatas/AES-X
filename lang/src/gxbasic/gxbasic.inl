/*
 * AES-X
 * gxBasic: what the compiler's parts share
 */

#include "gxbasic.h"
#include <ncomp/ncomp.h>
#include <stdarg.h>
#include <stddef.h>

/* Memory that lives as long as the compiler (zeroed) */
void *ar_alloc(NBasic *nb, size_t size);

char *ar_strndup(NBasic *nb, const char *s, size_t n);

char *ar_printf(NBasic *nb, const char *fmt, ...);

/* Growing text, on the heap */
typedef struct _buf_t Buf;
struct _buf_t
{
    char *p;
    size_t len;
    size_t cap;
};

void buf_add(Buf *b, const char *s);

void buf_addn(Buf *b, const char *s, size_t n);

void buf_printf(Buf *b, const char *fmt, ...);

void buf_free(Buf *b);

/* A statement's C, text, after what b has, each call's arguments from left to right (order.c); names: how many it used */
void gx_order(Buf *b, const char *text, int *names);

/* Growing arrays of pointers, in the arena */
typedef struct _vec_t Vec;
struct _vec_t
{
    void **p;
    int n;
    int cap;
};

void vec_push(NBasic *nb, Vec *v, void *x);

/* Case-insensitive ASCII compare */
int gx_eq(const char *a, const char *b);

/*---------------------------------------------------------------------------*/

typedef enum _tok_t
{
    TK_EOF,
    TK_EOL,
    TK_COLON,
    TK_ID,
    TK_INT,
    TK_FLOAT,
    TK_STR,
    TK_DATE,
    TK_PLUS,
    TK_MINUS,
    TK_STAR,
    TK_SLASH,
    TK_BSLASH,
    TK_CARET,
    TK_AMP,
    TK_EQ,
    TK_NE,
    TK_LT,
    TK_GT,
    TK_LE,
    TK_GE,
    TK_LPAREN,
    TK_RPAREN,
    TK_COMMA,
    TK_SEMI,
    TK_DOT,
    TK_HASH,
    TK_BANG,
    TK_COLONEQ,

    KW_AND,
    KW_AS,
    KW_BOOLEAN,
    KW_BYREF,
    KW_BYTE,
    KW_BYVAL,
    KW_CALL,
    KW_CASE,
    KW_CONST,
    KW_CURRENCY,
    KW_DATE,
    KW_DECLARE,
    KW_DIM,
    KW_DO,
    KW_DOUBLE,
    KW_EACH,
    KW_ELSE,
    KW_ELSEIF,
    KW_END,
    KW_ENUM,
    KW_EQV,
    KW_ERASE,
    KW_EXIT,
    KW_FALSE,
    KW_FOR,
    KW_FRIEND,
    KW_FUNCTION,
    KW_GLOBAL,
    KW_GOSUB,
    KW_GOTO,
    KW_IF,
    KW_IMP,
    KW_IN,
    KW_INTEGER,
    KW_IS,
    KW_LET,
    KW_LIKE,
    KW_LONG,
    KW_LONGLONG,
    KW_LOOP,
    KW_ME,
    KW_MOD,
    KW_NEW,
    KW_NEXT,
    KW_NOT,
    KW_NOTHING,
    KW_OBJECT,
    KW_ON,
    KW_OPTION,
    KW_OPTIONAL,
    KW_OR,
    KW_PARAMARRAY,
    KW_PRESERVE,
    KW_PRINT,
    KW_PRIVATE,
    KW_PROPERTY,
    KW_PUBLIC,
    KW_REDIM,
    KW_RESUME,
    KW_RETURN,
    KW_SELECT,
    KW_SET,
    KW_SINGLE,
    KW_STATIC,
    KW_STEP,
    KW_STOP,
    KW_STRING,
    KW_SUB,
    KW_THEN,
    KW_TO,
    KW_TRUE,
    KW_TYPE,
    KW_UNTIL,
    KW_VARIANT,
    KW_WEND,
    KW_WHILE,
    KW_WITH,
    KW_XOR,
    KW_LAST
} tok_t;

/* The types; TY_NONE is a Sub's result */
typedef enum _tykind_t
{
    TY_NONE,
    TY_BYTE,
    TY_INTEGER,
    TY_LONG,
    TY_LONGLONG,
    TY_SINGLE,
    TY_DOUBLE,
    TY_CURRENCY,
    TY_DATE,
    TY_STRING,
    TY_BOOLEAN,
    TY_VARIANT,
    TY_OBJECT,
    TY_UDT
} tykind_t;

typedef struct _udt_t Udt;
typedef struct _module_t Module;

typedef struct _ty_t Ty;
struct _ty_t
{
    uint8_t k;
    uint8_t arr;       /* an array of k */
    const char *tname; /* TY_UDT: the name As gave */
    Udt *udt;          /* and what it is, once known */
    Module *cls;       /* TY_OBJECT of a class; NULL for Object */
    uint8_t ptr;       /* LongPtr: a LongLong that a Declare passes as a pointer-sized integer */
    uint8_t any;       /* As Any of a Declare: what the caller gives, by address or ByVal */
    int32_t fixlen;    /* String * n: n characters, always */
    const char *fixname; /* String * NAME: the constant, until worked out */
};

typedef struct _tok_s Tok;
struct _tok_s
{
    int kind;
    int line;
    int col;
    const char *text; /* names (without the suffix) and string bytes */
    int len;
    char suffix; /* % & ! # $ @ ^ */
    uint8_t ty;  /* of a number */
    uint8_t space; /* a blank before */
    int64_t i;
    double d;
};

/*---------------------------------------------------------------------------*/

typedef enum _ex_t
{
    EX_INT,
    EX_FLOAT,
    EX_STR,
    EX_BOOL,
    EX_NAME,
    EX_CALL,
    EX_MEMBER,
    EX_UNARY,
    EX_BINARY,
    EX_PAREN,
    EX_MISSING,
    EX_NEW,     /* New C: s */
    EX_NOTHING,
    EX_TYPEOF,  /* TypeOf a Is s */
    EX_WITHREF, /* what the innermost With names */
    EX_NAMED,   /* name:=a, an argument by its parameter's name */
    EX_BYVAL,   /* ByVal a, an argument to a Declare */
    EX_ADDROF   /* AddressOf s */
} ex_t;

typedef struct _expr_t Expr;
struct _expr_t
{
    int kind;
    int line;
    int col;
    uint8_t ty;
    char suffix;
    int op;
    int64_t i;
    double d;
    const char *s; /* name, member or string bytes */
    int slen;
    Expr *a; /* operand, callee, object */
    Expr *b;
    Vec args;
};

typedef struct _bound_t Bound;
struct _bound_t
{
    Expr *lo; /* NULL: Option Base */
    Expr *hi;
};

typedef struct _decl_t Decl;
struct _decl_t
{
    const char *name;
    char suffix;
    int line;
    int col;
    Ty ty;
    int has_as;
    int ndims; /* -1 not an array, 0 a dynamic one, else bounds */
    Bound *bounds;
    Expr *init;
    int isnew;      /* As New */
    int withevents; /* WithEvents */
    Expr *target;   /* ReDim of a member (x.a(...), .a(...)): the array; name is its last name */
};

typedef struct _param_t Param;
struct _param_t
{
    const char *name;
    char suffix;
    int line;
    int col;
    Ty ty;
    int byval;
    int optional;
    int paramarray;
    Expr *def;
    int ansi; /* a Declare's ByVal String: passed as a ByRef String, sent as ANSI and copied back */
};

typedef enum _st_t
{
    ST_DIM,
    ST_CONST,
    ST_ASSIGN,
    ST_CALL,
    ST_IF,
    ST_SELECT,
    ST_FOR,
    ST_DO,
    ST_EXIT,
    ST_GOTO,
    ST_LABEL,
    ST_PRINT,
    ST_REDIM,
    ST_ERASE,
    ST_END,
    ST_STOP,
    ST_RANDOMIZE,
    ST_ONERROR,
    ST_RESUME,
    ST_GOSUB,
    ST_RETURN,
    ST_OPEN,
    ST_CLOSE,
    ST_WRITE,
    ST_INPUT,
    ST_LINEINPUT,
    ST_GET,
    ST_PUT,
    ST_SEEK,
    ST_NAME,
    ST_FOREACH,
    ST_SET,
    ST_WITH,
    ST_RAISE, /* RaiseEvent label(items) */
    ST_ONGOTO, /* (A13 V5) On a GoTo items (an ST_GOTO each); flag: GoSub */
    ST_LSET,   /* LSet a = b; flag: RSet */
    ST_LOCK,   /* Lock #a, b To c; flag: Unlock */
    ST_WIDTH   /* Width #a, b */
} st_t;

/* On Error and Resume: flag */
typedef enum _oe_t
{
    OE_GOTO,   /* On Error GoTo label; Resume label */
    OE_ZERO,   /* On Error GoTo 0 */
    OE_NEXT,   /* On Error Resume Next; Resume Next */
    OE_RESUME, /* Resume */
    OE_MINUS1  /* On Error GoTo -1 */
} oe_t;

/* Where a Dim is: storage of a declaration */
typedef enum _sc_t
{
    SC_DIM,
    SC_PRIVATE,
    SC_PUBLIC,
    SC_STATIC
} sc_t;

/* Do loops */
typedef enum _do_t
{
    DO_NONE,
    DO_WHILE,
    DO_UNTIL,
    DO_LOOP_WHILE,
    DO_LOOP_UNTIL
} do_t;

typedef struct _caseitem_t CaseItem;
struct _caseitem_t
{
    int kind; /* 0 value, 1 a To b, 2 Is op value */
    int op;
    Expr *a;
    Expr *b;
};

typedef struct _case_t Case;
struct _case_t
{
    int line;
    int is_else;
    Vec items;
    Vec body;
};

typedef struct _pitem_t PItem;
struct _pitem_t
{
    int kind; /* 0 expression, 1 Spc, 2 Tab, 3 a separator alone */
    Expr *e;
    int sep; /* 0, TK_SEMI or TK_COMMA after it */
};

typedef struct _stmt_t Stmt;
struct _stmt_t
{
    int kind;
    int line;
    int col;
    int endline;
    int flag; /* sc_t, do_t, exit's keyword, ReDim Preserve, While...Wend */
    Expr *a;
    Expr *b;
    Expr *c;
    Expr *d;
    Vec body;
    Vec els;
    Vec decls;
    Vec cases;
    Vec items;
    const char *label;
    int elseif;
};

typedef struct _sym_t Sym;

typedef struct _proc_t Proc;
struct _proc_t
{
    const char *name;
    char suffix;
    int line;
    int col;
    int endline;
    int is_func;
    int is_private;
    int is_static;
    int prop; /* Property Get 1, Let 2, Set 3 */
    const char *lib;   /* Declare: the DLL, NULL for a procedure of the program */
    const char *alias; /* its entry point, when not the name */
    int cdecl;         /* CDecl, not stdcall (x86) */
    const char *cname;
    Vec params;
    Ty ret;
    Vec body;
    Module *mod;
    Sym *sym;
};

typedef struct _enumdef_t EnumDef;
struct _enumdef_t
{
    const char *name;
    int line;
    int col;
    int is_private;
    Vec members; /* Decl, init may be NULL */
};

typedef struct _scope_t Scope;

/* A named control of a form's .xfm */
/* gxrt.h's gxkind_t that the compiler names: the descriptors' kinds (ncomp.h), then a menu item and a timer */
#define GX_K_IMAGEVIEW NC_KIND_IMAGEVIEW
#define GX_K_PICTURE NC_KIND_PICTURE
#define GX_K_SHAPE NC_KIND_SHAPE
#define GX_K_DRIVELIST NC_KIND_DRIVELIST
#define GX_K_DIRLIST NC_KIND_DIRLIST
#define GX_K_FILELIST NC_KIND_FILELIST
#define GX_K_LAYOUT NC_KIND_LAYOUT
#define GX_K_MENUITEM NC_KIND_MENUITEM
#define GX_K_TIMER NC_KIND_TIMER
#define GX_K_NONVISUAL NC_KIND_NONVISUAL

typedef struct _fctl_t FCtl;
struct _fctl_t
{
    const char *name;
    int kind; /* gxkind_t */
    int line;
    int disabled;      /* the .xfm says so: Enabled starts False */
    int interval;      /* a timer's milliseconds */
    int index;         /* an element of a control array: its index + 1; 0 none */
    const NComp *comp; /* its component; NULL a menu item's, a timer's (by its kind) */
    const char *uctl;  /* (A13 V7) a user control's: its .ctl's name (ControlClass); NULL no user control */
    Module *uc;        /* and that module */
};

/* Type ... End Type */
struct _udt_t
{
    const char *name;
    const char *cname;
    int line;
    int col;
    int is_private;
    Vec members; /* Decl */
    Module *mod;
    int state;    /* 0 not worked out, 1 working, 2 done */
    int has_init; /* fixed arrays inside: Name__init allocates them */
    int dll;      /* a DLL gets a copy laid out as C has it (struct Name__dll): Strings, fixed arrays or LongPtrs inside */
};

struct _module_t
{
    const char *path;
    const char *file; /* for #line: '/' separators */
    const char *name;
    int is_class;     /* a .cls file */
    const char *cptr; /* its objects in C: "Name *" */
    Tok *toks;
    int ntoks;
    int option_explicit;
    int option_base;
    int compare_text;
    uint8_t deftype[26]; /* DefInt A-Z ...: the type of a name without one, by its first letter (0 Variant) */
    Vec thunks;          /* Proc: AddressOf's, a stdcall function each */
    Vec decls; /* ST_DIM and ST_CONST */
    Vec enums;
    Vec types;      /* Udt */
    Vec events;     /* Proc: a class's Event declarations */
    Vec implements; /* Tok: Implements Name */
    int is_iface;   /* a class some other Implements: calls on it go by name */
    Vec ifaces;     /* Module: what Implements names */
    int is_form;    /* a .frm: a class with a window, its form from the .xfm beside it */
    int uc;         /* (A13 V7) a .ctl: is_form too, but it is made in a control of another form's */
    const char *ucevt; /* its handlers of its user controls' Events: GxUcEvt's, and their functions' declarations */
    const char *ucdecl;
    int nucevt;
    Vec ucseen;     /* Proc: those handlers */
    const char *nfpath;    /* the .xfm's */
    const char *formname;  /* the .xfm's root object's name */
    const char *formtitle;
    int mdi;               /* (A13 V7) 1 an MDI form's child, 2 an MDI form */
    const char *formtext;  /* the .xfm's text: the program carries it */
    Vec fctls;  /* FCtl */
    int fmenus; /* the .xfm has a menu bar */
    Vec procs;
    Scope *scope;
};

/*---------------------------------------------------------------------------*/

typedef enum _sy_t
{
    SY_VAR,
    SY_CONST,
    SY_PROC,
    SY_ENUM,
    SY_ENUMMEM,
    SY_MODULE,
    SY_TYPE
} sy_t;

typedef enum _sv_t
{
    SV_GLOBAL,
    SV_MODULE,
    SV_LOCAL,
    SV_STATIC,
    SV_BYVAL,
    SV_BYREF,
    SV_RET,
    SV_FIELD /* a class's: Me->name */
} sv_t;

typedef struct _val_t Val;
struct _val_t
{
    uint8_t k;
    int64_t i; /* integers and Boolean */
    double d;
    const char *s;
    int slen;
};

struct _sym_t
{
    int kind;
    const char *name;
    const char *cname;
    Ty ty;
    int ndims; /* arrays: -1 not known (a parameter) */
    int storage;
    int fixed;
    int pub;
    int line;
    int col;
    Module *mod;
    Decl *decl;
    Proc *proc;
    EnumDef *en;
    Udt *udt;
    Proc *pget; /* a property's procedures */
    Proc *plet;
    Proc *pset;
    int autonew;       /* Dim x As New C */
    int withevents;    /* Dim WithEvents x As C */
    const char *wlib;  /* (A13 V6) WithEvents x As Winsock: the run-time class, for its events; NULL another */
    FCtl *wctl;        /* (A13 V4) WithEvents x As CommandButton: what kind of control, for its events; NULL a class */
    Val cv;
    int state; /* constants: 0 not worked out, 1 working, 2 done */
    Sym *alias; /* in the program's public names: the module's own */
    Sym *next;
};

#define GX_BUCKETS 128

struct _scope_t
{
    Sym *b[GX_BUCKETS];
};

/*---------------------------------------------------------------------------*/

struct _gxasic_t
{
    void *arena;
    Vec modules;
    Vec messages;
    Vec out_names;
    Vec out_texts;
    Vec out_sizes;
    uint32_t errors;
    Scope globals;
    Vec udts; /* in the order C must define them */
    int parsed; /* gx_parse() has read every module */
    Vec defines; /* GxDefine: the constants of #If (nbasic_define) */
};

/* A conditional compilation constant */
typedef struct _gxdefine_t GxDefine;
struct _gxdefine_t
{
    const char *name;
    int64_t value;
};

void gx_error(NBasic *nb, const Module *mod, int line, int col, const char *fmt, ...);
void gx_warning(NBasic *nb, const Module *mod, int line, int col, const char *fmt, ...); /* (A13) it still builds */

void gx_lex(NBasic *nb, Module *mod, const char *text, uint32_t size);

void gx_form_scan(NBasic *nb, Module *mod, const char *path, const char *text, uint32_t size);

void gx_parse(NBasic *nb, Module *mod);

void gx_emit(NBasic *nb);

void gx_builtin_names(void (*add)(void *data, const char *name), void *data);

void gx_output(NBasic *nb, const char *name, Buf *text);

const char *gx_kwname(int kind);

/* emit.c: the members of a form that its code has without Me (A13 V3) */
const char *const *em_formown(void);
const char *const *em_mdiown(void);     /* (A13 V7) an MDI form's */
const char *const *em_ucown(void);      /* (A13 V7) a user control's, beyond a form's */
int em_ownname(const Module *mod, const char *name); /* is it one of its form's own? */

Sym *scope_find(Scope *s, const char *name);

Sym *scope_next(Sym *from, const char *name);

void scope_add(Scope *s, Sym *sym);
