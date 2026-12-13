/* checkme.c - what purecheck must find (purec\test.py): each line marked "want: KIND" is one finding of that
 * kind on that line, and no line else.  Not built.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <aes.h>
#include <tos.h>
#include <linea.h>                                          /* want: screen-memory */

long get_hz(void) 0x2038, 0x04BA;                           /* want: opcode-inline */

static long hz200(void)
{
    return *(long *)0x4BAL;                                 /* want: low-memory */
}

int contrl[12], intin[128];                                 /* want: param-block */

void demo(OBJECT *tree, char *buf)
{
    long ticks, spec;
    char *screen;
    int word = 0x1234, i;
    ticks = Supexec(hz200);                                 /* want: supervisor */
    Super(0L);                                              /* want: supervisor */
    screen = Physbase();                                    /* want: screen-memory */
    Dosound(buf);                                           /* want: hardware */
    asm("nop");                                             /* want: asm */
    spec = (long)&tree[1];                                  /* want: pointer-in-long */
    spec = tree[2].ob_spec.index;
    i = *(char *)&word;                                     /* want: byte-order */
    Fread(0, 10 * sizeof(int), buf);                        /* want: int-size */
    Pexec(3, "C:\\APP.PRG", "", 0L);                        /* want: pexec-mode */
    _GemParBlk.intin[0] = 1;                                /* want: param-block */
    {
        long s = tree[3].ob_spec.index;                     /* want: pointer-in-long */
        (void)s;
    }
    (void)ticks, (void)screen, (void)i;
}
