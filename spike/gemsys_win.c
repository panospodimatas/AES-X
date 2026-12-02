/* AESVCL spike: what libvdi asks of the system, for Windows, in one process, with no server.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gemsys.h"
#include "osbind.h"
#include "mintbind.h"

/* ---- no server, no GEMVDI: shared memory by name is "not there"; the font folder is ours ---- */
void *gemsys_shm_open(const char *name, size_t *size) { (void)name; (void)size; return NULL; }
void  gemsys_shm_close(void *addr) { (void)addr; }

/* ---- the TOS calls ---- */
static _DTA *g_dta;
static HANDLE g_find = INVALID_HANDLE_VALUE;
static void dta_fill(const WIN32_FIND_DATAA *d)
{
    memset(g_dta, 0, sizeof(*g_dta));
    g_dta->dta_size = d->nFileSizeLow;
    snprintf(g_dta->dta_name, sizeof(g_dta->dta_name), "%s", d->cFileName);
}
void Fsetdta(_DTA *dta) { g_dta = dta; }
long Fsfirst(const char *pattern, int attr)
{
    (void)attr;
    WIN32_FIND_DATAA d;
    if (g_find != INVALID_HANDLE_VALUE) FindClose(g_find);
    g_find = FindFirstFileA(pattern, &d);
    if (g_find == INVALID_HANDLE_VALUE) return -33;
    dta_fill(&d); return 0;
}
long Fsnext(void)
{
    WIN32_FIND_DATAA d;
    if (g_find == INVALID_HANDLE_VALUE || !FindNextFileA(g_find, &d)) return -49;
    dta_fill(&d); return 0;
}
long Fopen(const char *name, int mode) { (void)name; (void)mode; return -33; }   /* no MOUSE: device */
long Fread(int h, long n, void *buf) { (void)h; (void)n; (void)buf; return -1; }
long Fclose(int h) { (void)h; return 0; }
long Fselect(unsigned short ms, long *r, long *w, long *x) { (void)r; (void)w; (void)x; Sleep(ms); return 0; }
long Kbshift(int mode)
{
    (void)mode;
    long s = 0;
    if (GetKeyState(VK_RSHIFT) & 0x8000) s |= 1;
    if (GetKeyState(VK_LSHIFT) & 0x8000) s |= 2;
    if (GetKeyState(VK_CONTROL) & 0x8000) s |= 4;
    if (GetKeyState(VK_MENU) & 0x8000) s |= 8;
    return s;
}
long Setexc(int vec, long addr) { (void)vec; (void)addr; return 0; }
long Slbopen(const char *name, const char *path, long v, SHARED_LIB *sl, SLB_EXEC *fn) { (void)name; (void)path; (void)v; (void)sl; (void)fn; return -33; }
long Slbclose(SHARED_LIB sl) { (void)sl; return 0; }



extern void aesw_pump(void);
long Syield(void) { aesw_pump(); Sleep(1); return 0; }

/* no remote viewer; no console key (the Windows window's keys come through aes_win.c) */
long Sremote(int op, void *p, long a, long b) { (void)op; (void)p; (void)a; (void)b; return 0; }
long Crawio(long w) { (void)w; return 0; }
