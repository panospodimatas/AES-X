/* tos_posix.c - AESXCL for Linux and the BSDs (A8, L1): the few TOS calls libvdi makes, on POSIX's.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * As web\gemsys_web.c's and spike\gemsys_win.c's: a font folder searched (Fsetdta, Fsfirst, Fsnext; its pattern's case
 * ignored, as on a FAT disk), no MOUSE: device (Fopen), no shared libraries (Slbopen), the shift keys as the shell's
 * last event had them (Kbshift: axl_set_shift); the basepage (_base) libaes's shel_read reads the command line from.
 * The rest of gemsys.h is GemX's own gemsys.c, which is Linux's already (its calls to GEM.PRG linux\aes_x11.c's). */
#include <dirent.h>
#include <fnmatch.h>
#include <poll.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include "osbind.h"
#include "mintbind.h"
#include "basepage.h"

/* the basepage: its command line GEM's (a length byte, then the arguments, blanks between), from the program's argv
 * (a constructor's arguments, as the C library calls it, on Linux and the BSDs) */
static BASEPAGE page_base;
BASEPAGE *_base = &page_base;

__attribute__((constructor)) static void base_init(int argc, char **argv)
{
    char *c = page_base.p_cmdlin;
    int n = 0;
    for (int i = 1; i < argc && argv; i++)
        n += snprintf(c + 1 + n, n < 125 ? (size_t)(126 - n) : 1, "%s%s", i > 1 ? " " : "", argv[i]);
    if (n > 125)
        n = 125;
    c[0] = (char)n;
    c[1 + n] = 0;
    page_base.p_dta = c;
}

static _DTA *g_dta;
static DIR *g_dir;
static char g_dirname[256], g_pat[96];

void Fsetdta(_DTA *dta) { g_dta = dta; }

long Fsnext(void)
{
    struct dirent *e;
    while (g_dir && (e = readdir(g_dir)) != NULL) {
        if (e->d_name[0] == '.' || fnmatch(g_pat, e->d_name, FNM_CASEFOLD))
            continue;
        memset(g_dta, 0, sizeof(*g_dta));
        snprintf(g_dta->dta_name, sizeof(g_dta->dta_name), "%s", e->d_name);
        return 0;
    }
    return -49;                                 /* ENMFIL */
}

long Fsfirst(const char *pattern, int attr)
{
    (void)attr;
    if (g_dir)
        closedir(g_dir);
    const char *slash = strrchr(pattern, '/');
    snprintf(g_dirname, sizeof(g_dirname), "%.*s", slash ? (int)(slash - pattern) : 1, slash ? pattern : ".");
    snprintf(g_pat, sizeof(g_pat), "%s", slash ? slash + 1 : pattern);
    g_dir = opendir(g_dirname[0] ? g_dirname : "/");
    if (!g_dir)
        return -33;                             /* EFILNF */
    return Fsnext() ? -33 : 0;
}

long Fopen(const char *name, int mode) { (void)name; (void)mode; return -33; }   /* (no MOUSE: device) */
long Fread(int h, long n, void *buf) { (void)h; (void)n; (void)buf; return -1; }
long Fclose(int h) { (void)h; return 0; }
long Fselect(unsigned short ms, long *r, long *w, long *x)
{
    (void)r; (void)w; (void)x;
    poll(NULL, 0, ms);
    return 0;
}

static long g_shift;                            /* the shift keys, as the shell's last event had them */
void axl_set_shift(long s) { g_shift = s; }
long Kbshift(int mode) { (void)mode; return g_shift; }

long Setexc(int vec, long addr) { (void)vec; (void)addr; return 0; }
long Slbopen(const char *name, const char *path, long v, SHARED_LIB *sl, SLB_EXEC *fn)
{
    (void)name; (void)path; (void)v; (void)sl; (void)fn;
    return -33;
}
long Slbclose(SHARED_LIB sl) { (void)sl; return 0; }
long Syield(void) { sched_yield(); return 0; }
long Sremote(int op, void *p, long a, long b) { (void)op; (void)p; (void)a; (void)b; return 0; }
long Crawio(long w) { (void)w; return 0; }

/* the cookie jar: GemX's gemsys.c keeps the keyboard's layout ('_AKP') and the IDT ('_IDT') there -- the
 * program's own here, a few cookies (MiNT's Ssystem: S_GETCOOKIE 8, the value at arg2; S_SETCOOKIE 9) */
static struct { long id, value; } g_jar[16];

long Ssystem(int mode, long arg1, long arg2)
{
    for (int i = 0; i < (int)(sizeof(g_jar) / sizeof(g_jar[0])); i++) {
        if (mode == 8 && g_jar[i].id == arg1) {
            if (arg2)
                *(long *)arg2 = g_jar[i].value;
            return 0;
        }
        if (mode == 9 && (g_jar[i].id == arg1 || !g_jar[i].id)) {
            g_jar[i].id = arg1, g_jar[i].value = arg2;
            return 0;
        }
    }
    return -1;                                  /* (not there; the jar full) */
}
