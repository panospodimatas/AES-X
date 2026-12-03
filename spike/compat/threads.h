/* C11 <threads.h> over Win32, just what libvdi uses (mutex, thread, sleep). */
#ifndef AESXCL_WIN_THREADS_H
#define AESXCL_WIN_THREADS_H
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>
#include <time.h>
typedef CRITICAL_SECTION mtx_t;
typedef HANDLE thrd_t;
typedef int (*thrd_start_t)(void *);
enum { mtx_plain = 0, mtx_recursive = 1, mtx_timed = 2 };
enum { thrd_success = 0, thrd_error = 2 };
static inline int mtx_init(mtx_t *m, int type) { (void)type; InitializeCriticalSection(m); return thrd_success; }
static inline int mtx_lock(mtx_t *m) { EnterCriticalSection(m); return thrd_success; }
static inline int mtx_unlock(mtx_t *m) { LeaveCriticalSection(m); return thrd_success; }
static inline void mtx_destroy(mtx_t *m) { DeleteCriticalSection(m); }
struct aesxcl_thrd_start { thrd_start_t f; void *a; };
static inline DWORD WINAPI aesxcl_thrd_main(LPVOID p)
{
    struct aesxcl_thrd_start s = *(struct aesxcl_thrd_start *)p;
    HeapFree(GetProcessHeap(), 0, p);
    return (DWORD)s.f(s.a);
}
static inline int thrd_create(thrd_t *t, thrd_start_t f, void *a)
{
    struct aesxcl_thrd_start *s = HeapAlloc(GetProcessHeap(), 0, sizeof(*s));
    if (!s) return thrd_error;
    s->f = f; s->a = a;
    *t = CreateThread(NULL, 0, aesxcl_thrd_main, s, 0, NULL);
    return *t ? thrd_success : thrd_error;
}
static inline int thrd_join(thrd_t t, int *res)
{
    WaitForSingleObject(t, INFINITE);
    DWORD c = 0; GetExitCodeThread(t, &c); if (res) *res = (int)c;
    CloseHandle(t); return thrd_success;
}
static inline int thrd_sleep(const struct timespec *d, struct timespec *rem)
{
    (void)rem; Sleep((DWORD)(d->tv_sec * 1000 + d->tv_nsec / 1000000)); return 0;
}
#endif
