/*
 * AES-X
 * gxrt: Print to the console and to files, file numbers, the file system
 *
 * Files hold UTF-8 and end lines with CR LF, as VB6's do (but in ANSI).
 *
 * Lock and Unlock (A13 V5) are the system's locks of a file's bytes: other programs'
 * (off Windows only those that ask for one too); the web and TOS have none.
 *
 * On GemX file names are case-insensitive: Dir$ matches them in any case.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#include <io.h>
#include <direct.h>
#else
#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <unistd.h>
#if defined(__MINT__)
#include <osbind.h>
#endif
#endif

#define i_MAXFILES 512

typedef struct _file_t i_File;
struct _file_t
{
    FILE *f;
    int32_t mode;
    int32_t col;
    int32_t reclen;
    int32_t width; /* Width #: characters a line, 0 any */
};

static i_File i_FILES[i_MAXFILES];
static int32_t i_CONSOLE_COL = 0;
static char *i_CAP = NULL; /* channel -1: what obj.Print prints */
static int32_t i_CAPLEN = 0;
static int32_t i_CAPCOL = 0;

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
static wchar_t *i_wide(GxStr s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, gx_cstr(s), -1, NULL, 0);
    wchar_t *w = i_alloc((size_t)(n + 1) * sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, gx_cstr(s), -1, w, n);
    return w;
}

/*---------------------------------------------------------------------------*/

static GxStr i_utf8(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *b = i_alloc((size_t)n + 1);
    GxStr s;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, b, n, NULL, NULL);
    s = gx_snew(b, (int32_t)strlen(b));
    free(b);
    return s;
}
#endif

/*---------------------------------------------------------------------------*/

#if !defined(_WIN32)
/* A path for Linux: VB6's '\\' is '/' (programs written for Windows name files so) */
static const char *i_sys(GxStr path, char *buf, size_t n)
{
    size_t i;
    snprintf(buf, n, "%s", gx_cstr(path));
    for (i = 0; buf[i] != '\0'; ++i)
    {
        if (buf[i] == '\\')
            buf[i] = '/';
    }
    return buf;
}
#endif

/*---------------------------------------------------------------------------*/

static FILE *i_fopen(GxStr path, const char *mode)
{
#if defined(_WIN32)
    wchar_t *w = i_wide(path), wm[8];
    FILE *f;
    MultiByteToWideChar(CP_UTF8, 0, mode, -1, wm, 8);
    f = _wfopen(w, wm);
    free(w);
    return f;
#else
    char b[4096];
    return fopen(i_sys(path, b, sizeof(b)), mode);
#endif
}

/*---------------------------------------------------------------------------*/

static int i_exists(GxStr path)
{
    FILE *f = i_fopen(path, "rb");
    if (f == NULL)
        return 0;
    fclose(f);
    return 1;
}

/*---------------------------------------------------------------------------*/

static i_File *i_file(int32_t n)
{
    if (n < 1 || n >= i_MAXFILES)
        gx_err(52);
    if (i_FILES[n].f == NULL)
        gx_err(52);
    return &i_FILES[n];
}

/*---------------------------------------------------------------------------*/

void gx_open(GxStr path, int32_t mode, int32_t n, int32_t reclen)
{
    const char *m;
    FILE *f;
    if (n < 1 || n >= i_MAXFILES)
        gx_err(52);
    if (i_FILES[n].f != NULL)
        gx_err(55);
    if (path == NULL)
        gx_err(75);
    switch (mode)
    {
    case 1:
        m = "rb";
        break;
    case 2:
        m = "wb";
        break;
    case 8:
        m = "ab";
        break;
    default:
        /* Binary and Random: read and write, made when missing */
        m = i_exists(path) ? "r+b" : "w+b";
        break;
    }
    f = i_fopen(path, m);
    if (f == NULL)
        gx_err(errno == ENOENT ? (mode == 1 ? 53 : 76) : 75);
    i_FILES[n].f = f;
    i_FILES[n].mode = mode;
    i_FILES[n].col = 0;
    i_FILES[n].reclen = reclen > 0 ? reclen : 128;
}

/*---------------------------------------------------------------------------*/

void gx_close(int32_t n)
{
    i_File *fl = i_file(n);
    fclose(fl->f);
    memset(fl, 0, sizeof(i_File));
}

/*---------------------------------------------------------------------------*/

void gx_closeall(void)
{
    int32_t n;
    for (n = 1; n < i_MAXFILES; ++n)
    {
        if (i_FILES[n].f != NULL)
            gx_close(n);
    }
}

/*---------------------------------------------------------------------------*/

void i_files_end(void)
{
    gx_closeall();
    fflush(stdout);
}

/*---------------------------------------------------------------------------*/

int16_t gx_freefile(void)
{
    int32_t n;
    for (n = 1; n < 256; ++n)
    {
        if (i_FILES[n].f == NULL)
            return (int16_t)n;
    }
    gx_err(67);
}

/*---------------------------------------------------------------------------*/

static int64_t i_size(FILE *f)
{
    long at = ftell(f), end;
    fseek(f, 0, SEEK_END);
    end = ftell(f);
    fseek(f, at, SEEK_SET);
    return end;
}

/*---------------------------------------------------------------------------*/

gxbool gx_eof(int32_t n)
{
    i_File *fl = i_file(n);
    int c;
    if (fl->mode != 1)
        return GX_B(ftell(fl->f) >= i_size(fl->f));
    c = fgetc(fl->f);
    if (c == EOF)
        return -1;
    ungetc(c, fl->f);
    return 0;
}

/*---------------------------------------------------------------------------*/

int32_t gx_lof(int32_t n)
{
    i_File *fl = i_file(n);
    fflush(fl->f);
    return (int32_t)i_size(fl->f);
}

/*---------------------------------------------------------------------------*/

int32_t gx_loc(int32_t n)
{
    i_File *fl = i_file(n);
    long at = ftell(fl->f);
    if (fl->mode == 4)
        return (int32_t)(at / fl->reclen);
    return (int32_t)at;
}

/*---------------------------------------------------------------------------*/

int32_t gx_seekpos(int32_t n)
{
    i_File *fl = i_file(n);
    long at = ftell(fl->f);
    if (fl->mode == 4)
        return (int32_t)(at / fl->reclen) + 1;
    return (int32_t)at + 1;
}

/*---------------------------------------------------------------------------*/

static void i_goto(i_File *fl, int32_t pos)
{
    int64_t at;
    if (pos <= 0)
        gx_err(63);
    at = fl->mode == 4 ? (int64_t)(pos - 1) * fl->reclen : (int64_t)pos - 1;
    fflush(fl->f);
    fseek(fl->f, (long)at, SEEK_SET);
}

/*---------------------------------------------------------------------------*/

void gx_seek(int32_t n, int32_t pos)
{
    i_goto(i_file(n), pos);
}

/*===========================================================================*/
/* Print                                                                     */
/*===========================================================================*/

static void i_out(int32_t ch, const char *s, int32_t len, int32_t nch);

/* Width #n, w (A13 V5): text without a line's end that does not fit its line goes on the next, more than a line of
 * it in lines */
static void i_out_wrapped(i_File *fl, int32_t ch, const char *s, int32_t len, int32_t nch)
{
    int32_t w = fl->width;
    fl->width = 0;
    if (fl->col > 0 && fl->col + nch > w)
        i_out(ch, "\r\n", 2, 0);
    while (nch > w)
    {
        int32_t b = 0, k;
        for (k = 0; k < w; ++k)
        {
            uint32_t cp;
            b += i_decode(s + b, &cp);
        }
        i_out(ch, s, b, w);
        i_out(ch, "\r\n", 2, 0);
        s += b;
        len -= b;
        nch -= w;
    }
    i_out(ch, s, len, nch);
    fl->width = w;
}

/*---------------------------------------------------------------------------*/

static void i_out(int32_t ch, const char *s, int32_t len, int32_t nch)
{
    int32_t *col, i;
    if (ch > 0 && i_file(ch)->width > 0 && memchr(s, '\n', (size_t)len) == NULL)
    {
        i_out_wrapped(i_file(ch), ch, s, len, nch);
        return;
    }
    if (ch == 0)
    {
        fwrite(s, 1, (size_t)len, stdout);
        col = &i_CONSOLE_COL;
    }
    else if (ch < 0)
    {
        i_CAP = realloc(i_CAP, (size_t)(i_CAPLEN + len + 1));
        memcpy(i_CAP + i_CAPLEN, s, (size_t)len);
        i_CAPLEN += len;
        i_CAP[i_CAPLEN] = '\0';
        col = &i_CAPCOL;
    }
    else
    {
        i_File *fl = i_file(ch);
        if (fl->mode == 1)
            gx_err(54);
        if (fwrite(s, 1, (size_t)len, fl->f) != (size_t)len)
            gx_err(61);
        col = &fl->col;
    }
    for (i = len - 1; i >= 0 && s[i] != '\n'; --i)
        ;
    if (i >= 0)
        *col = i_nchars(s + i + 1, len - i - 1);
    else
        *col += nch;
}

/*---------------------------------------------------------------------------*/

static int32_t i_col(int32_t ch)
{
    return ch == 0 ? i_CONSOLE_COL : (ch < 0 ? i_CAPCOL : i_file(ch)->col);
}

/*---------------------------------------------------------------------------*/

/* obj.Print's text to obj.Print text, new line; the gathering starts again */
void gx_pr_to(GxObj *o, int32_t nl)
{
    GxStr s = gx_snew(i_CAP != NULL ? i_CAP : "", i_CAPLEN);
    GxVar args[2], r;
    i_CAPLEN = 0;
    i_CAPCOL = 0;
    args[0] = gx_vfroms(s);
    args[1] = gx_vfromb(nl ? -1 : 0);
    gx_sfree(&s);
    r = gx_ocall(o, "Print", GX_METHOD, 2, args);
    gx_vfree(&args[0]);
    gx_vfree(&r);
}

/*---------------------------------------------------------------------------*/

void gx_pr_s(int32_t ch, GxStr s)
{
    if (s != NULL)
        i_out(ch, s->s, s->len, gx_len(s));
    else if (ch > 0)
        i_file(ch);
}

/*---------------------------------------------------------------------------*/

/* Numbers print as Str gives them, and a space after */
static void i_prnum(int32_t ch, GxStr s)
{
    GxStr t = i_numout(s);
    gx_pr_s(ch, t);
    i_out(ch, " ", 1, 1);
    gx_sfree(&t);
}

/*---------------------------------------------------------------------------*/

void gx_pr_i(int32_t ch, int64_t n)
{
    i_prnum(ch, gx_istr(n));
}

/*---------------------------------------------------------------------------*/

void gx_pr_d(int32_t ch, double d)
{
    i_prnum(ch, gx_dstr(d));
}

/*---------------------------------------------------------------------------*/

void gx_pr_f(int32_t ch, float f)
{
    i_prnum(ch, gx_fstr(f));
}

/*---------------------------------------------------------------------------*/

void gx_pr_b(int32_t ch, gxbool b)
{
    if (b != 0)
        i_out(ch, "True", 4, 4);
    else
        i_out(ch, "False", 5, 5);
}

/*---------------------------------------------------------------------------*/

void gx_pr_date(int32_t ch, double d)
{
    GxStr s = gx_datestr(d);
    gx_pr_s(ch, s);
    gx_sfree(&s);
}

/*---------------------------------------------------------------------------*/

void gx_pr_cur(int32_t ch, int64_t c)
{
    i_prnum(ch, gx_curstr(c));
}

/*---------------------------------------------------------------------------*/

/* Empty prints nothing, Null "Null" */
void gx_pr_v(int32_t ch, GxVar v)
{
    switch (v.vt)
    {
    case GXV_EMPTY:
        if (ch > 0)
            i_file(ch);
        break;
    case GXV_NULL:
        i_out(ch, "Null", 4, 4);
        break;
    case GXV_STRING:
        gx_pr_s(ch, v.u.s);
        break;
    case GXV_SINGLE:
        gx_pr_f(ch, (float)v.u.d);
        break;
    case GXV_DOUBLE:
        gx_pr_d(ch, v.u.d);
        break;
    case GXV_DATE:
        gx_pr_date(ch, v.u.d);
        break;
    case GXV_CURRENCY:
        gx_pr_cur(ch, v.u.i);
        break;
    case GXV_BOOLEAN:
        gx_pr_b(ch, (gxbool)v.u.i);
        break;
    case GXV_ERROR:
    {
        GxStr s = gx_v2s(v);
        gx_pr_s(ch, s);
        gx_sfree(&s);
        break;
    }
    default:
        if (v.vt & GXV_ARRAY)
            gx_err(13);
        if (GXV_ISDEC(v.vt))
            i_prnum(ch, gx_v2s(v));
        else
            gx_pr_i(ch, v.u.i);
        break;
    }
}

/*---------------------------------------------------------------------------*/

/* Print zones are 14 columns wide */
void gx_pr_comma(int32_t ch)
{
    gx_pr_spc(ch, 14 - i_col(ch) % 14);
}

/*---------------------------------------------------------------------------*/

void gx_pr_spc(int32_t ch, int32_t n)
{
    while (n-- > 0)
        i_out(ch, " ", 1, 1);
}

/*---------------------------------------------------------------------------*/

void gx_pr_tab(int32_t ch, int32_t n)
{
    if (n < 1)
        n = 1;
    if (i_col(ch) > n - 1)
        gx_pr_nl(ch);
    gx_pr_spc(ch, n - 1 - i_col(ch));
}

/*---------------------------------------------------------------------------*/

void gx_pr_nl(int32_t ch)
{
    if (ch == 0)
        i_out(0, "\n", 1, 1);
    else
        i_out(ch, "\r\n", 2, 2);
}

/*===========================================================================*/
/* Write # and Input #                                                       */
/*===========================================================================*/

void gx_wr_s(int32_t ch, GxStr s)
{
    i_out(ch, "\"", 1, 1);
    gx_pr_s(ch, s);
    i_out(ch, "\"", 1, 1);
}

/*---------------------------------------------------------------------------*/

void gx_wr_i(int32_t ch, int64_t n)
{
    GxStr s = gx_istr(n);
    gx_pr_s(ch, s);
    gx_sfree(&s);
}

/*---------------------------------------------------------------------------*/

void gx_wr_d(int32_t ch, double d)
{
    GxStr s = i_dinv(d);
    gx_pr_s(ch, s);
    gx_sfree(&s);
}

/*---------------------------------------------------------------------------*/

void gx_wr_b(int32_t ch, gxbool b)
{
    if (b != 0)
        i_out(ch, "#TRUE#", 6, 6);
    else
        i_out(ch, "#FALSE#", 7, 7);
}

/*---------------------------------------------------------------------------*/

void gx_wr_date(int32_t ch, double d)
{
    GxStr s = i_datetext(d, 1);
    i_out(ch, "#", 1, 1);
    gx_pr_s(ch, s);
    i_out(ch, "#", 1, 1);
    gx_sfree(&s);
}

/*---------------------------------------------------------------------------*/

void gx_wr_v(int32_t ch, GxVar v)
{
    switch (v.vt)
    {
    case GXV_EMPTY:
        if (ch != 0)
            i_file(ch);
        break;
    case GXV_NULL:
        i_out(ch, "#NULL#", 6, 6);
        break;
    case GXV_STRING:
        gx_wr_s(ch, v.u.s);
        break;
    case GXV_SINGLE:
    case GXV_DOUBLE:
        gx_wr_d(ch, v.u.d);
        break;
    case GXV_CURRENCY:
        gx_wr_d(ch, (double)v.u.i / 10000.0);
        break;
    case GXV_DATE:
        gx_wr_date(ch, v.u.d);
        break;
    case GXV_BOOLEAN:
        gx_wr_b(ch, (gxbool)v.u.i);
        break;
    case GXV_ERROR:
    {
        char b[32];
        int n = snprintf(b, sizeof(b), "#ERROR %ld#", (long)gx_errcode(v));
        i_out(ch, b, n, n);
        break;
    }
    default:
        if (v.vt & GXV_ARRAY)
            gx_err(13);
        if (GXV_ISDEC(v.vt))
        {
            GxStr s = i_decstr(v);
            i_out(ch, gx_cstr(s), s->len, s->len);
            gx_sfree(&s);
            break;
        }
        gx_wr_i(ch, v.u.i);
        break;
    }
}

/*---------------------------------------------------------------------------*/

void gx_wr_sep(int32_t ch)
{
    i_out(ch, ",", 1, 1);
}

/*---------------------------------------------------------------------------*/

void gx_wr_nl(int32_t ch)
{
    gx_pr_nl(ch);
}

/*---------------------------------------------------------------------------*/

static FILE *i_input(int32_t ch)
{
    i_File *fl = i_file(ch);
    if (fl->mode != 1 && fl->mode != 32)
        gx_err(54);
    return fl->f;
}

/*---------------------------------------------------------------------------*/

/* After a field: its comma, or the end of its line */
static void i_field_end(FILE *f)
{
    int c = fgetc(f);
    while (c == ' ' || c == '\t')
        c = fgetc(f);
    if (c == '\r')
    {
        c = fgetc(f);
        if (c != '\n' && c != EOF)
            ungetc(c, f);
    }
    else if (c != ',' && c != '\n' && c != EOF)
    {
        ungetc(c, f);
    }
}

/*---------------------------------------------------------------------------*/

/* The next field of Write #: a quoted string or what stands before a comma or the line end */
GxStr gx_in_field(int32_t ch)
{
    FILE *f = i_input(ch);
    char *b = NULL;
    size_t n = 0, cap = 0;
    GxStr s;
    int c = fgetc(f);
    while (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        c = fgetc(f);
    if (c == EOF)
        gx_err(62);
    if (c == '"')
    {
        for (c = fgetc(f); c != EOF && c != '"'; c = fgetc(f))
        {
            if (n + 1 >= cap)
            {
                cap = cap ? cap * 2 : 64;
                b = realloc(b, cap);
            }
            b[n++] = (char)c;
        }
        i_field_end(f);
    }
    else
    {
        for (; c != EOF && c != ',' && c != '\r' && c != '\n'; c = fgetc(f))
        {
            if (n + 1 >= cap)
            {
                cap = cap ? cap * 2 : 64;
                b = realloc(b, cap);
            }
            b[n++] = (char)c;
        }
        while (n > 0 && (b[n - 1] == ' ' || b[n - 1] == '\t'))
            --n;
        if (c == '\r')
        {
            c = fgetc(f);
            if (c != '\n' && c != EOF)
                ungetc(c, f);
        }
    }
    s = gx_snew(b, (int32_t)n);
    free(b);
    return s;
}

/*---------------------------------------------------------------------------*/

double gx_in_d(int32_t ch)
{
    GxStr s = gx_in_field(ch);
    double d;
    if (s != NULL && strcmp(s->s, "#TRUE#") == 0)
        d = -1;
    else if (s != NULL && strcmp(s->s, "#FALSE#") == 0)
        d = 0;
    else
        d = gx_val(s);
    gx_sfree(&s);
    return d;
}

/*---------------------------------------------------------------------------*/

gxbool gx_in_b(int32_t ch)
{
    GxStr s = gx_in_field(ch);
    gxbool b;
    if (s != NULL && strcmp(s->s, "#TRUE#") == 0)
        b = -1;
    else if (s == NULL || strcmp(s->s, "#FALSE#") == 0)
        b = 0;
    else
        b = gx_s2bool(s);
    gx_sfree(&s);
    return b;
}

/*---------------------------------------------------------------------------*/

double gx_in_date(int32_t ch)
{
    GxStr s = gx_in_field(ch);
    double d;
    if (s != NULL && s->len > 2 && s->s[0] == '#' && s->s[s->len - 1] == '#')
    {
        GxStr in = gx_mid(s, 2, gx_len(s) - 2);
        d = gx_s2date(in);
        gx_sfree(&in);
    }
    else
    {
        d = gx_s2date(s);
    }
    gx_sfree(&s);
    return d;
}

/*---------------------------------------------------------------------------*/

/* Input # into a Variant: what Write # wrote, a number when it reads as one */
GxVar gx_in_v(int32_t ch)
{
    GxStr s = gx_in_field(ch);
    GxVar v;
    char *end;
    double d;
    memset(&v, 0, sizeof(v));
    if (s == NULL)
        return v;
    if (strcmp(s->s, "#NULL#") == 0)
        v = gx_vnull();
    else if (strcmp(s->s, "#TRUE#") == 0 || strcmp(s->s, "#FALSE#") == 0)
        v = gx_vfromb(GX_B(s->s[1] == 'T'));
    else if (strncmp(s->s, "#ERROR ", 7) == 0)
        v = gx_cverr((int32_t)strtol(s->s + 7, NULL, 10));
    else if (s->len > 2 && s->s[0] == '#' && s->s[s->len - 1] == '#')
    {
        GxStr in = gx_mid(s, 2, gx_len(s) - 2);
        v = gx_vfromd(gx_s2date(in), GXV_DATE);
        gx_sfree(&in);
    }
    else if ((d = strtod(s->s, &end)), *end == '\0' && end != s->s && strpbrk(s->s, "xXnNiI") == NULL)
        v = gx_vfromd(d, GXV_DOUBLE);
    else
        v = gx_vfroms(s);
    gx_sfree(&s);
    return v;
}

/*---------------------------------------------------------------------------*/

GxStr gx_lineinput(int32_t ch)
{
    FILE *f = i_input(ch);
    char *b = NULL;
    size_t n = 0, cap = 0;
    GxStr s;
    int c = fgetc(f);
    if (c == EOF)
        gx_err(62);
    for (; c != EOF && c != '\n'; c = fgetc(f))
    {
        if (n + 1 >= cap)
        {
            cap = cap ? cap * 2 : 128;
            b = realloc(b, cap);
        }
        b[n++] = (char)c;
    }
    if (n > 0 && b[n - 1] == '\r')
        --n;
    s = gx_snew(b, (int32_t)n);
    free(b);
    return s;
}

/*---------------------------------------------------------------------------*/

/* Input$(n, #f): n characters */
GxStr gx_inputn(int32_t n, int32_t ch)
{
    FILE *f = i_input(ch);
    char *b;
    int32_t got = 0, chars = 0;
    GxStr s;
    if (n < 0)
        gx_err(5);
    b = i_alloc((size_t)n * 4 + 1);
    while (chars < n)
    {
        int c = fgetc(f);
        if (c == EOF)
            gx_err(62);
        b[got++] = (char)c;
        /* the rest of a UTF-8 character */
        if ((c & 0xC0) == 0xC0)
        {
            int more = (c & 0xF0) == 0xF0 ? 3 : ((c & 0xE0) == 0xE0 ? 2 : 1);
            while (more-- > 0 && (c = fgetc(f)) != EOF)
                b[got++] = (char)c;
        }
        chars++;
    }
    s = gx_snew(b, got);
    free(b);
    return s;
}

/*===========================================================================*/
/* Get and Put                                                               */
/*===========================================================================*/

/* Channel -2 (A13 V5): a record in memory, LSet's of two Types -- what: 0 a new one, 1 from its start again */
static char *i_REC = NULL;
static int32_t i_RECLEN = 0, i_RECAT = 0, i_RECCAP = 0;

void gx_rec(int32_t what)
{
    i_RECAT = 0;
    if (what == 0)
        i_RECLEN = 0;
}

/*---------------------------------------------------------------------------*/

static FILE *i_binary(int32_t ch, int32_t pos)
{
    i_File *fl = i_file(ch);
    if (fl->mode != 32 && fl->mode != 4)
        gx_err(54);
    if (pos > 0)
        i_goto(fl, pos);
    else
        fflush(fl->f);
    return fl->f;
}

/*---------------------------------------------------------------------------*/

void gx_put(int32_t ch, int32_t pos, const void *p, int32_t size)
{
    FILE *f;
    if (ch == -2)
    {
        if (i_RECAT + size > i_RECCAP)
        {
            i_RECCAP = (i_RECAT + size) * 2;
            i_REC = realloc(i_REC, (size_t)i_RECCAP);
            if (i_REC == NULL)
                gx_err(7);
        }
        memcpy(i_REC + i_RECAT, p, (size_t)size);
        i_RECAT += size;
        if (i_RECAT > i_RECLEN)
            i_RECLEN = i_RECAT;
        return;
    }
    f = i_binary(ch, pos);
    if (fwrite(p, 1, (size_t)size, f) != (size_t)size)
        gx_err(61);
    fflush(f);
}

/*---------------------------------------------------------------------------*/

void gx_get(int32_t ch, int32_t pos, void *p, int32_t size)
{
    size_t got;
    if (ch == -2)
    {
        got = (size_t)(i_RECLEN - i_RECAT < size ? i_RECLEN - i_RECAT : size);
        memcpy(p, i_REC + i_RECAT, got);
        i_RECAT += (int32_t)got;
    }
    else
    {
        FILE *f = i_binary(ch, pos);
        got = fread(p, 1, (size_t)size, f);
    }
    /* Past the end: zeros, as VB6 leaves them */
    if (got < (size_t)size)
        memset((char *)p + got, 0, (size_t)size - got);
}

/*---------------------------------------------------------------------------*/

void gx_puts(int32_t ch, int32_t pos, GxStr s)
{
    gx_put(ch, pos, gx_cstr(s), s != NULL ? s->len : 0);
}

/*---------------------------------------------------------------------------*/

/* As many bytes as the string has */
void gx_gets(int32_t ch, int32_t pos, GxStr *s)
{
    int32_t len = *s != NULL ? (*s)->len : 0;
    char *b = i_alloc((size_t)len + 1);
    GxStr r;
    gx_get(ch, pos, b, len);
    r = gx_snew(b, len);
    free(b);
    gx_smove(s, &r);
}

/*---------------------------------------------------------------------------*/

/* A String * n: n bytes of its UTF-8, cut at a character or filled with spaces */
void gx_putfix(int32_t ch, int32_t pos, GxStr s, int32_t n)
{
    char *b = i_alloc((size_t)n + 1);
    int32_t len = s != NULL ? s->len : 0;
    if (len > n)
    {
        len = n;
        while (len > 0 && ((unsigned char)s->s[len] & 0xC0) == 0x80)
            len--;
    }
    memcpy(b, gx_cstr(s), (size_t)len);
    memset(b + len, ' ', (size_t)(n - len));
    gx_put(ch, pos, b, n);
    free(b);
}

/*---------------------------------------------------------------------------*/

void gx_getfix(int32_t ch, int32_t pos, GxStr *s, int32_t n)
{
    char *b = i_alloc((size_t)n + 1);
    GxStr r;
    gx_get(ch, pos, b, n);
    r = gx_snew(b, n);
    free(b);
    gx_smove(s, &r);
    gx_sfixed(s, n);
}

/*---------------------------------------------------------------------------*/

/* A String of a Type's record: two bytes of length, then the bytes */
void gx_putvs(int32_t ch, int32_t pos, GxStr s)
{
    int32_t len = s != NULL ? s->len : 0;
    uint16_t n = (uint16_t)(len > 65535 ? 65535 : len);
    gx_put(ch, pos, &n, 2);
    gx_put(ch, 0, gx_cstr(s), n);
}

/*---------------------------------------------------------------------------*/

void gx_getvs(int32_t ch, int32_t pos, GxStr *s)
{
    uint16_t n = 0;
    char *b;
    GxStr r;
    gx_get(ch, pos, &n, 2);
    b = i_alloc((size_t)n + 1);
    gx_get(ch, 0, b, n);
    r = gx_snew(b, n);
    free(b);
    gx_smove(s, &r);
}

/*---------------------------------------------------------------------------*/

static int64_t i_elements(GxArray *a)
{
    int64_t n = 1;
    int16_t i;
    if (a == NULL)
        gx_err(9);
    if (a->type == GXT_STRING || a->type == GXT_UDT || a->type == GXT_VARIANT || a->type == GXT_OBJECT)
        gx_err(13);
    for (i = 0; i < a->ndims; ++i)
        n *= a->dim[i].count;
    return n;
}

/*---------------------------------------------------------------------------*/

void gx_puta(int32_t ch, int32_t pos, GxArray *a)
{
    int64_t n = i_elements(a);
    gx_put(ch, pos, a->data, (int32_t)(n * a->elsize));
}

/*---------------------------------------------------------------------------*/

void gx_geta(int32_t ch, int32_t pos, GxArray *a)
{
    int64_t n = i_elements(a);
    gx_get(ch, pos, a->data, (int32_t)(n * a->elsize));
}

/*===========================================================================*/
/* Lock, Unlock and Width # (A13 V5)                                         */
/*===========================================================================*/

/* some 0: the whole file; else records (Random) or bytes from to to, from 1. on 0: Unlock */
void gx_lock(int32_t n, int32_t some, int32_t from, int32_t to, int32_t on)
{
    i_File *fl = i_file(n);
    int64_t at = 0, len = 0;
    if (some && (fl->mode == 4 || fl->mode == 32))
    {
        int32_t unit = fl->mode == 4 ? fl->reclen : 1;
        if (from < 1 || to < from)
            gx_err(63);
        at = (int64_t)(from - 1) * unit;
        len = (int64_t)(to - from + 1) * unit;
    }
    fflush(fl->f);
#if defined(_WIN32)
    {
        HANDLE h = (HANDLE)_get_osfhandle(_fileno(fl->f));
        OVERLAPPED o;
        DWORD lo = len == 0 ? 0xFFFFFFFFu : (DWORD)len, hi = len == 0 ? 0x7FFFFFFFu : (DWORD)(len >> 32);
        BOOL ok;
        memset(&o, 0, sizeof(o));
        o.Offset = (DWORD)at;
        o.OffsetHigh = (DWORD)(at >> 32);
        ok = on ? LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, lo, hi, &o) : UnlockFileEx(h, 0, lo, hi, &o);
        if (!ok)
            gx_err(70);
    }
#elif defined(__EMSCRIPTEN__) || defined(__MINT__)
    (void)at;
    (void)len;
    (void)on;
#else
    {
        /* a file opened for Input cannot have an exclusive lock: a shared one */
        struct flock k;
        memset(&k, 0, sizeof(k));
        k.l_type = (short)(!on ? F_UNLCK : (fl->mode == 1 ? F_RDLCK : F_WRLCK));
        k.l_whence = SEEK_SET;
        k.l_start = (off_t)at;
        k.l_len = (off_t)len;
        if (fcntl(fileno(fl->f), F_SETLK, &k) != 0)
            gx_err(70);
    }
#endif
}

/*---------------------------------------------------------------------------*/

void gx_width(int32_t n, int32_t width)
{
    i_File *fl = i_file(n);
    if (width < 0 || width > 255)
        gx_err(5);
    fl->width = width;
}

/*===========================================================================*/
/* The file system                                                           */
/*===========================================================================*/

#if defined(_WIN32)

static int i_winerr(void)
{
    switch (GetLastError())
    {
    case ERROR_FILE_NOT_FOUND:
        return 53;
    case ERROR_PATH_NOT_FOUND:
        return 76;
    case ERROR_ALREADY_EXISTS:
    case ERROR_FILE_EXISTS:
        return 58;
    case ERROR_ACCESS_DENIED:
    case ERROR_SHARING_VIOLATION:
        return 70;
    default:
        return 75;
    }
}

/*---------------------------------------------------------------------------*/

/* Kill takes wildcards */
void gx_kill(GxStr path)
{
    wchar_t *w = i_wide(path), *dir;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(w, &fd);
    int n = 0;
    size_t len;
    if (h == INVALID_HANDLE_VALUE)
    {
        free(w);
        gx_err(53);
    }
    /* The folder part of the pattern */
    len = wcslen(w);
    while (len > 0 && w[len - 1] != L'\\' && w[len - 1] != L'/' && w[len - 1] != L':')
        --len;
    dir = i_alloc((len + MAX_PATH + 2) * sizeof(wchar_t));
    do
    {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        {
            memcpy(dir, w, len * sizeof(wchar_t));
            wcscpy(dir + len, fd.cFileName);
            if (!DeleteFileW(dir))
            {
                FindClose(h);
                free(w);
                free(dir);
                gx_err(70);
            }
            n++;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    free(w);
    free(dir);
    if (n == 0)
        gx_err(53);
}

/*---------------------------------------------------------------------------*/

static int i_attrs(GxStr path, WIN32_FILE_ATTRIBUTE_DATA *a)
{
    wchar_t *w = i_wide(path);
    BOOL ok = GetFileAttributesExW(w, GetFileExInfoStandard, a);
    free(w);
    return ok != 0;
}

/*---------------------------------------------------------------------------*/

int32_t gx_filelen(GxStr path)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!i_attrs(path, &a))
        gx_err(53);
    return (int32_t)a.nFileSizeLow;
}

/*---------------------------------------------------------------------------*/

double gx_filedatetime(GxStr path)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    FILETIME local;
    SYSTEMTIME t;
    if (!i_attrs(path, &a))
        gx_err(53);
    FileTimeToLocalFileTime(&a.ftLastWriteTime, &local);
    FileTimeToSystemTime(&local, &t);
    return gx_dateserial(t.wYear, t.wMonth, t.wDay) + gx_timeserial(t.wHour, t.wMinute, t.wSecond);
}

/*---------------------------------------------------------------------------*/

void gx_filecopy(GxStr from, GxStr to)
{
    wchar_t *a = i_wide(from), *b = i_wide(to);
    BOOL ok = CopyFileW(a, b, FALSE);
    free(a);
    free(b);
    if (!ok)
        gx_err(i_winerr());
}

/*---------------------------------------------------------------------------*/

void gx_name(GxStr from, GxStr to)
{
    wchar_t *a = i_wide(from), *b = i_wide(to);
    BOOL ok = MoveFileW(a, b);
    free(a);
    free(b);
    if (!ok)
        gx_err(i_winerr());
}

/*---------------------------------------------------------------------------*/

void gx_mkdir(GxStr path)
{
    wchar_t *w = i_wide(path);
    BOOL ok = CreateDirectoryW(w, NULL);
    free(w);
    if (!ok)
        gx_err(75);
}

/*---------------------------------------------------------------------------*/

void gx_rmdir(GxStr path)
{
    wchar_t *w = i_wide(path);
    BOOL ok = RemoveDirectoryW(w);
    free(w);
    if (!ok)
        gx_err(75);
}

/*---------------------------------------------------------------------------*/

void gx_chdir(GxStr path)
{
    wchar_t *w = i_wide(path);
    BOOL ok = SetCurrentDirectoryW(w);
    free(w);
    if (!ok)
        gx_err(76);
}

/*---------------------------------------------------------------------------*/

GxStr gx_curdir(void)
{
    wchar_t w[MAX_PATH + 1];
    GetCurrentDirectoryW(MAX_PATH, w);
    return i_utf8(w);
}

/*---------------------------------------------------------------------------*/

static HANDLE i_DIR = INVALID_HANDLE_VALUE;
static int32_t i_DIRATTR = 0;

/* vbNormal 0, vbHidden 2, vbSystem 4, vbVolume 8, vbDirectory 16 */
static int i_dir_takes(const WIN32_FIND_DATAW *fd)
{
    DWORD a = fd->dwFileAttributes;
    if (wcscmp(fd->cFileName, L".") == 0 || wcscmp(fd->cFileName, L"..") == 0)
        return 0;
    if ((a & FILE_ATTRIBUTE_DIRECTORY) && !(i_DIRATTR & 16))
        return 0;
    if ((a & FILE_ATTRIBUTE_HIDDEN) && !(i_DIRATTR & 2))
        return 0;
    if ((a & FILE_ATTRIBUTE_SYSTEM) && !(i_DIRATTR & 4))
        return 0;
    return 1;
}

/*---------------------------------------------------------------------------*/

static GxStr i_dir_next(int first, WIN32_FIND_DATAW *fd)
{
    for (;;)
    {
        if (!first && !FindNextFileW(i_DIR, fd))
        {
            FindClose(i_DIR);
            i_DIR = INVALID_HANDLE_VALUE;
            return NULL;
        }
        first = 0;
        if (i_dir_takes(fd))
            return i_utf8(fd->cFileName);
    }
}

/*---------------------------------------------------------------------------*/

GxStr gx_dir(GxStr pattern, int32_t attr)
{
    WIN32_FIND_DATAW fd;
    wchar_t *w;
    if (i_DIR != INVALID_HANDLE_VALUE)
        FindClose(i_DIR);
    i_DIRATTR = attr;
    w = i_wide(pattern);
    i_DIR = FindFirstFileW(w, &fd);
    free(w);
    if (i_DIR == INVALID_HANDLE_VALUE)
        return NULL;
    return i_dir_next(1, &fd);
}

/*---------------------------------------------------------------------------*/

GxStr gx_dir0(void)
{
    WIN32_FIND_DATAW fd;
    if (i_DIR == INVALID_HANDLE_VALUE)
        gx_err(5);
    return i_dir_next(0, &fd);
}

/*---------------------------------------------------------------------------*/

/* GetAttr (A13 V5): vbReadOnly 1, vbHidden 2, vbSystem 4, vbDirectory 16, vbArchive 32 -- Windows's own bits */
int16_t gx_getattr(GxStr path)
{
    wchar_t *w = i_wide(path);
    DWORD a = GetFileAttributesW(w);
    free(w);
    if (a == INVALID_FILE_ATTRIBUTES)
        gx_err(i_winerr() == 76 ? 76 : 53);
    return (int16_t)(a & 0x37);
}

/*---------------------------------------------------------------------------*/

void gx_setattr(GxStr path, int32_t attr)
{
    wchar_t *w;
    DWORD was;
    BOOL ok;
    if (attr & ~0x27)
        gx_err(5);
    w = i_wide(path);
    was = GetFileAttributesW(w);
    ok = was != INVALID_FILE_ATTRIBUTES && SetFileAttributesW(w, attr != 0 ? (DWORD)attr : FILE_ATTRIBUTE_NORMAL);
    free(w);
    if (!ok)
        gx_err(i_winerr());
}

/*---------------------------------------------------------------------------*/

/* ChDrive: the first letter's drive; "" none */
void gx_chdrive(GxStr drive)
{
    int c;
    if (drive == NULL)
        return;
    c = drive->s[0] | 0x20;
    if (c < 'a' || c > 'z')
        gx_err(5);
    if (_chdrive(c - 'a' + 1) != 0)
        gx_err(68);
}

#else

/* A file, not a folder (remove would take an empty one) */
static int i_isfile(const char *path)
{
    struct stat st;
    return lstat(path, &st) == 0 && !S_ISDIR(st.st_mode);
}

/* Kill path, or a pattern (* and ? in its name): its files, not its folders nor (as Dir) the hidden ones; none is
 * error 53. The names are read first: a folder is not read while its files go. */
void gx_kill(GxStr path)
{
    char b[4096], pat[1024], full[5200];
    const char *p = i_sys(path, b, sizeof(b)), *slash = strrchr(p, '/'), *name = slash != NULL ? slash + 1 : p, *q;
    char **names = NULL;
    struct dirent *e;
    size_t n = 0, cap = 0, i, k = 0;
    DIR *d;
    int bad = 0;
    if (strpbrk(name, "*?") == NULL)
    {
        if (!i_isfile(p))
            gx_err(53);
        if (unlink(p) != 0)
            gx_err(70);
        return;
    }
    if (strcmp(name, "*.*") == 0)
        name = "*";
    for (q = name; *q != '\0' && k + 3 < sizeof(pat); ++q)
    {
        if (*q == '[')                      /* (a letter here, as on Windows) */
            pat[k++] = '\\';
        pat[k++] = *q;
    }
    pat[k] = '\0';
    if (*q != '\0')
        gx_err(52);                         /* (never a shorter pattern than the one given) */
    if (slash != NULL)
        b[slash - b + 1] = '\0';            /* the folder, with its / */
    else
        b[0] = '\0';
    d = opendir(b[0] != '\0' ? b : ".");
    while (d != NULL && (e = readdir(d)) != NULL)
    {
#if defined(GX_ATARI)
        if (e->d_name[0] == '.' || fnmatch(pat, e->d_name, FNM_CASEFOLD) != 0)
#else
        if (e->d_name[0] == '.' || fnmatch(pat, e->d_name, 0) != 0)
#endif
            continue;
        snprintf(full, sizeof(full), "%s%s", b, e->d_name);
        if (!i_isfile(full))
            continue;
        if (n == cap)
        {
            char **more = realloc(names, (cap = cap * 2 + 16) * sizeof(*names));
            if (more == NULL)
                break;
            names = more;
        }
        if ((names[n] = strdup(full)) == NULL)
            break;
        ++n;
    }
    if (d != NULL)
        closedir(d);
    for (i = 0; i < n; ++i)
    {
        if (!bad && unlink(names[i]) != 0)
            bad = 1;
        free(names[i]);
    }
    free(names);
    if (n == 0 || bad)
        gx_err(n == 0 ? 53 : 70);
}

int32_t gx_filelen(GxStr path)
{
    char b[4096];
    struct stat st;
    if (stat(i_sys(path, b, sizeof(b)), &st) != 0)
        gx_err(53);
    return (int32_t)st.st_size;
}

double gx_filedatetime(GxStr path)
{
    char b[4096];
    struct stat st;
    struct tm tm;
    if (stat(i_sys(path, b, sizeof(b)), &st) != 0)
        gx_err(53);
    localtime_r(&st.st_mtime, &tm);
    return gx_dateserial(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday) + gx_timeserial(tm.tm_hour, tm.tm_min, tm.tm_sec);
}

void gx_filecopy(GxStr from, GxStr to)
{
    char pa[4096], pb[4096];
    FILE *a = fopen(i_sys(from, pa, sizeof(pa)), "rb"), *b;
    char buf[8192];
    size_t n;
    if (a == NULL)
        gx_err(53);
    b = fopen(i_sys(to, pb, sizeof(pb)), "wb");
    if (b == NULL)
    {
        fclose(a);
        gx_err(75);
    }
    while ((n = fread(buf, 1, sizeof(buf), a)) > 0)
        fwrite(buf, 1, n, b);
    fclose(a);
    fclose(b);
}

void gx_name(GxStr from, GxStr to)
{
    char pa[4096], pb[4096];
    if (rename(i_sys(from, pa, sizeof(pa)), i_sys(to, pb, sizeof(pb))) != 0)
        gx_err(errno == ENOENT ? 53 : 75);
}

void gx_mkdir(GxStr path)
{
    char b[4096];
    if (mkdir(i_sys(path, b, sizeof(b)), 0777) != 0)
        gx_err(75);
}

void gx_rmdir(GxStr path)
{
    char b[4096];
    if (rmdir(i_sys(path, b, sizeof(b))) != 0)
        gx_err(75);
}

void gx_chdir(GxStr path)
{
    char b[4096];
    if (chdir(i_sys(path, b, sizeof(b))) != 0)
        gx_err(76);
}

GxStr gx_curdir(void)
{
    char b[4096];
    if (getcwd(b, sizeof(b)) == NULL)
        gx_err(75);
    return gx_snew(b, (int32_t)strlen(b));
}

static DIR *i_DIR = NULL;
static char i_DIRPAT[1024];
static int32_t i_DIRATTR = 0;
#if !defined(DT_DIR)
static char i_DIRDIR[1024];   /* (its folder: TOS, whose entries have no d_type) */
#endif

static GxStr i_dir_next(void)
{
    struct dirent *e;
    while (i_DIR != NULL && (e = readdir(i_DIR)) != NULL)
    {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
#if defined(DT_DIR)
        if (e->d_type == DT_DIR && !(i_DIRATTR & 16))
            continue;
#else
        /* (TOS's MiNTLib: no d_type -- the entry's own stat) */
        {
            char full[1400];
            struct stat st;
            snprintf(full, sizeof(full), "%s/%s", i_DIRDIR, e->d_name);
            if (stat(full, &st) == 0 && S_ISDIR(st.st_mode) && !(i_DIRATTR & 16))
                continue;
        }
#endif
        /* Hidden: a name that starts with '.' (vbHidden shows them) */
        if (e->d_name[0] == '.' && !(i_DIRATTR & 2))
            continue;
#if defined(GX_ATARI)
        if (fnmatch(i_DIRPAT, e->d_name, FNM_CASEFOLD) == 0)
#else
        if (fnmatch(i_DIRPAT, e->d_name, 0) == 0)
#endif
            return gx_snew(e->d_name, (int32_t)strlen(e->d_name));
    }
    if (i_DIR != NULL)
        closedir(i_DIR);
    i_DIR = NULL;
    return NULL;
}

GxStr gx_dir(GxStr pattern, int32_t attr)
{
    char b[4096];
    const char *p = i_sys(pattern, b, sizeof(b)), *slash = strrchr(p, '/');
    char dir[1024];
    if (i_DIR != NULL)
        closedir(i_DIR);
    i_DIRATTR = attr;
    if (slash != NULL)
    {
        snprintf(dir, sizeof(dir), "%.*s", (int)(slash - p), p);
        snprintf(i_DIRPAT, sizeof(i_DIRPAT), "%s", slash + 1);
        if (slash == p)
            snprintf(dir, sizeof(dir), "/");
    }
    else
    {
        snprintf(dir, sizeof(dir), ".");
        snprintf(i_DIRPAT, sizeof(i_DIRPAT), "%s", p);
    }
    /* VB6's "*.*" is every file, with a dot or not */
    if (strcmp(i_DIRPAT, "*.*") == 0)
        snprintf(i_DIRPAT, sizeof(i_DIRPAT), "*");
    i_DIR = opendir(dir);
#if !defined(DT_DIR)
    snprintf(i_DIRDIR, sizeof(i_DIRDIR), "%s", dir);
#endif
    return i_dir_next();
}

GxStr gx_dir0(void)
{
    if (i_DIR == NULL)
        gx_err(5);
    return i_dir_next();
}

/* GetAttr (A13 V5): a folder, one nobody may write read-only, one whose name starts with '.' hidden */
int16_t gx_getattr(GxStr path)
{
    char b[4096];
    const char *p = i_sys(path, b, sizeof(b)), *name = p, *q;
    struct stat st;
    int a = 0;
    if (stat(p, &st) != 0)
        gx_err(53);
    for (q = p; *q != '\0'; ++q)
    {
        if (*q == '/' && q[1] != '\0' && q[1] != '/')
            name = q + 1;
    }
    if ((st.st_mode & (S_IWUSR | S_IWGRP | S_IWOTH)) == 0)
        a |= 1;
    if (name[0] == '.' && name[1] != '\0' && name[1] != '/' && strcmp(name, "..") != 0)
        a |= 2;
    if (S_ISDIR(st.st_mode))
        a |= 16;
    return (int16_t)a;
}

/* SetAttr: vbReadOnly is the file's write bits; Unix has no others (they are taken and change nothing) */
void gx_setattr(GxStr path, int32_t attr)
{
    char b[4096];
    const char *p = i_sys(path, b, sizeof(b));
    struct stat st;
    mode_t m;
    if (attr & ~0x27)
        gx_err(5);
    if (stat(p, &st) != 0)
        gx_err(53);
    m = st.st_mode & 07777;
    m = (attr & 1) ? m & ~(mode_t)(S_IWUSR | S_IWGRP | S_IWOTH) : m | S_IWUSR;
    if (m != (st.st_mode & 07777) && chmod(p, m) != 0)
        gx_err(70);
}

/* ChDrive: TOS's drives; elsewhere there are none, and ChDrive App.Path changes nothing */
void gx_chdrive(GxStr drive)
{
#if defined(__MINT__)
    const char *p = gx_cstr(drive);
    int c;
    if (p[0] == '/' && p[1] != '\0' && (p[2] == '/' || p[2] == '\0'))
        ++p;                                /* (/d/DIR, MiNTLib's D:\\DIR) */
    c = p[0] | 0x20;
    if (c >= 'a' && c <= 'z')
        Dsetdrv(c - 'a');
#else
    (void)drive;
#endif
}

#endif
