/*
 * AES-X
 * gxrt: the runtime of gxBasic programs (the C that gxbasic writes calls it)
 *
 * Strings are UTF-8, counted and shared: a string variable holds a reference,
 * NULL is the empty string, and literals live for the whole program (ref < 0).
 * Functions that return GxStr or GxArray * give the caller a reference of its
 * own, to be released with gx_sfree / gx_afree. Arrays are column-major like
 * VB6's, so ReDim Preserve can change the last dimension.
 */

#ifndef GXRT_H
#define GXRT_H

#include <setjmp.h>
#include <stdint.h>
#include <stddef.h>

/* (A12) the Atari's own calls -- GEM's scrap, the AES's desktop and mouse forms, the XBIOS, _IDT -- GemX's, and
 * TOS's (FreeMiNT's MiNTLib) */
#if defined(__GEMX__) || defined(__MINT__)
#define GX_ATARI 1
#endif

#if defined(__GNUC__) || defined(__clang__)
#define GX_NORETURN __attribute__((noreturn))
#else
#define GX_NORETURN
#endif

/* Declare's and AddressOf's calling conventions: VB6's on Windows (stdcall, or CDecl), the C library's on Linux */
#if defined(_WIN32)
#define GX_STDCALL __stdcall
#define GX_CDECL __cdecl
#else
#define GX_STDCALL
#define GX_CDECL
#endif

typedef int16_t gxbool;
/* Currency (10000 times the value) and Date (days since 30 December 1899): their own names, for the debugger */
typedef int64_t nbcur;
typedef double nbdate;

typedef struct gxstr_s
{
    int32_t ref;   /* references, < 0 for a literal */
    int32_t len;   /* bytes */
    int32_t nch;   /* characters; -1: not counted yet (gx_len counts them when asked: read it, not this) */
    int32_t cp;    /* the bytes' code page (gxPascal's AnsiString(CP)): 0 UTF-8 (the system's), 65535 none */
    const char *s; /* the bytes and a '\0' */
} gxstr_t;

typedef gxstr_t *GxStr;

/* A literal: static gxstr_t name = GX_LIT("text", bytes, characters); */
#define GX_LIT(text, len, nch) {-1, len, nch, 0, text}
/* ... of a code page's bytes (gxPascal's AnsiString(CP) typed constants) */
#define GX_LITCP(text, len, nch, cp) {-1, len, nch, cp, text}

typedef enum _gxtype_t
{
    GXT_BYTE = 1,
    GXT_INTEGER,
    GXT_LONG,
    GXT_LONGLONG,
    GXT_SINGLE,
    GXT_DOUBLE,
    GXT_CURRENCY,
    GXT_DATE,
    GXT_STRING,
    GXT_BOOLEAN,
    GXT_UDT,
    GXT_VARIANT,
    GXT_OBJECT
} nbtype_t;

/*
 * Objects: an instance starts with GxObj; references are counted, Class_Terminate runs
 * when the last one goes (cycles stay, as in VB6). Each class has an GxClass, its
 * invoke for late binding (Object variables, objects in Variants).
 */
typedef struct gxclass_s GxClass;

typedef struct nbsink_s GxSink;

typedef struct gxobj_s
{
    int32_t ref;
    int32_t pad;
    const GxClass *cls;
    GxSink *sinks; /* who handles its events (WithEvents) */
} GxObj;

/* invoke's kind: VB6's (COM's) DISPATCH_METHOD, PROPERTYGET, PROPERTYPUT, PROPERTYPUTREF */
enum
{
    GX_METHOD = 1,
    GX_GET = 2,
    GX_LET = 4,
    GX_SET = 8,
    GX_OBJ = 16 /* (gx_ocall's alone, with GX_GET) the object is wanted, not its value: rs!name.Size, Set f = rs!name */
};

/* What a Variant holds: VB6's VarType numbers */
typedef enum _gxvt_t
{
    GXV_EMPTY = 0,
    GXV_NULL = 1,
    GXV_INTEGER = 2,
    GXV_LONG = 3,
    GXV_SINGLE = 4,
    GXV_DOUBLE = 5,
    GXV_CURRENCY = 6,
    GXV_DATE = 7,
    GXV_STRING = 8,
    GXV_OBJECT = 9,
    GXV_ERROR = 10,
    GXV_BOOLEAN = 11,
    GXV_VARIANT = 12,
    GXV_DECIMAL = 14, /* (A13 V5) CDec's: see GXV_ISDEC */
    GXV_BYTE = 17,
    GXV_LONGLONG = 20,
    GXV_ARRAY = 8192
} nbvt_t;

/*
 * A Variant: {0} is Empty. It owns its string or array; functions that return one give
 * the caller its own (gx_vfree). Currency is held scaled by 10000, as everywhere.
 */
/* (A13 V5) a Decimal's 96 bits are u.i and, above them, pad; its scale (0 to 28) and sign are in vt's upper half */
#define GXV_ISDEC(vt) (((vt) & 0xFFFF) == GXV_DECIMAL)

typedef struct gxvar_s
{
    int32_t vt;
    int32_t pad;
    union
    {
        int64_t i;
        double d;
        struct gxstr_s *s;
        struct gxarray_s *a;
        void *o;
    } u;
} GxVar;

/* What a user-defined type's elements need: gxbasic writes one for every Type */
typedef struct nbops_s
{
    void (*init)(void *p); /* fixed arrays inside */
    void (*free)(void *p); /* releases what it holds */
    void (*copy)(void *dst, const void *src);
} GxOps;

typedef struct nbdim_s
{
    int32_t lb;
    int32_t count;
} nbdim_t;

typedef struct gxarray_s
{
    int32_t type;   /* nbtype_t of the elements */
    int32_t elsize; /* bytes */
    int16_t ndims;
    int16_t fixed; /* Dim a(10): ReDim and assignment refused */
    const GxOps *ops; /* GXT_UDT */
    char *data;
    nbdim_t dim[1]; /* ndims of them */
} GxArray;

#define GX_B(x) ((gxbool)((x) ? -1 : 0))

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
    int32_t line;      /* (A13 V5) the last line number passed, Erl's */
    struct gxleave_s *leaves; /* gx_leaves as it began */
} GxFrame;

/* What a procedure has to release: its locals, its result, its temporaries.  An error that leaves the procedure for a
 * handler further up does it (gxerr.c), as its own end does otherwise */
typedef void (*GxLeaveFn)(void *at);
typedef struct gxleave_s
{
    struct gxleave_s *prev;
    const GxLeaveFn *fn;
    void *const *at;
    int32_t n;
} GxLeave;

extern GxLeave *gx_leaves;

static inline void gx_enter(GxLeave *l, const GxLeaveFn *fn, void *const *at, int32_t n)
{
    l->prev = gx_leaves;
    l->fn = fn;
    l->at = at;
    l->n = n;
    gx_leaves = l;
}

static inline void gx_leave(const GxLeave *l)
{
    gx_leaves = l->prev;
}

/* VB6's App, Clipboard and Screen (gxapp.c), Shell and Beep */
GxStr gx_app_path(void);
GxStr gx_app_exename(void);
GxStr gx_app_title(void);
void gx_app_settitle(GxStr title);
int64_t gx_app_hinstance(void);
int32_t gx_app_threadid(void);
gxbool gx_app_previnstance(void);
void gx_app_end(void);
GxStr gx_clip_gettext(void);
void gx_clip_settext(GxStr text);
void gx_clip_clear(void);
gxbool gx_clip_hastext(int32_t format);   /* (vbCFBitmap, vbCFDIB: gx_clip_haspic_fn's) */
/* Clipboard.SetData picture[, format], GetData([format]) (A6c): a program with forms (gx/basic's); none: nothing */
void gx_clip_setdata(GxVar pic, int32_t format);   /* (a Picture object, or Nothing) */
GxObj *gx_clip_getdata(int32_t format);
extern void (*gx_clip_setdata_fn)(GxObj *pic);
extern GxObj *(*gx_clip_getdata_fn)(void);
extern int (*gx_clip_haspic_fn)(void);
/* Linux's and the BSDs' clipboard (text), screen and mouse pointer (A11): AESXCL's, which the forms' run time
 * gives here (gx/basic's gx_gui_init); a program without forms has none (the clipboard empty, the screen 0 by 0) */
extern char *(*gx_clip_text_fn)(void);          /* malloc'd UTF-8; NULL none */
extern int (*gx_clip_settext_fn)(const char *utf8);
extern void (*gx_clip_clear_fn)(void);
extern int (*gx_clip_has_fn)(void);             /* 1: text there */
extern void (*gx_screen_fn)(int32_t *width, int32_t *height);   /* pixels */
extern void (*gx_pointer_fn)(int32_t vb);       /* Screen.MousePointer's number */
/* Languages (A6d): LoadResString(id) (a name or a number), App.LoadLanguagePack(dir), App.Language; a program with
 * forms has AESXCL's packs (gx/basic sets the hooks), one without the id itself and English */
GxStr gx_loadresstring(GxVar id);
int32_t gx_app_langpack(GxStr dir);
GxStr gx_app_language(void);
void gx_app_setlanguage(GxStr lang);
extern const char *(*gx_tr_fn)(const char *id);
extern int (*gx_langpack_fn)(const char *dir);
extern const char *(*gx_language_fn)(void);
extern void (*gx_setlanguage_fn)(const char *lang);
int32_t gx_screen_tpp(void);
float gx_screen_size(int32_t height);
int32_t gx_screen_pointer(void);
void gx_screen_setpointer(int32_t p);
double gx_shell(GxStr command, int32_t style);
void gx_beep(void);

/* Program */
void gx_init(int argc, char **argv);
GX_NORETURN void gx_end(int code);
GX_NORETURN void gx_err(int32_t number);
void gx_try(GxFrame *f);
void gx_untry(GxFrame *f);
GX_NORETURN void gx_raise(int32_t number, GxStr source, GxStr description);
GX_NORETURN void gx_errtext(int32_t number, const char *text);
GX_NORETURN void gx_reraise(void); /* the error Err has, again: C code caught it and it is the caller's after all */
GX_NORETURN void gx_raisex(int32_t number, GxStr source, GxStr description, GxStr helpfile, int32_t helpcontext);

/* Declare (gxdll.c): the DLL's function, Err.LastDllError, ByVal Strings in ANSI */
void *gx_dllproc(void **cache, const char *lib, const char *name);
void gx_dllerr(void);
int32_t gx_lastdllerr(void);
char *gx_ansi(GxStr s);
void gx_unansi(GxStr *s, char *ansi);
/* A String * n in a Type for a DLL: n ANSI bytes, and back */
void gx_ansifix(char *dst, GxStr s, int32_t n);
void gx_unansifix(GxStr *s, const char *src, int32_t n);
/* StrConv(bytes, vbUnicode): ANSI bytes to a String; StrConv(s, vbFromUnicode): the other way */
GxStr gx_ansi2s(GxArray *bytes);
GxArray *gx_s2ansi(GxStr s);

/* What a Declare's As Any parameter gets: a String (its ANSI bytes go), else p */
typedef struct nbany_s
{
    void *p;
    GxStr *s;
} GxAny;
void gx_errclear(void);
int32_t gx_errnum(void);
GxStr gx_errdesc(void);
GxStr gx_errsrc(void);
GxStr gx_errhelp(void);
int32_t gx_errcontext(void);
void gx_errsetnum(int32_t number);
void gx_errsetdesc(GxStr s);
void gx_errsetsrc(GxStr s);
void gx_errsethelp(GxStr s);
void gx_errsetcontext(int32_t n);
int32_t gx_erl(void);
GxStr gx_error_s(int32_t number);
void gx_stop(void);
GxStr gx_command(void);
GxStr gx_environ(GxStr name);
float gx_timer(void);
float gx_rnd(float n);
float gx_rnd0(void);
void gx_randomize(double seed);
void gx_randomize0(void);
extern int16_t (*gx_doevents_fn)(void);
int16_t gx_doevents(void);

/* (A13 V5, gxlang.c) settings: GetSetting, SaveSetting, DeleteSetting (given: 1 the section, 2 the key;
 * without them all of the section, all of the program), GetAllSettings */
GxStr gx_getsetting(GxStr app, GxStr section, GxStr key, GxStr def);
void gx_savesetting(GxStr app, GxStr section, GxStr key, GxStr value);
void gx_deletesetting(GxStr app, GxStr section, GxStr key, int32_t given);
GxVar gx_getallsettings(GxStr app, GxStr section);
/* Byte strings: LeftB ..., two bytes a character */
GxStr gx_leftb(GxStr s, int32_t n);
GxStr gx_rightb(GxStr s, int32_t n);
GxStr gx_midb(GxStr s, int32_t start, int32_t n);
int16_t gx_ascb(GxStr s);
GxStr gx_chrb(int32_t n);
int32_t gx_instrb(int32_t start, GxStr s, GxStr find, int32_t text);
GxStr gx_lset(GxStr now, GxStr s, int32_t right);
GxArray *gx_filter(GxArray *a, GxStr match, int32_t include, int32_t text);
GxVar gx_partition(GxVar n, GxVar start, GxVar stop, GxVar interval);
/* CVErr, IsError, CallByName, On n GoTo */
GxVar gx_cverr(int32_t number);
int32_t gx_errcode(GxVar v);
gxbool gx_iserror(GxVar v);
GxVar gx_callbyname(GxVar o, GxStr name, int32_t kind, int32_t nargs, GxVar *args);
int32_t gx_onindex(double n);
/* Date = d, Time = t: the system's clock */
void gx_setdate(double d);
void gx_settime(double t);
/* SendKeys and AppActivate; the hooks are a program's own forms': vk is vbKey..., or 0 and the character ch; shift:
 * vbShiftMask 1, vbCtrlMask 2, vbAltMask 4 */
extern void (*gx_sendkey_fn)(int32_t vk, uint32_t ch, int32_t shift);
extern int (*gx_appactivate_fn)(const char *title);
void gx_sendkeys(GxStr keys, int32_t wait);
void gx_appactivate(GxVar which);
/* LoadResPicture, LoadResData: the files of the folder res beside the program */
struct gxobj_s *gx_loadrespicture(GxVar id, int32_t format);
GxVar gx_loadresdata(GxVar id, GxVar format);
/* App's log: StartLogging, LogEvent, LogPath, LogMode; HelpFile */
void gx_app_startlogging(GxStr path, int32_t mode);
void gx_app_logevent(GxStr text, int32_t type);
GxStr gx_app_logpath(void);
int32_t gx_app_logmode(void);
GxStr gx_app_helpfile(void);
void gx_app_sethelpfile(GxStr s);

/* (A13 V5, gxfin.c) the financial functions */
double gx_pmt(double rate, double nper, double pv, double fv, double due);
double gx_fv(double rate, double nper, double pmt, double pv, double due);
double gx_pv(double rate, double nper, double pmt, double fv, double due);
double gx_nper(double rate, double pmt, double pv, double fv, double due);
double gx_ipmt(double rate, double per, double nper, double pv, double fv, double due);
double gx_ppmt(double rate, double per, double nper, double pv, double fv, double due);
double gx_rate(double nper, double pmt, double pv, double fv, double due, double guess);
double gx_npv(double rate, GxArray *a);
double gx_irr(GxArray *a, double guess);
double gx_mirr(GxArray *a, double finance, double reinvest);
double gx_sln(double cost, double salvage, double life);
double gx_syd(double cost, double salvage, double life, double period);
double gx_ddb(double cost, double salvage, double life, double period, double factor);

/* Strings */
GxStr gx_sref(GxStr s);
void gx_sfree(GxStr *s);
void gx_sset(GxStr *dst, GxStr src);
void gx_smove(GxStr *dst, GxStr *src);
GxStr gx_snew(const char *bytes, int32_t len);
/* A string only s holds (its ref is 1), of len bytes now (> 0), in place when it can be: the new ones are 0 */
void gx_sresize(GxStr *s, int32_t len);

/* Code pages (gxPascal's AnsiString(CP), RawByteString): a string's (65001 for UTF-8, the
   system's), the string in another (a reference to it when the same; 65535 keeps it as it is),
   bytes from one to another (malloc'd, *outlen bytes) */
int32_t gx_scodepage(GxStr s);
GxStr gx_sconvcp(GxStr s, int32_t cp);
char *gx_cpconvert(const char *src, int32_t len, int32_t from, int32_t to, int32_t *outlen);
int32_t gx_len(GxStr s);
const char *gx_cstr(GxStr s);
GxStr gx_cat(GxStr a, GxStr b);
GxStr gx_left(GxStr s, int32_t n);
GxStr gx_right(GxStr s, int32_t n);
GxStr gx_mid(GxStr s, int32_t start, int32_t n);
GxStr gx_mid2(GxStr s, int32_t start);
int32_t gx_instr(int32_t start, GxStr s, GxStr find, int32_t text);
int32_t gx_instrrev(GxStr s, GxStr find, int32_t start, int32_t text);
GxStr gx_ucase(GxStr s);
GxStr gx_lcase(GxStr s);
GxStr gx_trim(GxStr s);
GxStr gx_ltrim(GxStr s);
GxStr gx_rtrim(GxStr s);
GxStr gx_space(int32_t n);
GxStr gx_string(int32_t n, int32_t code);
GxStr gx_strings(int32_t n, GxStr s);
GxStr gx_chr(int32_t code);
GxStr gx_chrw(int32_t code);
int16_t gx_asc(GxStr s);
int32_t gx_ascw(GxStr s);
GxStr gx_replace(GxStr s, GxStr find, GxStr with, int32_t start, int32_t count, int32_t text);
GxStr gx_strrev(GxStr s);
int16_t gx_strcomp(GxStr a, GxStr b, int32_t text);
int gx_scmp(GxStr a, GxStr b, int32_t text);
GxStr gx_hex(int64_t n, int32_t bits);
GxStr gx_oct(int64_t n, int32_t bits);
void gx_midset(GxStr *s, int32_t start, int32_t n, GxStr with);
gxbool gx_like(GxStr s, GxStr pattern, int32_t text);
/* StrConv: vbUpperCase 1, vbLowerCase 2, vbProperCase 3 */
GxStr gx_strconv(GxStr s, int32_t conv);
/* FormatNumber (kind 0), FormatCurrency (1), FormatPercent (2); -2 the locale's way */
GxStr gx_formatnum(double v, int32_t digits, int32_t lead, int32_t parens, int32_t group, int32_t kind);
GxStr gx_formatdt(double d, int32_t named);
/* String * n: n characters, cut or filled with spaces; at first n Chr(0) */
void gx_sfixed(GxStr *s, int32_t n);
void gx_sfixinit(GxStr *s, int32_t n);
gxbool gx_isnumeric(GxStr s);

/* Dates: days since 30 December 1899, the fraction the time (VB6's Date) */
double gx_now(void);
double gx_today(void);
double gx_time(void);
double gx_d2date(double d);
double gx_dateserial(int32_t y, int32_t m, int32_t d);
double gx_timeserial(int32_t h, int32_t m, int32_t s);
int16_t gx_year(double d);
int16_t gx_month(double d);
int16_t gx_day(double d);
int16_t gx_hour(double d);
int16_t gx_minute(double d);
int16_t gx_second(double d);
int16_t gx_weekday(double d, int32_t first);
double gx_dateadd(GxStr interval, double n, double d);
int64_t gx_datediff(GxStr interval, double d1, double d2, int32_t first, int32_t firstweek);
int32_t gx_datepart(GxStr interval, double d, int32_t first, int32_t firstweek);
double gx_s2date(GxStr s);
double gx_datevalue(GxStr s);
double gx_timevalue(GxStr s);
gxbool gx_isdate(GxStr s);
GxStr gx_datestr(double d);
GxStr gx_monthname(int32_t m, gxbool abbrev);
GxStr gx_weekdayname(int32_t w, gxbool abbrev, int32_t first);

struct gxclass_s
{
    const char *name;
    size_t size;
    void (*init)(GxObj *o);   /* fixed arrays, then Class_Initialize */
    void (*term)(GxObj *o);   /* Class_Terminate */
    void (*fields)(GxObj *o); /* releases what the fields hold */
    /* a member by name: 0 when there is none of that kind */
    int (*invoke)(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
    const GxClass *const *impl; /* the classes it Implements, NULL ended (or NULL) */
};

/* An event handler: the owner (Me of the module that has the WithEvents variable, or NULL) */
typedef void (*GxHandler)(void *owner, int32_t nargs, GxVar *args);

typedef struct nbsinkdef_s
{
    int32_t event; /* the class's Event, from 0 */
    GxHandler fn;
} GxSinkDef;

extern const GxClass gx_collection_class;
/* nbgui's: Windows' Open, Save As, Color and Font dialogs, VB6's CommonDialog */
extern const GxClass gx_commondialog_class;
/* VB6's StdFont: Name, Size, Bold, Italic, Underline, Strikethrough, Weight, Charset (gxobj.c) */
extern const GxClass gx_font_class;
/* (A13 V6) The Scripting Runtime's and VBScript's: Dictionary (gxdict.c), FileSystemObject and what it gives (gxfso.c),
 * RegExp and what it finds (gxregex.c) */
extern const GxClass gx_dictionary_class;
/* (A13 V7) PropertyBag, and what the forms fill one with: lines of Name=Value (gxbag.c) */
extern const GxClass gx_propertybag_class;
void gx_bag_read(GxObj *bag, const char *text, int32_t len);
int32_t gx_bag_count(GxObj *bag);
const char *gx_bag_at(GxObj *bag, int32_t i, GxVar *v); /* its name; *v its value, the bag's */
extern const GxClass gx_filesystemobject_class;
extern const GxClass gx_textstream_class;
extern const GxClass gx_file_class;
extern const GxClass gx_folder_class;
extern const GxClass gx_files_class;
extern const GxClass gx_folders_class;
extern const GxClass gx_drive_class;
extern const GxClass gx_drives_class;
extern const GxClass gx_regexp_class;
extern const GxClass gx_matches_class;
extern const GxClass gx_match_class;
extern const GxClass gx_submatches_class;
/* JSON.Parse, JSON.Stringify (gxjson.c); gx_json: the name JSON alone */
extern const GxClass gx_json_class;
GxObj *gx_json(void);
/* (A13 V6) DAO's objects on SQLite (gxdb.c, gxdbrs.c); gx_dbengine: the name DBEngine alone */
extern const GxClass gx_dbengine_class;
extern const GxClass gx_workspace_class;
extern const GxClass gx_workspaces_class;
extern const GxClass gx_dberrors_class;
extern const GxClass gx_dberror_class;
extern const GxClass gx_databases_class;
extern const GxClass gx_database_class;
extern const GxClass gx_recordset_class;
extern const GxClass gx_dbfield_class;
extern const GxClass gx_dbfields_class;
extern const GxClass gx_tabledef_class;
extern const GxClass gx_tabledefs_class;
extern const GxClass gx_querydef_class;
extern const GxClass gx_querydefs_class;
extern const GxClass gx_dbindex_class;
extern const GxClass gx_dbindexes_class;
extern const GxClass gx_dbparameter_class;
extern const GxClass gx_dbparameters_class;
GxObj *gx_dbengine(void);
/* (A13 V7) Who shows a Recordset's current record (a form's Data control, gx/basic/gxdata.c) is asked before a program's
 * call moves it or changes a row, and told after. Actions: VB6's (vbDataActionMoveFirst 1, MovePrevious, MoveNext,
 * MoveLast, AddNew 5, Update, Delete, Find, Bookmark, Close 10), -1 its rows again or its edit dropped (told alone) */
typedef struct _gxrswatch_t
{
    int (*before)(void *data, GxObj *rs, int32_t *action); /* 0: it is not done; one of 1 to 5 may become another of them */
    void (*after)(void *data, GxObj *rs, int32_t action);
} GxRsWatch;
void gx_rs_watch(GxObj *rs, const GxRsWatch *w, void *data); /* NULL: no one any more */
int gx_rs_do(GxObj *rs, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result); /* its member, no one asked */
enum
{
    GX_RSOPEN = 1,
    GX_RSROW = 2,      /* it has a current record */
    GX_RSEDIT = 4,
    GX_RSADD = 8,
    GX_RSUPDATABLE = 16,
    GX_RSBOF = 32,
    GX_RSEOF = 64,
    GX_RSROWS = 128    /* there are records */
};
int32_t gx_rs_state(GxObj *rs);
const char *gx_rs_fieldname(GxObj *rs, int32_t i);     /* from 0; NULL no more */
int32_t gx_rs_fieldtype(GxObj *rs, const char *name); /* DAO's number, -1 no field of that name */
GxVar gx_vbytes(const void *p, int32_t n);            /* a Byte array of them */
GxObj *gx_rs_database(GxObj *rs);                     /* the caller's to free */
void gx_data_init(void); /* the forms' Data controls: called when the program has one */
/* VB6's Printer and Printers (gxprinter.c); what prints is the forms' (gx/basic/gxprint.c): NULL in a program without */
typedef struct _gxprinting_t
{
    int32_t (*count)(void);
    void *(*open)(int32_t at); /* -1: the default one */
    void (*close)(void *p);
    int (*invoke)(GxObj *o, void *p, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
} GxPrinting;
extern const GxPrinting *gx_printing;
extern const GxClass gx_printer_class;
extern const GxClass gx_printers_class;
GxObj *gx_printer(void);  /* (the name Printer's: not the caller's to free) */
GxObj *gx_printers(void);
void gx_setprinter(GxObj *o); /* Set Printer = o */
void *gx_printer_impl(GxObj *o);
void gx_printer_end(void);
/* MSXML's DOMDocument and what it gives (gxxml.c) */
extern const GxClass gx_domdocument_class;
extern const GxClass gx_domnode_class; /* (every node is one) */
extern const GxClass gx_domelement_class;
extern const GxClass gx_domattribute_class;
extern const GxClass gx_domtext_class;
extern const GxClass gx_domcdata_class;
extern const GxClass gx_domcomment_class;
extern const GxClass gx_dompi_class;
extern const GxClass gx_domdoctype_class;
extern const GxClass gx_domfragment_class;
extern const GxClass gx_domnodelist_class;
extern const GxClass gx_domselection_class;
extern const GxClass gx_domnamednodemap_class;
extern const GxClass gx_domparseerror_class;
/* XMLHTTP, ServerXMLHTTP, WinHttpRequest (gxhttp.c) */
extern const GxClass gx_http_class;
/* Winsock, Socket (gxwinsock.c). gx_sockets_poll raises the events of those there are, and says how many; a program with
 * forms calls it from its loop while gx_sockets_fn's last on was 1 */
extern const GxClass gx_winsock_class;
int32_t gx_sockets_poll(void);
extern void (*gx_sockets_fn)(int32_t on);
GxObj *gx_font_of(GxObj *ctl);              /* a control's Font: its FontName, FontSize ..., read and set there */
void gx_font_give(GxObj *font, GxObj *ctl); /* Set ctl.Font = font: 13 when it is no font */

/*
 * Forms (gx's run time, on AESXCL): a form's object starts with GxForm. gxbasic writes an
 * GxFormDef for each: its form (the .xfm's text, made by gx_form_xfm), its controls (found
 * by their names) and its handlers. (gxPascal's forms still fill the paths and pictures.)
 */
typedef enum _gxkind_t
{
    GXK_LABEL = 1, /* nform's ekNF_ order */
    GXK_BUTTON,
    GXK_CHECK,
    GXK_CHECK3,
    GXK_RADIO,
    GXK_EDIT,
    GXK_POPUP,
    GXK_COMBO,
    GXK_LISTBOX,
    GXK_SLIDER,
    GXK_PROGRESS,
    GXK_UPDOWN,
    GXK_TEXTVIEW,
    GXK_VIEW,
    GXK_HLINE,
    GXK_VLINE,
    GXK_IMAGEVIEW,
    GXK_TABLEVIEW,
    GXK_WEBVIEW,
    GXK_PICTURE,   /* VB6's PictureBox: a view gxBasic draws on */
    GXK_SHAPE,     /* VB6's Shape */
    GXK_DRIVELIST, /* VB6's DriveListBox: a popup of the drives */
    GXK_DIRLIST,   /* VB6's DirListBox */
    GXK_FILELIST,  /* VB6's FileListBox */
    GXK_LAYOUT,
    GXK_MENUITEM, /* a menu or an item of the menu bar */
    GXK_TIMER,
    GXK_NONVISUAL /* another component not in a cell: a dialog, an image list (ncomp's) */
} gxkind_t;

/* The events a handler takes: Click (OnClick, and OnSelect of lists), Change (OnChange, OnMoved, an updown's OnClick).
 * A handler's arguments come in an int16_t array (GxEvtDef's args), by event: KeyPress KeyAscii; KeyDown and KeyUp
 * KeyCode (VB6's vbKey numbers: Windows' virtual keys), Shift (1 Shift, 2 Ctrl, 4 Alt); MouseDown, MouseMove, MouseUp
 * Button (1 left, 2 right, 4 middle; MouseMove's: those held, 0 none), Shift, X, Y (pixels, in the control) and both
 * again as two floats in its own scale (gx_evt_xy); ItemClick
 * the row (from 1); a form's QueryUnload Cancel, UnloadMode.  KeyAscii, KeyCode and Cancel may be changed: 0 takes the
 * key back */
typedef enum _gxevent_t
{
    GXE_CLICK,
    GXE_CHANGE,
    GXE_TIMER,
    GXE_GOTFOCUS,
    GXE_LOSTFOCUS,
    GXE_KEYPRESS, /* KeyAscii: the handler's key, by reference */
    GXE_DBLCLICK,
    GXE_PAINT, /* a picture box's, as it is drawn: what the handler draws is not kept */
    GXE_PATHCHANGE, /* a file list's Path changed */
    GXE_PATTERNCHANGE,
    GXE_FIND, /* the components' (ncomp.h NC_EV_): the same numbers */
    GXE_REPLACE,
    GXE_EXECUTE,
    GXE_DRAWCELL,
    GXE_MOUSEDOWN, /* the mouse (gxPascal's OnMouseDown ...: a view's; gxBasic's on any control, A13) */
    GXE_MOUSEMOVE,
    GXE_MOUSEUP,
    GXE_KEYDOWN, /* (A13) gxBasic's alone from here: not the components' NC_EV_ numbers */
    GXE_KEYUP,
    GXE_SCROLL,    /* a slider's (VB6's scroll bar's) thumb dragged */
    GXE_ITEMCLICK, /* a table view's (VB6's ListView's) row clicked */
    GXE_COLUMNCLICK, /* (A13 V3) its column's header clicked */
    GXE_VALIDATE,    /* (A13 V7) a Data control's: args Action, Save, both to be changed */
    GXE_REPOSITION,
    GXE_ERROR        /* args DataErr, Response, both to be changed */
} gxevent_t;

/* (A13) A form's own events (GxFormDef's events, 1 << each; its handler's event) */
typedef enum _gxformevent_t
{
    GXF_CLICK,
    GXF_DBLCLICK,
    GXF_KEYDOWN,
    GXF_KEYUP,
    GXF_KEYPRESS,
    GXF_MOUSEDOWN,
    GXF_MOUSEMOVE,
    GXF_MOUSEUP,
    GXF_ACTIVATE,
    GXF_DEACTIVATE,
    GXF_QUERYUNLOAD, /* args: Cancel, UnloadMode (vbFormControlMenu 0: the user closed it, vbFormCode 1: Unload) */
    GXF_PAINT
} gxformevent_t;

/* (A13 V7) A mouse event's X (0) and Y (1), in the ScaleMode of the form or picture box it is on */
float gx_evt_xy(const int16_t *args, int32_t i);

typedef struct gxform_s GxForm;

typedef struct gxctldef_s
{
    const char *name;
    int32_t kind;
    int32_t npath;
    const uint16_t *path; /* col, row of each layout down to the cell */
    size_t field;         /* offsetof the GxObj * of its object */
    int32_t enabled;      /* 0: the .nform has it disabled */
    size_t item;          /* a menu item: offsetof its MenuItem * (nformc's field); one not in a cell: of nformc's NCtl */
    int32_t interval;     /* a timer: milliseconds */
    int32_t index;        /* an element of a control array: its index; -1 none */
    size_t array;         /* and offsetof the array's GxObj * */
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
    const GxClass *uc;    /* (A13 V7) a user control's: its .ctl's class; NULL: no user control */
    size_t ucfield;       /* and offsetof the field with that class's object, 0 none (an array's element) */
} GxCtlDef;

typedef struct gxevtdef_s
{
    int32_t control;
    int32_t event;
    /* ctl: the control, index: its in a control array (A13 V4: one handler for them all, those Load made too);
     * args: the event's (gxevent_t says), NULL for an event with none */
    void (*fn)(GxForm *f, GxObj *ctl, int32_t index, int16_t *args);
} GxEvtDef;

/* (A13 V7) What a user control has handlers of: 1 << each */
typedef enum _gxucproc_t
{
    GXU_INITPROPERTIES,
    GXU_READPROPERTIES,  /* arg: the PropertyBag */
    GXU_WRITEPROPERTIES,
    GXU_SHOW,
    GXU_HIDE,
    GXU_GOTFOCUS,        /* it itself has the focus */
    GXU_LOSTFOCUS,
    GXU_ENTERFOCUS,      /* it or a control in it */
    GXU_EXITFOCUS
} gxucproc_t;

/* A handler of a form's of one of a user control's Events; args: a control array's index first */
typedef struct gxucevt_s
{
    int32_t control;
    int32_t event; /* its place among the class's */
    GxHandler fn;
} GxUcEvt;

typedef struct gxformdef_s
{
    const char *title;
    void *(*layout)(GxForm *f); /* the form: gxBasic's gx_form_xfm(its .xfm), gxPascal's nformc's <form>_layout() */
    int32_t nctl;
    const GxCtlDef *ctl;
    int32_t nevt;
    const GxEvtDef *evt;
    void (*load)(GxForm *f);
    void (*unload)(GxForm *f, int16_t *cancel);
    void *(*menubar)(GxForm *f); /* nformc's <form>_menubar(), NULL: no menus */
    void (*resize)(GxForm *f, int16_t *key); /* Form_Resize, or NULL */
    void (*language)(GxForm *f, int16_t *key); /* Form_LanguageChange (A6d), or NULL */
    uint32_t events;                           /* (A13) the form's own events it has handlers of: 1 << gxformevent_t */
    void (*event)(GxForm *f, int32_t event, int16_t *args); /* and those handlers (args: gxevent_t's), or NULL */
    int32_t uc;                                /* (A13 V7) it is a user control (.ctl), made on a form */
    uint32_t ucprocs;                          /* what it handles: 1 << gxucproc_t */
    void (*ucproc)(GxForm *f, int32_t which, GxObj *arg);
    int32_t nucevt;                            /* a form's handlers of its user controls' Events */
    const GxUcEvt *ucevt;
} GxFormDef;

struct gxform_s
{
    GxObj obj;
    void *window;
    void *layout;
    const GxFormDef *def;
    void *binds;
    int32_t shown;
    int32_t modal;
};

void gx_form_init(GxForm *f, const GxFormDef *def);
/* A form from its .xfm's text (AESXCL's form): what GxFormDef.layout gives */
void *gx_form_xfm(const char *text);
void gx_form_fini(GxForm *f);
void gx_form_show(GxForm *f, int32_t modal);
void gx_gui_mdi(GxForm *(*form)(void));  /* (A13 V7) the program's MDI form, made as it is asked for */
void gx_form_unload(GxObj *o);  /* Unload x: a form, or (A13 V4) a control Load or Controls.Add made */
void gx_form_load(GxObj *o);    /* Load x (A13 V4): a form's is made by naming it; an element Load cmd(i) finds is there already */
/* (A13 V3) an event's row or column (GXE_ITEMCLICK, GXE_COLUMNCLICK; at: from 1) as its object; the caller's to free */
GxObj *gx_ctl_eventobj(GxObj *ctl, int32_t event, int32_t at);
int gx_form_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
GxObj *gx_forms(void);
void gx_gui_init(void);
void gx_uc_class(const GxClass *cls);                   /* (A13 V7) a user control of the program's: for Controls.Add */
GxObj *gx_uc_self(GxForm *f);                           /* UserControl in its code: what is its own, not its class's */
void gx_uc_raise(GxObj *o, int32_t event, int32_t nargs, GxVar *args);   /* RaiseEvent in its code */
void gx_gui_running(void);
void gx_gui_end(void);

/* MsgBox and InputBox: the console's, or the windows nbgui puts in their place */
extern int16_t (*gx_msgbox_fn)(GxStr prompt, int32_t buttons, GxStr title);
extern GxStr (*gx_inputbox_fn)(GxStr prompt, GxStr title, GxStr def);
int16_t gx_msgbox(GxStr prompt, int32_t buttons, GxStr title);
/* LoadPicture: nbgui's Picture object (NULL path: an empty one) */
extern GxObj *(*gx_loadpicture_fn)(GxStr path);
GxObj *gx_loadpicture(GxStr path);
int32_t gx_rgb(int32_t r, int32_t g, int32_t b);
int32_t gx_qbcolor(int32_t n);
/* obj.Print: Print's text, which channel -1 gathered, to the object's Print method */
void gx_pr_to(GxObj *o, int32_t nl);
GxStr gx_inputbox(GxStr prompt, GxStr title, GxStr def);
#define GX_NOPOS (-2147483647 - 1)
extern int32_t gx_ask_x, gx_ask_y;
GxStr gx_inputboxat(GxStr prompt, GxStr title, GxStr def, int32_t x, int32_t y);
/* (A13 V5) what the windows know of Screen, and SavePicture */
extern GxObj *(*gx_activeform_fn)(void);
extern GxObj *(*gx_activecontrol_fn)(void);
extern int32_t (*gx_fontcount_fn)(void);
extern const char *(*gx_fontname_fn)(int32_t i);
extern void (*gx_savepicture_fn)(GxObj *pic, GxStr path);
GxObj *gx_screen_activeform(void);
GxObj *gx_screen_activecontrol(void);
int16_t gx_screen_fontcount(void);
GxStr gx_screen_fonts(int32_t i);
void gx_savepicture(GxObj *pic, GxStr path);
void gx_finish(void);

GxObj *gx_onew(const GxClass *cls);
GxObj *gx_oref(GxObj *o);
void gx_ofree(GxObj **o);
void gx_oset(GxObj **dst, GxObj *src);
void gx_omove(GxObj **dst, GxObj **src);
GxObj *gx_ochk(GxObj *o);
GxObj *gx_oauto(GxObj **o, const GxClass *cls);
GxObj *gx_fauto(GxObj **o, const GxClass *cls); /* (A13 V7) a form's default instance: its Form_Load may name it */
GxObj *gx_oautow(GxObj **o, const GxClass *cls, void (*wire)(GxObj **, GxObj *)); /* (A13 V6) WithEvents x As New C */
GxObj *gx_ocast(GxObj *o, const GxClass *cls);
gxbool gx_typeof(GxObj *o, const GxClass *cls);
gxbool gx_typeofs(GxObj *o, const char *name); /* VB6's own kinds: "TextBox", "Control", "Form", "Picture" ... */
GxStr gx_otypename(GxObj *o);                  /* its class's name; a control's kind ("TextBox") */
GxVar gx_vfromo(GxObj *o);
GxObj *gx_v2o(GxVar v);
GxObj *gx_vobj(GxVar v);
GxVar gx_ocall(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args);
GxVar gx_vcall(GxVar v, const char *name, int32_t kind, int32_t nargs, GxVar *args);
void gx_wire(GxObj **var, GxObj *obj, void *owner, const GxSinkDef *defs, int32_t ndefs);
void gx_raiseevent(GxObj *o, int32_t event, int32_t nargs, GxVar *args);
extern void (*gx_wired_fn)(GxObj *o, int32_t event); /* (A13 V4) a WithEvents variable has o now, with a handler of event: a control's */
GxArray *gx_oitems(GxObj *o);
GxArray *gx_vitems(GxVar v);
int gx_ieq(const char *a, const char *b);

/* gx_vop and gx_vcmp */
enum
{
    GXOP_ADD = 1,
    GXOP_SUB,
    GXOP_MUL,
    GXOP_DIV,
    GXOP_IDIV,
    GXOP_MOD,
    GXOP_POW,
    GXOP_CAT,
    GXOP_AND,
    GXOP_OR,
    GXOP_XOR,
    GXOP_EQV,
    GXOP_IMP,
    GXOP_EQ,
    GXOP_NE,
    GXOP_LT,
    GXOP_GT,
    GXOP_LE,
    GXOP_GE
};

/* Currency: int64_t, 1.5 is 15000 */
int64_t gx_ll2cur(int64_t n);
int64_t gx_d2cur(double d);
int64_t gx_curmul(int64_t a, int64_t b);
int64_t gx_cur2ll(int64_t c);
GxStr gx_curstr(int64_t c);

/* Variants */
GxVar gx_vfromi(int64_t n, int32_t vt);
GxVar gx_vfromd(double d, int32_t vt);
GxVar gx_vfroms(GxStr s);
GxVar gx_vfromb(gxbool b);
GxVar gx_vfroma(GxArray *a);
GxVar gx_vnull(void);
GxVar gx_vmissing(void);
void gx_vfree(GxVar *v);
void gx_vset(GxVar *dst, GxVar src);
/* Choose(index, v...): Null when index is not 1 to n; Switch(c, v, ...): the v of the first True c */
GxVar gx_vchoose(double index, int32_t n, const GxVar *v);
GxVar gx_vswitch(int32_t n, const GxVar *cv);
void gx_vmove(GxVar *dst, GxVar *src);
int64_t gx_v2ll(GxVar v);
double gx_v2d(GxVar v);
int64_t gx_v2cur(GxVar v);
double gx_v2date(GxVar v);
GxStr gx_v2s(GxVar v);
gxbool gx_v2b(GxVar v);
GxVar gx_vdec(GxVar v);
gxbool gx_vtrue(GxVar v);
GxArray *gx_v2a(GxVar v, int32_t type);
GxArray *gx_varr(GxVar v);
GxVar gx_vop(int32_t op, GxVar a, GxVar b);
gxbool gx_vcmp(int32_t op, GxVar a, GxVar b, int32_t text);
GxVar gx_vneg(GxVar a);
GxVar gx_vnot(GxVar a);
GxVar gx_vget(GxVar v, int32_t n, const int32_t *idx);
GxVar gx_velem(GxArray *a, int64_t k);
void gx_vput(GxVar *v, int32_t n, const int32_t *idx, GxVar x);
/* v(args) of a Variant with an array, or with an object: its Item */
GxVar gx_vgetv(GxVar v, int32_t n, GxVar *args);
/* v(args) = x, x the last of n; kind GX_LET or GX_SET */
void gx_vputv(GxVar *v, int32_t kind, int32_t n, GxVar *args);
int16_t gx_vartype(GxVar v);
GxStr gx_typename(GxVar v);
gxbool gx_isempty(GxVar v);
gxbool gx_isnull(GxVar v);
gxbool gx_isarray(GxVar v);
gxbool gx_ismissing(GxVar v);
gxbool gx_visnumeric(GxVar v);
gxbool gx_visdate(GxVar v);
GxArray *gx_varray(int32_t n, const GxVar *items);
int64_t gx_acount(GxArray *a);
void *gx_aelem(GxArray *a, int64_t k);
GxStr gx_format_v(GxVar v, GxStr fmt);
void gx_pr_v(int32_t ch, GxVar v);
void gx_pr_cur(int32_t ch, int64_t c);
void gx_wr_v(int32_t ch, GxVar v);
GxVar gx_in_v(int32_t ch);

/* Format and Format$ */
GxStr gx_format_n(double v, GxStr fmt);
GxStr gx_format_date(double v, GxStr fmt);
GxStr gx_date_picture(double v, GxStr fmt);
GxStr gx_format_s(GxStr s, GxStr fmt);
GxStr gx_format_b(gxbool b, GxStr fmt);
GxStr gx_format_w(GxVar v, GxStr fmt, int32_t first, int32_t firstweek);

/* Conversions; integer ones round half to even, as VB6 does, and raise Overflow */
double gx_s2d(GxStr s);
double gx_val(GxStr s);
gxbool gx_s2bool(GxStr s);
GxStr gx_istr(int64_t n);
GxStr gx_dstr(double d);
GxStr gx_fstr(float f);
GxStr gx_bstr(gxbool b);
GxStr gx_str_i(int64_t n);
GxStr gx_str_d(double d);
GxStr gx_str_f(float f);
uint8_t gx_d2b(double d);
int16_t gx_d2i(double d);
int32_t gx_d2l(double d);
int64_t gx_d2ll(double d);
float gx_d2f(double d);
uint8_t gx_ll2b(int64_t n);
int16_t gx_ll2i(int64_t n);
int32_t gx_ll2l(int64_t n);
double gx_round(double d, int32_t digits);
double gx_int(double d);
double gx_fix(double d);

/* Arithmetic */
double gx_fd(double d);
float gx_ff(float f);
double gx_divd(double a, double b);
float gx_divf(float a, float b);
int64_t gx_idiv(int64_t a, int64_t b);
int64_t gx_mod(int64_t a, int64_t b);
double gx_pow(double a, double b);
double gx_sqr(double d);
double gx_log(double d);
int64_t gx_absll(int64_t n);
int16_t gx_sgn(double d);
double gx_exp(double d);

/* (the compiler's overflow checks, in T itself: Byte 0..255, Integer, Long) */
#define GX_ARITH(name, T)                                                                                         \
    static inline T gx_add##name(T a, T b)                                                                        \
    {                                                                                                             \
        T r;                                                                                                      \
        if (__builtin_add_overflow(a, b, &r))                                                                     \
            gx_err(6);                                                                                            \
        return r;                                                                                                 \
    }                                                                                                             \
    static inline T gx_sub##name(T a, T b)                                                                        \
    {                                                                                                             \
        T r;                                                                                                      \
        if (__builtin_sub_overflow(a, b, &r))                                                                     \
            gx_err(6);                                                                                            \
        return r;                                                                                                 \
    }                                                                                                             \
    static inline T gx_mul##name(T a, T b)                                                                        \
    {                                                                                                             \
        T r;                                                                                                      \
        if (__builtin_mul_overflow(a, b, &r))                                                                     \
            gx_err(6);                                                                                            \
        return r;                                                                                                 \
    }

GX_ARITH(b, uint8_t)
GX_ARITH(i, int16_t)
GX_ARITH(l, int32_t)

static inline int64_t gx_addll(int64_t a, int64_t b)
{
    int64_t r;
    if (__builtin_add_overflow(a, b, &r))
        gx_err(6);
    return r;
}

static inline int64_t gx_subll(int64_t a, int64_t b)
{
    int64_t r;
    if (__builtin_sub_overflow(a, b, &r))
        gx_err(6);
    return r;
}

static inline int64_t gx_mulll(int64_t a, int64_t b)
{
    int64_t r;
    if (__builtin_mul_overflow(a, b, &r))
        gx_err(6);
    return r;
}

/* Debug.Print (channel 0, the console) and Print #n */
void gx_pr_s(int32_t ch, GxStr s);
void gx_pr_i(int32_t ch, int64_t n);
void gx_pr_d(int32_t ch, double d);
void gx_pr_f(int32_t ch, float f);
void gx_pr_b(int32_t ch, gxbool b);
void gx_pr_date(int32_t ch, double d);
void gx_pr_comma(int32_t ch);
void gx_pr_spc(int32_t ch, int32_t n);
void gx_pr_tab(int32_t ch, int32_t n);
void gx_pr_nl(int32_t ch);

/* Files; modes are VB6's: Input 1, Output 2, Random 4, Append 8, Binary 32 */
void gx_open(GxStr path, int32_t mode, int32_t n, int32_t reclen);
void gx_close(int32_t n);
void gx_closeall(void);
int16_t gx_freefile(void);
gxbool gx_eof(int32_t n);
int32_t gx_lof(int32_t n);
int32_t gx_loc(int32_t n);
int32_t gx_seekpos(int32_t n);
void gx_seek(int32_t n, int32_t pos);
void gx_wr_s(int32_t ch, GxStr s);
void gx_wr_i(int32_t ch, int64_t n);
void gx_wr_d(int32_t ch, double d);
void gx_wr_b(int32_t ch, gxbool b);
void gx_wr_date(int32_t ch, double d);
void gx_wr_sep(int32_t ch);
void gx_wr_nl(int32_t ch);
GxStr gx_in_field(int32_t ch);
double gx_in_d(int32_t ch);
gxbool gx_in_b(int32_t ch);
double gx_in_date(int32_t ch);
GxStr gx_lineinput(int32_t ch);
GxStr gx_inputn(int32_t n, int32_t ch);
void gx_put(int32_t ch, int32_t pos, const void *p, int32_t size);
void gx_get(int32_t ch, int32_t pos, void *p, int32_t size);
void gx_puts(int32_t ch, int32_t pos, GxStr s);
void gx_putfix(int32_t ch, int32_t pos, GxStr s, int32_t n);
void gx_getfix(int32_t ch, int32_t pos, GxStr *s, int32_t n);
void gx_putvs(int32_t ch, int32_t pos, GxStr s);
void gx_getvs(int32_t ch, int32_t pos, GxStr *s);
void gx_gets(int32_t ch, int32_t pos, GxStr *s);
void gx_puta(int32_t ch, int32_t pos, GxArray *a);
void gx_geta(int32_t ch, int32_t pos, GxArray *a);
void gx_kill(GxStr path);
int32_t gx_filelen(GxStr path);
double gx_filedatetime(GxStr path);
void gx_filecopy(GxStr from, GxStr to);
void gx_name(GxStr from, GxStr to);
void gx_mkdir(GxStr path);
void gx_rmdir(GxStr path);
/* (A13 V5) */
int16_t gx_getattr(GxStr path);
void gx_setattr(GxStr path, int32_t attr);
void gx_chdrive(GxStr drive);
void gx_lock(int32_t n, int32_t some, int32_t from, int32_t to, int32_t on);
void gx_width(int32_t n, int32_t width);
void gx_rec(int32_t what);
void gx_chdir(GxStr path);
GxStr gx_curdir(void);
GxStr gx_dir(GxStr pattern, int32_t attr);
GxStr gx_dir0(void);

/* Arrays; bounds are lower and upper pairs */
void gx_adim(GxArray **a, int32_t type, int32_t elsize, const GxOps *ops, int32_t ndims, const int32_t *bounds);
void gx_redim(GxArray **a, int32_t type, int32_t elsize, const GxOps *ops, int32_t preserve, int32_t ndims, const int32_t *bounds);
void gx_acopyx(GxArray **dst, GxArray *src);
void gx_aerase(GxArray **a);
void gx_afree(GxArray **a);
void *gx_ai1(GxArray *a, int32_t i);
void *gx_ai2(GxArray *a, int32_t i, int32_t j);
void *gx_ain(GxArray *a, int32_t n, const int32_t *idx);
int32_t gx_lbound(GxArray *a, int32_t dim);
int32_t gx_ubound(GxArray *a, int32_t dim);
void gx_acopy(GxArray **dst, GxArray *src);
void gx_amove(GxArray **dst, GxArray **src);
GxArray *gx_split(GxStr s, GxStr delim, int32_t limit, int32_t text);
GxStr gx_join(GxArray *a, GxStr delim);

#endif
