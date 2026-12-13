/* pctest.c - a Pure C program as an ST programmer wrote one (16-bit int habits, <tos.h>), for AES-X's
 * Pure C track: the profile's int bindings of the AES and the VDI, and libtos's GEMDOS, BIOS and XBIOS.
 * Its lines are checked by purec\test.py.  Run in its own folder (it makes and removes PCTEST.* there).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <aes.h>
#include <vdi.h>
#include <tos.h>
#include <ext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long answer(void)
{
    return 42L;
}

int main(void)
{
    int ap, handle, wchar, hchar, wbox, hbox, work_in[11], work_out[57], i, drive, n, button;
    int x, y, w, h, extent[8];
    GRECT r;
    long fh, size;
    char path[256], buf[64];
    DTA dta, *old;
    DOSTIME when;
    void *p;
    unsigned int date;

    setvbuf(stdout, NULL, _IONBF, 0);      /* (each line as it comes: a test that stops shows where) */
    ap = appl_init();
    printf("PCTEST: appl_init %s\n", ap >= 0 ? "ok" : "failed");

    /* the AES and the VDI by ints */
    handle = graf_handle(&wchar, &hchar, &wbox, &hbox);
    printf("PCTEST: graf_handle %s\n", handle > 0 && wchar > 0 && hchar > 0 ? "ok" : "bad");
    for (i = 0; i < 10; i++)
        work_in[i] = 1;
    work_in[10] = 2;
    v_opnvwk(work_in, &handle, work_out);
    printf("PCTEST: v_opnvwk %s, %s\n", handle > 0 ? "ok" : "failed",
           work_out[0] > 0 && work_out[1] > 0 ? "a size" : "no size");
    vqt_extent(handle, "Pure C", extent);
    printf("PCTEST: vqt_extent %s\n", extent[2] > extent[0] && extent[5] > extent[1] ? "ok" : "bad");
    wind_get(0, WF_WORKXYWH, &x, &y, &w, &h);
    printf("PCTEST: desktop %s\n", w > 0 && h > 0 ? "ok" : "bad");
    wind_get(0, WF_WORKXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);        /* a GRECT's shorts */
    printf("PCTEST: desktop GRECT %s\n", r.g_w == w && r.g_h == h ? "same" : "differs");
    evnt_timer(50, 0);                                                  /* Pure C's two words */
    printf("PCTEST: evnt_timer ok\n");

    /* GEMDOS: the version, the drive, a file */
    printf("PCTEST: Sversion %04lx\n", (long)Sversion());
    drive = (int)Dgetdrv();
    printf("PCTEST: Dgetdrv %s\n", drive >= 0 && drive < 26 ? "ok" : "bad");
    fh = Fcreate("PCTEST.TMP", 0);
    printf("PCTEST: Fcreate %s\n", fh >= 6 ? "ok" : "failed");
    printf("PCTEST: Fwrite %ld\n", (long)Fwrite((int)fh, 12L, "Hello, TOS!\n"));
    Fclose((int)fh);
    fh = Fopen("PCTEST.TMP", FO_READ);
    n = (int)Fread((int)fh, 63L, buf);
    buf[n > 0 ? n : 0] = 0;
    printf("PCTEST: Fread %d \"%.11s\"\n", n, buf);
    size = Fseek(0L, (int)fh, 2);
    printf("PCTEST: Fseek %ld\n", size);
    Fdatime(&when, (int)fh, 0);
    printf("PCTEST: Fdatime %s\n", (when.date >> 9) + 1980 >= 2024 ? "ok" : "bad");
    Fclose((int)fh);
    printf("PCTEST: Fopen missing %ld\n", (long)Fopen("PCTEST.NO", FO_READ));

    /* Fsfirst and Fsnext in the program's own DTA */
    old = Fgetdta();
    Fsetdta(&dta);
    if (Fsfirst("PCTEST.T*", 0) == 0)
        printf("PCTEST: Fsfirst %s %lu\n", dta.d_fname, (unsigned long)dta.d_length);
    else
        printf("PCTEST: Fsfirst failed\n");
    printf("PCTEST: Fsnext %ld\n", (long)Fsnext());
    Fsetdta(old);

    /* rename, attributes, delete */
    printf("PCTEST: Frename %ld\n", (long)Frename(0, "PCTEST.TMP", "PCTEST2.TMP"));
    printf("PCTEST: Fattrib %ld\n", (long)Fattrib("PCTEST2.TMP", 1, FA_READONLY) & FA_READONLY);
    printf("PCTEST: Fdelete read-only %ld\n", (long)Fdelete("PCTEST2.TMP"));
    Fattrib("PCTEST2.TMP", 1, 0);
    printf("PCTEST: Fdelete %ld\n", (long)Fdelete("PCTEST2.TMP"));

    /* folders */
    printf("PCTEST: Dcreate %ld\n", (long)Dcreate("PCTESTD"));
    Dsetpath("PCTESTD");
    Dgetpath(path, 0);
    printf("PCTEST: Dgetpath %s\n",
           strlen(path) > 8 && stricmp(path + strlen(path) - 8, "\\pctestd") == 0 ? "ok" : path);
    Dsetpath("..");
    printf("PCTEST: Ddelete %ld\n", (long)Ddelete("PCTESTD"));

    /* memory */
    p = Malloc(1000L);
    printf("PCTEST: Malloc %s, largest %s\n", p ? "ok" : "failed", (long)Malloc(-1L) > 100000L ? "ok" : "small");
    printf("PCTEST: Mfree %ld\n", (long)Mfree(p));

    /* the date, the BIOS, the XBIOS */
    date = (unsigned int)Tgetdate();
    printf("PCTEST: Tgetdate %s\n", (date >> 9) + 1980 >= 2024 ? "ok" : "bad");
    printf("PCTEST: Random %s\n", (unsigned long)Random() <= 0xFFFFFFUL ? "24 bits" : "too wide");
    printf("PCTEST: Kbshift %s\n", Kbshift(-1) >= 0 ? "ok" : "bad");
    printf("PCTEST: Supexec %ld\n", (long)Supexec(answer));
    printf("PCTEST: Super %ld\n", (long)Super(0L));
    printf("PCTEST: Getrez %ld\n", (long)Getrez());
    printf("PCTEST: Physbase %s\n", Physbase() ? "an address" : "none");
    printf("PCTEST: Getcookie %d\n", Getcookie(0x5F414B50L, NULL));
    printf("PCTEST: Keytbl %s\n", ((KEYTAB *)Keytbl(-1L, -1L, -1L))->unshift[0x1E] == 'a' ? "us" : "other");
    printf("PCTEST: Floprd %ld\n", (long)Floprd(buf, 0L, 0, 1, 0, 0, 1));

    /* the command line, as Pure C's startup gave it */
    printf("PCTEST: cmdline %d \"%s\"\n", _BasPag->p_cmdlin[0], _BasPag->p_cmdlin + 1);

    /* Pure C's <ext.h> */
    itoa(-123, buf, 10);
    printf("PCTEST: itoa %s, stricmp %d, max %d\n", buf, stricmp("ABC", "abc"), max(3, 7));

    /* Pexec: a child, its exit code */
    printf("PCTEST: Pexec %ld\n", (long)Pexec(0, "C:\\Windows\\System32\\cmd.exe", "\011/c exit 3", NULL));

    /* an alert, its button (an event wait first: purec\test.py's script runs in one, and queues the answer) */
    evnt_timer(400, 0);
    button = form_alert(1, "[1][Pure C on AES-X][ OK ]");
    printf("PCTEST: form_alert %d\n", button);

    v_clsvwk(handle);
    appl_exit();
    printf("PCTEST done\n");
    return 0;
}
