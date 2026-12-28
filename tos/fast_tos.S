| AES-X on Atari TOS: the arithmetic a 68000's program calls for (GCC's libgcc names), done by what the machine has --
| a 68020's 32-bit multiply and divide, a 68881/68882's or a 68040/060's FPU -- else GCC's own software, which is in
| this object too under other names (tos\build.py: aesx_soft_...).  One program then runs on a 68000 and is not slow on
| a TT.  fast_start.c looks at the machine once, as the program starts, and has the FPU round to a double's 53 bits: its
| +, -, * and / and comparisons are then the software's, bit for bit.  (Assembled for a 68020 with its FPU: nothing
| of theirs is reached without the flags.)
| SPDX-License-Identifier: GPL-2.0-or-later
        .text
        .comm   aesx_has_fpu, 2
        .comm   aesx_has_020, 2

        .macro  entry name, flag
        .even
        .globl  __\name
        .type   __\name, @function
__\name:
        tst.b   \flag
        bne.s   1f                              | (no beq.l: a 68000 has it not)
        jmp     aesx_soft_\name
1:
        .endm

| ---- integers: 4(sp), 8(sp); the result in d0
        entry   mulsi3, aesx_has_020
        move.l  4(%sp),%d0
        muls.l  8(%sp),%d0
        rts
        entry   divsi3, aesx_has_020
        move.l  4(%sp),%d0
        divs.l  8(%sp),%d0
        rts
        entry   udivsi3, aesx_has_020
        move.l  4(%sp),%d0
        divu.l  8(%sp),%d0
        rts
        entry   modsi3, aesx_has_020
        move.l  4(%sp),%d0
        moveq   #0,%d1                          | (-2147483648 by -1: no quotient, d1 as it was, 0)
        divsl.l 8(%sp),%d1:%d0
        move.l  %d1,%d0
        rts
        entry   umodsi3, aesx_has_020
        move.l  4(%sp),%d0
        moveq   #0,%d1
        divul.l 8(%sp),%d1:%d0
        move.l  %d1,%d0
        rts

| ---- doubles: 4(sp), 12(sp); the result in d0/d1.  floats: 4(sp), 8(sp); d0
        .macro  dbl name, op
        entry   \name, aesx_has_fpu
        fmove.d 4(%sp),%fp0
        \op\().d 12(%sp),%fp0
        fmove.d %fp0,-(%sp)
        move.l  (%sp)+,%d0
        move.l  (%sp)+,%d1
        rts
        .endm
        .macro  sgl name, op
        entry   \name, aesx_has_fpu
        fmove.s 4(%sp),%fp0
        \op\().s 8(%sp),%fp0
        fmove.s %fp0,%d0
        rts
        .endm
        dbl     adddf3, fadd
        dbl     subdf3, fsub
        dbl     muldf3, fmul
        dbl     divdf3, fdiv
        sgl     addsf3, fadd
        sgl     subsf3, fsub
        sgl     mulsf3, fmul
        sgl     divsf3, fdiv

| a comparison: -1, 0 or 1; NAN's where one is not a number (libgcc's: false whichever way it is asked)
        .macro  cmp name, size, at, nan
        entry   \name, aesx_has_fpu
        fmove.\size 4(%sp),%fp0
        fcmp.\size \at(%sp),%fp0
        fjun    8f
        fjlt    7f
        fjgt    6f
        moveq   #0,%d0
        rts
6:      moveq   #1,%d0
        rts
7:      moveq   #-1,%d0
        rts
8:      moveq   #\nan,%d0
        rts
        .endm
        cmp     eqdf2, d, 12, 1
        cmp     nedf2, d, 12, 1
        cmp     ltdf2, d, 12, 1
        cmp     ledf2, d, 12, 1
        cmp     gtdf2, d, 12, -1
        cmp     gedf2, d, 12, -1
        cmp     cmpdf2, d, 12, 1
        cmp     eqsf2, s, 8, 1
        cmp     nesf2, s, 8, 1
        cmp     ltsf2, s, 8, 1
        cmp     lesf2, s, 8, 1
        cmp     gtsf2, s, 8, -1
        cmp     gesf2, s, 8, -1
        cmp     cmpsf2, s, 8, 1

| ---- between them
        entry   floatsidf, aesx_has_fpu
        fmove.l 4(%sp),%fp0
        fmove.d %fp0,-(%sp)
        move.l  (%sp)+,%d0
        move.l  (%sp)+,%d1
        rts
        entry   floatsisf, aesx_has_fpu
        fmove.l 4(%sp),%fp0
        fmove.s %fp0,%d0
        rts
        entry   extendsfdf2, aesx_has_fpu
        fmove.s 4(%sp),%fp0
        fmove.d %fp0,-(%sp)
        move.l  (%sp)+,%d0
        move.l  (%sp)+,%d1
        rts
        entry   truncdfsf2, aesx_has_fpu
        fmove.d 4(%sp),%fp0
        fmove.s %fp0,%d0
        rts

| ---- fast_start.c's: the FPU's control register (0x80: a double's precision, to the nearest)
        .even
        .globl  aesx_fpcr
aesx_fpcr:
        move.l  4(%sp),%d0
        fmove.l %d0,%fpcr
        rts
| and a square root (libm's __ieee754_sqrt, a double at 4(sp)): 1, the root in place, if the FPU did it
        .globl  aesx_fsqrt
aesx_fsqrt:
        move.l  4(%sp),%a0
        fsqrt.d (%a0),%fp0
        fmove.d %fp0,(%a0)
        rts
