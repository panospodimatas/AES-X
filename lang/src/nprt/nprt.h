/*
 * AES-X
 * nprt: the runtime of gxPascal programs (the C that gxpascal writes calls it)
 *
 * It builds on gxrt, gxBasic's runtime: AnsiStrings are gxrt's GxStr (UTF-8,
 * counted and shared, NULL the empty string, literals with ref < 0). Pascal
 * indexes them by byte from 1. ShortStrings are byte arrays with the length in
 * [0], as Turbo Pascal and the Atari compilers keep them. Sets are 256 bits.
 * Dynamic arrays point at their first element; a header before it holds the
 * count and the references.
 */

#ifndef NPRT_H
#define NPRT_H

#include <gxrt/gxrt.h>
#include <math.h>
#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define NP_NORETURN __attribute__((noreturn))
#define NP_UNUSED __attribute__((unused))
#else
#define NP_NORETURN
#define NP_UNUSED
#endif

/*---------------------------------------------------------------------------*/
/* Program */

void np_init(int argc, char **argv);

/* The units' finalizations, run by Halt and at the end (the last one first) */
void np_finis(void (*const *finis)(void), int count);

/* One more unit's initialization ran: its finalization will run */
void np_inited(void);

NP_NORETURN void np_halt(int32_t code);
/* {$R x.res}'s: a unit's resources (gxpascal's res.c writes the table, npres.c finds them). A type and a name: its text
   in capitals, or NULL and its number */
typedef struct np_resource_s
{
    const char *type;
    int32_t typenum;
    const char *name;
    int32_t namenum;
    uint16_t lang;
    const uint8_t *data;
    uint32_t size;
} np_resource_t;
typedef struct np_resset_s
{
    const np_resource_t *tab;
    int32_t n;
    struct np_resset_s *next;
} np_resset_t;
void np_res_add(np_resset_t *set);

/* System's ExitCode, ErrorAddr, ErrorCode for Halt and run-time errors (npmain.c) */
void np_exitvars(int32_t *exitcode, void **erroraddr, uint16_t *errorcode);
/* A run-time error with no exception for it: ExitCode, the exit procedures, the message */
NP_NORETURN void np_error_halt(int32_t code, const char *msg);

/* Turbo Pascal's run-time errors: 2 file not found, 100 disk read, 103 file not open, 201 range, 204 pointer, 215 overflow ... */
NP_NORETURN void np_runerror(int32_t code);

/* Free Pascal's @Nested as a pointer (Objects' ForEach, FirstThat): the nested routine's code
 * and its parent's frame, its first argument; np_call_local0/1 call it with none or one more */
typedef struct np_local_s
{
    void *code;
    void *frame;
} NPLocal;

/* ReAllocMem(P, Size) */
void np_reallocmem(void **p, intptr_t size);
/* Assert(False[, Message]): the message and run-time error 227 */
void np_assert_failed(GxStr message);

/* FillWord, FillDWord: count words or double words */
void np_fillword(void *dst, intptr_t count, uint16_t value);
void np_filldword(void *dst, intptr_t count, uint32_t value);

/* npmain's: what runs System's ExitProc chain when the program ends */
void np_exitprocs(void (*run)(void));

void *np_call_local0(void *local);
void *np_call_local1(void *local, void *param);

/* A Turbo Pascal object's constructor through its code (Objects' TStream.Get): with obj
 * NULL it makes the object (vmt's size, zeroed); the object, or NULL when it Failed */
void *np_call_ctor0(void *ctor, void *obj, void *vmt);
void *np_call_ctor1(void *ctor, void *obj, void *vmt, void *param);

/*---------------------------------------------------------------------------*/
/* The text screen, keys and mouse (npcon.c): Video, Keyboard, Mouse and Crt's */

int32_t np_con_init(int32_t *cols, int32_t *rows);
void np_con_done(void);
void np_con_echo(void);
void np_con_update(void *buf, int32_t cols, int32_t rows);
void np_con_cursor(int32_t x, int32_t y, int32_t type);
uint32_t np_con_key(int32_t wait);
uint32_t np_con_peekkey(void);
int32_t np_con_shift(void);
int32_t np_con_mouse(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int32_t take);
void np_con_mousestate(int32_t *x, int32_t *y, int32_t *buttons);
int32_t np_con_hasmouse(void);
void np_con_sleep(int32_t ms);
void np_con_hook(void *key, void *peek, void *mouse, void *mousestate, void *dump); /* the Graph unit's window: libbgi's bgi_con_* */

int32_t np_paramcount(void);

GxStr np_paramstr(int32_t i);

extern int32_t np_randseed; /* System's RandSeed */
extern int32_t np_argc;     /* Free Pascal's System.argc and argv */
extern uint8_t **np_argv;
void np_randomize(void);

double np_random_real(void);

int64_t np_random(int64_t range);
/* Free Pascal's modes: Free Pascal's Random (Random(LongInt), Random(Int64), Random) */
int32_t np_frandom(int32_t range);
int64_t np_frandom64(int64_t range);
double np_frandom_real(void);

/*---------------------------------------------------------------------------*/
/* Memory */

void *np_new(size_t size);

void np_dispose(void *p);

/*---------------------------------------------------------------------------*/
/* Arithmetic */

/* div and mod's divisor: 0 is run-time error 200 */
static inline int64_t np_nz(int64_t x) { if (x == 0) np_runerror(200); return x; }
static inline uint64_t np_nzu64(uint64_t x) { if (x == 0) np_runerror(200); return x; }
/* A divisor of div and mod: run-time error 200 when it is 0 */
static inline int64_t np_nz64(int64_t d)
{
    if (d == 0)
        np_runerror(200);
    return d;
}
#define np_nz32 np_nz64
static inline int64_t np_absi(int64_t x) { return x < 0 ? -x : x; }
static inline double np_sqr(double x) { return x * x; }
static inline int64_t np_sqri(int64_t x) { return (int64_t)((uint64_t)x * (uint64_t)x); }
static inline double np_frac(double x) { return x - trunc(x); }
int64_t np_trunc(double x);
/* Banker's rounding, as Delphi and Free Pascal */
int64_t np_round(double x);
static inline uint8_t np_upcase(uint8_t c) { return c >= 'a' && c <= 'z' ? (uint8_t)(c - 32) : c; }
static inline uint8_t np_lowcase(uint8_t c) { return c >= 'A' && c <= 'Z' ? (uint8_t)(c + 32) : c; }

/*---------------------------------------------------------------------------*/
/* Sets: elements 0..255 */

typedef struct npset_s
{
    uint8_t b[32];
} NPSet;

static inline NPSet np_set0(void)
{
    NPSet s;
    memset(&s, 0, sizeof(s));
    return s;
}

static inline NPSet np_set_add(NPSet s, int64_t e)
{
    if (e >= 0 && e < 256)
        s.b[e >> 3] |= (uint8_t)(1 << (e & 7));
    return s;
}

static inline NPSet np_set_range(NPSet s, int64_t lo, int64_t hi)
{
    int64_t e;
    if (lo < 0)
        lo = 0;
    if (hi > 255)
        hi = 255;
    for (e = lo; e <= hi; e++)
        s.b[e >> 3] |= (uint8_t)(1 << (e & 7));
    return s;
}

static inline int np_set_in(int64_t e, NPSet s)
{
    return e >= 0 && e < 256 && (s.b[e >> 3] & (1 << (e & 7))) != 0;
}

static inline NPSet np_set_union(NPSet a, NPSet b)
{
    int i;
    for (i = 0; i < 32; i++)
        a.b[i] |= b.b[i];
    return a;
}

static inline NPSet np_set_diff(NPSet a, NPSet b)
{
    int i;
    for (i = 0; i < 32; i++)
        a.b[i] &= (uint8_t)~b.b[i];
    return a;
}

static inline NPSet np_set_inter(NPSet a, NPSet b)
{
    int i;
    for (i = 0; i < 32; i++)
        a.b[i] &= b.b[i];
    return a;
}

static inline int np_set_eq(NPSet a, NPSet b)
{
    return memcmp(a.b, b.b, 32) == 0;
}

/* a <= b: every element of a is in b */
static inline int np_set_le(NPSet a, NPSet b)
{
    int i;
    for (i = 0; i < 32; i++)
    {
        if (a.b[i] & ~b.b[i])
            return 0;
    }
    return 1;
}

static inline void np_set_incl(NPSet *s, int64_t e)
{
    *s = np_set_add(*s, e);
}

static inline void np_set_excl(NPSet *s, int64_t e)
{
    if (e >= 0 && e < 256)
        s->b[e >> 3] &= (uint8_t)~(1 << (e & 7));
}

/*---------------------------------------------------------------------------*/
/* AnsiStrings */

/* A temporary's new value: the old one released */
static inline GxStr np_tmp(GxStr *t, GxStr v)
{
    gx_sfree(t);
    *t = v;
    return v;
}

static inline int32_t np_slen(GxStr s) { return s != NULL ? s->len : 0; }
uint8_t np_schar(GxStr s, int32_t i);
/* S[I] passed to an untyped var parameter: S made its own, the address of its byte I */
uint8_t *np_saddr(GxStr *s, int32_t i);
void np_ssetchar(GxStr *s, int32_t i, uint8_t c);
void np_suniquestr(GxStr *s);
/* PtrUInt as gxpascal writes it: uintptr_t is another type of that size on some 32-bit systems (the web's
   unsigned long) */
#if UINTPTR_MAX > 0xffffffffu
typedef uint64_t NPUPtr;
#else
typedef uint32_t NPUPtr;
#endif
NPUPtr np_hinstance(void);
NPUPtr np_maininstance(void);
/* the resources in the program (npres.c) */
NPUPtr np_res_find(NPUPtr module, uint8_t *name, uint8_t *type);
uint32_t np_res_size(NPUPtr module, NPUPtr res);
NPUPtr np_res_load(NPUPtr module, NPUPtr res);
void *np_res_lock(NPUPtr data);
int32_t np_res_string(uint32_t id, uint8_t *text);
int32_t np_cmdshow(void);
int32_t np_scodepage(GxStr s);
void np_ssetcodepage(GxStr *s, int32_t cp, int32_t convert);
GxStr np_sincp(GxStr s, int32_t cp);
int np_scmp(GxStr a, GxStr b);
GxStr np_char2s(uint8_t c);
/* UTF-16 (WideChar, PWideChar, array of WideChar) and the strings' UTF-8 (npwide.c): np_s2w's bytes are the
   string's UTF-16 with its 0 */
GxStr np_wchar2s(uint16_t c);
GxStr np_w2s(const uint16_t *p, int64_t n);
GxStr np_pwchar2s(const uint16_t *p);
GxStr np_wcarr2s(const uint16_t *a, int64_t n);
int64_t np_wlen(const uint16_t *p);
GxStr np_s2w(GxStr s);
void np_wchars(uint16_t *d, int64_t n, GxStr s);
static inline uint16_t *np_wptr(GxStr w) { return (uint16_t *)(uintptr_t)w->s; }
GxStr np_ss2s(const uint8_t *ss);
GxStr np_pchar2s(const uint8_t *p);
GxStr np_carr2s(const uint8_t *a, int32_t n);
void np_chars_pc(uint8_t *d, int64_t n, const uint8_t *p);
void np_chars_ss(uint8_t *d, int64_t n, const uint8_t *s);
void np_chars_ch(uint8_t *d, int64_t n, uint8_t c);
void *np_lowmem(int64_t addr); /* the Atari's system variables (nplowmem.c) */
int16_t np_test68881(void);
/* The Atari Pascals' programs' heap, below 4 GB (nplowmem.c): np_lowheap() turns it on */
extern int np_lowheap_on;
void np_lowheap(void);
void *np_low_alloc(size_t size);
void *np_low_realloc(void *p, size_t size);
void np_low_free(void *p);
int np_is_low(const void *p);
/* external 'lib' name 'x': C's name before the compiler's own (a 32-bit Windows' and the Atari's _),
   what the object asks the linker for, a DLL's routine without an import library (npsys.c) */
#define NP_STR_(x) #x
#define NP_STR(x) NP_STR_(x)
#define NP_ULP NP_STR(__USER_LABEL_PREFIX__)
#define NP_LINKLIB(l) __asm__(".section .drectve,\"yn\"\n.ascii \" -defaultlib:lib" l ".a \"\n.text");
void *np_extproc(const char *lib, const char *name, int index);
void np_utf8acp(void); /* the Windows unit: npacp.c */
static inline uint8_t *np_s2pchar(GxStr s) { return (uint8_t *)(s != NULL ? s->s : ""); }
/* A literal: its characters right after the gxstr_t, as in a string made at run time, so that np_ptr2s finds
   the one from the other */
#define NP_LIT(name, text, len, nch, cp)       \
    static struct                              \
    {                                          \
        gxstr_t h;                             \
        char t[(len) + 1];                     \
    } name = {{-1, len, nch, cp, name.t}, text}
/* Pointer(S): the characters, NULL for '' (who writes there may change how many there are) */
static inline void *np_s2ptr(GxStr s)
{
    if (s == NULL || s->len == 0)
        return NULL;
    if (s->ref >= 0)
        s->nch = -1;
    return (void *)s->s;
}
/* string(P), with P from Pointer(S) or a TVarRec: S itself, not a reference of its own */
GxStr np_ptr2s(const void *p);
/* string(P) := S: P holds a reference */
void np_ptrsets(void **p, GxStr s, int owned);
GxStr np_scopy(GxStr s, int32_t i, int32_t n);
int32_t np_spos(GxStr sub, GxStr s, int32_t start);
void np_sdelete(GxStr *s, int32_t i, int32_t n);
void np_sinsert(GxStr src, GxStr *s, int32_t i);
void np_ssetlength(GxStr *s, int64_t n);
GxStr np_supper(GxStr s);
GxStr np_slower(GxStr s);
GxStr np_stringofchar(uint8_t c, int32_t n);
void np_fini_s(void *p);

/*---------------------------------------------------------------------------*/
/* ShortStrings: s[0] the length, then the bytes; max the most the variable holds */

typedef uint8_t NPShortString[256];

void np_ss_set(uint8_t *dst, int32_t max, const uint8_t *src);
void np_ss_lit(uint8_t *dst, int32_t max, const char *bytes, int32_t len);
void np_ss_char(uint8_t *dst, int32_t max, uint8_t c);
void np_s2ss(uint8_t *dst, int32_t max, GxStr s);
void np_ss_cat(uint8_t *dst, int32_t max, const uint8_t *a, const uint8_t *b);
int np_ss_cmp(const uint8_t *a, const uint8_t *b);
void np_ss_copy(uint8_t *dst, const uint8_t *s, int32_t i, int32_t n);
int32_t np_ss_pos(const uint8_t *sub, const uint8_t *s, int32_t start);
void np_ss_delete(uint8_t *s, int32_t i, int32_t n);
void np_ss_insert(const uint8_t *src, uint8_t *s, int32_t max, int32_t i);
void np_ss_setlength(uint8_t *s, int32_t max, int64_t n);
void np_ss_ofchar(uint8_t *dst, int32_t max, uint8_t c, int32_t n);
/* the bytes as a C string, in a buffer of 256 */
const char *np_ss_c(const uint8_t *s, char *buf);

/*---------------------------------------------------------------------------*/
/* Dynamic arrays */

/* What a dynamic array's elements need, when they hold strings or arrays */
typedef struct npelops_s
{
    void (*fini)(void *el);
    void (*ref)(void *el);
    void (*init)(void *el); /* a record's Initialize operator (its fields' too): NULL none */
} NPElOps;

extern const NPElOps np_ops_s;

int64_t np_dlen(const void *a);
/* A real division: by 0, run-time error 208 (EZeroDivide), 0 / 0 207 (EInvalidOp), unless
   Math's SetExceptionMask masks them (np_fpumask: 1 invalid operation, 4 division by zero) */
void np_fdivzero(double a);
/* Sqrt and Ln of a negative: run-time error 207 (EInvalidOp); Ln(0) 208 (EZeroDivide) -- unless masked */
double np_sqrt(double x);
double np_ln(double x);
void np_fpumask(int32_t mask);
static inline double np_fdiv(double a, double b) { if (b == 0.0) np_fdivzero(a); return a / b; }
/* {$R+}: an index from lo to hi, a dynamic array's below its length, or run-time error 201 */
static inline int64_t np_rc(int64_t i, int64_t lo, int64_t hi) { if (i < lo || i > hi) np_runerror(201); return i; }
static inline int64_t np_rcd(const void *a, int64_t i) { if (i < 0 || i >= np_dlen(a)) np_runerror(201); return i; }
void np_dsetlength(void **a, int64_t n, size_t elsize, const NPElOps *ops);

/* A bitpacked array's element: bits at a bit's place, the bytes a little-endian bit string (Free Pascal's) */
static inline uint64_t np_bp_get(const void *base, int64_t bit, int bits)
{
    /* (byte by byte: 32-bit CPUs have no 128-bit integer, A11) */
    const uint8_t *p = (const uint8_t *)base + (bit >> 3);
    int got = 8 - (int)(bit & 7), i;
    uint64_t v = (uint64_t)(p[0] >> (bit & 7));
    for (i = 1; got < bits; i++, got += 8)
        v |= (uint64_t)p[i] << got;
    return bits >= 64 ? v : v & ((1ULL << bits) - 1);
}

static inline int64_t np_bp_gets(const void *base, int64_t bit, int bits)
{
    uint64_t v = np_bp_get(base, bit, bits);
    if (bits < 64 && ((v >> (bits - 1)) & 1))
        v |= ~0ULL << bits;
    return (int64_t)v;
}

static inline void np_bp_set(void *base, int64_t bit, int bits, uint64_t val)
{
    uint8_t *p = (uint8_t *)base + (bit >> 3);
    int done = 0, i;
    for (i = 0; done < bits; i++)
    {
        int at = i == 0 ? (int)(bit & 7) : 0;                       /* this byte's first bit it takes */
        int n = 8 - at < bits - done ? 8 - at : bits - done;        /* and how many */
        uint8_t m = (uint8_t)(((1u << n) - 1) << at);
        p[i] = (uint8_t)((p[i] & ~m) | (((unsigned)(val >> done) << at) & m));
        done += n;
    }
}
void np_dfree(void **a, size_t elsize, const NPElOps *ops);
void np_dassign(void **dst, void *src, size_t elsize, const NPElOps *ops);
/* Copy(A, From, Count) of a dynamic array: a new one, its elements referenced */
void *np_dcopy(void *a, int64_t from, int64_t count, size_t elsize, const NPElOps *ops);
void *np_dref(void *a);
/* a new array of the elements at el (high: the last one's index) */
void *np_dmake(const void *el, int64_t high, size_t elsize, const NPElOps *ops);
/* a new array: a's elements, then b's */
void *np_dconcat(void *a, void *b, size_t elsize, const NPElOps *ops);
void np_dinsert(void *src, void **a, int64_t at, size_t elsize, const NPElOps *ops);
void np_ddelete(void **a, int64_t at, int64_t count, size_t elsize, const NPElOps *ops);

/*---------------------------------------------------------------------------*/
/* Text files */

typedef struct nptext_s
{
    FILE *f;
    int32_t mode;   /* 0 closed, 1 reading, 2 writing */
    int32_t std;    /* Input or Output */
    int32_t peek;   /* a byte read ahead, or -1 */
    int32_t pad;
    char name[1024];
    /* a device of the program's own (Crt's screen): what is written goes to put, what is
       read comes from get (a character, or -1 at the end); np_text_hook sets them */
    void (*put)(const char *s, intptr_t n);
    int32_t (*get)(void);
    void (*event)(int32_t opened);  /* np_text_events */
} NPText;

extern NPText np_input;
extern NPText np_output;
/* ErrOutput (StdErr): the standard error */
extern NPText np_errout;

/* {$I+}: an I/O error stops the program (run-time error), else IOResult gives it */
void np_iocheck(void);
int32_t np_ioresult(void);
extern int np_iochecking;   /* 0: {$I+}'s checks don't stop the program (Personal Pascal's IO_Check) */
int32_t np_ioerror(void);   /* the pending error, kept */

void np_assign(NPText *t, GxStr name);
void np_reset(NPText *t);
void np_rewrite(NPText *t);
void np_append(NPText *t);
void np_close(NPText *t);
/* Flush: what is written so far goes to the file */
void np_flush(NPText *t);
void np_terase(NPText *t);
void np_trename(NPText *t, GxStr name);
int np_eof(NPText *t);
int np_eoln(NPText *t);

/* Write: style 0 Delphi's reals, 1 Turbo Pascal's */
void np_write_int(NPText *t, int64_t v, int32_t w);
void np_write_uint(NPText *t, uint64_t v, int32_t w);
void np_write_real(NPText *t, double v, int32_t w, int32_t d, int32_t style);
void np_write_char(NPText *t, uint8_t c, int32_t w);
/* An enumeration's value as its name (Write, Str), from its run-time type information */
void np_write_enum(NPText *t, const void *rtti, int64_t v, int32_t w);
GxStr np_str_enum(const void *rtti, int64_t v, int32_t w);
void np_write_bool(NPText *t, int b, int32_t w);
void np_write_s(NPText *t, GxStr s, int32_t w);
void np_write_ss(NPText *t, const uint8_t *s, int32_t w);
void np_write_pchar(NPText *t, const uint8_t *p, int32_t w);
void np_write_carr(NPText *t, const uint8_t *a, int32_t n, int32_t w);
void np_writeln(NPText *t);

int64_t np_read_int(NPText *t);
double np_read_real(NPText *t);
uint8_t np_read_char(NPText *t);
void np_read_s(NPText *t, GxStr *s);
void np_read_ss(NPText *t, uint8_t *s, int32_t max);
void np_readln(NPText *t);
/* AssignCrt and the like: t written to put and read from get (NULL: the file again) */
void np_text_hook(NPText *t, void *put, void *get);
/* the device told of Rewrite (1: before the first is written) and CloseFile (0) */
void np_text_events(NPText *t, void *event);
/* Free Pascal's WriteStr(S, ...): Write to a text whose writing becomes S */
void np_writestr_begin(NPText *t);
GxStr np_writestr_end(NPText *t);
/* Free Pascal's ReadStr(S, ...): Read from a text whose characters are S's */
void np_readstr_begin(NPText *t, GxStr s);

/*---------------------------------------------------------------------------*/
/* Typed and untyped files */

typedef struct npfile_s
{
    FILE *f;
    int32_t mode;    /* 0 closed, 1 open */
    int32_t recsize;
    int32_t pad[2];  /* the name where NPText has it: FileRec(F).Name, TextRec(T).Name */
    char name[1024];
} NPFile;

void np_fassign(NPFile *f, GxStr name);
void np_freset(NPFile *f, int32_t recsize);
void np_frewrite(NPFile *f, int32_t recsize);
void np_fclose(NPFile *f);
void np_ferase(NPFile *f);
void np_frename(NPFile *f, GxStr name);
/* Truncate(F): the file ends where it is */
void np_ftruncate(NPFile *f);
/* ChDir, MkDir, RmDir: the error, if any, for IOResult */
void np_chdir(GxStr dir);
void np_mkdir(GxStr dir);
void np_rmdir(GxStr dir);
void np_fwrite(NPFile *f, const void *rec);
void np_fread(NPFile *f, void *rec);
int np_feof(NPFile *f);
int64_t np_fpos(NPFile *f);
int64_t np_fsize(NPFile *f);
void np_fseek(NPFile *f, int64_t n);
void np_blockread(NPFile *f, void *buf, int32_t count, int32_t *result);
void np_blockwrite(NPFile *f, const void *buf, int32_t count, int32_t *result);

/*---------------------------------------------------------------------------*/
/* Classes and objects */

/*
 * A class's table (Turbo Pascal's objects have one too, their VMT): the parent's,
 * the name, the size of an object, the virtual methods (TObject's Destroy is
 * slot 0), what releases the fields that hold strings or arrays.
 */
/* A class's published method (its code) or field (its place in the object) */
typedef struct nppublished_s
{
    const char *name;
    void *code;
    intptr_t offset;
} NPPublished;

/* A class's message method: its number or its string, its code or (a virtual one) its slot */
typedef struct npmessage_s
{
    int64_t id;
    const char *str;
    void *code;
    int32_t slot;
} NPMessage;

typedef struct npclass_s NPClass;
struct npclass_s
{
    const NPClass *parent;
    const char *name;
    size_t size;
    void *const *vm;
    void (*fini)(void *self);
    const void *intfs;
    const void *rtti;   /* its run-time type information (TObject.ClassInfo; nprtti.c) */
    const NPPublished *pub; /* its published methods and fields, NULL-named at the end, or NULL */
    void (*init)(void *self); /* its fields' records' Initialize operators, when made; NULL none */
    const NPMessage *msg; /* its message methods, no code or slot at the end, or NULL */
};

/* TObject.Dispatch (DispatchStr with str): the message method for *msg called, 0 when there is none */
int32_t np_dispatch(void *self, void *msg, int32_t str);

/* TObject's MethodAddress, MethodName, FieldAddress: the class's or an ancestor's published
   method by name, a method's name by its code, an object's published field by name */
void *np_methodaddress(const NPClass *c, GxStr name);
GxStr np_methodname(const NPClass *c, void *code);
/* the class's own published method at the index (0 ...), NULL after the last */
GxStr np_methodat(const NPClass *c, int32_t index, void **code);
void *np_fieldaddress(void *obj, GxStr name);

/* An object of a class starts with its class's table */
typedef struct npobj_s
{
    const NPClass *_class;
} NPObj;

/* A method as a value (procedure of object): its code, its object */
typedef struct npmethod_s
{
    void *code;
    void *data;
} NPMethod;

/*---------------------------------------------------------------------------*/
/* Threads (npthread.c): System's BeginThread ..., critical sections (TRTLCriticalSection's 64
   bytes), events, interlocked operations, Classes' Synchronize queue */

/* (System's MainThreadID: a TThreadID, gxPascal's PtrUInt -- uint32_t or uint64_t, as its C has it; WebAssembly's
   uintptr_t is an unsigned long, A11) */
#if UINTPTR_MAX > 0xFFFFFFFFu
typedef uint64_t np_uptr;
typedef int64_t np_iptr;
#else
typedef uint32_t np_uptr;
typedef int32_t np_iptr;
#endif
extern np_uptr np_main_thread_id;
extern int32_t np_ismultithread;
void np_thread_init(void);
np_uptr np_thread_begin(void *func, void *param, np_uptr stack, int32_t suspended, void *id);
void np_thread_resume(np_uptr h);
int32_t np_thread_wait(np_uptr h, int32_t timeout);
np_iptr np_thread_result(np_uptr h);
void np_thread_close(np_uptr h);
void np_thread_detach(np_uptr h);
NP_NORETURN void np_thread_end(np_iptr code);
void np_thread_yield(void);

/* How many threads run at the same time here (1 where there are no threads) */
int32_t np_cpus(void);

/* Delphi's TMonitor, any object a lock: enter (timeout ms, < 0 no end: 1 when entered), exit (0: not its owner), wait
   until pulsed (1; 0 when the time is out) */
int32_t np_mon_enter(void *obj, int32_t timeout);
int32_t np_mon_exit(void *obj);
int32_t np_mon_wait(void *obj, int32_t timeout);
int32_t np_mon_pulse(void *obj, int32_t all);
np_uptr np_thread_current_id(void);
int32_t np_thread_ismain(void);
void np_cs_init(void *cs);
void np_cs_done(void *cs);
void np_cs_enter(void *cs);
void np_cs_leave(void *cs);
int32_t np_cs_tryenter(void *cs);
void *np_event_create(int32_t manual, int32_t initial);
void np_event_destroy(void *ev);
void np_event_set(void *ev);
void np_event_reset(void *ev);
int32_t np_event_wait(void *ev, int32_t timeout);
int32_t np_ilinc(int32_t *t);
int32_t np_ildec(int32_t *t);
int32_t np_ilxchg(int32_t *t, int32_t v);
int32_t np_iladd(int32_t *t, int32_t v);
int32_t np_ilcmpxchg(int32_t *t, int32_t v, int32_t comparand);
int64_t np_ilinc64(int64_t *t);
int64_t np_ildec64(int64_t *t);
int64_t np_ilxchg64(int64_t *t, int64_t v);
int64_t np_iladd64(int64_t *t, int64_t v);
int64_t np_ilcmpxchg64(int64_t *t, int64_t v, int64_t comparand);
void *np_ilxchgp(void **t, void *v);
void *np_ilcmpxchgp(void **t, void *v, void *comparand);
void np_sync(NPMethod m, int32_t wait);
void np_sync_p(void *m, int32_t wait);
int32_t np_sync_check(int32_t timeout);
void np_sync_wakehook(void (*hook)(void));

static inline int np_meq(NPMethod a, NPMethod b)
{
    return a.code == b.code && a.data == b.data;
}

void *np_newobj(const NPClass *c);
/* The fields released, the memory freed (after the destructors ran) */
void np_freeobj(void *o);
int np_is(void *o, const NPClass *c);
/* x as T: run-time error 219 when it is not */
void *np_as(void *o, const NPClass *c);
int np_inherits(const NPClass *c, const NPClass *base);
GxStr np_classname(const NPClass *c);
/* An abstract method's place in the table: run-time error 211 */
NP_NORETURN void np_abstract(void);
int32_t np_fe_mode(int32_t mode);

/*---------------------------------------------------------------------------*/
/* Interfaces: an object and its class's method table for the interface (slots 0 and 1 are _AddRef and _Release) */

typedef struct npintfinfo_s NPIntfInfo;
struct npintfinfo_s
{
    const char *name;
    const NPIntfInfo *parent;
    const char *guid;           /* '{...}', NULL when it has none */
};

/* A class table's interfaces: each with the class's table for it; the list ends with NULL */
typedef struct npintfentry_s
{
    const NPIntfInfo *info;
    void *const *t;
} NPIntfEntry;

typedef struct npintf_s
{
    void *obj;
    void *const *t;
} NPIntf;

extern const NPElOps np_ops_i;

/* The object's class's table for the interface, or {NULL} (no reference added) */
NPIntf np_getintf(void *obj, const NPIntfInfo *info);
/* x as IFoo: run-time error 228 when the class does not implement it */
NPIntf np_getintf_x(void *obj, const NPIntfInfo *info);
/* Supports(obj, IFoo, I): out gets a reference of its own */
int np_supports(void *obj, const NPIntfInfo *info, NPIntf *out);
/* TObject.GetInterface: the interface with this TGUID (out, an interface variable or NULL, gets a reference) */
int32_t np_getinterface(void *obj, void *guid, void *out);
/* Pointer(I) and IFoo(P): a pointer that stands for the interface, the same one each time; nothing counted */
void *np_i2ptr(NPIntf i);
static inline NPIntf np_ptr2i(const void *p)
{
    NPIntf r = {NULL, NULL};
    return p != NULL ? *(const NPIntf *)p : r;
}

static inline void np_iaddref(NPIntf i)
{
    if (i.obj != NULL)
        ((int32_t(*)(void *))i.t[0])(i.obj);
}

static inline void np_ifree(NPIntf *p)
{
    NPIntf i = *p;
    p->obj = NULL;
    p->t = NULL;
    if (i.obj != NULL)
        ((int32_t(*)(void *))i.t[1])(i.obj);
}

static inline void np_iassign(NPIntf *d, NPIntf s)
{
    np_iaddref(s);
    np_ifree(d);
    *d = s;
}

static inline NPIntf np_itmp(NPIntf *t, NPIntf v)
{
    np_ifree(t);
    *t = v;
    return v;
}

void np_ifini(void *p);

/*---------------------------------------------------------------------------*/
/* Anonymous methods (npclos.c): closures and the frames they keep */

/* A routine's frame on the heap (it makes anonymous methods): counted, its fini releases what it holds */
typedef struct nphframe_s
{
    int32_t refs;
    void (*fini)(void *);
} NPHFrame;

void *np_hframe_new(size_t size, void (*fini)(void *));
void *np_hframe_ref(void *f);
void np_hframe_release(void *f);
void np_hframe_slot(void *pp);

/* A "reference to" value's object: its frame or its object, for its table's Invoke */
typedef struct npclosure_s
{
    int32_t refs;
    void *frame;
    void *obj;
} NPClosure;

/* The generics' default hash (DefaultHash): FNV-1a of the bytes, of a string's text */
int32_t np_hash_bytes(const void *p, size_t n);
int32_t np_hash_str(GxStr s);

int32_t np_cl_addref(void *c);
int32_t np_cl_release(void *c);
NPIntf np_cl_make(void *frame, void *const *table, void *obj);

/*---------------------------------------------------------------------------*/
/* Exceptions */

/*
 * Frames, one chain: a cleanup frame lists what a routine releases when an
 * exception passes through it (no setjmp); a handler frame is a try's.
 */
typedef struct npslot_s
{
    void *addr;
    void (*fini)(void *addr);
} NPSlot;

typedef struct npframe_s NPFrame;
struct npframe_s
{
    NPFrame *prev;
    int32_t kind; /* 0 cleanup, 1 handler */
    int32_t n;
    NPSlot *slots;
};

typedef struct nphandler_s
{
    NPFrame f;
    jmp_buf jb;
} NPHandler;

extern _Thread_local NPFrame *np_top;

static inline void np_cleanup_push(NPFrame *f, NPSlot *slots, int32_t n)
{
    f->prev = np_top;
    f->kind = 0;
    f->n = n;
    f->slots = slots;
    np_top = f;
}

static inline void np_cleanup_pop(NPFrame *f)
{
    np_top = f->prev;
}

static inline void np_push_handler(NPFrame *f)
{
    f->prev = np_top;
    f->kind = 1;
    f->n = 0;
    f->slots = NULL;
    np_top = f;
}

/* if (np_try(&h) == 0) { the try's body; np_untry(&h.f); } else { an exception } */
#define np_try(h) (np_push_handler(&(h)->f), setjmp((h)->jb))

static inline void np_untry(NPFrame *f)
{
    np_top = f->prev;
}

/* Raises the exception (an object of a class): the cleanup frames up to the next try release theirs */
NP_NORETURN void np_raise(void *exc);
/* raise E [at Address]: ExceptAddr gives the address, without one the raise's own */
NP_NORETURN void np_raise_at(void *exc, void *addr);
void *np_exc_addr(void);
/* In a handler: the exception being handled */
void *np_exc_take(void);
/* After a handler: the exception's destructor */
void np_exc_free(void *exc);
/* System's ExceptObject (the exception a handler has, NULL outside), AcquireExceptionObject (it,
   not freed as the handler ends), ReleaseExceptionObject (freed again) */
void *np_exc_object(void);
void *np_exc_acquire(void);
void np_exc_release(void);
/* A handler's cleanup slot: frees the exception when another one leaves the handler */
void np_exc_slot(void *p);
/* A constructor's cleanup slot: an exception in it destroys the half-made object */
void np_ctor_cleanup(void *p);

/*---------------------------------------------------------------------------*/
/* array of const: TVarRec (Delphi's vt numbers; values in place, not behind pointers) */

typedef struct npvarrec_s
{
    int32_t VType;
    int32_t pad_;
    union
    {
        int32_t VInteger;
        uint8_t VBoolean;
        uint8_t VChar;
        double VExtended;
        const uint8_t *VString;
        void *VPointer;
        uint8_t *VPChar;
        void *VObject;
        const void *VClass;
        uint16_t VWideChar;
        const void *VAnsiString; /* the characters (np_s2ptr) */
        void *VInterface;
        int64_t VInt64;
        int64_t VQWord;
        double VCurrency;
        void *VVariant;
        void *VPWideChar;
        void *VWideString;
        void *VUnicodeString;
    };
} NPVarRec;

static inline NPVarRec np_vr_(int32_t t)
{
    NPVarRec r;
    memset(&r, 0, sizeof(r));
    r.VType = t;
    return r;
}
static inline NPVarRec np_vr_int(int32_t v) { NPVarRec r = np_vr_(0); r.VInteger = v; return r; }
static inline NPVarRec np_vr_bool(uint8_t v) { NPVarRec r = np_vr_(1); r.VBoolean = v; return r; }
static inline NPVarRec np_vr_char(uint8_t v) { NPVarRec r = np_vr_(2); r.VChar = v; return r; }
static inline NPVarRec np_vr_ext(double v) { NPVarRec r = np_vr_(3); r.VExtended = v; return r; }
static inline NPVarRec np_vr_ss(const uint8_t *v) { NPVarRec r = np_vr_(4); r.VString = v; return r; }
static inline NPVarRec np_vr_ptr(void *v) { NPVarRec r = np_vr_(5); r.VPointer = v; return r; }
static inline NPVarRec np_vr_pchar(uint8_t *v) { NPVarRec r = np_vr_(6); r.VPChar = v; return r; }
static inline NPVarRec np_vr_obj(void *v) { NPVarRec r = np_vr_(7); r.VObject = v; return r; }
static inline NPVarRec np_vr_cls(const void *v) { NPVarRec r = np_vr_(8); r.VClass = v; return r; }
static inline NPVarRec np_vr_wchar(uint16_t v) { NPVarRec r = np_vr_(9); r.VWideChar = v; return r; }
static inline NPVarRec np_vr_str(GxStr v) { NPVarRec r = np_vr_(11); r.VAnsiString = np_s2ptr(v); return r; }
static inline NPVarRec np_vr_intf(void *v) { NPVarRec r = np_vr_(14); r.VInterface = v; return r; }
static inline NPVarRec np_vr_var(void *v) { NPVarRec r = np_vr_(13); r.VVariant = v; return r; }
static inline NPVarRec np_vr_i64(int64_t v) { NPVarRec r = np_vr_(16); r.VInt64 = v; return r; }

/*---------------------------------------------------------------------------*/
/* SysUtils' C part (npsys.c) */

/*
 * Errors as exceptions: SysUtils gives a function that makes the exception for an
 * error (Turbo Pascal's run-time error numbers, and 1000 EConvertError, 1001
 * EListError, 1002 EStreamError, 1003 EFOpenError, 1004 EFCreateError) and its
 * message. Without SysUtils an error ends the program.
 */
void np_set_exchook(void *hook);
int32_t np_utcoffset(void); /* GetLocalTimeOffset: UTC minus the local time, in minutes */
NP_NORETURN void np_throw(int32_t code, GxStr msg);
NP_NORETURN void np_throwc(int32_t code, const char *msg);

GxStr np_format(GxStr fmt, NPVarRec *args, intptr_t args__high);
/* %s of a Variant: the Variants unit's function for its string (set when that unit starts) */
void np_setvarstr(void *f);
/* FloatToStr: 15 digits, the locale's decimal separator */
GxStr np_floattostr(double v);
/* FloatToStrF's ffGeneral, ffFixed, ffExponent, ffNumber */
GxStr np_floattostrf(double v, int32_t fmt, int32_t precision, int32_t digits);
GxStr np_formatfloat(GxStr fmt, double v);
GxStr np_formatdatetime(GxStr fmt, double d);
int np_trystrtoint64(GxStr s, int64_t *v);
int np_trystrtofloat(GxStr s, double *v);
GxStr np_inttohex(int64_t v, int32_t digits);
GxStr np_trim(GxStr s, int32_t how);
int32_t np_comparetext(GxStr a, GxStr b);
GxStr np_stringreplace(GxStr s, GxStr from, GxStr to, int32_t all, int32_t ignorecase);
/* The locale's: 0 decimal separator, 1 thousands separator */
uint8_t np_locchar(int32_t which);
void np_formatsettings(void *fs, uint8_t *dec, uint8_t *thou);
void *np_usesettings(void *fs);
GxStr np_shortdateformat(void);
int np_fileexists(GxStr name, int32_t dir);
int np_deletefile(GxStr name);
int np_renamefile(GxStr from, GxStr to);
int np_createdir(GxStr name);
int np_removedir(GxStr name);
GxStr np_getcurrentdir(void);
GxStr np_getenv(GxStr name);
/* the environment's strings, NAME=value, from 1 */
int32_t np_envcount(void);
GxStr np_envstr(int32_t index);
void np_sleep(int32_t ms);
int64_t np_tickcount(void);
GxStr np_syserrormessage(int32_t code);

/*---------------------------------------------------------------------------*/
/* Str and Val */

GxStr np_str_int(int64_t v, int32_t w);
GxStr np_str_uint(uint64_t v, int32_t w);
GxStr np_str_real(double v, int32_t w, int32_t d, int32_t style);
void np_val_int(GxStr s, int64_t *v, int32_t *code);
void np_val_real(GxStr s, double *v, int32_t *code);

#endif
