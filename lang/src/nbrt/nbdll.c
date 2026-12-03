/*
 * AES Everywhere
 * nbrt: Declare, the functions of DLLs
 *
 * A Declare's C wrapper (made by the compiler) finds its function on the first
 * call and keeps it; the DLL stays loaded. Strings go ByVal as VB6 sends them:
 * a copy in the ANSI code page, whose bytes come back into the variable after
 * the call (GetWindowTextA writes into Space$(255)). Err.LastDllError is
 * GetLastError() right after the last call.
 *
 * On Linux a Declare's Lib is a shared library (dlopen: "libc.so.6", or a name
 * without ".so", which gets it), Err.LastDllError is errno, and the ANSI copy
 * is the string's own bytes: Linux's code page is UTF-8.
 */

#include "nbrt.h"
#include "nbrt.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#include <errno.h>
#endif

static int32_t i_LASTDLL = 0;

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)

void *nb_dllproc(void **cache, const char *lib, const char *name)
{
    if (*cache == NULL)
    {
        WCHAR wlib[MAX_PATH];
        HMODULE dll = NULL;
        FARPROC func = NULL;
        char msg[512];
        /* Without an extension Windows adds .dll */
        if (MultiByteToWideChar(CP_UTF8, 0, lib, -1, wlib, MAX_PATH) > 0)
            dll = LoadLibraryW(wlib);
        if (dll == NULL)
        {
            snprintf(msg, sizeof(msg), "File not found: %s", lib);
            nb_errtext(53, msg);
        }
        /* Alias "#12": by its ordinal */
        func = name[0] == '#' ? GetProcAddress(dll, MAKEINTRESOURCEA(atoi(name + 1))) : GetProcAddress(dll, name);
        if (func == NULL)
        {
            snprintf(msg, sizeof(msg), "Can't find DLL entry point %s in %s", name, lib);
            nb_errtext(453, msg);
        }
        *cache = (void *)func;
    }
    return *cache;
}

/*---------------------------------------------------------------------------*/

void nb_dllerr(void)
{
    i_LASTDLL = (int32_t)GetLastError();
}

/*---------------------------------------------------------------------------*/

int32_t nb_lastdllerr(void)
{
    return i_LASTDLL;
}

/*---------------------------------------------------------------------------*/

/* The ANSI copy, its byte length in front of it, for nb_unansi() */
char *nb_ansi(NBStr s)
{
    int32_t wn = 0, an = 0;
    WCHAR *w = NULL;
    char *block = NULL;
    if (s != NULL && s->len > 0)
    {
        wn = MultiByteToWideChar(CP_UTF8, 0, s->s, s->len, NULL, 0);
        w = malloc(sizeof(WCHAR) * (size_t)(wn + 1));
        MultiByteToWideChar(CP_UTF8, 0, s->s, s->len, w, wn);
        an = WideCharToMultiByte(CP_ACP, 0, w, wn, NULL, 0, NULL, NULL);
    }
    block = malloc(sizeof(int32_t) + (size_t)an + 1);
    memcpy(block, &an, sizeof(int32_t));
    if (an > 0)
        WideCharToMultiByte(CP_ACP, 0, w, wn, block + sizeof(int32_t), an, NULL, NULL);
    block[sizeof(int32_t) + (size_t)an] = '\0';
    free(w);
    return block + sizeof(int32_t);
}

/*---------------------------------------------------------------------------*/

void nb_ansifix(char *dst, NBStr s, int32_t n)
{
    char *a = nb_ansi(s);
    int32_t an;
    memcpy(&an, a - sizeof(int32_t), sizeof(int32_t));
    memset(dst, 0, (size_t)n);
    memcpy(dst, a, (size_t)(an < n ? an : n));
    free(a - sizeof(int32_t));
}

/*---------------------------------------------------------------------------*/

void nb_unansifix(NBStr *s, const char *src, int32_t n)
{
    char *block = malloc(sizeof(int32_t) + (size_t)n + 1);
    memcpy(block, &n, sizeof(int32_t));
    memcpy(block + sizeof(int32_t), src, (size_t)n);
    block[sizeof(int32_t) + (size_t)n] = '\0';
    nb_unansi(s, block + sizeof(int32_t));
    nb_sfixed(s, n);
}

/*---------------------------------------------------------------------------*/

NBStr nb_ansi2s(NBArray *bytes)
{
    NBStr r = NULL;
    int32_t n;
    char *block;
    if (bytes == NULL || bytes->ndims == 0)
        return NULL;
    if (bytes->type != NBT_BYTE)
        nb_err(13);
    n = bytes->dim[0].count;
    block = malloc(sizeof(int32_t) + (size_t)n + 1);
    memcpy(block, &n, sizeof(int32_t));
    memcpy(block + sizeof(int32_t), bytes->data, (size_t)n);
    block[sizeof(int32_t) + (size_t)n] = '\0';
    nb_unansi(&r, block + sizeof(int32_t));
    return r;
}

/*---------------------------------------------------------------------------*/

NBArray *nb_s2ansi(NBStr s)
{
    char *a = nb_ansi(s);
    int32_t an;
    NBArray *r;
    memcpy(&an, a - sizeof(int32_t), sizeof(int32_t));
    r = i_anew(NBT_BYTE, 1, 0, an);
    if (an > 0)
        memcpy(r->data, a, (size_t)an);
    free(a - sizeof(int32_t));
    return r;
}

/*---------------------------------------------------------------------------*/

/* The bytes of the copy back into *s, as many as went out (NULs too), and the copy freed */
void nb_unansi(NBStr *s, char *ansi)
{
    char *block = ansi - sizeof(int32_t);
    int32_t an = 0, wn = 0, un = 0;
    WCHAR *w = NULL;
    char *u = NULL;
    NBStr str = NULL;
    memcpy(&an, block, sizeof(int32_t));
    if (an > 0)
    {
        wn = MultiByteToWideChar(CP_ACP, 0, ansi, an, NULL, 0);
        w = malloc(sizeof(WCHAR) * (size_t)(wn + 1));
        MultiByteToWideChar(CP_ACP, 0, ansi, an, w, wn);
        un = WideCharToMultiByte(CP_UTF8, 0, w, wn, NULL, 0, NULL, NULL);
        u = malloc((size_t)un + 1);
        WideCharToMultiByte(CP_UTF8, 0, w, wn, u, un, NULL, NULL);
        str = nb_snew(u, un);
        free(u);
        free(w);
    }
    nb_smove(s, &str);
    free(block);
}

#else

void *nb_dllproc(void **cache, const char *lib, const char *name)
{
    if (*cache == NULL)
    {
        void *so = NULL, *func = NULL;
        char path[512], msg[512];
        /* Without ".so" in its name, as Windows adds .dll */
        if (strstr(lib, ".so") == NULL)
            snprintf(path, sizeof(path), "%s.so", lib);
        else
            snprintf(path, sizeof(path), "%s", lib);
        so = dlopen(path, RTLD_NOW);
        if (so == NULL)
        {
            snprintf(msg, sizeof(msg), "File not found: %s", lib);
            nb_errtext(53, msg);
        }
        func = name[0] == '#' ? NULL : dlsym(so, name);
        if (func == NULL)
        {
            snprintf(msg, sizeof(msg), "Can't find DLL entry point %s in %s", name, lib);
            nb_errtext(453, msg);
        }
        *cache = func;
    }
    return *cache;
}

/*---------------------------------------------------------------------------*/

void nb_dllerr(void)
{
    i_LASTDLL = (int32_t)errno;
}

/*---------------------------------------------------------------------------*/

int32_t nb_lastdllerr(void)
{
    return i_LASTDLL;
}

/*---------------------------------------------------------------------------*/

/* The copy (the string's UTF-8 bytes), its byte length in front of it, for nb_unansi() */
char *nb_ansi(NBStr s)
{
    int32_t an = s != NULL ? s->len : 0;
    char *block = malloc(sizeof(int32_t) + (size_t)an + 1);
    memcpy(block, &an, sizeof(int32_t));
    if (an > 0)
        memcpy(block + sizeof(int32_t), s->s, (size_t)an);
    block[sizeof(int32_t) + (size_t)an] = '\0';
    return block + sizeof(int32_t);
}

/*---------------------------------------------------------------------------*/

void nb_ansifix(char *dst, NBStr s, int32_t n)
{
    char *a = nb_ansi(s);
    int32_t an;
    memcpy(&an, a - sizeof(int32_t), sizeof(int32_t));
    memset(dst, 0, (size_t)n);
    memcpy(dst, a, (size_t)(an < n ? an : n));
    free(a - sizeof(int32_t));
}

/*---------------------------------------------------------------------------*/

void nb_unansifix(NBStr *s, const char *src, int32_t n)
{
    char *block = malloc(sizeof(int32_t) + (size_t)n + 1);
    memcpy(block, &n, sizeof(int32_t));
    memcpy(block + sizeof(int32_t), src, (size_t)n);
    block[sizeof(int32_t) + (size_t)n] = '\0';
    nb_unansi(s, block + sizeof(int32_t));
    nb_sfixed(s, n);
}

/*---------------------------------------------------------------------------*/

NBStr nb_ansi2s(NBArray *bytes)
{
    NBStr r = NULL;
    int32_t n;
    char *block;
    if (bytes == NULL || bytes->ndims == 0)
        return NULL;
    if (bytes->type != NBT_BYTE)
        nb_err(13);
    n = bytes->dim[0].count;
    block = malloc(sizeof(int32_t) + (size_t)n + 1);
    memcpy(block, &n, sizeof(int32_t));
    memcpy(block + sizeof(int32_t), bytes->data, (size_t)n);
    block[sizeof(int32_t) + (size_t)n] = '\0';
    nb_unansi(&r, block + sizeof(int32_t));
    return r;
}

/*---------------------------------------------------------------------------*/

NBArray *nb_s2ansi(NBStr s)
{
    char *a = nb_ansi(s);
    int32_t an;
    NBArray *r;
    memcpy(&an, a - sizeof(int32_t), sizeof(int32_t));
    r = i_anew(NBT_BYTE, 1, 0, an);
    if (an > 0)
        memcpy(r->data, a, (size_t)an);
    free(a - sizeof(int32_t));
    return r;
}

/*---------------------------------------------------------------------------*/

/* The bytes of the copy back into *s, as many as went out (NULs too), and the copy freed */
void nb_unansi(NBStr *s, char *ansi)
{
    char *block = ansi - sizeof(int32_t);
    int32_t an = 0;
    NBStr str = NULL;
    memcpy(&an, block, sizeof(int32_t));
    if (an > 0)
        str = nb_snew(ansi, an);
    nb_smove(s, &str);
    free(block);
}

#endif
