/*
 * AES-X
 * gxrt: web requests (A13 V6): MSXML's XMLHTTP and ServerXMLHTTP and WinHttpRequest, one class with the members of
 * the three. The answers and the errors are ServerXMLHTTP's.
 *
 * HTTP/1.1 over gxsock.c, https over gxtls.c: a server's certificate is always checked, there is no way around it.
 * Each request has a connection of its own; Send comes back when the answer is there, whatever Open's async says
 * (so a loop that waits for ReadyState 4 ends at once). Cookies are kept in the object. The web page asks through the
 * browser (XMLHttpRequest, not in the background), whose rules hold: another site must allow it. No network on the
 * Atari: Send is an error there.
 */

#include "gxnet.h"
#include "gxrt.inl"
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

enum
{
    i_REDIRECTS = 10,
    i_HEADERS = 1 << 20 /* the bytes that an answer's headers may have */
};

/* The errors' numbers, WinHTTP's and MSXML's */
enum
{
    i_ETIMEOUT = -2147012894,
    i_EURL = -2147012891,
    i_ESCHEME = -2147012890,
    i_ENAME = -2147012889,
    i_ECONNECT = -2147012867,
    i_EBROKEN = -2147012866,
    i_EANSWER = -2147012744,
    i_EREDIRECT = -2147012740,
    i_ESECURE = -2147012721,
    i_ENOTOPEN = -1072954818,
    i_ESENT = -1072954816,
    i_EPENDING = -2147483638
};

typedef struct
{
    char *b;
    size_t n;
    size_t cap;
} i_Buf;

typedef struct i_cookie_s i_Cookie;
struct i_cookie_s
{
    i_Cookie *next;
    char *name;
    char *value;
    char *domain;
    char *path;
    int only;   /* that host, not those under it */
    int secure;
};

/* An address in its parts: malloc'd */
typedef struct
{
    int tls;
    char *host; /* in ASCII, small letters */
    int port;
    char *path; /* with the ?query, encoded */
    char *user; /* NULL: none given */
    char *pass;
} i_Url;

typedef struct
{
    int32_t code;
    char text[240];
} i_Why;

typedef struct
{
    GxObj o;
    int state; /* ReadyState: 0 no Open yet, 1 opened, 4 answered */
    char *method;
    i_Url url;
    char *user;
    char *pass;
    i_Buf req;    /* SetRequestHeader's lines */
    int32_t status;
    char *reason;
    char *head;   /* the answer's header lines, \r\n each */
    char *body;
    int32_t len;
    int32_t limit[4]; /* resolve, connect, send, receive: milliseconds, 0 none */
    int noredirect;
    char *agent;
    i_Cookie *jar;
} i_Http;

/* A connection, what came and was not read yet */
typedef struct
{
    int32_t s;
    NpTls *tls;
    char b[16384];
    int at;
    int n;
    int web; /* all of it is here already (the browser) */
    i_Why *why;
} i_Conn;

/*---------------------------------------------------------------------------*/

static int i_fail(i_Why *w, int32_t code, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static int i_fail(i_Why *w, int32_t code, const char *fmt, ...)
{
    va_list ap;
    if (w->code != 0)
        return 0;
    w->code = code;
    va_start(ap, fmt);
    vsnprintf(w->text, sizeof(w->text), fmt, ap);
    va_end(ap);
    return 0;
}

static void i_put(i_Buf *b, const char *s, size_t n)
{
    if (b->cap - b->n < n + 1)
    {
        size_t cap = (b->n + n) * 2 + 256;
        char *t = realloc(b->b, cap);
        if (t == NULL)
            gx_err(7);
        b->b = t;
        b->cap = cap;
    }
    memcpy(b->b + b->n, s, n);
    b->n += n;
    b->b[b->n] = '\0';
}

static void i_puts(i_Buf *b, const char *s) { i_put(b, s, strlen(s)); }

static char *i_dup(const char *s, size_t n)
{
    char *t = i_alloc(n + 1);
    memcpy(t, s, n);
    t[n] = '\0';
    return t;
}

static int i_lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

/* n bytes of a and all of b the same, capitals or not */
static int i_same(const char *a, size_t n, const char *b)
{
    size_t i;
    for (i = 0; i < n && b[i] != '\0' && i_lower((unsigned char)a[i]) == i_lower((unsigned char)b[i]); ++i)
        ;
    return i == n && b[n] == '\0';
}

/*---------------------------------------------------------------------------*/
/* Addresses */

static void i_nourl(i_Url *u)
{
    free(u->host);
    free(u->path);
    free(u->user);
    free(u->pass);
    memset(u, 0, sizeof(*u));
}

/* A label with letters beyond ASCII, as DNS has it: xn--... (RFC 3492) */
static void i_punycode(i_Buf *out, const uint32_t *cp, int n)
{
    uint32_t code = 128, delta = 0, bias = 72, next, q, k, t;
    int i, done = 0, basic;
    char c;
    i_puts(out, "xn--");
    for (i = 0; i < n; ++i)
        if (cp[i] < 128)
        {
            c = (char)cp[i];
            i_put(out, &c, 1);
            ++done;
        }
    basic = done;
    if (basic > 0)
        i_puts(out, "-");
    while (done < n)
    {
        next = UINT32_MAX;
        for (i = 0; i < n; ++i)
            if (cp[i] >= code && cp[i] < next)
                next = cp[i];
        delta += (next - code) * (uint32_t)(done + 1);
        code = next;
        for (i = 0; i < n; ++i)
        {
            if (cp[i] < code)
                ++delta;
            if (cp[i] != code)
                continue;
            for (q = delta, k = 36;; k += 36)
            {
                t = k <= bias ? 1 : k >= bias + 26 ? 26 : k - bias;
                if (q < t)
                    break;
                c = (char)(t + (q - t) % (36 - t));
                c = (char)(c < 26 ? c + 'a' : c - 26 + '0');
                i_put(out, &c, 1);
                q = (q - t) / (36 - t);
            }
            c = (char)(q < 26 ? q + 'a' : q - 26 + '0');
            i_put(out, &c, 1);
            delta = done == basic ? delta / 700 : delta / 2;
            delta += delta / (uint32_t)(done + 1);
            for (k = 0; delta > 455; k += 36)
                delta /= 35;
            bias = k + 36 * delta / (delta + 38);
            delta = 0;
            ++done;
        }
        ++delta;
        ++code;
    }
}

/* A host's name in ASCII and small letters; NULL: it cannot be one */
static char *i_host(const char *s, size_t n)
{
    i_Buf out = {0};
    uint32_t cp[64];
    int k = 0, wide = 0, i;
    const char *end = s + n;
    if (n == 0 || n > 1000)
        return NULL;
    for (;; ++s)
    {
        uint32_t c = '.';
        if (s < end)
        {
            s += i_decode(s, &c) - 1;
            if (c == 0x3002 || c == 0xFF0E)
                c = '.';
        }
        if (c != '.')
        {
            c = i_case(c, 0);
            if (k == 64 || (c < 128 && !(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9') && c != '-' && c != '_'))
                break;
            wide |= c >= 128;
            cp[k++] = c;
            continue;
        }
        if (k == 0 && s < end)
            break;
        if (wide)
            i_punycode(&out, cp, k);
        else
            for (i = 0; i < k; ++i)
            {
                char t = (char)cp[i];
                i_put(&out, &t, 1);
            }
        if (s >= end)
            return out.b;
        i_puts(&out, ".");
        k = wide = 0;
    }
    free(out.b);
    return NULL;
}

/* What an address may not have as it is: %XX */
static void i_encoded(i_Buf *out, const char *s, size_t n)
{
    size_t i;
    for (i = 0; i < n; ++i)
    {
        unsigned char c = (unsigned char)s[i];
        if (c <= 0x20 || c >= 0x7F || strchr("\"<>\\^`{|}", c) != NULL)
        {
            char t[4];
            snprintf(t, sizeof(t), "%%%02X", c);
            i_put(out, t, 3);
        }
        else
            i_put(out, s + i, 1);
    }
}

/* %XX back (a user's name and password in the address) */
static char *i_unescaped(const char *s, size_t n)
{
    char *t = i_dup(s, n), *p = t;
    size_t i;
    for (i = 0; i < n; ++i)
    {
        unsigned v;
        if (s[i] == '%' && i + 2 < n + 0 && sscanf(s + i + 1, "%2x", &v) == 1)
        {
            *p++ = (char)v;
            i += 2;
        }
        else
            *p++ = s[i];
    }
    *p = '\0';
    return t;
}

/* /a/./b/../c: /a/c, up to the ? */
static void i_nodots(char *path)
{
    char *in = path, *out = path, *q = strchr(path, '?');
    char *end = q != NULL ? q : path + strlen(path);
    while (in < end)
    {
        size_t n = 1;
        while (in + n < end && in[n] != '/')
            ++n;
        if (n == 2 && in[1] == '.')
        {
            if (in + n == end)
                *out++ = '/';
        }
        else if (n == 3 && in[1] == '.' && in[2] == '.')
        {
            while (out > path && *--out != '/')
                ;
            if (in + n == end)
                *out++ = '/';
        }
        else
        {
            memmove(out, in, n);
            out += n;
        }
        in += n;
    }
    if (out == path)
        *out++ = '/';
    memmove(out, end, strlen(end) + 1);
}

/* s, or s as seen from base (a redirect's) */
static int i_parse(i_Url *u, const char *s, const i_Url *base, i_Why *why)
{
    const char *p = s, *at, *end, *h;
    i_Buf path = {0};
    size_t n = strcspn(s, "#");
    memset(u, 0, sizeof(*u));
    while (n > 0 && (unsigned char)*p <= ' ')
        ++p, --n;
    while (n > 0 && (unsigned char)p[n - 1] <= ' ')
        --n;
    end = p + n;
    if (n >= 7 && i_same(p, 7, "http://"))
        p += 7;
    else if (n >= 8 && i_same(p, 8, "https://"))
        p += 8, u->tls = 1;
    else
    {
        size_t k = strspn(p, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-.");
        if (base == NULL || (k > 0 && k < n && p[k] == ':'))
            return i_fail(why, i_ESCHEME, "The URL does not use a recognized protocol");
        u->tls = base->tls;
        if (n >= 2 && p[0] == '/' && p[1] == '/')
            p += 2;
        else
        {
            const char *q = strchr(base->path, '?');
            size_t whole = q != NULL ? (size_t)(q - base->path) : strlen(base->path), dir = whole;
            u->host = i_dup(base->host, strlen(base->host));
            u->port = base->port;
            while (dir > 0 && base->path[dir - 1] != '/')
                --dir;
            if (n == 0 || *p != '/')
                i_put(&path, base->path, n == 0 ? strlen(base->path) : *p == '?' ? whole : dir);
            i_encoded(&path, p, n);
            i_nodots(path.b);
            u->path = path.b;
            return 1;
        }
    }
    h = p;
    while (p < end && *p != '/' && *p != '?' && *p != '\\')
        ++p;
    for (at = p; at > h && at[-1] != '@'; --at)
        ;
    if (at > h)
    {
        const char *colon = memchr(h, ':', (size_t)(at - 1 - h));
        if (colon == NULL)
            colon = at - 1;
        u->user = i_unescaped(h, (size_t)(colon - h));
        u->pass = i_unescaped(colon < at - 1 ? colon + 1 : colon, (size_t)(colon < at - 1 ? at - 1 - colon - 1 : 0));
        h = at;
    }
    u->port = u->tls ? 443 : 80;
    for (at = h; at < p && *at != ':'; ++at)
        ;
    if (at < p)
    {
        const char *q;
        int v = 0;
        for (q = at + 1; q < p && *q >= '0' && *q <= '9' && v < 65536; ++q)
            v = v * 10 + *q - '0';
        if (q < p || (v == 0 && q > at + 1) || v > 65535)
            return i_fail(why, i_EURL, "The URL is invalid");
        if (v > 0)
            u->port = v;
    }
    u->host = i_host(h, (size_t)(at - h));
    if (u->host == NULL)
        return i_fail(why, i_EURL, "The URL is invalid");
    if (p >= end || *p != '/')
        i_puts(&path, "/");
    i_encoded(&path, p + (p < end && *p == '\\'), (size_t)(end - p - (p < end && *p == '\\')));
    i_nodots(path.b);
    u->path = path.b;
    return 1;
}

/*---------------------------------------------------------------------------*/
/* The connection */

static void i_hangup(i_Conn *c)
{
    if (c->tls != NULL)
    {
        np_tls_close(c->tls);
        np_tls_free(c->tls);
        c->tls = NULL;
    }
    if (c->s >= 0)
        np_sock_close(c->s);
    c->s = -1;
}

static int i_isdown(i_Conn *c)
{
    int32_t e = c->tls != NULL ? np_tls_code(c->tls) : np_sock_error();
    if (i_net_winsock(e) == 10060 || i_net_later(e))
        return i_fail(c->why, i_ETIMEOUT, "The operation timed out");
    return i_fail(c->why, i_EBROKEN, "The connection with the server was terminated abnormally");
}

static int i_dial(i_Conn *c, const i_Http *h, const i_Url *u)
{
    uint8_t ip[4];
    GxStr name = gx_snew(u->host, (int32_t)strlen(u->host));
    int ok = i_net_isip(u->host, ip) || np_sock_lookup(name, ip) == 1;
    c->s = -1;
    if (!ok && np_sock_error() == 38)
        i_fail(c->why, i_ECONNECT, "There is no network on this system");
    else if (!ok)
        i_fail(c->why, i_ENAME, "The server name or address could not be resolved");
    else
    {
        c->s = i_net_connect(ip, u->port, h->limit[1]);
        if (c->s < 0 && np_sock_error() == i_NET_TIMEOUT)
            i_fail(c->why, i_ETIMEOUT, "The operation timed out");
        else if (c->s < 0)
            i_fail(c->why, i_ECONNECT, np_sock_error() == 38 ? "There is no network on this system" : "A connection with the server could not be established");
        else
            np_sock_settimeout(c->s, h->limit[3]);
    }
    if (c->s >= 0 && u->tls)
    {
        c->tls = np_tls_new();
        if (c->tls != NULL)
            np_tls_host(c->tls, name, !i_net_isip(u->host, ip));
        if (c->tls == NULL || np_tls_connect(c->tls, c->s) == 0 || !np_tls_verified(c->tls))
        {
            GxStr t = np_tls_error(c->tls);
            i_fail(c->why, i_ESECURE, "A security error occurred: %s", gx_cstr(t));
            gx_sfree(&t);
        }
    }
    gx_sfree(&name);
    return c->why->code == 0;
}

static int i_out(i_Conn *c, const char *p, size_t n)
{
    while (n > 0)
    {
        int32_t k = n > 1 << 20 ? 1 << 20 : (int32_t)n;
        k = c->tls != NULL ? np_tls_send(c->tls, p, k) : i_net_send(c->s, p, k);
        if (k <= 0)
            return i_isdown(c);
        p += k;
        n -= (size_t)k;
    }
    return 1;
}

/* More of it into b: 1; 0 it has ended; -1 it broke */
static int i_more(i_Conn *c)
{
    if (c->web)
        return 0;
    c->at = 0;
    c->n = c->tls != NULL ? np_tls_recv(c->tls, c->b, sizeof(c->b)) : (int)np_sock_recv(c->s, c->b, sizeof(c->b), 0);
    if (c->n > 0)
        return 1;
    if (c->n < 0)
        i_isdown(c);
    return c->n;
}

/* A line without its end, into l; 0: none came */
static int i_line(i_Conn *c, i_Buf *l, size_t *room)
{
    l->n = 0;
    i_put(l, "", 0);
    for (;;)
    {
        const char *nl;
        size_t k;
        if (c->at >= c->n)
        {
            int r = i_more(c);
            if (r < 0)
                return 0;
            if (r == 0)
                return i_fail(c->why, i_EANSWER, "The server returned an invalid or unrecognized response");
        }
        nl = memchr(c->b + c->at, '\n', (size_t)(c->n - c->at));
        k = nl != NULL ? (size_t)(nl - c->b - c->at) : (size_t)(c->n - c->at);
        if (k + 1 > *room)
            return i_fail(c->why, i_EANSWER, "The server returned an invalid or unrecognized response");
        *room -= k + 1;
        i_put(l, c->b + c->at, k);
        c->at += (int)k + (nl != NULL);
        if (nl != NULL)
        {
            if (l->n > 0 && l->b[l->n - 1] == '\r')
                l->b[--l->n] = '\0';
            return 1;
        }
    }
}

/* n bytes of the body (-1: up to the end) */
static int i_take(i_Conn *c, i_Buf *body, int64_t n)
{
    while (n != 0)
    {
        int k;
        if (c->at >= c->n)
        {
            int r = i_more(c);
            if (r < 0)
                return 0;
            if (r == 0)
                return n < 0 ? 1 : i_fail(c->why, i_EBROKEN, "The connection with the server was terminated abnormally");
        }
        k = c->n - c->at;
        if (n > 0 && k > n)
            k = (int)n;
        if (body->n + (size_t)k > INT32_MAX - 1)
            return i_fail(c->why, i_EANSWER, "The answer is too big");
        i_put(body, c->b + c->at, (size_t)k);
        c->at += k;
        if (n > 0)
            n -= k;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/
/* Headers: lines "Name: value\r\n" */

/* The k-th line of that name: its value, n bytes; NULL: none */
static const char *i_header(const char *lines, const char *name, size_t len, int k, size_t *n)
{
    const char *p = lines;
    while (p != NULL && *p != '\0')
    {
        size_t l = strcspn(p, "\r");
        if (l > len && p[len] == ':' && i_same(p, len, name) && k-- == 0)
        {
            p += len + 1;
            l -= len + 1;
            while (l > 0 && (*p == ' ' || *p == '\t'))
                ++p, --l;
            *n = l;
            return p;
        }
        p += l + (p[l] == '\r' ? 2 : 0);
    }
    return NULL;
}

static const char *i_head(const char *lines, const char *name, size_t *n) { return i_header(lines, name, strlen(name), 0, n); }

/* A parameter in a value: charset="x"; the value of it, n bytes */
static const char *i_param(const char *v, size_t len, const char *name, size_t *n)
{
    size_t i = 0, k = strlen(name);
    while (i < len)
    {
        size_t e;
        for (; i < len && v[i] != ';'; ++i)
            ;
        for (++i; i < len && (v[i] == ' ' || v[i] == '\t'); ++i)
            ;
        if (i + k >= len || !i_same(v + i, k, name) || v[i + k] != '=')
            continue;
        i += k + 1;
        if (v[i] == '"')
        {
            for (e = ++i; e < len && v[e] != '"'; ++e)
                ;
        }
        else
            for (e = i; e < len && v[e] != ';' && v[e] != ' '; ++e)
                ;
        *n = e - i;
        return v + i;
    }
    return NULL;
}

/* Is it a header's name; a value: one line of it */
static int i_token(const char *s)
{
    if (*s == '\0')
        return 0;
    for (; *s != '\0'; ++s)
        if ((unsigned char)*s <= 0x20 || (unsigned char)*s >= 0x7F || strchr("()<>@,;:\\\"/[]?={}", *s) != NULL)
            return 0;
    return 1;
}

static void i_drophead(i_Buf *lines, const char *name)
{
    const char *v;
    size_t n;
    while (lines->b != NULL && (v = i_head(lines->b, name, &n)) != NULL)
    {
        char *from = (char *)v, *to = (char *)v + n + 2;
        while (from > lines->b && from[-1] != '\n')
            --from;
        memmove(from, to, lines->n - (size_t)(to - lines->b) + 1);
        lines->n -= (size_t)(to - from);
    }
}

/*---------------------------------------------------------------------------*/
/* Cookies */

static void i_nocookie(i_Cookie *c)
{
    free(c->name);
    free(c->value);
    free(c->domain);
    free(c->path);
    free(c);
}

/* host is domain, or under it */
static int i_under(const char *host, const char *domain)
{
    size_t h = strlen(host), d = strlen(domain);
    uint8_t ip[4];
    return h == d ? strcmp(host, domain) == 0 : h > d && host[h - d - 1] == '.' && strcmp(host + h - d, domain) == 0 && !i_net_isip(host, ip);
}

/* "Wed, 21 Oct 2026 07:28:00 GMT" is over? */
static int i_past(const char *s, size_t n)
{
    static const char months[] = "janfebmaraprmayjunjulaugsepoctnovdec";
    char t[60], mon[4] = "";
    int d, y, hh = 0, mm = 0, ss = 0, m;
    const char *p;
    if (n >= sizeof(t))
        return 0;
    memcpy(t, s, n);
    t[n] = '\0';
    p = strchr(t, ',');
    if (p == NULL || sscanf(p + 1, " %d%*[- ]%3[A-Za-z]%*[- ]%d %d:%d:%d", &d, mon, &y, &hh, &mm, &ss) < 3)
        return 0;
    for (m = 0; m < 12 && !i_same(mon, 3, (char[]){months[m * 3], months[m * 3 + 1], months[m * 3 + 2], '\0'}); ++m)
        ;
    if (m == 12)
        return 0;
    if (y < 100)
        y += y < 70 ? 2000 : 1900;
    return ((double)(i_days(y, m + 1, d) - i_days(1970, 1, 1)) * 24 + hh) * 3600 + mm * 60 + ss <= (double)time(NULL);
}

/* A Set-Cookie line of an answer from u */
static void i_cookie(i_Http *h, const i_Url *u, const char *v, size_t len)
{
    size_t n = 0, eq, k;
    const char *p;
    i_Cookie *c, **at;
    int gone;
    while (n < len && v[n] != ';')
        ++n;
    for (eq = 0; eq < n && v[eq] != '='; ++eq)
        ;
    if (eq == 0 || eq == n)
        return;
    c = i_alloc(sizeof(*c));
    c->name = i_dup(v, eq);
    c->value = i_dup(v + eq + 1, n - eq - 1);
    c->only = 1;
    p = i_param(v, len, "domain", &k);
    while (p != NULL && k > 0 && *p == '.')
        ++p, --k;
    if (p != NULL && k > 0)
    {
        size_t i;
        c->domain = i_dup(p, k);
        for (i = 0; i < k; ++i)
            c->domain[i] = (char)i_lower((unsigned char)c->domain[i]);
        c->only = 0;
        /* (not another's, nor all of .com's) */
        if (!i_under(u->host, c->domain) || (strchr(c->domain, '.') == NULL && strcmp(c->domain, u->host) != 0))
        {
            i_nocookie(c);
            return;
        }
    }
    else
        c->domain = i_dup(u->host, strlen(u->host));
    p = i_param(v, len, "path", &k);
    if (p != NULL && k > 0 && *p == '/')
        c->path = i_dup(p, k);
    else
    {
        k = strcspn(u->path, "?");
        while (k > 1 && u->path[k - 1] != '/')
            --k;
        c->path = i_dup(u->path, k > 1 ? k - 1 : 1);
    }
    for (k = n; k < len;)
    {
        size_t e;
        for (++k; k < len && v[k] == ' '; ++k)
            ;
        for (e = k; e < len && v[e] != ';'; ++e)
            ;
        c->secure |= i_same(v + k, e - k, "secure");
        k = e;
    }
    p = i_param(v, len, "max-age", &k);
    if (p != NULL)
        gone = k > 0 && (*p == '-' || strspn(p, "0") >= k);
    else
    {
        /* (its value has blanks: up to the ;) */
        p = i_param(v, len, "expires", &k);
        for (k = 0; p != NULL && p + k < v + len && p[k] != ';'; ++k)
            ;
        gone = p != NULL && i_past(p, k);
    }
    for (at = &h->jar; *at != NULL; at = &(*at)->next)
    {
        i_Cookie *o = *at;
        if (strcmp(o->name, c->name) == 0 && strcmp(o->domain, c->domain) == 0 && strcmp(o->path, c->path) == 0)
        {
            *at = o->next;
            i_nocookie(o);
            break;
        }
    }
    if (gone)
    {
        i_nocookie(c);
        return;
    }
    for (at = &h->jar; *at != NULL; at = &(*at)->next)
        ;
    *at = c;
}

static void i_cookies(const i_Http *h, const i_Url *u, i_Buf *out)
{
    const i_Cookie *c;
    int any = 0;
    for (c = h->jar; c != NULL; c = c->next)
    {
        size_t n = strlen(c->path);
        if ((c->only ? strcmp(u->host, c->domain) != 0 : !i_under(u->host, c->domain)) || (c->secure && !u->tls) || strncmp(u->path, c->path, n) != 0 ||
            (c->path[n - 1] != '/' && u->path[n] != '/' && u->path[n] != '?' && u->path[n] != '\0'))
            continue;
        i_puts(out, any ? "; " : "Cookie: ");
        i_puts(out, c->name);
        i_puts(out, "=");
        i_puts(out, c->value);
        any = 1;
    }
    if (any)
        i_puts(out, "\r\n");
}

/*---------------------------------------------------------------------------*/
/* The exchange */

static void i_basic(i_Buf *out, const char *user, const char *pass)
{
    static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    i_Buf t = {0};
    size_t i;
    i_puts(&t, user);
    i_puts(&t, ":");
    i_puts(&t, pass != NULL ? pass : "");
    i_puts(out, "Authorization: Basic ");
    for (i = 0; i < t.n; i += 3)
    {
        const unsigned char *b = (const unsigned char *)t.b + i;
        size_t k = t.n - i;
        uint32_t v = (uint32_t)b[0] << 16 | (k > 1 ? (uint32_t)b[1] << 8 : 0) | (k > 2 ? b[2] : 0);
        char q[4] = {digits[v >> 18], digits[v >> 12 & 63], k > 1 ? digits[v >> 6 & 63] : '=', k > 2 ? digits[v & 63] : '='};
        i_put(out, q, 4);
    }
    i_puts(out, "\r\n");
    free(t.b);
}

static void i_noanswer(i_Http *h)
{
    free(h->reason);
    free(h->head);
    free(h->body);
    h->reason = h->head = h->body = NULL;
    h->status = h->len = 0;
}

/* The answer: its status, headers and body into h */
static int i_answer(i_Conn *c, i_Http *h, int nobody)
{
    i_Buf l = {0}, head = {0}, body = {0};
    size_t room = i_HEADERS, n;
    const char *v;
    int ok = 0, chunked;
    for (;;)
    {
        const char *p;
        int code = 0, i;
        head.n = 0;
        i_put(&head, "", 0);
        if (!i_line(c, &l, &room))
            goto end;
        p = l.b;
        if (strncmp(p, "HTTP/", 5) != 0 || (p = strchr(p, ' ')) == NULL)
            goto bad;
        while (*p == ' ')
            ++p;
        for (i = 0; i < 3 && p[i] >= '0' && p[i] <= '9'; ++i)
            code = code * 10 + p[i] - '0';
        if (i != 3 || code < 100 || (p[3] != ' ' && p[3] != '\0'))
            goto bad;
        p += 3;
        while (*p == ' ')
            ++p;
        i_noanswer(h);
        h->status = code;
        h->reason = i_dup(p, strlen(p));
        for (;;)
        {
            if (!i_line(c, &l, &room))
                goto end;
            if (l.n == 0)
                break;
            if (strlen(l.b) != l.n || strchr(l.b, '\r') != NULL)
                goto bad;
            if ((l.b[0] == ' ' || l.b[0] == '\t') && head.n > 0)
            {
                /* (a line that goes on, the old way) */
                head.n -= 2;
                i_puts(&head, " ");
                i_puts(&head, l.b + strspn(l.b, " \t"));
            }
            else
            {
                size_t k = strcspn(l.b, ":");
                if (l.b[k] == '\0')
                    goto bad;
                i_put(&head, l.b, k);
                i_puts(&head, ": ");
                p = l.b + k + 1;
                p += strspn(p, " \t");
                n = strlen(p);
                while (n > 0 && (p[n - 1] == ' ' || p[n - 1] == '\t'))
                    --n;
                i_put(&head, p, n);
            }
            i_puts(&head, "\r\n");
        }
        if (code >= 200 || code == 101)
            break;
    }
    h->head = head.b;
    head.b = NULL;
    v = c->web ? NULL : i_head(h->head, "Transfer-Encoding", &n);
    chunked = v != NULL && n >= 7 && i_same(v + n - 7, 7, "chunked");
    if (nobody || h->status == 204 || h->status == 304 || h->status == 101)
        ok = 1;
    else if (chunked)
    {
        for (;;)
        {
            int64_t k = 0;
            int i;
            room = i_HEADERS;
            if (!i_line(c, &l, &room))
                goto end;
            for (i = 0; i < 9; ++i)
            {
                int d = l.b[i] >= '0' && l.b[i] <= '9' ? l.b[i] - '0' : i_lower(l.b[i]) >= 'a' && i_lower(l.b[i]) <= 'f' ? i_lower(l.b[i]) - 'a' + 10 : -1;
                if (d < 0)
                    break;
                k = k * 16 + d;
            }
            if (i == 0 || i == 9)
                goto bad;
            if (k == 0)
                break;
            if (!i_take(c, &body, k) || !i_line(c, &l, &room))
                goto end;
            if (l.n != 0)
                goto bad;
        }
        do
            if (!i_line(c, &l, &room))
                goto end;
        while (l.n != 0);
        ok = 1;
    }
    else
    {
        int64_t len = -1;
        v = c->web ? NULL : i_head(h->head, "Content-Length", &n);
        if (v != NULL)
        {
            size_t i;
            for (i = 0, len = 0; i < n && v[i] >= '0' && v[i] <= '9' && len < INT64_MAX / 20; ++i)
                len = len * 10 + v[i] - '0';
            if (i == 0 || (i < n && v[i] != ','))
                goto bad;
        }
        ok = i_take(c, &body, len);
    }
    h->body = body.b;
    h->len = (int32_t)body.n;
    body.b = NULL;
    goto end;
bad:
    i_fail(c->why, i_EANSWER, "The server returned an invalid or unrecognized response");
end:
    free(l.b);
    free(head.b);
    free(body.b);
    return ok && c->why->code == 0;
}

#if defined(__EMSCRIPTEN__)
/* The browser asks: the answer as a server would give it, kept in Module till nbh_take has it. -1: there is no
   XMLHttpRequest here, -2: it failed (no backslash in an EM_JS) */
EM_JS(int, nbh_send, (const char *method, const char *url, const char *user, const char *pass, const char *head, const char *body, int len), {
    if (typeof XMLHttpRequest === "undefined")
        return -1;
    try {
        var x = new XMLHttpRequest();
        if (user !== 0) x.open(UTF8ToString(method), UTF8ToString(url), false, UTF8ToString(user), UTF8ToString(pass));
        else x.open(UTF8ToString(method), UTF8ToString(url), false);
        x.overrideMimeType("text/plain; charset=x-user-defined");
        UTF8ToString(head).split(String.fromCharCode(13, 10)).forEach(function (l) {
            var k = l.indexOf(":");
            if (k > 0) try { x.setRequestHeader(l.slice(0, k), l.slice(k + 1).trim()); } catch (e) {}
        });
        x.send(len >= 0 ? HEAPU8.slice(body, body + len) : null);
        if (x.status === 0) return -2;
        var nl = String.fromCharCode(13, 10);
        var h = new TextEncoder().encode("HTTP/1.1 " + x.status + " " + x.statusText + nl + x.getAllResponseHeaders() + nl);
        var t = x.responseText;
        var b = new Uint8Array(h.length + t.length);
        b.set(h);
        for (var i = 0; i < t.length; ++i) b[h.length + i] = t.charCodeAt(i) & 255;
        Module["nbhAnswer"] = b;
        return b.length;
    } catch (e) {
        return -2;
    }
});

EM_JS(int, nbh_take, (char *to, int from, int n), {
    var b = Module["nbhAnswer"];
    var k = Math.min(n, b.length - from);
    HEAPU8.set(b.subarray(from, from + k), to);
    if (from + k >= b.length) Module["nbhAnswer"] = null;
    return k;
});
#endif

/* One request to u and its answer */
static int i_once(i_Http *h, const char *method, const i_Url *u, const i_Buf *req, const char *user, const char *pass, const char *body, int32_t len, i_Why *why)
{
    i_Conn *c = i_alloc(sizeof(*c));
    i_Buf out = {0};
    size_t n;
    char t[40];
    int ok, dflt = u->port == (u->tls ? 443 : 80);
    c->why = why;
    c->s = -1;
#if defined(__EMSCRIPTEN__)
    {
        int got, at = 0;
        i_puts(&out, u->tls ? "https://" : "http://");
        i_puts(&out, u->host);
        if (!dflt)
        {
            snprintf(t, sizeof(t), ":%d", u->port);
            i_puts(&out, t);
        }
        i_puts(&out, u->path);
        got = nbh_send(method, out.b, user, pass != NULL ? pass : "", req->b != NULL ? req->b : "", body, len);
        out.n = 0;
        if (got < 0)
            i_fail(why, i_ECONNECT, got == -1 ? "There is no network on this system" : "A connection with the server could not be established");
        else
        {
            /* (all of it is what i_answer reads: c->b would be too small) */
            i_Conn *all = realloc(c, sizeof(*c) + (size_t)got);
            if (all == NULL)
                gx_err(7);
            c = all;
            while (at < got)
                at += nbh_take(c->b + at, at, got - at);
            c->web = 1;
            c->n = got;
        }
        (void)n;
        ok = got >= 0 && i_answer(c, h, strcmp(method, "HEAD") == 0);
    }
#else
    i_puts(&out, method);
    i_puts(&out, " ");
    i_puts(&out, u->path);
    i_puts(&out, " HTTP/1.1\r\n");
    if (i_head(req->b, "Host", &n) == NULL)
    {
        i_puts(&out, "Host: ");
        i_puts(&out, u->host);
        if (!dflt)
        {
            snprintf(t, sizeof(t), ":%d", u->port);
            i_puts(&out, t);
        }
        i_puts(&out, "\r\n");
    }
    if (i_head(req->b, "Accept", &n) == NULL)
        i_puts(&out, "Accept: */*\r\n");
    if (i_head(req->b, "User-Agent", &n) == NULL)
    {
        i_puts(&out, "User-Agent: ");
        i_puts(&out, h->agent != NULL ? h->agent : "gxBasic");
        i_puts(&out, "\r\n");
    }
    if (req->n > 0)
        i_put(&out, req->b, req->n);
    if (user != NULL)
        i_basic(&out, user, pass);
    i_cookies(h, u, &out);
    if (len >= 0 || strcmp(method, "POST") == 0 || strcmp(method, "PUT") == 0)
    {
        snprintf(t, sizeof(t), "Content-Length: %d\r\n", (int)(len > 0 ? len : 0));
        i_puts(&out, t);
    }
    i_puts(&out, "Connection: close\r\n\r\n");
    /* (a small body in the same packet) */
    if (len > 0 && len < 16384)
    {
        i_put(&out, body, (size_t)len);
        len = 0;
    }
    ok = i_dial(c, h, u) && i_out(c, out.b, out.n);
    if (ok && len > 0 && !i_out(c, body, (size_t)len))
        ok = 0;
    ok = ok && i_answer(c, h, strcmp(method, "HEAD") == 0);
    i_hangup(c);
#endif
    free(out.b);
    free(c);
    return ok;
}

/* The request, and where the answers send it */
static int i_go(i_Http *h, const char *body, int32_t len, i_Why *why)
{
    char *method = i_dup(h->method, strlen(h->method));
    i_Url u = {0}, next;
    i_Buf req = {0};
    int hops = 0, ok, asked = 0;
    const char *user = NULL, *pass = NULL, *v;
    size_t n;
    if (h->req.n > 0)
        i_put(&req, h->req.b, h->req.n);
    u.tls = h->url.tls;
    u.port = h->url.port;
    u.host = i_dup(h->url.host, strlen(h->url.host));
    u.path = i_dup(h->url.path, strlen(h->url.path));
    for (;;)
    {
        int k;
        ok = i_once(h, method, &u, &req, user, pass, body, len, why);
        if (!ok)
            break;
        for (k = 0; (v = i_header(h->head, "Set-Cookie", 10, k, &n)) != NULL; ++k)
            i_cookie(h, &u, v, n);
        if (h->status == 401 && !asked && (h->user != NULL || h->url.user != NULL))
        {
            /* The name and the password go to the server that asks for them, the one Open named */
            for (k = 0; (v = i_header(h->head, "WWW-Authenticate", 16, k, &n)) != NULL && !(n >= 5 && i_same(v, 5, "basic")); ++k)
                ;
            asked = 1;
            if (v != NULL && u.tls == h->url.tls && u.port == h->url.port && strcmp(u.host, h->url.host) == 0)
            {
                user = h->user != NULL ? h->user : h->url.user;
                pass = h->user != NULL ? h->pass : h->url.pass;
                continue;
            }
        }
        if (h->noredirect || (h->status != 301 && h->status != 302 && h->status != 303 && h->status != 307 && h->status != 308) ||
            (v = i_head(h->head, "Location", &n)) == NULL)
            break;
        {
            char *to = i_dup(v, n);
            ok = i_parse(&next, to, &u, why);
            free(to);
        }
        if (!ok || ++hops > i_REDIRECTS || (u.tls && !next.tls))
        {
            /* (nor from https to http) */
            why->code = 0;
            ok = i_fail(why, i_EREDIRECT, "The HTTP redirect request failed");
            i_nourl(&next);
            break;
        }
        if (h->status < 307 && strcmp(method, "HEAD") != 0 && (h->status == 303 || strcmp(method, "POST") == 0) && strcmp(method, "GET") != 0)
        {
            free(method);
            method = i_dup("GET", 3);
            body = NULL;
            len = -1;
            i_drophead(&req, "Content-Type");
        }
        if (strcmp(next.host, u.host) != 0 || next.port != u.port || next.tls != u.tls)
        {
            /* (what was meant for the first server) */
            i_drophead(&req, "Authorization");
            i_drophead(&req, "Cookie");
            i_drophead(&req, "Host");
            user = pass = NULL;
        }
        i_nourl(&u);
        u = next;
    }
    i_nourl(&u);
    free(method);
    free(req.b);
    if (!ok)
        i_noanswer(h);
    return ok;
}

/*---------------------------------------------------------------------------*/
/* The class */

static void i_http_init(GxObj *o)
{
    i_Http *h = (i_Http *)o;
    h->limit[1] = 60000;
    h->limit[2] = h->limit[3] = 30000;
}

static void i_http_fields(GxObj *o)
{
    i_Http *h = (i_Http *)o;
    i_noanswer(h);
    i_nourl(&h->url);
    free(h->method);
    free(h->user);
    free(h->pass);
    free(h->agent);
    free(h->req.b);
    while (h->jar != NULL)
    {
        i_Cookie *c = h->jar;
        h->jar = c->next;
        i_nocookie(c);
    }
}

static void i_open(i_Http *h, int32_t nargs, GxVar *args)
{
    i_Args a = {0};
    i_Why why = {0};
    GxStr m = i_argstr(&a, args[0]), u = i_argstr(&a, args[1]), user = NULL, pass = NULL;
    i_Url url;
    char *s;
    if (nargs > 3 && args[3].vt != GXV_EMPTY && args[3].vt != GXV_NULL && args[3].vt != GXV_ERROR)
        user = i_argstr(&a, args[3]);
    if (nargs > 4 && args[4].vt != GXV_EMPTY && args[4].vt != GXV_NULL && args[4].vt != GXV_ERROR)
        pass = i_argstr(&a, args[4]);
    if (!i_token(gx_cstr(m)))
        gx_err(5);
    if (!i_parse(&url, gx_cstr(u), NULL, &why))
    {
        i_nourl(&url);
        i_errf(why.code, "%s", why.text);
    }
    i_noanswer(h);
    i_nourl(&h->url);
    h->url = url;
    free(h->method);
    h->method = i_dup(m->s, (size_t)m->len);
    /* (their names in capitals, another as it is) */
    for (s = h->method; *s != '\0'; ++s)
        if (i_same(h->method, strlen(h->method), "get") || i_same(h->method, strlen(h->method), "post") || i_same(h->method, strlen(h->method), "put") ||
            i_same(h->method, strlen(h->method), "head") || i_same(h->method, strlen(h->method), "delete") || i_same(h->method, strlen(h->method), "options"))
            *s = (char)(*s >= 'a' && *s <= 'z' ? *s - 32 : *s);
    free(h->user);
    free(h->pass);
    h->user = user != NULL ? i_dup(gx_cstr(user), (size_t)user->len) : NULL;
    h->pass = pass != NULL ? i_dup(gx_cstr(pass), (size_t)pass->len) : NULL;
    h->req.n = 0;
    if (h->req.b != NULL)
        h->req.b[0] = '\0';
    h->state = 1;
    i_argsdone(&a);
}

static void i_mustopen(const i_Http *h, int sent)
{
    if (h->state == 0)
        i_errf(i_ENOTOPEN, "This method cannot be called until the open method has been called.");
    if (sent && h->state == 4)
        i_errf(i_ESENT, "This method cannot be called after the send method has been called.");
}

static void i_setheader(i_Http *h, GxVar *args)
{
    static const char *const once[] = {"Content-Type", "User-Agent", "Accept", "Host", "Authorization", "Cookie"};
    i_Args a = {0};
    GxStr name = i_argstr(&a, args[0]), value = i_argstr(&a, args[1]);
    const char *p;
    size_t i;
    i_mustopen(h, 1);
    if (!i_token(gx_cstr(name)))
        gx_err(5);
    for (p = gx_cstr(value), i = 0; value != NULL && i < (size_t)value->len; ++i)
        if (p[i] == '\r' || p[i] == '\n' || p[i] == '\0')
            gx_err(5);
    /* (what the request says about itself is not the program's) */
    if (!gx_ieq(name->s, "Content-Length") && !gx_ieq(name->s, "Transfer-Encoding") && !gx_ieq(name->s, "Connection"))
    {
        for (i = 0; i < sizeof(once) / sizeof(*once); ++i)
            if (gx_ieq(name->s, once[i]))
                i_drophead(&h->req, once[i]);
        i_put(&h->req, name->s, (size_t)name->len);
        i_puts(&h->req, ": ");
        i_puts(&h->req, p);
        i_puts(&h->req, "\r\n");
    }
    i_argsdone(&a);
}

static void i_sendit(i_Http *h, int32_t nargs, GxVar *args)
{
    i_Args a = {0};
    i_Hold xml;
    i_Why why = {0};
    const char *body = NULL;
    int32_t len = -1;
    int held = 0;
    i_mustopen(h, 1);
    if (nargs > 0 && args[0].vt != GXV_EMPTY && args[0].vt != GXV_NULL && args[0].vt != GXV_ERROR)
    {
        GxVar t = {0};
        if (args[0].vt == (GXV_ARRAY | GXV_BYTE))
        {
            body = args[0].u.a != NULL ? args[0].u.a->data : "";
            len = args[0].u.a != NULL ? (int32_t)gx_acount(args[0].u.a) : 0;
        }
        else if (args[0].vt == GXV_OBJECT && i_dom_text(args[0].u.o, &t))
        {
            size_t n;
            i_hold(&xml, t);
            held = 1;
            body = gx_cstr(t.u.s);
            len = t.u.s != NULL ? t.u.s->len : 0;
            if (i_head(h->req.b, "Content-Type", &n) == NULL)
                i_puts(&h->req, "Content-Type: text/xml\r\n");
        }
        else
        {
            GxStr s = i_argstr(&a, args[0]);
            body = gx_cstr(s);
            len = s != NULL ? s->len : 0;
        }
    }
    if (len == 0 || strcmp(h->method, "GET") == 0 || strcmp(h->method, "HEAD") == 0)
        len = -1;
    i_noanswer(h);
    i_go(h, body, len, &why);
    if (held)
        i_unhold(&xml);
    i_argsdone(&a);
    if (why.code != 0)
        i_errf(why.code, "%s", why.text);
    h->state = 4;
}

/* The body's character set: its Content-Type's, else what its first bytes say, else UTF-8 */
static int32_t i_bodyset(const i_Http *h, int32_t *skip)
{
    size_t n, k;
    const char *v = i_head(h->head, "Content-Type", &n), *cs = v != NULL ? i_param(v, n, "charset", &k) : NULL;
    int32_t cp = i_bom(h->body != NULL ? h->body : "", h->len, skip);
    if (cp != 0)
        return cp;
    cp = cs != NULL ? i_charset(cs, k) : -1;
    return cp > 0 ? cp : 0;
}

static GxVar i_string(const char *s, size_t n)
{
    GxVar v = {0};
    int32_t len = 0;
    char *t = n > 0 ? i_fromset(s, (int32_t)n, 65001, &len) : NULL;
    v.vt = GXV_STRING;
    v.u.s = t != NULL ? gx_snew(t, len) : NULL;
    free(t);
    return v;
}

static GxVar i_bodytext(const i_Http *h)
{
    int32_t skip = 0, cp = i_bodyset(h, &skip), len = 0;
    GxVar v = {0};
    char *t = i_fromset(h->body != NULL ? h->body + skip : "", h->len - skip, cp != 0 ? cp : 65001, &len);
    v.vt = GXV_STRING;
    v.u.s = t != NULL ? gx_snew(t, len) : NULL;
    free(t);
    return v;
}

static int i_http_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Http *h = (i_Http *)o;
    int call = (kind & GX_METHOD) != 0, get = (kind & (GX_GET | GX_METHOD)) != 0 && nargs == 0;
    if (gx_ieq(name, "Open") && call && nargs >= 2 && nargs <= 5)
        i_open(h, nargs, args);
    else if (gx_ieq(name, "SetRequestHeader") && call && nargs == 2)
        i_setheader(h, args);
    else if (gx_ieq(name, "Send") && call && nargs <= 1)
        i_sendit(h, nargs, args);
    else if (gx_ieq(name, "Abort") && call && nargs == 0)
    {
        i_noanswer(h);
        h->state = 0;
    }
    else if (gx_ieq(name, "ReadyState") && get)
        *result = gx_vfromi(h->state, GXV_LONG);
    else if (gx_ieq(name, "WaitForResponse") && call && nargs <= 1)
    {
        i_mustopen(h, 0);
        *result = gx_vfromb(GX_B(h->state == 4));
    }
    else if (gx_ieq(name, "SetTimeouts") && call && nargs == 4)
    {
        int32_t t[4], i;
        for (i = 0; i < 4; ++i)
            if ((t[i] = (int32_t)gx_v2ll(args[i])) < 0)
                gx_err(5);
        memcpy(h->limit, t, sizeof(t));
    }
    else if (gx_ieq(name, "SetCredentials") && call && (nargs == 2 || nargs == 3))
    {
        i_Args a = {0};
        GxStr user = i_argstr(&a, args[0]), pass = i_argstr(&a, args[1]);
        i_mustopen(h, 1);
        if (nargs == 3 && (int32_t)gx_v2ll(args[2]) != 0)
            i_errf(445, "There are no proxies here: HTTPREQUEST_SETCREDENTIALS_FOR_SERVER only");
        free(h->user);
        free(h->pass);
        h->user = i_dup(gx_cstr(user), user != NULL ? (size_t)user->len : 0);
        h->pass = i_dup(gx_cstr(pass), pass != NULL ? (size_t)pass->len : 0);
        i_argsdone(&a);
    }
    else if (gx_ieq(name, "Option") && nargs >= 1 && (((kind & GX_LET) && nargs == 2) || ((kind & (GX_GET | GX_METHOD)) && nargs == 1)))
    {
        int32_t what = (int32_t)gx_v2ll(args[0]);
        if (what != 0 && what != 6)
            i_errf(445, what == 4 ? "A server's certificate is always checked" : "Option: only the user agent (0) and the redirects (6)");
        if (nargs == 1)
            *result = what == 6 ? gx_vfromb(GX_B(!h->noredirect)) : i_string(h->agent != NULL ? h->agent : "gxBasic", h->agent != NULL ? strlen(h->agent) : 7);
        else if (what == 6)
            h->noredirect = !gx_v2b(args[1]);
        else
        {
            i_Args a = {0};
            GxStr s = i_argstr(&a, args[1]);
            if (strpbrk(gx_cstr(s), "\r\n") != NULL)
                gx_err(5);
            free(h->agent);
            h->agent = i_dup(gx_cstr(s), strlen(gx_cstr(s)));
            i_argsdone(&a);
        }
    }
    else if (gx_ieq(name, "Status") || gx_ieq(name, "StatusText") || gx_ieq(name, "ResponseText") || gx_ieq(name, "ResponseBody") || gx_ieq(name, "ResponseXML") ||
             gx_ieq(name, "GetAllResponseHeaders") || gx_ieq(name, "GetResponseHeader"))
    {
        int one = gx_ieq(name, "GetResponseHeader");
        if (!(kind & (GX_GET | GX_METHOD)) || nargs != one)
            return 0;
        if (h->state != 4)
            i_errf(i_EPENDING, "The data necessary to complete this operation is not yet available.");
        if (one)
        {
            i_Args a = {0};
            GxStr s = i_argstr(&a, args[0]);
            size_t n = 0;
            const char *v = i_header(h->head, gx_cstr(s), s != NULL ? (size_t)s->len : 0, 0, &n);
            *result = i_string(v, n);
            i_argsdone(&a);
        }
        else if (gx_ieq(name, "Status"))
            *result = gx_vfromi(h->status, GXV_LONG);
        else if (gx_ieq(name, "StatusText"))
            *result = i_string(h->reason, strlen(h->reason));
        else if (gx_ieq(name, "GetAllResponseHeaders"))
        {
            char *t = i_alloc(strlen(h->head) + 3);
            strcpy(t, h->head);
            strcat(t, "\r\n");
            *result = i_string(t, strlen(t));
            free(t);
        }
        else if (gx_ieq(name, "ResponseText"))
            *result = i_bodytext(h);
        else if (gx_ieq(name, "ResponseXML"))
        {
            int32_t skip;
            result->vt = GXV_OBJECT;
            result->u.o = i_dom_new(h->body != NULL ? h->body : "", h->len, i_bodyset(h, &skip));
        }
        else if (h->body != NULL)
        {
            GxArray *b = i_anew(GXT_BYTE, 1, 0, h->len);
            memcpy(b->data, h->body, (size_t)h->len);
            result->vt = GXV_ARRAY | GXV_BYTE;
            result->u.a = b;
        }
    }
    else
        return 0;
    return 1;
}

const GxClass gx_http_class = {"XMLHTTP", sizeof(i_Http), i_http_init, NULL, i_http_fields, i_http_invoke, NULL};

/*---------------------------------------------------------------------------*/

char *i_http_get(GxStr url, int32_t *len, char *why, size_t size)
{
    i_Why w = {0};
    i_Http *h = i_alloc(sizeof(*h));
    char *b = NULL;
    i_http_init(&h->o);
    h->method = i_dup("GET", 3);
    if (i_parse(&h->url, gx_cstr(url), NULL, &w) && i_go(h, NULL, -1, &w))
    {
        if (h->status == 200)
        {
            b = h->body != NULL ? h->body : i_dup("", 0);
            *len = h->len;
            h->body = NULL;
        }
        else
            i_fail(&w, h->status, "The server says %d %s", (int)h->status, h->reason);
    }
    snprintf(why, size, "%s", w.text);
    i_http_fields(&h->o);
    free(h);
    return b;
}
