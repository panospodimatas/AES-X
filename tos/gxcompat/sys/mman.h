/* AES-X A12: mmap on Atari TOS for gxPascal's run time (nplowmem.c): anonymous memory only, from the C library's
 * heap (every address on the Atari is 32 bits: no low heap is needed), MAP_FAILED for a file's.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESX_TOS_SYS_MMAN_H
#define AESX_TOS_SYS_MMAN_H
#include <stdlib.h>
#include <sys/types.h>
#define PROT_NONE       0
#define PROT_READ       1
#define PROT_WRITE      2
#define PROT_EXEC       4
#define MAP_SHARED      1
#define MAP_PRIVATE     2
#define MAP_ANONYMOUS   0x20
#define MAP_ANON        MAP_ANONYMOUS
#define MAP_FAILED      ((void *)-1)
static inline void *mmap(void *at, size_t n, int prot, int flags, int fd, off_t off)
{
    (void)at, (void)prot, (void)off;
    if (!(flags & MAP_ANONYMOUS) || fd != -1)
        return MAP_FAILED;
    void *p = calloc(1, n);
    return p ? p : MAP_FAILED;
}
static inline int munmap(void *p, size_t n)
{
    (void)n;
    free(p);
    return 0;
}
#endif
