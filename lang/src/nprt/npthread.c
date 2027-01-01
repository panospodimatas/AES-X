/*
 * AES-X
 * npthread.c: threads for gxPascal -- System's BeginThread and the rest, critical sections,
 * events, interlocked operations, and Classes' Synchronize queue (the main thread runs what a
 * thread hands it in CheckSynchronize). Windows' threads or POSIX's.
 */

#include "nprt.h"
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <process.h>
#include <windows.h>
#else
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#endif

/*---------------------------------------------------------------------------*/
/* Waiting, a portable event under everything */

typedef struct npevent_s
{
#if defined(_WIN32)
    HANDLE h;
#else
    pthread_mutex_t m;
    pthread_cond_t c;
    int set;
    int manual;
#endif
} NPEvent;

void *np_event_create(int32_t manual, int32_t initial)
{
    NPEvent *e = calloc(1, sizeof(NPEvent));
    if (e == NULL)
        np_runerror(203);
#if defined(_WIN32)
    e->h = CreateEventW(NULL, manual ? TRUE : FALSE, initial ? TRUE : FALSE, NULL);
#else
    pthread_mutex_init(&e->m, NULL);
    pthread_cond_init(&e->c, NULL);
    e->set = initial != 0;
    e->manual = manual != 0;
#endif
    return e;
}

void np_event_destroy(void *ev)
{
    NPEvent *e = ev;
    if (e == NULL)
        return;
#if defined(_WIN32)
    CloseHandle(e->h);
#else
    pthread_cond_destroy(&e->c);
    pthread_mutex_destroy(&e->m);
#endif
    free(e);
}

void np_event_set(void *ev)
{
    NPEvent *e = ev;
    if (e == NULL)
        return;
#if defined(_WIN32)
    SetEvent(e->h);
#else
    pthread_mutex_lock(&e->m);
    e->set = 1;
    if (e->manual)
        pthread_cond_broadcast(&e->c);
    else
        pthread_cond_signal(&e->c);
    pthread_mutex_unlock(&e->m);
#endif
}

void np_event_reset(void *ev)
{
    NPEvent *e = ev;
    if (e == NULL)
        return;
#if defined(_WIN32)
    ResetEvent(e->h);
#else
    pthread_mutex_lock(&e->m);
    e->set = 0;
    pthread_mutex_unlock(&e->m);
#endif
}

/* 0 signalled, 1 the time out (timeout < 0: no end) */
int32_t np_event_wait(void *ev, int32_t timeout)
{
    NPEvent *e = ev;
    if (e == NULL)
        return 2;
#if defined(_WIN32)
    return WaitForSingleObject(e->h, timeout < 0 ? INFINITE : (DWORD)timeout) == WAIT_OBJECT_0 ? 0 : 1;
#else
    {
        int r = 0;
        struct timespec until;
        if (timeout >= 0)
        {
            clock_gettime(CLOCK_REALTIME, &until);
            until.tv_sec += timeout / 1000;
            until.tv_nsec += (long)(timeout % 1000) * 1000000L;
            if (until.tv_nsec >= 1000000000L)
            {
                until.tv_sec++;
                until.tv_nsec -= 1000000000L;
            }
        }
        pthread_mutex_lock(&e->m);
        while (!e->set && r == 0)
            r = timeout < 0 ? pthread_cond_wait(&e->c, &e->m) : pthread_cond_timedwait(&e->c, &e->m, &until);
        if (e->set)
        {
            if (!e->manual)
                e->set = 0;
            r = 0;
        }
        else
            r = 1;
        pthread_mutex_unlock(&e->m);
        return r;
    }
#endif
}

/*---------------------------------------------------------------------------*/
/* Critical sections: in the Pascal record's bytes (TRTLCriticalSection, 64 of them) */

typedef char i_cs_fits[sizeof(
#if defined(_WIN32)
    CRITICAL_SECTION
#else
    pthread_mutex_t
#endif
    ) <= 64 ? 1 : -1];

void np_cs_init(void *cs)
{
#if defined(_WIN32)
    InitializeCriticalSection((CRITICAL_SECTION *)cs);
#else
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init((pthread_mutex_t *)cs, &a);
    pthread_mutexattr_destroy(&a);
#endif
}

void np_cs_done(void *cs)
{
#if defined(_WIN32)
    DeleteCriticalSection((CRITICAL_SECTION *)cs);
#else
    pthread_mutex_destroy((pthread_mutex_t *)cs);
#endif
}

void np_cs_enter(void *cs)
{
#if defined(_WIN32)
    EnterCriticalSection((CRITICAL_SECTION *)cs);
#else
    pthread_mutex_lock((pthread_mutex_t *)cs);
#endif
}

void np_cs_leave(void *cs)
{
#if defined(_WIN32)
    LeaveCriticalSection((CRITICAL_SECTION *)cs);
#else
    pthread_mutex_unlock((pthread_mutex_t *)cs);
#endif
}

int32_t np_cs_tryenter(void *cs)
{
#if defined(_WIN32)
    return TryEnterCriticalSection((CRITICAL_SECTION *)cs) ? 1 : 0;
#else
    return pthread_mutex_trylock((pthread_mutex_t *)cs) == 0 ? 1 : 0;
#endif
}

/*---------------------------------------------------------------------------*/
/* Interlocked operations (System's InterlockedIncrement ..., Delphi's AtomicIncrement ...):
   each gives the new value, Exchange and CompareExchange the old one */

int32_t np_ilinc(int32_t *t)
{
    return __atomic_add_fetch(t, 1, __ATOMIC_SEQ_CST);
}

int32_t np_ildec(int32_t *t)
{
    return __atomic_sub_fetch(t, 1, __ATOMIC_SEQ_CST);
}

int32_t np_ilxchg(int32_t *t, int32_t v)
{
    return __atomic_exchange_n(t, v, __ATOMIC_SEQ_CST);
}

int32_t np_iladd(int32_t *t, int32_t v)
{
    return __atomic_fetch_add(t, v, __ATOMIC_SEQ_CST);
}

int32_t np_ilcmpxchg(int32_t *t, int32_t v, int32_t comparand)
{
    __atomic_compare_exchange_n(t, &comparand, v, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return comparand;
}

/* (A11) The 64-bit ones as 8-byte aligned: i386's int64_t is 4 in a record, and clang would call libatomic, which the
 * systems lack -- x86's cmpxchg8b takes any address, ARM's ldrexd has 8 (the EABI's own alignment) */
typedef int64_t np_i64a __attribute__((aligned(8)));

int64_t np_ilinc64(int64_t *t)
{
    return __atomic_add_fetch((np_i64a *)t, 1, __ATOMIC_SEQ_CST);
}

int64_t np_ildec64(int64_t *t)
{
    return __atomic_sub_fetch((np_i64a *)t, 1, __ATOMIC_SEQ_CST);
}

int64_t np_ilxchg64(int64_t *t, int64_t v)
{
    return __atomic_exchange_n((np_i64a *)t, v, __ATOMIC_SEQ_CST);
}

int64_t np_iladd64(int64_t *t, int64_t v)
{
    return __atomic_fetch_add((np_i64a *)t, v, __ATOMIC_SEQ_CST);
}

int64_t np_ilcmpxchg64(int64_t *t, int64_t v, int64_t comparand)
{
    __atomic_compare_exchange_n((np_i64a *)t, &comparand, v, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return comparand;
}

void *np_ilxchgp(void **t, void *v)
{
    return __atomic_exchange_n(t, v, __ATOMIC_SEQ_CST);
}

void *np_ilcmpxchgp(void **t, void *v, void *comparand)
{
    __atomic_compare_exchange_n(t, &comparand, v, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return comparand;
}

/*---------------------------------------------------------------------------*/
/* Threads */

typedef intptr_t (*NPThreadFunc)(void *p);

typedef struct npthread_s
{
#if defined(_WIN32)
    HANDLE h;
    unsigned id;
#else
    pthread_t t;
    void *gate;   /* a suspended thread waits here for np_thread_resume */
    int joined;
#endif
    NPThreadFunc func;
    void *param;
    intptr_t result;
    void *done;   /* set when the function has returned (or EndThread) */
    int fin;      /* 1 the function has returned, 2 detached (np_thread_detach): the last frees it */
} NPThread;

static void i_free(NPThread *t, int self);

static uintptr_t i_mainid;
static _Thread_local NPThread *i_self;

np_uptr np_main_thread_id = 0;
int32_t np_ismultithread = 0;

np_uptr np_thread_current_id(void)
{
#if defined(_WIN32)
    return (uintptr_t)GetCurrentThreadId();
#else
    return (uintptr_t)pthread_self();
#endif
}

/* np_init's: the main thread is this one */
void np_thread_init(void)
{
    i_mainid = np_thread_current_id();
    np_main_thread_id = i_mainid;
}

int32_t np_thread_ismain(void)
{
    return np_thread_current_id() == i_mainid;
}

#if defined(_WIN32)
static unsigned __stdcall i_start(void *p)
#else
static void *i_start(void *p)
#endif
{
    NPThread *t = p;
    i_self = t;
#if !defined(_WIN32)
    if (t->gate != NULL)
        np_event_wait(t->gate, -1);
#endif
    t->result = t->func(t->param);
    np_event_set(t->done);
    if (__atomic_exchange_n(&t->fin, 1, __ATOMIC_SEQ_CST) == 2)
    {
        /* detached while it ran (a TThread freeing itself): its own end frees it */
        unsigned r = (unsigned)t->result;
        i_free(t, 1);
#if defined(_WIN32)
        return r;
#else
        (void)r;
        return NULL;
#endif
    }
#if defined(_WIN32)
    return (unsigned)t->result;
#else
    return NULL;
#endif
}

/* A thread running func(param) (suspended: waiting for np_thread_resume); its handle, its id in *id */
np_uptr np_thread_begin(void *func, void *param, np_uptr stack, int32_t suspended, void *idp)
{
    uintptr_t *id = idp;
    NPThread *t = calloc(1, sizeof(NPThread));
    if (t == NULL)
        np_runerror(203);
    t->func = (NPThreadFunc)func;
    t->param = param;
    t->done = np_event_create(1, 0);
    np_ismultithread = 1;
#if defined(_WIN32)
    t->h = (HANDLE)_beginthreadex(NULL, (unsigned)stack, i_start, t, suspended ? CREATE_SUSPENDED : 0, &t->id);
    if (t->h == NULL)
    {
        np_event_destroy(t->done);
        free(t);
        return 0;
    }
    if (id != NULL)
        *id = (uintptr_t)t->id;
#else
    {
        pthread_attr_t a;
        pthread_attr_init(&a);
        if (stack > 0)
            pthread_attr_setstacksize(&a, stack < 65536 ? 65536 : stack);
        if (suspended)
            t->gate = np_event_create(1, 0);
        if (pthread_create(&t->t, &a, i_start, t) != 0)
        {
            pthread_attr_destroy(&a);
            np_event_destroy(t->done);
            np_event_destroy(t->gate);
            free(t);
            return 0;
        }
        pthread_attr_destroy(&a);
        if (id != NULL)
            *id = (uintptr_t)t->t;
    }
#endif
    return (uintptr_t)t;
}

void np_thread_resume(np_uptr h)
{
    NPThread *t = (NPThread *)h;
    if (t == NULL)
        return;
#if defined(_WIN32)
    ResumeThread(t->h);
#else
    if (t->gate != NULL)
        np_event_set(t->gate);
#endif
}

/* 0 when the thread has ended (within timeout ms; < 0 no end), 1 still running */
int32_t np_thread_wait(np_uptr h, int32_t timeout)
{
    NPThread *t = (NPThread *)h;
    if (t == NULL)
        return 2;
    return np_event_wait(t->done, timeout);
}

np_iptr np_thread_result(np_uptr h)
{
    NPThread *t = (NPThread *)h;
    return t != NULL ? t->result : 0;
}

/* Its resources (self: by the thread itself, which cannot wait for its own end) */
static void i_free(NPThread *t, int self)
{
#if defined(_WIN32)
    if (!self)
        WaitForSingleObject(t->h, INFINITE);
    CloseHandle(t->h);
#else
    if (t->gate != NULL)
        np_event_set(t->gate);
    if (self)
        pthread_detach(t->t);
    else
        pthread_join(t->t, NULL);
    np_event_destroy(t->gate);
#endif
    np_event_destroy(t->done);
    free(t);
}

/* The handle's end: the thread waited for, then forgotten */
void np_thread_close(np_uptr h)
{
    NPThread *t = (NPThread *)h;
    if (t == NULL)
        return;
    np_event_wait(t->done, -1);
    i_free(t, 0);
}

/* The handle let go of without waiting (a TThread freed by its own thread): whichever of this
   and the thread's end comes last frees it */
void np_thread_detach(np_uptr h)
{
    NPThread *t = (NPThread *)h;
    if (t == NULL)
        return;
    if (__atomic_exchange_n(&t->fin, 2, __ATOMIC_SEQ_CST) == 1)
        i_free(t, 0);
}

/* EndThread: the calling thread ends now, with code */
void np_thread_end(np_iptr code)
{
    NPThread *t = i_self;
    if (t != NULL)
    {
        t->result = code;
        np_event_set(t->done);
    }
#if defined(_WIN32)
    _endthreadex((unsigned)code);
#else
    pthread_exit(NULL);
#endif
}

void np_thread_yield(void)
{
#if defined(_WIN32)
    SwitchToThread();
#else
    sched_yield();
#endif
}

int32_t np_cpus(void)
{
#if defined(_WIN32)
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return si.dwNumberOfProcessors > 0 ? (int32_t)si.dwNumberOfProcessors : 1;
#elif defined(__EMSCRIPTEN__) || defined(__MINT__) || !defined(_SC_NPROCESSORS_ONLN)
    return 1;
#else
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (int32_t)n : 1;
#endif
}

/*---------------------------------------------------------------------------*/
/* Delphi's TMonitor: a record of each object that is locked or waited for, no longer */

typedef struct npmonwait_s
{
    void *ev;
    int pulsed;
    struct npmonwait_s *next;
} NPMonWait;

typedef struct npmon_s
{
    void *obj;
    uintptr_t owner;
    int32_t depth;
    int32_t users;        /* waiting to enter */
    void *ev;             /* one of them may try (made when the first waits) */
    NPMonWait *waits;     /* in np_mon_wait, the longest first */
    struct npmon_s *next;
} NPMon;

#define MONSLOTS 64
static NPMon *i_mons[MONSLOTS];
static void *i_monlock[64 / sizeof(void *)];
static int i_monstate;

static void i_monenter(void)
{
    if (__atomic_load_n(&i_monstate, __ATOMIC_ACQUIRE) != 2)
    {
        int none = 0;
        if (__atomic_compare_exchange_n(&i_monstate, &none, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        {
            np_cs_init(i_monlock);
            __atomic_store_n(&i_monstate, 2, __ATOMIC_RELEASE);
        }
        else
        {
            while (__atomic_load_n(&i_monstate, __ATOMIC_ACQUIRE) != 2)
                np_thread_yield();
        }
    }
    np_cs_enter(i_monlock);
}

static NPMon **i_monfind(void *obj)
{
    NPMon **m = &i_mons[((uintptr_t)obj >> 4) % MONSLOTS];
    while (*m != NULL && (*m)->obj != obj)
        m = &(*m)->next;
    return m;
}

/* Nobody has it, nobody wants it: gone */
static void i_mondrop(NPMon **at)
{
    NPMon *m = *at;
    if (m != NULL && m->depth == 0 && m->users == 0 && m->waits == NULL)
    {
        *at = m->next;
        if (m->ev != NULL)
            np_event_destroy(m->ev);
        free(m);
    }
}

static int64_t i_monclock(void)
{
#if defined(_WIN32)
    return (int64_t)GetTickCount64();
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
#endif
}

/* (in i_monlock) obj's owner this thread, depth deep; 0 when the time is out */
static int32_t i_montake(void *obj, int32_t depth, int32_t timeout)
{
    uintptr_t me = np_thread_current_id();
    int64_t until = timeout > 0 ? i_monclock() + timeout : 0;
    for (;;)
    {
        NPMon **at = i_monfind(obj), *m = *at;
        int32_t left = timeout;
        if (m == NULL)
        {
            m = *at = calloc(1, sizeof(NPMon));
            if (m == NULL)
                np_runerror(203);
            m->obj = obj;
        }
        if (m->depth == 0 || m->owner == me)
        {
            m->owner = me;
            m->depth += depth;
            return 1;
        }
        if (timeout > 0)
        {
            int64_t l = until - i_monclock();
            left = l > 0 ? (int32_t)l : 0;
        }
        if (left == 0)
            return 0;
        if (m->ev == NULL)
            m->ev = np_event_create(0, 0);
        m->users++;
        np_cs_leave(i_monlock);
        np_event_wait(m->ev, left);
        np_cs_enter(i_monlock);
        m->users--;
        if (m->depth == 0 && m->users > 0)
            np_event_set(m->ev); /* (should this one give up: the next may try) */
    }
}

/* (in i_monlock) let go of, all its depth */
static void i_monfree(NPMon *m)
{
    m->depth = 0;
    m->owner = 0;
    if (m->users > 0)
        np_event_set(m->ev);
}

int32_t np_mon_enter(void *obj, int32_t timeout)
{
    int32_t r;
    i_monenter();
    r = i_montake(obj, 1, timeout);
    np_cs_leave(i_monlock);
    return r;
}

int32_t np_mon_exit(void *obj)
{
    NPMon **at;
    int32_t r = 0;
    i_monenter();
    at = i_monfind(obj);
    if (*at != NULL && (*at)->depth > 0 && (*at)->owner == np_thread_current_id())
    {
        r = 1;
        if ((*at)->depth > 1)
            (*at)->depth--;
        else
        {
            i_monfree(*at);
            i_mondrop(at);
        }
    }
    np_cs_leave(i_monlock);
    return r;
}

/* (-1: the object is not locked by this thread) */
int32_t np_mon_wait(void *obj, int32_t timeout)
{
    NPMon *m;
    NPMonWait w = {0}, **p;
    int32_t depth;
    i_monenter();
    m = *i_monfind(obj);
    if (m == NULL || m->depth == 0 || m->owner != np_thread_current_id())
    {
        np_cs_leave(i_monlock);
        return -1;
    }
    w.ev = np_event_create(1, 0);
    for (p = &m->waits; *p != NULL; p = &(*p)->next)
        ;
    *p = &w;
    depth = m->depth;
    i_monfree(m);
    np_cs_leave(i_monlock);
    np_event_wait(w.ev, timeout);
    np_cs_enter(i_monlock);
    /* (m is still there: a waiter keeps it, and a pulsed one is taken off below, by itself) */
    i_montake(obj, depth, -1);
    for (p = &m->waits; *p != NULL && *p != &w; p = &(*p)->next)
        ;
    if (*p == &w)
        *p = w.next;
    np_cs_leave(i_monlock);
    np_event_destroy(w.ev);
    return w.pulsed;
}

int32_t np_mon_pulse(void *obj, int32_t all)
{
    NPMon *m;
    NPMonWait *w;
    int32_t r = 0;
    i_monenter();
    m = *i_monfind(obj);
    if (m != NULL && m->depth > 0 && m->owner == np_thread_current_id())
    {
        r = 1;
        for (w = m->waits; w != NULL; w = w->next)
        {
            if (w->pulsed)
                continue;
            w->pulsed = 1;
            np_event_set(w->ev);
            if (!all)
                break;
        }
    }
    np_cs_leave(i_monlock);
    return r;
}

/*---------------------------------------------------------------------------*/
/* Synchronize and Queue: a method the main thread runs (in CheckSynchronize) */

typedef struct npsync_s
{
    NPMethod m;
    void *done;   /* Synchronize: the caller waits for it; Queue: NULL */
    struct npsync_s *next;
} NPSync;

static NPSync *i_first, *i_last;
static int i_syncinit;
#if defined(_WIN32)
static CRITICAL_SECTION i_synclock;
#else
static pthread_mutex_t i_synclock = PTHREAD_MUTEX_INITIALIZER;
#endif
static void *i_syncwake;   /* set when something is queued (CheckSynchronize with a timeout waits on it) */
static void (*i_wakehook)(void);

static void i_lock(void)
{
#if defined(_WIN32)
    if (!__atomic_load_n(&i_syncinit, __ATOMIC_ACQUIRE))
    {
        static volatile LONG once = 0;
        if (InterlockedCompareExchange(&once, 1, 0) == 0)
        {
            InitializeCriticalSection(&i_synclock);
            i_syncwake = np_event_create(0, 0);
            __atomic_store_n(&i_syncinit, 1, __ATOMIC_RELEASE);
        }
        else
            while (!__atomic_load_n(&i_syncinit, __ATOMIC_ACQUIRE))
                Sleep(0);
    }
    EnterCriticalSection(&i_synclock);
#else
    pthread_mutex_lock(&i_synclock);
    if (!i_syncinit)
    {
        i_syncwake = np_event_create(0, 0);
        i_syncinit = 1;
    }
#endif
}

static void i_unlock(void)
{
#if defined(_WIN32)
    LeaveCriticalSection(&i_synclock);
#else
    pthread_mutex_unlock(&i_synclock);
#endif
}

/* A GUI's way to have its main loop call CheckSynchronize soon (npgui) */
void np_sync_wakehook(void (*hook)(void))
{
    i_wakehook = hook;
}

/* m for the main thread; wait: 1 until it has run (Synchronize), 0 not (Queue), 2 not, and queued on the main
   thread too (ForceQueue). On the main thread itself, run now. */
void np_sync(NPMethod m, int32_t wait)
{
    NPSync *s;
    if (wait != 2 && np_thread_ismain())
    {
        ((void (*)(void *))m.code)(m.data);
        return;
    }
    s = calloc(1, sizeof(NPSync));
    if (s == NULL)
        np_runerror(203);
    s->m = m;
    s->done = wait == 1 ? np_event_create(1, 0) : NULL;
    i_lock();
    if (i_last != NULL)
        i_last->next = s;
    else
        i_first = s;
    i_last = s;
    i_unlock();
    np_event_set(i_syncwake);
    if (i_wakehook != NULL)
        i_wakehook();
    if (wait == 1)
    {
        void *done = s->done;
        np_event_wait(done, -1);
        np_event_destroy(done);
        free(s);
    }
}

/* np_sync for Pascal: the method by its address (a TMethod) */
void np_sync_p(void *m, int32_t wait)
{
    np_sync(*(NPMethod *)m, wait);
}

/* CheckSynchronize: on the main thread, run what is queued (waiting up to timeout ms for
   something); whether anything ran */
int32_t np_sync_check(int32_t timeout)
{
    int32_t ran = 0;
    if (!np_thread_ismain())
        return 0;
    i_lock();
    i_unlock();
    if (i_first == NULL && timeout != 0)
        np_event_wait(i_syncwake, timeout);
    for (;;)
    {
        NPSync *s;
        i_lock();
        s = i_first;
        if (s != NULL)
        {
            i_first = s->next;
            if (i_first == NULL)
                i_last = NULL;
        }
        i_unlock();
        if (s == NULL)
            break;
        ran = 1;
        ((void (*)(void *))s->m.code)(s->m.data);
        if (s->done != NULL)
            np_event_set(s->done);
        else
            free(s);
    }
    return ran;
}
