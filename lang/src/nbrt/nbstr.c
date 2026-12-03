/*
 * AES Everywhere
 * nbrt: strings
 */

#include "nbrt.h"
#include "nbrt.inl"
#include <stdlib.h>
#include <string.h>
#include <wctype.h>

#if defined(_WIN32)
#include <windows.h>
#endif

/* Windows-1252 from 128 to 159, what Chr and Asc use (160 to 255 are Latin-1) */
static const uint16_t i_CP1252[32] = {
    0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
    0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};

/*---------------------------------------------------------------------------*/

/* Case of one character: Windows' tables (the C library's only know ASCII in the "C" locale) */
static uint32_t i_case(uint32_t cp, int upper)
{
    if (cp >= 0x10000)
        return cp;
#if defined(_WIN32)
    if (upper)
        return (uint32_t)(uintptr_t)CharUpperW((LPWSTR)(uintptr_t)cp) & 0xFFFF;
    return (uint32_t)(uintptr_t)CharLowerW((LPWSTR)(uintptr_t)cp) & 0xFFFF;
#else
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
int32_t i_offset(NBStr s, int32_t index)
{
    int32_t i, n = 0;
    if (s == NULL || index <= 0)
        return 0;
    if (index >= s->nch)
        return s->len;
    if (s->nch == s->len)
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

NBStr nb_sref(NBStr s)
{
    if (s != NULL && s->ref >= 0)
        __atomic_add_fetch(&s->ref, 1, __ATOMIC_RELAXED);
    return s;
}

/*---------------------------------------------------------------------------*/

void nb_sfree(NBStr *s)
{
    NBStr str = *s;
    *s = NULL;
    if (str != NULL && str->ref > 0 && __atomic_sub_fetch(&str->ref, 1, __ATOMIC_ACQ_REL) == 0)
    {
        free(str);
        __atomic_sub_fetch(&i_live, 1, __ATOMIC_RELAXED);
    }
}

/*---------------------------------------------------------------------------*/

void nb_sset(NBStr *dst, NBStr src)
{
    NBStr old = *dst;
    *dst = nb_sref(src);
    nb_sfree(&old);
}

/*---------------------------------------------------------------------------*/

void nb_smove(NBStr *dst, NBStr *src)
{
    NBStr old = *dst;
    *dst = *src;
    *src = NULL;
    nb_sfree(&old);
}

/*---------------------------------------------------------------------------*/

/* A string of len bytes, filled from bytes when not NULL */
static NBStr i_snew(const char *bytes, int32_t len, int32_t nch)
{
    NBStr s;
    char *p;
    if (len <= 0)
        return NULL;
    s = i_alloc(sizeof(nbstr_t) + (size_t)len + 1);
    p = (char *)(s + 1);
    if (bytes != NULL)
        memcpy(p, bytes, (size_t)len);
    p[len] = '\0';
    s->ref = 1;
    __atomic_add_fetch(&i_live, 1, __ATOMIC_RELAXED);
    s->len = len;
    s->nch = nch >= 0 ? nch : i_nchars(p, len);
    s->s = p;
    return s;
}

/*---------------------------------------------------------------------------*/

NBStr nb_snew(const char *bytes, int32_t len)
{
    return i_snew(bytes, len, -1);
}

/*---------------------------------------------------------------------------*/

int32_t nb_len(NBStr s)
{
    return s != NULL ? s->nch : 0;
}

/*---------------------------------------------------------------------------*/

const char *nb_cstr(NBStr s)
{
    return s != NULL ? s->s : "";
}

/*---------------------------------------------------------------------------*/

NBStr nb_cat(NBStr a, NBStr b)
{
    NBStr s;
    if (a == NULL)
        return nb_sref(b);
    if (b == NULL)
        return nb_sref(a);
    if ((int64_t)a->len + b->len > INT32_MAX - 64)
        nb_err(14);
    s = i_snew(NULL, a->len + b->len, a->nch + b->nch);
    memcpy((char *)s->s, a->s, (size_t)a->len);
    memcpy((char *)s->s + a->len, b->s, (size_t)b->len);
    return s;
}

/*---------------------------------------------------------------------------*/

/* Characters from (0 based) count n */
static NBStr i_sub(NBStr s, int32_t from, int32_t n)
{
    int32_t b0, b1;
    if (s == NULL || from >= s->nch || n <= 0)
        return NULL;
    if (from <= 0 && n >= s->nch)
        return nb_sref(s);
    if (n > s->nch - from)
        n = s->nch - from;
    b0 = i_offset(s, from);
    b1 = i_offset(s, from + n);
    return i_snew(s->s + b0, b1 - b0, n);
}

/*---------------------------------------------------------------------------*/

NBStr nb_left(NBStr s, int32_t n)
{
    if (n < 0)
        nb_err(5);
    return i_sub(s, 0, n);
}

/*---------------------------------------------------------------------------*/

NBStr nb_right(NBStr s, int32_t n)
{
    int32_t len = nb_len(s);
    if (n < 0)
        nb_err(5);
    if (n > len)
        n = len;
    return i_sub(s, len - n, n);
}

/*---------------------------------------------------------------------------*/

NBStr nb_mid(NBStr s, int32_t start, int32_t n)
{
    if (start < 1 || n < 0)
        nb_err(5);
    return i_sub(s, start - 1, n);
}

/*---------------------------------------------------------------------------*/

NBStr nb_mid2(NBStr s, int32_t start)
{
    if (start < 1)
        nb_err(5);
    return i_sub(s, start - 1, INT32_MAX);
}

/*---------------------------------------------------------------------------*/

static NBStr i_map(NBStr s, int upper)
{
    char *b;
    int32_t i = 0, n = 0;
    NBStr r;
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

NBStr nb_ucase(NBStr s)
{
    return i_map(s, 1);
}

/*---------------------------------------------------------------------------*/

NBStr nb_lcase(NBStr s)
{
    return i_map(s, 0);
}

/*---------------------------------------------------------------------------*/

/* vbProperCase: each word's first letter upper case, the others lower */
NBStr nb_strconv(NBStr s, int32_t conv)
{
    char *b;
    int32_t i = 0, n = 0, start = 1;
    NBStr r;
    if (conv == 1)
        return nb_ucase(s);
    if (conv == 2)
        return nb_lcase(s);
    if (conv != 3)
        nb_err(5);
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
static int32_t i_pos(NBStr s, int32_t byte)
{
    return i_nchars(s->s, byte) + 1;
}

/*---------------------------------------------------------------------------*/

static int32_t i_find(NBStr s, int32_t from, NBStr find)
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

int32_t nb_instr(int32_t start, NBStr s, NBStr find, int32_t text)
{
    int32_t r = 0, at;
    if (start < 1)
        nb_err(5);
    if (start > nb_len(s))
        return 0;
    if (find == NULL)
        return start;
    if (text != 0)
    {
        NBStr ls = nb_lcase(s), lf = nb_lcase(find);
        r = nb_instr(start, ls, lf, 0);
        nb_sfree(&ls);
        nb_sfree(&lf);
        return r;
    }
    at = i_find(s, i_offset(s, start - 1), find);
    return at >= 0 ? i_pos(s, at) : 0;
}

/*---------------------------------------------------------------------------*/

int32_t nb_instrrev(NBStr s, NBStr find, int32_t start, int32_t text)
{
    int32_t len = nb_len(s), i, last;
    if (start == 0 || start < -1)
        nb_err(5);
    if (start == -1)
        start = len;
    if (start > len)
        return 0;
    if (find == NULL)
        return start;
    if (text != 0)
    {
        NBStr ls = nb_lcase(s), lf = nb_lcase(find);
        int32_t r = nb_instrrev(ls, lf, start, 0);
        nb_sfree(&ls);
        nb_sfree(&lf);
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

NBStr nb_trim(NBStr s)
{
    NBStr l = nb_ltrim(s), r = nb_rtrim(l);
    nb_sfree(&l);
    return r;
}

/*---------------------------------------------------------------------------*/

NBStr nb_ltrim(NBStr s)
{
    int32_t i = 0;
    if (s == NULL)
        return NULL;
    while (i < s->len && s->s[i] == ' ')
        ++i;
    return i_sub(s, i, s->nch - i);
}

/*---------------------------------------------------------------------------*/

NBStr nb_rtrim(NBStr s)
{
    int32_t i;
    if (s == NULL)
        return NULL;
    i = s->len;
    while (i > 0 && s->s[i - 1] == ' ')
        --i;
    return i_sub(s, 0, s->nch - (s->len - i));
}

/*---------------------------------------------------------------------------*/

NBStr nb_space(int32_t n)
{
    NBStr s;
    if (n < 0)
        nb_err(5);
    s = i_snew(NULL, n, n);
    if (s != NULL)
        memset((char *)s->s, ' ', (size_t)n);
    return s;
}

/*---------------------------------------------------------------------------*/

NBStr nb_strings(int32_t n, NBStr c)
{
    NBStr s;
    int32_t w, i;
    if (n < 0)
        nb_err(5);
    if (c == NULL)
        nb_err(5);
    w = i_offset(c, 1);
    if ((int64_t)n * w > INT32_MAX - 64)
        nb_err(14);
    s = i_snew(NULL, n * w, n);
    for (i = 0; i < n; ++i)
        memcpy((char *)s->s + i * w, c->s, (size_t)w);
    return s;
}

/*---------------------------------------------------------------------------*/

NBStr nb_string(int32_t n, int32_t code)
{
    NBStr c = nb_chr(code & 0xFF), s = nb_strings(n, c);
    nb_sfree(&c);
    return s;
}

/*---------------------------------------------------------------------------*/

NBStr nb_chr(int32_t code)
{
    if (code < 0 || code > 255)
        nb_err(5);
    if (code >= 128 && code < 160)
        code = i_CP1252[code - 128];
    return nb_chrw(code);
}

/*---------------------------------------------------------------------------*/

NBStr nb_chrw(int32_t code)
{
    char b[4];
    int32_t n;
    if (code < 0 && code >= -32768)
        code += 65536;
    if (code < 0 || code > 0x10FFFF)
        nb_err(5);
    n = i_encode((uint32_t)code, b);
    return i_snew(b, n, 1);
}

/*---------------------------------------------------------------------------*/

int16_t nb_asc(NBStr s)
{
    uint32_t cp;
    int32_t i;
    if (s == NULL)
        nb_err(5);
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

int32_t nb_ascw(NBStr s)
{
    uint32_t cp;
    if (s == NULL)
        nb_err(5);
    i_decode(s->s, &cp);
    return (int32_t)cp;
}

/*---------------------------------------------------------------------------*/

/* VB6's Replace: the result starts at start; count -1 replaces all */
NBStr nb_replace(NBStr s, NBStr find, NBStr with, int32_t start, int32_t count, int32_t text)
{
    NBStr src, key, r = NULL;
    int32_t i, at, done = 0;
    char *b;
    int32_t n = 0;
    if (start < 1 || count < -1)
        nb_err(5);
    src = nb_mid2(s, start);
    if (src == NULL || find == NULL || count == 0)
        return src;
    key = text != 0 ? nb_lcase(src) : nb_sref(src);
    if (text != 0)
    {
        NBStr lf = nb_lcase(find);
        find = lf;
    }
    else
    {
        nb_sref(find);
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
                int32_t wl = with != NULL ? with->len : 0, chars = find->nch;
                if (n + (int64_t)wl + 4 > cap)
                {
                    cap = (n + (int64_t)wl + 4) * 2;
                    if (cap > INT32_MAX)
                        nb_err(14);
                    b = realloc(b, (size_t)cap);
                    if (b == NULL)
                        nb_err(7);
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
                        nb_err(14);
                    b = realloc(b, (size_t)cap);
                    if (b == NULL)
                        nb_err(7);
                }
                memcpy(b + n, src->s + si, (size_t)sl);
                n += sl;
                ki += kl;
                si += sl;
            }
        }
    }

    r = nb_snew(b, n);
    free(b);
    nb_sfree(&src);
    nb_sfree(&key);
    nb_sfree(&find);
    return r;
}

/*---------------------------------------------------------------------------*/

NBStr nb_strrev(NBStr s)
{
    char *b;
    int32_t i = 0;
    NBStr r;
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

int nb_scmp(NBStr a, NBStr b, int32_t text)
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

int16_t nb_strcomp(NBStr a, NBStr b, int32_t text)
{
    return (int16_t)nb_scmp(a, b, text);
}

/*---------------------------------------------------------------------------*/

static NBStr i_radix(int64_t n, int32_t bits, int shift)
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
static uint32_t *i_chars(NBStr s, int32_t *n, int32_t text)
{
    int32_t len = s != NULL ? s->len : 0, i = 0;
    uint32_t *cps = i_alloc(sizeof(uint32_t) * (size_t)(len + 1));
    const char *p = nb_cstr(s), *e = p + len;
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
nbbool nb_like(NBStr s, NBStr pattern, int32_t text)
{
    int32_t ns, np, i = 0, j = 0, star_i = -1, star_j = 0;
    uint32_t *cs = i_chars(s, &ns, text), *p = i_chars(pattern, &np, text);
    nbbool r = -1;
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
                    nb_err(93);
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

void nb_sfixed(NBStr *s, int32_t n)
{
    int32_t len = nb_len(*s);
    NBStr r;
    if (len == n)
        return;
    if (len > n)
    {
        r = nb_left(*s, n);
    }
    else
    {
        NBStr sp = nb_space(n - len);
        r = nb_cat(*s, sp);
        nb_sfree(&sp);
    }
    nb_smove(s, &r);
}

/*---------------------------------------------------------------------------*/

void nb_sfixinit(NBStr *s, int32_t n)
{
    char *b = i_alloc((size_t)n + 1);
    NBStr r;
    memset(b, 0, (size_t)n);
    r = nb_snew(b, n);
    free(b);
    nb_smove(s, &r);
}

/*---------------------------------------------------------------------------*/

void nb_midset(NBStr *s, int32_t start, int32_t n, NBStr with)
{
    int32_t len = nb_len(*s), wl = nb_len(with), k, b0, b1, w1;
    NBStr head, tail, mid, t;
    if (start < 1 || start > len || n < -1)
        nb_err(5);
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
    t = nb_cat(head, mid);
    nb_sfree(&head);
    nb_sfree(&mid);
    head = nb_cat(t, tail);
    nb_sfree(&t);
    nb_sfree(&tail);
    nb_smove(s, &head);
}

/*---------------------------------------------------------------------------*/

/* What CDbl takes, in the locale's way */
nbbool nb_isnumeric(NBStr s)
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
    return NB_B(*end == '\0' && end != buf);
}

/*---------------------------------------------------------------------------*/

NBStr nb_hex(int64_t n, int32_t bits)
{
    return i_radix(n, bits, 4);
}

/*---------------------------------------------------------------------------*/

NBStr nb_oct(int64_t n, int32_t bits)
{
    return i_radix(n, bits, 3);
}
