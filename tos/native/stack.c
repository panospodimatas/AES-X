/* (A12) gxbasic.ttp's and gxpascal.ttp's stack, MiNTLib's _stksize: 768 KB, their parsers' recursion as deep as on
 * Windows (an expression of 600 parentheses in gxBasic, 1000 in gxPascal).  It must fit in FreeMiNT's TPA_INITIALMEM
 * (mint.cnf: 1024 KB by default), or the program stops at its start ("insufficient memory"); their heap is Malloc's,
 * as much as the machine has.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
long _stksize = 768L * 1024L;
