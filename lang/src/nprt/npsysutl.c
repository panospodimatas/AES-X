/* gxPascal's run time: SysUtils' file handles (FileOpen, FileCreate, FileRead, FileWrite, FileSeek, FileClose,
 * FileTruncate, FileFlush, FileGetDate), the system's last error (GetLastOSError), random bytes (CreateGUID) and
 * Beep.  A handle is the C library's file descriptor on every system (Windows's too), -1 none.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#if defined(_WIN32)
#define _CRT_RAND_S
#endif
#include "nprt.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#if defined(_WIN32)
#include <io.h>
#include <share.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

/* SysUtils' fmOpen and fmShare bits */
#define FM_OPEN_MASK 0x0003
#define FM_SHARE_MASK 0x00F0
#define FM_SHARE_EXCLUSIVE 0x0010
#define FM_SHARE_DENY_WRITE 0x0020
#define FM_SHARE_DENY_READ 0x0030

static int32_t g_lasterr;

#if defined(_WIN32)
static wchar_t *i_wide(const uint8_t *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)s, -1, NULL, 0);
    wchar_t *w = malloc(sizeof(wchar_t) * (size_t)(n > 0 ? n : 1));
    if (n <= 0)
        w[0] = 0;
    else
        MultiByteToWideChar(CP_UTF8, 0, (const char *)s, -1, w, n);
    return w;
}

/* the C library's errno as Windows's error (GetLastOSError: Free Pascal's and Delphi's are Windows's) */
static void i_fail(void)
{
    DWORD e = GetLastError();
    if (e == 0)
    {
        switch (errno)
        {
        case ENOENT: e = ERROR_FILE_NOT_FOUND; break;
        case EACCES: e = ERROR_ACCESS_DENIED; break;
        case EEXIST: e = ERROR_FILE_EXISTS; break;
        case EBADF: e = ERROR_INVALID_HANDLE; break;
        case EMFILE: e = ERROR_TOO_MANY_OPEN_FILES; break;
        default: e = ERROR_GEN_FAILURE; break;
        }
    }
    g_lasterr = (int32_t)e;
}
#else
static void i_fail(void)
{
    g_lasterr = errno;
}
#endif

static int i_flags(int32_t mode)
{
    switch (mode & FM_OPEN_MASK)
    {
    case 1: return O_WRONLY;
    case 2: return O_RDWR;
    default: return O_RDONLY;
    }
}

intptr_t np_su_fileopen(uint8_t *name, int32_t mode)
{
    int fd;
#if defined(_WIN32)
    wchar_t *w = i_wide(name);
    int sh = _SH_DENYNO;
    switch (mode & FM_SHARE_MASK)
    {
    case FM_SHARE_EXCLUSIVE: sh = _SH_DENYRW; break;
    case FM_SHARE_DENY_WRITE: sh = _SH_DENYWR; break;
    case FM_SHARE_DENY_READ: sh = _SH_DENYRD; break;
    }
    SetLastError(0);
    fd = _wsopen(w, i_flags(mode) | _O_BINARY, sh);
    free(w);
#else
    fd = open((const char *)name, i_flags(mode));
#endif
    if (fd < 0)
        i_fail();
    return fd;
}

intptr_t np_su_filecreate(uint8_t *name, int32_t rights)
{
    int fd;
#if defined(_WIN32)
    wchar_t *w = i_wide(name);
    (void)rights;
    SetLastError(0);
    fd = _wsopen(w, _O_RDWR | _O_CREAT | _O_TRUNC | _O_BINARY, _SH_DENYNO, _S_IREAD | _S_IWRITE);
    free(w);
#else
    fd = open((const char *)name, O_RDWR | O_CREAT | O_TRUNC, (mode_t)(rights > 0 ? rights : 0666));
#endif
    if (fd < 0)
        i_fail();
    return fd;
}

int32_t np_su_fileread(intptr_t fd, void *buf, int32_t count)
{
    int r;
    if (count <= 0)
        return 0;
#if defined(_WIN32)
    SetLastError(0);
    r = _read((int)fd, buf, (unsigned)count);
#else
    r = (int)read((int)fd, buf, (size_t)count);
#endif
    if (r < 0)
        i_fail();
    return r;
}

int32_t np_su_filewrite(intptr_t fd, const void *buf, int32_t count)
{
    int r;
    if (count <= 0)
        return 0;
#if defined(_WIN32)
    SetLastError(0);
    r = _write((int)fd, buf, (unsigned)count);
#else
    r = (int)write((int)fd, buf, (size_t)count);
#endif
    if (r < 0)
        i_fail();
    return r;
}

int64_t np_su_fileseek(intptr_t fd, int64_t offset, int32_t origin)
{
    int64_t r;
    int how = origin == 1 ? SEEK_CUR : origin == 2 ? SEEK_END : SEEK_SET;
#if defined(_WIN32)
    SetLastError(0);
    r = _lseeki64((int)fd, offset, how);
#else
    r = (int64_t)lseek((int)fd, (off_t)offset, how);
#endif
    if (r < 0)
        i_fail();
    return r;
}

void np_su_fileclose(intptr_t fd)
{
    if (fd >= 0)
#if defined(_WIN32)
        _close((int)fd);
#else
        close((int)fd);
#endif
}

int32_t np_su_filetruncate(intptr_t fd, int64_t size)
{
    int r;
#if defined(_WIN32)
    SetLastError(0);
    r = _chsize_s((int)fd, size) == 0 ? 0 : -1;
#else
    r = ftruncate((int)fd, (off_t)size);
#endif
    if (r != 0)
        i_fail();
    return r == 0;
}

int32_t np_su_fileflush(intptr_t fd)
{
#if defined(_WIN32)
    return _commit((int)fd) == 0;
#elif defined(__MINT__) || defined(__EMSCRIPTEN__)
    (void)fd;
    return 1;
#else
    return fsync((int)fd) == 0;
#endif
}

/* a time as DOS's (Free Pascal's and Delphi's FileAge on Windows): the date in the high word, the time in the low */
static int32_t i_dostime(time_t t)
{
    struct tm m;
#if defined(_WIN32)
    if (localtime_s(&m, &t) != 0)
        return -1;
#else
    if (localtime_r(&t, &m) == NULL)
        return -1;
#endif
    if (m.tm_year < 80)
        return -1;
    return (int32_t)((uint32_t)(((m.tm_year - 80) << 9) | ((m.tm_mon + 1) << 5) | m.tm_mday) << 16 |
                     (uint32_t)((m.tm_hour << 11) | (m.tm_min << 5) | (m.tm_sec / 2)));
}

int32_t np_su_filegetdate(intptr_t fd)
{
#if defined(_WIN32)
    struct _stat64 st;
    if (_fstat64((int)fd, &st) != 0)
#else
    struct stat st;
    if (fstat((int)fd, &st) != 0)
#endif
    {
        i_fail();
        return -1;
    }
    return i_dostime((time_t)st.st_mtime);
}

/* the last call's error that failed: the run time's own, else the system's */
int32_t np_su_lastoserror(void)
{
    int32_t e = g_lasterr;
#if defined(_WIN32)
    if (e == 0)
        e = (int32_t)GetLastError();
#else
    if (e == 0)
        e = errno;
#endif
    return e;
}

void np_su_setlastoserror(int32_t code)
{
    g_lasterr = code;
#if defined(_WIN32)
    SetLastError((DWORD)code);
#else
    errno = code;
#endif
}

/* n random bytes, the system's (CreateGUID) */
void np_su_randombytes(uint8_t *buf, int32_t n)
{
    int32_t i = 0;
#if defined(_WIN32)
    while (i < n)
    {
        unsigned int r = 0;
        int k;
        if (rand_s(&r) != 0)
            r = (unsigned)rand() ^ ((unsigned)GetTickCount() << 7);
        for (k = 0; k < 4 && i < n; k++)
            buf[i++] = (uint8_t)(r >> (8 * k));
    }
#else
    static unsigned seed;
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd >= 0)
    {
        while (i < n)
        {
            ssize_t r = read(fd, buf + i, (size_t)(n - i));
            if (r <= 0)
                break;
            i += (int32_t)r;
        }
        close(fd);
    }
    if (i < n && seed == 0)
        seed = (unsigned)time(NULL) ^ ((unsigned)getpid() << 16) ^ (unsigned)(uintptr_t)&seed;
    while (i < n)
    {
        seed = seed * 1103515245u + 12345u;
        buf[i++] = (uint8_t)(seed >> 16);
    }
#endif
}

void np_su_beep(void)
{
#if defined(_WIN32)
    MessageBeep(0);
#else
    ssize_t r = write(1, "\a", 1);
    (void)r;
#endif
}
