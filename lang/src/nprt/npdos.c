/*
 * AES-X
 * nprt: what Turbo Pascal's Dos unit asks of the system (rtl/dos.pas declares these
 * as its externals; their C types are the ones gxPascal gives those declarations),
 * and System's GetDir, ChDir, MkDir and RmDir. Names are UTF-8 C strings; the
 * results the DOS error codes (2 file not found, 3 path not found, 18 no more files).
 * Windows: its wide-character calls; Linux and GemX: POSIX.
 */

#include "nprt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <direct.h>
#include <windows.h>
#else
#include <dirent.h>
#include <errno.h>
#include <fnmatch.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

/* DOS's attributes */
#define i_READONLY 0x01
#define i_HIDDEN 0x02
#define i_SYSFILE 0x04
#define i_VOLUMEID 0x08
#define i_DIRECTORY 0x10
#define i_ARCHIVE 0x20

#if !defined(_WIN32)
/* a time as DOS packs it: date in the high word, time in the low one (Windows: FileTimeToDosDateTime) */
static int32_t i_dostime(const struct tm *t)
{
    uint32_t d = (uint32_t)(((t->tm_year - 80) & 127) << 9 | ((t->tm_mon + 1) << 5) | t->tm_mday);
    uint32_t h = (uint32_t)((t->tm_hour << 11) | (t->tm_min << 5) | (t->tm_sec / 2));
    return (int32_t)((d << 16) | h);
}
#endif

static void i_copy(uint8_t *dst, const char *src, size_t max)
{
    size_t n = strlen(src);
    if (n >= max)
        n = max - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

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

static void i_narrow(const wchar_t *w, uint8_t *out, int max)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, (char *)out, max, NULL, NULL);
    if (n <= 0)
        out[0] = 0;
    out[max - 1] = 0;
}

typedef struct
{
    HANDLE h;
    int32_t attr;
} Find;

static int32_t i_winerr(void)
{
    DWORD e = GetLastError();
    return e == ERROR_FILE_NOT_FOUND ? 2 : e == ERROR_PATH_NOT_FOUND ? 3 : e == ERROR_NO_MORE_FILES ? 18 : e == ERROR_ACCESS_DENIED ? 5 : (int32_t)e;
}

/* the found entry, if the attributes asked for take it: 1 */
static int i_take(Find *f, const WIN32_FIND_DATAW *d, uint8_t *fattr, int32_t *time, int64_t *size, uint8_t *name)
{
    uint8_t a = (uint8_t)(d->dwFileAttributes & 0x3F);
    FILETIME lt;
    WORD dd, tt;
    /* DOS: plain files always; hidden, system files and directories only when asked */
    if ((a & (i_HIDDEN | i_SYSFILE | i_DIRECTORY)) & ~f->attr)
        return 0;
    *fattr = a;
    FileTimeToLocalFileTime(&d->ftLastWriteTime, &lt);
    FileTimeToDosDateTime(&lt, &dd, &tt);
    *time = (int32_t)(((uint32_t)dd << 16) | tt);
    *size = ((int64_t)d->nFileSizeHigh << 32) | d->nFileSizeLow;
    i_narrow(d->cFileName, name, 256);
    return 1;
}

int32_t np_dos_findnext(void **handle, uint8_t *fattr, int32_t *time, int64_t *size, uint8_t *name)
{
    Find *f = (Find *)*handle;
    WIN32_FIND_DATAW d;
    if (f == NULL)
        return 18;
    while (FindNextFileW(f->h, &d))
    {
        if (i_take(f, &d, fattr, time, size, name))
            return 0;
    }
    return 18;
}

int32_t np_dos_findfirst(uint8_t *path, int32_t attr, void **handle, uint8_t *fattr, int32_t *time, int64_t *size, uint8_t *name)
{
    wchar_t *w = i_wide(path);
    WIN32_FIND_DATAW d;
    Find *f = calloc(1, sizeof(Find));
    size_t n = wcslen(w);
    /* DOS's *.* is everything */
    if (n >= 3 && wcscmp(w + n - 3, L"*.*") == 0)
        w[n - 2] = 0;
    f->attr = attr;
    f->h = FindFirstFileW(w, &d);
    free(w);
    *handle = NULL;
    if (f->h == INVALID_HANDLE_VALUE)
    {
        int32_t e = i_winerr();
        free(f);
        return e == 18 ? 18 : e;
    }
    *handle = f;
    if (i_take(f, &d, fattr, time, size, name))
        return 0;
    return np_dos_findnext(handle, fattr, time, size, name);
}

void np_dos_findclose(void **handle)
{
    Find *f = (Find *)*handle;
    if (f != NULL)
    {
        FindClose(f->h);
        free(f);
    }
    *handle = NULL;
}

int32_t np_dos_fexpand(uint8_t *path, uint8_t *out)
{
    wchar_t *w = i_wide(path), full[1024];
    DWORD n = GetFullPathNameW(w, 1024, full, NULL);
    free(w);
    if (n == 0 || n >= 1024)
    {
        i_copy(out, (const char *)path, 1024);
        return 0;
    }
    i_narrow(full, out, 1024);
    return 1;
}

int32_t np_dos_getfattr(uint8_t *path, uint16_t *attr)
{
    wchar_t *w = i_wide(path);
    DWORD a = GetFileAttributesW(w);
    free(w);
    if (a == INVALID_FILE_ATTRIBUTES)
    {
        *attr = 0;
        return i_winerr();
    }
    *attr = (uint16_t)(a & 0x3F);
    return 0;
}

int32_t np_dos_getftime(uint8_t *path, int32_t *time)
{
    wchar_t *w = i_wide(path);
    WIN32_FILE_ATTRIBUTE_DATA d;
    FILETIME lt;
    WORD dd, tt;
    BOOL ok = GetFileAttributesExW(w, GetFileExInfoStandard, &d);
    free(w);
    if (!ok)
        return i_winerr();
    FileTimeToLocalFileTime(&d.ftLastWriteTime, &lt);
    FileTimeToDosDateTime(&lt, &dd, &tt);
    *time = (int32_t)(((uint32_t)dd << 16) | tt);
    return 0;
}

int32_t np_dos_getdir(uint8_t *out)
{
    wchar_t buf[1024];
    DWORD n = GetCurrentDirectoryW(1024, buf);
    if (n == 0 || n >= 1024)
    {
        out[0] = 0;
        return i_winerr();
    }
    i_narrow(buf, out, 1024);
    return 0;
}

int32_t np_dos_chdir(uint8_t *path)
{
    wchar_t *w = i_wide(path);
    BOOL ok = SetCurrentDirectoryW(w);
    free(w);
    return ok ? 0 : i_winerr();
}

int32_t np_dos_mkdir(uint8_t *path)
{
    wchar_t *w = i_wide(path);
    BOOL ok = CreateDirectoryW(w, NULL);
    free(w);
    return ok ? 0 : i_winerr();
}

int32_t np_dos_rmdir(uint8_t *path)
{
    wchar_t *w = i_wide(path);
    BOOL ok = RemoveDirectoryW(w);
    free(w);
    return ok ? 0 : i_winerr();
}

int64_t np_dos_diskspace(int32_t drive, int32_t total)
{
    ULARGE_INTEGER avail, tot, freeb;
    wchar_t root[4] = L"A:\\";
    const wchar_t *r = NULL;
    if (drive > 0)
    {
        root[0] = (wchar_t)(L'A' + drive - 1);
        r = root;
    }
    if (!GetDiskFreeSpaceExW(r, &avail, &tot, &freeb))
        return -1;
    return (int64_t)(total ? tot.QuadPart : avail.QuadPart);
}

int64_t np_dos_mscount(void)
{
    return (int64_t)GetTickCount64();
}

int32_t np_dos_getenv(uint8_t *name, uint8_t *out)
{
    wchar_t *w = i_wide(name), buf[2048];
    DWORD n = GetEnvironmentVariableW(w, buf, 2048);
    free(w);
    if (n == 0 || n >= 2048)
    {
        out[0] = 0;
        return 0;
    }
    i_narrow(buf, out, 1024);
    return 1;
}

static wchar_t *i_env = NULL;

int32_t np_dos_envcount(void)
{
    const wchar_t *p;
    int32_t n = 0;
    if (i_env == NULL)
        i_env = GetEnvironmentStringsW();
    for (p = i_env; p != NULL && *p; p += wcslen(p) + 1)
    {
        if (*p != L'=')
            n++;
    }
    return n;
}

int32_t np_dos_envstr(int32_t index, uint8_t *out)
{
    const wchar_t *p;
    int32_t n = 0;
    if (i_env == NULL)
        i_env = GetEnvironmentStringsW();
    out[0] = 0;
    for (p = i_env; p != NULL && *p; p += wcslen(p) + 1)
    {
        if (*p == L'=')
            continue;
        if (++n == index)
        {
            i_narrow(p, out, 1024);
            return 1;
        }
    }
    return 0;
}

int32_t np_dos_exec(uint8_t *path, uint8_t *args, int32_t *code)
{
    char line[4096];
    wchar_t *w;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD ec = 0;
    snprintf(line, sizeof(line), "\"%s\" %s", (const char *)path, (const char *)args);
    w = i_wide((const uint8_t *)line);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcessW(NULL, w, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
    {
        free(w);
        *code = 0;
        return i_winerr();
    }
    free(w);
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &ec);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    *code = (int32_t)ec;
    return 0;
}

#else

typedef struct
{
    DIR *d;
    char dir[1024];
    char pat[256];
    int32_t attr;
} Find;

static int32_t i_errno(void)
{
    return errno == ENOENT ? 2 : errno == ENOTDIR ? 3 : errno == EACCES ? 5 : errno;
}

static int32_t i_stattime(const struct stat *st)
{
    struct tm t;
    time_t tt = st->st_mtime;
    localtime_r(&tt, &t);
    return i_dostime(&t);
}

int32_t np_dos_findnext(void **handle, uint8_t *fattr, int32_t *time, int64_t *size, uint8_t *name)
{
    Find *f = (Find *)*handle;
    struct dirent *de;
    if (f == NULL)
        return 18;
    while ((de = readdir(f->d)) != NULL)
    {
        char full[2048];
        struct stat st;
        uint8_t a = 0;
        if (fnmatch(f->pat, de->d_name, 0) != 0)
            continue;
        snprintf(full, sizeof(full), "%s/%s", f->dir, de->d_name);
        if (stat(full, &st) != 0)
            continue;
        if (S_ISDIR(st.st_mode))
            a |= i_DIRECTORY;
        if (access(full, W_OK) != 0)
            a |= i_READONLY;
        if (de->d_name[0] == '.' && strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0)
            a |= i_HIDDEN;
        if ((a & (i_HIDDEN | i_DIRECTORY)) & ~f->attr)
            continue;
        *fattr = a;
        *time = i_stattime(&st);
        *size = (int64_t)st.st_size;
        i_copy(name, de->d_name, 256);
        return 0;
    }
    return 18;
}

int32_t np_dos_findfirst(uint8_t *path, int32_t attr, void **handle, uint8_t *fattr, int32_t *time, int64_t *size, uint8_t *name)
{
    Find *f = calloc(1, sizeof(Find));
    const char *p = (const char *)path, *slash = strrchr(p, '/');
    if (slash != NULL)
    {
        size_t n = (size_t)(slash - p);
        memcpy(f->dir, p, n < sizeof(f->dir) ? n : sizeof(f->dir) - 1);
        if (n == 0)
            strcpy(f->dir, "/");
        i_copy((uint8_t *)f->pat, slash + 1, sizeof(f->pat));
    }
    else
    {
        strcpy(f->dir, ".");
        i_copy((uint8_t *)f->pat, p, sizeof(f->pat));
    }
    if (strcmp(f->pat, "*.*") == 0)
        strcpy(f->pat, "*");
    f->attr = attr;
    f->d = opendir(f->dir);
    *handle = NULL;
    if (f->d == NULL)
    {
        int32_t e = i_errno();
        free(f);
        return e == 2 ? 3 : e;
    }
    *handle = f;
    return np_dos_findnext(handle, fattr, time, size, name);
}

void np_dos_findclose(void **handle)
{
    Find *f = (Find *)*handle;
    if (f != NULL)
    {
        closedir(f->d);
        free(f);
    }
    *handle = NULL;
}

int32_t np_dos_fexpand(uint8_t *path, uint8_t *out)
{
    char buf[2048], *parts[256];
    int np = 0, i;
    char *s, *tok;
    if (path[0] == '/')
        i_copy((uint8_t *)buf, (const char *)path, sizeof(buf));
    else
    {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) == NULL)
            strcpy(cwd, "/");
        snprintf(buf, sizeof(buf), "%s/%s", cwd, (const char *)path);
    }
    /* . and .. away */
    for (s = buf; (tok = strtok(s, "/")) != NULL; s = NULL)
    {
        if (strcmp(tok, ".") == 0)
            continue;
        if (strcmp(tok, "..") == 0)
        {
            if (np > 0)
                np--;
            continue;
        }
        if (np < 256)
            parts[np++] = tok;
    }
    out[0] = 0;
    for (i = 0; i < np; i++)
    {
        if (i > 0 || buf[0] == '/')     /* (a web program run by node on Windows is in D:\\...) */
            strcat((char *)out, "/");
        strncat((char *)out, parts[i], 1023 - strlen((char *)out));
    }
    if (np == 0)
        strcpy((char *)out, "/");
    return 1;
}

int32_t np_dos_getfattr(uint8_t *path, uint16_t *attr)
{
    struct stat st;
    if (stat((const char *)path, &st) != 0)
    {
        *attr = 0;
        return i_errno();
    }
    *attr = (uint16_t)((S_ISDIR(st.st_mode) ? i_DIRECTORY : i_ARCHIVE) | (access((const char *)path, W_OK) != 0 ? i_READONLY : 0));
    return 0;
}

int32_t np_dos_getftime(uint8_t *path, int32_t *time)
{
    struct stat st;
    if (stat((const char *)path, &st) != 0)
        return i_errno();
    *time = i_stattime(&st);
    return 0;
}

int32_t np_dos_getdir(uint8_t *out)
{
    if (getcwd((char *)out, 1024) == NULL)
    {
        out[0] = 0;
        return i_errno();
    }
    return 0;
}

int32_t np_dos_chdir(uint8_t *path)
{
    return chdir((const char *)path) == 0 ? 0 : i_errno();
}

int32_t np_dos_mkdir(uint8_t *path)
{
    return mkdir((const char *)path, 0777) == 0 ? 0 : i_errno();
}

int32_t np_dos_rmdir(uint8_t *path)
{
    return rmdir((const char *)path) == 0 ? 0 : i_errno();
}

int64_t np_dos_diskspace(int32_t drive, int32_t total)
{
    struct statvfs s;
    (void)drive;
    if (statvfs(".", &s) != 0)
        return -1;
    return (int64_t)(total ? s.f_blocks : s.f_bavail) * (int64_t)s.f_frsize;
}

int64_t np_dos_mscount(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

int32_t np_dos_getenv(uint8_t *name, uint8_t *out)
{
    const char *v = getenv((const char *)name);
    if (v == NULL)
    {
        out[0] = 0;
        return 0;
    }
    i_copy(out, v, 1024);
    return 1;
}

int32_t np_dos_envcount(void)
{
    int32_t n = 0;
    while (environ[n] != NULL)
        n++;
    return n;
}

int32_t np_dos_envstr(int32_t index, uint8_t *out)
{
    out[0] = 0;
    if (index < 1 || index > np_dos_envcount())
        return 0;
    i_copy(out, environ[index - 1], 1024);
    return 1;
}

int32_t np_dos_exec(uint8_t *path, uint8_t *args, int32_t *code)
{
    char line[4096];
    int r;
    snprintf(line, sizeof(line), "'%s' %s", (const char *)path, (const char *)args);
    r = system(line);
    if (r == -1)
    {
        *code = 0;
        return 8;
    }
    *code = WIFEXITED(r) ? WEXITSTATUS(r) : 255;
    return 0;
}

#endif

/*---------------------------------------------------------------------------*/

void np_dos_getdate(uint16_t *year, uint16_t *month, uint16_t *day, uint16_t *dow)
{
    time_t now = time(NULL);
    struct tm t;
#if defined(_WIN32)
    localtime_s(&t, &now);
#else
    localtime_r(&now, &t);
#endif
    *year = (uint16_t)(t.tm_year + 1900);
    *month = (uint16_t)(t.tm_mon + 1);
    *day = (uint16_t)t.tm_mday;
    *dow = (uint16_t)t.tm_wday;
}

void np_dos_gettime(uint16_t *hour, uint16_t *minute, uint16_t *second, uint16_t *sec100)
{
#if defined(_WIN32)
    SYSTEMTIME st;
    GetLocalTime(&st);
    *hour = st.wHour;
    *minute = st.wMinute;
    *second = st.wSecond;
    *sec100 = (uint16_t)(st.wMilliseconds / 10);
#else
    struct timeval tv;
    struct tm t;
    time_t now;
    gettimeofday(&tv, NULL);
    now = tv.tv_sec;
    localtime_r(&now, &t);
    *hour = (uint16_t)t.tm_hour;
    *minute = (uint16_t)t.tm_min;
    *second = (uint16_t)t.tm_sec;
    *sec100 = (uint16_t)(tv.tv_usec / 10000);
#endif
}
