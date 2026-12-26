/*
 * AES-X
 * gxrt: strings
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>
#include <wctype.h>
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__) && !defined(GX_ATARI)
#include <locale.h>
#endif

#if defined(_WIN32)
#include <windows.h>
#endif

/* Windows-1252 from 128 to 159, what Chr and Asc use (160 to 255 are Latin-1) */
static const uint16_t i_CP1252[32] = {
    0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
    0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};

/*---------------------------------------------------------------------------*/

/* Case of one character: Windows' tables; elsewhere the C library's in a UTF-8 locale of its own (A11: glibc's and the
 * BSDs' know only ASCII in the "C" locale, the program's until it sets one; musl's, GemX's and the web's, know all) */
static uint32_t i_case(uint32_t cp, int upper)
{
    if (cp >= 0x10000)
        return cp;
#if defined(_WIN32)
    if (upper)
        return (uint32_t)(uintptr_t)CharUpperW((LPWSTR)(uintptr_t)cp) & 0xFFFF;
    return (uint32_t)(uintptr_t)CharLowerW((LPWSTR)(uintptr_t)cp) & 0xFFFF;
#elif defined(__EMSCRIPTEN__) || defined(GX_ATARI)
    return upper ? (uint32_t)towupper((wint_t)cp) : (uint32_t)towlower((wint_t)cp);
#else
    static locale_t loc = (locale_t)0;
    static int tried = 0;
    if (!tried)
    {
        loc = newlocale(LC_CTYPE_MASK, "C.UTF-8", (locale_t)0);
        if (loc == (locale_t)0)
            loc = newlocale(LC_CTYPE_MASK, "en_US.UTF-8", (locale_t)0);
        tried = 1;
    }
    if (loc != (locale_t)0)
        return upper ? (uint32_t)towupper_l((wint_t)cp, loc) : (uint32_t)towlower_l((wint_t)cp, loc);
    return upper ? (uint32_t)towupper((wint_t)cp) : (uint32_t)towlower((wint_t)cp);
#endif
}

/*---------------------------------------------------------------------------*/

int32_t i_nchars(const char *s, int32_t len)
{
    int32_t i, n = 0;
    for (i = 0; i < len; ++i)
    {
        if (((unsigned char)s[i] & 0xC0) != 0x80)
            n++;
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* Byte offset of a character (0 based); past the end gives the length */
int32_t i_offset(GxStr s, int32_t index)
{
    int32_t i, n = 0;
    if (s == NULL || index <= 0)
        return 0;
    if (index >= gx_len(s))
        return s->len;
    if (gx_len(s) == s->len)
        return index;
    for (i = 0; i < s->len; ++i)
    {
        if (((unsigned char)s->s[i] & 0xC0) != 0x80)
        {
            if (n == index)
                return i;
            n++;
        }
    }
    return s->len;
}

/*---------------------------------------------------------------------------*/

int32_t i_decode(const char *s, uint32_t *cp)
{
    const unsigned char *u = (const unsigned char *)s;
    if (u[0] < 0x80)
    {
        *cp = u[0];
        return 1;
    }
    if ((u[0] & 0xE0) == 0xC0 && (u[1] & 0xC0) == 0x80)
    {
        *cp = ((uint32_t)(u[0] & 0x1F) << 6) | (u[1] & 0x3F);
        return 2;
    }
    if ((u[0] & 0xF0) == 0xE0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80)
    {
        *cp = ((uint32_t)(u[0] & 0x0F) << 12) | ((uint32_t)(u[1] & 0x3F) << 6) | (u[2] & 0x3F);
        return 3;
    }
    if ((u[0] & 0xF8) == 0xF0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80 && (u[3] & 0xC0) == 0x80)
    {
        *cp = ((uint32_t)(u[0] & 0x07) << 18) | ((uint32_t)(u[1] & 0x3F) << 12) | ((uint32_t)(u[2] & 0x3F) << 6) | (u[3] & 0x3F);
        return 4;
    }
    *cp = 0xFFFD;
    return 1;
}

/*---------------------------------------------------------------------------*/

int32_t i_encode(uint32_t cp, char *out)
{
    if (cp >= 0xD800 && cp <= 0xDFFF)
        cp = 0xFFFD;
    if (cp < 0x80)
    {
        out[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800)
    {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000)
    {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

/*---------------------------------------------------------------------------*/

GxStr gx_sref(GxStr s)
{
    if (s != NULL && s->ref >= 0)
        __atomic_add_fetch(&s->ref, 1, __ATOMIC_RELAXED);
    return s;
}

/*---------------------------------------------------------------------------*/

void gx_sfree(GxStr *s)
{
    GxStr str = *s;
    *s = NULL;
    if (str != NULL && str->ref > 0 && __atomic_sub_fetch(&str->ref, 1, __ATOMIC_ACQ_REL) == 0)
    {
        free(str);
        __atomic_sub_fetch(&i_live, 1, __ATOMIC_RELAXED);
    }
}

/*---------------------------------------------------------------------------*/

void gx_sset(GxStr *dst, GxStr src)
{
    GxStr old = *dst;
    *dst = gx_sref(src);
    gx_sfree(&old);
}

/*---------------------------------------------------------------------------*/

void gx_smove(GxStr *dst, GxStr *src)
{
    GxStr old = *dst;
    *dst = *src;
    *src = NULL;
    gx_sfree(&old);
}

/*---------------------------------------------------------------------------*/

/* The bytes allocated for a string of len: some 1/8 more than it needs at most, in steps, so that a string growing a
 * little at a time is moved only now and then (it is worked out from len alone: every string has this much) */
static size_t i_room(int32_t len)
{
    size_t n = sizeof(gxstr_t) + (size_t)len + 1, step = 16;
    while (step <= n / 16)
        step *= 2;
    return (n + step - 1) / step * step;
}

/*---------------------------------------------------------------------------*/

/* A string of len bytes, filled from bytes when not NULL; nch its characters, -1 when not known (gx_len counts) */
static GxStr i_snew(const char *bytes, int32_t len, int32_t nch)
{
    GxStr s;
    char *p;
    if (len <= 0)
        return NULL;
    s = i_alloc(i_room(len));
    p = (char *)(s + 1);
    if (bytes != NULL)
        memcpy(p, bytes, (size_t)len);
    p[len] = '\0';
    s->ref = 1;
    __atomic_add_fetch(&i_live, 1, __ATOMIC_RELAXED);
    s->len = len;
    s->nch = nch;
    s->cp = 0;
    s->s = p;
    return s;
}

/*---------------------------------------------------------------------------*/

GxStr gx_snew(const char *bytes, int32_t len)
{
    return i_snew(bytes, len, -1);
}

/*---------------------------------------------------------------------------*/

void gx_sresize(GxStr *s, int32_t len)
{
    GxStr str = *s;
    int32_t old = str->len;
    if (i_room(len) != i_room(old))
    {
        str = realloc(str, i_room(len));
        if (str == NULL)
            gx_err(7);
        str->s = (const char *)(str + 1);
        *s = str;
    }
    if (len > old)
        memset((char *)str->s + old, 0, (size_t)(len - old));
    ((char *)str->s)[len] = '\0';
    str->len = len;
    str->nch = -1;
}

/*---------------------------------------------------------------------------*/

int32_t gx_len(GxStr s)
{
    int32_t n;
    if (s == NULL)
        return 0;
    n = s->nch;
    if (n < 0)
        s->nch = n = i_nchars(s->s, s->len);
    return n;
}

/*---------------------------------------------------------------------------*/

const char *gx_cstr(GxStr s)
{
    return s != NULL ? s->s : "";
}

/*---------------------------------------------------------------------------*/

GxStr gx_cat(GxStr a, GxStr b)
{
    GxStr s;
    if (a == NULL)
        return gx_sref(b);
    if (b == NULL)
        return gx_sref(a);
    if (a->cp != b->cp && a->cp != 65535 && b->cp != 65535 && gx_scodepage(a) != gx_scodepage(b))
    {
        /* two code pages: joined in UTF-8 */
        GxStr ua = gx_sconvcp(a, 0), ub = gx_sconvcp(b, 0);
        s = gx_cat(ua, ub);
        gx_sfree(&ua);
        gx_sfree(&ub);
        return s;
    }
    if ((int64_t)a->len + b->len > INT32_MAX - 64)
        gx_err(14);
    s = i_snew(NULL, a->len + b->len, a->nch >= 0 && b->nch >= 0 ? a->nch + b->nch : -1);
    memcpy((char *)s->s, a->s, (size_t)a->len);
    memcpy((char *)s->s + a->len, b->s, (size_t)b->len);
    s->cp = a->cp == 65535 ? b->cp : a->cp;
    return s;
}

/*---------------------------------------------------------------------------*/
/* Code pages */

#ifdef _WIN32
/* (kernel32's, declared here: windows.h is too much beside the run time's names) */
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned int, unsigned long, const char *, int, wchar_t *, int);
__declspec(dllimport) int __stdcall WideCharToMultiByte(unsigned int, unsigned long, const wchar_t *, int, char *, int, const char *, int *);
#endif

int32_t gx_scodepage(GxStr s)
{
    return s == NULL || s->cp == 0 ? 65001 : s->cp;
}

/* UTF-8 from or to Latin-1 (28591) and ASCII (20127), the rest as they are: where the system
   has no conversions of its own */
static char *i_cpfallback(const char *src, int32_t len, int32_t from, int32_t to, int32_t *outlen)
{
    char *r = malloc((size_t)len * 2 + 1);
    int32_t i, n = 0;
    if (r == NULL)
        gx_err(7);
    if (from == 65001 && (to == 28591 || to == 20127))
    {
        for (i = 0; i < len; i++)
        {
            unsigned c = (unsigned char)src[i];
            if (c >= 0xC0 && c < 0xE0 && i + 1 < len)
            {
                c = ((c & 0x1F) << 6) | ((unsigned char)src[++i] & 0x3F);
                r[n++] = (char)(c < (to == 20127 ? 0x80u : 0x100u) ? c : '?');
            }
            else if (c >= 0x80)
            {
                while (i + 1 < len && ((unsigned char)src[i + 1] & 0xC0) == 0x80)
                    i++;
                r[n++] = '?';
            }
            else
                r[n++] = (char)c;
        }
    }
    else if ((from == 28591 || from == 20127) && to == 65001)
    {
        for (i = 0; i < len; i++)
        {
            unsigned c = (unsigned char)src[i];
            if (c >= 0x80)
            {
                r[n++] = (char)(0xC0 | (c >> 6));
                r[n++] = (char)(0x80 | (c & 0x3F));
            }
            else
                r[n++] = (char)c;
        }
    }
    else
    {
        memcpy(r, src, (size_t)len);
        n = len;
    }
    r[n] = '\0';
    *outlen = n;
    return r;
}

char *gx_cpconvert(const char *src, int32_t len, int32_t from, int32_t to, int32_t *outlen)
{
    if (from == 0)
        from = 65001;
    if (to == 0)
        to = 65001;
#ifdef _WIN32
    if (from != to && len > 0)
    {
        int wn = MultiByteToWideChar((unsigned int)from, 0, src, len, NULL, 0);
        if (wn > 0)
        {
            wchar_t *w = malloc(sizeof(wchar_t) * (size_t)wn);
            int n;
            char *r;
            if (w == NULL)
                gx_err(7);
            MultiByteToWideChar((unsigned int)from, 0, src, len, w, wn);
            n = WideCharToMultiByte((unsigned int)to, 0, w, wn, NULL, 0, NULL, NULL);
            r = malloc((size_t)n + 1);
            if (r == NULL)
                gx_err(7);
            WideCharToMultiByte((unsigned int)to, 0, w, wn, r, n, NULL, NULL);
            r[n] = '\0';
            free(w);
            *outlen = n;
            return r;
        }
    }
#endif
    return i_cpfallback(src, len, from, to, outlen);
}

GxStr gx_sconvcp(GxStr s, int32_t cp)
{
    int32_t from, to, n;
    char *b;
    GxStr r;
    if (s == NULL)
        return NULL;
    if (cp == 65535)
        return gx_sref(s);
    if (cp == 65001)
        cp = 0;
    if (s->cp == cp)
        return gx_sref(s);
    from = gx_scodepage(s);
    to = cp == 0 ? 65001 : cp;
    if (from == to || from == 65535)
    {
        /* the same bytes, only their code page said */
        r = i_snew(s->s, s->len, -1);
        r->cp = cp;
        return r;
    }
    b = gx_cpconvert(s->s, s->len, from, to, &n);
    r = i_snew(b, n, -1);
    free(b);
    if (r != NULL)
        r->cp = cp;
    return r;
}

/*---------------------------------------------------------------------------*/

/* Characters from (0 based) count n */
static GxStr i_sub(GxStr s, int32_t from, int32_t n)
{
    int32_t b0, b1;
    if (s == NULL || from >= gx_len(s) || n <= 0)
        return NULL;
    if (from <= 0 && n >= gx_len(s))
        return gx_sref(s);
    if (n > gx_len(s) - from)
        n = gx_len(s) - from;
    b0 = i_offset(s, from);
    b1 = i_offset(s, from + n);
    return i_snew(s->s + b0, b1 - b0, n);
}

/*---------------------------------------------------------------------------*/

GxStr gx_left(GxStr s, int32_t n)
{
    if (n < 0)
        gx_err(5);
    return i_sub(s, 0, n);
}

/*---------------------------------------------------------------------------*/

GxStr gx_right(GxStr s, int32_t n)
{
    int32_t len = gx_len(s);
    if (n < 0)
        gx_err(5);
    if (n > len)
        n = len;
    return i_sub(s, len - n, n);
}

/*---------------------------------------------------------------------------*/

GxStr gx_mid(GxStr s, int32_t start, int32_t n)
{
    if (start < 1 || n < 0)
        gx_err(5);
    return i_sub(s, start - 1, n);
}

/*---------------------------------------------------------------------------*/

GxStr gx_mid2(GxStr s, int32_t start)
{
    if (start < 1)
        gx_err(5);
    return i_sub(s, start - 1, INT32_MAX);
}

/*---------------------------------------------------------------------------*/

static GxStr i_map(GxStr s, int upper)
{
    char *b;
    int32_t i = 0, n = 0;
    GxStr r;
    if (s == NULL)
        return NULL;
    b = i_alloc((size_t)s->len * 2 + 4);
    while (i < s->len)
    {
        uint32_t cp;
        i += i_decode(s->s + i, &cp);
        cp = i_case(cp, upper);
        n += i_encode(cp, b + n);
    }
    r = i_snew(b, n, s->nch);
    free(b);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr gx_ucase(GxStr s)
{
    return i_map(s, 1);
}

/*---------------------------------------------------------------------------*/

GxStr gx_lcase(GxStr s)
{
    return i_map(s, 0);
}

/*---------------------------------------------------------------------------*/

/* vbProperCase: each word's first letter upper case, the others lower */
GxStr gx_strconv(GxStr s, int32_t conv)
{
    char *b;
    int32_t i = 0, n = 0, start = 1;
    GxStr r;
    if (conv == 1)
        return gx_ucase(s);
    if (conv == 2)
        return gx_lcase(s);
    if (conv != 3)
        gx_err(5);
    if (s == NULL)
        return NULL;
    b = i_alloc((size_t)s->len * 2 + 4);
    while (i < s->len)
    {
        uint32_t cp;
        i += i_decode(s->s + i, &cp);
        cp = i_case(cp, start);
        start = cp == ' ' || cp == '\t' || cp == '\n' || cp == '\r' || cp == '\f' || cp == '\v' || cp == 0;
        n += i_encode(cp, b + n);
    }
    r = i_snew(b, n, s->nch);
    free(b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* Byte offset to a character position (1 based) */
static int32_t i_pos(GxStr s, int32_t byte)
{
    return i_nchars(s->s, byte) + 1;
}

/*---------------------------------------------------------------------------*/

static int32_t i_find(GxStr s, int32_t from, GxStr find)
{
    int32_t i;
    for (i = from; i + find->len <= s->len; ++i)
    {
        if (memcmp(s->s + i, find->s, (size_t)find->len) == 0)
            return i;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

int32_t gx_instr(int32_t start, GxStr s, GxStr find, int32_t text)
{
    int32_t r = 0, at;
    if (start < 1)
        gx_err(5);
    if (start > gx_len(s))
        return 0;
    if (find == NULL)
        return start;
    if (text != 0)
    {
        GxStr ls = gx_lcase(s), lf = gx_lcase(find);
        r = gx_instr(start, ls, lf, 0);
        gx_sfree(&ls);
        gx_sfree(&lf);
        return r;
    }
    at = i_find(s, i_offset(s, start - 1), find);
    return at >= 0 ? i_pos(s, at) : 0;
}

/*---------------------------------------------------------------------------*/

int32_t gx_instrrev(GxStr s, GxStr find, int32_t start, int32_t text)
{
    int32_t len = gx_len(s), i, last;
    if (start == 0 || start < -1)
        gx_err(5);
    if (start == -1)
        start = len;
    if (start > len)
        return 0;
    if (find == NULL)
        return start;
    if (text != 0)
    {
        GxStr ls = gx_lcase(s), lf = gx_lcase(find);
        int32_t r = gx_instrrev(ls, lf, start, 0);
        gx_sfree(&ls);
        gx_sfree(&lf);
        return r;
    }
    /* The match must end at character start at the latest */
    last = i_offset(s, start) - find->len;
    for (i = last; i >= 0; --i)
    {
        if (memcmp(s->s + i, find->s, (size_t)find->len) == 0 && ((unsigned char)s->s[i] & 0xC0) != 0x80)
            return i_pos(s, i);
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

GxStr gx_trim(GxStr s)
{
    GxStr l = gx_ltrim(s), r = gx_rtrim(l);
    gx_sfree(&l);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr gx_ltrim(GxStr s)
{
    int32_t i = 0;
    if (s == NULL)
        return NULL;
    while (i < s->len && s->s[i] == ' ')
        ++i;
    return i_sub(s, i, gx_len(s) - i);
}

/*---------------------------------------------------------------------------*/

GxStr gx_rtrim(GxStr s)
{
    int32_t i;
    if (s == NULL)
        return NULL;
    i = s->len;
    while (i > 0 && s->s[i - 1] == ' ')
        --i;
    return i_sub(s, 0, gx_len(s) - (s->len - i));
}

/*---------------------------------------------------------------------------*/

GxStr gx_space(int32_t n)
{
    GxStr s;
    if (n < 0)
        gx_err(5);
    s = i_snew(NULL, n, n);
    if (s != NULL)
        memset((char *)s->s, ' ', (size_t)n);
    return s;
}

/*---------------------------------------------------------------------------*/

GxStr gx_strings(int32_t n, GxStr c)
{
    GxStr s;
    int32_t w, i;
    if (n < 0)
        gx_err(5);
    if (c == NULL)
        gx_err(5);
    w = i_offset(c, 1);
    if ((int64_t)n * w > INT32_MAX - 64)
        gx_err(14);
    s = i_snew(NULL, n * w, n);
    for (i = 0; i < n; ++i)
        memcpy((char *)s->s + i * w, c->s, (size_t)w);
    return s;
}

/*---------------------------------------------------------------------------*/

GxStr gx_string(int32_t n, int32_t code)
{
    GxStr c = gx_chr(code & 0xFF), s = gx_strings(n, c);
    gx_sfree(&c);
    return s;
}

/*---------------------------------------------------------------------------*/

GxStr gx_chr(int32_t code)
{
    if (code < 0 || code > 255)
        gx_err(5);
    if (code >= 128 && code < 160)
        code = i_CP1252[code - 128];
    return gx_chrw(code);
}

/*---------------------------------------------------------------------------*/

GxStr gx_chrw(int32_t code)
{
    char b[4];
    int32_t n;
    if (code < 0 && code >= -32768)
        code += 65536;
    if (code < 0 || code > 0x10FFFF)
        gx_err(5);
    n = i_encode((uint32_t)code, b);
    return i_snew(b, n, 1);
}

/*---------------------------------------------------------------------------*/

int16_t gx_asc(GxStr s)
{
    uint32_t cp;
    int32_t i;
    if (s == NULL)
        gx_err(5);
    i_decode(s->s, &cp);
    if (cp < 128 || (cp >= 160 && cp < 256))
        return (int16_t)cp;
    for (i = 0; i < 32; ++i)
    {
        if (i_CP1252[i] == cp)
            return (int16_t)(128 + i);
    }
    return '?';
}

/*---------------------------------------------------------------------------*/

int32_t gx_ascw(GxStr s)
{
    uint32_t cp;
    if (s == NULL)
        gx_err(5);
    i_decode(s->s, &cp);
    return (int32_t)cp;
}

/*---------------------------------------------------------------------------*/

/* VB6's Replace: the result starts at start; count -1 replaces all */
GxStr gx_replace(GxStr s, GxStr find, GxStr with, int32_t start, int32_t count, int32_t text)
{
    GxStr src, key, r = NULL;
    int32_t i, at, done = 0;
    char *b;
    int32_t n = 0;
    if (start < 1 || count < -1)
        gx_err(5);
    src = gx_mid2(s, start);
    if (src == NULL || find == NULL || count == 0)
        return src;
    key = text != 0 ? gx_lcase(src) : gx_sref(src);
    if (text != 0)
    {
        GxStr lf = gx_lcase(find);
        find = lf;
    }
    else
    {
        gx_sref(find);
    }

    /* Lower case keeps the character count but may change byte lengths: walk both by characters */
    b = i_alloc((size_t)src->len + 16);
    {
        int64_t cap = src->len + 16;
        int32_t ki = 0, si = 0;
        while (ki < key->len)
        {
            at = (count == -1 || done < count) && ki + find->len <= key->len && memcmp(key->s + ki, find->s, (size_t)find->len) == 0;
            if (at)
            {
                int32_t wl = with != NULL ? with->len : 0, chars = gx_len(find);
                if (n + (int64_t)wl + 4 > cap)
                {
                    cap = (n + (int64_t)wl + 4) * 2;
                    if (cap > INT32_MAX)
                        gx_err(14);
                    b = realloc(b, (size_t)cap);
                    if (b == NULL)
                        gx_err(7);
                }
                if (wl > 0)
                    memcpy(b + n, with->s, (size_t)wl);
                n += wl;
                ki += find->len;
                for (i = 0; i < chars; ++i)
                {
                    uint32_t cp;
                    si += i_decode(src->s + si, &cp);
                }
                done++;
            }
            else
            {
                uint32_t cp;
                int32_t kl = i_decode(key->s + ki, &cp), sl = i_decode(src->s + si, &cp);
                if (n + (int64_t)sl + 4 > cap)
                {
                    cap = (n + (int64_t)sl + 4) * 2;
                    if (cap > INT32_MAX)
                        gx_err(14);
                    b = realloc(b, (size_t)cap);
                    if (b == NULL)
                        gx_err(7);
                }
                memcpy(b + n, src->s + si, (size_t)sl);
                n += sl;
                ki += kl;
                si += sl;
            }
        }
    }

    r = gx_snew(b, n);
    free(b);
    gx_sfree(&src);
    gx_sfree(&key);
    gx_sfree(&find);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr gx_strrev(GxStr s)
{
    char *b;
    int32_t i = 0;
    GxStr r;
    if (s == NULL)
        return NULL;
    b = i_alloc((size_t)s->len + 1);
    while (i < s->len)
    {
        uint32_t cp;
        int32_t n = i_decode(s->s + i, &cp);
        memcpy(b + s->len - i - n, s->s + i, (size_t)n);
        i += n;
    }
    r = i_snew(b, s->len, s->nch);
    free(b);
    return r;
}

/*---------------------------------------------------------------------------*/

int gx_scmp(GxStr a, GxStr b, int32_t text)
{
    int32_t la = a != NULL ? a->len : 0, lb = b != NULL ? b->len : 0;
    if (text != 0)
    {
        int32_t i = 0, j = 0;
        while (i < la && j < lb)
        {
            uint32_t ca, cb;
            i += i_decode(a->s + i, &ca);
            j += i_decode(b->s + j, &cb);
            ca = i_case(ca, 0);
            cb = i_case(cb, 0);
            if (ca != cb)
                return ca < cb ? -1 : 1;
        }
        return i < la ? 1 : (j < lb ? -1 : 0);
    }
    else
    {
        int32_t n = la < lb ? la : lb;
        int c = n > 0 ? memcmp(a->s, b->s, (size_t)n) : 0;
        if (c != 0)
            return c < 0 ? -1 : 1;
        return la < lb ? -1 : (la > lb ? 1 : 0);
    }
}

/*---------------------------------------------------------------------------*/

int16_t gx_strcomp(GxStr a, GxStr b, int32_t text)
{
    return (int16_t)gx_scmp(a, b, text);
}

/*---------------------------------------------------------------------------*/

static GxStr i_radix(int64_t n, int32_t bits, int shift)
{
    uint64_t u = (uint64_t)n;
    char b[32];
    int32_t i = 32;
    if (bits < 64)
        u &= ((uint64_t)1 << bits) - 1;
    do
    {
        b[--i] = "0123456789ABCDEF"[u & ((1u << shift) - 1)];
        u >>= shift;
    } while (u != 0);
    return i_snew(b + i, 32 - i, 32 - i);
}

/*---------------------------------------------------------------------------*/

/* Mid$(s, start, n) = with: as many characters of with as fit, the length stays */
/* The characters of s, decoded; *n gets how many (free() the result) */
static uint32_t *i_chars(GxStr s, int32_t *n, int32_t text)
{
    int32_t len = s != NULL ? s->len : 0, i = 0;
    uint32_t *cps = i_alloc(sizeof(uint32_t) * (size_t)(len + 1));
    const char *p = gx_cstr(s), *e = p + len;
    while (p < e)
    {
        p += i_decode(p, &cps[i]);
        if (text)
            cps[i] = i_case(cps[i], 0);
        i++;
    }
    *n = i;
    return cps;
}

/*---------------------------------------------------------------------------*/

/* One character against [list] from p (after '['); *end gets past ']'. 1 in the list, 0 not, -1 no ']' */
static int i_like_set(const uint32_t *p, int32_t np, int32_t at, uint32_t c, int32_t *end)
{
    int neg = 0, in = 0;
    int32_t i = at;
    if (i < np && p[i] == '!')
        neg = 1, i++;
    while (i < np && p[i] != ']')
    {
        uint32_t lo = p[i], hi = lo;
        if (i + 2 < np && p[i + 1] == '-' && p[i + 2] != ']')
        {
            hi = p[i + 2];
            i += 2;
        }
        if (c >= lo && c <= hi)
            in = 1;
        i++;
    }
    if (i >= np)
        return -1;
    *end = i + 1;
    return in != neg;
}

/*---------------------------------------------------------------------------*/

/* s Like pattern: ? one character, * any, # a digit, [a-z] [!0-9] one of a list or not */
gxbool gx_like(GxStr s, GxStr pattern, int32_t text)
{
    int32_t ns, np, i = 0, j = 0, star_i = -1, star_j = 0;
    uint32_t *cs = i_chars(s, &ns, text), *p = i_chars(pattern, &np, text);
    gxbool r = -1;
    while (i < ns)
    {
        int ok = 0;
        int32_t next = j + 1;
        if (j < np && p[j] == '*')
        {
            star_i = i;
            star_j = ++j;
            continue;
        }
        if (j < np)
        {
            if (p[j] == '?')
                ok = 1;
            else if (p[j] == '#')
                ok = cs[i] >= '0' && cs[i] <= '9';
            else if (p[j] == '[')
            {
                int in = i_like_set(p, np, j + 1, cs[i], &next);
                if (in < 0)
                {
                    free(cs);
                    free(p);
                    gx_err(93);
                }
                ok = in;
            }
            else
                ok = p[j] == cs[i];
        }
        if (ok)
        {
            i++;
            j = next;
        }
        else if (star_i >= 0)
        {
            i = ++star_i;
            j = star_j;
        }
        else
        {
            r = 0;
            break;
        }
    }
    while (r && j < np && p[j] == '*')
        j++;
    if (j < np)
        r = 0;
    free(cs);
    free(p);
    return r;
}

/*---------------------------------------------------------------------------*/

void gx_sfixed(GxStr *s, int32_t n)
{
    int32_t len = gx_len(*s);
    GxStr r;
    if (len == n)
        return;
    if (len > n)
    {
        r = gx_left(*s, n);
    }
    else
    {
        GxStr sp = gx_space(n - len);
        r = gx_cat(*s, sp);
        gx_sfree(&sp);
    }
    gx_smove(s, &r);
}

/*---------------------------------------------------------------------------*/

void gx_sfixinit(GxStr *s, int32_t n)
{
    char *b = i_alloc((size_t)n + 1);
    GxStr r;
    memset(b, 0, (size_t)n);
    r = gx_snew(b, n);
    free(b);
    gx_smove(s, &r);
}

/*---------------------------------------------------------------------------*/

void gx_midset(GxStr *s, int32_t start, int32_t n, GxStr with)
{
    int32_t len = gx_len(*s), wl = gx_len(with), k, b0, b1, w1;
    GxStr head, tail, mid, t;
    if (start < 1 || start > len || n < -1)
        gx_err(5);
    k = len - (start - 1);
    if (n >= 0 && n < k)
        k = n;
    if (wl < k)
        k = wl;
    if (k == 0)
        return;
    b0 = i_offset(*s, start - 1);
    b1 = i_offset(*s, start - 1 + k);
    w1 = i_offset(with, k);
    head = i_snew((*s)->s, b0, start - 1);
    mid = i_snew(with->s, w1, k);
    tail = i_snew((*s)->s + b1, (*s)->len - b1, len - (start - 1) - k);
    t = gx_cat(head, mid);
    gx_sfree(&head);
    gx_sfree(&mid);
    head = gx_cat(t, tail);
    gx_sfree(&t);
    gx_sfree(&tail);
    gx_smove(s, &head);
}

/*---------------------------------------------------------------------------*/

/* What CDbl takes, in the locale's way */
gxbool gx_isnumeric(GxStr s)
{
    char buf[96], *end, *q;
    int32_t b = 0, e;
    if (s == NULL)
        return 0;
    e = s->len;
    while (b < e && (s->s[b] == ' ' || s->s[b] == '\t'))
        ++b;
    while (e > b && (s->s[e - 1] == ' ' || s->s[e - 1] == '\t'))
        --e;
    if (b == e)
        return 0;
    if (s->s[b] == '&' && e - b > 2)
        return -1;
    if (!i_cnum(s->s + b, e - b, buf, sizeof(buf)))
        return 0;
    for (q = buf; *q != '\0'; ++q)
    {
        if (!((*q >= '0' && *q <= '9') || *q == '+' || *q == '-' || *q == '.' || *q == 'e' || *q == 'E'))
            return 0;
    }
    strtod(buf, &end);
    return GX_B(*end == '\0' && end != buf);
}

/*---------------------------------------------------------------------------*/

GxStr gx_hex(int64_t n, int32_t bits)
{
    return i_radix(n, bits, 4);
}

/*---------------------------------------------------------------------------*/

GxStr gx_oct(int64_t n, int32_t bits)
{
    return i_radix(n, bits, 3);
}
