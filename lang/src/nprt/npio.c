/* gxPascal's run time: a file's three times, its size and its attributes, known folders (IOUtils, SysUtils' FileSetAttr
 * and FileSetDate) and a clock finer than a millisecond (Diagnostics' TStopwatch).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "nprt.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#include <shlobj.h>
#else
#include <unistd.h>
#include <utime.h>
#endif

/* SysUtils' attributes */
#define FA_READONLY 0x01
#define FA_HIDDEN 0x02
#define FA_DIRECTORY 0x10
#define FA_NORMAL 0x80
#define FA_SYMLINK 0x400

#if defined(_WIN32)

static wchar_t *i_wide(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = malloc(sizeof(wchar_t) * (size_t)(n > 0 ? n : 1));
    if (n <= 0)
        w[0] = 0;
    else
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}

/* 100 ns since 1601 to milliseconds since 1970, and back */
static int64_t i_ms(const FILETIME *t)
{
    int64_t v = ((int64_t)t->dwHighDateTime << 32) | t->dwLowDateTime;
    return v / 10000 - 11644473600000LL;
}

static FILETIME i_ft(int64_t ms)
{
    FILETIME t;
    int64_t v = (ms + 11644473600000LL) * 10000;
    t.dwLowDateTime = (DWORD)v;
    t.dwHighDateTime = (DWORD)(v >> 32);
    return t;
}

/* made, last read, last written (UTC, milliseconds since 1970), the size and the attributes; 0, or -1: no such file */
int32_t np_io_info(uint8_t *name, int64_t *times, int64_t *size, int32_t *attr)
{
    WIN32_FILE_ATTRIBUTE_DATA d;
    wchar_t *w = i_wide((const char *)name);
    BOOL ok = GetFileAttributesExW(w, GetFileExInfoStandard, &d);
    free(w);
    if (!ok)
        return -1;
    times[0] = i_ms(&d.ftCreationTime);
    times[1] = i_ms(&d.ftLastAccessTime);
    times[2] = i_ms(&d.ftLastWriteTime);
    *size = ((int64_t)d.nFileSizeHigh << 32) | d.nFileSizeLow;
    *attr = (int32_t)d.dwFileAttributes;
    return 0;
}

int32_t np_io_settime(uint8_t *name, int32_t which, int64_t ms)
{
    wchar_t *w = i_wide((const char *)name);
    FILETIME t = i_ft(ms);
    HANDLE h = CreateFileW(w, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    BOOL ok;
    free(w);
    if (h == INVALID_HANDLE_VALUE)
        return (int32_t)GetLastError();
    ok = SetFileTime(h, which == 0 ? &t : NULL, which == 1 ? &t : NULL, which == 2 ? &t : NULL);
    CloseHandle(h);
    return ok ? 0 : (int32_t)GetLastError();
}

int32_t np_io_setattr(uint8_t *name, int32_t attr)
{
    wchar_t *w = i_wide((const char *)name);
    BOOL ok = SetFileAttributesW(w, attr == 0 ? FILE_ATTRIBUTE_NORMAL : (DWORD)attr);
    free(w);
    return ok ? 0 : (int32_t)GetLastError();
}

/* 0 the user's documents, 1 pictures, 2 music, 3 movies, 4 downloads, 5 the user's folder of settings, 6 all users' */
GxStr np_io_folder(int32_t which)
{
    static const int IDS[] = {CSIDL_PERSONAL, CSIDL_MYPICTURES, CSIDL_MYMUSIC, CSIDL_MYVIDEO, -1, CSIDL_APPDATA, CSIDL_COMMON_APPDATA, CSIDL_LOCAL_APPDATA, CSIDL_PROFILE, CSIDL_LOCAL_APPDATA};
    wchar_t w[MAX_PATH * 2];
    char s[MAX_PATH * 6];
    if (which < 0 || which > 9)
        return NULL;
    if (which == 4)
    {
        if (SHGetFolderPathW(NULL, CSIDL_PROFILE, NULL, 0, w) != S_OK)
            return NULL;
        wcscat(w, L"\\Downloads");
    }
    else if (SHGetFolderPathW(NULL, IDS[which], NULL, 0, w) != S_OK)
        return NULL;
    if (WideCharToMultiByte(CP_UTF8, 0, w, -1, s, (int)sizeof(s), NULL, NULL) <= 0)
        return NULL;
    return gx_snew(s, (int32_t)strlen(s));
}

/* now, in milliseconds from 1970 on, UTC */
int64_t np_io_utc(void)
{
    FILETIME f;
    GetSystemTimeAsFileTime(&f);
    return i_ms(&f);
}

int64_t np_io_clock(void)
{
    LARGE_INTEGER c, f;
    QueryPerformanceCounter(&c);
    QueryPerformanceFrequency(&f);
    return (c.QuadPart / f.QuadPart) * 10000000 + (c.QuadPart % f.QuadPart) * 10000000 / f.QuadPart;
}

#else

int32_t np_io_info(uint8_t *name, int64_t *times, int64_t *size, int32_t *attr)
{
    struct stat st;
    const char *base = strrchr((const char *)name, '/');
    if (stat((const char *)name, &st) != 0)
        return -1;
    base = base != NULL ? base + 1 : (const char *)name;
    times[0] = (int64_t)st.st_ctime * 1000;
    times[1] = (int64_t)st.st_atime * 1000;
    times[2] = (int64_t)st.st_mtime * 1000;
    if (times[2] < times[0])
        times[0] = times[2];
    *size = (int64_t)st.st_size;
    *attr = (S_ISDIR(st.st_mode) ? FA_DIRECTORY : 0) | ((st.st_mode & 0200) == 0 ? FA_READONLY : 0);
    if (base[0] == '.' && base[1] != '\0' && strcmp(base, "..") != 0)
        *attr |= FA_HIDDEN;
#if defined(S_ISLNK) && !defined(__MINT__)
    {
        struct stat ls;
        if (lstat((const char *)name, &ls) == 0 && S_ISLNK(ls.st_mode))
            *attr |= FA_SYMLINK;
    }
#endif
    if (*attr == 0)
        *attr = FA_NORMAL;
    return 0;
}

int32_t np_io_settime(uint8_t *name, int32_t which, int64_t ms)
{
    struct stat st;
    struct utimbuf t;
    if (stat((const char *)name, &st) != 0)
        return errno;
    t.actime = st.st_atime;
    t.modtime = st.st_mtime;
    /* when it was made is the system's own here */
    if (which == 0)
        return 0;
    if (which == 1)
        t.actime = (time_t)(ms / 1000);
    else
        t.modtime = (time_t)(ms / 1000);
    return utime((const char *)name, &t) == 0 ? 0 : errno;
}

int32_t np_io_setattr(uint8_t *name, int32_t attr)
{
    struct stat st;
    mode_t m;
    if (stat((const char *)name, &st) != 0)
        return errno;
    m = st.st_mode & 07777;
    m = (attr & FA_READONLY) != 0 ? (mode_t)(m & ~(mode_t)0222) : (mode_t)(m | 0200);
    return chmod((const char *)name, m) == 0 ? 0 : errno;
}

GxStr np_io_folder(int32_t which)
{
    static const char *const SUB[] = {"/Documents", "/Pictures", "/Music", "/Videos", "/Downloads", "/.config", NULL, "/.local/share", "", "/.cache"};
    const char *home = getenv("HOME");
    char s[1024];
    if (which < 0 || which > 9)
        return NULL;
    if (which == 6)
        return gx_snew("/usr/share", 10);
    if (home == NULL || strlen(home) > sizeof(s) - 32)
        return NULL;
    strcpy(s, home);
    if (strcmp(s, "/") == 0 && which != 8)
        s[0] = '\0';
    strcat(s, SUB[which]);
    return gx_snew(s, (int32_t)strlen(s));
}

int64_t np_io_utc(void)
{
#if defined(__MINT__)
    return (int64_t)time(NULL) * 1000;
#else
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
}

int64_t np_io_clock(void)
{
#if defined(__MINT__)
    return np_tickcount() * 10000;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 10000000 + ts.tv_nsec / 100;
#endif
}

#endif

/* a UTC time as this computer's clock shows it on that day (its summer time then, not now's), and back */
int64_t np_io_local(int64_t ms, int32_t toutc)
{
    int64_t rest = ((ms % 1000) + 1000) % 1000;
#if defined(_WIN32)
    FILETIME f = i_ft(ms - rest), g;
    SYSTEMTIME s, l;
    FileTimeToSystemTime(&f, &s);
    if (toutc)
        TzSpecificLocalTimeToSystemTime(NULL, &s, &l);
    else
        SystemTimeToTzSpecificLocalTime(NULL, &s, &l);
    SystemTimeToFileTime(&l, &g);
    return i_ms(&g) + rest;
#else
    int64_t secs = (ms - rest) / 1000, era = 0;
    time_t t;
    struct tm g, l;
    /* 32 bits end in 2038 (TOS): the same day 28 years on or back, as often as it takes (its summer time is the same) */
    for (; sizeof(time_t) < 8 && secs + era < 86400; era += 10227 * 86400LL)
        ;
    for (; sizeof(time_t) < 8 && secs + era > 0x7fffffffLL - 2 * 86400; era -= 10227 * 86400LL)
        ;
    t = (time_t)(secs + era);
    g = *gmtime(&t);
    if (toutc)
    {
        l = g;
        l.tm_isdst = -1;
        return ((int64_t)mktime(&l) - era) * 1000 + rest;
    }
    l = *localtime(&t);
    {
        /* the same moment's two calendars: their difference in seconds */
        int64_t days = l.tm_yday - g.tm_yday;
        if (l.tm_year != g.tm_year)
            days = l.tm_year > g.tm_year ? 1 : -1;
        return ms + ((days * 24 + l.tm_hour - g.tm_hour) * 3600LL + (l.tm_min - g.tm_min) * 60LL + (l.tm_sec - g.tm_sec)) * 1000;
    }
#endif
}

/* a file copied with its time and rights; 0, or the system's error */
int32_t np_io_copy(uint8_t *from, uint8_t *to, int32_t overwrite)
{
#if defined(_WIN32)
    wchar_t *a = i_wide((const char *)from), *b = i_wide((const char *)to);
    int32_t e = CopyFileW(a, b, overwrite ? FALSE : TRUE) ? 0 : (int32_t)GetLastError();
    free(a);
    free(b);
    return e;
#else
    FILE *f, *t;
    struct stat st, sd;
    struct utimbuf ut;
    char *buf;
    size_t n;
    int32_t e = 0;
    if (stat((const char *)from, &st) != 0)
        return errno;
    if (S_ISDIR(st.st_mode))
        return EISDIR;
    if (stat((const char *)to, &sd) == 0)
    {
        if (!overwrite)
            return EEXIST;
#if !defined(__MINT__)
        /* onto itself: it would be empty */
        if (sd.st_dev == st.st_dev && sd.st_ino == st.st_ino)
            return 0;
#endif
    }
    f = fopen((const char *)from, "rb");
    if (f == NULL)
        return errno;
    t = fopen((const char *)to, "wb");
    if (t == NULL)
    {
        e = errno;
        fclose(f);
        return e;
    }
    buf = malloc(32768);
    while (buf != NULL && (n = fread(buf, 1, 32768, f)) > 0)
    {
        if (fwrite(buf, 1, n, t) != n)
        {
            e = errno != 0 ? errno : EIO;
            break;
        }
    }
    if (buf == NULL)
        e = ENOMEM;
    else if (e == 0 && ferror(f))
        e = EIO;
    free(buf);
    fclose(f);
    if (fclose(t) != 0 && e == 0)
        e = errno != 0 ? errno : EIO;
    if (e != 0)
    {
        remove((const char *)to);
        return e;
    }
    chmod((const char *)to, st.st_mode & 0777);
    ut.actime = st.st_atime;
    ut.modtime = st.st_mtime;
    utime((const char *)to, &ut);
    return 0;
#endif
}
