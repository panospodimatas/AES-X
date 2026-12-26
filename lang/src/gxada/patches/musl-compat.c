/* Part of gxAda's run-time library, under GNAT's own terms for it: the GNU General Public License as published by the Free
   Software Foundation, version 3 or (at your option) any later version, without any warranty.  As a special exception
   under Section 7 of GPL version 3, you are granted additional permissions described in the GCC Runtime Library
   Exception, version 3.1, as published by the Free Software Foundation.  */

/* Three names of glibc's that the run-time library uses, for musl (GemX).  Empty elsewhere.  */
#if defined (__linux__)
#include <errno.h>
#include <features.h>
#ifndef __GLIBC__
#include <link.h>
#include <pthread.h>

/* The list of loaded libraries, for tracebacks: musl has only a pointer to its record.  The list's first member, the
   program, stays the same, so a copy made at the start finds the libraries loaded later as well.  */
extern struct r_debug *_dl_debug_addr __attribute__ ((weak));
struct r_debug _r_debug;

__attribute__ ((constructor)) static void
copy_debug_record (void)
{
  if (&_dl_debug_addr != 0 && _dl_debug_addr != 0)
    _r_debug = *_dl_debug_addr;
}

/* Writers first, for the locking policy Concurrent_Readers_Locking: musl has no such choice.  */
int
pthread_rwlockattr_setkind_np (pthread_rwlockattr_t *attributes, int kind)
{
  (void) attributes;
  (void) kind;
  return 0;
}

/* Priority ceilings (only root's programs with Ceiling_Locking ask for them): musl's mutexes have none.  */
int
pthread_mutexattr_setprioceiling (pthread_mutexattr_t *attributes, int ceiling)
{
  (void) attributes;
  (void) ceiling;
  return ENOTSUP;
}
#endif
#endif
