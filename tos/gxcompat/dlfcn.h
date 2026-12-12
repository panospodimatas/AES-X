/* AES-X A12: no shared libraries on Atari TOS -- dlopen none (a Declare's library: Basic's error 53, File not
 * found), dlopen(NULL) the program's basepage.  (tos\build.py: its gx libraries.)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESX_TOS_DLFCN_H
#define AESX_TOS_DLFCN_H
#define RTLD_LAZY   1
#define RTLD_NOW    2
#define RTLD_GLOBAL 0x100
#define RTLD_LOCAL  0
void *dlopen(const char *file, int mode);
void *dlsym(void *handle, const char *name);
int dlclose(void *handle);
char *dlerror(void);
#endif
