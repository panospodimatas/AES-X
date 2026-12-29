/*
 * AES-X
 * gxrt: network connections (A13 V6): VB6's Winsock control as a class, Winsock or Socket.
 *
 * Its events come to a WithEvents variable while the program waits: in a form's loop (gx_sockets_fn's timer calls
 * gx_sockets_poll) and in DoEvents, never inside a method. A String goes out as UTF-8 and comes back from it; a Byte
 * array as it is. The errors are Winsock's numbers on every system. No sockets on the web page and the Atari: Connect,
 * Listen and Bind are errors there.
 */

#include "gxnet.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>

/* State */
enum
{
    S_CLOSED = 0,
    S_OPEN = 1,
    S_LISTENING = 2,
    S_CONNECTING = 6,
    S_CONNECTED = 7,
    S_CLOSING = 8,
    S_ERROR = 9
};

/* Its events, as gxbasic numbers them (emit.c's i_LIB_EVENTS) */
enum
{
    E_CONNECT = 0,
    E_REQUEST,
    E_ARRIVAL,
    E_COMPLETE,
    E_PROGRESS,
    E_CLOSE,
    E_ERROR
};

enum
{
    i_BADSTATE = 40006,
    i_FULL = 8 << 20 /* so much waits for GetData: no more is read till then */
};

typedef struct i_sock_s i_Sock;
struct i_sock_s
{
    GxObj o;
    i_Sock *next; /* i_ALL: those that have a socket, or an error to tell */
    int listed;
    uint32_t turn; /* the last round of gx_sockets_poll that saw it */
    int state;
    int udp;
    int32_t s;
    int32_t localport; /* what the program asked for */
    char *host;
    int32_t port;
    uint8_t ip[4]; /* the other side's */
    int known;     /* ip is */
    int32_t from;  /* its port */
    char *in;      /* what came: at..n */
    size_t at;
    size_t n;
    size_t cap;
    char *out; /* what waits to go: o_at..o_n */
    size_t o_at;
    size_t o_n;
    size_t o_cap;
    int32_t sent; /* since the last SendProgress */
    int32_t fault; /* an Error to raise */
    int told;      /* 0: it is connected but Connect was not raised */
    int mute;      /* (Accept's: no Connect) */
};

static i_Sock *i_ALL = NULL;
static uint32_t i_TURN = 0;
static int32_t i_CALLER = -1; /* the connection ConnectionRequest speaks of: Accept takes it */

void (*gx_sockets_fn)(int32_t on);

/*---------------------------------------------------------------------------*/
/* The errors */

static const struct
{
    int32_t number;
    const char *text;
} i_TEXTS[] = {{10013, "Permission denied"},
               {10024, "Too many open sockets"},
               {10040, "Datagram is too large to fit into the buffer and is truncated"},
               {10048, "Address in use"},
               {10049, "Address not available from the local machine"},
               {10050, "Network subsystem failed"},
               {10051, "The network cannot be reached from this host at this time"},
               {10052, "Connection has timed out when SO_KEEPALIVE is set"},
               {10053, "Connection is aborted due to timeout or other failure"},
               {10054, "The connection is reset by remote side"},
               {10055, "No buffer space is available"},
               {10057, "Socket is not connected"},
               {10058, "Socket has been shut down"},
               {10060, "The attempt to connect timed out"},
               {10061, "The attempt to connect was forcefully rejected"},
               {10065, "The host cannot be reached at this time"},
               {11001, "Host not found"},
               {i_BADSTATE, "Wrong protocol or connection state for the requested transaction or request"}};

static const char *i_text(int32_t number)
{
    size_t i;
    for (i = 0; i < sizeof(i_TEXTS) / sizeof(*i_TEXTS); ++i)
        if (i_TEXTS[i].number == number)
            return i_TEXTS[i].text;
    return "Network error";
}

static GX_NORETURN void i_no(int32_t number)
{
    if (number == 38)
        i_errf(10050, "There is no network on this system");
    i_errf(number, "%s", i_text(number));
}

/*---------------------------------------------------------------------------*/

static void i_list(i_Sock *s)
{
    if (s->listed)
        return;
    s->next = i_ALL;
    i_ALL = s;
    s->listed = 1;
    if (s->next == NULL && gx_sockets_fn != NULL)
        gx_sockets_fn(1);
}

static void i_unlist(i_Sock *s)
{
    i_Sock **p;
    if (!s->listed)
        return;
    for (p = &i_ALL; *p != s; p = &(*p)->next)
        ;
    *p = s->next;
    s->listed = 0;
    if (i_ALL == NULL && gx_sockets_fn != NULL)
        gx_sockets_fn(0);
}

/* What waits to go, as much as goes now; 0: it failed */
static int i_flush(i_Sock *s)
{
    while (s->o_at < s->o_n)
    {
        size_t left = s->o_n - s->o_at;
        int32_t k = i_net_send(s->s, s->out + s->o_at, left > 1 << 20 ? 1 << 20 : (int32_t)left);
        if (k < 0)
            return i_net_later(np_sock_error());
        s->o_at += (size_t)k;
        s->sent += k;
    }
    s->o_at = s->o_n = 0;
    return 1;
}

static void i_shut(i_Sock *s, int state)
{
    if (s->s >= 0)
    {
        if (state == S_CLOSED && s->o_at < s->o_n && s->state == S_CONNECTED)
        {
            /* (what SendData took still goes, for some seconds at most) */
            np_sock_blocking(s->s, 1);
            np_sock_settimeout(s->s, 5000);
            i_flush(s);
        }
        np_sock_close(s->s);
    }
    s->s = -1;
    s->state = state;
    s->o_at = s->o_n = 0;
    s->sent = 0;
}

static void i_reset(i_Sock *s)
{
    i_shut(s, S_CLOSED);
    s->at = s->n = 0;
    s->fault = s->mute = 0;
    s->told = 1;
    i_unlist(s);
}

/* An error in the background: told by the Error event */
static void i_broke(i_Sock *s, int32_t code)
{
    i_shut(s, S_ERROR);
    s->fault = i_net_winsock(code);
}

static void i_room(char **b, size_t *at, size_t *n, size_t *cap, size_t more)
{
    if (*at > 0)
    {
        memmove(*b, *b + *at, *n - *at);
        *n -= *at;
        *at = 0;
    }
    if (*cap - *n < more)
    {
        size_t c = (*n + more) * 2;
        char *t = realloc(*b, c);
        if (t == NULL)
            gx_err(7);
        *b = t;
        *cap = c;
    }
}

/*---------------------------------------------------------------------------*/
/* The methods */

static int32_t i_port(GxVar v)
{
    int64_t p = gx_v2ll(v);
    if (p < 0 || p > 65535)
        gx_err(380);
    return (int32_t)p;
}

static void i_sethost(i_Sock *s, GxVar v)
{
    i_Args a = {0};
    GxStr t = i_argstr(&a, v);
    free(s->host);
    s->host = i_alloc((t != NULL ? (size_t)t->len : 0) + 1);
    memcpy(s->host, gx_cstr(t), t != NULL ? (size_t)t->len : 0);
    s->known = 0;
    i_argsdone(&a);
}

/* RemoteHost's address: 0 there is none */
static int i_find(i_Sock *s)
{
    const char *h = s->host != NULL ? s->host : "";
    GxStr name;
    if (s->known)
        return 1;
    if (!i_net_isip(h, s->ip))
    {
        name = gx_snew(h, (int32_t)strlen(h));
        s->known = np_sock_lookup(name, s->ip) == 1;
        gx_sfree(&name);
        return s->known;
    }
    s->known = 1;
    return 1;
}

static void i_make(i_Sock *s)
{
    s->s = i_net_socket(s->udp);
    if (s->s < 0)
        i_no(np_sock_error() == 38 ? 38 : i_net_winsock(np_sock_error()));
}

/* The socket has LocalPort (0: any), and does not wait */
static void i_bind(i_Sock *s, const uint8_t *ip)
{
    if (i_net_bind(s->s, ip, s->localport) < 0 || np_sock_blocking(s->s, 0) < 0)
    {
        int32_t e = i_net_winsock(np_sock_error());
        i_shut(s, S_CLOSED);
        i_no(e);
    }
}

static void i_connect(i_Sock *s)
{
    int32_t r;
    int bound = s->state == S_OPEN && !s->udp; /* (Bind was called) */
    if (s->state != S_CLOSED && !bound)
        i_no(i_BADSTATE);
    if (s->udp)
    {
        /* (only where SendData sends to) */
        if (!i_find(s))
            i_no(11001);
        i_make(s);
        i_bind(s, NULL);
        s->state = S_OPEN;
        i_list(s);
        return;
    }
    if (!bound)
        i_make(s);
    if (!bound && s->localport != 0)
        i_bind(s, NULL);
    s->state = S_CONNECTING;
    s->told = 0;
    i_list(s);
    if (!i_find(s))
    {
        i_broke(s, 11001);
        return;
    }
    s->from = s->port;
    r = i_net_call(s->s, s->ip, s->port);
    if (r < 0)
        i_broke(s, np_sock_error());
}

static void i_accept(i_Sock *s, GxVar id)
{
    int32_t c = (int32_t)gx_v2ll(id);
    if (s->state != S_CLOSED || s->udp)
        i_no(i_BADSTATE);
    if (c < 0 || c != i_CALLER)
        i_errf(40014, "The argument passed to a function was not in the correct format or in the specified range");
    i_CALLER = -1;
    s->s = c;
    np_sock_blocking(c, 0);
    i_net_where(c, 1, s->ip, &s->from);
    s->port = s->from;
    s->known = 1;
    s->state = S_CONNECTED;
    s->told = 1;
    i_list(s);
}

static void i_send(i_Sock *s, GxVar v)
{
    i_Args a = {0};
    const char *b;
    size_t n;
    union
    {
        int16_t i;
        int32_t l;
        int64_t ll;
        float f;
        double d;
        uint8_t c;
    } raw;
    if (s->state != S_CONNECTED && !(s->udp && (s->state == S_OPEN || s->state == S_CLOSED)))
        i_no(i_BADSTATE);
    b = (const char *)&raw;
    switch (v.vt)
    {
    case GXV_ARRAY | GXV_BYTE:
        b = v.u.a != NULL ? v.u.a->data : "";
        n = v.u.a != NULL ? (size_t)gx_acount(v.u.a) : 0;
        break;
    case GXV_INTEGER:
    case GXV_BOOLEAN:
        raw.i = (int16_t)gx_v2ll(v);
        n = 2;
        break;
    case GXV_LONG:
        raw.l = (int32_t)gx_v2ll(v);
        n = 4;
        break;
    case GXV_LONGLONG:
        raw.ll = gx_v2ll(v);
        n = 8;
        break;
    case GXV_BYTE:
        raw.c = (uint8_t)gx_v2ll(v);
        n = 1;
        break;
    case GXV_SINGLE:
        raw.f = (float)gx_v2d(v);
        n = 4;
        break;
    case GXV_DOUBLE:
    case GXV_DATE:
        raw.d = gx_v2d(v);
        n = 8;
        break;
    default:
    {
        GxStr t = i_argstr(&a, v);
        b = gx_cstr(t);
        n = t != NULL ? (size_t)t->len : 0;
    }
    }
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    if (b == (const char *)&raw)
    {
        /* (the lowest byte first, as VB6 sends it) */
        char *p = (char *)&raw, *q = p + n - 1;
        for (; p < q; ++p, --q)
        {
            char t = *p;
            *p = *q;
            *q = t;
        }
    }
#endif
    if (s->udp)
    {
        if (!i_find(s))
            i_no(11001);
        if (s->state == S_CLOSED)
        {
            i_make(s);
            i_bind(s, NULL);
            s->state = S_OPEN;
            i_list(s);
        }
        if (n > 65507)
            i_no(10040);
        if (i_net_sendto(s->s, b, (int32_t)n, s->ip, s->port) < 0 && !i_net_later(np_sock_error()))
            i_no(i_net_winsock(np_sock_error()));
    }
    else
    {
        i_room(&s->out, &s->o_at, &s->o_n, &s->o_cap, n);
        memcpy(s->out + s->o_n, b, n);
        s->o_n += n;
        if (!i_flush(s))
            i_broke(s, np_sock_error());
    }
    i_argsdone(&a);
}

/* What GetData gives: type a VarType (gxbasic: the variable's), at most max bytes (-1 all); peek: it stays */
static GxVar i_get(i_Sock *s, int32_t type, int64_t max, int peek)
{
    GxVar v = {0};
    size_t n = s->n - s->at, i;
    const char *b = s->in != NULL ? s->in + s->at : "";
    uint8_t raw[8] = {0};
    if (s->state == S_CLOSED && n == 0)
        i_no(i_BADSTATE);
    if (max >= 0 && (size_t)max < n)
        n = (size_t)max;
    if (type == GXV_STRING)
    {
        /* A character that has not come whole yet waits for the rest of it */
        int32_t len = 0;
        char *t;
        for (i = 1; !s->udp && i <= 3 && i <= n; ++i)
        {
            unsigned char c = (unsigned char)b[n - i];
            if (c >= 0xC0)
            {
                if ((c >= 0xF0 ? 4u : c >= 0xE0 ? 3u : 2u) > i && s->state == S_CONNECTED)
                    n -= i;
                break;
            }
            if (c < 0x80)
                break;
        }
        t = i_fromset(b, (int32_t)n, 65001, &len);
        v.vt = GXV_STRING;
        v.u.s = t != NULL ? gx_snew(t, len) : NULL;
        free(t);
    }
    else if (type == (GXV_ARRAY | GXV_BYTE))
    {
        GxArray *a = i_anew(GXT_BYTE, 1, 0, (int32_t)n);
        memcpy(a->data, b, n);
        v.vt = GXV_ARRAY | GXV_BYTE;
        v.u.a = a;
    }
    else
    {
        size_t size = type == GXV_BYTE ? 1 : type == GXV_INTEGER || type == GXV_BOOLEAN ? 2 : type == GXV_LONG || type == GXV_SINGLE ? 4 : 8;
        uint64_t u = 0;
        if (type != GXV_BYTE && type != GXV_INTEGER && type != GXV_BOOLEAN && type != GXV_LONG && type != GXV_LONGLONG && type != GXV_SINGLE && type != GXV_DOUBLE && type != GXV_DATE)
            i_errf(40018, "Unsupported variant type");
        n = n < size ? n : size;
        memcpy(raw, b, n);
        for (i = 0; i < size; ++i)
            u |= (uint64_t)raw[i] << (8 * i);
        if (type == GXV_SINGLE)
        {
            uint32_t w = (uint32_t)u;
            float f;
            memcpy(&f, &w, 4);
            v.u.d = f;
        }
        else if (type == GXV_DOUBLE || type == GXV_DATE)
            memcpy(&v.u.d, &u, 8);
        else
            v.u.i = size == 2 ? (int16_t)u : size == 4 ? (int32_t)u : (int64_t)u;
        v.vt = type;
    }
    if (!peek)
    {
        /* (a datagram goes whole) */
        s->at = s->udp ? s->n : s->at + n;
        if (s->at == s->n)
            s->at = s->n = 0;
    }
    return v;
}

/* This computer's address on its network (no packet goes out for it) */
static void i_localip(const i_Sock *s, uint8_t *ip)
{
    static const uint8_t far[4] = {192, 0, 2, 1};
    int32_t port, u;
    memcpy(ip, "\x7F\0\0\1", 4);
    if (s->s >= 0 && i_net_where(s->s, 0, ip, &port) == 0 && (ip[0] | ip[1] | ip[2] | ip[3]) != 0)
        return;
    memcpy(ip, "\x7F\0\0\1", 4);
    u = i_net_socket(1);
    if (u < 0)
        return;
    if (i_net_call(u, far, 9) < 0 || i_net_where(u, 0, ip, &port) < 0 || (ip[0] | ip[1] | ip[2] | ip[3]) == 0)
        memcpy(ip, "\x7F\0\0\1", 4);
    np_sock_close(u);
}

/*---------------------------------------------------------------------------*/
/* The events */

static GxVar i_long(int64_t n) { return gx_vfromi(n, GXV_LONG); }

/* One round of s: the events it has now */
static void i_serve(i_Sock *s)
{
    GxVar a[7] = {{0}};
    int32_t i;
    if (s->state == S_CONNECTING && s->fault == 0)
    {
        int32_t r = np_sock_wait(s->s, 1, 0), e = r < 0 ? np_sock_error() : r > 0 ? i_net_called(s->s) : 0;
        if (e != 0)
            i_broke(s, e);
        else if (r > 0)
        {
            s->state = S_CONNECTED;
            s->told = 1;
            gx_raiseevent(&s->o, E_CONNECT, 0, NULL);
        }
    }
    if (s->state == S_LISTENING)
    {
        for (i = 0; i < 16 && s->state == S_LISTENING && np_sock_wait(s->s, 0, 0) > 0; ++i)
        {
            int32_t c = np_sock_accept(s->s, NULL, NULL), was = i_CALLER;
            if (c < 0)
                break;
            i_CALLER = c;
            a[0] = i_long(c);
            gx_raiseevent(&s->o, E_REQUEST, 1, a);
            if (i_CALLER == c)
                np_sock_close(c); /* (nobody took it) */
            i_CALLER = was;
        }
        return;
    }
    if (s->udp && s->state == S_OPEN)
    {
        for (i = 0; i < 64 && s->state == S_OPEN && s->at == s->n; ++i)
        {
            int32_t k, port = 0;
            uint8_t ip[4];
            i_room(&s->in, &s->at, &s->n, &s->cap, 65536);
            k = i_net_recvfrom(s->s, s->in, 65536, ip, &port);
            if (k < 0)
                break;
            s->n = (size_t)k;
            memcpy(s->ip, ip, 4);
            s->known = 1;
            s->from = s->port = port;
            a[0] = i_long(k);
            gx_raiseevent(&s->o, E_ARRIVAL, 1, a);
            if (k == 0)
                break;
        }
        return;
    }
    if (s->state == S_CONNECTED && (s->o_at < s->o_n || s->sent > 0))
    {
        if (!i_flush(s))
            i_broke(s, np_sock_error());
        else if (s->sent > 0)
        {
            int32_t left = (int32_t)(s->o_n - s->o_at);
            a[0] = i_long(s->sent);
            a[1] = i_long(left);
            s->sent = 0;
            gx_raiseevent(&s->o, E_PROGRESS, 2, a);
            if (left == 0 && s->state == S_CONNECTED && s->o_n == 0)
                gx_raiseevent(&s->o, E_COMPLETE, 0, NULL);
        }
    }
    if (s->state == S_CONNECTED)
    {
        size_t had = s->n - s->at;
        int over = 0;
        int32_t e = 0;
        while (s->n - s->at < i_FULL)
        {
            int32_t k;
            i_room(&s->in, &s->at, &s->n, &s->cap, 65536);
            k = (int32_t)np_sock_recv(s->s, s->in + s->n, 65536, 0);
            if (k > 0)
            {
                s->n += (size_t)k;
                if (s->n - s->at - had >= 1 << 20)
                    break; /* (the others' turn) */
                continue;
            }
            over = k == 0;
            if (k < 0 && !i_net_later(np_sock_error()))
                e = np_sock_error();
            break;
        }
        if (s->n - s->at > had)
        {
            a[0] = i_long((int64_t)(s->n - s->at));
            gx_raiseevent(&s->o, E_ARRIVAL, 1, a);
        }
        if (s->state != S_CONNECTED)
            return;
        if (over)
        {
            /* (what came can still be read: Close, then State is 8 till the program closes it) */
            s->state = S_CLOSING;
            gx_raiseevent(&s->o, E_CLOSE, 0, NULL);
        }
        else if (e != 0)
            i_broke(s, e);
    }
    if (s->fault != 0)
    {
        i_Hold text;
        GxVar t = {0};
        int32_t f = s->fault;
        s->fault = 0;
        t.vt = GXV_STRING;
        t.u.s = gx_snew(i_text(f), (int32_t)strlen(i_text(f)));
        i_hold(&text, t);
        a[0] = gx_vfromi(f, GXV_INTEGER);
        a[1].vt = GXV_STRING;
        a[1].u.s = gx_sref(t.u.s);
        a[2] = i_long(f);
        a[3].vt = GXV_STRING;
        a[4].vt = GXV_STRING;
        a[5] = i_long(0);
        a[6] = gx_vfromb(0);
        gx_raiseevent(&s->o, E_ERROR, 7, a);
        for (i = 0; i < 7; ++i)
            gx_vfree(&a[i]);
        i_unhold(&text);
    }
}

/* Every socket's events; how many sockets there are */
int32_t gx_sockets_poll(void)
{
    uint32_t turn;
    i_Sock *s;
    int32_t n = 0;
    if (i_ALL == NULL)
        return 0;
    turn = ++i_TURN;
    for (;;)
    {
        /* (a handler may close, free and make sockets: the list is looked through again) */
        i_Hold me;
        GxVar v = {0};
        for (s = i_ALL; s != NULL && (int32_t)(s->turn - turn) >= 0; s = s->next)
            ;
        if (s == NULL)
            break;
        s->turn = turn;
        ++n;
        v.vt = GXV_OBJECT;
        v.u.o = gx_oref(&s->o);
        i_hold(&me, v);
        i_serve(s);
        i_unhold(&me);
    }
    return n;
}

/*---------------------------------------------------------------------------*/
/* The class */

static void i_sock_init(GxObj *o)
{
    i_Sock *s = (i_Sock *)o;
    s->s = -1;
    s->told = 1;
    s->turn = i_TURN;
}

static void i_sock_fields(GxObj *o)
{
    i_Sock *s = (i_Sock *)o;
    i_reset(s);
    free(s->host);
    free(s->in);
    free(s->out);
}

static GxVar i_string(const char *t)
{
    GxVar v = {0};
    v.vt = GXV_STRING;
    v.u.s = gx_snew(t, (int32_t)strlen(t));
    return v;
}

static GxVar i_ipstr(const uint8_t *ip)
{
    char t[20];
    snprintf(t, sizeof(t), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
    return i_string(t);
}

static int i_given(int32_t nargs, const GxVar *args, int32_t i) { return i < nargs && args[i].vt != GXV_ERROR && args[i].vt != GXV_EMPTY; }

static int i_sock_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Sock *s = (i_Sock *)o;
    int call = (kind & GX_METHOD) != 0, get = (kind & (GX_GET | GX_METHOD)) != 0 && nargs == 0, let = (kind & GX_LET) != 0 && nargs == 1;
    uint8_t ip[4];
    char t[256];
    if (gx_ieq(name, "Connect") && call && nargs <= 2)
    {
        if (s->state != S_CLOSED)
            i_no(i_BADSTATE);
        if (i_given(nargs, args, 0))
            i_sethost(s, args[0]);
        if (i_given(nargs, args, 1))
            s->port = i_port(args[1]);
        i_connect(s);
    }
    else if (gx_ieq(name, "Listen") && call && nargs == 0)
    {
        if ((s->state != S_CLOSED && s->state != S_OPEN) || s->udp)
            i_no(i_BADSTATE);
        if (s->state == S_CLOSED)
        {
            i_make(s);
            i_bind(s, NULL);
        }
        if (np_sock_listen(s->s, 64) < 0)
        {
            int32_t e = i_net_winsock(np_sock_error());
            i_shut(s, S_CLOSED);
            i_no(e);
        }
        s->state = S_LISTENING;
        i_list(s);
    }
    else if (gx_ieq(name, "Bind") && call && nargs <= 2)
    {
        int given = i_given(nargs, args, 1);
        if (s->state != S_CLOSED)
            i_no(i_BADSTATE);
        if (i_given(nargs, args, 0))
            s->localport = i_port(args[0]);
        if (given)
        {
            i_Args a = {0};
            if (!i_net_isip(gx_cstr(i_argstr(&a, args[1])), ip))
                i_no(10049);
            i_argsdone(&a);
        }
        i_make(s);
        i_bind(s, given ? ip : NULL);
        s->state = S_OPEN;
        i_list(s);
    }
    else if (gx_ieq(name, "Accept") && call && nargs == 1)
        i_accept(s, args[0]);
    else if (gx_ieq(name, "Close") && call && nargs == 0)
        i_reset(s);
    else if (gx_ieq(name, "SendData") && call && nargs == 1)
        i_send(s, args[0]);
    else if ((gx_ieq(name, "GetData") || gx_ieq(name, "PeekData")) && call && nargs >= 1 && nargs <= 3)
    {
        /* (args[0]: the VarType of the variable that gets it: objects.c) */
        int64_t max = i_given(nargs, args, 2) ? gx_v2ll(args[2]) : -1;
        *result = i_get(s, (int32_t)gx_v2ll(args[i_given(nargs, args, 1) ? 1 : 0]), max, gx_ieq(name, "PeekData"));
    }
    else if (gx_ieq(name, "State") && get)
        *result = gx_vfromi(s->state, GXV_INTEGER);
    else if (gx_ieq(name, "BytesReceived") && get)
        *result = i_long((int64_t)(s->n - s->at));
    else if (gx_ieq(name, "SocketHandle") && get)
        *result = i_long(s->s);
    else if (gx_ieq(name, "Protocol") && get)
        *result = i_long(s->udp);
    else if (gx_ieq(name, "Protocol") && let)
    {
        int64_t p = gx_v2ll(args[0]);
        if (s->state != S_CLOSED)
            i_no(i_BADSTATE);
        if (p != 0 && p != 1)
            gx_err(380);
        s->udp = (int)p;
    }
    else if (gx_ieq(name, "LocalPort") && get)
    {
        int32_t port = s->localport;
        if (s->s >= 0)
            i_net_where(s->s, 0, ip, &port);
        *result = i_long(port);
    }
    else if (gx_ieq(name, "LocalPort") && let)
    {
        if (s->state != S_CLOSED)
            i_no(i_BADSTATE);
        s->localport = i_port(args[0]);
    }
    else if (gx_ieq(name, "RemotePort") && get)
        *result = i_long(s->port);
    else if (gx_ieq(name, "RemotePort") && let)
        s->port = i_port(args[0]);
    else if (gx_ieq(name, "RemoteHost") && get)
        *result = i_string(s->host != NULL ? s->host : "");
    else if (gx_ieq(name, "RemoteHost") && let)
        i_sethost(s, args[0]);
    else if (gx_ieq(name, "RemoteHostIP") && get)
        *result = s->known ? i_ipstr(s->ip) : i_string("");
    else if (gx_ieq(name, "LocalIP") && get)
    {
        i_localip(s, ip);
        *result = i_ipstr(ip);
    }
    else if (gx_ieq(name, "LocalHostName") && get)
        *result = i_string(i_net_hostname(t, sizeof(t)) == 0 ? t : "localhost");
    else
        return 0;
    return 1;
}

const GxClass gx_winsock_class = {"Winsock", sizeof(i_Sock), i_sock_init, NULL, i_sock_fields, i_sock_invoke, NULL};
