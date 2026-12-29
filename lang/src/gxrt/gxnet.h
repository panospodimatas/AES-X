/*
 * AES-X
 * gxrt: sockets (gxsock.c) and TLS (gxtls.c), for gxBasic's HTTP and Socket classes and gxPascal's Sockets and
 * SSLSockets units (which declare them themselves).
 */

#ifndef GXNET_H
#define GXNET_H

#include "gxrt.h"

/* Why the last call that failed did (this thread's): the system's number; 38 where there are no sockets */
int32_t np_sock_error(void);
void np_sock_seterror(int32_t code);
/* -1: failed */
int32_t np_sock_socket(int32_t domain, int32_t type, int32_t protocol);
int32_t np_sock_pair(int32_t domain, int32_t type, int32_t protocol, int32_t *sv);
int32_t np_sock_close(int32_t s);
intptr_t np_sock_recv(int32_t s, void *buf, intptr_t len, int32_t flags);
intptr_t np_sock_recvfrom(int32_t s, void *buf, intptr_t len, int32_t flags, void *addr, void *addrlen);
intptr_t np_sock_send(int32_t s, const void *buf, intptr_t len, int32_t flags);
intptr_t np_sock_sendto(int32_t s, const void *buf, intptr_t len, int32_t flags, const void *addr, int32_t addrlen);
int32_t np_sock_bind(int32_t s, const void *addr, int32_t addrlen);
int32_t np_sock_connect(int32_t s, const void *addr, int32_t addrlen);
int32_t np_sock_listen(int32_t s, int32_t backlog);
int32_t np_sock_accept(int32_t s, void *addr, void *addrlen);
int32_t np_sock_shutdown(int32_t s, int32_t how);
int32_t np_sock_name(int32_t s, void *addr, void *addrlen, int32_t peer);
int32_t np_sock_getopt(int32_t s, int32_t level, int32_t opt, void *p, void *len);
int32_t np_sock_setopt(int32_t s, int32_t level, int32_t opt, const void *p, int32_t len);
/* what 0: something to read (or a call to accept), else room to write; ms < 0: for ever. 1 yes, 0 not in that time */
int32_t np_sock_wait(int32_t s, int32_t what, int32_t ms);
int32_t np_sock_blocking(int32_t s, int32_t on);
int32_t np_sock_avail(int32_t s);
int32_t np_sock_gettimeout(int32_t s);
int32_t np_sock_settimeout(int32_t s, int32_t ms);
int32_t np_sock_lookup(GxStr name, void *addr); /* 1, or 0: no such host */

/* The same by an IPv4 address (as on the wire: 127, 0, 0, 1) and a port. -1: failed */
int32_t i_net_socket(int32_t udp);
int32_t i_net_call(int32_t s, const uint8_t *ip, int32_t port); /* starts connecting: 1 is, 0 under way (the socket does not wait from now on) */
int32_t i_net_called(int32_t s);                                /* once np_sock_wait(s, 1, ...) gave 1: 0 connected, else why not */
int32_t i_net_connect(const uint8_t *ip, int32_t port, int32_t ms); /* a socket that is connected and waits; ms 0: the system's limit */
int32_t i_net_bind(int32_t s, const uint8_t *ip, int32_t port);     /* ip NULL: every address of this computer */
int32_t i_net_where(int32_t s, int32_t peer, uint8_t *ip, int32_t *port);
int32_t i_net_sendto(int32_t s, const void *b, int32_t n, const uint8_t *ip, int32_t port);
int32_t i_net_recvfrom(int32_t s, void *b, int32_t n, uint8_t *ip, int32_t *port);
int32_t i_net_send(int32_t s, const void *b, int32_t n); /* (no signal when the other side is gone) */
int32_t i_net_winsock(int32_t code); /* the system's error as Winsock's number: 10061 ... */
int32_t i_net_later(int32_t code); /* the error says: nothing now, ask again */
void i_net_pause(int32_t ms);
int32_t i_net_isip(const char *s, uint8_t *ip);
int32_t i_net_hostname(char *b, int32_t size);
enum
{
    i_NET_TIMEOUT = -2 /* np_sock_error after i_net_connect: the time was over */
};

/* A TLS connection over a socket that is connected already. 0 (connect) and < 0 (recv, send): np_tls_error */
typedef struct NpTls NpTls;
NpTls *np_tls_new(void);
void np_tls_free(NpTls *t);
void np_tls_host(NpTls *t, GxStr host, int32_t sni);
void np_tls_ciphers(NpTls *t, GxStr list);
void np_tls_version(NpTls *t, int32_t least, int32_t most);
int32_t np_tls_trust(NpTls *t, const void *data, int32_t len);
int32_t np_tls_connect(NpTls *t, int32_t sock);
int32_t np_tls_verified(NpTls *t);
int32_t np_tls_recv(NpTls *t, void *buf, int32_t len);
int32_t np_tls_send(NpTls *t, const void *buf, int32_t len);
int32_t np_tls_avail(NpTls *t);
int32_t np_tls_close(NpTls *t);
int32_t np_tls_code(NpTls *t);
GxStr np_tls_error(NpTls *t);
GxStr np_tls_protocol(NpTls *t);

#endif
