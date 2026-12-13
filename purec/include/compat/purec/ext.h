/* AES-X -- Pure C's <ext.h>: its extras to the C library (GemX's gem/lib/compat/purec/ext.h,
 * without its DOS headers) -- max and min, the case-blind compares, numbers to text, a file's
 * length, delay and sleep.  Windows's C library has stricmp, strnicmp, itoa, ltoa, ultoa and
 * filelength of its own, by Pure C's names; delay is libtos's.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef _COMPAT_PUREC_EXT_H
#define _COMPAT_PUREC_EXT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <io.h>
#include <unistd.h>

#define FA_RDONLY   0x01
#define FA_ARCH     0x20

#ifndef max
#define max(a, b)   (((a) > (b)) ? (a) : (b))
#define min(a, b)   (((a) < (b)) ? (a) : (b))
#endif
#ifndef strcmpi
#define strcmpi     stricmp
#endif

/* delay: milliseconds (libtos) */
void delay(unsigned ms);

#endif
