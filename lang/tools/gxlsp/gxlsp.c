/*
 * AES-X
 * gxlsp: a language server (LSP, over stdin and stdout) for gxPascal and gxBasic programs (A12)
 *
 *   gxlsp --pascal [-T target] [-I <dir>]... [-F <dir>]... [-D name]... [-U name]... [-M mode] <program.dpr>
 *   gxlsp --basic [-T target] [-D name[=value]]... <module.bas|.cls|.frm|.ctl|.xfm>...
 *
 * The options are gxpascal's and gxbasic's own.  A Basic form's .xfm is the one beside its .frm, unless the
 * command line names one.  The editor's open files are what the compilers read, saved or not.
 *
 * Gives: diagnostics (the compiler's errors and warnings, after each change), completion (the names the place
 * sees, as they were declared; after a dot the members), signature help (the routine whose call the caret is in,
 * its overloads, the argument the caret is at; the built-ins' too) and go to definition.  Positions are UTF-8's
 * (positionEncoding utf-8) when the client offers it, otherwise UTF-16's, as LSP's default.
 */
#include <gxbasic/gxbasic.h>
#include <gxpascal/gxpascal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <limits.h>
#include <unistd.h>
#endif

/*---------------------------------------------------------------------------*/
/* Growing text */

typedef struct _text_t Text;
struct _text_t
{
    char *p;
    size_t len, cap;
};

static void t_addn(Text *t, const char *s, size_t n)
{
    if (t->len + n + 1 > t->cap)
    {
        size_t cap = t->cap ? t->cap * 2 : 256;
        while (cap < t->len + n + 1)
            cap *= 2;
        t->p = realloc(t->p, cap);
        if (t->p == NULL)
            abort();
        t->cap = cap;
    }
    memcpy(t->p + t->len, s, n);
    t->len += n;
    t->p[t->len] = '\0';
}

static void t_add(Text *t, const char *s)
{
    t_addn(t, s, strlen(s));
}

static void t_printf(Text *t, const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    t_addn(t, buf, n < 0 ? 0 : (size_t)n < sizeof(buf) ? (size_t)n : sizeof(buf) - 1);
}

/* A JSON string: "text", escaped */
static void t_json(Text *t, const char *s)
{
    t_add(t, "\"");
    for (; s != NULL && *s != '\0'; s++)
    {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\')
        {
            char e[3] = {'\\', (char)c, 0};
            t_add(t, e);
        }
        else if (c == '\n')
            t_add(t, "\\n");
        else if (c == '\r')
            t_add(t, "\\r");
        else if (c == '\t')
            t_add(t, "\\t");
        else if (c < 0x20)
            t_printf(t, "\\u%04x", c);
        else
            t_addn(t, s, 1);
    }
    t_add(t, "\"");
}

/*---------------------------------------------------------------------------*/
/* JSON values: what the client sends */

enum
{
    J_NULL,
    J_BOOL,
    J_NUM,
    J_STR,
    J_ARR,
    J_OBJ
};

typedef struct _json_t Json;
struct _json_t
{
    int t;
    double num;
    char *str;   /* J_STR; J_NUM's text too (an id as it came) */
    char *key;   /* a member's name */
    Json *child; /* J_ARR's, J_OBJ's */
    Json *next;
};

static void j_free(Json *j)
{
    while (j != NULL)
    {
        Json *n = j->next;
        j_free(j->child);
        free(j->str);
        free(j->key);
        free(j);
        j = n;
    }
}

static void j_space(const char **s)
{
    while (**s == ' ' || **s == '\t' || **s == '\r' || **s == '\n')
        (*s)++;
}

static void j_utf8(Text *t, unsigned cp)
{
    char b[4];
    if (cp < 0x80)
        b[0] = (char)cp, t_addn(t, b, 1);
    else if (cp < 0x800)
        b[0] = (char)(0xC0 | cp >> 6), b[1] = (char)(0x80 | (cp & 63)), t_addn(t, b, 2);
    else if (cp < 0x10000)
        b[0] = (char)(0xE0 | cp >> 12), b[1] = (char)(0x80 | (cp >> 6 & 63)), b[2] = (char)(0x80 | (cp & 63)), t_addn(t, b, 3);
    else
        b[0] = (char)(0xF0 | cp >> 18), b[1] = (char)(0x80 | (cp >> 12 & 63)), b[2] = (char)(0x80 | (cp >> 6 & 63)),
        b[3] = (char)(0x80 | (cp & 63)), t_addn(t, b, 4);
}

static unsigned j_hex4(const char *s)
{
    unsigned v = 0;
    int i;
    for (i = 0; i < 4; i++)
    {
        char c = s[i];
        v = v * 16 + (unsigned)(c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 :
                                c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0);
    }
    return v;
}

static char *j_string(const char **s)
{
    Text t = {0};
    (*s)++;
    while (**s != '\0' && **s != '"')
    {
        if (**s == '\\' && (*s)[1] != '\0')
        {
            char c = (*s)[1];
            *s += 2;
            if (c == 'n')
                t_add(&t, "\n");
            else if (c == 't')
                t_add(&t, "\t");
            else if (c == 'r')
                t_add(&t, "\r");
            else if (c == 'b')
                t_add(&t, "\b");
            else if (c == 'f')
                t_add(&t, "\f");
            else if (c == 'u' && strlen(*s) >= 4)
            {
                unsigned cp = j_hex4(*s);
                *s += 4;
                if (cp >= 0xD800 && cp < 0xDC00 && (*s)[0] == '\\' && (*s)[1] == 'u' && strlen(*s) >= 6)
                {
                    unsigned lo = j_hex4(*s + 2);
                    if (lo >= 0xDC00 && lo < 0xE000)
                    {
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                        *s += 6;
                    }
                }
                j_utf8(&t, cp);
            }
            else
                t_addn(&t, &c, 1);
        }
        else
            t_addn(&t, (*s)++, 1);
    }
    if (**s == '"')
        (*s)++;
    if (t.p == NULL)
        t_add(&t, "");
    return t.p;
}

static Json *j_value(const char **s, int depth)
{
    Json *j;
    j_space(s);
    if (depth > 64 || **s == '\0')
        return NULL;
    j = calloc(1, sizeof(Json));
    if (j == NULL)
        abort();
    if (**s == '{' || **s == '[')
    {
        char close = **s == '{' ? '}' : ']';
        Json **tail = &j->child;
        j->t = close == '}' ? J_OBJ : J_ARR;
        (*s)++;
        for (;;)
        {
            char *key = NULL;
            Json *v;
            j_space(s);
            if (**s == close)
            {
                (*s)++;
                break;
            }
            if (j->t == J_OBJ)
            {
                if (**s != '"')
                    break;
                key = j_string(s);
                j_space(s);
                if (**s == ':')
                    (*s)++;
            }
            v = j_value(s, depth + 1);
            if (v == NULL)
            {
                free(key);
                break;
            }
            v->key = key;
            *tail = v;
            tail = &v->next;
            j_space(s);
            if (**s == ',')
                (*s)++;
        }
    }
    else if (**s == '"')
    {
        j->t = J_STR;
        j->str = j_string(s);
    }
    else if (strncmp(*s, "true", 4) == 0 || strncmp(*s, "false", 5) == 0)
    {
        j->t = J_BOOL;
        j->num = **s == 't';
        *s += **s == 't' ? 4 : 5;
    }
    else if (strncmp(*s, "null", 4) == 0)
    {
        j->t = J_NULL;
        *s += 4;
    }
    else
    {
        const char *b = *s;
        char *end;
        j->t = J_NUM;
        j->num = strtod(b, &end);
        if (end == b)
            end++;              /* (not JSON: skipped) */
        j->str = malloc((size_t)(end - b) + 1);
        memcpy(j->str, b, (size_t)(end - b));
        j->str[end - b] = '\0';
        *s = end;
    }
    return j;
}

static Json *j_get(const Json *j, const char *key)
{
    if (j == NULL || j->t != J_OBJ)
        return NULL;
    for (j = j->child; j != NULL; j = j->next)
        if (strcmp(j->key, key) == 0)
            return (Json *)j;
    return NULL;
}

/* j's member path.to.key: a string, or NULL */
static const char *j_str(const Json *j, const char *path)
{
    char key[64];
    const char *dot;
    while ((dot = strchr(path, '.')) != NULL && (size_t)(dot - path) < sizeof(key))
    {
        memcpy(key, path, (size_t)(dot - path));
        key[dot - path] = '\0';
        j = j_get(j, key);
        path = dot + 1;
    }
    j = j_get(j, path);
    return j != NULL && j->t == J_STR ? j->str : NULL;
}

static long j_int(const Json *j, const char *path, long none)
{
    char key[64];
    const char *dot;
    while ((dot = strchr(path, '.')) != NULL && (size_t)(dot - path) < sizeof(key))
    {
        memcpy(key, path, (size_t)(dot - path));
        key[dot - path] = '\0';
        j = j_get(j, key);
        path = dot + 1;
    }
    j = j_get(j, path);
    return j != NULL && j->t == J_NUM ? (long)j->num : none;
}

/*---------------------------------------------------------------------------*/
/* Files: UTF-8 names on Windows too; paths compared as the system does */

static FILE *i_fopen(const char *pathname, const char *mode)
{
#if defined(_WIN32)
    wchar_t wpath[1024], wmode[8];
    if (MultiByteToWideChar(CP_UTF8, 0, pathname, -1, wpath, 1024) == 0 || MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 8) == 0)
        return NULL;
    return _wfopen(wpath, wmode);
#else
    return fopen(pathname, mode);
#endif
}

static char *i_read(const char *pathname, uint32_t *size)
{
    FILE *f = i_fopen(pathname, "rb");
    char *data;
    long n;
    if (f == NULL)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = malloc((size_t)(n < 0 ? 0 : n) + 1);
    if (data == NULL || n < 0 || fread(data, 1, (size_t)n, f) != (size_t)n)
    {
        free(data);
        fclose(f);
        return NULL;
    }
    fclose(f);
    data[n] = '\0';
    *size = (uint32_t)n;
    return data;
}

/* The same file: '/' and '\\' alike, and Windows' in any case */
static int i_same(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; ++a, ++b)
    {
        char x = *a == '\\' ? '/' : *a, y = *b == '\\' ? '/' : *b;
#if defined(_WIN32)
        if (x >= 'A' && x <= 'Z')
            x = (char)(x + 32);
        if (y >= 'A' && y <= 'Z')
            y = (char)(y + 32);
#endif
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/* A path from the command line as an absolute one (malloc'd) */
static char *i_absolute(const char *path)
{
#if defined(_WIN32)
    wchar_t w[1024], full[1024];
    char *out;
    int n;
    if (MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 1024) == 0 || _wfullpath(full, w, 1024) == NULL)
        return strdup(path);
    n = WideCharToMultiByte(CP_UTF8, 0, full, -1, NULL, 0, NULL, NULL);
    out = malloc((size_t)n);
    WideCharToMultiByte(CP_UTF8, 0, full, -1, out, n, NULL, NULL);
    return out;
#else
    char cwd[PATH_MAX];
    char *out;
    if (path[0] == '/' || getcwd(cwd, sizeof(cwd)) == NULL)
        return strdup(path);
    out = malloc(strlen(cwd) + strlen(path) + 2);
    sprintf(out, "%s/%s", cwd, path);
    return out;
#endif
}

/* file:///D:/a%20b/x.pas -> D:\a b\x.pas (Windows), file:///home/x.pas -> /home/x.pas */
static char *i_uri_path(const char *uri)
{
    Text t = {0};
    const char *s = uri;
    if (strncmp(s, "file://", 7) == 0)
        s += 7;
#if defined(_WIN32)
    if (s[0] == '/' && s[1] != '\0' && (s[2] == ':' || strncmp(s + 2, "%3A", 3) == 0 || strncmp(s + 2, "%3a", 3) == 0))
        s++;
#endif
    for (; *s != '\0'; s++)
    {
        if (*s == '%' && s[1] != '\0' && s[2] != '\0')
        {
            char h[3] = {s[1], s[2], 0};
            char c = (char)strtol(h, NULL, 16);
            t_addn(&t, &c, 1);
            s += 2;
        }
#if defined(_WIN32)
        else if (*s == '/')
            t_add(&t, "\\");
#endif
        else
            t_addn(&t, s, 1);
    }
    if (t.p == NULL)
        t_add(&t, "");
    return t.p;
}

static char *i_path_uri(const char *path)
{
    static const char HEX[] = "0123456789ABCDEF";
    Text t = {0};
    const char *s;
    t_add(&t, "file://");
    if (path[0] != '/')
        t_add(&t, "/");
    for (s = path; *s != '\0'; s++)
    {
        unsigned char c = (unsigned char)*s;
        if (c == '\\')
            t_add(&t, "/");
        else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr("-._~/:", c) != NULL)
            t_addn(&t, s, 1);
        else
        {
            char e[4] = {'%', HEX[c >> 4], HEX[c & 15], 0};
            t_add(&t, e);
        }
    }
    return t.p;
}

/*---------------------------------------------------------------------------*/
/* The editor's open files */

typedef struct _doc_t Doc;
struct _doc_t
{
    char *uri;
    char *path;
    char *text;
    uint32_t size;
    Doc *next;
};

static Doc *g_docs;

static Doc *i_doc(const char *path)
{
    Doc *d;
    for (d = g_docs; d != NULL; d = d->next)
        if (i_same(d->path, path))
            return d;
    return NULL;
}

/* A file's text: the editor's, else the disk's (malloc'd) */
static char *i_text(const char *path, uint32_t *size)
{
    Doc *d = i_doc(path);
    char *t;
    if (d == NULL)
        return i_read(path, size);
    t = malloc((size_t)d->size + 1);
    memcpy(t, d->text, d->size);
    t[d->size] = '\0';
    *size = d->size;
    return t;
}

/* The URI the client knows a file by */
static char *i_uri(const char *path)
{
    Doc *d = i_doc(path);
    return d != NULL ? strdup(d->uri) : i_path_uri(path);
}

/*---------------------------------------------------------------------------*/
/* Positions: line (0 based) and character, UTF-8's bytes or UTF-16's units */

static int g_utf8;

static const char *i_line(const char *text, uint32_t size, long line, size_t *len)
{
    const char *s = text, *end = text + size, *e;
    for (; line > 0 && s < end; line--)
    {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        if (nl == NULL)
            return NULL;
        s = nl + 1;
    }
    if (line > 0)
        return NULL;
    e = memchr(s, '\n', (size_t)(end - s));
    if (e == NULL)
        e = end;
    if (e > s && e[-1] == '\r')
        e--;
    *len = (size_t)(e - s);
    return s;
}

/* The bytes of a line before the client's character */
static size_t i_bytes(const char *s, size_t len, long ch)
{
    size_t i = 0;
    if (g_utf8)
        return ch < 0 ? 0 : (size_t)ch < len ? (size_t)ch : len;
    while (i < len && ch > 0)
    {
        unsigned char c = (unsigned char)s[i];
        int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        ch -= n == 4 ? 2 : 1;
        i += (size_t)n;
    }
    return i < len ? i : len;
}

/* The client's character of a line's first bytes */
static long i_chars(const char *s, size_t len, size_t bytes)
{
    size_t i = 0;
    long ch = 0;
    if (bytes > len)
        bytes = len;
    if (g_utf8)
        return (long)bytes;
    while (i < bytes)
    {
        unsigned char c = (unsigned char)s[i];
        int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        ch += n == 4 ? 2 : 1;
        i += (size_t)n;
    }
    return ch;
}

/* The client's character of a compiler's column (from 1, bytes) on a file's line (from 1) */
static long i_column(const char *path, long line, long col)
{
    uint32_t size;
    char *text = i_text(path, &size);
    const char *s;
    size_t len;
    long ch = col > 0 ? col - 1 : 0;
    if (text != NULL && (s = i_line(text, size, line - 1, &len)) != NULL)
        ch = i_chars(s, len, (size_t)(col > 0 ? col - 1 : 0));
    free(text);
    return ch;
}

/*---------------------------------------------------------------------------*/
/* The program, as the command line gave it */

static int g_pascal;
static char *g_target;
static char **g_args;          /* -I, -F, -D, -U, -M as pairs */
static int g_nargs;
static char **g_files;         /* Pascal's program; Basic's modules and forms */
static int g_nfiles;

typedef struct _comp_t Comp;
struct _comp_t
{
    NPascal *np;
    NBasic *nb;
};

static char *i_load(void *user, const char *name, int include, const char *from, char **pathname, uint32_t *size)
{
    Comp *c = user;
    char *text = npascal_file(c->np, name, include, from, pathname, size);
    Doc *d;
    if (text != NULL && (d = i_doc(*pathname)) != NULL)
    {
        free(text);
        text = malloc((size_t)d->size + 1);
        memcpy(text, d->text, d->size);
        text[d->size] = '\0';
        *size = d->size;
    }
    return text;
}

/* A compiler with the program's sources (the open files' texts): 0 if it cannot read them */
static int i_open(Comp *c)
{
    int i;
    memset(c, 0, sizeof(*c));
    if (g_pascal)
    {
        uint32_t size = 0;
        char *text;
        c->np = npascal_create();
        npascal_loader(c->np, i_load, c);
        if (g_target != NULL)
            npascal_target(c->np, g_target);
        for (i = 0; i < g_nargs; i += 2)
        {
            if (strcmp(g_args[i], "-I") == 0)
                npascal_search(c->np, g_args[i + 1]);
            else if (strcmp(g_args[i], "-F") == 0)
                npascal_search_tp(c->np, g_args[i + 1]);
            else if (strcmp(g_args[i], "-D") == 0)
                npascal_define(c->np, g_args[i + 1]);
            else if (strcmp(g_args[i], "-U") == 0)
                npascal_undefine(c->np, g_args[i + 1]);
            else if (strcmp(g_args[i], "-M") == 0)
                npascal_mode(c->np, g_args[i + 1]);
        }
        text = i_text(g_files[0], &size);
        if (text == NULL)
        {
            npascal_destroy(&c->np);
            return 0;
        }
        npascal_source(c->np, g_files[0], text, size);
        free(text);
        return 1;
    }
    c->nb = nbasic_create();
    for (i = 0; i < g_nargs; i += 2)
    {
        const char *eq = strchr(g_args[i + 1], '=');
        char name[256];
        size_t n = eq != NULL ? (size_t)(eq - g_args[i + 1]) : strlen(g_args[i + 1]);
        if (n == 0 || n >= sizeof(name))
            continue;
        memcpy(name, g_args[i + 1], n);
        name[n] = '\0';
        nbasic_define(c->nb, name, eq != NULL ? strtoll(eq + 1, NULL, 0) : -1);
    }
    if (g_target != NULL)
        nbasic_target(c->nb, g_target);
    for (i = 0; i < g_nfiles; i++)
    {
        const char *f = g_files[i];
        size_t n = strlen(f);
        uint32_t size = 0;
        char *text = i_text(f, &size);
        int form = n > 4 && i_same(f + n - 4, ".xfm");
        if (text == NULL)
            continue;
        if (form)
            nbasic_form(c->nb, f, text, size);
        else
            nbasic_source(c->nb, f, text, size);
        free(text);
        /* a .frm's form: the command line's .xfm, else the one beside it */
        if (!form && n > 4 && (i_same(f + n - 4, ".frm") || i_same(f + n - 4, ".ctl")))
        {
            char *x = strdup(f);
            int j, given = 0;
            strcpy(x + n - 4, ".xfm");
            for (j = 0; j < g_nfiles; j++)
                given |= i_same(g_files[j], x);
            if (!given && (text = i_text(x, &size)) != NULL)
            {
                nbasic_form(c->nb, x, text, size);
                free(text);
            }
            free(x);
        }
    }
    return 1;
}

static void i_close(Comp *c)
{
    if (c->np != NULL)
        npascal_destroy(&c->np);
    if (c->nb != NULL)
        nbasic_destroy(&c->nb);
}

/*---------------------------------------------------------------------------*/
/* Talking to the client */

static void i_send(const Text *body)
{
    printf("Content-Length: %u\r\n\r\n", (unsigned)body->len);
    fwrite(body->p, 1, body->len, stdout);
    fflush(stdout);
}

/* {"jsonrpc":"2.0","id":ID,"result":RESULT} */
static void i_reply(const Json *id, const char *result)
{
    Text t = {0};
    t_add(&t, "{\"jsonrpc\":\"2.0\",\"id\":");
    if (id != NULL && id->t == J_STR)
        t_json(&t, id->str);
    else
        t_add(&t, id != NULL && id->str != NULL ? id->str : "null");
    t_add(&t, ",\"result\":");
    t_add(&t, result);
    t_add(&t, "}");
    i_send(&t);
    free(t.p);
}

static void i_error(const Json *id, int code, const char *msg)
{
    Text t = {0};
    t_add(&t, "{\"jsonrpc\":\"2.0\",\"id\":");
    if (id != NULL && id->t == J_STR)
        t_json(&t, id->str);
    else
        t_add(&t, id != NULL && id->str != NULL ? id->str : "null");
    t_printf(&t, ",\"error\":{\"code\":%d,\"message\":", code);
    t_json(&t, msg);
    t_add(&t, "}}");
    i_send(&t);
    free(t.p);
}

/*---------------------------------------------------------------------------*/
/* Diagnostics: the compiler's messages, path:line:col: kind: text, published for each file */

typedef struct _published_t Published;
struct _published_t
{
    char *path;
    Published *next;
};

static Published *g_published;     /* the files with diagnostics now */

static void i_diagnostics(void)
{
    Comp c;
    uint32_t i, n;
    Text *per = NULL;
    char **paths = NULL;
    int npaths = 0, k;
    Published *p, **pp;
    if (!i_open(&c))
        return;
    if (c.np != NULL)
        npascal_check(c.np);
    else
        nbasic_compile(c.nb);
    n = c.np != NULL ? npascal_nmessages(c.np) : nbasic_nmessages(c.nb);
    for (i = 0; i < n; i++)
    {
        const char *m = c.np != NULL ? npascal_message(c.np, i) : nbasic_message(c.nb, i);
        const char *s, *kind, *msg;
        long line = 1, col = 1;
        char *path = NULL;
        int sev = 1;
        /* path:line:col: kind: text (the path may have a drive's ':'), or path: kind: text */
        for (s = m + 1; *s != '\0'; s++)
        {
            char *e1, *e2;
            if (*s != ':')
                continue;
            line = strtol(s + 1, &e1, 10);
            if (e1 > s + 1 && *e1 == ':' && (col = strtol(e1 + 1, &e2, 10), e2 > e1 + 1) && strncmp(e2, ": ", 2) == 0)
            {
                path = malloc((size_t)(s - m) + 1);
                memcpy(path, m, (size_t)(s - m));
                path[s - m] = '\0';
                s = e2 + 2;
                break;
            }
            if (s[1] == ' ' && (strncmp(s + 2, "error:", 6) == 0 || strncmp(s + 2, "warning:", 8) == 0))
            {
                path = malloc((size_t)(s - m) + 1);
                memcpy(path, m, (size_t)(s - m));
                path[s - m] = '\0';
                line = col = 1;
                s += 2;
                break;
            }
        }
        if (path == NULL)
        {
            path = strdup(g_files[0]);
            s = m;
        }
        kind = s;
        msg = strstr(s, ": ");
        if (msg != NULL && msg - kind < 16)
        {
            sev = strncmp(kind, "warning", 7) == 0 ? 2 : strncmp(kind, "hint", 4) == 0 ? 4 :
                  strncmp(kind, "note", 4) == 0 ? 3 : 1;
            msg += 2;
        }
        else
            msg = s;
        for (k = 0; k < npaths && !i_same(paths[k], path); k++)
            ;
        if (k == npaths)
        {
            paths = realloc(paths, sizeof(char *) * (size_t)(npaths + 1));
            per = realloc(per, sizeof(Text) * (size_t)(npaths + 1));
            paths[npaths] = path;
            memset(&per[npaths], 0, sizeof(Text));
            npaths++;
        }
        else
            free(path);
        if (per[k].len > 0)
            t_add(&per[k], ",");
        {
            long ch = i_column(paths[k], line, col);
            t_printf(&per[k], "{\"range\":{\"start\":{\"line\":%ld,\"character\":%ld},\"end\":{\"line\":%ld,\"character\":%ld}},"
                     "\"severity\":%d,\"source\":\"%s\",\"message\":", line - 1, ch, line - 1, ch + 1, sev,
                     g_pascal ? "gxpascal" : "gxbasic");
            t_json(&per[k], msg);
            t_add(&per[k], "}");
        }
    }
    i_close(&c);
    /* every open file gets its list, empty when clean (the client's answer for it, as clangd's) */
    {
        Doc *d;
        for (d = g_docs; d != NULL; d = d->next)
        {
            for (k = 0; k < npaths && !i_same(paths[k], d->path); k++)
                ;
            if (k == npaths)
            {
                paths = realloc(paths, sizeof(char *) * (size_t)(npaths + 1));
                per = realloc(per, sizeof(Text) * (size_t)(npaths + 1));
                paths[npaths] = strdup(d->path);
                memset(&per[npaths], 0, sizeof(Text));
                npaths++;
            }
        }
    }
    /* the files that had diagnostics and have none now: an empty list */
    for (pp = &g_published; (p = *pp) != NULL;)
    {
        for (k = 0; k < npaths && !i_same(paths[k], p->path); k++)
            ;
        if (k == npaths)
        {
            paths = realloc(paths, sizeof(char *) * (size_t)(npaths + 1));
            per = realloc(per, sizeof(Text) * (size_t)(npaths + 1));
            paths[npaths] = strdup(p->path);
            memset(&per[npaths], 0, sizeof(Text));
            npaths++;
        }
        *pp = p->next;
        free(p->path);
        free(p);
    }
    for (k = 0; k < npaths; k++)
    {
        Text t = {0};
        char *uri = i_uri(paths[k]);
        t_add(&t, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\",\"params\":{\"uri\":");
        t_json(&t, uri);
        t_add(&t, ",\"diagnostics\":[");
        t_add(&t, per[k].p != NULL ? per[k].p : "");
        t_add(&t, "]}}");
        i_send(&t);
        free(t.p);
        free(uri);
        if (per[k].len > 0)
        {
            p = malloc(sizeof(Published));
            p->path = paths[k];
            p->next = g_published;
            g_published = p;
        }
        else
            free(paths[k]);
        free(per[k].p);
    }
    free(paths);
    free(per);
}

/*---------------------------------------------------------------------------*/
/* The requests at a place: the file, and its line's text up to the caret */

typedef struct _place_t Place;
struct _place_t
{
    char *path;
    char *text;        /* the file's */
    uint32_t size;
    const char *line;  /* in text */
    size_t len;
    size_t caret;      /* bytes before it */
    long lineno;       /* from 1 */
};

static int i_place(const Json *params, Place *pl)
{
    const char *uri = j_str(params, "textDocument.uri");
    long line = j_int(params, "position.line", -1), ch = j_int(params, "position.character", -1);
    memset(pl, 0, sizeof(*pl));
    if (uri == NULL || line < 0 || ch < 0)
        return 0;
    pl->path = i_uri_path(uri);
    pl->text = i_text(pl->path, &pl->size);
    if (pl->text == NULL || (pl->line = i_line(pl->text, pl->size, line, &pl->len)) == NULL)
    {
        free(pl->path);
        free(pl->text);
        memset(pl, 0, sizeof(*pl));
        return 0;
    }
    pl->caret = i_bytes(pl->line, pl->len, ch);
    pl->lineno = line + 1;
    return 1;
}

static void i_unplace(Place *pl)
{
    free(pl->path);
    free(pl->text);
}

static char *i_before(const Place *pl, size_t n)
{
    char *b = malloc(n + 1);
    memcpy(b, pl->line, n);
    b[n] = '\0';
    return b;
}

static int i_ident(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || (unsigned char)c >= 0x80;
}

static void i_completion(const Json *id, const Json *params)
{
    Place pl;
    Comp c;
    Text t = {0};
    const char *list = NULL;
    char *before;
    if (!i_place(params, &pl) || !i_open(&c))
    {
        if (pl.path != NULL)
            i_unplace(&pl);
        i_reply(id, "null");
        return;
    }
    before = i_before(&pl, pl.caret);
    list = c.np != NULL ? npascal_complete(c.np, pl.path, (uint32_t)pl.lineno, before)
                        : nbasic_complete(c.nb, pl.path, (uint32_t)pl.lineno, before);
    t_add(&t, "{\"isIncomplete\":false,\"items\":[");
    while (list != NULL && *list != '\0')
    {
        const char *nl = strchr(list, '\n');
        size_t n = nl != NULL ? (size_t)(nl - list) : strlen(list);
        char *name = malloc(n + 1);
        memcpy(name, list, n);
        name[n] = '\0';
        if (t.p[t.len - 1] != '[')
            t_add(&t, ",");
        t_add(&t, "{\"label\":");
        t_json(&t, name);
        t_add(&t, "}");
        free(name);
        list += n + (nl != NULL);
    }
    t_add(&t, "]}");
    i_reply(id, t.p);
    free(t.p);
    free(before);
    i_close(&c);
    i_unplace(&pl);
}

/* A signature's parameters: between its first '(' and the ')' that closes it, split at sep outside brackets */
static void i_parameters(Text *t, const char *sig, const char *sep, int *count)
{
    const char *s = strchr(sig, '('), *b;
    int depth = 0;
    size_t seplen = strlen(sep);
    *count = 0;
    t_add(t, "[");
    if (s == NULL)
    {
        t_add(t, "]");
        return;
    }
    b = ++s;
    for (;; s++)
    {
        int end = *s == '\0' || (*s == ')' && depth == 0);
        if (end || (depth == 0 && strncmp(s, sep, seplen) == 0))
        {
            if (s > b)
            {
                char *p = malloc((size_t)(s - b) + 1);
                memcpy(p, b, (size_t)(s - b));
                p[s - b] = '\0';
                if (*count > 0)
                    t_add(t, ",");
                t_add(t, "{\"label\":");
                t_json(t, p);
                t_add(t, "}");
                free(p);
                (*count)++;
            }
            if (end)
                break;
            s += seplen - 1;
            b = s + 1;
        }
        else if (*s == '(' || *s == '[')
            depth++;
        else if ((*s == ')' || *s == ']') && depth > 0)
            depth--;
    }
    t_add(t, "]");
}

static void i_signature(const Json *id, const Json *params)
{
    Place pl;
    Comp c;
    Text t = {0};
    const char *sigs;
    char *before;
    uint32_t active = 0;
    int nsig = 0, chosen = -1;
    if (!i_place(params, &pl) || !i_open(&c))
    {
        if (pl.path != NULL)
            i_unplace(&pl);
        i_reply(id, "null");
        return;
    }
    before = i_before(&pl, pl.caret);
    sigs = c.np != NULL ? npascal_signature(c.np, pl.path, (uint32_t)pl.lineno, before, &active)
                        : nbasic_signature(c.nb, pl.path, (uint32_t)pl.lineno, before, &active);
    if (sigs == NULL || *sigs == '\0')
        i_reply(id, "null");
    else
    {
        t_add(&t, "{\"signatures\":[");
        while (*sigs != '\0')
        {
            const char *nl = strchr(sigs, '\n');
            size_t n = nl != NULL ? (size_t)(nl - sigs) : strlen(sigs);
            char *sig = malloc(n + 1);
            int count;
            memcpy(sig, sigs, n);
            sig[n] = '\0';
            if (nsig > 0)
                t_add(&t, ",");
            t_add(&t, "{\"label\":");
            t_json(&t, sig);
            t_add(&t, ",\"parameters\":");
            i_parameters(&t, sig, c.np != NULL ? "; " : ", ", &count);
            t_add(&t, "}");
            /* the first overload with an argument where the caret is */
            if (chosen < 0 && (uint32_t)count > active)
                chosen = nsig;
            nsig++;
            free(sig);
            sigs += n + (nl != NULL);
        }
        t_printf(&t, "],\"activeSignature\":%d,\"activeParameter\":%u}", chosen < 0 ? 0 : chosen, active);
        i_reply(id, t.p);
        free(t.p);
    }
    free(before);
    i_close(&c);
    i_unplace(&pl);
}

static void i_definition(const Json *id, const Json *params)
{
    Place pl;
    Comp c;
    const char *defpath = NULL;
    uint32_t defline = 0, defcol = 0;
    size_t end;
    char *before;
    int found;
    if (!i_place(params, &pl) || !i_open(&c))
    {
        if (pl.path != NULL)
            i_unplace(&pl);
        i_reply(id, "null");
        return;
    }
    /* the whole word the caret is in */
    for (end = pl.caret; end < pl.len && i_ident(pl.line[end]); end++)
        ;
    before = i_before(&pl, end);
    found = c.np != NULL ? npascal_definition(c.np, pl.path, (uint32_t)pl.lineno, before, &defpath, &defline, &defcol)
                         : nbasic_definition(c.nb, pl.path, (uint32_t)pl.lineno, before, &defpath, &defline, &defcol);
    if (!found || defpath == NULL)
        i_reply(id, "null");
    else
    {
        Text t = {0};
        char *uri = i_uri(defpath);
        long ch = i_column(defpath, (long)defline, (long)defcol);
        t_add(&t, "{\"uri\":");
        t_json(&t, uri);
        t_printf(&t, ",\"range\":{\"start\":{\"line\":%ld,\"character\":%ld},\"end\":{\"line\":%ld,\"character\":%ld}}}",
                 (long)defline - 1, ch, (long)defline - 1, ch);
        i_reply(id, t.p);
        free(t.p);
        free(uri);
    }
    free(before);
    i_close(&c);
    i_unplace(&pl);
}

/*---------------------------------------------------------------------------*/

static void i_initialize(const Json *id, const Json *params)
{
    const Json *enc = j_get(j_get(j_get(params, "capabilities"), "general"), "positionEncodings"), *e;
    Text t = {0};
    g_utf8 = 0;
    for (e = enc != NULL ? enc->child : NULL; e != NULL; e = e->next)
        if (e->t == J_STR && strcmp(e->str, "utf-8") == 0)
            g_utf8 = 1;
    t_printf(&t, "{\"capabilities\":{\"positionEncoding\":\"%s\","
                 "\"textDocumentSync\":{\"openClose\":true,\"change\":1,\"save\":{\"includeText\":false}},"
                 "\"completionProvider\":{\"triggerCharacters\":[\".\"]},"
                 "\"signatureHelpProvider\":{\"triggerCharacters\":[\"(\",\",\"],\"retriggerCharacters\":[\" \"]},"
                 "\"definitionProvider\":true},"
                 "\"serverInfo\":{\"name\":\"gxlsp\",\"version\":\"1\"}}",
             g_utf8 ? "utf-8" : "utf-16");
    i_reply(id, t.p);
    free(t.p);
}

static void i_set_doc(const char *uri, const char *text)
{
    char *path = i_uri_path(uri);
    Doc *d = i_doc(path);
    if (d == NULL)
    {
        d = calloc(1, sizeof(Doc));
        d->uri = strdup(uri);
        d->path = path;
        d->next = g_docs;
        g_docs = d;
    }
    else
        free(path);
    free(d->text);
    d->size = (uint32_t)strlen(text);
    d->text = strdup(text);
}

static void i_drop_doc(const char *uri)
{
    char *path = i_uri_path(uri);
    Doc **dd, *d;
    for (dd = &g_docs; (d = *dd) != NULL; dd = &d->next)
    {
        if (i_same(d->path, path))
        {
            *dd = d->next;
            free(d->uri);
            free(d->path);
            free(d->text);
            free(d);
            break;
        }
    }
    free(path);
}

/* One message's body, or NULL at the end of the input */
static char *i_message(void)
{
    char line[256];
    long len = -1;
    char *body;
    for (;;)
    {
        size_t n;
        if (fgets(line, sizeof(line), stdin) == NULL)
            return NULL;
        n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = '\0';
        if (n == 0)
        {
            if (len >= 0)
                break;
            continue;
        }
        if (strncmp(line, "Content-Length:", 15) == 0)
            len = strtol(line + 15, NULL, 10);
    }
    body = malloc((size_t)len + 1);
    if (body == NULL || fread(body, 1, (size_t)len, stdin) != (size_t)len)
    {
        free(body);
        return NULL;
    }
    body[len] = '\0';
    return body;
}

static int i_usage(void)
{
    fprintf(stderr, "usage: gxlsp --pascal [-T target] [-I <dir>]... [-F <dir>]... [-D name]... [-U name]... [-M mode] <program>\n"
                    "       gxlsp --basic [-T target] [-D name[=value]]... <module.bas|.cls|.frm|.ctl|.xfm>...\n");
    return 2;
}

int main(int argc, char **argv)
{
    int i, shutdown = 0;
    char *body;
    if (argc < 2 || (strcmp(argv[1], "--pascal") != 0 && strcmp(argv[1], "--basic") != 0))
        return i_usage();
    g_pascal = strcmp(argv[1], "--pascal") == 0;
    g_args = malloc(sizeof(char *) * (size_t)argc * 2);
    g_files = malloc(sizeof(char *) * (size_t)argc);
    for (i = 2; i < argc; i++)
    {
        const char *a = argv[i];
        if (strcmp(a, "-T") == 0 && i + 1 < argc)
            g_target = argv[++i];
        else if ((strcmp(a, "-D") == 0 || (g_pascal && (strcmp(a, "-I") == 0 || strcmp(a, "-F") == 0 ||
                  strcmp(a, "-U") == 0 || strcmp(a, "-M") == 0))) && i + 1 < argc)
        {
            g_args[g_nargs++] = argv[i];
            g_args[g_nargs++] = a[1] == 'I' || a[1] == 'F' ? i_absolute(argv[i + 1]) : argv[i + 1];
            i++;
        }
        else if (a[0] == '-' || (g_pascal && g_nfiles > 0))
            return i_usage();
        else
            g_files[g_nfiles++] = i_absolute(a);
    }
    if (g_nfiles == 0)
        return i_usage();
    {
        /* the target's and the mode's names, checked now */
        Comp c = {NULL, NULL};
        int ok = 1;
        if (g_pascal)
        {
            c.np = npascal_create();
            ok = g_target == NULL || npascal_target(c.np, g_target);
            for (i = 0; ok && i < g_nargs; i += 2)
                if (strcmp(g_args[i], "-M") == 0)
                    ok = npascal_mode(c.np, g_args[i + 1]);
        }
        else
        {
            c.nb = nbasic_create();
            ok = g_target == NULL || nbasic_target(c.nb, g_target);
        }
        i_close(&c);
        if (!ok)
        {
            fprintf(stderr, "gxlsp: no target '%s' (or no such -M mode)\n", g_target != NULL ? g_target : "");
            return 2;
        }
    }
#if defined(_WIN32)
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    while ((body = i_message()) != NULL)
    {
        const char *s = body;
        Json *msg = j_value(&s, 0);
        const char *method = j_str(msg, "method");
        const Json *id = j_get(msg, "id"), *params = j_get(msg, "params");
        if (method == NULL)
            ;                               /* (a reply to us: we ask nothing) */
        else if (strcmp(method, "initialize") == 0)
            i_initialize(id, params);
        else if (strcmp(method, "shutdown") == 0)
        {
            shutdown = 1;
            i_reply(id, "null");
        }
        else if (strcmp(method, "exit") == 0)
        {
            j_free(msg);
            free(body);
            return shutdown ? 0 : 1;
        }
        else if (strcmp(method, "textDocument/didOpen") == 0)
        {
            const char *uri = j_str(params, "textDocument.uri"), *text = j_str(params, "textDocument.text");
            if (uri != NULL && text != NULL)
            {
                i_set_doc(uri, text);
                i_diagnostics();
            }
        }
        else if (strcmp(method, "textDocument/didChange") == 0)
        {
            const char *uri = j_str(params, "textDocument.uri");
            const Json *ch = j_get(params, "contentChanges"), *last = NULL;
            for (ch = ch != NULL ? ch->child : NULL; ch != NULL; ch = ch->next)
                last = ch;
            if (uri != NULL && last != NULL && j_str(last, "text") != NULL)
            {
                i_set_doc(uri, j_str(last, "text"));
                i_diagnostics();
            }
        }
        else if (strcmp(method, "textDocument/didSave") == 0)
            i_diagnostics();
        else if (strcmp(method, "textDocument/didClose") == 0)
        {
            const char *uri = j_str(params, "textDocument.uri");
            if (uri != NULL)
            {
                i_drop_doc(uri);
                i_diagnostics();
            }
        }
        else if (strcmp(method, "textDocument/completion") == 0)
            i_completion(id, params);
        else if (strcmp(method, "textDocument/signatureHelp") == 0)
            i_signature(id, params);
        else if (strcmp(method, "textDocument/definition") == 0)
            i_definition(id, params);
        else if (id != NULL)
            i_error(id, -32601, "gxlsp: no such method");
        j_free(msg);
        free(body);
    }
    return shutdown ? 0 : 1;
}
