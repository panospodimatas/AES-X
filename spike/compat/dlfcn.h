/* <dlfcn.h> over LoadLibrary. */
#ifndef AESVCL_WIN_DLFCN_H
#define AESVCL_WIN_DLFCN_H
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>
#define RTLD_NOW 0
#define RTLD_LAZY 0
static inline void *dlopen(const char *n, int f) { (void)f; return (void *)LoadLibraryA(n); }
static inline void *dlsym(void *h, const char *s) { return (void *)GetProcAddress((HMODULE)h, s); }
static inline int dlclose(void *h) { return FreeLibrary((HMODULE)h) ? 0 : -1; }
#endif
