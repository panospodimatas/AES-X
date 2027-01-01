/*
 * AES-X
 * gxPascal: what the compiler's parts share
 *
 * The compiler reads Pascal the way Pascal was made to be read: in one pass,
 * every name declared before it is used. parse.c checks types as it parses and
 * builds typed trees of statements and expressions; emit.c writes them as C.
 */

#include "gxpascal.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

/* The IDE links gxBasic's compiler too, which has helpers of these names */
#define ar_alloc np_ar_alloc
#define ar_printf np_ar_printf
#define ar_strndup np_ar_strndup
#define buf_add np_buf_add
#define buf_addn np_buf_addn
#define buf_free np_buf_free
#define buf_printf np_buf_printf
#define scope_find np_scope_find
#define vec_push np_vec_push

typedef struct _unit_t Unit;
typedef struct _type_t Type;
typedef struct _sym_t Sym;
typedef struct _node_t Node;
typedef struct _proc_t Proc;
typedef struct _scope_t Scope;

/*---------------------------------------------------------------------------*/
/* Memory that lives as long as the compiler, growing text and arrays */

void *ar_alloc(NPascal *np, size_t size);

char *ar_strndup(NPascal *np, const char *s, size_t n);

char *ar_strdup(NPascal *np, const char *s);

char *ar_printf(NPascal *np, const char *fmt, ...);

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

/* A file's C, text, after what b has: each call's arguments from left to right (order.c) */
void np_order(Buf *b, const char *text);

typedef struct _vec_t Vec;
struct _vec_t
{
    void **p;
    int n;
    int cap;
};

void vec_push(NPascal *np, Vec *v, void *x);

/* ASCII lower case, in the arena */
char *np_lower(NPascal *np, const char *s);

int np_eq(const char *a, const char *b);

/* the unit's own {$DEFINE} symbols: the command line's (driver.c) */
struct _unit_t;
void np_unit_defines(NPascal *np, struct _unit_t *u);
/* rscconv.c: an Atari .RSC in a 64-bit GEM's layout (GemX's), offsets kept */
int np_rsc_native(const uint8_t *f, size_t n, uint8_t **out, size_t *outn);

/*---------------------------------------------------------------------------*/
/* Modes (P15) */

typedef enum _mode_t
{
    MODE_DELPHI,
    MODE_TP,
    MODE_PUREPASCAL,
    MODE_STPASCAL,
    MODE_PERSONAL,
    MODE_FPC
} Mode;

/* 16-bit Integer and short strings by default */
#define MODE_OLD(m) ((m) != MODE_DELPHI)
/* CCD's family: LOOP ... EXIT IF ... END */
#define MODE_ST(m) ((m) == MODE_STPASCAL || (m) == MODE_PERSONAL)

/*---------------------------------------------------------------------------*/
/* Tokens */

typedef enum _tok_t
{
    TK_EOF,
    TK_ID,
    TK_INT,
    TK_REAL,
    TK_STR, /* 'text', #13, ^M and their joins */
    TK_PLUS,
    TK_MINUS,
    TK_STAR,
    TK_SLASH,
    TK_EQ,
    TK_NE,
    TK_LT,
    TK_GT,
    TK_LE,
    TK_GE,
    TK_LPAREN,
    TK_RPAREN,
    TK_LBRACK,
    TK_RBRACK,
    TK_COMMA,
    TK_SEMI,
    TK_COLON,
    TK_ASSIGN,
    TK_DOT,
    TK_DOTDOT,
    TK_CARET,
    TK_AT,
    TK_PLUSEQ,
    TK_MINUSEQ,
    TK_STAREQ,
    TK_SLASHEQ,

    /* Reserved words */
    KW_FIRST,
    KW_AND = KW_FIRST,
    KW_ARRAY,
    KW_AS,
    KW_ASM,
    KW_BEGIN,
    KW_CASE,
    KW_CLASS,
    KW_CONST,
    KW_CONSTRUCTOR,
    KW_DESTRUCTOR,
    KW_DIV,
    KW_DO,
    KW_DOWNTO,
    KW_ELSE,
    KW_END,
    KW_EXCEPT,
    KW_FILE,
    KW_FINALIZATION,
    KW_FINALLY,
    KW_FOR,
    KW_FUNCTION,
    KW_GOTO,
    KW_IF,
    KW_IMPLEMENTATION,
    KW_IN,
    KW_INHERITED,
    KW_INITIALIZATION,
    KW_INTERFACE,
    KW_IS,
    KW_LABEL,
    KW_LIBRARY,
    KW_MOD,
    KW_NIL,
    KW_NOT,
    KW_OBJECT,
    KW_OF,
    KW_OR,
    KW_PACKED,
    KW_PROCEDURE,
    KW_PROGRAM,
    KW_PROPERTY,
    KW_RAISE,
    KW_RECORD,
    KW_REPEAT,
    KW_SET,
    KW_SHL,
    KW_SHR,
    KW_STRING,
    KW_THEN,
    KW_TO,
    KW_TRY,
    KW_TYPE,
    KW_UNIT,
    KW_UNTIL,
    KW_USES,
    KW_VAR,
    KW_WHILE,
    KW_WITH,
    KW_XOR,
    /* ST Pascal and Personal Pascal only */
    KW_LOOP,
    KW_LAST
} Tok;

typedef struct _pos_t Pos;
struct _pos_t
{
    const char *file;
    int line;
    int col;
};

typedef struct _token_t Token;
struct _token_t
{
    Tok k;
    Pos pos;
    const char *at;   /* where it starts in its text (a generic's text is read again from there) */
    const char *text; /* a name as written */
    const char *key;  /* lower case */
    int64_t ival;
    int ubig;           /* TK_INT: a decimal past Int64's range (a QWord) */
    double rval;
    char *str; /* TK_STR's bytes */
    int slen;
};

/* One source text being read: a unit's file, or an include inside it */
typedef struct _src_t Src;
struct _src_t
{
    const char *path;
    const char *text;
    const char *p;
    const char *end;
    int line;
    const char *linestart;
    Src *prev; /* the file that included this one */
};

#define MAX_IFS 64

typedef struct _lexer_t Lexer;
struct _lexer_t
{
    NPascal *np;
    Unit *unit;
    Src *src;
    Token tok;  /* the current one */
    Token peek; /* the next, when looked at */
    int havepeek;
    /* {$IFDEF}: for each level, whether its text is read (1), skipped (0), or skipped for good (-1: a branch was taken) */
    int ifs[MAX_IFS];
    int nifs;
};

void lex_open(Lexer *lx, NPascal *np, Unit *u, const char *path, const char *text, size_t size);

void lex_next(Lexer *lx);

/* Read part of a text again (a generic's): from start to end, start at line (linestart its line's first byte) */
void lex_open_range(Lexer *lx, NPascal *np, Unit *u, const char *path, const char *start, const char *end, int line, const char *linestart);

Token *lex_peek(Lexer *lx);

/* The names after the current token and its dot (Vcl.Samples.Spin.TSpinEdit's Samples.Spin.TSpinEdit: n of them, where
 * each ends), and what follows the last: nothing is read */
int lex_dots(Lexer *lx, const char **start, const char **ends, int max);

/* Read on from at, a place lex_dots() gave: the current token becomes a name, text */
void lex_rename(Lexer *lx, const char *text, const char *at);

const char *tok_name(Tok k);

/*---------------------------------------------------------------------------*/
/* Types */

typedef enum _tkind_t
{
    T_VOID,
    T_INT,
    T_BOOL,
    T_CHAR,  /* one byte */
    T_WCHAR, /* UTF-16 unit */
    T_ENUM,
    T_REAL,
    T_STR,  /* AnsiString: refcounted UTF-8 (GxStr) */
    T_SSTR, /* ShortString, string[N] */
    T_PTR,  /* base NULL: Pointer */
    T_NIL,
    T_ARRAY,
    T_DYN,
    T_OPEN, /* open array parameter */
    T_RECORD,
    T_SET,
    T_FILE, /* base NULL: untyped file */
    T_TEXT,
    T_PROC,
    T_UNTYPED /* var x (no type) */
    ,
    T_CLASS,    /* a reference to an object of a class */
    T_OBJECT,   /* Turbo Pascal's object: a value, maybe with a virtual table */
    T_CLASSREF, /* class of T: a class table */
    T_INTF      /* an interface: an object and the method table of its class for the interface */
} TKind;

typedef struct _param_t Param;

/* An attribute ([Name(args)] before a declaration, Delphi's): its class (a TCustomAttribute's
 * descendant), its constructor's arguments as written, and the hidden routine that makes it
 * (np_rtti_ext's, when the program uses Rtti) */
typedef struct _attr_t Attr;
struct _attr_t
{
    Type *cls;
    const char *args;   /* "(1, 'x')", "" none */
    struct _proc_t *make;
    Attr *next;
};

struct _type_t
{
    TKind k;
    int size;           /* bytes */
    int64_t lo, hi;     /* ordinals; arrays: index bounds */
    int isunsigned;     /* T_INT */
    Type *base;         /* subrange host; pointer target; array and set element; file record */
    Type *index;        /* array index type */
    Sym **fields;       /* records */
    int nfields;
    Sym **values;       /* enums */
    int nvalues;
    int sslen;          /* T_SSTR: most characters */
    Param *params;      /* T_PROC */
    int nparams;
    Type *result;
    int ofobject;
    Sym *tsym;          /* the type's name, when it has one */
    const char *cname;  /* C type */
    int id;
    int managed;        /* holds strings or dynamic arrays */
    int emitted;
    Unit *unit;         /* where declared */
    int isreal32;       /* Single */
    int packed;         /* T_RECORD: packed record, its fields with no padding between them */
    int bitpacked;      /* Free Pascal's bitpacked record (ordinal fields as C bit-fields) or array */
    int packrec;        /* T_RECORD: {$PACKRECORDS n} where it was declared: C's #pragma pack(n) */
    int cp;             /* T_STR: AnsiString(CP)'s code page (0 the system's, UTF-8; 65001 UTF8String; 65535 RawByteString) */
    int ebits;          /* a bitpacked array of ordinals: each one's bits (its bytes a bit string), 0 a plain array */
    int esigned;
    /* classes and objects */
    Type *parent;       /* the class or object it descends from */
    Scope *members;     /* its own fields, methods, properties */
    Vec vmethods;       /* Proc * by virtual slot, the parent's first */
    int hasvmt;         /* T_OBJECT: has virtual methods, so a _vmt field */
    int vmtafter;       /* T_OBJECT: _vmt comes after this many of allfields */
    Vec allfields;      /* Sym *: the parent's fields, then its own (the C struct) */
    int isforward;      /* class; declared, its body still to come */
    Vec intfs;          /* T_CLASS: the interfaces it says it implements */
    Proc *vproc_unused;
    Type *helperfor;    /* a class or record helper (a T_RECORD of members, no fields): the type it helps */
    const char *guid;   /* T_INTF: its ['{...}'] */
    int isref;          /* T_INTF: "reference to procedure/function": params, nparams, result say which; its Invoke */
    struct _generic_t *ofgen; /* an instance of a generic type (TList<Integer>): which, and with what */
    Type **genargs;
    int ngenargs;
    int isinst;         /* an instance's, or a type made while reading one: written in every unit that uses it, guarded */
    int isgenparam;     /* a generic's parameter while its text is read once without types (T) */
    int bodiesdone;     /* an instance whose methods' bodies are read */
    int rttiid;         /* its run-time type information's number (np_RTTI_<n>, emit.c), 0 none yet */
    int winbool;        /* T_BOOL: ByteBool, WordBool, LongBool, QWordBool (any value not 0 is True) */
    int infields;       /* a record whose fields are being read (it cannot hold itself) */
    /* the Rtti unit's extended information ({$RTTI}): which members' (methods, properties,
       fields: bits 1 private, 2 protected, 4 public, 8 published), and what the hidden routines
       and tables say (np_rtti_ext, emit.c's i_rttix) */
    int rttivis[3];
    int rttivisset;
    struct _rttix_t *rx;
    Attr *attrs;        /* its attributes ([Name] before its declaration) */
    /* a record's management operators (Free Pascal's): Initialize, Finalize, AddRef, Copy */
    struct _proc_t *mop[4];
};

/* A type's extended run-time type information (the Rtti unit's): its members and the hidden
 * routines that reach them -- a method's call, a property's reader and writer (Proc *, NULL
 * none), a managed value's release and reference */
typedef struct _rttix_t
{
    Vec fields;   /* Sym * */
    Vec meths;    /* Sym * (each overload its own) */
    Vec minv;     /* Proc * */
    Vec props;    /* Sym * */
    Vec pget;     /* Proc * */
    Vec pset;     /* Proc * */
    Proc *fini, *ref;
    int emitted;
} RttiX;

typedef enum _pmode_t
{
    PM_VALUE,
    PM_VAR,
    PM_CONST,
    PM_OUT
} PMode;

struct _param_t
{
    const char *name;
    Type *ty;
    PMode mode;
    Node *def; /* default value */
    Attr *attrs;
    int byref;  /* constref in an external routine: C gets its address */
};

/*---------------------------------------------------------------------------*/
/* Constant values */

typedef enum _vkind_t
{
    V_NONE,
    V_INT,
    V_REAL,
    V_STR,
    V_SET,
    V_NIL
    ,
    V_CLASS
} VKind;

typedef struct _val_t Val;
struct _val_t
{
    VKind k;
    int64_t i;
    double r;
    char *s;
    int slen;
    uint8_t set[32];
    Type *cls;         /* V_CLASS: the class whose table this is */
};

/*---------------------------------------------------------------------------*/
/* Symbols */

typedef enum _skind_t
{
    SK_CONST,
    SK_TYPE,
    SK_VAR,
    SK_PARAM,
    SK_FIELD,
    SK_PROC,
    SK_UNIT,
    SK_LABEL,
    SK_BUILTIN
    ,
    SK_PROPERTY
} SKind;

struct _sym_t
{
    SKind k;
    const char *name;  /* as declared */
    const char *key;   /* lower case */
    Type *ty;
    Val v;             /* SK_CONST */
    Unit *unit;
    Proc *owner;       /* the routine it is local to; NULL when global */
    const char *cname;
    const char *rtname; /* a generic class instance's ClassName: TList<System.Integer> */
    PMode pmode;       /* SK_PARAM */
    Proc *proc;        /* SK_PROC */
    int builtin;       /* SK_BUILTIN */
    Node *init;        /* typed constant, initialised variable */
    int64_t typedconst; /* (a record's field: its variant part's arm, 1000 for each level) */
    int upref;         /* used by a nested routine: lives in the frame */
    Sym *next;         /* in its scope */
    Sym *inext;        /* in its scope's index */
    Sym *overload;     /* the next routine of the same name */
    Pos pos;
    int labelused;
    int labeldefined;
    int absolute;      /* var x: T absolute y */
    Sym *absvar;
    int64_t absaddr;   /* absolute $4BA: an Atari system variable's address (absvar NULL) */
    int isextern;      /* Free Pascal's "external [name 'x']" variable: another unit's public x (extof) or C's x (extname) */
    Sym *extof;
    const char *extname;
    Unit *ofunit;      /* SK_UNIT */
    struct _prop_t *prop; /* SK_PROPERTY */
    struct _generic_t *gen; /* SK_TYPE of a generic: its key is "name`<number of parameters>" */
    int visibility;    /* 0 public, 1 private, 2 protected, 3 published */
    int threadvar;     /* a threadvar: each thread's own (C's _Thread_local) */
    int classvar;
    Attr *attrs;       /* a member's attributes */
    int bitw;          /* a bitpacked record's field that is a C bit-field: its bits (0: a member of its own) */
};

struct _scope_t
{
    Sym *first;
    Scope *parent;
    Unit *unit;
    Proc *proc;
    /* with: the record whose fields this scope adds */
    Type *withtype;
    int withtemp;
    Type *selfclass;   /* a method's body: the class whose members it sees */
    Sym *selfsym;
    Type *nestof;      /* a class's or record's body: its nested types, seen while it is read */
    /* a unit's scope with many names (Windows has thousands): scope_find's index of them */
    NPascal *np;       /* its memory; NULL: no index */
    Sym **index;
    Sym *indexed;      /* the first name when the index was last brought up to date */
};

Sym *scope_find(Scope *s, const char *key);

/*---------------------------------------------------------------------------*/
/* Routines */

struct _proc_t
{
    Sym *sym;
    Param *params;
    int nparams;
    Sym **psyms;       /* the parameters' symbols */
    Type *result;
    Sym *resultvar;
    const char *resname; /* Free Pascal's operator ... R: T: the result's own name */
    Scope *scope;
    Proc *parent;      /* the routine it is nested in */
    int level;         /* 0: global */
    Node *body;
    Vec locals;        /* Sym * (vars, typed consts) */
    Vec localvalues;   /* Node *: the assignments of the locals declared with a value */
    Vec nested;        /* Proc * */
    Vec labels;        /* Sym * */
    int forward;
    int defined;
    int external;
    const char *extlib;
    const char *extname;
    int extindex;      /* external 'lib' index n: the library's routine by its number */
    int cdecl;
    int trap;          /* ST Pascal's GEMDOS(n) 1, BIOS(n) 2, XBIOS(n) 3 */
    int trapno;
    int hasframe;      /* nested routines use its locals */
    int ntemps;
    Vec temps;         /* Type * of each temporary */
    int nloops;
    int inlined;
    int ininterface;
    Pos pos;
    const char *cname;
    int isfunc;
    /* methods */
    Type *ofclass;     /* the class or object it belongs to */
    Sym *selfsym;
    int isvirtual;
    int isabstract;
    int isoverride;
    int ismsg;         /* message 5: 1, message 'x': 2 */
    int64_t msgid;
    const char *msgstr;
    int vslot;         /* its place in the virtual table, -1 none */
    int isctor;
    int isdtor;
    int isclassmethod;
    int isstaticclass;  /* class method with static: no Self */
    int isoverload; /* a method with overload: calls see the ancestors' of its name too */
    int isrecctor;     /* a record's constructor: a method, and TRec.Create(...) makes a record */
    int isoperator;    /* a record's class operator: its key is "operator <name>" */
    int heapframe;     /* it makes anonymous methods: its frame is on the heap, counted, kept by them */
    struct _generic_t *ofgen; /* an instance of a generic routine: which, with what */
    Type **genargs;
    int ngenargs;
    int isinst;
    int bodydone;
    int thunked;       /* its closure's Invoke and table are written */
    Proc *overridden;
};

/*---------------------------------------------------------------------------*/
/* Expressions and statements */

typedef enum _nkind_t
{
    /* expressions */
    E_CONST,
    E_VAR,    /* sym */
    E_FIELD,  /* a.sym */
    E_INDEX,  /* a[b] */
    E_DEREF,  /* a^ */
    E_ADDR,   /* @a */
    E_CALL,   /* proc (sym) or a procedural value (a), args */
    E_BUILTIN,/* op = builtin, args */
    E_UNOP,   /* op: TK_MINUS, KW_NOT, TK_PLUS */
    E_BINOP,  /* op */
    E_CONV,   /* a converted to ty */
    E_SETCONS,/* args: elements or E_RANGE */
    E_RANGE,
    E_STRCHAR,/* s[i] of a string */
    E_WITHREF,/* the record of with number op */
    E_PROCREF,/* a routine as a value: sym */
    E_AGG,    /* a typed constant's (a, b, c) or (x: 1; y: 2): args, in order of the elements or fields */
    E_PROP,   /* a property: a the object, sym the property, args the index arguments */
    E_SELFCLASS, /* the class of an object: a; as a class reference */
    E_ARRCONS, /* [a, b, c] for an open array parameter: args, ty the parameter's type */
    E_COND,    /* if args[0] then a else b */
    E_CLOSURE, /* a "reference to" value (ty) made of a routine, a method (a: its object) or an anonymous method: sym */

    /* statements */
    S_EMPTY,
    S_ASSIGN,
    S_CALL,
    S_BLOCK,
    S_IF,
    S_WHILE,
    S_REPEAT,
    S_FOR,
    S_CASE,
    S_WITH,
    S_GOTO,
    S_LABEL,
    S_EXIT,
    S_BREAK,
    S_CONTINUE,
    S_LOOP,
    S_EXITIF
    ,
    S_TRY,      /* op 0 except: args S_ON handlers, elsepart; op 1 finally: c */
    S_ON,       /* on [sym:] ty do a */
    S_RAISE     /* a, or NULL to raise again */
} NKind;

typedef struct _casearm_t CaseArm;
struct _casearm_t
{
    Node **labels; /* E_CONST or E_RANGE */
    int nlabels;
    Node *body;
};

struct _node_t
{
    NKind k;
    int op;
    Type *ty;
    Pos pos;
    Node *a, *b, *c, *d;
    Node **args;
    int nargs;
    Sym *sym;
    Val v;
    int lvalue;
    int temp;          /* the temporary that holds its value, -1 none */
    int loop;          /* S_FOR/S_WHILE/...: its number; S_BREAK etc.: the loop's */
    int wraps; /* a constant shifted out of 32 bits (1 shl 31): its low bits go into a 32-bit variable */
    int down;
    CaseArm *arms;
    int narms;
    Node *elsepart;
    int withno;
    int field;         /* E_STRCHAR etc */
    int width, prec;   /* write's :w:d, as nodes in c/d */
    int up;            /* E_VAR: how many frames up */
    Type *opty;        /* E_BINOP: the type the operation works in (comparisons' operands) */
    int noparens;      /* E_CALL written without ( ): may be the routine as a value */
    int nodispatch;    /* E_CALL of a method: inherited, so not through the virtual table */
    int isctorcall;    /* E_CALL of a constructor on a class: makes the object */
    int cthunk;        /* E_PROCREF: Pure Pascal's routine handed to C as a pointer (through np_cb_) */
    int namedopen;     /* Reset/Rewrite: ST Pascal's Reset(F, Name), the name assigned first */
};

/*---------------------------------------------------------------------------*/
/* Built-in routines */

typedef enum _builtin_t
{
    B_WRITE = 1,
    B_WRITELN,
    B_WRITESTR,
    B_READSTR,
    B_READ,
    B_READLN,
    B_LENGTH,
    B_SETLENGTH,
    B_COPY,
    B_POS,
    B_DELETE,
    B_INSERT,
    B_CONCAT,
    B_CHR,
    B_ORD,
    B_SUCC,
    B_PRED,
    B_INC,
    B_DEC,
    B_HIGH,
    B_LOW,
    B_SIZEOF,
    B_DEFAULT,  /* Default(T): its zero value */
    B_DEFCOMPARE, /* DefaultCompare(A, B): -1, 0, 1 for any type (strings by text, the rest by value or bytes) */
    B_DEFEQUALS,  /* DefaultEquals(A, B) */
    B_DEFHASH,    /* DefaultHash(A): an Integer */
    B_ABS,
    B_SQR,
    B_SQRT,
    B_SIN,
    B_COS,
    B_ARCTAN,
    B_EXP,
    B_LN,
    B_TRUNC,
    B_ROUND,
    B_FRAC,
    B_INT,
    B_ODD,
    B_HALT,
    B_NEW,
    B_DISPOSE,
    B_GETMEM,
    B_SAR8, /* SarShortint, SarSmallint, SarLongint, SarInt64 */
    B_SAR16,
    B_SAR32,
    B_SAR64,
    B_FREEMEM,
    B_ASSIGNED,
    B_NAMEOF,
    B_ASSIGN,
    B_RESET,
    B_REWRITE,
    B_APPEND,
    B_CLOSE,
    B_FLUSH,
    B_SETTEXTBUF,
    B_EOF,
    B_EOLN,
    B_IORESULT,
    B_STR,
    B_VAL,
    B_UPCASE,
    B_RANDOM,
    B_RANDOMIZE,
    B_PARAMCOUNT,
    B_PARAMSTR,
    B_FILLCHAR,
    B_MOVE,
    B_INCLUDE,
    B_EXCLUDE,
    B_PI,
    B_LO,
    B_HI,
    B_SWAP,
    B_STRINGOFCHAR,
    B_SEEK,
    B_FILEPOS,
    B_FILESIZE,
    B_BLOCKREAD,
    B_BLOCKWRITE,
    B_ERASE,
    B_RENAME,
    B_PTR,
    B_ADDR,
    B_EXIT,
    B_BREAK,
    B_CONTINUE,
    B_PAGE,
    B_GET,
    B_PUT,
    B_LOWERCASE,
    B_UPPERCASE,
    B_SHL,
    B_SHR,
    B_NPCLASSNAME,
    B_NPCLASSOF,
    B_NPCLASSPARENT,
    B_NPCLASSINFO,
    B_TYPEINFO,
    B_NPINHERITS,
    B_FAIL,
    B_SUPPORTS,
    B_INITIALIZE,     /* Initialize(X[, Count]): a managed value's start (its records' Initialize operators) */
    B_FINALIZE,       /* Finalize(X[, Count]) */
    B_INITARRAY,      /* InitializeArray(P, TypeInfo(T), Count) */
    B_FINIARRAY,      /* FinalizeArray(P, TypeInfo(T), Count) */
    B_ISMANAGED,      /* IsManagedType(T): a constant */
    B_PACK,           /* Pack(A, I, Z): Z's elements from A's, from I (ISO's) */
    B_BITSIZEOF,      /* BitSizeOf(T or X): its bits (a bitpacked element's own) */
    B_UNPACK,         /* Unpack(Z, A, I) */
    B_ROUNDTO_unused,
    B_TYPEOF,
    B_OFS,
    B_SEG,
    B_GETFRAME,
    B_FILLWORD,
    B_FILLDWORD,
    B_REALLOCMEM,
    B_ASSERT,
    B_LAST
} Builtin;

/*---------------------------------------------------------------------------*/
/* Units */

typedef enum _ustate_t
{
    U_NEW,
    U_INTERFACE, /* reading its interface */
    U_READY,     /* interface done */
    U_DONE       /* implementation done */
} UState;

/* A unit the compiler made: the place each of its lines stands for (a .nform's) */
typedef struct _linemap_t LineMap;
struct _linemap_t
{
    int n;
    Pos *pos; /* by line, from 1; file NULL: the line's own */
};

/* class constructor's and destructor's names among a class's members */
#define CLASS_CTOR "class_ctor_"
#define CLASS_DTOR "class_dtor_"

struct _unit_t
{
    const char *name;   /* as declared */
    const char *key;
    const char *path;
    const char *cname;  /* C prefix */
    char *text;
    size_t size;
    int isprogram;
    int issystem;
    UState state;
    Mode mode;
    Scope *iface;       /* what other units see */
    Scope *impl;        /* + the implementation's */
    Vec uses;           /* Unit *, interface's then implementation's */
    Vec hidden;         /* Unit *: of uses, those a re-exporting unit brought (found by their contents only) */
    Vec defines;        /* char *: its {$DEFINE} symbols, the command line's to start with (owndefs) */
    int owndefs;
    int nifaceuses;
    Vec procs;          /* Proc * at level 0 */
    Vec helpers;        /* Type *: its class and record helpers, in order */
    Vec vars;           /* Sym * globals */
    Vec types;          /* Type * to declare in C */
    Node *init;         /* initialization part, or the program's body */
    Vec classctors;     /* Proc * class constructors, run before init */
    Vec classdtors;     /* class destructors, run after fini, the last first */
    Node *fini;
    Lexer lx;           /* kept between interface and implementation */
    int ntemps;
    Vec temps;          /* the init part's temporaries */
    int order;          /* initialisation order */
    int shortstrings;   /* {$H-}: string is ShortString */
    int fpcdialect;     /* Free Pascal's fpc or objfpc mode: Write gives reals as Free Pascal does */
    int iocheck;        /* {$I+}: an I/O error stops the program */
    int cp437;          /* {$CODEPAGE CP437}: a literal's characters (UTF-8 in the file) as code page 437's bytes */
    Vec linklibs;       /* char *: {$LINKLIB x}'s libraries */
    Vec linkobjs;       /* char *: {$L file.o}'s files, as written (beside the unit) */
    int scopedenums;    /* {$SCOPEDENUMS ON}: an enumeration's values only by its type's name (TKind.Big) */
    int textblock; /* {$TEXTBLOCK}: the line ends in a text over several lines: 0 the system's, 1 LF, 2 CR, 3 CR LF */
    int reexport;       /* {$REEXPORT ON} (gxPascal's): the units its interface uses are its users' too
                           (Free Pascal's gem unit as Pure Pascal's Gem, which has aes and vdi in it) */
    int completebool;   /* {$B+}: and, or evaluate both sides */
    int rangecheck;     /* {$R+}: an array's index checked (run-time error 201) */
    int pushed[16][8];  /* {$PUSH}'s saved switches ({$H} {$I} {$B} {$R} {$Z} {$PACKSET} {$PACKRECORDS}), {$POP} takes them back */
    int packrecords;    /* {$PACKRECORDS n}, {$A n}: records' fields aligned to at most n bytes (0: C's) */
    int setalloc;       /* {$PACKSET n}: a set's SizeOf by n bytes; 0 Free Pascal's 4 or 32 bytes */
    int npushed;
    int enumsize;       /* {$Z4}, {$PACKENUM 4}: an enumeration's least size in bytes (0: as small as it fits) */
    int bitpacking;     /* {$BITPACKING ON}, Mac Pascal's mode: packed is bitpacked */
    int rttivis[3];     /* {$RTTI EXPLICIT METHODS([...]) PROPERTIES([...]) FIELDS([...])}: the types after it */
    int rttivisset;
    Proc *initproc;     /* pseudo-routine for the init part's temporaries */
    Vec resfiles;       /* char *: {$R x.res}'s and {$R x.rc}'s, as written ("a.res\na.rc" two names) */
    Pos respos;         /* the last one's */
    const char *nform;  /* {$R name.nform}: the form's file, as written ('*' its own name) */
    Pos nformpos;
    int nformdone;      /* its binder unit is made */
    LineMap *linemap;   /* a made unit's */
};

/*---------------------------------------------------------------------------*/
/* The compiler */

typedef struct _out_t Out;
struct _out_t
{
    const char *name;
    Buf text;
};

struct _npascal_t
{
    Vec blocks;     /* the arena's */
    char *block;
    size_t blockleft;
    NPLoad load;
    void *loaduser;
    Vec dirs;       /* char *: npascal_search()'s folders */
    Vec tpdirs;     /* char *: npascal_search_tp()'s */
    int usermode;   /* the mode of the unit whose uses is being read, for npascal_file() */
    int fromtp;     /* npascal_file() found the unit in a npascal_search_tp() folder */
    Vec defines;    /* char * lower case */
    Vec pubnames;   /* Free Pascal's "public name 'x'": the names (char *) ... */
    Vec pubsyms;    /* ... and their variables and typed constants (Sym *) */
    Mode mode;
    Vec units;      /* Unit *, in initialisation order once compiled */
    Unit *system;
    Unit *program;
    int inlibs;
    Vec messages;   /* char * */
    int nerrors;
    int fatal;         /* {$FATAL ...} met: nothing after it counts */
    Vec outs;       /* Out * */
    char *srcpath;
    char *srctext;
    uint32_t srcsize;
    int typeid;
    int globalops;      /* a unit has Free Pascal's global operators (operator + (A, B: T) R: T) */
    int rttithunks;      /* published properties' hidden readers and writers made (p_rtti_thunks) */
    int rttiext;         /* the program uses Rtti: the types' extended information (np_rtti_ext) */
    Vec rttixtypes;      /* Type *: those whose tables (np_RTTIX_<id>) the units have */
    int inthreadvar;     /* reading a threadvar section */
    Vec rttis;          /* Type *: the types whose run-time type information nprtti.c holds, by rttiid */
    int nanon;          /* numbers the anonymous methods */
    int quiet;          /* errors are not said (a generic's text read once with placeholders) */
    Vec insts;          /* Type *: the generics' instances, in the order made (their methods' bodies to read) */
    Vec instprocs;      /* Proc *: the generic routines' instances (their bodies to read) */
    Unit *genunit;      /* where instances are read (the last; each read has its own): the program's when done */
    Vec genunits;       /* Unit *: every one, their routines, types and variables the program's at the end */
    Unit *tplunit;      /* where templates are read: thrown away */
    int ngenerics;
    Vec alltypes;       /* Type *: every type made */
    /* the predefined types */
    Type *t_void, *t_int8, *t_uint8, *t_int16, *t_uint16, *t_int32, *t_uint32, *t_int64, *t_uint64;
    Type *t_bool, *t_char, *t_wchar, *t_real, *t_single, *t_str, *t_sstr, *t_ptr, *t_nil, *t_pchar;
    Type *t_text, *t_file, *t_untyped, *t_byteset, *t_emptyset, *t_bool8, *t_sstr80;
    Type *t_nint, *t_nuint;
    Scope *sysscope;    /* names every mode has */
    Scope *sysold;      /* Turbo and Atari modes: Integer 16-bit, String short */
    Scope *sysdelphi;   /* Delphi mode's own */
    Scope *sysst;       /* ST Pascal and Personal Pascal names */
    Unit *sysunit;      /* the System unit (TObject, Exception), from sysunit.c */
    Type *t_tobject, *t_exception, *t_iinterface;
    Type *t_varrec;     /* TVarRec: array of const's elements */
    Type *t_arrcons;    /* [a, b, c] with elements no set holds: only for an open array */
    /* the editor's (complete.c) */
    int noemit;         /* npascal_check(): no C */
    const char *probefile; /* the caret: the first token at or after it records ... */
    int probeline, probecol;
    Scope *probescope;  /* ... the scopes the parser sees there */
    Unit *probeunit;
};

/* {$R x.res}, {$R x.rc}: the unit's resources as C (res.c) */
void np_resources(NPascal *np, Unit *u, Buf *b);

void np_error(NPascal *np, Pos pos, const char *fmt, ...);

void np_warning(NPascal *np, Pos pos, const char *fmt, ...);

/* The loader without one of the program's: npascal_file() (files.c) */
char *np_load_default(void *user, const char *name, int include, const char *from, char **pathname, uint32_t *size);

/* The same file, whatever its slashes (and its letters' case) (complete.c) */
int np_same_file(const char *a, const char *b);

/* A generic type: its text, read again for each instance with its parameters bound (parse.c) */
typedef struct _gentext_t GenText;
struct _gentext_t
{
    const char *path;
    const char *start, *end;
    int line;
    const char *linestart;
    Scope *scope;     /* where it was: an instance's names are looked up from there */
};

/* A generic parameter's constraints: <T: class, constructor>, <T: TComponent>, <T: IFoo> */
typedef struct _gencons_t GenCons;
struct _gencons_t
{
    int flags;  /* 1 class, 2 record, 4 constructor */
    Vec types;  /* Type *: classes it descends from, interfaces it has */
};

typedef struct _generic_t Generic;
struct _generic_t
{
    const char *name;
    int nparams;
    const char **pnames;
    Unit *unit;
    Scope *scope;
    GenText body;     /* the type after '=', to its ';' */
    Vec methods;      /* GenText *: its methods' implementations */
    Vec insts;        /* Type *: its instances (genargs) */
    Type *tpl;        /* read once with placeholders: its members, for its methods' text */
    int id;
    /* a generic routine (function Max<T>), or a class's generic method (TArray.Sort<T>) */
    int isroutine;
    GenText decl;     /* its header (the interface's or the class's), or its text */
    GenText rbody;    /* its implementation: header and body */
    int hasbody;
    Type *ofclass;
    int classmethod;  /* a class's (record's) generic class method: no object's Self */
    Vec rinsts;       /* Proc *: its instances */
    GenCons **cons;   /* nparams: each parameter's constraints (NULL none), or NULL */
    /* a routine's header read once with placeholders (ph): what a call's arguments are matched
     * against to infer its types (Max(1, 2): Max<Integer>) */
    Param *tparams;
    int tnparams;
    Type **ph;
    struct _generic_t *next; /* a generic routine's overload of the same name and number of types */
};

/* Read the instances' methods' bodies not read yet: 1 if there were */
int np_generic_bodies(NPascal *np);

/* The program uses Rtti: the hidden routines of every unit's types' extended information */
void np_rtti_ext(NPascal *np);

/* Give the program the instances' routines, types and variables (after all is read) */
void np_generic_merge(NPascal *np);

/* A unit's name without Delphi's scope: SysUtils for System.SysUtils, Spin for Vcl.Samples.Spin; name itself for another (files.c) */
const char *np_unit_base(const char *name);

/* Find and read a unit's interface (parse.c) */
Unit *np_unit(NPascal *np, const char *name, Pos pos, const char *from);

/* Read the interface of a unit whose text is given (map: NULL, or where its lines stand) */
Unit *np_unit_text(NPascal *np, const char *name, const char *path, const char *text, uint32_t size, LineMap *map);

/* The binder units of the forms ({$R *.nform}) of the units read so far: 1 when one was made (forms.c) */
int np_forms(NPascal *np);

void np_parse_program(NPascal *np, Unit *u);

void np_parse_implementation(NPascal *np, Unit *u);

void np_system(NPascal *np);

/* emit.c */
void np_emit(NPascal *np);

Type *type_new(NPascal *np, TKind k);

int type_ordinal(const Type *t);

int type_integer(const Type *t);

/* A string type's code page as the bytes have it: 65001 for UTF-8 (the system's, 0), 65535 none */
int type_cp(const Type *t);

/* A constant's bytes in another code page (Windows's conversions; as they are elsewhere) */
/* the UTF-8 character at s[*i], *i moved behind it (a byte that is none: itself) */
uint32_t np_u8next(const char *s, int len, int *i);
char *np_cpconv(NPascal *np, const char *s, int len, int from, int to, int *outlen);

/* An ordinal type's bits in a bitpacked record or array (Free Pascal's packed size): signed when below 0 */
int type_bits(const Type *t, int *issigned);

int type_isstring(const Type *t);

Type *type_host(Type *t);

int64_t type_count(const Type *t);

const char *type_name(NPascal *np, const Type *t);

/*---------------------------------------------------------------------------*/
/* Properties */

typedef struct _prop_t Prop;
struct _prop_t
{
    Sym *read;         /* a field or a method, NULL when write-only */
    Sym *write;
    Sym **rsub, **wsub; /* the fields within it, a record: read FPoint.X (NULL-ended; NULL none) */
    Param *params;     /* array properties: Items[I: Integer] */
    int nparams;
    int hasindex;      /* index n */
    int64_t index;
    int isdefault;     /* the class's default array property */
    /* for run-time type information (rtti.c): default n / nodefault, stored False / a method's,
       and the hidden routines that read and write it for TypInfo (p_rtti_thunks) */
    int hasdefault;
    int64_t defvalue;
    int notstored;
    Sym *storedby;
    Sym *rget, *rset, *rstored;
};

/* classes.c */
Sym *class_find(Type *cls, const char *key);

int class_descends(const Type *t, const Type *ancestor);

int type_isclasslike(const Type *t);

int class_implements(Type *cls, Type *it);

Proc *class_intf_method(Type *cls, Proc *im);
