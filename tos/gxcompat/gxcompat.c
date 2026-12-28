/* AES-X A12: tos\gxcompat's headers' calls -- pthread.h's green threads, spawn.h's posix_spawn, dlfcn.h's dlopen --
 * and GemX's gemsys_own_path (the BGI window's title) -- for gxBasic's and gxPascal's run times on Atari TOS
 * (FreeMiNT's MiNTLib).  In libgxrt.a (tos\build.py).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <support.h>
#include <mint/basepage.h>
#include <mint/mintbind.h>
#include <gem.h>
#include "pthread.h"
#include "spawn.h"
#include "dlfcn.h"

/* ---- threads: green ones (pthread.h) ---------------------------------------------------------------------------- */

#define GX_TOS_STACK (256L * 1024)          /* a thread's stack, unless its attributes say (TT-RAM has room) */

struct gx_tos_thread {
    ucontext_t uc;
    void *(*fn)(void *);
    void *arg, *ret;
    char *stack, *tls;                      /* its stack; its _Thread_locals while another runs */
    long long until;                        /* waiting: until when (us), 0 no time */
    int ended, detached, blocked, sleeping, timedout;
    struct gx_tos_thread *next;             /* (the ring: every thread, the main one's too) */
};

/* the _Thread_locals (gx.txt's cflags: section gxtls), the running thread's; weak: a program without any has none */
extern char __start_gxtls[] __attribute__((weak)), __stop_gxtls[] __attribute__((weak));

static struct gx_tos_thread g_main = { .next = &g_main }, *g_cur = &g_main;
static char *g_tls0;                        /* the _Thread_locals as the program began: a new thread's */

static size_t tls_size(void)
{
    return __start_gxtls ? (size_t)(__stop_gxtls - __start_gxtls) : 0;
}

__attribute__((constructor)) static void tls_start(void)
{
    size_t n = tls_size();
    if (n && (g_tls0 = malloc(n)) != NULL)
        memcpy(g_tls0, __start_gxtls, n);
}

static long long now_us(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000000 + tv.tv_usec;
}

extern int __mint;                          /* (MiNTLib's: FreeMiNT's version, 0 on a TOS without it) */
extern int gx_tos_names;                    /* (names_tos.c, in every program with the run time) */
int *gx_tos_uses_names = &gx_tos_names;

/* the whole process asleep for US (MiNT's Fselect: milliseconds, at most 65535 at a time; without MiNT nothing else
 * runs: the 200 Hz clock looked at) */
static void sleep_us(long long us)
{
    if (!__mint) {
        clock_t from = clock();             /* (MiNTLib's: _hz_200's ticks, CLOCKS_PER_SEC a second) */
        clock_t n = (clock_t)(us * CLOCKS_PER_SEC / 1000000);
        while ((clock_t)(clock() - from) < n)
            ;
        return;
    }
    while (us >= 1000) {
        long ms = us / 1000 > 60000 ? 60000 : (long)(us / 1000);
        Fselect((unsigned short)ms, NULL, NULL, NULL);
        us -= ms * 1000LL;
    }
}

static void switch_to(struct gx_tos_thread *t)
{
    struct gx_tos_thread *was = g_cur;
    size_t n = tls_size();
    if (t == was)
        return;
    if (n) {
        memcpy(was->tls, __start_gxtls, n);
        memcpy(__start_gxtls, t->tls, n);
    }
    g_cur = t;
    swapcontext(&was->uc, &t->uc);          /* (back: was runs again, its _Thread_locals put back by who left) */
}

static void unlink_free(struct gx_tos_thread *t)
{
    struct gx_tos_thread *p = &g_main;
    while (p->next != t)
        p = p->next;
    p->next = t->next;
    free(t->stack);
    free(t->tls);
    free(t);
}

/* the ended threads no one will join, gone (not the running one: it is on its stack) */
static void reap(void)
{
    struct gx_tos_thread *p = &g_main, *t;
    while ((t = p->next) != &g_main) {
        if (t->ended && t->detached && t != g_cur)
            unlink_free(t);
        else
            p = t;
    }
}

/* another thread's turn: the next in the ring that can run (this one, if it can and none other); none can, this
   one waiting too: the soonest timed wait's time slept; no timed one: a wait no thread can end */
static void schedule(void)
{
    for (;;) {
        struct gx_tos_thread *t, *soon = NULL;
        long long now = now_us();
        reap();
        for (t = g_cur->next;; t = t->next) {
            if (!t->ended && t->blocked && t->until && t->until <= now)
                t->blocked = 0, t->timedout = 1;
            if (!t->ended && !t->blocked) {
                switch_to(t);
                return;
            }
            if (t == g_cur)
                break;
        }
        for (t = g_cur->next;; t = t->next) {
            if (!t->ended && t->until && (!soon || t->until < soon->until))
                soon = t;
            if (t == g_cur)
                break;
        }
        if (!soon) {
            fputs("AES-X TOS: a wait no thread can end (TOS's threads: green ones, one at a time)\n", stderr);
            exit(3);
        }
        sleep_us(soon->until - now);
        soon->blocked = 0, soon->timedout = 1;
    }
}

/* this thread waits: for a wake-up (a lock let go, a signal, a thread's end) or until UNTIL (us; 0 no time);
   1: the time came */
static int block(long long until)
{
    g_cur->blocked = 1, g_cur->until = until, g_cur->timedout = 0;
    schedule();
    g_cur->blocked = 0, g_cur->until = 0;
    return g_cur->timedout;
}

static void wake_all(void)
{
    struct gx_tos_thread *t = &g_main;
    do {
        if (!t->sleeping)
            t->blocked = 0;
        t = t->next;
    } while (t != &g_main);
}

static void start(void)
{
    pthread_exit(g_cur->fn(g_cur->arg));
}

int pthread_create(pthread_t *out, const pthread_attr_t *a, void *(*fn)(void *), void *arg)
{
    size_t n = tls_size(), ss = a && a->stack >= 16384 ? a->stack : (size_t)GX_TOS_STACK;
    struct gx_tos_thread *t = calloc(1, sizeof(*t));
    if (!t)
        return EAGAIN;
    if (n && !g_main.tls && (g_main.tls = malloc(n)) == NULL)
        goto fail;
    t->stack = malloc(ss);
    t->tls = n ? malloc(n) : NULL;
    if (!t->stack || (n && !t->tls))
        goto fail;
    if (n) {
        if (g_tls0)
            memcpy(t->tls, g_tls0, n);
        else
            memset(t->tls, 0, n);
    }
    getcontext(&t->uc);
    t->uc.uc_stack.ss_sp = t->stack;
    t->uc.uc_stack.ss_size = ss;
    t->uc.uc_link = NULL;
    makecontext(&t->uc, start, 0);
    t->fn = fn, t->arg = arg;
    t->next = g_main.next;                  /* (the ring: after the main thread) */
    g_main.next = t;
    *out = t;
    return 0;
fail:
    free(t->stack);
    free(t->tls);
    free(t);
    return EAGAIN;
}

int pthread_join(pthread_t t, void **ret)
{
    if (!t || t == g_cur || t == &g_main)
        return EDEADLK;
    while (!t->ended)
        block(0);
    if (ret)
        *ret = t->ret;
    unlink_free(t);
    return 0;
}

int pthread_detach(pthread_t t)
{
    if (t && t != &g_main)
        t->detached = 1;                    /* (reap frees it at its end) */
    return 0;
}

void pthread_exit(void *ret)
{
    if (g_cur == &g_main)
        exit(0);
    g_cur->ret = ret;
    g_cur->ended = 1;
    wake_all();
    schedule();                             /* (an ended thread's turn never comes again) */
    abort();
}

pthread_t pthread_self(void) { return g_cur; }
int pthread_equal(pthread_t a, pthread_t b) { return a == b; }
int pthread_attr_init(pthread_attr_t *a) { a->stack = 0; return 0; }
int pthread_attr_destroy(pthread_attr_t *a) { (void)a; return 0; }
int pthread_attr_setstacksize(pthread_attr_t *a, size_t n) { a->stack = n; return 0; }

int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a)
{
    m->owner = NULL, m->count = 0, m->type = a ? a->type : 0;
    return 0;
}

int pthread_mutex_destroy(pthread_mutex_t *m) { (void)m; return 0; }

int pthread_mutex_lock(pthread_mutex_t *m)
{
    while (m->owner && m->owner != g_cur)
        block(0);
    if (m->owner == g_cur && m->type != PTHREAD_MUTEX_RECURSIVE)
        return EDEADLK;
    m->owner = g_cur;
    m->count++;
    return 0;
}

int pthread_mutex_trylock(pthread_mutex_t *m)
{
    if (m->owner && (m->owner != g_cur || m->type != PTHREAD_MUTEX_RECURSIVE))
        return EBUSY;
    m->owner = g_cur;
    m->count++;
    return 0;
}

int pthread_mutex_unlock(pthread_mutex_t *m)
{
    if (m->owner != g_cur)
        return EPERM;
    if (--m->count == 0) {
        m->owner = NULL;
        wake_all();
    }
    return 0;
}

int pthread_mutexattr_init(pthread_mutexattr_t *a) { a->type = 0; return 0; }
int pthread_mutexattr_destroy(pthread_mutexattr_t *a) { (void)a; return 0; }
int pthread_mutexattr_settype(pthread_mutexattr_t *a, int type) { a->type = type; return 0; }
int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a) { (void)a; c->seq = 0; return 0; }
int pthread_cond_destroy(pthread_cond_t *c) { (void)c; return 0; }

/* (a signal wakes every waiter: POSIX allows more than one, each looks again) */
int pthread_cond_signal(pthread_cond_t *c)
{
    c->seq++;
    wake_all();
    return 0;
}

int pthread_cond_broadcast(pthread_cond_t *c) { return pthread_cond_signal(c); }

int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m)
{
    unsigned long seq = c->seq;
    pthread_mutex_unlock(m);
    while (c->seq == seq)
        block(0);
    pthread_mutex_lock(m);
    return 0;
}

int pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *u)
{
    unsigned long seq = c->seq;
    long long until = (long long)u->tv_sec * 1000000 + u->tv_nsec / 1000;
    int r = 0;
    if (until < 1)
        until = 1;
    pthread_mutex_unlock(m);
    while (c->seq == seq)
        if (now_us() >= until || block(until)) {
            if (c->seq == seq)
                r = ETIMEDOUT;
            break;
        }
    pthread_mutex_lock(m);
    return r;
}

int sched_yield(void)
{
    schedule();
    return 0;
}

/* an event loop's: the others run (AESXCL's TOS AES calls it before it waits); 1: one still can, or waits timed (the
   caller waits only a moment) */
int gx_tos_idle(void)
{
    struct gx_tos_thread *t;
    if (g_main.next == &g_main)
        return 0;
    schedule();
    for (t = g_cur->next; t != g_cur; t = t->next)
        if (!t->ended && (!t->blocked || t->until))
            return 1;
    return 0;
}

/* a sleep (-Wl,--wrap=nanosleep and usleep: gx.txt's link line): the other threads run meanwhile */
static int sleep_threads(long long us)
{
    long long until = now_us() + us;
    if (us <= 0) {
        schedule();
        return 0;
    }
    if (g_main.next == &g_main) {
        sleep_us(us);
        return 0;
    }
    g_cur->sleeping = 1;
    while (now_us() < until)
        block(until);
    g_cur->sleeping = 0;
    return 0;
}

int __wrap_nanosleep(const struct timespec *d, struct timespec *rem)
{
    if (rem)
        rem->tv_sec = 0, rem->tv_nsec = 0;
    return sleep_threads((long long)d->tv_sec * 1000000 + d->tv_nsec / 1000);
}

int __wrap_usleep(useconds_t us)
{
    return sleep_threads((long long)us);
}

/* ---- programs ------------------------------------------------------------------------------------------------- */

/* Without MiNT (one program at a time): PROG with the arguments' line ARGS by GEMDOS's Pexec, which comes back once it
 * ended; PROG as given, or with a program's extension.  0, or an errno */
static int run_alone(const char *prog, const char *args, char *const envp[])
{
    static const char *const ext[] = { "", ".prg", ".tos", ".ttp", ".app", ".gtp" };
    char name[512], dos[512], tail[128];
    struct stat st;
    size_t n = 0, i;
    for (i = 0; i < sizeof(ext) / sizeof(*ext); i++) {
        snprintf(name, sizeof(name), "%s%s", prog, ext[i]);
        if (stat(name, &st) == 0 && S_ISREG(st.st_mode))
            break;
    }
    if (i == sizeof(ext) / sizeof(*ext))
        return ENOENT;
    if (strlen(args) > 124)                 /* (GEMDOS's command line) */
        return E2BIG;
    tail[0] = (char)strlen(args);
    strcpy(tail + 1, args);
    for (i = 0; envp && envp[i]; i++)
        n += strlen(envp[i]) + 1;
    char *env = malloc(n + 2), *q = env;
    if (!env)
        return ENOMEM;
    for (i = 0; envp && envp[i]; i++)
        q = stpcpy(q, envp[i]) + 1;
    q[0] = q[1] = 0;
    fflush(NULL);
    unx2dos(name, dos);
    long r = Pexec(0, dos, tail, env);
    free(env);
    return r < 0 && r >= -100 ? (int)-r : 0;    /* (its own exit code: a word, not below zero) */
}

/* a shell's line: the program's name (in quotes or not), then its arguments as they are */
static int run_line(const char *s, char *const envp[])
{
    char prog[400];
    size_t n = 0;
    while (*s == ' ')
        s++;
    char quote = *s == '"' ? *s++ : 0;
    while (*s && *s != (quote ? quote : ' ') && n < sizeof(prog) - 1)
        prog[n++] = *s++;
    prog[n] = 0;
    if (quote && *s)
        s++;
    while (*s == ' ')
        s++;
    return run_alone(prog, s, envp);
}

int posix_spawn(pid_t *pid, const char *path, const posix_spawn_file_actions_t *fa, const posix_spawnattr_t *at,
                char *const argv[], char *const envp[])
{
    (void)fa, (void)at;
    if (!__mint) {
        int e;
        if (!strcmp(path, "/bin/sh") && argv[0] && argv[1] && !strcmp(argv[1], "-c") && argv[2]) {
            e = run_line(argv[2], envp);
        } else {
            char args[256] = "";
            for (int i = 1; argv[0] && argv[i]; i++)
                snprintf(args + strlen(args), sizeof(args) - strlen(args), "%s%s", i > 1 ? " " : "", argv[i]);
            e = run_alone(path, args, envp);
        }
        if (!e && pid)
            *pid = 1;                       /* (ended already) */
        return e;
    }
    pid_t p = vfork();
    if (p < 0)
        return errno;
    if (p == 0) {
        execve(path, argv, envp);
        _exit(127);
    }
    if (pid)
        *pid = p;
    return 0;
}

/* ---- libraries ------------------------------------------------------------------------------------------------ */

static char g_dlerr[96];

void *dlopen(const char *file, int mode)
{
    (void)mode;
    if (!file)
        return (void *)_base;
    snprintf(g_dlerr, sizeof(g_dlerr), "%.60s: no shared libraries on TOS", file);
    return NULL;
}

void *dlsym(void *handle, const char *name)
{
    (void)handle;
    snprintf(g_dlerr, sizeof(g_dlerr), "%.60s: no shared libraries on TOS", name);
    return NULL;
}

int dlclose(void *handle) { (void)handle; return 0; }
char *dlerror(void) { return g_dlerr[0] ? g_dlerr : NULL; }

/* ---- the program's file (GemX's libvdi has it; the BGI's window's title) -------------------------------------- */

static char g_start[300];                   /* the folder the program began in: D:\DIR\ (the desktop's: its own) */

__attribute__((constructor)) static void start_folder(void)
{
    if (__mint)
        return;
    g_start[0] = (char)('A' + Dgetdrv()), g_start[1] = ':';
    if (Dgetpath(g_start + 2, 0) < 0)
        g_start[2] = 0;
    if (g_start[strlen(g_start) - 1] != '\\')
        strcat(g_start, "\\");
}

/* without MiNT: argv[0] where who started it said it (ARGV), else the AES's name of it (shel_read: its file, or its
 * path), in the folder it began in */
static const char *own_path_alone(char *path, size_t size)
{
    char cmd[256] = "", tail[256] = "";
    const char *p = program_invocation_name;
    if (!p || !strpbrk(p, ".:\\/"))         /* ("unknown application", MiNTLib's) */
        p = shel_read(cmd, tail) ? cmd : "";
    snprintf(path, size, "%s%s", strpbrk(p, ":\\/") ? "" : g_start, p);
    return path;
}

const char *gemsys_own_path(void)
{
    static char path[512];                  /* (FreeMiNT's /kern/self/fname: D:\DIR\X.PRG; else argv[0]) */
    if (!__mint)
        return own_path_alone(path, sizeof(path));
    int fd = open("/kern/self/fname", O_RDONLY);
    ssize_t n = fd >= 0 ? read(fd, path, sizeof(path) - 1) : -1;
    if (fd >= 0)
        close(fd);
    while (n > 0 && (path[n - 1] == '\n' || path[n - 1] == '\0'))
        --n;
    path[n > 0 ? n : 0] = '\0';
    return n > 0 ? path : program_invocation_name ? program_invocation_name : "";
}
