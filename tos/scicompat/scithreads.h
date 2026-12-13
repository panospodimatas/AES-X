/* scithreads.h - AES-X A12: Scintilla on TOS -- the standard library's threads for its one thread (MiNTLib's
 * libstdc++ is built single-threaded: no std::mutex, std::future, std::thread).  Forced into each of Scintilla's
 * sources (tos\build.py's code()): a mutex that is always free, a future already done (std::async runs its work
 * at once: RunThreads' layout, on one thread whatever is asked); std::thread is the library's (one thread of
 * hardware).  And C99's math in std::, which the library has not either.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESX_SCITHREADS_H
#define AESX_SCITHREADS_H
#ifdef __cplusplus
#include <bits/c++config.h>
#ifndef _GLIBCXX_HAS_GTHREADS
#include <mutex>                    /* (its lock_guard, unique_lock, defer_lock: they need only lock and unlock) */
#include <utility>
#define _GLIBCXX_FUTURE 1           /* (<future>'s own declarations kept out: they need the threads) */
namespace std {
struct mutex {
    constexpr mutex() noexcept {}
    mutex(const mutex &) = delete;
    mutex &operator=(const mutex &) = delete;
    void lock() {}
    bool try_lock() { return true; }
    void unlock() {}
};
enum class launch { async = 1, deferred = 2 };
template <class T> class future;
template <> class future<void> {
public:
    future() noexcept = default;
    bool valid() const noexcept { return true; }
    void wait() const {}
    void get() {}
};
template <class F> future<void> async(launch, F &&f)
{
    std::forward<F>(f)();
    return future<void>();
}
}
#endif
/* C99's math in std:: (this libstdc++ was built without it: _GLIBCXX_USE_C99_MATH_TR1), MiNTLib's as they are */
#include <cmath>
#if !defined(_GLIBCXX_USE_C99_MATH_TR1)
namespace std {
using ::round;
using ::lround;
using ::llround;
using ::trunc;
using ::lrint;
using ::nearbyint;
using ::cbrt;
using ::hypot;
using ::log2;
using ::exp2;
using ::fmin;
using ::fmax;
using ::copysign;
}
#endif
#endif
#endif
