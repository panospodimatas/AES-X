/* Forced into every libvdi / libaes file: the few POSIX differences of mingw-w64. */
#ifndef AESVCL_WIN_POSIX_H
#define AESVCL_WIN_POSIX_H
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <locale.h>
long Syield(void);
#define mkdir(p, m) _mkdir(p)
#define setenv(n, v, o) _putenv_s((n), (v))
#ifndef LC_MESSAGES
#define LC_MESSAGES LC_CTYPE    /* Windows has no message catalogue category; the language comes later */
#endif
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#endif
#endif
