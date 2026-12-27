/*
 * AES-X
 * nprt: the C half of gxPascal's Sockets and SSockets units.
 *
 * Linux, BSD, GemX: the system's own calls. Windows: Winsock 2, ws2_32.dll
 * loaded at the first call (so no program needs it on its link line, and one
 * without sockets never loads it); a socket is the SOCKET's number, 32 bits
 * as Free Pascal has it (Windows's handles fit). The web page and the Atari
 * have no sockets (NP_NO_SOCK): every call fails there, with SocketError 38.
 *
 * A call that fails is -1, and np_sock_error says why: each thread its own,
 * kept until the thread's next call that fails.
 */

#if defined(_WIN32)
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

#include "nprt.h"
#include <errno.h>

#if defined(__wasm__) || defined(__EMSCRIPTEN__) || defined(__MINT__) || defined(__m68k__) || defined(__mc68000__)
#define NP_NO_SOCK 1
#elif !defined(_WIN32)
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#endif

#if !defined(_WIN32)
static _Thread_local int32_t i_sockerr = 0;
#endif

#if defined(NP_NO_SOCK)
/*---------------------------------------------------------------------------*/

#define U(x) (void)(x)

int32_t np_sock_error(void) { return i_sockerr; }
void np_sock_seterror(int32_t code) { i_sockerr = code; }
static int32_t i_none(void) { i_sockerr = 38; return -1; }

int32_t np_sock_socket(int32_t d, int32_t t, int32_t p) { U(d), U(t), U(p); return i_none(); }
int32_t np_sock_pair(int32_t d, int32_t t, int32_t p, int32_t *sv) { U(d), U(t), U(p), U(sv); return i_none(); }
int32_t np_sock_close(int32_t s) { U(s); return i_none(); }
intptr_t np_sock_recv(int32_t s, void *b, intptr_t n, int32_t f) { U(s), U(b), U(n), U(f); return i_none(); }
intptr_t np_sock_recvfrom(int32_t s, void *b, intptr_t n, int32_t f, void *a, void *l) { U(s), U(b), U(n), U(f), U(a), U(l); return i_none(); }
intptr_t np_sock_send(int32_t s, const void *b, intptr_t n, int32_t f) { U(s), U(b), U(n), U(f); return i_none(); }
intptr_t np_sock_sendto(int32_t s, const void *b, intptr_t n, int32_t f, const void *a, int32_t l) { U(s), U(b), U(n), U(f), U(a), U(l); return i_none(); }
int32_t np_sock_bind(int32_t s, const void *a, int32_t l) { U(s), U(a), U(l); return i_none(); }
int32_t np_sock_connect(int32_t s, const void *a, int32_t l) { U(s), U(a), U(l); return i_none(); }
int32_t np_sock_listen(int32_t s, int32_t n) { U(s), U(n); return i_none(); }
int32_t np_sock_accept(int32_t s, void *a, void *l) { U(s), U(a), U(l); return i_none(); }
int32_t np_sock_shutdown(int32_t s, int32_t how) { U(s), U(how); return i_none(); }
int32_t np_sock_name(int32_t s, void *a, void *l, int32_t peer) { U(s), U(a), U(l), U(peer); return i_none(); }
int32_t np_sock_getopt(int32_t s, int32_t v, int32_t o, void *p, void *l) { U(s), U(v), U(o), U(p), U(l); return i_none(); }
int32_t np_sock_setopt(int32_t s, int32_t v, int32_t o, const void *p, int32_t l) { U(s), U(v), U(o), U(p), U(l); return i_none(); }
int32_t np_sock_wait(int32_t s, int32_t what, int32_t ms) { U(s), U(what), U(ms); return i_none(); }
int32_t np_sock_blocking(int32_t s, int32_t on) { U(s), U(on); return i_none(); }
int32_t np_sock_avail(int32_t s) { U(s); return i_none(); }
int32_t np_sock_gettimeout(int32_t s) { U(s); return i_none(); }
int32_t np_sock_settimeout(int32_t s, int32_t ms) { U(s), U(ms); return i_none(); }
int32_t np_sock_lookup(GxStr name, void *addr) { U(name), U(addr); return i_none(); }

#else
/*---------------------------------------------------------------------------*/

#if defined(_WIN32)

typedef int i_len;
#define HND(s) ((SOCKET)(intptr_t)(s))      /* (-1 is INVALID_SOCKET) */

/* ws2_32.dll's functions, by its own names */
#define WS_FUNCS(X)                                                                                                    \
    X(WSAStartup) X(WSAGetLastError) X(WSASetLastError) X(socket) X(closesocket) X(recv) X(recvfrom) X(send)           \
    X(sendto) X(bind) X(connect) X(listen) X(accept) X(shutdown) X(getsockname) X(getpeername) X(getsockopt)           \
    X(setsockopt) X(select) X(__WSAFDIsSet) X(ioctlsocket) X(GetAddrInfoW) X(FreeAddrInfoW)

static struct
{
#define X(f) __typeof__(&f) p_##f;
    WS_FUNCS(X)
#undef X
} ws;

static INIT_ONCE i_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK i_load(PINIT_ONCE once, PVOID param, PVOID *context)
{
    WSADATA data;
    HMODULE m = LoadLibraryExW(L"ws2_32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    (void)once, (void)param, (void)context;
    if (m == NULL)
        return FALSE;
#define X(f)                                                                                                           \
    if ((ws.p_##f = (__typeof__(&f))(void *)GetProcAddress(m, #f)) == NULL)                                            \
        return FALSE;
    WS_FUNCS(X)
#undef X
    return ws.p_WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

/* Winsock is ready (it is never cleaned up: Windows does that when the program ends) */
static int i_ready(void)
{
    if (InitOnceExecuteOnce(&i_once, i_load, NULL, NULL))
        return 1;
    SetLastError(WSASYSNOTREADY);   /* (WSAGetLastError is GetLastError) */
    return 0;
}

#define READY(fail)                                                                                                    \
    if (!i_ready())                                                                                                    \
    return (fail)
#define CALL(f) ws.p_##f
#define FAILED_IS(r) (r)

int32_t np_sock_error(void)
{
    return (int32_t)GetLastError();
}

void np_sock_seterror(int32_t code)
{
    SetLastError((DWORD)code);
}

#else

typedef socklen_t i_len;
#define HND(s) (s)
#define READY(fail) ((void)0)
#define CALL(f) f
#define closesocket close

/* errno kept when a call failed: what runs between it and SocketError may change errno */
static intptr_t i_keep(intptr_t r)
{
    if (r < 0)
        i_sockerr = errno;
    return r;
}
#define FAILED_IS(r) i_keep(r)

int32_t np_sock_error(void)
{
    return i_sockerr;
}

void np_sock_seterror(int32_t code)
{
    i_sockerr = code;
}

#endif

#if defined(_WIN32)
#define BYTES(n) ((int)((n) > INT32_MAX ? INT32_MAX : (n)))
#else
#define BYTES(n) ((size_t)(n))
#endif

int32_t np_sock_socket(int32_t domain, int32_t type, int32_t protocol)
{
    READY(-1);
    return (int32_t)FAILED_IS((intptr_t)CALL(socket)(domain, type, protocol));
}

int32_t np_sock_pair(int32_t domain, int32_t type, int32_t protocol, int32_t *sv)
{
#if defined(_WIN32)
    (void)domain, (void)type, (void)protocol, (void)sv;
    np_sock_seterror(WSAEOPNOTSUPP);
    return -1;
#else
    int p[2];
    if (FAILED_IS(socketpair(domain, type, protocol, p)) < 0)
        return -1;
    sv[0] = p[0];
    sv[1] = p[1];
    return 0;
#endif
}

int32_t np_sock_close(int32_t s)
{
    READY(-1);
    return (int32_t)FAILED_IS(CALL(closesocket)(HND(s)));
}

intptr_t np_sock_recv(int32_t s, void *buf, intptr_t len, int32_t flags)
{
    READY(-1);
    return FAILED_IS(CALL(recv)(HND(s), buf, BYTES(len), flags));
}

intptr_t np_sock_recvfrom(int32_t s, void *buf, intptr_t len, int32_t flags, void *addr, void *addrlen)
{
    READY(-1);
    return FAILED_IS(CALL(recvfrom)(HND(s), buf, BYTES(len), flags, addr, (i_len *)addrlen));
}

intptr_t np_sock_send(int32_t s, const void *buf, intptr_t len, int32_t flags)
{
    READY(-1);
    return FAILED_IS(CALL(send)(HND(s), buf, BYTES(len), flags));
}

intptr_t np_sock_sendto(int32_t s, const void *buf, intptr_t len, int32_t flags, const void *addr, int32_t addrlen)
{
    READY(-1);
    return FAILED_IS(CALL(sendto)(HND(s), buf, BYTES(len), flags, addr, (i_len)addrlen));
}

int32_t np_sock_bind(int32_t s, const void *addr, int32_t len)
{
    READY(-1);
    return (int32_t)FAILED_IS(CALL(bind)(HND(s), addr, (i_len)len));
}

int32_t np_sock_connect(int32_t s, const void *addr, int32_t len)
{
    READY(-1);
    return (int32_t)FAILED_IS(CALL(connect)(HND(s), addr, (i_len)len));
}

int32_t np_sock_listen(int32_t s, int32_t backlog)
{
    READY(-1);
    return (int32_t)FAILED_IS(CALL(listen)(HND(s), backlog));
}

int32_t np_sock_accept(int32_t s, void *addr, void *len)
{
    READY(-1);
    return (int32_t)FAILED_IS((intptr_t)CALL(accept)(HND(s), addr, (i_len *)len));
}

int32_t np_sock_shutdown(int32_t s, int32_t how)
{
    READY(-1);
    return (int32_t)FAILED_IS(CALL(shutdown)(HND(s), how));
}

/* getpeername or getsockname */
int32_t np_sock_name(int32_t s, void *addr, void *len, int32_t peer)
{
    READY(-1);
    if (peer)
        return (int32_t)FAILED_IS(CALL(getpeername)(HND(s), addr, (i_len *)len));
    return (int32_t)FAILED_IS(CALL(getsockname)(HND(s), addr, (i_len *)len));
}

int32_t np_sock_getopt(int32_t s, int32_t level, int32_t opt, void *val, void *len)
{
    READY(-1);
    return (int32_t)FAILED_IS(CALL(getsockopt)(HND(s), level, opt, val, (i_len *)len));
}

int32_t np_sock_setopt(int32_t s, int32_t level, int32_t opt, const void *val, int32_t len)
{
    READY(-1);
    int r = CALL(setsockopt)(HND(s), level, opt, val, (i_len)len);
#if defined(__NetBSD__) && defined(__i386__)
    /* A 32-bit x86 program on a 64-bit NetBSD: a time limit there is the kernel's own struct timeval, 16 bytes, the C
       library's 12 with 4 more at the end; a 32-bit NetBSD takes the 12 (getsockopt gives the size asked for on both) */
    if (r < 0 && errno == EINVAL && level == SOL_SOCKET && (opt == SO_RCVTIMEO || opt == SO_SNDTIMEO) &&
        len == (int32_t)sizeof(struct timeval) && len < 16)
    {
        char t[16] = {0};
        memcpy(t, val, (size_t)len);
        r = setsockopt(s, level, opt, t, sizeof(t));
    }
#endif
    return (int32_t)FAILED_IS(r);
}

/*---------------------------------------------------------------------------*/
/* What Free Pascal's units do with fpSelect, fpFcntl and ioctlsocket */

/* Until the socket can be read or accepts (what 0), is connected or can be written (1), MS milliseconds at most (< 0:
   as long as it takes): 1 ready (or in error: the next call says), 0 the time is over, -1 failed */
int32_t np_sock_wait(int32_t s, int32_t what, int32_t ms)
{
#if defined(_WIN32)
    fd_set set, bad;
    struct timeval t;
    int r;
    READY(-1);
    FD_ZERO(&set);
    FD_ZERO(&bad);
    set.fd_count = bad.fd_count = 1;
    set.fd_array[0] = bad.fd_array[0] = HND(s);
    t.tv_sec = ms / 1000;
    t.tv_usec = ms % 1000 * 1000;
    /* (a connection refused shows in the third set; WSAPoll didn't say so before Windows 10 2004) */
    r = CALL(select)(0, what == 0 ? &set : NULL, what != 0 ? &set : NULL, &bad, ms < 0 ? NULL : &t);
    return r > 0 ? 1 : r;
#else
    /* (poll, not select: a descriptor may be above FD_SETSIZE) */
    struct pollfd p = {.fd = s, .events = what == 0 ? POLLIN : POLLOUT};
    struct timespec t0, t1;
    int left = ms, r;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    while ((r = poll(&p, 1, left < 0 ? -1 : left)) < 0 && errno == EINTR)
        if (ms >= 0)
        {
            clock_gettime(CLOCK_MONOTONIC, &t1);
            int64_t gone = (int64_t)(t1.tv_sec - t0.tv_sec) * 1000 + (t1.tv_nsec - t0.tv_nsec) / 1000000;
            left = gone >= ms ? 0 : (int)(ms - gone);
        }
    if (r > 0 && (p.revents & POLLNVAL) != 0)
    {
        i_sockerr = EBADF;
        return -1;
    }
    return (int32_t)FAILED_IS(r > 0 ? 1 : r);
#endif
}

int32_t np_sock_blocking(int32_t s, int32_t on)
{
#if defined(_WIN32)
    u_long v = on ? 0 : 1;
    READY(-1);
    return CALL(ioctlsocket)(HND(s), (long)FIONBIO, &v);
#else
    int f = fcntl(s, F_GETFL, 0);
    if (f >= 0)
        f = fcntl(s, F_SETFL, on ? f & ~O_NONBLOCK : f | O_NONBLOCK);
    return FAILED_IS(f) < 0 ? -1 : 0;
#endif
}

/* The bytes a read gets without waiting */
int32_t np_sock_avail(int32_t s)
{
#if defined(_WIN32)
    u_long n = 0;
    READY(-1);
    return CALL(ioctlsocket)(HND(s), (long)FIONREAD, &n) == 0 ? (int32_t)n : -1;
#else
    int n = 0;
    return FAILED_IS(ioctl(s, FIONREAD, &n)) < 0 ? -1 : (int32_t)n;
#endif
}

/* The read time limit in milliseconds (0 none, -1 failed); both limits set. Windows's options are milliseconds, the
   others' a struct timeval, whose size the C library decides (64-bit time on 32-bit CPUs) */
int32_t np_sock_gettimeout(int32_t s)
{
#if defined(_WIN32)
    DWORD t = 0;
#else
    struct timeval t = {0};
#endif
    i_len n = sizeof(t);
    READY(-1);
    if (FAILED_IS(CALL(getsockopt)(HND(s), SOL_SOCKET, SO_RCVTIMEO, (void *)&t, &n)) < 0)
        return -1;
#if defined(_WIN32)
    return (int32_t)t;
#else
    return (int32_t)(t.tv_sec * 1000 + t.tv_usec / 1000);
#endif
}

int32_t np_sock_settimeout(int32_t s, int32_t ms)
{
#if defined(_WIN32)
    DWORD t = (DWORD)ms;
#else
    struct timeval t = {.tv_sec = ms / 1000, .tv_usec = ms % 1000 * 1000};
#endif
    if (np_sock_setopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof(t)) < 0)
        return -1;
    return np_sock_setopt(s, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof(t)) < 0 ? -1 : 0;
}

/* A host's IPv4 address by its name (the system's resolver: hosts file, DNS), as it goes on the wire: 1, or 0 for no
   such host */
int32_t np_sock_lookup(GxStr name, void *addr)
{
    int found = 0;
#if defined(_WIN32)
    ADDRINFOW want = {.ai_family = AF_INET, .ai_socktype = SOCK_STREAM}, *list = NULL, *a;
    wchar_t w[1025];
    int n = name != NULL ? MultiByteToWideChar(CP_UTF8, 0, name->s, name->len, w, 1024) : 0;
    READY(0);
    if (n <= 0)
        return 0;
    w[n] = L'\0';
    if (CALL(GetAddrInfoW)(w, NULL, &want, &list) != 0)
        return 0;
#else
    struct addrinfo want = {.ai_family = AF_INET, .ai_socktype = SOCK_STREAM}, *list = NULL, *a;
    if (name == NULL || name->len == 0 || getaddrinfo(name->s, NULL, &want, &list) != 0)
        return 0;
#endif
    for (a = list; a != NULL && !found; a = a->ai_next)
        if (a->ai_family == AF_INET && a->ai_addr != NULL)
        {
            memcpy(addr, &((struct sockaddr_in *)(void *)a->ai_addr)->sin_addr, 4);
            found = 1;
        }
#if defined(_WIN32)
    CALL(FreeAddrInfoW)(list);
#else
    freeaddrinfo(list);
#endif
    return found;
}

#endif
