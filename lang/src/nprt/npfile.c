/*
 * AES-X
 * nprt: text files, typed and untyped files, Write and Read, Str and Val
 *
 * I/O errors are Turbo Pascal's numbers: 2 file not found, 3 path not found,
 * 5 access denied, 100 disk read error, 101 disk write error, 102 file not
 * assigned, 103 file not open, 104 not open for input, 105 not open for output,
 * 106 invalid numeric format.
 */

#include "nprt.h"
#include <errno.h>
#include <stdlib.h>

#if defined(_WIN32)
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

NPText np_input;
NPText np_output;
NPText np_errout;

static int32_t i_ioerr = 0;

/*---------------------------------------------------------------------------*/

static void i_err(int32_t code)
{
    if (i_ioerr == 0)
        i_ioerr = code;
}

/*---------------------------------------------------------------------------*/

/* Personal Pascal's IO_Check(False): no stop, the error left for IO_Result (npaux.c) */
int np_iochecking = 1;

int32_t np_ioerror(void)
{
    return i_ioerr;
}

void np_iocheck(void)
{
    if (i_ioerr != 0 && np_iochecking)
    {
        int32_t e = i_ioerr;
        i_ioerr = 0;
        np_runerror(e);
    }
}

/*---------------------------------------------------------------------------*/

int32_t np_ioresult(void)
{
    int32_t e = i_ioerr;
    i_ioerr = 0;
    return e;
}

/*---------------------------------------------------------------------------*/

static int32_t i_errno(void)
{
    switch (errno)
    {
    case ENOENT:
        return 2;
    case ENOTDIR:
        return 3;
    case EACCES:
    case EPERM:
        return 5;
    default:
        return 100;
    }
}

/*---------------------------------------------------------------------------*/

static FILE *i_open(const char *name, const char *mode)
{
#if defined(_WIN32)
    wchar_t wpath[1024], wmode[8];
    if (MultiByteToWideChar(CP_UTF8, 0, name, -1, wpath, 1024) == 0 || MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 8) == 0)
        return NULL;
    return _wfopen(wpath, wmode);
#else
    return fopen(name, mode);
#endif
}

/*---------------------------------------------------------------------------*/

static void i_setname(char *dst, GxStr name)
{
    int32_t n = np_slen(name);
    if (n > 1023)
        n = 1023;
    if (n > 0)
        memcpy(dst, name->s, (size_t)n);
    dst[n] = '\0';
}

/*---------------------------------------------------------------------------*/
/* Text files */

void np_assign(NPText *t, GxStr name)
{
    memset(t, 0, sizeof(*t));
    t->peek = -1;
    i_setname(t->name, name);
    /* '' is the console */
    t->std = t->name[0] == '\0';
}

/*---------------------------------------------------------------------------*/

static void i_textclose(NPText *t)
{
    if (t->f != NULL && t->f != stdin && t->f != stdout && t->f != stderr)
        fclose(t->f);
    else if (t->f == stdout)
        fflush(stdout);
    t->f = NULL;
    t->mode = 0;
    t->peek = -1;
}

/*---------------------------------------------------------------------------*/

void np_reset(NPText *t)
{
    i_textclose(t);
    if (t->std)
        t->f = stdin;
    else
        t->f = i_open(t->name, "rb");
    if (t->f == NULL)
    {
        i_err(i_errno());
        return;
    }
    t->mode = 1;
}

/*---------------------------------------------------------------------------*/

void np_rewrite(NPText *t)
{
    i_textclose(t);
    if (t->std)
        t->f = stdout;
    else
        t->f = i_open(t->name, "wb");
    if (t->f == NULL)
    {
        i_err(i_errno());
        return;
    }
    if (t->event != NULL)                   /* (it may raise: not open then) */
        t->event(1);
    t->mode = 2;
}

/*---------------------------------------------------------------------------*/

void np_append(NPText *t)
{
    i_textclose(t);
    if (t->std)
        t->f = stdout;
    else
        t->f = i_open(t->name, "ab");
    if (t->f == NULL)
    {
        i_err(i_errno());
        return;
    }
    t->mode = 2;
}

/*---------------------------------------------------------------------------*/

void np_flush(NPText *t)
{
    if (t->mode == 0)
    {
        i_err(103);
        return;
    }
    if (t->mode == 2 && t->f != NULL)
        fflush(t->f);
}

/*---------------------------------------------------------------------------*/

void np_close(NPText *t)
{
    if (t->mode == 0)
    {
        i_err(103);
        return;
    }
    i_textclose(t);
    if (t->event != NULL)
        t->event(0);
}

/*---------------------------------------------------------------------------*/

void np_terase(NPText *t)
{
    if (remove(t->name) != 0)
        i_err(i_errno());
}

/*---------------------------------------------------------------------------*/

void np_trename(NPText *t, GxStr name)
{
    char nn[1024];
    i_setname(nn, name);
    if (rename(t->name, nn) != 0)
        i_err(i_errno());
    else
        memcpy(t->name, nn, sizeof(nn));
}

/*---------------------------------------------------------------------------*/

static int i_getc(NPText *t)
{
    int c;
    if (t->peek >= 0)
    {
        c = t->peek;
        t->peek = -1;
        return c;
    }
    if (t->mode != 1)
    {
        i_err(t->mode == 0 ? 103 : 104);
        return EOF;
    }
    if (t->get != NULL)
        return t->get();
    return fgetc(t->f);
}

/*---------------------------------------------------------------------------*/

static int i_peekc(NPText *t)
{
    if (t->peek < 0 && t->mode == 1)
        t->peek = t->get != NULL ? t->get() : fgetc(t->f);
    return t->peek;
}

/*---------------------------------------------------------------------------*/

int np_eof(NPText *t)
{
    int c;
    if (t->mode != 1)
    {
        if (t->mode == 0)
            i_err(103);
        return 1;
    }
    c = i_peekc(t);
    return c == EOF || c == 26;
}

/*---------------------------------------------------------------------------*/

int np_eoln(NPText *t)
{
    int c;
    if (t->mode != 1)
        return 1;
    c = i_peekc(t);
    return c == EOF || c == '\n' || c == '\r' || c == 26;
}

/*---------------------------------------------------------------------------*/

static void i_put(NPText *t, const char *s, size_t n)
{
    if (t->mode != 2)
    {
        i_err(t->mode == 0 ? 103 : 105);
        return;
    }
    if (t->put != NULL)
    {
        t->put(s, (intptr_t)n);
        return;
    }
#if defined(_WIN32)
    if (t->f == stdout || t->f == stderr)
    {
        /* the console's text mode makes CR LF of an LF: not CR CR LF of one that has its CR */
        size_t i;
        for (i = 0; i + 1 < n; i++)
        {
            if (s[i] != '\r' || s[i + 1] != '\n')
                continue;
            if (fwrite(s, 1, i, t->f) != i)
                i_err(101);
            s += i + 1;
            n -= i + 1;
            i = 0;
        }
    }
#endif
    if (fwrite(s, 1, n, t->f) != n)
        i_err(101);
}

/*---------------------------------------------------------------------------*/

/* s right-aligned in w */
static void i_putw(NPText *t, const char *s, size_t n, int32_t w)
{
    while (w > (int32_t)n)
    {
        i_put(t, " ", 1);
        w--;
    }
    i_put(t, s, n);
}

/*---------------------------------------------------------------------------*/

void np_write_int(NPText *t, int64_t v, int32_t w)
{
    char b[32];
    int n = snprintf(b, sizeof(b), "%lld", (long long)v);
    i_putw(t, b, (size_t)n, w);
}

/*---------------------------------------------------------------------------*/

void np_write_uint(NPText *t, uint64_t v, int32_t w)
{
    char b[32];
    int n = snprintf(b, sizeof(b), "%llu", (unsigned long long)v);
    i_putw(t, b, (size_t)n, w);
}

/*---------------------------------------------------------------------------*/

/*
 * v with d decimals, a half rounded away from zero (6.25:4:1 is 6.3), as Delphi and
 * Free Pascal do, not to even as C's printf: from more digits than asked, which the C
 * library gives exactly
 */
static int i_fixed(char *b, size_t size, double v, int d)
{
    char t[520], *dot, *p;
    int n = snprintf(t, sizeof(t), "%.*f", d + 20, v), keep;
    if (n <= 0 || n >= (int)sizeof(t) || !isfinite(v))
        return snprintf(b, size, "%.*f", d, v);
    dot = strchr(t, '.');
    if (dot == NULL)
        return snprintf(b, size, "%.*f", d, v);
    keep = (int)(dot - t) + (d > 0 ? d + 1 : 0);
    if (dot[d + 1] >= '5')
    {
        /* up by one in the last kept digit, carried left */
        for (p = t + keep - 1; p >= t; p--)
        {
            if (*p == '.')
                continue;
            if (*p < '0' || *p > '9')
                break;
            if (*p < '9')
            {
                (*p)++;
                break;
            }
            *p = '0';
        }
        if (p < t || *p < '0' || *p > '9')
        {
            /* 9.96:3:1: a digit more in front, after the sign */
            int at = t[0] == '-' ? 1 : 0;
            memmove(t + at + 1, t + at, (size_t)keep - (size_t)at);
            t[at] = '1';
            keep++;
        }
    }
    t[keep] = '\0';
    return snprintf(b, size, "%s", t);
}

/*
 * A real as Write gives it: with d, fixed with d decimals; without, floating
 * point: Turbo Pascal's " 1.5000000000E+00" (style 1), Delphi's
 * " 1.50000000000000E+0000" (style 0); w makes the digits fewer or more.
 * Free Pascal's (2, a Single's 3): " 1.5000000000000000E+000", " 1.500000000E+00";
 * w makes the digits fewer, never more, and Inf and Nan take the whole width.
 */
static int i_real_text(char *b, size_t size, double v, int32_t w, int32_t d, int32_t style)
{
    int n;
    if (style >= 2 && d < 0)
    {
        int expdigits = style == 2 ? 3 : 2, most = style == 2 ? 16 : 9;
        int full = 5 + most + expdigits, decimals;
        char m[64], *e;
        int ex;
        if (w <= 0)
            w = full;
        if (v != v || v == INFINITY || v == -INFINITY)
        {
            const char *s = v != v ? "Nan" : v > 0 ? "+Inf" : "-Inf";
            return snprintf(b, size, "%*s", (int)(w < full ? full : w), s);
        }
        decimals = w - (5 + expdigits);
        if (decimals < 1)
            decimals = 1;
        if (decimals > most)
            decimals = most;
        snprintf(m, sizeof(m), "%.*E", decimals, v);
        e = strchr(m, 'E');
        ex = e != NULL ? atoi(e + 1) : 0;
        if (e != NULL)
            *e = '\0';
        return snprintf(b, size, "%s%sE%c%0*d", v < 0 ? "" : " ", m, ex < 0 ? '-' : '+', expdigits, ex < 0 ? -ex : ex);
    }
    if (v != v)
        return snprintf(b, size, "Nan");
    if (v == INFINITY)
        return snprintf(b, size, "+Inf");
    if (v == -INFINITY)
        return snprintf(b, size, "-Inf");
    if (d >= 0)
        return i_fixed(b, size, v, d > 60 ? 60 : (int)d);
    {
        int expdigits = style == 1 ? 2 : 4;
        int full = style == 1 ? 17 : 23; /* the width without w */
        int decimals;
        char m[64], *e;
        int ex;
        if (w <= 0)
            w = full;
        /* " 1." + decimals + "E+" + exponent */
        decimals = w - (3 + 2 + expdigits);
        if (decimals < 1)
            decimals = 1;
        if (decimals > (style == 1 ? 10 : 14) && w <= full)
            decimals = style == 1 ? 10 : 14;
        if (decimals > 17)
            decimals = 17;
        snprintf(m, sizeof(m), "%.*E", decimals, v);
        e = strchr(m, 'E');
        ex = e != NULL ? atoi(e + 1) : 0;
        if (e != NULL)
            *e = '\0';
        n = snprintf(b, size, "%s%sE%c%0*d", v < 0 ? "" : " ", m, ex < 0 ? '-' : '+', expdigits, ex < 0 ? -ex : ex);
        return n;
    }
}

/*---------------------------------------------------------------------------*/

void np_write_real(NPText *t, double v, int32_t w, int32_t d, int32_t style)
{
    char b[128];
    int n = i_real_text(b, sizeof(b), v, w, d, style);
    i_putw(t, b, (size_t)n, w);
}

/*---------------------------------------------------------------------------*/

static GxStr i_padded(const char *b, int n, int32_t w);

/* An enumeration's name: its type data (TypInfo's layout) holds them, Low to High, its base's
   for a subrange */
static int i_enum_text(char *b, size_t size, const void *rtti, int64_t v)
{
    const uint8_t *ti = rtti, *td = ti + 2 + ti[1], *p;
    const void *const *ref;
    int32_t lo, hi;
    int64_t i;
    memcpy(&ref, td + 9, sizeof(ref));
    if (ref != NULL && *ref != NULL && *ref != (const void *)ti)
    {
        ti = *ref;
        td = ti + 2 + ti[1];
    }
    memcpy(&lo, td + 1, 4);
    memcpy(&hi, td + 5, 4);
    if (v < lo || v > hi)
        return snprintf(b, size, "%lld", (long long)v);
    p = td + 17;
    for (i = lo; i < v; i++)
        p += 1 + p[0];
    return snprintf(b, size, "%.*s", (int)p[0], (const char *)p + 1);
}

void np_write_enum(NPText *t, const void *rtti, int64_t v, int32_t w)
{
    char b[300];
    int n = i_enum_text(b, sizeof(b), rtti, v);
    i_putw(t, b, (size_t)n, w);
}

GxStr np_str_enum(const void *rtti, int64_t v, int32_t w)
{
    char b[300];
    int n = i_enum_text(b, sizeof(b), rtti, v);
    return i_padded(b, n, w);
}

void np_write_char(NPText *t, uint8_t c, int32_t w)
{
    char b = (char)c;
    i_putw(t, &b, 1, w);
}

/*---------------------------------------------------------------------------*/

void np_write_bool(NPText *t, int b, int32_t w)
{
    if (b)
        i_putw(t, "TRUE", 4, w);
    else
        i_putw(t, "FALSE", 5, w);
}

/*---------------------------------------------------------------------------*/

void np_write_s(NPText *t, GxStr s, int32_t w)
{
    int32_t n;
    GxStr u = NULL;
    /* a string of another code page (AnsiString(CP)): written as UTF-8, the text's (a RawByteString's bytes as they are) */
    if (s != NULL && s->cp != 0 && s->cp != 65535)
        s = u = gx_sconvcp(s, 0);
    n = np_slen(s);
    i_putw(t, n ? s->s : "", (size_t)n, w);
    gx_sfree(&u);
}

/*---------------------------------------------------------------------------*/

void np_write_ss(NPText *t, const uint8_t *s, int32_t w)
{
    i_putw(t, (const char *)s + 1, s[0], w);
}

/*---------------------------------------------------------------------------*/

void np_write_pchar(NPText *t, const uint8_t *p, int32_t w)
{
    if (p == NULL)
        p = (const uint8_t *)"";
    i_putw(t, (const char *)p, strlen((const char *)p), w);
}

/*---------------------------------------------------------------------------*/

void np_write_carr(NPText *t, const uint8_t *a, int32_t n, int32_t w)
{
    int32_t len = 0;
    while (len < n && a[len] != 0)
        len++;
    i_putw(t, (const char *)a, (size_t)len, w);
}

/*---------------------------------------------------------------------------*/

void np_writeln(NPText *t)
{
    if (t->put != NULL)
    {
        i_put(t, "\n", 1);
        return;
    }
#if defined(_WIN32)
    /* files get CR LF, as the Atari's and DOS's; the console only LF (its text mode adds CR) */
    if (t->f != stdout && t->f != stderr)
    {
        i_put(t, "\r\n", 2);
        return;
    }
#endif
    i_put(t, "\n", 1);
}

/*---------------------------------------------------------------------------*/

static void i_skip_blanks(NPText *t)
{
    int c;
    for (;;)
    {
        c = i_peekc(t);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
            i_getc(t);
        else
            return;
    }
}

/*---------------------------------------------------------------------------*/

/* A number's characters, after blanks (Read stops at a blank or the line's end) */
static int i_token(NPText *t, char *b, int size)
{
    int n = 0, c;
    i_skip_blanks(t);
    for (;;)
    {
        c = i_peekc(t);
        if (c == EOF || c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == 26)
            break;
        if (n < size - 1)
            b[n++] = (char)c;
        i_getc(t);
    }
    b[n] = '\0';
    return n;
}

/*---------------------------------------------------------------------------*/

int64_t np_read_int(NPText *t)
{
    char b[64], *end;
    long long v;
    if (t->mode != 1)
    {
        i_err(t->mode == 0 ? 103 : 104);
        return 0;
    }
    if (i_token(t, b, sizeof(b)) == 0)
        return 0;
    if (b[0] == '$')
        v = strtoll(b + 1, &end, 16);
    else
        v = strtoll(b, &end, 10);
    if (*end != '\0')
        i_err(106);
    return (int64_t)v;
}

/*---------------------------------------------------------------------------*/

double np_read_real(NPText *t)
{
    char b[128], *end;
    double v;
    if (t->mode != 1)
    {
        i_err(t->mode == 0 ? 103 : 104);
        return 0;
    }
    if (i_token(t, b, sizeof(b)) == 0)
        return 0;
    v = strtod(b, &end);
    if (*end != '\0')
        i_err(106);
    return v;
}

/*---------------------------------------------------------------------------*/

uint8_t np_read_char(NPText *t)
{
    int c = i_getc(t);
    if (c == EOF)
        return 26;
    return (uint8_t)c;
}

/*---------------------------------------------------------------------------*/

/* A string: the rest of the line, not its end */
static int i_line(NPText *t, char *b, int size)
{
    int n = 0, c;
    for (;;)
    {
        c = i_peekc(t);
        if (c == EOF || c == '\n' || c == '\r' || c == 26)
            break;
        if (n < size)
            b[n++] = (char)c;
        i_getc(t);
    }
    return n;
}

/*---------------------------------------------------------------------------*/

void np_read_s(NPText *t, GxStr *s)
{

    {
        size_t cap = 256, n = 0;
        char *b = malloc(cap);
        int c;
        if (t->mode != 1)
        {
            free(b);
            i_err(t->mode == 0 ? 103 : 104);
            return;
        }
        for (;;)
        {
            c = i_peekc(t);
            if (c == EOF || c == '\n' || c == '\r' || c == 26)
                break;
            if (n == cap)
            {
                cap *= 2;
                b = realloc(b, cap);
            }
            b[n++] = (char)c;
            i_getc(t);
        }
        gx_sfree(s);
        *s = gx_snew(b, (int32_t)n);
        free(b);
    }
}

/*---------------------------------------------------------------------------*/

void np_read_ss(NPText *t, uint8_t *s, int32_t max)
{
    char b[256];
    int n;
    if (t->mode != 1)
    {
        i_err(t->mode == 0 ? 103 : 104);
        s[0] = 0;
        return;
    }
    n = i_line(t, b, max);
    memcpy(s + 1, b, (size_t)n);
    s[0] = (uint8_t)n;
}

/*---------------------------------------------------------------------------*/

void np_readln(NPText *t)
{
    int c;
    if (t->mode != 1)
    {
        i_err(t->mode == 0 ? 103 : 104);
        return;
    }
    for (;;)
    {
        c = i_getc(t);
        if (c == EOF || c == '\n')
            return;
        if (c == '\r')
        {
            if (i_peekc(t) == '\n')
                i_getc(t);
            return;
        }
    }
}

/*---------------------------------------------------------------------------*/
/* Typed and untyped files */

void np_fassign(NPFile *f, GxStr name)
{
    memset(f, 0, sizeof(*f));
    i_setname(f->name, name);
}

/*---------------------------------------------------------------------------*/

void np_freset(NPFile *f, int32_t recsize)
{
    if (f->f != NULL)
        fclose(f->f);
    f->f = i_open(f->name, "r+b");
    if (f->f == NULL)
        f->f = i_open(f->name, "rb");
    if (f->f == NULL)
    {
        f->mode = 0;
        i_err(i_errno());
        return;
    }
    f->mode = 1;
    f->recsize = recsize > 0 ? recsize : 1;
}

/*---------------------------------------------------------------------------*/

void np_frewrite(NPFile *f, int32_t recsize)
{
    if (f->f != NULL)
        fclose(f->f);
    f->f = i_open(f->name, "w+b");
    if (f->f == NULL)
    {
        f->mode = 0;
        i_err(i_errno());
        return;
    }
    f->mode = 1;
    f->recsize = recsize > 0 ? recsize : 1;
}

/*---------------------------------------------------------------------------*/

void np_fclose(NPFile *f)
{
    if (f->f == NULL)
    {
        i_err(103);
        return;
    }
    fclose(f->f);
    f->f = NULL;
    f->mode = 0;
}

/*---------------------------------------------------------------------------*/

void np_ferase(NPFile *f)
{
    if (remove(f->name) != 0)
        i_err(i_errno());
}

/*---------------------------------------------------------------------------*/

void np_frename(NPFile *f, GxStr name)
{
    char nn[1024];
    i_setname(nn, name);
    if (rename(f->name, nn) != 0)
        i_err(i_errno());
    else
        memcpy(f->name, nn, sizeof(nn));
}

/*---------------------------------------------------------------------------*/

void np_fwrite(NPFile *f, const void *rec)
{
    if (f->f == NULL)
    {
        i_err(103);
        return;
    }
    fseek(f->f, 0, SEEK_CUR);
    if (fwrite(rec, (size_t)f->recsize, 1, f->f) != 1)
        i_err(101);
}

/*---------------------------------------------------------------------------*/

void np_fread(NPFile *f, void *rec)
{
    if (f->f == NULL)
    {
        i_err(103);
        return;
    }
    fseek(f->f, 0, SEEK_CUR);
    if (fread(rec, (size_t)f->recsize, 1, f->f) != 1)
        i_err(100);
}

/*---------------------------------------------------------------------------*/

int64_t np_fsize(NPFile *f)
{
    long cur, end;
    if (f->f == NULL)
    {
        i_err(103);
        return 0;
    }
    cur = ftell(f->f);
    fseek(f->f, 0, SEEK_END);
    end = ftell(f->f);
    fseek(f->f, cur, SEEK_SET);
    return (int64_t)end / f->recsize;
}

/*---------------------------------------------------------------------------*/

int64_t np_fpos(NPFile *f)
{
    if (f->f == NULL)
    {
        i_err(103);
        return 0;
    }
    return (int64_t)ftell(f->f) / f->recsize;
}

/*---------------------------------------------------------------------------*/

int np_feof(NPFile *f)
{
    if (f->f == NULL)
    {
        i_err(103);
        return 1;
    }
    return np_fpos(f) >= np_fsize(f);
}

/*---------------------------------------------------------------------------*/

void np_fseek(NPFile *f, int64_t n)
{
    if (f->f == NULL)
    {
        i_err(103);
        return;
    }
    if (fseek(f->f, (long)(n * f->recsize), SEEK_SET) != 0)
        i_err(100);
}

/*---------------------------------------------------------------------------*/

void np_blockread(NPFile *f, void *buf, int32_t count, int32_t *result)
{
    size_t got;
    if (f->f == NULL)
    {
        i_err(103);
        return;
    }
    fseek(f->f, 0, SEEK_CUR);
    got = fread(buf, (size_t)f->recsize, (size_t)count, f->f);
    if (result != NULL)
        *result = (int32_t)got;
    else if ((int32_t)got != count)
        i_err(100);
}

/*---------------------------------------------------------------------------*/

void np_blockwrite(NPFile *f, const void *buf, int32_t count, int32_t *result)
{
    size_t put;
    if (f->f == NULL)
    {
        i_err(103);
        return;
    }
    fseek(f->f, 0, SEEK_CUR);
    put = fwrite(buf, (size_t)f->recsize, (size_t)count, f->f);
    if (result != NULL)
        *result = (int32_t)put;
    else if ((int32_t)put != count)
        i_err(101);
}

/*---------------------------------------------------------------------------*/
/* Str and Val */

static GxStr i_padded(const char *b, int n, int32_t w)
{
    if (w > n)
    {
        char *p = malloc((size_t)w);
        GxStr s;
        memset(p, ' ', (size_t)(w - n));
        memcpy(p + w - n, b, (size_t)n);
        s = gx_snew(p, w);
        free(p);
        return s;
    }
    return gx_snew(b, n);
}

/*---------------------------------------------------------------------------*/

GxStr np_str_int(int64_t v, int32_t w)
{
    char b[32];
    int n = snprintf(b, sizeof(b), "%lld", (long long)v);
    return i_padded(b, n, w);
}

/*---------------------------------------------------------------------------*/

GxStr np_str_uint(uint64_t v, int32_t w)
{
    char b[32];
    int n = snprintf(b, sizeof(b), "%llu", (unsigned long long)v);
    return i_padded(b, n, w);
}

/*---------------------------------------------------------------------------*/

GxStr np_str_real(double v, int32_t w, int32_t d, int32_t style)
{
    char b[128];
    int n = i_real_text(b, sizeof(b), v, w, d, style);
    return i_padded(b, n, w);
}

/*---------------------------------------------------------------------------*/

void np_val_int(GxStr s, int64_t *v, int32_t *code)
{
    const char *p = s != NULL ? s->s : "";
    const char *start = p;
    int neg = 0, any = 0, base = 10;
    uint64_t x = 0;
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == '+' || *p == '-')
        neg = *p++ == '-';
    if (*p == '$')
        base = 16, p++;
    else if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
        base = 16, p += 2;
    for (;;)
    {
        int d;
        char c = *p;
        if (c >= '0' && c <= '9')
            d = c - '0';
        else if (base == 16 && c >= 'a' && c <= 'f')
            d = c - 'a' + 10;
        else if (base == 16 && c >= 'A' && c <= 'F')
            d = c - 'A' + 10;
        else
            break;
        x = x * (uint64_t)base + (uint64_t)d;
        any = 1;
        p++;
    }
    if (!any || *p != '\0')
    {
        *v = 0;
        *code = (int32_t)(p - start) + 1;
        return;
    }
    *v = neg ? -(int64_t)x : (int64_t)x;
    *code = 0;
}

/*---------------------------------------------------------------------------*/

void np_val_real(GxStr s, double *v, int32_t *code)
{
    const char *p = s != NULL ? s->s : "";
    char *end;
    const char *q = p;
    while (*q == ' ' || *q == '\t')
        q++;
    *v = strtod(q, &end);
    if (end == q || *end != '\0')
    {
        *v = 0;
        *code = (int32_t)(end - p) + 1;
        return;
    }
    *code = 0;
}

/*---------------------------------------------------------------------------*/

void np_ftruncate(NPFile *f)
{
    long pos;
    int r;
    if (f->f == NULL)
    {
        i_err(103);
        return;
    }
    fflush(f->f);
    pos = ftell(f->f);
#if defined(_WIN32)
    r = _chsize_s(_fileno(f->f), (__int64)pos);
#else
    r = ftruncate(fileno(f->f), (off_t)pos);
#endif
    if (r != 0)
        i_err(i_errno());
}

/*---------------------------------------------------------------------------*/
/* ChDir, MkDir, RmDir (npdos.c does the work) */

int32_t np_dos_chdir(uint8_t *path);
int32_t np_dos_mkdir(uint8_t *path);
int32_t np_dos_rmdir(uint8_t *path);

void np_chdir(GxStr dir)
{
    char n[1024];
    int32_t e;
    i_setname(n, dir);
    e = np_dos_chdir((uint8_t *)n);
    if (e != 0)
        i_err(e);
}

void np_mkdir(GxStr dir)
{
    char n[1024];
    int32_t e;
    i_setname(n, dir);
    e = np_dos_mkdir((uint8_t *)n);
    if (e != 0)
        i_err(e);
}

void np_rmdir(GxStr dir)
{
    char n[1024];
    int32_t e;
    i_setname(n, dir);
    e = np_dos_rmdir((uint8_t *)n);
    if (e != 0)
        i_err(e);
}

/*---------------------------------------------------------------------------*/

/* WriteStr's text: what Write writes to the text np_writestr_begin makes, np_writestr_end's
   string (one at a time) */
static _Thread_local char *i_wsbuf;
static _Thread_local size_t i_wslen, i_wscap;

static void i_wsput(const char *s, intptr_t n)
{
    if (i_wslen + (size_t)n > i_wscap)
    {
        size_t cap = (i_wslen + (size_t)n) * 2 + 64;
        char *nb = realloc(i_wsbuf, cap);
        if (nb == NULL)
            return;
        i_wsbuf = nb;
        i_wscap = cap;
    }
    memcpy(i_wsbuf + i_wslen, s, (size_t)n);
    i_wslen += (size_t)n;
}

/* ReadStr's text: read from a string's characters (one at a time) */
static _Thread_local GxStr i_rsstr;
static _Thread_local int32_t i_rspos;

static int32_t i_rsget(void)
{
    if (i_rspos >= np_slen(i_rsstr))
        return -1;
    return (uint8_t)gx_cstr(i_rsstr)[i_rspos++];
}

void np_readstr_begin(NPText *t, GxStr s)
{
    memset(t, 0, sizeof(*t));
    gx_sset(&i_rsstr, s);
    i_rspos = 0;
    np_text_hook(t, NULL, (void *)i_rsget);
}

void np_writestr_begin(NPText *t)
{
    memset(t, 0, sizeof(*t));
    np_text_hook(t, (void *)i_wsput, NULL);
    i_wslen = 0;
}

GxStr np_writestr_end(NPText *t)
{
    (void)t;
    return gx_snew(i_wsbuf != NULL ? i_wsbuf : "", (int32_t)i_wslen);
}

/*---------------------------------------------------------------------------*/

void np_text_hook(NPText *t, void *put, void *get)
{
    t->put = (void (*)(const char *, intptr_t))put;
    t->get = (int32_t (*)(void))get;
    t->peek = -1;
    if (put != NULL && t->mode == 0)
        t->mode = 2;
    if (get != NULL && t->mode == 0)
        t->mode = 1;
}

/*---------------------------------------------------------------------------*/

void np_text_events(NPText *t, void *event)
{
    t->event = (void (*)(int32_t))event;
    t->mode = 0;
}
