/* ALONE.PRG: tos\hatari\alone.py's hand in an Atari without MiNT (EmuTOS alone) -- EmuTOS starts it (Hatari's --auto),
 * it does what D:\ALONE.TXT says, line by line, then ends Hatari (NatFeats' NF_SHUTDOWN):
 *   env NAME=VALUE      the program's environment gets it
 *   split               the program's stderr in D:\OUT\ERR.TXT, apart from its stdout (else both in OUT.TXT)
 *   run PROG ARGS       PROG (D:\'s) by GEMDOS's Pexec, its stdout in D:\OUT\OUT.TXT, its stdin one empty line, its
 *                       code in D:\OUT\RESULT.TXT
 * It is no AES application itself: the program it runs is.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <string.h>
#include <osbind.h>

long nf_id(const char *name) __asm__("aesx_nf_id");
long nf_call(long id, ...) __asm__("aesx_nf_call");
__asm__(".text\n\t.even\naesx_nf_id:\n\t.dc.w 0x7300\n\trts\naesx_nf_call:\n\t.dc.w 0x7301\n\trts\n");

static long shutdown_now(void)
{
    long id = nf_id("NF_SHUTDOWN");
    if (id > 0)
        nf_call(id);
    return 0;
}

static char env[12000], text[16000];

int main(void)
{
    long f = Fopen("D:\\ALONE.TXT", 0), n = f >= 0 ? Fread((short)f, sizeof(text) - 1, text) : 0;
    int e = 0, split = 0;
    if (f >= 0)
        Fclose((short)f);
    text[n > 0 ? n : 0] = 0;
    Dsetdrv(3);
    Dsetpath("\\");
    Dcreate("D:\\OUT");
    for (char *l = strtok(text, "\r\n"); l; l = strtok(NULL, "\r\n")) {
        if (!strncmp(l, "env ", 4) && e + strlen(l + 4) + 2 < sizeof(env)) {
            strcpy(env + e, l + 4);
            e += (int)strlen(l + 4) + 1;
            env[e] = 0;
        } else if (!strcmp(l, "split")) {
            split = 1;
        } else if (!strncmp(l, "run ", 4)) {
            char prog[128], tail[130], *a = strchr(l + 4, ' ');
            if (a)
                *a++ = 0;
            snprintf(prog, sizeof(prog), "D:\\%s", l + 4);
            snprintf(tail, sizeof(tail), "%c%s", a ? (int)strlen(a) : 0, a ? a : "");
            /* (its name told, Atari's ARGV way: "ARGV=", its name, each argument; the line's length 127) */
            if (e + strlen(prog) + (a ? strlen(a) : 0) + 16 < sizeof(env)) {
                strcpy(env + e, "ARGV="), e += 6;
                strcpy(env + e, prog), e += (int)strlen(prog) + 1;
                for (char *w = a ? strtok(a, " ") : NULL; w; w = strtok(NULL, " "))
                    strcpy(env + e, w), e += (int)strlen(w) + 1;
                env[e] = 0;
                tail[0] = 127;
            }
            long in = Fcreate("D:\\OUT\\STDIN.TXT", 0);
            Fwrite((short)in, 2, "\r\n");
            Fclose((short)in);
            in = Fopen("D:\\OUT\\STDIN.TXT", 0);
            long out = Fcreate("D:\\OUT\\OUT.TXT", 0), err = split ? Fcreate("D:\\OUT\\ERR.TXT", 0) : out;
            Fforce(0, (short)in), Fforce(1, (short)out), Fforce(2, (short)err);
            long code = Pexec(0, prog, tail, env);
            char r[32];
            snprintf(r, sizeof(r), "%ld\r\n", code);
            f = Fcreate("D:\\OUT\\RESULT.TXT", 0);
            Fwrite((short)f, (long)strlen(r), r);
            Fclose((short)f);
            break;                          /* (one program a boot: its handles are not put back) */
        }
    }
    Supexec(shutdown_now);
    return 0;
}
