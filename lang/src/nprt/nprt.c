/*
 * AES-X
 * nprt: the program, memory, numbers, strings, dynamic arrays
 */

#include "nprt.h"
#include <stdlib.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#include <shellapi.h>
#endif

#if !defined(_WIN32)
static int i_argc = 0;
static char **i_argv = NULL;
#endif
/* Free Pascal's System.argc, argv (UTF-8, Windows' wide command line's too) */
int32_t np_argc = 0;
uint8_t **np_argv = NULL;
static void (*const *i_finis)(void) = NULL;
static int i_nfinis = 0;
static int i_ninited = 0;
static int i_halting = 0;

/*---------------------------------------------------------------------------*/

void np_init(int argc, char **argv)
{
    np_thread_init();
#if !defined(_WIN32)
    i_argc = argc;
    i_argv = argv;
    np_argc = argc;
    np_argv = (uint8_t **)argv;
#else
    {
        int n = 0, i;
        LPWSTR *w = CommandLineToArgvW(GetCommandLineW(), &n);
        np_argv = calloc((size_t)(n > 0 ? n : 0) + 1, sizeof(uint8_t *));
        for (i = 0; w != NULL && np_argv != NULL && i < n; i++)
        {
            int len = WideCharToMultiByte(CP_UTF8, 0, w[i], -1, NULL, 0, NULL, NULL);
            np_argv[i] = malloc(len > 0 ? (size_t)len : 1);
            if (np_argv[i] != NULL)
            {
                np_argv[i][0] = 0;
                WideCharToMultiByte(CP_UTF8, 0, w[i], -1, (char *)np_argv[i], len, NULL, NULL);
            }
        }
        np_argc = np_argv != NULL ? n : 0;
        if (w != NULL)
            LocalFree(w);
        (void)argc;
        (void)argv;
    }
#endif
    gx_init(argc, argv);
    np_input.f = stdin;
    np_input.mode = 1;
    np_input.std = 1;
    np_input.peek = -1;
    np_output.f = stdout;
    np_output.mode = 2;
    np_output.std = 1;
    np_output.peek = -1;
    np_errout.f = stderr;
    np_errout.mode = 2;
    np_errout.std = 1;
    np_errout.peek = -1;
}

/*---------------------------------------------------------------------------*/

void np_finis(void (*const *finis)(void), int count)
{
    i_finis = finis;
    i_nfinis = count;
}

/*---------------------------------------------------------------------------*/

void np_inited(void)
{
    if (i_ninited < i_nfinis)
        i_ninited++;
}

/*---------------------------------------------------------------------------*/

static void (*i_exitprocs)(void) = NULL;

void np_exitprocs(void (*run)(void))
{
    i_exitprocs = run;
}

/*---------------------------------------------------------------------------*/

/* System's ExitCode, ErrorAddr and ErrorCode (npmain.c hands them over) */
static int32_t *i_exitcode;
static void **i_erroraddr;
static uint16_t *i_errorcode;

void np_exitvars(int32_t *exitcode, void **erroraddr, uint16_t *errorcode)
{
    i_exitcode = exitcode;
    i_erroraddr = erroraddr;
    i_errorcode = errorcode;
}

/* ExitCode set, the exit procedures and finalizations run (they may change it), then the end
   with ExitCode, as Turbo Pascal's and Free Pascal's */
static int32_t i_finish(int32_t code)
{
    if (!i_halting)
    {
        i_halting = 1;
        if (i_exitcode != NULL)
            *i_exitcode = code;
        /* Turbo Pascal's exit procedures (ExitProc), then the units' finalizations */
        if (i_exitprocs != NULL)
            i_exitprocs();
        /* the units' finalizations, the last initialized first */
        while (i_ninited > 0)
        {
            i_ninited--;
            i_finis[i_ninited]();
        }
        if (i_exitcode != NULL)
            code = *i_exitcode;
    }
    return code;
}

void np_halt(int32_t code)
{
    code = i_finish(code);
    fflush(stdout);
    gx_finish();
    exit(code);
}

void np_error_halt(int32_t code, const char *msg)
{
    int32_t ec = code < 256 ? code : 217;
    int shown = 1;
    fflush(stdout);
    if (!i_halting)
    {
        /* ErrorAddr set: the message after the exit procedures, unless one takes it back
           (Free Pascal's test units do: ErrorAddr := nil) */
        if (i_errorcode != NULL)
            *i_errorcode = (uint16_t)code;
        if (i_erroraddr != NULL)
            *i_erroraddr = (void *)&np_error_halt;
        ec = i_finish(ec);
        shown = i_erroraddr == NULL || *i_erroraddr != NULL;
    }
    fflush(stdout);
    if (shown)
    {
        if (msg != NULL)
            fprintf(stderr, "Runtime error %d: %s\n", (int)code, msg);
        else
            fprintf(stderr, "Runtime error %d\n", (int)code);
        fflush(stderr);
    }
    gx_finish();
    exit(ec);
}

/*---------------------------------------------------------------------------*/

void np_runerror(int32_t code)
{
    /* with SysUtils, an exception (EDivByZero, EInOutError ...) */
    np_throw(code, NULL);
}

/*---------------------------------------------------------------------------*/

int32_t np_paramcount(void)
{
#if defined(_WIN32)
    int n = 0;
    LPWSTR *w = CommandLineToArgvW(GetCommandLineW(), &n);
    if (w != NULL)
        LocalFree(w);
    return n > 0 ? n - 1 : 0;
#else
    return i_argc > 0 ? i_argc - 1 : 0;
#endif
}

/*---------------------------------------------------------------------------*/

GxStr np_paramstr(int32_t i)
{
#if defined(_WIN32)
    int n = 0;
    GxStr s = NULL;
    LPWSTR *w = CommandLineToArgvW(GetCommandLineW(), &n);
    if (w != NULL)
    {
        if (i == 0)
        {
            wchar_t path[MAX_PATH * 4];
            DWORD len = GetModuleFileNameW(NULL, path, MAX_PATH * 4);
            int bytes = WideCharToMultiByte(CP_UTF8, 0, path, (int)len, NULL, 0, NULL, NULL);
            char *u = malloc((size_t)bytes + 1);
            WideCharToMultiByte(CP_UTF8, 0, path, (int)len, u, bytes, NULL, NULL);
            s = gx_snew(u, bytes);
            free(u);
        }
        else if (i > 0 && i < n)
        {
            int bytes = WideCharToMultiByte(CP_UTF8, 0, w[i], -1, NULL, 0, NULL, NULL);
            char *u = malloc((size_t)bytes);
            WideCharToMultiByte(CP_UTF8, 0, w[i], -1, u, bytes, NULL, NULL);
            s = gx_snew(u, bytes - 1);
            free(u);
        }
        LocalFree(w);
    }
    return s;
#else
    if (i < 0 || i >= i_argc)
        return NULL;
    return gx_snew(i_argv[i], (int32_t)strlen(i_argv[i]));
#endif
}

/*---------------------------------------------------------------------------*/

/*
 * Random over RandSeed (System's, np_randseed), so a program that sets it gets the numbers
 * Delphi's or Free Pascal's gives: Delphi's linear congruential generator (np_random), and in
 * Free Pascal's modes Free Pascal's Mersenne twister seeded from RandSeed (np_frandom: its
 * algorithm as Free Pascal's system.inc describes it, written anew). Randomize sets RandSeed
 * from the clock (in a test, NPCON_TEST set, not: the same numbers each run).
 */
int32_t np_randseed;

void np_randomize(void)
{
    if (getenv("NPCON_TEST") != NULL)
    {
        np_randseed = 0x2545F491;
        return;
    }
    np_randseed = (int32_t)((uint32_t)time(NULL) * 2654435761u + (uint32_t)clock());
}

static uint32_t i_lcg(void)
{
    np_randseed = (int32_t)((uint32_t)np_randseed * 0x08088405u + 1u);
    return (uint32_t)np_randseed;
}

double np_random_real(void)
{
    return (double)i_lcg() * (1.0 / 4294967296.0);
}

int64_t np_random(int64_t range)
{
    if (range <= 0)
        return 0;
    if (range <= 0xFFFFFFFFLL)
        return (int64_t)(((uint64_t)i_lcg() * (uint64_t)range) >> 32);
    {
        uint64_t lo = i_lcg(), hi = i_lcg();
        return (int64_t)(((hi << 32) | lo) % (uint64_t)range);
    }
}

#define MT_N 624
#define MT_M 397
static uint32_t i_mt[MT_N];
static uint32_t i_mtindex = MT_N + 1;
static int32_t i_mtold;

static uint32_t i_mttwist(uint32_t u, uint32_t v)
{
    uint32_t mix = (u & 0x80000000u) | (v & 0x7FFFFFFFu);
    return (mix >> 1) ^ ((uint32_t)(-(int32_t)(v & 1)) & 0x9908B0DFu);
}

static uint32_t i_mtnext(void)
{
    uint32_t i = i_mtindex, r;
    i_mtindex++;
    if (np_randseed != i_mtold || i >= MT_N + 1)
    {
        uint32_t k;
        i_mt[0] = (uint32_t)np_randseed;
        for (k = 1; k < MT_N; k++)
            i_mt[k] = 1812433253u * (i_mt[k - 1] ^ (i_mt[k - 1] >> 30)) + k;
        /* a seed set again later (to the same value) starts the same numbers again */
        np_randseed = ~np_randseed;
        i_mtold = np_randseed;
        i = MT_N;
    }
    if (i == MT_N)
    {
        uint32_t k;
        for (k = 0; k < MT_N - MT_M; k++)
            i_mt[k] = i_mt[k + MT_M] ^ i_mttwist(i_mt[k], i_mt[k + 1]);
        for (k = MT_N - MT_M; k < MT_N - 1; k++)
            i_mt[k] = i_mt[k + MT_M - MT_N] ^ i_mttwist(i_mt[k], i_mt[k + 1]);
        i_mt[MT_N - 1] = i_mt[MT_M - 1] ^ i_mttwist(i_mt[MT_N - 1], i_mt[0]);
        i = 0;
        i_mtindex = 1;
    }
    r = i_mt[i];
    r ^= r >> 11;
    r ^= (r << 7) & 0x9D2C5680u;
    r ^= (r << 15) & 0xEFC60000u;
    r ^= r >> 18;
    return r;
}

int32_t np_frandom(int32_t range)
{
    int64_t l = range < 0 ? (int64_t)range + 1 : range;
    uint64_t p = (uint64_t)((int64_t)i_mtnext() * l);
    return (int32_t)(uint32_t)(p >> 32);
}

int64_t np_frandom64(int64_t range)
{
    uint64_t v = i_mtnext();
    v |= ((uint64_t)i_mtnext() << 32) & 0x7FFFFFFFFFFFFFFFull;
    return range != 0 ? (int64_t)v % range : 0;
}

double np_frandom_real(void)
{
    return (double)i_mtnext() * (1.0 / 4294967296.0);
}

/*---------------------------------------------------------------------------*/

void *np_new(size_t size)
{
    /* an Atari Pascal's program: below 4 GB (nplowmem.c) */
    void *p = np_lowheap_on ? np_low_alloc(size ? size : 1) : calloc(1, size ? size : 1);
    if (p == NULL)
        np_runerror(203);
    return p;
}

/*---------------------------------------------------------------------------*/

void np_dispose(void *p)
{
    if (np_is_low(p))
        np_low_free(p);
    else
        free(p);
}

/*---------------------------------------------------------------------------*/

int64_t np_trunc(double x)
{
    return (int64_t)x;
}

/*---------------------------------------------------------------------------*/

int64_t np_round(double x)
{
    return (int64_t)nearbyint(x);
}

/*---------------------------------------------------------------------------*/
/* AnsiStrings */

/* A string only this variable holds, len bytes long (kept bytes copied) */
static void i_unique(GxStr *s, int32_t len)
{
    GxStr old = *s;
    GxStr n;
    int32_t keep;
    if (len <= 0)
    {
        gx_sfree(s);
        return;
    }
    if (old != NULL && old->ref == 1 && old->len == len)
        return;
    n = gx_snew(NULL, len);
    keep = old != NULL ? (old->len < len ? old->len : len) : 0;
    if (old != NULL)
        n->cp = old->cp;
    if (keep > 0)
        memcpy((char *)n->s, old->s, (size_t)keep);
    memset((char *)n->s + keep, 0, (size_t)(len - keep));
    gx_sfree(s);
    *s = n;
}

/*---------------------------------------------------------------------------*/

/* After writing bytes: the character count isn't known (gx_len counts when it is asked) */
static void i_recount(GxStr s)
{
    if (s != NULL)
        s->nch = -1;
}

/*---------------------------------------------------------------------------*/

uint8_t np_schar(GxStr s, int32_t i)
{
    if (s == NULL || i < 1 || i > s->len)
        return 0;
    return (uint8_t)s->s[i - 1];
}

/*---------------------------------------------------------------------------*/

uint8_t *np_saddr(GxStr *s, int32_t i)
{
    static uint8_t none = 0;
    if (*s == NULL || i < 1 || i > (*s)->len)
        return &none;
    i_unique(s, (*s)->len);
    i_recount(*s);                      /* (its bytes may be written through the address: Read(S[1]), Move) */
    return (uint8_t *)(*s)->s + i - 1;
}

/*---------------------------------------------------------------------------*/

/* UniqueString: s's text its own, not another string's too */
void np_suniquestr(GxStr *s)
{
    if (*s != NULL)
        i_unique(s, (*s)->len);
}

/*---------------------------------------------------------------------------*/

void np_ssetchar(GxStr *s, int32_t i, uint8_t c)
{
    if (*s == NULL || i < 1 || i > (*s)->len)
        return;
    /* the character count as it was (a copy i_unique makes has the same bytes, not their count), less the old byte's,
     * plus the new one's (a byte that isn't a UTF-8 continuation byte starts a character): no count from the start
     * each time, so S[I] := c in a loop stays linear */
    int32_t nch = (*s)->nch;
    i_unique(s, (*s)->len);
    uint8_t old = (uint8_t)(*s)->s[i - 1];
    ((char *)(*s)->s)[i - 1] = (char)c;
    (*s)->nch = nch < 0 ? -1 : nch + ((c & 0xC0) != 0x80) - ((old & 0xC0) != 0x80);
}

/*---------------------------------------------------------------------------*/

int np_scmp(GxStr a, GxStr b)
{
    int32_t la = np_slen(a), lb = np_slen(b);
    int c = memcmp(la ? a->s : "", lb ? b->s : "", (size_t)(la < lb ? la : lb));
    if (c != 0)
        return c;
    return la < lb ? -1 : la > lb ? 1 : 0;
}

/*---------------------------------------------------------------------------*/

GxStr np_char2s(uint8_t c)
{
    char b = (char)c;
    return gx_snew(&b, 1);
}

/*---------------------------------------------------------------------------*/

GxStr np_ss2s(const uint8_t *ss)
{
    return gx_snew((const char *)ss + 1, ss[0]);
}

/*---------------------------------------------------------------------------*/

/* the C library's own literals, whose characters aren't after their gxstr_t */
static struct
{
    const void *p;
    GxStr s;
} i_ptrlits[64];

GxStr np_ptr2s(const void *p)
{
    GxStr s = (GxStr)p - 1;
    int i;
    if (p == NULL)
        return NULL;
    if (s->s == (const char *)p)
        return s;
    i = (int)(((uintptr_t)p >> 2) % 64);
    if (i_ptrlits[i].p != p || strcmp(i_ptrlits[i].s->s, p) != 0)
    {
        i_ptrlits[i].s = gx_snew(p, (int32_t)strlen(p)); /* (whoever still uses the one before keeps it) */
        i_ptrlits[i].p = p;
    }
    return i_ptrlits[i].s;
}

void np_ptrsets(void **p, GxStr s, int owned)
{
    GxStr old = np_ptr2s(*p), n = s;
    if (s != NULL && (s->s != (const char *)(s + 1) || s->len == 0))
    {
        n = s->len != 0 ? gx_snew(s->s, s->len) : NULL;
        if (owned)
            gx_sfree(&s);
    }
    else if (!owned)
        n = gx_sref(s);
    *p = n != NULL ? (void *)n->s : NULL;
    gx_sfree(&old);
}

/*---------------------------------------------------------------------------*/

GxStr np_pchar2s(const uint8_t *p)
{
    if (p == NULL)
        return NULL;
    return gx_snew((const char *)p, (int32_t)strlen((const char *)p));
}

/*---------------------------------------------------------------------------*/

GxStr np_carr2s(const uint8_t *a, int32_t n)
{
    int32_t len = 0;
    while (len < n && a[len] != 0)
        len++;
    return gx_snew((const char *)a, len);
}

/* A string into a zero-based array of Char (Free Pascal): its characters (n at most), then #0s */
void np_chars_pc(uint8_t *d, int64_t n, const uint8_t *p)
{
    int64_t i = 0;
    for (; i < n && p != NULL && p[i] != 0; i++)
        d[i] = p[i];
    for (; i < n; i++)
        d[i] = 0;
}

void np_chars_ss(uint8_t *d, int64_t n, const uint8_t *s)
{
    int64_t len = s[0] < n ? s[0] : n;
    memcpy(d, s + 1, (size_t)len);
    memset(d + len, 0, (size_t)(n - len));
}

void np_chars_ch(uint8_t *d, int64_t n, uint8_t c)
{
    memset(d, 0, (size_t)n);
    if (n > 0)
        d[0] = c;
}

/*---------------------------------------------------------------------------*/

GxStr np_scopy(GxStr s, int32_t i, int32_t n)
{
    int32_t len = np_slen(s);
    if (i < 1)
        i = 1;
    if (i > len || n <= 0)
        return NULL;
    if (n > len - i + 1)
        n = len - i + 1;
    if (i == 1 && n == len)
        return gx_sref(s);
    {
        GxStr r = gx_snew(s->s + i - 1, n);
        r->cp = s->cp;
        return r;
    }
}

/*---------------------------------------------------------------------------*/

int32_t np_spos(GxStr sub, GxStr s, int32_t start)
{
    int32_t ls = np_slen(s), lsub = np_slen(sub), i;
    if (lsub == 0 || start < 1)
        return 0;
    for (i = start - 1; i + lsub <= ls; i++)
    {
        if (memcmp(s->s + i, sub->s, (size_t)lsub) == 0)
            return i + 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

void np_sdelete(GxStr *s, int32_t i, int32_t n)
{
    int32_t len = np_slen(*s);
    GxStr r;
    if (i < 1 || i > len || n <= 0)
        return;
    if (n > len - i + 1)
        n = len - i + 1;
    r = gx_snew(NULL, len - n);
    if (r != NULL)
    {
        r->cp = (*s)->cp;
        memcpy((char *)r->s, (*s)->s, (size_t)(i - 1));
        memcpy((char *)r->s + i - 1, (*s)->s + i - 1 + n, (size_t)(len - i + 1 - n));
        i_recount(r);
    }
    gx_sfree(s);
    *s = r;
}

/*---------------------------------------------------------------------------*/

void np_sinsert(GxStr src, GxStr *s, int32_t i)
{
    int32_t len = np_slen(*s), ls = np_slen(src);
    GxStr r;
    if (ls == 0)
        return;
    if (i < 1)
        i = 1;
    if (i > len + 1)
        i = len + 1;
    r = gx_snew(NULL, len + ls);
    r->cp = *s != NULL ? (*s)->cp : src->cp;
    if (i > 1)
        memcpy((char *)r->s, (*s)->s, (size_t)(i - 1));
    memcpy((char *)r->s + i - 1, src->s, (size_t)ls);
    if (len - i + 1 > 0)
        memcpy((char *)r->s + i - 1 + ls, (*s)->s + i - 1, (size_t)(len - i + 1));
    i_recount(r);
    gx_sfree(s);
    *s = r;
}

/*---------------------------------------------------------------------------*/

/* StringCodePage(S), SetCodePage(S, CodePage, Convert), a string in a code page (an assignment to
   AnsiString(CP)): its own reference */
int32_t np_scodepage(GxStr s)
{
    return gx_scodepage(s);
}

void np_ssetcodepage(GxStr *s, int32_t cp, int32_t convert)
{
    GxStr r;
    if (*s == NULL)
        return;
    if (convert)
        r = gx_sconvcp(*s, cp);
    else
    {
        r = gx_snew((*s)->s, (*s)->len);
        r->cp = cp == 65001 ? 0 : cp;
    }
    gx_sfree(s);
    *s = r;
}

GxStr np_sincp(GxStr s, int32_t cp)
{
    return gx_sconvcp(s, cp);
}

void np_ssetlength(GxStr *s, int64_t n)
{
    if (n > INT32_MAX - 64)
        np_runerror(203);
    if (n > 0 && *s != NULL && (*s)->ref == 1)
    {
        if ((*s)->len != (int32_t)n)
            gx_sresize(s, (int32_t)n);
    }
    else
        i_unique(s, (int32_t)n);
    i_recount(*s);
}

/*---------------------------------------------------------------------------*/

GxStr np_supper(GxStr s)
{
    int32_t i, len = np_slen(s);
    GxStr r;
    if (len == 0)
        return NULL;
    r = gx_snew(s->s, len);
    for (i = 0; i < len; i++)
        ((char *)r->s)[i] = (char)np_upcase((uint8_t)r->s[i]);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr np_slower(GxStr s)
{
    int32_t i, len = np_slen(s);
    GxStr r;
    if (len == 0)
        return NULL;
    r = gx_snew(s->s, len);
    for (i = 0; i < len; i++)
        ((char *)r->s)[i] = (char)np_lowcase((uint8_t)r->s[i]);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr np_stringofchar(uint8_t c, int32_t n)
{
    GxStr r;
    if (n <= 0)
        return NULL;
    r = gx_snew(NULL, n);
    memset((char *)r->s, c, (size_t)n);
    i_recount(r);
    return r;
}

/*---------------------------------------------------------------------------*/

void np_fini_s(void *p)
{
    gx_sfree((GxStr *)p);
}

static void i_ref_s(void *p)
{
    gx_sref(*(GxStr *)p);
}

const NPElOps np_ops_s = {np_fini_s, i_ref_s};

/*---------------------------------------------------------------------------*/
/* ShortStrings */

void np_ss_set(uint8_t *dst, int32_t max, const uint8_t *src)
{
    int32_t n = src[0];
    if (n > max)
        n = max;
    memmove(dst + 1, src + 1, (size_t)n);
    dst[0] = (uint8_t)n;
}

/*---------------------------------------------------------------------------*/

void np_ss_lit(uint8_t *dst, int32_t max, const char *bytes, int32_t len)
{
    if (len > max)
        len = max;
    memmove(dst + 1, bytes, (size_t)len);
    dst[0] = (uint8_t)len;
}

/*---------------------------------------------------------------------------*/

void np_ss_char(uint8_t *dst, int32_t max, uint8_t c)
{
    if (max < 1)
        return;
    dst[0] = 1;
    dst[1] = c;
}

/*---------------------------------------------------------------------------*/

void np_s2ss(uint8_t *dst, int32_t max, GxStr s)
{
    int32_t n = np_slen(s);
    if (n > max)
        n = max;
    if (n > 0)
        memmove(dst + 1, s->s, (size_t)n);
    dst[0] = (uint8_t)n;
}

/*---------------------------------------------------------------------------*/

void np_ss_cat(uint8_t *dst, int32_t max, const uint8_t *a, const uint8_t *b)
{
    uint8_t tmp[256];
    int32_t la = a[0], lb = b[0];
    if (la > max)
        la = max;
    if (la + lb > max)
        lb = max - la;
    memcpy(tmp + 1, a + 1, (size_t)la);
    memcpy(tmp + 1 + la, b + 1, (size_t)lb);
    tmp[0] = (uint8_t)(la + lb);
    memcpy(dst, tmp, (size_t)(la + lb + 1));
}

/*---------------------------------------------------------------------------*/

int np_ss_cmp(const uint8_t *a, const uint8_t *b)
{
    int32_t la = a[0], lb = b[0];
    int c = memcmp(a + 1, b + 1, (size_t)(la < lb ? la : lb));
    if (c != 0)
        return c;
    return la < lb ? -1 : la > lb ? 1 : 0;
}

/*---------------------------------------------------------------------------*/

void np_ss_copy(uint8_t *dst, const uint8_t *s, int32_t i, int32_t n)
{
    uint8_t tmp[256];
    int32_t len = s[0];
    if (i < 1)
        i = 1;
    if (i > len || n <= 0)
    {
        dst[0] = 0;
        return;
    }
    if (n > len - i + 1)
        n = len - i + 1;
    memcpy(tmp + 1, s + i, (size_t)n);
    tmp[0] = (uint8_t)n;
    memcpy(dst, tmp, (size_t)n + 1);
}

/*---------------------------------------------------------------------------*/

int32_t np_ss_pos(const uint8_t *sub, const uint8_t *s, int32_t start)
{
    int32_t ls = s[0], lsub = sub[0], i;
    if (lsub == 0 || start < 1)
        return 0;
    for (i = start - 1; i + lsub <= ls; i++)
    {
        if (memcmp(s + 1 + i, sub + 1, (size_t)lsub) == 0)
            return i + 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

void np_ss_delete(uint8_t *s, int32_t i, int32_t n)
{
    int32_t len = s[0];
    if (i < 1 || i > len || n <= 0)
        return;
    if (n > len - i + 1)
        n = len - i + 1;
    memmove(s + i, s + i + n, (size_t)(len - i + 1 - n));
    s[0] = (uint8_t)(len - n);
}

/*---------------------------------------------------------------------------*/

void np_ss_insert(const uint8_t *src, uint8_t *s, int32_t max, int32_t i)
{
    uint8_t tmp[512];
    int32_t len = s[0], ls = src[0], n;
    if (i < 1)
        i = 1;
    if (i > len + 1)
        i = len + 1;
    memcpy(tmp, s + 1, (size_t)(i - 1));
    memcpy(tmp + i - 1, src + 1, (size_t)ls);
    memcpy(tmp + i - 1 + ls, s + i, (size_t)(len - i + 1));
    n = len + ls;
    if (n > max)
        n = max;
    memcpy(s + 1, tmp, (size_t)n);
    s[0] = (uint8_t)n;
}

/*---------------------------------------------------------------------------*/

void np_ss_setlength(uint8_t *s, int32_t max, int64_t n)
{
    if (n < 0)
        n = 0;
    if (n > max)
        n = max;
    s[0] = (uint8_t)n;
}

/*---------------------------------------------------------------------------*/

void np_ss_ofchar(uint8_t *dst, int32_t max, uint8_t c, int32_t n)
{
    if (n < 0)
        n = 0;
    if (n > max)
        n = max;
    memset(dst + 1, c, (size_t)n);
    dst[0] = (uint8_t)n;
}

/*---------------------------------------------------------------------------*/

const char *np_ss_c(const uint8_t *s, char *buf)
{
    memcpy(buf, s + 1, s[0]);
    buf[s[0]] = '\0';
    return buf;
}

/*---------------------------------------------------------------------------*/
/* Dynamic arrays: a header, then the elements; the variable points at the elements */

typedef struct _dynhead_t DynHead;
struct _dynhead_t
{
    int64_t ref __attribute__((aligned(8)));    /* (A11: so i386's atomics are its own, not libatomic's calls) */
    int64_t len;
};

static DynHead *i_head(const void *a)
{
    return (DynHead *)((char *)a - sizeof(DynHead));
}

/*---------------------------------------------------------------------------*/

int64_t np_dlen(const void *a)
{
    return a != NULL ? i_head(a)->len : 0;
}

/*---------------------------------------------------------------------------*/

void *np_dref(void *a)
{
    if (a != NULL)
        __atomic_add_fetch(&i_head(a)->ref, 1, __ATOMIC_RELAXED);
    return a;
}

/*---------------------------------------------------------------------------*/

void np_dfree(void **a, size_t elsize, const NPElOps *ops)
{
    DynHead *h;
    if (*a == NULL)
        return;
    h = i_head(*a);
    if (__atomic_sub_fetch(&h->ref, 1, __ATOMIC_ACQ_REL) == 0)
    {
        if (ops != NULL)
        {
            int64_t i;
            for (i = 0; i < h->len; i++)
                ops->fini((char *)*a + (size_t)i * elsize);
        }
        free(h);
    }
    *a = NULL;
}

/*---------------------------------------------------------------------------*/

void np_dsetlength(void **a, int64_t n, size_t elsize, const NPElOps *ops)
{
    DynHead *h, *nh;
    int64_t old = np_dlen(*a), keep, i;
    if (n <= 0)
    {
        np_dfree(a, elsize, ops);
        return;
    }
    if (*a != NULL && i_head(*a)->ref == 1)
    {
        /* this variable's own: resized in place */
        h = i_head(*a);
        if (n < old && ops != NULL)
        {
            for (i = n; i < old; i++)
                ops->fini((char *)*a + (size_t)i * elsize);
        }
        nh = realloc(h, sizeof(DynHead) + (size_t)n * elsize);
        if (nh == NULL)
            np_runerror(203);
        if (n > old)
            memset((char *)(nh + 1) + (size_t)old * elsize, 0, (size_t)(n - old) * elsize);
        nh->len = n;
        *a = nh + 1;
        if (n > old && ops != NULL && ops->init != NULL)
        {
            for (i = old; i < n; i++)
                ops->init((char *)*a + (size_t)i * elsize);
        }
        return;
    }
    /* shared (or new): a copy of its own */
    nh = calloc(1, sizeof(DynHead) + (size_t)n * elsize);
    if (nh == NULL)
        np_runerror(203);
    nh->ref = 1;
    nh->len = n;
    keep = old < n ? old : n;
    if (keep > 0)
    {
        memcpy(nh + 1, *a, (size_t)keep * elsize);
        if (ops != NULL)
        {
            for (i = 0; i < keep; i++)
                ops->ref((char *)(nh + 1) + (size_t)i * elsize);
        }
    }
    np_dfree(a, elsize, ops);
    *a = nh + 1;
    if (n > keep && ops != NULL && ops->init != NULL)
    {
        for (i = keep; i < n; i++)
            ops->init((char *)*a + (size_t)i * elsize);
    }
}

/*---------------------------------------------------------------------------*/

void np_dassign(void **dst, void *src, size_t elsize, const NPElOps *ops)
{
    np_dref(src);
    np_dfree(dst, elsize, ops);
    *dst = src;
}

/*---------------------------------------------------------------------------*/

void *np_dcopy(void *a, int64_t from, int64_t count, size_t elsize, const NPElOps *ops)
{
    int64_t len = np_dlen(a), i;
    DynHead *nh;
    if (from < 0)
        from = 0;
    if (from > len)
        from = len;
    if (count > len - from)
        count = len - from;
    if (count <= 0)
        return NULL;
    nh = malloc(sizeof(DynHead) + (size_t)count * elsize);
    if (nh == NULL)
        np_runerror(203);
    nh->ref = 1;
    nh->len = count;
    memcpy(nh + 1, (char *)a + (size_t)from * elsize, (size_t)count * elsize);
    if (ops != NULL)
    {
        for (i = 0; i < count; i++)
            ops->ref((char *)(nh + 1) + (size_t)i * elsize);
    }
    return nh + 1;
}

/*---------------------------------------------------------------------------*/

/* three runs of elements, one after the other, as a new array */
static void *i_djoin(const void *a, int64_t na, const void *b, int64_t nb, const void *c, int64_t nc, size_t elsize, const NPElOps *ops)
{
    int64_t n = na + nb + nc, i;
    DynHead *nh;
    char *t;
    if (n <= 0)
        return NULL;
    nh = malloc(sizeof(DynHead) + (size_t)n * elsize);
    if (nh == NULL)
        np_runerror(203);
    nh->ref = 1;
    nh->len = n;
    t = (char *)(nh + 1);
    if (na > 0)
        memcpy(t, a, (size_t)na * elsize);
    if (nb > 0)
        memcpy(t + (size_t)na * elsize, b, (size_t)nb * elsize);
    if (nc > 0)
        memcpy(t + (size_t)(na + nb) * elsize, c, (size_t)nc * elsize);
    if (ops != NULL)
    {
        for (i = 0; i < n; i++)
            ops->ref(t + (size_t)i * elsize);
    }
    return t;
}

void *np_dmake(const void *el, int64_t high, size_t elsize, const NPElOps *ops)
{
    return i_djoin(el, high + 1, NULL, 0, NULL, 0, elsize, ops);
}

void *np_dconcat(void *a, void *b, size_t elsize, const NPElOps *ops)
{
    return i_djoin(a, np_dlen(a), b, np_dlen(b), NULL, 0, elsize, ops);
}

void np_dinsert(void *src, void **a, int64_t at, size_t elsize, const NPElOps *ops)
{
    int64_t n = np_dlen(*a);
    void *r;
    if (np_dlen(src) == 0)
        return;
    if (at < 0)
        at = 0;
    if (at > n)
        at = n;
    r = i_djoin(*a, at, src, np_dlen(src), (char *)*a + (size_t)at * elsize, n - at, elsize, ops);
    np_dfree(a, elsize, ops);
    *a = r;
}

void np_ddelete(void **a, int64_t at, int64_t count, size_t elsize, const NPElOps *ops)
{
    int64_t n = np_dlen(*a);
    void *r;
    if (at < 0 || at >= n || count <= 0)
        return;
    if (count > n - at)
        count = n - at;
    r = i_djoin(*a, at, (char *)*a + (size_t)(at + count) * elsize, n - at - count, NULL, 0, elsize, ops);
    np_dfree(a, elsize, ops);
    *a = r;
}

/*---------------------------------------------------------------------------*/

void *np_call_local0(void *local)
{
    NPLocal *l = (NPLocal *)local;
    return ((void *(*)(void *))l->code)(l->frame);
}

/*---------------------------------------------------------------------------*/

void *np_call_local1(void *local, void *param)
{
    NPLocal *l = (NPLocal *)local;
    return ((void *(*)(void *, void *))l->code)(l->frame, param);
}

/*---------------------------------------------------------------------------*/

void *np_call_ctor0(void *ctor, void *obj, void *vmt)
{
    void *o = obj != NULL ? obj : np_new(((const NPClass *)vmt)->size);
    if (((int (*)(void *, const NPClass *))ctor)(o, (const NPClass *)vmt))
        return o;
    if (obj == NULL)
        np_dispose(o);
    return NULL;
}

/*---------------------------------------------------------------------------*/

void *np_call_ctor1(void *ctor, void *obj, void *vmt, void *param)
{
    void *o = obj != NULL ? obj : np_new(((const NPClass *)vmt)->size);
    if (((int (*)(void *, const NPClass *, void *))ctor)(o, (const NPClass *)vmt, param))
        return o;
    if (obj == NULL)
        np_dispose(o);
    return NULL;
}

/*---------------------------------------------------------------------------*/

void np_fillword(void *dst, intptr_t count, uint16_t value)
{
    uint16_t *d = (uint16_t *)dst;
    intptr_t i;
    for (i = 0; i < count; i++)
        d[i] = value;
}

/*---------------------------------------------------------------------------*/

void np_filldword(void *dst, intptr_t count, uint32_t value)
{
    uint32_t *d = (uint32_t *)dst;
    intptr_t i;
    for (i = 0; i < count; i++)
        d[i] = value;
}

/*---------------------------------------------------------------------------*/

void np_reallocmem(void **p, intptr_t size)
{
    if (size <= 0)
    {
        np_dispose(*p);
        *p = NULL;
        return;
    }
    {
        void *q = np_lowheap_on || np_is_low(*p) ? np_low_realloc(*p, (size_t)size) : realloc(*p, (size_t)size);
        if (q == NULL)
            np_runerror(203);
        *p = q;
    }
}

/*---------------------------------------------------------------------------*/

void np_assert_failed(GxStr message)
{
    fflush(stdout);
    if (message != NULL && np_slen(message) > 0)
        fprintf(stderr, "Assertion failed: %.*s\n", (int)np_slen(message), message->s);
    np_runerror(227);
}

/*---------------------------------------------------------------------------*/
/* Math's rounding modes (rmNearest, rmDown, rmUp, rmTruncate) as fesetround wants them: the C library's
 * own FE_ values, which differ by system and CPU (x87's, ARM's FPSCR bits, FreeBSD's and NetBSD's small
 * numbers); Windows' C library MSVC's _RC_ ones.  -1: a mode the machine has not (WebAssembly: nearest only) */
#if !defined(_WIN32)
#include <fenv.h>
#endif

int32_t np_fe_mode(int32_t mode)
{
#if defined(_WIN32)
    return mode >= 0 && mode <= 3 ? mode * 0x100 : -1;
#else
    switch (mode)
    {
    case 0: return FE_TONEAREST;
#ifdef FE_DOWNWARD
    case 1: return FE_DOWNWARD;
#endif
#ifdef FE_UPWARD
    case 2: return FE_UPWARD;
#endif
#ifdef FE_TOWARDZERO
    case 3: return FE_TOWARDZERO;
#endif
    default: return -1;
    }
#endif
}
