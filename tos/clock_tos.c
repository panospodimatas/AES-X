/* AES-X on Atari TOS: gettimeofday, instead of MiNTLib's.  Under MiNT it is MiNT's own call, as there.  Without MiNT
 * MiNTLib's asks GEMDOS each time (2 seconds a step, and its fractions were another clock's: it went back and forth by
 * 2 seconds, at 15 ms a call on a Falcon and 80 on an ST); here GEMDOS's time is asked once and the 200 Hz counter
 * goes on from it: steps of 5 ms, never back.  A clock set meanwhile is seen within a minute.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <errno.h>
#include <time.h>
#include <sys/time.h>
#include <osbind.h>
#include <mint/mintbind.h>
#include <support.h>                        /* (__unixtime: MiNTLib's, a file's time) */

extern int __mint;

int aesx_clock;                             /* (named by what every program has, so that this file is taken) */

static time_t g_from;                       /* the time at the tick g_tick; 0 not asked yet */
static clock_t g_tick, g_asked;

static time_t gemdos_time(void)
{
    unsigned short d = (unsigned short)Tgetdate(), t = (unsigned short)Tgettime();
    if ((unsigned short)Tgetdate() != d)    /* (midnight between them) */
        d = (unsigned short)Tgetdate(), t = (unsigned short)Tgettime();
    return __unixtime(t, d);
}

int __gettimeofday(struct timeval *tv, struct timezone *tz)
{
    if (__mint) {
        long r = Tgettimeofday(tv, tz);
        if (r != -32) {                     /* (an old MiNT without the call: as without MiNT) */
            if (r < 0) {
                errno = (int)-r;
                return -1;
            }
            return 0;
        }
    }
    clock_t now = clock();
    if (!g_from || (clock_t)(now - g_asked) >= 60 * CLOCKS_PER_SEC) {
        time_t t = gemdos_time(), mine = g_from + (time_t)((clock_t)(now - g_tick) / CLOCKS_PER_SEC);
        long off = (long)(t - mine);
        if (!g_from || off > 3 || off < -3)
            g_from = t, g_tick = now;
        g_asked = now;
    }
    clock_t gone = now - g_tick;
    if (tv) {
        tv->tv_sec = g_from + (time_t)(gone / CLOCKS_PER_SEC);
        tv->tv_usec = (long)(gone % CLOCKS_PER_SEC) * (1000000L / CLOCKS_PER_SEC);
    }
    if (tz) {
        tzset();
        tz->tz_minuteswest = (int)(timezone / 60);
        tz->tz_dsttime = daylight;
    }
    return 0;
}

int gettimeofday(struct timeval *tv, struct timezone *tz) __attribute__((alias("__gettimeofday")));
