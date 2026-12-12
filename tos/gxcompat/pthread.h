/* AES-X A12: POSIX threads for gxBasic's and gxPascal's run times on Atari TOS (FreeMiNT's MiNTLib has none).
 * Green threads: each its own stack (MiNTLib's makecontext and swapcontext), one running at a time; another runs
 * when it waits -- a lock held, pthread_cond_wait and _timedwait, pthread_join, sched_yield, nanosleep and usleep
 * (gx.txt's link line: -Wl,--wrap=nanosleep,--wrap=usleep) -- and an event loop's gx_tos_idle (AESXCL's TOS AES
 * calls it before it waits).  Not pre-emptive: a thread that never waits runs to its end first.  _Thread_local is
 * gxtls's (gx.txt's cflags: a section of its own, each thread's copy put there while it runs).  A wait no thread can
 * end stops the program (stderr, 3) rather than hang.  (tos\build.py: its gx libraries.)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESX_TOS_PTHREAD_H
#define AESX_TOS_PTHREAD_H

#include <stddef.h>
#include <time.h>

typedef struct gx_tos_thread *pthread_t;
typedef struct { size_t stack; } pthread_attr_t;
typedef struct { struct gx_tos_thread *owner; int count, type; } pthread_mutex_t;
typedef struct { int type; } pthread_mutexattr_t;
typedef struct { unsigned long seq; } pthread_cond_t;
typedef struct { int unused; } pthread_condattr_t;

#define PTHREAD_MUTEX_INITIALIZER   { 0, 0, 0 }
#define PTHREAD_COND_INITIALIZER    { 0 }
#define PTHREAD_MUTEX_NORMAL        0
#define PTHREAD_MUTEX_RECURSIVE     1
#define PTHREAD_MUTEX_DEFAULT       0

int pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*fn)(void *), void *arg);
int pthread_join(pthread_t t, void **ret);
int pthread_detach(pthread_t t);
void pthread_exit(void *ret) __attribute__((noreturn));
pthread_t pthread_self(void);
int pthread_equal(pthread_t a, pthread_t b);
int pthread_attr_init(pthread_attr_t *a);
int pthread_attr_destroy(pthread_attr_t *a);
int pthread_attr_setstacksize(pthread_attr_t *a, size_t n);
int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a);
int pthread_mutex_destroy(pthread_mutex_t *m);
int pthread_mutex_lock(pthread_mutex_t *m);
int pthread_mutex_trylock(pthread_mutex_t *m);
int pthread_mutex_unlock(pthread_mutex_t *m);
int pthread_mutexattr_init(pthread_mutexattr_t *a);
int pthread_mutexattr_destroy(pthread_mutexattr_t *a);
int pthread_mutexattr_settype(pthread_mutexattr_t *a, int type);
int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a);
int pthread_cond_destroy(pthread_cond_t *c);
int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m);
int pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *until);
int pthread_cond_signal(pthread_cond_t *c);
int pthread_cond_broadcast(pthread_cond_t *c);
int gx_tos_idle(void);                  /* the other threads that can run, run; 1: one still can (a short wait then) */

#endif
