/*
 * AES-X
 * nprt: TLS for gxPascal's SSLSockets unit (https) -- the client's side.
 *
 * Windows: Schannel, part of Windows (secur32.dll, crypt32.dll). Linux, BSD,
 * GemX: the system's OpenSSL (libssl, libcrypto). Both are loaded when the
 * first connection is made, so no program needs them on its link line, and
 * one that never uses TLS never loads them. No sockets, no TLS: the web page
 * and the Atari (every call fails there).
 *
 * Neither library touches the socket: they turn plain bytes into the
 * connection's and back in memory, and np_sock_send and np_sock_recv carry
 * them (so the time limits, and no SIGPIPE, are as without TLS).
 *
 * The other side's certificate is always checked in the handshake; what came
 * of it is np_tls_verified, and the unit decides before anything is sent.
 */

#if defined(_WIN32)
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#define SECURITY_WIN32
#define SCHANNEL_USE_BLACKLISTS
#include <winsock2.h>
#include <subauth.h>
#include <wincrypt.h>
#include <schannel.h>
#include <security.h>
#endif

#include "nprt.h"
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__wasm__) || defined(__EMSCRIPTEN__) || defined(__MINT__) || defined(__m68k__) || defined(__mc68000__)
#define NP_NO_TLS 1
#elif !defined(_WIN32)
#include <dlfcn.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

intptr_t np_sock_recv(int32_t s, void *buf, intptr_t len, int32_t flags);
intptr_t np_sock_send(int32_t s, const void *buf, intptr_t len, int32_t flags);
int32_t np_sock_error(void);

#define TLS_BLOCK 16384     /* (the most plain bytes a TLS record has) */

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

#if defined(NP_NO_TLS)
/*---------------------------------------------------------------------------*/

#define U(x) (void)(x)

NpTls *np_tls_new(void) { return NULL; }
void np_tls_free(NpTls *t) { U(t); }
void np_tls_host(NpTls *t, GxStr host, int32_t sni) { U(t), U(host), U(sni); }
void np_tls_ciphers(NpTls *t, GxStr list) { U(t), U(list); }
void np_tls_version(NpTls *t, int32_t least, int32_t most) { U(t), U(least), U(most); }
int32_t np_tls_trust(NpTls *t, const void *data, int32_t len) { U(t), U(data), U(len); return 0; }
int32_t np_tls_connect(NpTls *t, int32_t sock) { U(t), U(sock); return 0; }
int32_t np_tls_verified(NpTls *t) { U(t); return 0; }
int32_t np_tls_recv(NpTls *t, void *buf, int32_t len) { U(t), U(buf), U(len); return -1; }
int32_t np_tls_send(NpTls *t, const void *buf, int32_t len) { U(t), U(buf), U(len); return -1; }
int32_t np_tls_avail(NpTls *t) { U(t); return 0; }
int32_t np_tls_close(NpTls *t) { U(t); return 0; }
int32_t np_tls_code(NpTls *t) { U(t); return 38; }
GxStr np_tls_error(NpTls *t) { U(t); return np_pchar2s((const uint8_t *)"There is no TLS on this system"); }
GxStr np_tls_protocol(NpTls *t) { U(t); return NULL; }

#else
/*---------------------------------------------------------------------------*/

/* What both have: the socket, the server's name, and the last error */
#define TLS_COMMON                                                                                                     \
    int32_t sock;                                                                                                      \
    char *host;             /* (the certificate must be for it; NULL: none given, then no certificate fits) */        \
    int32_t sni;            /* the name goes to the server too, first thing */                                         \
    char *ciphers;                                                                                                     \
    int32_t least, most;    /* protocols: 0 the system's choice, 0x301 TLS 1.0 ... 0x304 TLS 1.3 */                    \
    uint8_t *ca;            /* certificates to trust besides the system's: PEM or DER */                               \
    int32_t ncas;                                                                                                      \
    int32_t up;             /* the handshake is done */                                                                \
    int32_t ended;          /* the other side has said it is over */                                                   \
    int32_t verified;                                                                                                  \
    int32_t code;                                                                                                      \
    char error[400];

static int32_t i_fail(int32_t *code, char *error, int32_t c, const char *fmt, ...) __attribute__((format(printf, 4, 5)));

static int32_t i_fail(int32_t *code, char *error, int32_t c, const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    vsnprintf(error, 400, fmt, a);
    va_end(a);
    *code = c != 0 ? c : -1;
    return 0;
}
#define FAIL(t, c, ...) i_fail(&(t)->code, (t)->error, (int32_t)(c), __VA_ARGS__)

#if defined(_WIN32)
#define SEND_FLAGS 0
#define SOCK_EINTR (-1)
#else
#define SEND_FLAGS MSG_NOSIGNAL
#define SOCK_EINTR EINTR
#endif

/* All of it out: 1, or 0 */
static int32_t i_out(int32_t sock, const void *data, size_t n, int32_t *code, char *error)
{
    const uint8_t *p = data;
    while (n > 0)
    {
        intptr_t r = np_sock_send(sock, p, n > 0x40000000 ? 0x40000000 : (intptr_t)n, SEND_FLAGS);
        if (r < 0 && np_sock_error() == SOCK_EINTR)
            continue;
        if (r <= 0)
            return i_fail(code, error, np_sock_error(), "Sending failed (error %d)", (int)np_sock_error());
        p += r;
        n -= (size_t)r;
    }
    return 1;
}

/* What there is, waiting for the first byte: > 0, 0 the connection has ended, -1 */
static int32_t i_in(int32_t sock, void *buf, int32_t n, int32_t *code, char *error)
{
    intptr_t r;
    do
        r = np_sock_recv(sock, buf, n, 0);
    while (r < 0 && np_sock_error() == SOCK_EINTR);
    if (r < 0)
        i_fail(code, error, np_sock_error(), "Receiving failed (error %d)", (int)np_sock_error());
    return (int32_t)r;
}

/* An IPv4 address, not a name? */
static int i_is_ip(const char *s, uint8_t *ip)
{
    unsigned a, b, c, d;
    char x;
    if (s == NULL || s[strspn(s, "0123456789.")] != '\0' || sscanf(s, "%3u.%3u.%3u.%3u%c", &a, &b, &c, &d, &x) != 4 ||
        a > 255 || b > 255 || c > 255 || d > 255)
        return 0;
    ip[0] = (uint8_t)a, ip[1] = (uint8_t)b, ip[2] = (uint8_t)c, ip[3] = (uint8_t)d;
    return 1;
}

static char *i_dup(GxStr s)
{
    int32_t n = np_slen(s);
    char *p;
    if (n == 0 || (p = malloc((size_t)n + 1)) == NULL)
        return NULL;
    memcpy(p, s->s, (size_t)n);
    p[n] = '\0';
    return p;
}

#if defined(_WIN32)
/*---------------------------------------------------------------------------*/
/* Schannel */

#define SEC_FUNCS(X)                                                                                                   \
    X(AcquireCredentialsHandleW) X(FreeCredentialsHandle) X(InitializeSecurityContextW) X(DeleteSecurityContext)       \
    X(ApplyControlToken) X(FreeContextBuffer) X(QueryContextAttributesW) X(EncryptMessage) X(DecryptMessage)
#define CRYPT_FUNCS(X)                                                                                                 \
    X(CertOpenStore) X(CertCloseStore) X(CertAddEncodedCertificateToStore) X(CertCreateCertificateChainEngine)         \
    X(CertFreeCertificateChainEngine) X(CertGetCertificateChain) X(CertFreeCertificateChain)                           \
    X(CertVerifyCertificateChainPolicy) X(CertFreeCertificateContext) X(CryptStringToBinaryA) X(CertGetNameStringW)    \
    X(CertGetCertificateContextProperty) X(CertFindExtension)

static struct
{
#define X(f) __typeof__(&f) p_##f;
    SEC_FUNCS(X) CRYPT_FUNCS(X)
#undef X
} sec;

static INIT_ONCE i_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK i_load(PINIT_ONCE once, PVOID param, PVOID *context)
{
    HMODULE m = LoadLibraryExW(L"secur32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    HMODULE c = LoadLibraryExW(L"crypt32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    (void)once, (void)param, (void)context;
    if (m == NULL || c == NULL)
        return FALSE;
#define X(f)                                                                                                           \
    if ((sec.p_##f = (__typeof__(&f))(void *)GetProcAddress(m, #f)) == NULL)                                           \
        return FALSE;
    SEC_FUNCS(X)
#undef X
#define X(f)                                                                                                           \
    if ((sec.p_##f = (__typeof__(&f))(void *)GetProcAddress(c, #f)) == NULL)                                           \
        return FALSE;
    CRYPT_FUNCS(X)
#undef X
    return TRUE;
}
#define SEC(f) sec.p_##f

struct NpTls
{
    TLS_COMMON
    CredHandle cred;
    CtxtHandle ctx;
    int32_t has_cred, has_ctx;
    SecPkgContext_StreamSizes sizes;
    /* what has come and isn't decrypted yet: in[0 .. nin) */
    uint8_t *in;
    int32_t nin, cap;
    /* decrypted and not read yet: plain[at .. nplain) */
    uint8_t *plain;
    int32_t at, nplain;
};

NpTls *np_tls_new(void)
{
    NpTls *t = calloc(1, sizeof *t);
    if (t == NULL)
        return NULL;
    t->sock = -1;
    if (!InitOnceExecuteOnce(&i_once, i_load, NULL, NULL))
        FAIL(t, GetLastError(), "Windows's TLS (secur32.dll, crypt32.dll) can't be loaded");
    return t;
}

void np_tls_free(NpTls *t)
{
    if (t == NULL)
        return;
    if (t->has_ctx)
        SEC(DeleteSecurityContext)(&t->ctx);
    if (t->has_cred)
        SEC(FreeCredentialsHandle)(&t->cred);
    free(t->host);
    free(t->ciphers);
    free(t->ca);
    free(t->in);
    free(t->plain);
    free(t);
}

/* What Windows says of an error */
static int32_t i_sec_fail(NpTls *t, const char *what, DWORD c)
{
    wchar_t w[256];
    char s[300] = "";
    DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, c,
                             MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), w, 256, NULL);
    if (n == 0)
        n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, c, 0, w, 256, NULL);
    while (n > 0 && (w[n - 1] <= L' ' || w[n - 1] == L'.'))
        n--;
    n = (DWORD)WideCharToMultiByte(CP_UTF8, 0, w, (int)n, s, sizeof s - 1, NULL, NULL);
    s[n] = '\0';
    return FAIL(t, c, "%s: %s (0x%08lx)", what, n > 0 ? s : "error", (unsigned long)c);
}

/* SCH_CREDENTIALS (TLS 1.3 needs it: Windows 11, Server 2022); an older Windows refuses it, and gets SCHANNEL_CRED */
static int32_t i_cred(NpTls *t)
{
    DWORD flags = SCH_CRED_MANUAL_CRED_VALIDATION | SCH_CRED_NO_DEFAULT_CREDS | SCH_USE_STRONG_CRYPTO;
    static const struct { int32_t v; DWORD bit; } PROTO[] = {
        {0x301, SP_PROT_TLS1_0_CLIENT}, {0x302, SP_PROT_TLS1_1_CLIENT}, {0x303, SP_PROT_TLS1_2_CLIENT},
        {0x304, 0x00002000 /* SP_PROT_TLS1_3_CLIENT */}};
    int32_t least = t->least != 0 ? t->least : 0x303, most = t->most != 0 ? t->most : 0x304;
    DWORD on = 0, old = 0;
    TLS_PARAMETERS par = {0};
    SCH_CREDENTIALS c = {0};
    SCHANNEL_CRED o = {0};
    SECURITY_STATUS r;
    for (size_t i = 0; i < sizeof PROTO / sizeof *PROTO; i++)
        if (PROTO[i].v >= least && PROTO[i].v <= most)
        {
            on |= PROTO[i].bit;
            if (PROTO[i].v < 0x304)
                old |= PROTO[i].bit;
        }
    c.dwVersion = SCH_CREDENTIALS_VERSION;
    c.dwFlags = flags;
    c.cTlsParameters = 1;
    c.pTlsParameters = &par;
    par.grbitDisabledProtocols = ~on;
    r = SEC(AcquireCredentialsHandleW)(NULL, (LPWSTR)(uintptr_t)UNISP_NAME_W, SECPKG_CRED_OUTBOUND, NULL, &c, NULL, NULL, &t->cred, NULL);
    if (r != SEC_E_OK && old != 0)
    {
        o.dwVersion = SCHANNEL_CRED_VERSION;
        o.dwFlags = flags;
        o.grbitEnabledProtocols = old;
        r = SEC(AcquireCredentialsHandleW)(NULL, (LPWSTR)(uintptr_t)UNISP_NAME_W, SECPKG_CRED_OUTBOUND, NULL, &o, NULL, NULL, &t->cred, NULL);
    }
    if (r != SEC_E_OK)
        return i_sec_fail(t, "TLS can't start", (DWORD)r);
    t->has_cred = 1;
    return 1;
}

/* More of the connection's bytes behind those there: > 0, 0 ended, -1 */
static int32_t i_more(NpTls *t)
{
    int32_t r;
    if (t->cap - t->nin < TLS_BLOCK)
    {
        int32_t cap = t->cap + 2 * TLS_BLOCK;
        uint8_t *p = cap <= 0x100000 ? realloc(t->in, (size_t)cap) : NULL;
        if (p == NULL)
        {
            FAIL(t, ERROR_NOT_ENOUGH_MEMORY, "A TLS message is too long");
            return -1;
        }
        t->in = p;
        t->cap = cap;
    }
    r = i_in(t->sock, t->in + t->nin, t->cap - t->nin, &t->code, t->error);
    if (r > 0)
        t->nin += r;
    return r;
}

/* Bytes the library hasn't used stay, at the front */
static void i_keep(NpTls *t, int32_t extra)
{
    memmove(t->in, t->in + t->nin - extra, (size_t)extra);
    t->nin = extra;
}

/* Handshake messages, there and back, until it is done -- the first handshake, and those after it (TLS 1.3's new keys
   and tickets, TLS 1.2's renegotiation), which begin with what is in t->in */
static int32_t i_shake(NpTls *t)
{
    DWORD want = ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY | ISC_REQ_ALLOCATE_MEMORY |
                 ISC_REQ_STREAM | ISC_REQ_EXTENDED_ERROR | ISC_REQ_MANUAL_CRED_VALIDATION | ISC_REQ_USE_SUPPLIED_CREDS;
    wchar_t name[256] = L"";
    int32_t need = t->has_ctx && t->nin == 0;
    if (t->host != NULL && t->sni)
        MultiByteToWideChar(CP_UTF8, 0, t->host, -1, name, 255);
    for (;;)
    {
        SecBuffer ib[2] = {{0}}, ob[2] = {{0}};
        SecBufferDesc in = {SECBUFFER_VERSION, 2, ib}, out = {SECBUFFER_VERSION, 2, ob};
        SECURITY_STATUS r;
        DWORD got = 0;
        int32_t ok = 1;
        if (need)
        {
            int32_t n = i_more(t);
            if (n < 0)
                return 0;
            if (n == 0)
                return FAIL(t, SEC_E_INCOMPLETE_MESSAGE, "The other side ended the connection during the TLS handshake");
        }
        ib[0].BufferType = SECBUFFER_TOKEN;
        ib[0].pvBuffer = t->in;
        ib[0].cbBuffer = (unsigned long)t->nin;
        ib[1].BufferType = SECBUFFER_EMPTY;
        ob[0].BufferType = SECBUFFER_TOKEN;
        ob[1].BufferType = SECBUFFER_ALERT;
        r = SEC(InitializeSecurityContextW)(&t->cred, t->has_ctx ? &t->ctx : NULL, name[0] != 0 ? name : NULL, want, 0, 0,
                                            t->has_ctx ? &in : NULL, 0, t->has_ctx ? NULL : &t->ctx, &out, &got, NULL);
        if (r == SEC_E_INCOMPLETE_MESSAGE)
        {
            need = 1;
            continue;
        }
        if (r == SEC_E_OK || r == SEC_I_CONTINUE_NEEDED || r == SEC_I_INCOMPLETE_CREDENTIALS)
        {
            int32_t extra = t->has_ctx && ib[1].BufferType == SECBUFFER_EXTRA ? (int32_t)ib[1].cbBuffer : 0;
            /* (INCOMPLETE_CREDENTIALS: the server asks for a certificate of ours. The same bytes once more: none is sent) */
            if (r != SEC_I_INCOMPLETE_CREDENTIALS)
            {
                if (t->nin > 0)
                    i_keep(t, extra);
                need = t->nin == 0;
            }
            else
                need = 0;
            t->has_ctx = 1;
        }
        /* (an error too may have something to say to the other side: the alert) */
        for (int i = 0; i < 2; i++)
            if (ob[i].pvBuffer != NULL)
            {
                if (i == 0 && ob[i].cbBuffer > 0)
                    ok &= i_out(t->sock, ob[i].pvBuffer, ob[i].cbBuffer, &t->code, t->error);
                SEC(FreeContextBuffer)(ob[i].pvBuffer);
            }
        if (r == SEC_E_OK)
            return ok;
        if (r != SEC_I_CONTINUE_NEEDED && r != SEC_I_INCOMPLETE_CREDENTIALS)
            return i_sec_fail(t, "TLS handshake failed", (DWORD)r);
        if (!ok)
            return 0;
    }
}

/* The certificates in t->ca (PEM: each BEGIN CERTIFICATE; else one DER) into a store: how many */
static int32_t i_ca_store(NpTls *t, HCERTSTORE store)
{
    static const char B[] = "-----BEGIN CERTIFICATE-----", E[] = "-----END CERTIFICATE-----";
    const char *p = (const char *)t->ca;
    int32_t n = 0;
    if (strstr(p, B) == NULL)
        return SEC(CertAddEncodedCertificateToStore)(store, X509_ASN_ENCODING, t->ca, (DWORD)t->ncas, CERT_STORE_ADD_ALWAYS, NULL) ? 1 : 0;
    while ((p = strstr(p, B)) != NULL)
    {
        const char *e = strstr(p, E);
        DWORD size = 0;
        uint8_t *der;
        if (e == NULL)
            break;
        e += sizeof E - 1;
        if (SEC(CryptStringToBinaryA)(p, (DWORD)(e - p), CRYPT_STRING_BASE64HEADER, NULL, &size, NULL, NULL) &&
            (der = malloc(size)) != NULL)
        {
            if (SEC(CryptStringToBinaryA)(p, (DWORD)(e - p), CRYPT_STRING_BASE64HEADER, der, &size, NULL, NULL) &&
                SEC(CertAddEncodedCertificateToStore)(store, X509_ASN_ENCODING, der, size, CERT_STORE_ADD_ALWAYS, NULL))
                n++;
            free(der);
        }
        p = e;
    }
    return n;
}

/* One look at the certificate, with the system's trusted ones (ENGINE NULL) or those of ENGINE: 0, or the error */
static DWORD i_judge(NpTls *t, PCCERT_CONTEXT cert, HCERTCHAINENGINE engine)
{
    static char server_auth[] = szOID_PKIX_KP_SERVER_AUTH;
    char *usage[1] = {server_auth};
    CERT_CHAIN_PARA para = {.cbSize = sizeof para};
    PCCERT_CHAIN_CONTEXT chain = NULL;
    HTTPSPolicyCallbackData https;
    CERT_CHAIN_POLICY_PARA pol = {.cbSize = sizeof pol, .pvExtraPolicyPara = &https};
    CERT_CHAIN_POLICY_STATUS st = {.cbSize = sizeof st};
    wchar_t name[256];
    DWORD e;
    para.RequestedUsage.dwType = USAGE_MATCH_TYPE_OR;
    para.RequestedUsage.Usage.cUsageIdentifier = 1;
    para.RequestedUsage.Usage.rgpszUsageIdentifier = usage;
    if (t->host == NULL || MultiByteToWideChar(CP_UTF8, 0, t->host, -1, name, 256) == 0)
        return (DWORD)CERT_E_CN_NO_MATCH;
    if (!SEC(CertGetCertificateChain)(engine, cert, NULL, cert->hCertStore, &para, 0, NULL, &chain))
        return GetLastError();
    memset(&https, 0, sizeof https);
    https.cbStruct = sizeof https;
    https.dwAuthType = AUTHTYPE_SERVER;
    https.pwszServerName = name;
    e = SEC(CertVerifyCertificateChainPolicy)(CERT_CHAIN_POLICY_SSL, chain, &pol, &st) ? st.dwError : GetLastError();
    SEC(CertFreeCertificateChain)(chain);
    return e;
}

static void i_verify(NpTls *t)
{
    PCCERT_CONTEXT cert = NULL;
    DWORD e;
    SECURITY_STATUS r = SEC(QueryContextAttributesW)(&t->ctx, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &cert);
    if (r != SEC_E_OK || cert == NULL)
    {
        i_sec_fail(t, "The server has no certificate", (DWORD)r);
        return;
    }
    e = i_judge(t, cert, NULL);
    if (e != 0 && t->ca != NULL)
    {
        /* the program's own trusted certificates */
        HCERTSTORE store = SEC(CertOpenStore)(CERT_STORE_PROV_MEMORY, 0, 0, 0, NULL);
        HCERTCHAINENGINE engine = NULL;
        CERT_CHAIN_ENGINE_CONFIG cfg = {.cbSize = sizeof cfg};
        if (store != NULL)
        {
            if (i_ca_store(t, store) > 0)
            {
                cfg.hExclusiveRoot = store;
                if (SEC(CertCreateCertificateChainEngine)(&cfg, &engine))
                {
                    e = i_judge(t, cert, engine);
                    SEC(CertFreeCertificateChainEngine)(engine);
                }
            }
            SEC(CertCloseStore)(store, 0);
        }
    }
    SEC(CertFreeCertificateContext)(cert);
    t->verified = e == 0;
    if (e == 0)
        return;
    if (e == (DWORD)CERT_E_CN_NO_MATCH)
        FAIL(t, e, "The server's certificate is not for %s", t->host != NULL ? t->host : "it (no host name)");
    else if (e == (DWORD)CERT_E_EXPIRED)
        FAIL(t, e, "The server's certificate has expired, or isn't valid yet");
    else if (e == (DWORD)CERT_E_UNTRUSTEDROOT || e == (DWORD)CERT_E_CHAINING)
        FAIL(t, e, "The server's certificate is from an issuer this system doesn't trust");
    else
        i_sec_fail(t, "The server's certificate isn't accepted", e);
}

int32_t np_tls_connect(NpTls *t, int32_t sock)
{
    SECURITY_STATUS r;
    if (t == NULL || t->code != 0)
        return 0;
    t->sock = sock;
    if (!i_cred(t) || !i_shake(t))
        return 0;
    r = SEC(QueryContextAttributesW)(&t->ctx, SECPKG_ATTR_STREAM_SIZES, &t->sizes);
    if (r != SEC_E_OK)
        return i_sec_fail(t, "TLS handshake failed", (DWORD)r);
    t->up = 1;
    i_verify(t);
    return 1;
}

/* Decrypt until there is something to read: 1; 0 the other side has ended it; -1 */
static int32_t i_fill(NpTls *t)
{
    int32_t need = t->nin == 0;
    if (t->plain == NULL && (t->plain = malloc(TLS_BLOCK + 1024)) == NULL)
    {
        FAIL(t, ERROR_NOT_ENOUGH_MEMORY, "Out of memory");
        return -1;
    }
    for (;;)
    {
        SecBuffer b[4] = {{0}};
        SecBufferDesc d = {SECBUFFER_VERSION, 4, b};
        SECURITY_STATUS r;
        int32_t extra = 0;
        if (need)
        {
            int32_t n = i_more(t);
            if (n < 0)
                return -1;
            if (n == 0)
            {
                /* (someone between may have cut it: not an ordinary end) */
                FAIL(t, SEC_E_INCOMPLETE_MESSAGE, "The connection was cut off (no TLS end)");
                return -1;
            }
        }
        b[0].BufferType = SECBUFFER_DATA;
        b[0].pvBuffer = t->in;
        b[0].cbBuffer = (unsigned long)t->nin;
        r = SEC(DecryptMessage)(&t->ctx, &d, 0, NULL);
        if (r == SEC_E_INCOMPLETE_MESSAGE)
        {
            need = 1;
            continue;
        }
        if (r == SEC_I_CONTEXT_EXPIRED)
        {
            t->ended = 1;
            return 0;
        }
        if (r != SEC_E_OK && r != SEC_I_RENEGOTIATE)
        {
            i_sec_fail(t, "TLS reading failed", (DWORD)r);
            return -1;
        }
        for (int i = 1; i < 4; i++)
            if (b[i].BufferType == SECBUFFER_DATA && b[i].cbBuffer > 0)
            {
                t->nplain = (int32_t)b[i].cbBuffer;
                t->at = 0;
                memcpy(t->plain, b[i].pvBuffer, b[i].cbBuffer);
            }
            else if (b[i].BufferType == SECBUFFER_EXTRA)
                extra = (int32_t)b[i].cbBuffer;
        i_keep(t, extra);
        if (r == SEC_I_RENEGOTIATE && !i_shake(t))
            return -1;
        if (t->nplain > t->at)
            return 1;
        need = t->nin == 0;
    }
}

int32_t np_tls_recv(NpTls *t, void *buf, int32_t len)
{
    if (t == NULL || !t->up)
        return -1;
    if (len <= 0)
        return 0;
    if (t->at >= t->nplain)
    {
        int32_t r;
        if (t->ended)
            return 0;
        t->at = t->nplain = 0;
        if ((r = i_fill(t)) <= 0)
            return r;
    }
    if (len > t->nplain - t->at)
        len = t->nplain - t->at;
    memcpy(buf, t->plain + t->at, (size_t)len);
    t->at += len;
    return len;
}

int32_t np_tls_send(NpTls *t, const void *buf, int32_t len)
{
    const uint8_t *p = buf;
    int32_t left = len;
    uint8_t *m;
    size_t head, tail;
    if (t == NULL || !t->up)
        return -1;
    head = t->sizes.cbHeader;
    tail = t->sizes.cbTrailer;
    if ((m = malloc(head + t->sizes.cbMaximumMessage + tail)) == NULL)
    {
        FAIL(t, ERROR_NOT_ENOUGH_MEMORY, "Out of memory");
        return -1;
    }
    while (left > 0)
    {
        int32_t n = left > (int32_t)t->sizes.cbMaximumMessage ? (int32_t)t->sizes.cbMaximumMessage : left;
        SecBuffer b[4] = {{(unsigned long)head, SECBUFFER_STREAM_HEADER, m},
                          {(unsigned long)n, SECBUFFER_DATA, m + head},
                          {(unsigned long)tail, SECBUFFER_STREAM_TRAILER, m + head + n},
                          {0, SECBUFFER_EMPTY, NULL}};
        SecBufferDesc d = {SECBUFFER_VERSION, 4, b};
        SECURITY_STATUS r;
        memcpy(m + head, p, (size_t)n);
        r = SEC(EncryptMessage)(&t->ctx, 0, &d, 0);
        if (r != SEC_E_OK)
            i_sec_fail(t, "TLS writing failed", (DWORD)r);
        if (r != SEC_E_OK || !i_out(t->sock, m, (size_t)b[0].cbBuffer + b[1].cbBuffer + b[2].cbBuffer, &t->code, t->error))
        {
            free(m);
            return -1;
        }
        p += n;
        left -= n;
    }
    free(m);
    return len;
}

int32_t np_tls_avail(NpTls *t)
{
    return t != NULL ? t->nplain - t->at : 0;
}

/* Say that it is over (what the other side answers isn't waited for) */
int32_t np_tls_close(NpTls *t)
{
    DWORD kind = SCHANNEL_SHUTDOWN, got;
    SecBuffer b = {sizeof kind, SECBUFFER_TOKEN, &kind}, o = {0, SECBUFFER_TOKEN, NULL};
    SecBufferDesc d = {SECBUFFER_VERSION, 1, &b}, out = {SECBUFFER_VERSION, 1, &o};
    SECURITY_STATUS r;
    int32_t ok = 0;
    if (t == NULL || !t->up)
        return 0;
    t->up = 0;
    if (SEC(ApplyControlToken)(&t->ctx, &d) != SEC_E_OK)
        return 0;
    r = SEC(InitializeSecurityContextW)(&t->cred, &t->ctx, NULL, ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM | ISC_REQ_CONFIDENTIALITY |
                                        ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT, 0, 0, NULL, 0, NULL, &out, &got, NULL);
    if ((r == SEC_E_OK || r == SEC_I_CONTEXT_EXPIRED) && o.pvBuffer != NULL)
        ok = i_out(t->sock, o.pvBuffer, o.cbBuffer, &t->code, t->error);
    if (o.pvBuffer != NULL)
        SEC(FreeContextBuffer)(o.pvBuffer);
    return ok;
}

GxStr np_tls_protocol(NpTls *t)
{
    SecPkgContext_ConnectionInfo c = {0};
    const char *s = "";
    if (t == NULL || !t->has_ctx || SEC(QueryContextAttributesW)(&t->ctx, SECPKG_ATTR_CONNECTION_INFO, &c) != SEC_E_OK)
        return NULL;
    switch (c.dwProtocol)
    {
    case SP_PROT_TLS1_0_CLIENT: s = "TLSv1"; break;
    case SP_PROT_TLS1_1_CLIENT: s = "TLSv1.1"; break;
    case SP_PROT_TLS1_2_CLIENT: s = "TLSv1.2"; break;
    case 0x00002000: s = "TLSv1.3"; break;
    }
    return np_pchar2s((const uint8_t *)s);
}

#else
/*---------------------------------------------------------------------------*/
/* OpenSSL 1.1, 3 or 4, by its public functions: declared here, as no kit has its headers (their types are only pointed to) */

#define SSL_FUNCS(X)                                                                                                   \
    X(void *, TLS_client_method, (void))                                                                               \
    X(void *, SSL_CTX_new, (const void *))                                                                             \
    X(void, SSL_CTX_free, (void *))                                                                                    \
    X(long, SSL_CTX_ctrl, (void *, int, long, void *))                                                                 \
    X(int, SSL_CTX_set_default_verify_paths, (void *))                                                                 \
    X(int, SSL_CTX_load_verify_locations, (void *, const char *, const char *))                                        \
    X(void *, SSL_CTX_get_cert_store, (const void *))                                                                  \
    X(int, SSL_CTX_set_cipher_list, (void *, const char *))                                                            \
    X(void *, SSL_new, (void *))                                                                                       \
    X(void, SSL_free, (void *))                                                                                        \
    X(long, SSL_ctrl, (void *, int, long, void *))                                                                     \
    X(void, SSL_set_bio, (void *, void *, void *))                                                                     \
    X(int, SSL_set1_host, (void *, const char *))                                                                      \
    X(void *, SSL_get0_param, (void *))                                                                                \
    X(int, SSL_connect, (void *))                                                                                      \
    X(int, SSL_read, (void *, void *, int))                                                                            \
    X(int, SSL_write, (void *, const void *, int))                                                                     \
    X(int, SSL_pending, (const void *))                                                                                \
    X(int, SSL_shutdown, (void *))                                                                                     \
    X(int, SSL_get_error, (const void *, int))                                                                         \
    X(long, SSL_get_verify_result, (const void *))                                                                     \
    X(const char *, SSL_get_version, (const void *))
#define CRYPTO_FUNCS(X)                                                                                                \
    X(void *, BIO_new, (const void *))                                                                                 \
    X(int, BIO_free, (void *))                                                                                         \
    X(const void *, BIO_s_mem, (void))                                                                                 \
    X(void *, BIO_new_mem_buf, (const void *, int))                                                                    \
    X(int, BIO_read, (void *, void *, int))                                                                            \
    X(int, BIO_write, (void *, const void *, int))                                                                     \
    X(void *, PEM_read_bio_X509, (void *, void **, void *, void *))                                                    \
    X(void *, d2i_X509_bio, (void *, void **))                                                                         \
    X(void, X509_free, (void *))                                                                                       \
    X(int, X509_STORE_add_cert, (void *, void *))                                                                      \
    X(const char *, X509_verify_cert_error_string, (long))                                                             \
    X(int, X509_VERIFY_PARAM_set1_ip, (void *, const unsigned char *, size_t))                                         \
    X(unsigned long, ERR_get_error, (void))                                                                            \
    X(void, ERR_clear_error, (void))                                                                                   \
    X(void, ERR_error_string_n, (unsigned long, char *, size_t))

static struct
{
#define X(r, f, a) r(*p_##f) a;
    SSL_FUNCS(X) CRYPTO_FUNCS(X)
#undef X
} ssl;
#define SSLC(f) ssl.p_##f

enum
{
    ERROR_SSL = 1, WANT_READ = 2, WANT_WRITE = 3, ERROR_SYSCALL = 5, ZERO_RETURN = 6,       /* SSL_get_error */
    CTRL_MODE = 33, CTRL_SET_TLSEXT_HOSTNAME = 55, CTRL_MIN_PROTO = 123, CTRL_MAX_PROTO = 124
};

static pthread_once_t i_once = PTHREAD_ONCE_INIT;
static int i_loaded = 0;

static void i_load(void)
{
    /* the newest first; libssl brings its own libcrypto (they must fit each other). The bare name is the developers'
       link on Linux, on the BSDs the system's own */
    static const char *const NAMES[] = {
#if defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__)
        "libssl.so",
#endif
        "libssl.so.4", "libssl.so.3", "libssl.so.1.1", "libssl.so"};
    void *m = NULL;
    for (size_t i = 0; i < sizeof NAMES / sizeof *NAMES && !i_loaded; i++)
    {
        if ((m = dlopen(NAMES[i], RTLD_NOW | RTLD_LOCAL)) == NULL)
            continue;
        i_loaded = 1;
        /* (dlsym finds libcrypto's in libssl's handle too: it looks in what a library needs) */
#define X(r, f, a)                                                                                                     \
    if ((*(void **)(void *)&ssl.p_##f = dlsym(m, #f)) == NULL)                                                         \
        i_loaded = 0;
        SSL_FUNCS(X) CRYPTO_FUNCS(X)
#undef X
        if (!i_loaded)
            dlclose(m);
    }
}

struct NpTls
{
    TLS_COMMON
    void *ctx, *ssl;
    void *in, *out;     /* memory BIOs, the SSL's: what came for it, what it wants sent */
};

NpTls *np_tls_new(void)
{
    NpTls *t = calloc(1, sizeof *t);
    if (t == NULL)
        return NULL;
    t->sock = -1;
    pthread_once(&i_once, i_load);
    if (!i_loaded)
        FAIL(t, ENOENT, "OpenSSL (libssl.so, 1.1 or newer) isn't on this system");
    return t;
}

void np_tls_free(NpTls *t)
{
    if (t == NULL)
        return;
    if (t->ssl != NULL)
        SSLC(SSL_free)(t->ssl);     /* (with its BIOs) */
    if (t->ctx != NULL)
        SSLC(SSL_CTX_free)(t->ctx);
    free(t->host);
    free(t->ciphers);
    free(t->ca);
    free(t);
}

static int32_t i_ssl_fail(NpTls *t, const char *what)
{
    unsigned long e = SSLC(ERR_get_error)();
    char s[256] = "error";
    if (e != 0)
        SSLC(ERR_error_string_n)(e, s, sizeof s);
    SSLC(ERR_clear_error)();
    return FAIL(t, e & 0x7FFFFFFF, "%s: %s", what, s);
}

/* What OpenSSL wants sent */
static int32_t i_flush(NpTls *t)
{
    uint8_t b[TLS_BLOCK];
    int n;
    while ((n = SSLC(BIO_read)(t->out, b, sizeof b)) > 0)
        if (!i_out(t->sock, b, (size_t)n, &t->code, t->error))
            return 0;
    return 1;
}

/* After an OpenSSL call gave R <= 0: 1 there are new bytes, call again; 0 ended; -1 */
static int32_t i_again(NpTls *t, int r, const char *what)
{
    uint8_t b[TLS_BLOCK];
    int32_t n;
    int e = SSLC(SSL_get_error)(t->ssl, r);
    /* (an error's alert goes out too) */
    if (e != WANT_READ && e != WANT_WRITE && e != ZERO_RETURN)
        i_ssl_fail(t, what);
    if (e == WANT_READ || e == WANT_WRITE)
    {
        if (!i_flush(t))
            return -1;
        if (e == WANT_WRITE)
            return 1;
        n = i_in(t->sock, b, sizeof b, &t->code, t->error);
        if (n < 0)
            return -1;
        if (n == 0)
        {
            /* (someone between may have cut it: not an ordinary end) */
            FAIL(t, ECONNRESET, t->up ? "The connection was cut off (no TLS end)"
                                      : "The other side ended the connection during the TLS handshake");
            return -1;
        }
        return SSLC(BIO_write)(t->in, b, n) == n ? 1 : -1;
    }
    if (e == ZERO_RETURN)
    {
        t->ended = 1;
        return 0;
    }
    {
        /* (the message is the one above, whatever sending does) */
        int32_t code;
        char error[400];
        uint8_t a[512];
        int k = SSLC(BIO_read)(t->out, a, sizeof a);
        if (k > 0)
            i_out(t->sock, a, (size_t)k, &code, error);
    }
    return -1;
}

/* The program's own trusted certificates (PEM, any number; else one DER) */
static int32_t i_add_ca(NpTls *t)
{
    void *store = SSLC(SSL_CTX_get_cert_store)(t->ctx), *b, *x;
    int32_t n = 0;
    int pem = strstr((const char *)t->ca, "-----BEGIN") != NULL;
    if ((b = SSLC(BIO_new_mem_buf)(t->ca, t->ncas)) == NULL)
        return 0;
    while ((x = pem ? SSLC(PEM_read_bio_X509)(b, NULL, NULL, NULL) : SSLC(d2i_X509_bio)(b, NULL)) != NULL)
    {
        n += SSLC(X509_STORE_add_cert)(store, x) == 1;
        SSLC(X509_free)(x);
        if (!pem)
            break;
    }
    SSLC(BIO_free)(b);
    SSLC(ERR_clear_error)();    /* (the file's end is one) */
    return n;
}

/* The system's trusted certificates: where its OpenSSL looks (SSL_CERT_FILE and SSL_CERT_DIR change that), and where
   systems whose OpenSSL looks elsewhere have them */
static void i_system_ca(NpTls *t)
{
    static const char *const FILES[] = {"/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt",
                                        "/etc/ssl/ca-bundle.pem", "/etc/ssl/cert.pem", "/etc/openssl/certs/ca-certificates.crt",
                                        "/usr/local/share/certs/ca-root-nss.crt", "/usr/local/etc/ssl/cert.pem",
                                        "/usr/pkg/share/mozilla-rootcerts/cacert.pem"};
    SSLC(SSL_CTX_set_default_verify_paths)(t->ctx);
    if (getenv("SSL_CERT_FILE") == NULL && getenv("SSL_CERT_DIR") == NULL)
        for (size_t i = 0; i < sizeof FILES / sizeof *FILES; i++)
            if (access(FILES[i], R_OK) == 0)
            {
                SSLC(SSL_CTX_load_verify_locations)(t->ctx, FILES[i], NULL);
                break;
            }
    SSLC(ERR_clear_error)();
}

int32_t np_tls_connect(NpTls *t, int32_t sock)
{
    uint8_t ip[4];
    int r;
    long v;
    if (t == NULL || t->code != 0)
        return 0;
    t->sock = sock;
    SSLC(ERR_clear_error)();
    if ((t->ctx = SSLC(SSL_CTX_new)(SSLC(TLS_client_method)())) == NULL)
        return i_ssl_fail(t, "TLS can't start");
    SSLC(SSL_CTX_ctrl)(t->ctx, CTRL_MIN_PROTO, t->least != 0 ? t->least : 0x303, NULL);
    if (t->most != 0)
        SSLC(SSL_CTX_ctrl)(t->ctx, CTRL_MAX_PROTO, t->most, NULL);
    if (t->ciphers != NULL && SSLC(SSL_CTX_set_cipher_list)(t->ctx, t->ciphers) != 1)
        return i_ssl_fail(t, "The cipher list isn't right");
    i_system_ca(t);
    if (t->ca != NULL)
        i_add_ca(t);
    if ((t->ssl = SSLC(SSL_new)(t->ctx)) == NULL)
        return i_ssl_fail(t, "TLS can't start");
    t->in = SSLC(BIO_new)(SSLC(BIO_s_mem)());
    t->out = SSLC(BIO_new)(SSLC(BIO_s_mem)());
    if (t->in == NULL || t->out == NULL)
    {
        if (t->in != NULL)
            SSLC(BIO_free)(t->in);
        if (t->out != NULL)
            SSLC(BIO_free)(t->out);
        return i_ssl_fail(t, "TLS can't start");
    }
    SSLC(SSL_set_bio)(t->ssl, t->in, t->out);
    if (i_is_ip(t->host, ip))
        SSLC(X509_VERIFY_PARAM_set1_ip)(SSLC(SSL_get0_param)(t->ssl), ip, 4);
    else if (t->host != NULL)
    {
        if (SSLC(SSL_set1_host)(t->ssl, t->host) != 1)
            return i_ssl_fail(t, "The host name isn't right");
        if (t->sni)
            SSLC(SSL_ctrl)(t->ssl, CTRL_SET_TLSEXT_HOSTNAME, 0, t->host);
    }
    /* (a client's default is SSL_VERIFY_NONE: a bad certificate doesn't end the handshake, SSL_get_verify_result has it) */
    while ((r = SSLC(SSL_connect)(t->ssl)) != 1)
        if (i_again(t, r, "TLS handshake failed") <= 0)
        {
            if (t->code == 0)
                FAIL(t, -1, "TLS handshake failed");
            return 0;
        }
    if (!i_flush(t))
        return 0;
    t->up = 1;
    v = SSLC(SSL_get_verify_result)(t->ssl);
    t->verified = v == 0 && t->host != NULL;
    if (t->verified)
        return 1;
    /* X509_V_ERR_...: HOSTNAME_MISMATCH 62, IP_ADDRESS_MISMATCH 64; NOT_YET_VALID 9, HAS_EXPIRED 10; no issuer to trust:
       2, 18 .. 21 */
    if (v == 62 || v == 64 || t->host == NULL)
        FAIL(t, v, "The server's certificate is not for %s", t->host != NULL ? t->host : "it (no host name)");
    else if (v == 9 || v == 10)
        FAIL(t, v, "The server's certificate has expired, or isn't valid yet");
    else if (v == 2 || (v >= 18 && v <= 21))
        FAIL(t, v, "The server's certificate is from an issuer this system doesn't trust");
    else
        FAIL(t, v, "The server's certificate isn't accepted: %s", SSLC(X509_verify_cert_error_string)(v));
    return 1;
}

int32_t np_tls_recv(NpTls *t, void *buf, int32_t len)
{
    int r;
    if (t == NULL || !t->up)
        return -1;
    if (len <= 0 || t->ended)
        return 0;
    SSLC(ERR_clear_error)();
    while ((r = SSLC(SSL_read)(t->ssl, buf, len)) <= 0)
        if ((r = i_again(t, r, "TLS reading failed")) <= 0)
            return r;
    return r;
}

int32_t np_tls_send(NpTls *t, const void *buf, int32_t len)
{
    const uint8_t *p = buf;
    int32_t left = len;
    if (t == NULL || !t->up)
        return -1;
    SSLC(ERR_clear_error)();
    while (left > 0)
    {
        int n = left > TLS_BLOCK ? TLS_BLOCK : left, r;
        while ((r = SSLC(SSL_write)(t->ssl, p, n)) <= 0)
            if (i_again(t, r, "TLS writing failed") <= 0)
                return -1;
        if (!i_flush(t))
            return -1;
        p += r;
        left -= r;
    }
    return len;
}

int32_t np_tls_avail(NpTls *t)
{
    return t != NULL && t->up ? SSLC(SSL_pending)(t->ssl) : 0;
}

/* Say that it is over (what the other side answers isn't waited for) */
int32_t np_tls_close(NpTls *t)
{
    if (t == NULL || !t->up)
        return 0;
    t->up = 0;
    SSLC(ERR_clear_error)();
    SSLC(SSL_shutdown)(t->ssl);
    SSLC(ERR_clear_error)();
    return i_flush(t);
}

GxStr np_tls_protocol(NpTls *t)
{
    return t != NULL && t->ssl != NULL ? np_pchar2s((const uint8_t *)SSLC(SSL_get_version)(t->ssl)) : NULL;
}

#endif
/*---------------------------------------------------------------------------*/

void np_tls_host(NpTls *t, GxStr host, int32_t sni)
{
    uint8_t ip[4];
    if (t == NULL)
        return;
    free(t->host);
    t->host = i_dup(host);
    t->sni = sni && !i_is_ip(t->host, ip);      /* (an address is no name to send) */
}

void np_tls_ciphers(NpTls *t, GxStr list)
{
    if (t == NULL)
        return;
    free(t->ciphers);
    t->ciphers = i_dup(list);
}

void np_tls_version(NpTls *t, int32_t least, int32_t most)
{
    if (t == NULL)
        return;
    t->least = least;
    t->most = most;
}

/* Certificates to trust besides the system's (PEM, any number, or one DER); again: more of them */
int32_t np_tls_trust(NpTls *t, const void *data, int32_t len)
{
    uint8_t *p;
    if (t == NULL || len <= 0 || (p = realloc(t->ca, (size_t)t->ncas + (size_t)len + 2)) == NULL)
        return 0;
    if (t->ncas > 0)
        p[t->ncas++] = '\n';
    memcpy(p + t->ncas, data, (size_t)len);
    t->ca = p;
    t->ncas += len;
    p[t->ncas] = '\0';
    return 1;
}

int32_t np_tls_verified(NpTls *t) { return t != NULL && t->verified; }
int32_t np_tls_code(NpTls *t) { return t != NULL ? t->code : -1; }
GxStr np_tls_error(NpTls *t) { return np_pchar2s((const uint8_t *)(t != NULL ? t->error : "Out of memory")); }

#endif
