/*
 * AES Everywhere
 * nbrt: the runtime of gxBasic programs (the C that gxbasic writes calls it)
 *
 * Strings are UTF-8, counted and shared: a string variable holds a reference,
 * NULL is the empty string, and literals live for the whole program (ref < 0).
 * Functions that return NBStr or NBArray * give the caller a reference of its
 * own, to be released with nb_sfree / nb_afree. Arrays are column-major like
 * VB6's, so ReDim Preserve can change the last dimension.
 */

#ifndef NBRT_H
#define NBRT_H

#include <setjmp.h>
#include <stdint.h>
#include <stddef.h>

#if defined(__GNUC__) || defined(__clang__)
#define NB_NORETURN __attribute__((noreturn))
#else
#define NB_NORETURN
#endif

/* Declare's and AddressOf's calling conventions: VB6's on Windows (stdcall, or CDecl), the C library's on Linux */
#if defined(_WIN32)
#define NB_STDCALL __stdcall
#define NB_CDECL __cdecl
#else
#define NB_STDCALL
#define NB_CDECL
#endif

typedef int16_t nbbool;
/* Currency (10000 times the value) and Date (days since 30 December 1899): their own names, for the debugger */
typedef int64_t nbcur;
typedef double nbdate;

typedef struct nbstr_s
{
    int32_t ref;   /* references, < 0 for a literal */
    int32_t len;   /* bytes */
    int32_t nch;   /* characters */
    const char *s; /* the bytes and a '\0' */
} nbstr_t;

typedef nbstr_t *NBStr;

/* A literal: static nbstr_t name = NB_LIT("text", bytes, characters); */
#define NB_LIT(text, len, nch) {-1, len, nch, text}

typedef enum _nbtype_t
{
    NBT_BYTE = 1,
    NBT_INTEGER,
    NBT_LONG,
    NBT_LONGLONG,
    NBT_SINGLE,
    NBT_DOUBLE,
    NBT_CURRENCY,
    NBT_DATE,
    NBT_STRING,
    NBT_BOOLEAN,
    NBT_UDT,
    NBT_VARIANT,
    NBT_OBJECT
} nbtype_t;

/*
 * Objects: an instance starts with NBObj; references are counted, Class_Terminate runs
 * when the last one goes (cycles stay, as in VB6). Each class has an NBClass, its
 * invoke for late binding (Object variables, objects in Variants).
 */
typedef struct nbclass_s NBClass;

typedef struct nbsink_s NBSink;

typedef struct nbobj_s
{
    int32_t ref;
    int32_t pad;
    const NBClass *cls;
    NBSink *sinks; /* who handles its events (WithEvents) */
} NBObj;

/* invoke's kind: VB6's (COM's) DISPATCH_METHOD, PROPERTYGET, PROPERTYPUT, PROPERTYPUTREF */
enum
{
    NB_METHOD = 1,
    NB_GET = 2,
    NB_LET = 4,
    NB_SET = 8
};

/* What a Variant holds: VB6's VarType numbers */
typedef enum _nbvt_t
{
    NBV_EMPTY = 0,
    NBV_NULL = 1,
    NBV_INTEGER = 2,
    NBV_LONG = 3,
    NBV_SINGLE = 4,
    NBV_DOUBLE = 5,
    NBV_CURRENCY = 6,
    NBV_DATE = 7,
    NBV_STRING = 8,
    NBV_OBJECT = 9,
    NBV_ERROR = 10,
    NBV_BOOLEAN = 11,
    NBV_VARIANT = 12,
    NBV_BYTE = 17,
    NBV_LONGLONG = 20,
    NBV_ARRAY = 8192
} nbvt_t;

/*
 * A Variant: {0} is Empty. It owns its string or array; functions that return one give
 * the caller its own (nb_vfree). Currency is held scaled by 10000, as everywhere.
 */
typedef struct nbvar_s
{
    int32_t vt;
    int32_t pad;
    union
    {
        int64_t i;
        double d;
        struct nbstr_s *s;
        struct nbarray_s *a;
        void *o;
    } u;
} NBVar;

/* What a user-defined type's elements need: gxbasic writes one for every Type */
typedef struct nbops_s
{
    void (*init)(void *p); /* fixed arrays inside */
    void (*free)(void *p); /* releases what it holds */
    void (*copy)(void *dst, const void *src);
} NBOps;

typedef struct nbdim_s
{
    int32_t lb;
    int32_t count;
} nbdim_t;

typedef struct nbarray_s
{
    int32_t type;   /* nbtype_t of the elements */
    int32_t elsize; /* bytes */
    int16_t ndims;
    int16_t fixed; /* Dim a(10): ReDim and assignment refused */
    const NBOps *ops; /* NBT_UDT */
    char *data;
    nbdim_t dim[1]; /* ndims of them */
} NBArray;

#define NB_B(x) ((nbbool)((x) ? -1 : 0))

/*
 * On Error: a procedure that has it pushes a frame; a run-time error goes to the
 * nearest frame with a handler on (longjmp), or ends the program with VB6's message.
 */
typedef struct nbframe_s
{
    jmp_buf jb;
    struct nbframe_s *prev;
    int32_t mode;      /* 0 off, 1 On Error GoTo, 2 On Error Resume Next */
    int32_t handler;   /* which GoTo label */
    int32_t inhandler; /* in the handler: errors go to the caller */
    int32_t err_st;    /* the statement that failed */
} NBFrame;

/* VB6's App, Clipboard and Screen (nbapp.c), Shell and Beep */
NBStr nb_app_path(void);
NBStr nb_app_exename(void);
NBStr nb_app_title(void);
void nb_app_settitle(NBStr title);
int64_t nb_app_hinstance(void);
int32_t nb_app_threadid(void);
nbbool nb_app_previnstance(void);
void nb_app_end(void);
NBStr nb_clip_gettext(void);
void nb_clip_settext(NBStr text);
void nb_clip_clear(void);
nbbool nb_clip_hastext(int32_t format);
int32_t nb_screen_tpp(void);
float nb_screen_size(int32_t height);
int32_t nb_screen_pointer(void);
void nb_screen_setpointer(int32_t p);
double nb_shell(NBStr command, int32_t style);
void nb_beep(void);

/* Program */
void nb_init(int argc, char **argv);
NB_NORETURN void nb_end(int code);
NB_NORETURN void nb_err(int32_t number);
void nb_try(NBFrame *f);
void nb_untry(NBFrame *f);
NB_NORETURN void nb_raise(int32_t number, NBStr source, NBStr description);
NB_NORETURN void nb_errtext(int32_t number, const char *text);

/* Declare (nbdll.c): the DLL's function, Err.LastDllError, ByVal Strings in ANSI */
void *nb_dllproc(void **cache, const char *lib, const char *name);
void nb_dllerr(void);
int32_t nb_lastdllerr(void);
char *nb_ansi(NBStr s);
void nb_unansi(NBStr *s, char *ansi);
/* A String * n in a Type for a DLL: n ANSI bytes, and back */
void nb_ansifix(char *dst, NBStr s, int32_t n);
void nb_unansifix(NBStr *s, const char *src, int32_t n);
/* StrConv(bytes, vbUnicode): ANSI bytes to a String; StrConv(s, vbFromUnicode): the other way */
NBStr nb_ansi2s(NBArray *bytes);
NBArray *nb_s2ansi(NBStr s);

/* What a Declare's As Any parameter gets: a String (its ANSI bytes go), else p */
typedef struct nbany_s
{
    void *p;
    NBStr *s;
} NBAny;
void nb_errclear(void);
int32_t nb_errnum(void);
NBStr nb_errdesc(void);
NBStr nb_errsrc(void);
NBStr nb_error_s(int32_t number);
void nb_stop(void);
NBStr nb_command(void);
NBStr nb_environ(NBStr name);
float nb_timer(void);
float nb_rnd(float n);
float nb_rnd0(void);
void nb_randomize(double seed);
void nb_randomize0(void);
int16_t nb_doevents(void);

/* Strings */
NBStr nb_sref(NBStr s);
void nb_sfree(NBStr *s);
void nb_sset(NBStr *dst, NBStr src);
void nb_smove(NBStr *dst, NBStr *src);
NBStr nb_snew(const char *bytes, int32_t len);
int32_t nb_len(NBStr s);
const char *nb_cstr(NBStr s);
NBStr nb_cat(NBStr a, NBStr b);
NBStr nb_left(NBStr s, int32_t n);
NBStr nb_right(NBStr s, int32_t n);
NBStr nb_mid(NBStr s, int32_t start, int32_t n);
NBStr nb_mid2(NBStr s, int32_t start);
int32_t nb_instr(int32_t start, NBStr s, NBStr find, int32_t text);
int32_t nb_instrrev(NBStr s, NBStr find, int32_t start, int32_t text);
NBStr nb_ucase(NBStr s);
NBStr nb_lcase(NBStr s);
NBStr nb_trim(NBStr s);
NBStr nb_ltrim(NBStr s);
NBStr nb_rtrim(NBStr s);
NBStr nb_space(int32_t n);
NBStr nb_string(int32_t n, int32_t code);
NBStr nb_strings(int32_t n, NBStr s);
NBStr nb_chr(int32_t code);
NBStr nb_chrw(int32_t code);
int16_t nb_asc(NBStr s);
int32_t nb_ascw(NBStr s);
NBStr nb_replace(NBStr s, NBStr find, NBStr with, int32_t start, int32_t count, int32_t text);
NBStr nb_strrev(NBStr s);
int16_t nb_strcomp(NBStr a, NBStr b, int32_t text);
int nb_scmp(NBStr a, NBStr b, int32_t text);
NBStr nb_hex(int64_t n, int32_t bits);
NBStr nb_oct(int64_t n, int32_t bits);
void nb_midset(NBStr *s, int32_t start, int32_t n, NBStr with);
nbbool nb_like(NBStr s, NBStr pattern, int32_t text);
/* StrConv: vbUpperCase 1, vbLowerCase 2, vbProperCase 3 */
NBStr nb_strconv(NBStr s, int32_t conv);
/* FormatNumber (kind 0), FormatCurrency (1), FormatPercent (2); -2 the locale's way */
NBStr nb_formatnum(double v, int32_t digits, int32_t lead, int32_t parens, int32_t group, int32_t kind);
NBStr nb_formatdt(double d, int32_t named);
/* String * n: n characters, cut or filled with spaces; at first n Chr(0) */
void nb_sfixed(NBStr *s, int32_t n);
void nb_sfixinit(NBStr *s, int32_t n);
nbbool nb_isnumeric(NBStr s);

/* Dates: days since 30 December 1899, the fraction the time (VB6's Date) */
double nb_now(void);
double nb_today(void);
double nb_time(void);
double nb_d2date(double d);
double nb_dateserial(int32_t y, int32_t m, int32_t d);
double nb_timeserial(int32_t h, int32_t m, int32_t s);
int16_t nb_year(double d);
int16_t nb_month(double d);
int16_t nb_day(double d);
int16_t nb_hour(double d);
int16_t nb_minute(double d);
int16_t nb_second(double d);
int16_t nb_weekday(double d, int32_t first);
double nb_dateadd(NBStr interval, double n, double d);
int64_t nb_datediff(NBStr interval, double d1, double d2, int32_t first, int32_t firstweek);
int32_t nb_datepart(NBStr interval, double d, int32_t first, int32_t firstweek);
double nb_s2date(NBStr s);
double nb_datevalue(NBStr s);
double nb_timevalue(NBStr s);
nbbool nb_isdate(NBStr s);
NBStr nb_datestr(double d);
NBStr nb_monthname(int32_t m, nbbool abbrev);
NBStr nb_weekdayname(int32_t w, nbbool abbrev, int32_t first);

struct nbclass_s
{
    const char *name;
    size_t size;
    void (*init)(NBObj *o);   /* fixed arrays, then Class_Initialize */
    void (*term)(NBObj *o);   /* Class_Terminate */
    void (*fields)(NBObj *o); /* releases what the fields hold */
    /* a member by name: 0 when there is none of that kind */
    int (*invoke)(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result);
    const NBClass *const *impl; /* the classes it Implements, NULL ended (or NULL) */
};

/* An event handler: the owner (Me of the module that has the WithEvents variable, or NULL) */
typedef void (*NBHandler)(void *owner, int32_t nargs, NBVar *args);

typedef struct nbsinkdef_s
{
    int32_t event; /* the class's Event, from 0 */
    NBHandler fn;
} NBSinkDef;

extern const NBClass nb_collection_class;
/* nbgui's: Windows' Open, Save As, Color and Font dialogs, VB6's CommonDialog */
extern const NBClass nb_commondialog_class;

/*
 * Forms (gx's run time, on AESXCL): a form's object starts with NBForm. gxbasic writes an
 * NBFormDef for each: its form (the .xfm's text, made by nb_form_xfm), its controls (found
 * by their names) and its handlers. (gxPascal's forms still fill the paths and pictures.)
 */
typedef enum _nbkind_t
{
    NBK_LABEL = 1, /* nform's ekNF_ order */
    NBK_BUTTON,
    NBK_CHECK,
    NBK_CHECK3,
    NBK_RADIO,
    NBK_EDIT,
    NBK_POPUP,
    NBK_COMBO,
    NBK_LISTBOX,
    NBK_SLIDER,
    NBK_PROGRESS,
    NBK_UPDOWN,
    NBK_TEXTVIEW,
    NBK_VIEW,
    NBK_HLINE,
    NBK_VLINE,
    NBK_IMAGEVIEW,
    NBK_TABLEVIEW,
    NBK_WEBVIEW,
    NBK_PICTURE,   /* VB6's PictureBox: a view gxBasic draws on */
    NBK_SHAPE,     /* VB6's Shape */
    NBK_DRIVELIST, /* VB6's DriveListBox: a popup of the drives */
    NBK_DIRLIST,   /* VB6's DirListBox */
    NBK_FILELIST,  /* VB6's FileListBox */
    NBK_LAYOUT,
    NBK_MENUITEM, /* a menu or an item of the menu bar */
    NBK_TIMER,
    NBK_NONVISUAL /* another component not in a cell: a dialog, an image list (ncomp's) */
} nbkind_t;

/* The events a handler takes: Click (OnClick, and OnSelect of lists), Change (OnChange, OnMoved, an updown's OnClick) */
typedef enum _nbevent_t
{
    NBE_CLICK,
    NBE_CHANGE,
    NBE_TIMER,
    NBE_GOTFOCUS,
    NBE_LOSTFOCUS,
    NBE_KEYPRESS, /* KeyAscii: the handler's key, by reference */
    NBE_DBLCLICK,
    NBE_PAINT, /* a picture box's, as it is drawn: what the handler draws is not kept */
    NBE_PATHCHANGE, /* a file list's Path changed */
    NBE_PATTERNCHANGE,
    NBE_FIND, /* the components' (ncomp.h NC_EV_): the same numbers */
    NBE_REPLACE,
    NBE_EXECUTE,
    NBE_DRAWCELL,
    NBE_MOUSEDOWN, /* a view's mouse (gxPascal's OnMouseDown ...; gxBasic has no handlers for them yet) */
    NBE_MOUSEMOVE,
    NBE_MOUSEUP
} nbevent_t;

typedef struct nbform_s NBForm;

typedef struct nbctldef_s
{
    const char *name;
    int32_t kind;
    int32_t npath;
    const uint16_t *path; /* col, row of each layout down to the cell */
    size_t field;         /* offsetof the NBObj * of its object */
    int32_t enabled;      /* 0: the .nform has it disabled */
    size_t item;          /* a menu item: offsetof its MenuItem * (nformc's field); one not in a cell: of nformc's NCtl */
    int32_t interval;     /* a timer: milliseconds */
    int32_t index;        /* an element of a control array: its index; -1 none */
    size_t array;         /* and offsetof the array's NBObj * */
    const unsigned char *picture; /* a picture box's or image's picture (nformc's <form>_picture_<name>), NULL none */
    const uint32_t *npicture;     /* its bytes */
    int32_t shape;        /* a shape's: VB6's Shape numbers */
    uint32_t color;       /* .nform colours: 0 none, else 0xFF000000 | 0xRRGGBB */
    uint32_t fill;
    uint32_t back;
    float border;
    int32_t stretch;      /* an image's Stretch */
    const char *pattern;  /* a file list's Pattern, NULL: "*.*" */
    const char *comp;     /* its component's .nform word (ncomp.h): checklistbox is a listbox */
    int32_t nprops;
    const char *const *props; /* design properties nformc's code does not set (NCM_EXTRA): word, value, ... */
} NBCtlDef;

typedef struct nbevtdef_s
{
    int32_t control;
    int32_t event;
    void (*fn)(NBForm *f, int16_t *key); /* key: KeyPress's KeyAscii, NULL for the others */
} NBEvtDef;

typedef struct nbformdef_s
{
    const char *title;
    void *(*layout)(NBForm *f); /* the form: gxBasic's nb_form_xfm(its .xfm), gxPascal's nformc's <form>_layout() */
    int32_t nctl;
    const NBCtlDef *ctl;
    int32_t nevt;
    const NBEvtDef *evt;
    void (*load)(NBForm *f);
    void (*unload)(NBForm *f, int16_t *cancel);
    void *(*menubar)(NBForm *f); /* nformc's <form>_menubar(), NULL: no menus */
    void (*resize)(NBForm *f, int16_t *key); /* Form_Resize, or NULL */
} NBFormDef;

struct nbform_s
{
    NBObj obj;
    void *window;
    void *layout;
    const NBFormDef *def;
    void *binds;
    int32_t shown;
    int32_t modal;
};

void nb_form_init(NBForm *f, const NBFormDef *def);
/* A form from its .xfm's text (AESXCL's form): what NBFormDef.layout gives */
void *nb_form_xfm(const char *text);
void nb_form_fini(NBForm *f);
void nb_form_show(NBForm *f, int32_t modal);
void nb_form_unload(NBObj *o);
int nb_form_invoke(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args, NBVar *result);
NBObj *nb_forms(void);
void nb_gui_init(void);
void nb_gui_running(void);
void nb_gui_end(void);

/* MsgBox and InputBox: the console's, or the windows nbgui puts in their place */
extern int16_t (*nb_msgbox_fn)(NBStr prompt, int32_t buttons, NBStr title);
extern NBStr (*nb_inputbox_fn)(NBStr prompt, NBStr title, NBStr def);
int16_t nb_msgbox(NBStr prompt, int32_t buttons, NBStr title);
/* LoadPicture: nbgui's Picture object (NULL path: an empty one) */
extern NBObj *(*nb_loadpicture_fn)(NBStr path);
NBObj *nb_loadpicture(NBStr path);
int32_t nb_rgb(int32_t r, int32_t g, int32_t b);
int32_t nb_qbcolor(int32_t n);
/* obj.Print: Print's text, which channel -1 gathered, to the object's Print method */
void nb_pr_to(NBObj *o, int32_t nl);
NBStr nb_inputbox(NBStr prompt, NBStr title, NBStr def);
void nb_finish(void);

NBObj *nb_onew(const NBClass *cls);
NBObj *nb_oref(NBObj *o);
void nb_ofree(NBObj **o);
void nb_oset(NBObj **dst, NBObj *src);
void nb_omove(NBObj **dst, NBObj **src);
NBObj *nb_ochk(NBObj *o);
NBObj *nb_oauto(NBObj **o, const NBClass *cls);
NBObj *nb_ocast(NBObj *o, const NBClass *cls);
nbbool nb_typeof(NBObj *o, const NBClass *cls);
NBVar nb_vfromo(NBObj *o);
NBObj *nb_v2o(NBVar v);
NBObj *nb_vobj(NBVar v);
NBVar nb_ocall(NBObj *o, const char *name, int32_t kind, int32_t nargs, NBVar *args);
NBVar nb_vcall(NBVar v, const char *name, int32_t kind, int32_t nargs, NBVar *args);
void nb_wire(NBObj **var, NBObj *obj, void *owner, const NBSinkDef *defs, int32_t ndefs);
void nb_raiseevent(NBObj *o, int32_t event, int32_t nargs, NBVar *args);
NBArray *nb_oitems(NBObj *o);
NBArray *nb_vitems(NBVar v);
int nb_ieq(const char *a, const char *b);

/* nb_vop and nb_vcmp */
enum
{
    NBOP_ADD = 1,
    NBOP_SUB,
    NBOP_MUL,
    NBOP_DIV,
    NBOP_IDIV,
    NBOP_MOD,
    NBOP_POW,
    NBOP_CAT,
    NBOP_AND,
    NBOP_OR,
    NBOP_XOR,
    NBOP_EQV,
    NBOP_IMP,
    NBOP_EQ,
    NBOP_NE,
    NBOP_LT,
    NBOP_GT,
    NBOP_LE,
    NBOP_GE
};

/* Currency: int64_t, 1.5 is 15000 */
int64_t nb_ll2cur(int64_t n);
int64_t nb_d2cur(double d);
int64_t nb_curmul(int64_t a, int64_t b);
int64_t nb_cur2ll(int64_t c);
NBStr nb_curstr(int64_t c);

/* Variants */
NBVar nb_vfromi(int64_t n, int32_t vt);
NBVar nb_vfromd(double d, int32_t vt);
NBVar nb_vfroms(NBStr s);
NBVar nb_vfromb(nbbool b);
NBVar nb_vfroma(NBArray *a);
NBVar nb_vnull(void);
NBVar nb_vmissing(void);
void nb_vfree(NBVar *v);
void nb_vset(NBVar *dst, NBVar src);
/* Choose(index, v...): Null when index is not 1 to n; Switch(c, v, ...): the v of the first True c */
NBVar nb_vchoose(double index, int32_t n, const NBVar *v);
NBVar nb_vswitch(int32_t n, const NBVar *cv);
void nb_vmove(NBVar *dst, NBVar *src);
int64_t nb_v2ll(NBVar v);
double nb_v2d(NBVar v);
int64_t nb_v2cur(NBVar v);
double nb_v2date(NBVar v);
NBStr nb_v2s(NBVar v);
nbbool nb_v2b(NBVar v);
nbbool nb_vtrue(NBVar v);
NBArray *nb_v2a(NBVar v, int32_t type);
NBArray *nb_varr(NBVar v);
NBVar nb_vop(int32_t op, NBVar a, NBVar b);
nbbool nb_vcmp(int32_t op, NBVar a, NBVar b, int32_t text);
NBVar nb_vneg(NBVar a);
NBVar nb_vnot(NBVar a);
NBVar nb_vget(NBVar v, int32_t n, const int32_t *idx);
NBVar nb_velem(NBArray *a, int64_t k);
void nb_vput(NBVar *v, int32_t n, const int32_t *idx, NBVar x);
int16_t nb_vartype(NBVar v);
NBStr nb_typename(NBVar v);
nbbool nb_isempty(NBVar v);
nbbool nb_isnull(NBVar v);
nbbool nb_isarray(NBVar v);
nbbool nb_ismissing(NBVar v);
nbbool nb_visnumeric(NBVar v);
nbbool nb_visdate(NBVar v);
NBArray *nb_varray(int32_t n, const NBVar *items);
int64_t nb_acount(NBArray *a);
void *nb_aelem(NBArray *a, int64_t k);
NBStr nb_format_v(NBVar v, NBStr fmt);
void nb_pr_v(int32_t ch, NBVar v);
void nb_pr_cur(int32_t ch, int64_t c);
void nb_wr_v(int32_t ch, NBVar v);
NBVar nb_in_v(int32_t ch);

/* Format and Format$ */
NBStr nb_format_n(double v, NBStr fmt);
NBStr nb_format_date(double v, NBStr fmt);
NBStr nb_format_s(NBStr s, NBStr fmt);
NBStr nb_format_b(nbbool b, NBStr fmt);

/* Conversions; integer ones round half to even, as VB6 does, and raise Overflow */
double nb_s2d(NBStr s);
double nb_val(NBStr s);
nbbool nb_s2bool(NBStr s);
NBStr nb_istr(int64_t n);
NBStr nb_dstr(double d);
NBStr nb_fstr(float f);
NBStr nb_bstr(nbbool b);
NBStr nb_str_i(int64_t n);
NBStr nb_str_d(double d);
NBStr nb_str_f(float f);
uint8_t nb_d2b(double d);
int16_t nb_d2i(double d);
int32_t nb_d2l(double d);
int64_t nb_d2ll(double d);
float nb_d2f(double d);
uint8_t nb_ll2b(int64_t n);
int16_t nb_ll2i(int64_t n);
int32_t nb_ll2l(int64_t n);
double nb_round(double d, int32_t digits);
double nb_int(double d);
double nb_fix(double d);

/* Arithmetic */
double nb_fd(double d);
float nb_ff(float f);
double nb_divd(double a, double b);
float nb_divf(float a, float b);
int64_t nb_idiv(int64_t a, int64_t b);
int64_t nb_mod(int64_t a, int64_t b);
double nb_pow(double a, double b);
double nb_sqr(double d);
double nb_log(double d);
int64_t nb_absll(int64_t n);
int16_t nb_sgn(double d);
double nb_exp(double d);

#define NB_ARITH(name, T, lo, hi)                                                                                 \
    static inline T nb_add##name(T a, T b)                                                                        \
    {                                                                                                             \
        int64_t r = (int64_t)a + (int64_t)b;                                                                      \
        if (r < (lo) || r > (hi))                                                                                 \
            nb_err(6);                                                                                            \
        return (T)r;                                                                                              \
    }                                                                                                             \
    static inline T nb_sub##name(T a, T b)                                                                        \
    {                                                                                                             \
        int64_t r = (int64_t)a - (int64_t)b;                                                                      \
        if (r < (lo) || r > (hi))                                                                                 \
            nb_err(6);                                                                                            \
        return (T)r;                                                                                              \
    }                                                                                                             \
    static inline T nb_mul##name(T a, T b)                                                                        \
    {                                                                                                             \
        int64_t r = (int64_t)a * (int64_t)b;                                                                      \
        if (r < (lo) || r > (hi))                                                                                 \
            nb_err(6);                                                                                            \
        return (T)r;                                                                                              \
    }

NB_ARITH(b, uint8_t, 0, 255)
NB_ARITH(i, int16_t, INT16_MIN, INT16_MAX)
NB_ARITH(l, int32_t, INT32_MIN, INT32_MAX)

static inline int64_t nb_addll(int64_t a, int64_t b)
{
    int64_t r;
    if (__builtin_add_overflow(a, b, &r))
        nb_err(6);
    return r;
}

static inline int64_t nb_subll(int64_t a, int64_t b)
{
    int64_t r;
    if (__builtin_sub_overflow(a, b, &r))
        nb_err(6);
    return r;
}

static inline int64_t nb_mulll(int64_t a, int64_t b)
{
    int64_t r;
    if (__builtin_mul_overflow(a, b, &r))
        nb_err(6);
    return r;
}

/* Debug.Print (channel 0, the console) and Print #n */
void nb_pr_s(int32_t ch, NBStr s);
void nb_pr_i(int32_t ch, int64_t n);
void nb_pr_d(int32_t ch, double d);
void nb_pr_f(int32_t ch, float f);
void nb_pr_b(int32_t ch, nbbool b);
void nb_pr_date(int32_t ch, double d);
void nb_pr_comma(int32_t ch);
void nb_pr_spc(int32_t ch, int32_t n);
void nb_pr_tab(int32_t ch, int32_t n);
void nb_pr_nl(int32_t ch);

/* Files; modes are VB6's: Input 1, Output 2, Random 4, Append 8, Binary 32 */
void nb_open(NBStr path, int32_t mode, int32_t n, int32_t reclen);
void nb_close(int32_t n);
void nb_closeall(void);
int16_t nb_freefile(void);
nbbool nb_eof(int32_t n);
int32_t nb_lof(int32_t n);
int32_t nb_loc(int32_t n);
int32_t nb_seekpos(int32_t n);
void nb_seek(int32_t n, int32_t pos);
void nb_wr_s(int32_t ch, NBStr s);
void nb_wr_i(int32_t ch, int64_t n);
void nb_wr_d(int32_t ch, double d);
void nb_wr_b(int32_t ch, nbbool b);
void nb_wr_date(int32_t ch, double d);
void nb_wr_sep(int32_t ch);
void nb_wr_nl(int32_t ch);
NBStr nb_in_field(int32_t ch);
double nb_in_d(int32_t ch);
nbbool nb_in_b(int32_t ch);
double nb_in_date(int32_t ch);
NBStr nb_lineinput(int32_t ch);
NBStr nb_inputn(int32_t n, int32_t ch);
void nb_put(int32_t ch, int32_t pos, const void *p, int32_t size);
void nb_get(int32_t ch, int32_t pos, void *p, int32_t size);
void nb_puts(int32_t ch, int32_t pos, NBStr s);
void nb_putfix(int32_t ch, int32_t pos, NBStr s, int32_t n);
void nb_getfix(int32_t ch, int32_t pos, NBStr *s, int32_t n);
void nb_putvs(int32_t ch, int32_t pos, NBStr s);
void nb_getvs(int32_t ch, int32_t pos, NBStr *s);
void nb_gets(int32_t ch, int32_t pos, NBStr *s);
void nb_puta(int32_t ch, int32_t pos, NBArray *a);
void nb_geta(int32_t ch, int32_t pos, NBArray *a);
void nb_kill(NBStr path);
int32_t nb_filelen(NBStr path);
double nb_filedatetime(NBStr path);
void nb_filecopy(NBStr from, NBStr to);
void nb_name(NBStr from, NBStr to);
void nb_mkdir(NBStr path);
void nb_rmdir(NBStr path);
void nb_chdir(NBStr path);
NBStr nb_curdir(void);
NBStr nb_dir(NBStr pattern, int32_t attr);
NBStr nb_dir0(void);

/* Arrays; bounds are lower and upper pairs */
void nb_adim(NBArray **a, int32_t type, int32_t elsize, const NBOps *ops, int32_t ndims, const int32_t *bounds);
void nb_redim(NBArray **a, int32_t type, int32_t elsize, const NBOps *ops, int32_t preserve, int32_t ndims, const int32_t *bounds);
void nb_acopyx(NBArray **dst, NBArray *src);
void nb_aerase(NBArray **a);
void nb_afree(NBArray **a);
void *nb_ai1(NBArray *a, int32_t i);
void *nb_ai2(NBArray *a, int32_t i, int32_t j);
void *nb_ain(NBArray *a, int32_t n, const int32_t *idx);
int32_t nb_lbound(NBArray *a, int32_t dim);
int32_t nb_ubound(NBArray *a, int32_t dim);
void nb_acopy(NBArray **dst, NBArray *src);
void nb_amove(NBArray **dst, NBArray **src);
NBArray *nb_split(NBStr s, NBStr delim, int32_t limit, int32_t text);
NBStr nb_join(NBArray *a, NBStr delim);

#endif
