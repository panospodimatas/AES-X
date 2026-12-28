/* AES-X on Atari TOS: what the machine has, looked at once as a program starts (fast_tos.S, in the same object): its CPU
 * and FPU by TOS's cookies.  A Falcon's or a TT's TOS, EmuTOS and FreeMiNT all have them; no cookies: a 68000.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <mint/cookie.h>

extern char aesx_has_fpu, aesx_has_020;
void aesx_fpcr(long v);

int aesx_fast;                              /* (named by what every program has, so that this object is taken) */

/* (101: before any other constructor -- C++'s too) */
__attribute__((constructor(101))) static void look(void)
{
    long v;
    if (Getcookie(C__CPU, &v) == C_FOUND && (v & 0xFFFF) >= 20)
        aesx_has_020 = 1;
    /* (the high word: 1 an SFP004, not the CPU's own; 2..6 a 68881/68882, 8 a 68040's, 16 a 68060's) */
    if (aesx_has_020 && Getcookie(C__FPU, &v) == C_FOUND && ((v >> 16) & ~1L)) {
        aesx_fpcr(0x80);
        aesx_has_fpu = 1;
    }
}

__attribute__((destructor(101))) static void back(void)
{
    if (aesx_has_fpu)                       /* (another program's after this one: the FPU as it starts) */
        aesx_has_fpu = 0, aesx_fpcr(0);
}
