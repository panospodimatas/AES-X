/* zoffcheck.c - zlib-ng's z_off_t must have the size of zlib.pas's (ctypes.pas's coff_t), or gzseek, gztell and the
 * _combine functions get wrong arguments where a long has 32 bits
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The condition is ctypes.pas's CTYPES_OFF64: the BSDs, GemX (musl), the web, Linux's 32-bit RISC-V; else a long.
 */
#include "zlib-ng/zlib.h"

#if defined(__FreeBSD__) || defined(__NetBSD__) || defined(__EMSCRIPTEN__) || (defined(__linux__) && !defined(__GLIBC__)) || \
    (defined(__riscv) && __riscv_xlen == 32)
_Static_assert(sizeof(z_off_t) == 8, "z_off_t is not ctypes.pas's coff_t (Int64)");
#else
_Static_assert(sizeof(z_off_t) == sizeof(long), "z_off_t is not ctypes.pas's coff_t (clong)");
#endif
