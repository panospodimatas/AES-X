/* AES-X A12: _Thread_local on Atari TOS -- gx.txt's cflags (-include gxtls.h), gxBasic's and gxPascal's C and their
 * run times.  MiNTLib has no thread-local storage (GCC's wants __m68k_read_tp): each _Thread_local is in section
 * gxtls instead, the running thread's copy there (tos\gxcompat\gxcompat.c's green threads swap it).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESX_TOS_GXTLS_H
#define AESX_TOS_GXTLS_H

#define _Thread_local __attribute__((section("gxtls")))

#endif
