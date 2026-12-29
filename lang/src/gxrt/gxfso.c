/*
 * AES-X
 * gxrt: FileSystemObject (A13 V6), the Scripting Runtime's, with its TextStream, File, Folder,
 * Files, Folders, Drive and Drives
 *
 * Its paths take '\\' and '/'; what it makes itself is '\\' on Windows and '/' elsewhere. The
 * errors are Windows' own FileSystemObject's (tested against it). Text is UTF-8 where Windows
 * has ANSI, as in all of gxBasic's files, and UTF-16 with TristateTrue; lines end with CR LF.
 *
 * Unix has one drive, "/"; TOS its letters. A failing call's number is given back up to the
 * object's invoke, which frees what it holds and raises it: no file or text is left behind.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#include <shellapi.h>
#define i_SEP "\\"
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__MINT__)
#include <osbind.h>
#else
#include <sys/statvfs.h>
#endif
#define i_SEP "/"
#endif

#define i_NONE (-1) /* no such member */

typedef struct
{
    int exists;
    int dir;
    int link;  /* a link to a folder, or a junction: never gone through to delete */
    int attr;  /* Windows' bits */
    double size;
    double created;
    double accessed;
    double modified;
} i_Info;

typedef struct
{
    GxStr *s;
    int32_t n;
    int32_t cap;
} i_Names;

/*===========================================================================*/
/* Paths                                                                     */
/*===========================================================================*/

static int i_issep(char c)
{
    return c == '\\' || c == '/';
}

static int32_t i_slen(GxStr s)
{
    return s != NULL ? s->len : 0;
}

static GxStr i_new(const char *s)
{
    return *s != '\0' ? gx_snew(s, (int32_t)strlen(s)) : NULL;
}

static int i_endsep(GxStr s)
{
    return i_slen(s) > 0 && i_issep(s->s[s->len - 1]);
}

static int i_wild(GxStr s)
{
    return strpbrk(gx_cstr(s), "*?") != NULL;
}

/*---------------------------------------------------------------------------*/

/* The drive a path starts with, its bytes: "C:", "\\\\server\\share" */
static int32_t i_drivelen(const char *p, int32_t n)
{
#if defined(_WIN32) || defined(__MINT__)
    if (n >= 2 && p[1] == ':')
        return 2;
#endif
#if defined(__EMSCRIPTEN__)
    /* Under node on Windows, whose files the program then sees */
    if (n >= 3 && p[1] == ':' && i_issep(p[2]) && ((p[0] | 32) >= 'a' && (p[0] | 32) <= 'z'))
        return 2;
#endif
#if defined(_WIN32)
    if (n >= 2 && i_issep(p[0]) && i_issep(p[1]))
    {
        int32_t i = 2;
        while (i < n && !i_issep(p[i]))
            ++i;
        if (i == n)
            return n;
        for (++i; i < n && !i_issep(p[i]);)
            ++i;
        return i;
    }
#endif
    (void)p;
    (void)n;
    return 0;
}

/* The last part of a path: its start and end */
static void i_last(const char *p, int32_t n, int32_t *from, int32_t *to)
{
    int32_t d = i_drivelen(p, n);
    while (n > d && i_issep(p[n - 1]))
        --n;
    *to = n;
    while (n > d && !i_issep(p[n - 1]))
        --n;
    *from = n;
}

static GxStr i_filename(GxStr path)
{
    int32_t a, b;
    i_last(gx_cstr(path), i_slen(path), &a, &b);
    return b > a ? gx_snew(path->s + a, b - a) : NULL;
}

static GxStr i_parent(GxStr path)
{
    const char *p = gx_cstr(path);
    int32_t n = i_slen(path), d = i_drivelen(p, n), a, b;
    i_last(p, n, &a, &b);
    if (b == a)
        return NULL;
    while (a > d && i_issep(p[a - 1]))
        --a;
#if defined(_WIN32) || defined(__MINT__)
    if (a == d && d == 2 && p[1] == ':' && i_issep(p[2]))
        a = 3;
#endif
#if !defined(_WIN32)
    if (a == 0 && n > 0 && i_issep(p[0]))
        a = 1;
#endif
    return a > 0 ? gx_snew(p, a) : NULL;
}

/* The base (ext 0) or the extension of a path's name */
static GxStr i_nameext(GxStr path, int ext)
{
    const char *p = gx_cstr(path);
    int32_t a, b, dot;
    i_last(p, i_slen(path), &a, &b);
    for (dot = b - 1; dot >= a && p[dot] != '.'; --dot)
        ;
    if (dot < a)
        return !ext && b > a ? gx_snew(p + a, b - a) : NULL;
    if (ext)
        return b > dot + 1 ? gx_snew(p + dot + 1, b - dot - 1) : NULL;
    return dot > a ? gx_snew(p + a, dot - a) : NULL;
}

static GxStr i_drivename(GxStr path)
{
    const char *p = gx_cstr(path);
    int32_t n = i_slen(path), d = i_drivelen(p, n);
#if defined(_WIN32)
    if (d == n && d > 2 && i_issep(p[0]))
    {
        /* "\\\\server" alone is none */
        int32_t i = 2;
        while (i < n && !i_issep(p[i]))
            ++i;
        if (i >= n - 1)
            d = 0;
    }
#else
#if defined(__MINT__)
    /* /c/FOLDER: MiNT's name of C: */
    if (d == 0 && n >= 2 && i_issep(p[0]) && (n == 2 || i_issep(p[2])))
    {
        char b[3] = {p[1], ':', '\0'};
        return i_new(b);
    }
#endif
    if (d == 0 && n > 0 && i_issep(p[0]))
        d = 1;
#endif
    return d > 0 ? gx_snew(p, d) : NULL;
}

/*---------------------------------------------------------------------------*/

static GxStr i_cat3(const char *a, int32_t na, const char *b, const char *c, int32_t nc)
{
    int32_t nb = (int32_t)strlen(b);
    char *t = i_alloc((size_t)(na + nb + nc) + 1);
    GxStr s;
    memcpy(t, a, (size_t)na);
    memcpy(t + na, b, (size_t)nb);
    memcpy(t + na + nb, c, (size_t)nc);
    s = gx_snew(t, na + nb + nc);
    free(t);
    return s;
}

/* BuildPath: one separator between them */
static GxStr i_build(GxStr a, GxStr b)
{
    const char *p = gx_cstr(a), *q = gx_cstr(b);
    int32_t n = i_slen(a), m = i_slen(b);
    if (n == 0 || m == 0)
        return gx_sref(n == 0 ? b : a);
    if (i_issep(p[n - 1]))
        return i_issep(q[0]) ? i_cat3(p, n, "", q + 1, m - 1) : i_cat3(p, n, "", q, m);
    if (i_issep(q[0]) || (n == 2 && i_drivelen(p, n) == 2))
        return i_cat3(p, n, "", q, m);
    return i_cat3(p, n, i_SEP, q, m);
}

/*===========================================================================*/
/* The system                                                                */
/*===========================================================================*/

static double i_date(int y, int mo, int d, int h, int mi, int s)
{
    return gx_dateserial(y, mo, d) + gx_timeserial(h, mi, s);
}

static int i_name_add(i_Names *l, const char *s)
{
    if (l->n == l->cap)
    {
        GxStr *more = realloc(l->s, sizeof(GxStr) * (size_t)(l->cap * 2 + 16));
        if (more == NULL)
            return 7;
        l->s = more;
        l->cap = l->cap * 2 + 16;
    }
    l->s[l->n++] = i_new(s);
    return 0;
}

static void i_names_free(i_Names *l)
{
    int32_t i;
    for (i = 0; i < l->n; ++i)
        gx_sfree(&l->s[i]);
    free(l->s);
    memset(l, 0, sizeof(*l));
}

static int i_byname(const void *a, const void *b)
{
    GxStr x = *(const GxStr *)a, y = *(const GxStr *)b;
    int c = gx_scmp(x, y, 1);
    return c != 0 ? c : gx_scmp(x, y, 0);
}

/* name is what the pattern takes: * any characters, ? one; "*.*" is all */
static int i_takes(const char *pat, const char *name)
{
    const char *star = NULL, *again = NULL;
    if (strcmp(pat, "*.*") == 0)
        return 1;
    while (*name != '\0')
    {
        uint32_t a, b;
        int32_t n = i_decode(name, &b), m;
        if (*pat == '*')
        {
            star = ++pat;
            again = name;
            continue;
        }
        m = *pat != '\0' ? i_decode(pat, &a) : 0;
#if defined(_WIN32) || defined(GX_ATARI)
        if (m > 0 && (a == '?' || a == b || i_case(a, 0) == i_case(b, 0)))
#else
        if (m > 0 && (a == '?' || a == b))
#endif
        {
            pat += m;
            name += n;
            continue;
        }
        if (star == NULL)
            return 0;
        pat = star;
        again += i_decode(again, &b);
        name = again;
    }
    while (*pat == '*')
        ++pat;
    return *pat == '\0';
}

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)

static wchar_t *i_wide(GxStr s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, gx_cstr(s), -1, NULL, 0);
    wchar_t *w = i_alloc((size_t)(n + 1) * sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, gx_cstr(s), -1, w, n);
    return w;
}

static GxStr i_utf8(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *b = i_alloc((size_t)n + 1);
    GxStr s;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, b, n, NULL, NULL);
    s = i_new(b);
    free(b);
    return s;
}

static int i_syserr(void)
{
    switch (GetLastError())
    {
    case ERROR_FILE_NOT_FOUND:
        return 53;
    case ERROR_PATH_NOT_FOUND:
    case ERROR_BAD_NETPATH:
    case ERROR_BAD_NET_NAME:
        return 76;
    case ERROR_ALREADY_EXISTS:
    case ERROR_FILE_EXISTS:
        return 58;
    case ERROR_ACCESS_DENIED:
    case ERROR_SHARING_VIOLATION:
    case ERROR_WRITE_PROTECT:
        return 70;
    case ERROR_NOT_READY:
        return 71;
    case ERROR_DISK_FULL:
    case ERROR_HANDLE_DISK_FULL:
        return 61;
    case ERROR_INVALID_NAME:
        return 52;
    default:
        return 75;
    }
}

static double i_ft(const FILETIME *t)
{
    FILETIME local;
    SYSTEMTIME s;
    FileTimeToLocalFileTime(t, &local);
    FileTimeToSystemTime(&local, &s);
    return i_date(s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute, s.wSecond);
}

static int i_surrogate(const wchar_t *w)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(w, &fd);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    FindClose(h);
    return fd.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT || fd.dwReserved0 == IO_REPARSE_TAG_SYMLINK;
}

static i_Info i_info(GxStr path)
{
    wchar_t *w = i_wide(path);
    WIN32_FILE_ATTRIBUTE_DATA a;
    i_Info f;
    memset(&f, 0, sizeof(f));
    if (i_slen(path) > 0 && !i_wild(path) && GetFileAttributesExW(w, GetFileExInfoStandard, &a))
    {
        f.exists = 1;
        f.dir = (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        f.attr = (int)a.dwFileAttributes;
        f.link = f.dir && (a.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && i_surrogate(w);
        f.size = (double)a.nFileSizeHigh * 4294967296.0 + (double)a.nFileSizeLow;
        f.created = i_ft(&a.ftCreationTime);
        f.accessed = i_ft(&a.ftLastAccessTime);
        f.modified = i_ft(&a.ftLastWriteTime);
    }
    free(w);
    return f;
}

static GxStr i_abs(GxStr path)
{
    wchar_t *w = i_wide(path), *full;
    DWORD n;
    GxStr s;
    if (w[0] == L'\0')
    {
        free(w);
        w = i_alloc(2 * sizeof(wchar_t));
        w[0] = L'.';
    }
    n = GetFullPathNameW(w, 0, NULL, NULL);
    full = i_alloc(((size_t)n + 2) * sizeof(wchar_t));
    GetFullPathNameW(w, n + 1, full, NULL);
    n = (DWORD)wcslen(full);
    while (n > 3 && full[n - 1] == L'\\')
        full[--n] = L'\0';
    s = i_utf8(full);
    free(full);
    free(w);
    return s;
}

static int i_mkdir(GxStr path)
{
    wchar_t *w = i_wide(path);
    int err = CreateDirectoryW(w, NULL) ? 0 : i_syserr();
    free(w);
    return err;
}

static int i_rmdir(GxStr path)
{
    wchar_t *w = i_wide(path);
    int err = RemoveDirectoryW(w) ? 0 : i_syserr();
    free(w);
    return err;
}

static int i_unlink(GxStr path)
{
    wchar_t *w = i_wide(path);
    int err = DeleteFileW(w) ? 0 : i_syserr();
    free(w);
    return err;
}

static int i_setattrs(GxStr path, int attr)
{
    wchar_t *w = i_wide(path);
    int err = SetFileAttributesW(w, (attr & 0x27) != 0 ? (DWORD)(attr & 0x27) : FILE_ATTRIBUTE_NORMAL) ? 0 : i_syserr();
    free(w);
    return err;
}

static int i_copy1(GxStr from, GxStr to)
{
    wchar_t *a = i_wide(from), *b = i_wide(to);
    int err = CopyFileW(a, b, FALSE) ? 0 : i_syserr();
    free(a);
    free(b);
    return err;
}

static int i_rename(GxStr from, GxStr to)
{
    wchar_t *a = i_wide(from), *b = i_wide(to);
    int err = MoveFileExW(a, b, MOVEFILE_COPY_ALLOWED) ? 0 : i_syserr();
    free(a);
    free(b);
    return err;
}

static FILE *i_openfile(GxStr path, const char *mode, int *err)
{
    wchar_t *w = i_wide(path), wm[8];
    FILE *f;
    MultiByteToWideChar(CP_UTF8, 0, mode, -1, wm, 8);
    f = _wfopen(w, wm);
    *err = f != NULL ? 0 : errno == EACCES ? 70 : errno == EMFILE ? 67 : errno == ENOENT ? 76 : 75;
    free(w);
    return f;
}

/* The names in a folder: files (want 1), folders (2), both (3); sorted */
static int i_list(GxStr dir, const char *pat, int want, i_Names *l)
{
    GxStr all = i_new("*"), p = i_build(dir, all);
    wchar_t *w = i_wide(p);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(w, &fd);
    int err = 0;
    free(w);
    gx_sfree(&p);
    gx_sfree(&all);
    if (h == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? 0 : i_syserr();
    do
    {
        GxStr n;
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0 || !(want & ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 2 : 1)))
            continue;
        n = i_utf8(fd.cFileName);
        if (i_takes(pat, gx_cstr(n)))
            err = i_name_add(l, gx_cstr(n));
        gx_sfree(&n);
    } while (err == 0 && FindNextFileW(h, &fd));
    FindClose(h);
    if (l->n > 1)
        qsort(l->s, (size_t)l->n, sizeof(GxStr), i_byname);
    return err;
}

#else

static const char *i_sys(GxStr path, char *b, size_t n)
{
    size_t i;
    snprintf(b, n, "%s", gx_cstr(path));
    for (i = 0; b[i] != '\0'; ++i)
        if (b[i] == '\\')
            b[i] = '/';
    return b;
}

static int i_syserr(void)
{
    switch (errno)
    {
    case ENOENT:
    case ENOTDIR:
        return 76;
    case EEXIST:
    case ENOTEMPTY:
        return 58;
    case EACCES:
    case EPERM:
    case EROFS:
    case EBUSY:
        return 70;
    case EMFILE:
    case ENFILE:
        return 67;
    case ENOSPC:
        return 61;
    default:
        return 75;
    }
}

static double i_tt(time_t t)
{
    struct tm tm;
    localtime_r(&t, &tm);
    return i_date(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
}

static i_Info i_info(GxStr path)
{
    char b[4096];
    const char *p = i_sys(path, b, sizeof(b));
    struct stat st;
    i_Info f;
    memset(&f, 0, sizeof(f));
    if (p[0] == '\0' || i_wild(path) || stat(p, &st) != 0)
        return f;
    f.exists = 1;
    f.dir = S_ISDIR(st.st_mode) != 0;
    f.size = (double)st.st_size;
    f.created = f.modified = i_tt(st.st_mtime);
    f.accessed = i_tt(st.st_atime);
    if ((st.st_mode & (S_IWUSR | S_IWGRP | S_IWOTH)) == 0)
        f.attr |= 1;
    if (f.dir)
        f.attr |= 16;
    {
        int32_t from, to;
        i_last(p, (int32_t)strlen(p), &from, &to);
        if (to - from > 1 && p[from] == '.' && strncmp(p + from, "..", (size_t)(to - from)) != 0)
            f.attr |= 2;
    }
#if defined(S_ISLNK)
    f.link = f.dir && lstat(p, &st) == 0 && S_ISLNK(st.st_mode);
#endif
    return f;
}

/* From the current folder, without its "." and ".." */
static GxStr i_abs(GxStr path)
{
    char b[4096], in[8300], out[8300];
    const char *p = i_sys(path, b, sizeof(b));
    size_t root = 0, n;
    if (p[0] != '/' && i_drivelen(p, (int32_t)strlen(p)) == 0)
    {
        char cwd[4096];
        size_t i;
        if (getcwd(cwd, sizeof(cwd)) == NULL)
            strcpy(cwd, "/");
        for (i = 0; cwd[i] != '\0'; ++i)
            if (cwd[i] == '\\')
                cwd[i] = '/';
        snprintf(in, sizeof(in), "%s/%s", cwd, p);
    }
    else
        snprintf(in, sizeof(in), "%s", p);
    p = in;
    if (i_drivelen(p, (int32_t)strlen(p)) == 2)
    {
        out[0] = p[0];
        out[1] = p[1];
        root = 2;
        p += 2;
    }
    n = root;
    while (*p != '\0')
    {
        size_t k;
        while (*p == '/')
            ++p;
        k = strcspn(p, "/");
        if (k == 2 && p[0] == '.' && p[1] == '.')
        {
            while (n > root && out[n - 1] != '/')
                --n;
            if (n > root)
                --n;
        }
        else if (k > 0 && !(k == 1 && p[0] == '.'))
        {
            out[n++] = '/';
            memcpy(out + n, p, k);
            n += k;
        }
        p += k;
    }
    if (n == root)
        out[n++] = '/';
    return gx_snew(out, (int32_t)n);
}

static int i_mkdir(GxStr path)
{
    char b[4096];
    return mkdir(i_sys(path, b, sizeof(b)), 0777) == 0 ? 0 : i_syserr();
}

static int i_rmdir(GxStr path)
{
    char b[4096];
    const char *p = i_sys(path, b, sizeof(b));
#if defined(S_ISLNK)
    struct stat st;
    if (lstat(p, &st) == 0 && S_ISLNK(st.st_mode))
        return unlink(p) == 0 ? 0 : i_syserr();
#endif
    return rmdir(p) == 0 ? 0 : i_syserr();
}

static int i_unlink(GxStr path)
{
    char b[4096];
    return unlink(i_sys(path, b, sizeof(b))) == 0 ? 0 : i_syserr();
}

/* (the write bits; Unix has no others) */
static int i_setattrs(GxStr path, int attr)
{
    char b[4096];
    const char *p = i_sys(path, b, sizeof(b));
    struct stat st;
    mode_t m;
    if (stat(p, &st) != 0)
        return i_syserr();
    m = st.st_mode & 07777;
    m = (attr & 1) ? m & ~(mode_t)(S_IWUSR | S_IWGRP | S_IWOTH) : m | S_IWUSR;
    return m == (st.st_mode & 07777) || chmod(p, m) == 0 ? 0 : i_syserr();
}

static int i_copy1(GxStr from, GxStr to)
{
    char pa[4096], pb[4096], buf[4096];
    struct stat st;
    FILE *a, *b;
    size_t n;
    int err = 0;
    a = fopen(i_sys(from, pa, sizeof(pa)), "rb");
    if (a == NULL)
        return i_syserr();
    b = fopen(i_sys(to, pb, sizeof(pb)), "wb");
    if (b == NULL)
    {
        err = i_syserr();
        fclose(a);
        return err;
    }
    while (err == 0 && (n = fread(buf, 1, sizeof(buf), a)) > 0)
        if (fwrite(buf, 1, n, b) != n)
            err = 61;
    if (ferror(a))
        err = 57;
    fclose(a);
    if (fclose(b) != 0 && err == 0)
        err = 61;
    if (err == 0 && stat(pa, &st) == 0)
        chmod(pb, st.st_mode & 07777);
    return err;
}

static int i_rename(GxStr from, GxStr to)
{
    char pa[4096], pb[4096];
    if (rename(i_sys(from, pa, sizeof(pa)), i_sys(to, pb, sizeof(pb))) == 0)
        return 0;
    return errno == EXDEV ? -2 : i_syserr();
}

static FILE *i_openfile(GxStr path, const char *mode, int *err)
{
    char b[4096];
    FILE *f = fopen(i_sys(path, b, sizeof(b)), mode);
    *err = f != NULL ? 0 : i_syserr();
    return f;
}

static int i_list(GxStr dir, const char *pat, int want, i_Names *l)
{
    char b[4096];
    const char *p = i_sys(dir, b, sizeof(b));
    DIR *d = opendir(p);
    struct dirent *e;
    int err = 0;
    if (d == NULL)
        return i_syserr();
    while (err == 0 && (e = readdir(d)) != NULL)
    {
        char full[5200];
        struct stat st;
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0 || !i_takes(pat, e->d_name))
            continue;
        snprintf(full, sizeof(full), "%s/%s", p, e->d_name);
        if (stat(full, &st) != 0 || (want & (S_ISDIR(st.st_mode) ? 2 : 1)))
        {
            if (stat(full, &st) == 0 || (want & 1))     /* (a link to nothing: a file) */
                err = i_name_add(l, e->d_name);
        }
    }
    closedir(d);
    if (l->n > 1)
        qsort(l->s, (size_t)l->n, sizeof(GxStr), i_byname);
    return err;
}

#endif

/*===========================================================================*/
/* Files and folders                                                         */
/*===========================================================================*/

static int i_samepath(GxStr a, GxStr b)
{
#if defined(_WIN32) || defined(GX_ATARI)
    return gx_scmp(a, b, 1) == 0;
#else
    return gx_scmp(a, b, 0) == 0;
#endif
}

/* b is in a, or a itself (absolute paths) */
static int i_within(GxStr a, GxStr b)
{
    GxStr head;
    int in;
    if (i_slen(b) < i_slen(a) || (i_slen(b) > i_slen(a) && !i_issep(b->s[a->len]) && !i_endsep(a)))
        return 0;
    head = gx_snew(b->s, a->len);
    in = i_samepath(a, head);
    gx_sfree(&head);
    return in;
}

/* The folder path is in: there or not */
static int i_hasparent(GxStr path)
{
    GxStr full = i_abs(path), dir = i_parent(full);
    int ok = dir == NULL || i_info(dir).dir;
    gx_sfree(&full);
    gx_sfree(&dir);
    return ok;
}

/* What an absent file or folder is */
static int i_absent(GxStr path, int dir)
{
    return dir || !i_hasparent(path) ? 76 : 53;
}

/*---------------------------------------------------------------------------*/

static int i_copyfile(GxStr from, GxStr to, int over)
{
    i_Info t = i_info(to);
    if (t.dir)
        return 70;
    if (t.exists && !over)
        return 58;
    if (i_samepath(from, to))
        return 0;
    if (t.exists && (t.attr & 1))
        return 70;
    if (!t.exists && !i_hasparent(to))
        return 76;
    return i_copy1(from, to);
}

static int i_copyfolder(GxStr from, GxStr to, int over)
{
    i_Info t = i_info(to);
    i_Names l = {NULL, 0, 0};
    int32_t i;
    int err = 0;
    if (t.exists && !t.dir)
        return 58;
    if (!t.exists)
    {
        err = i_hasparent(to) ? i_mkdir(to) : 76;
        if (err)
            return err;
    }
    err = i_list(from, "*", 3, &l);
    for (i = 0; i < l.n && err == 0; ++i)
    {
        GxStr a = i_build(from, l.s[i]), b = i_build(to, l.s[i]);
        err = i_info(a).dir ? i_copyfolder(a, b, over) : i_copyfile(a, b, over);
        gx_sfree(&a);
        gx_sfree(&b);
    }
    i_names_free(&l);
    return err;
}

static int i_deletefile(GxStr path, int force)
{
    if (i_info(path).attr & 1)
    {
        if (!force)
            return 70;
        i_setattrs(path, 0);
    }
    return i_unlink(path);
}

static int i_deletefolder(GxStr path, int force)
{
    i_Info f = i_info(path);
    i_Names l = {NULL, 0, 0};
    int32_t i;
    int err = 0;
    if (!f.link)
    {
        err = i_list(path, "*", 3, &l);
        for (i = 0; i < l.n && err == 0; ++i)
        {
            GxStr a = i_build(path, l.s[i]);
            err = i_info(a).dir ? i_deletefolder(a, force) : i_deletefile(a, force);
            gx_sfree(&a);
        }
        i_names_free(&l);
        if (err)
            return err;
    }
    if ((f.attr & 1) && !f.link)
    {
        if (!force)
            return 70;
        i_setattrs(path, 0);
    }
    return i_rmdir(path);
}

static int i_move(GxStr from, GxStr to, int dir)
{
    int err;
    if (i_samepath(from, to))
        return gx_scmp(from, to, 0) == 0 ? 0 : i_rename(from, to);
    if (i_info(to).exists)
        return 58;
    if (!i_hasparent(to))
        return 76;
    err = i_rename(from, to);
    if (err == -2)
    {
        /* another disk's: copied, then deleted */
        err = dir ? i_copyfolder(from, to, 1) : i_copyfile(from, to, 1);
        if (err == 0)
            err = dir ? i_deletefolder(from, 1) : i_deletefile(from, 1);
    }
    return err;
}

static double i_foldersize(GxStr path)
{
    i_Names l = {NULL, 0, 0};
    double n = 0;
    int32_t i;
    i_list(path, "*", 3, &l);
    for (i = 0; i < l.n; ++i)
    {
        GxStr a = i_build(path, l.s[i]);
        i_Info f = i_info(a);
        if (!f.dir)
            n += f.size;
        else if (!f.link)
            n += i_foldersize(a);
        gx_sfree(&a);
    }
    i_names_free(&l);
    return n;
}

/*---------------------------------------------------------------------------*/

enum
{
    DO_COPY,
    DO_MOVE,
    DO_DELETE
};

/*
 * CopyFile, MoveFolder, DeleteFile ...: every file (dir 0) or folder that from names, its last
 * part maybe a pattern.  To a folder that is there when from is a pattern or to ends with a
 * separator, else to is the new name.  flag: overwrite, or DeleteX's force.
 */
static int i_all(int what, int dir, GxStr from, GxStr to, int flag)
{
    GxStr full = NULL, dest = NULL, folder = NULL, pat;
    i_Names l = {NULL, 0, 0};
    int err = 0, into;
    int32_t i;
    if (i_slen(from) == 0 || (what != DO_DELETE && i_slen(to) == 0) || (what == DO_DELETE && i_endsep(from)))
        return 5;
    pat = i_filename(from);
    into = i_wild(pat) || i_endsep(to);
    if (what != DO_DELETE)
    {
        if (i_wild(to))
            err = 52;
        dest = i_abs(to);
        if (!err && into && !i_info(dest).dir)
            err = 76;
    }
    if (!err && i_wild(pat))
    {
        GxStr up = i_parent(from);
        folder = i_abs(up);
        gx_sfree(&up);
        if (!i_info(folder).dir)
            err = 76;
        else
            err = i_list(folder, gx_cstr(pat), dir ? 2 : 1, &l);
        if (!err && l.n == 0)
            err = dir ? 76 : 53;
    }
    else if (!err)
    {
        i_Info f;
        full = i_abs(from);
        f = i_info(full);
        if (!f.exists || f.dir != dir)
            err = i_wild(from) ? 52 : i_absent(full, dir);
        else
        {
            GxStr n = i_filename(full);
            folder = i_parent(full);
            err = i_name_add(&l, gx_cstr(n));
            gx_sfree(&n);
        }
    }
    for (i = 0; i < l.n && !err; ++i)
    {
        GxStr a = l.s[i] == NULL ? gx_sref(full) : i_build(folder, l.s[i]), b = NULL;
        if (what == DO_DELETE)
            err = dir ? i_deletefolder(a, flag) : i_deletefile(a, flag);
        else
        {
            b = into ? i_build(dest, l.s[i]) : gx_sref(dest);
            if (dir && i_within(a, b) && !(what == DO_MOVE && i_samepath(a, b)))
                err = 5;
            else if (what == DO_MOVE)
                err = i_move(a, b, dir);
            else
                err = dir ? i_copyfolder(a, b, flag) : i_copyfile(a, b, flag);
        }
        gx_sfree(&a);
        gx_sfree(&b);
    }
    i_names_free(&l);
    gx_sfree(&pat);
    gx_sfree(&full);
    gx_sfree(&dest);
    gx_sfree(&folder);
    return err;
}

/*---------------------------------------------------------------------------*/

static int i_createfolder(GxStr path)
{
    if (i_slen(path) == 0)
        return 5;
    if (i_wild(path))
        return 52;
    if (i_info(path).exists)
        return 58;
    return i_hasparent(path) ? i_mkdir(path) : 76;
}

/*===========================================================================*/
/* TextStream                                                                */
/*===========================================================================*/

typedef struct
{
    GxObj base;
    FILE *f;
    int mode;      /* 1 reads, 2 and 8 write */
    int wide;      /* UTF-16: 1 low byte first, 2 high byte first */
    int std;       /* the program's own stdin, stdout, stderr: not closed here */
    int32_t line;
    int32_t col;
    unsigned char *buf;
    int32_t at;
    int32_t n;
    char ahead[2][8]; /* the characters looked at, not taken yet */
    int32_t alen[2];
    int32_t na;
} i_Stream;

typedef struct
{
    char *p;
    int32_t n;
    int32_t cap;
} i_Text;

#define i_BUFFER 4096

static int i_byte(i_Stream *s)
{
    if (s->std)
        return getc(s->f);
    if (s->at == s->n)
    {
        s->n = (int32_t)fread(s->buf, 1, i_BUFFER, s->f);
        s->at = 0;
        if (s->n <= 0)
        {
            s->n = 0;
            return -1;
        }
    }
    return s->buf[s->at++];
}

static int i_unit(i_Stream *s)
{
    int a = i_byte(s), b = a >= 0 ? i_byte(s) : -1;
    if (b < 0)
        return -1;
    return s->wide == 1 ? a | (b << 8) : (a << 8) | b;
}

/* The next character of the file, as UTF-8: its bytes, 0 at the end */
static int32_t i_read1(i_Stream *s, char *out)
{
    int32_t n, k;
    int c;
    if (s->wide)
    {
        uint32_t cp;
        int u = i_unit(s);
        if (u < 0)
            return 0;
        cp = (uint32_t)u;
        if (cp >= 0xD800 && cp < 0xDC00)
        {
            int lo = i_unit(s);
            cp = lo >= 0xDC00 && lo < 0xE000 ? 0x10000 + ((cp - 0xD800) << 10) + ((uint32_t)lo - 0xDC00) : 0xFFFD;
        }
        else if (cp >= 0xDC00 && cp < 0xE000)
            cp = 0xFFFD;
        return i_encode(cp, out);
    }
    c = i_byte(s);
    if (c < 0)
        return 0;
    out[0] = (char)c;
    n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
    for (k = 1; k < n; ++k)
    {
        /* (bytes that are no UTF-8 come one by one, as they are) */
        if (!s->std && s->at < s->n && (s->buf[s->at] & 0xC0) != 0x80)
            break;
        c = i_byte(s);
        if (c < 0)
            break;
        if ((c & 0xC0) != 0x80)
        {
            if (s->std)
                ungetc(c, s->f);
            else
                s->at--;
            break;
        }
        out[k] = (char)c;
    }
    return k;
}

static int i_look(i_Stream *s, int32_t k)
{
    while (s->na <= k)
    {
        int32_t n = i_read1(s, s->ahead[s->na]);
        if (n == 0)
            return -1;
        s->alen[s->na++] = n;
    }
    return (unsigned char)s->ahead[k][0];
}

/* One character taken: its bytes, 0 at the end */
static int32_t i_take(i_Stream *s, char *out)
{
    int32_t n;
    if (s->na > 0)
    {
        n = s->alen[0];
        memcpy(out, s->ahead[0], (size_t)n);
        memcpy(s->ahead[0], s->ahead[1], sizeof(s->ahead[0]));
        s->alen[0] = s->alen[1];
        s->na--;
    }
    else
        n = i_read1(s, out);
    if (n > 0 && out[0] == '\n')
    {
        s->line++;
        s->col = 1;
    }
    else if (n > 0)
        s->col++;
    return n;
}

static int i_text_add(i_Text *t, const char *p, int32_t n)
{
    if (t->n + n > t->cap)
    {
        int32_t cap = (t->n + n) * 2 + 128;
        char *more = realloc(t->p, (size_t)cap);
        if (more == NULL)
            return 7;
        t->p = more;
        t->cap = cap;
    }
    memcpy(t->p + t->n, p, (size_t)n);
    t->n += n;
    return 0;
}

/* most characters, or a line (most -1), or all (-2); out NULL: skipped */
static int i_readtext(i_Stream *s, int32_t most, GxStr *out)
{
    i_Text t = {NULL, 0, 0};
    char c[8];
    int32_t n, k = 0;
    int err = 0;
    if (s->mode != 1)
        return 54;
    if (most != 0 && i_look(s, 0) < 0)
        return 62;
    while (!err && (most < 0 || k < most) && (n = i_take(s, c)) > 0)
    {
        ++k;
        if (most == -1 && c[0] == '\n')
        {
            if (t.n > 0 && t.p[t.n - 1] == '\r')
                t.n--;
            break;
        }
        if (out != NULL || most == -1)
            err = i_text_add(&t, c, n);
    }
    if (!err && out != NULL && t.n > 0)
        *out = gx_snew(t.p, t.n);
    free(t.p);
    return err;
}

/*---------------------------------------------------------------------------*/

static int i_writetext(i_Stream *s, const char *p, int32_t n)
{
    const char *e = p + n;
    if (s->mode == 1)
        return 54;
    if (!s->wide && n > 0 && fwrite(p, 1, (size_t)n, s->f) != (size_t)n)
        return 61;
    while (p < e)
    {
        uint32_t cp;
        p += i_decode(p, &cp);
        if (cp == '\n')
        {
            s->line++;
            s->col = 1;
        }
        else
            s->col++;
        if (s->wide)
        {
            uint32_t u[2];
            int k, m = 1;
            u[0] = cp;
            if (cp >= 0x10000)
            {
                u[0] = 0xD800 + ((cp - 0x10000) >> 10);
                u[1] = 0xDC00 + ((cp - 0x10000) & 0x3FF);
                m = 2;
            }
            for (k = 0; k < m; ++k)
            {
                int lo = (int)(u[k] & 255), hi = (int)(u[k] >> 8);
                putc(s->wide == 1 ? lo : hi, s->f);
                putc(s->wide == 1 ? hi : lo, s->f);
            }
            if (ferror(s->f))
                return 61;
        }
    }
    if (s->std)
        fflush(s->f);
    return 0;
}

static int i_newline(i_Stream *s)
{
    return s->std ? i_writetext(s, "\n", 1) : i_writetext(s, "\r\n", 2);
}

/*---------------------------------------------------------------------------*/

static int i_stream_close(i_Stream *s)
{
    int err = 0;
    if (s->f != NULL)
    {
        if (s->std)
            fflush(s->f);
        else if (fclose(s->f) != 0)
            err = 61;
    }
    s->f = NULL;
    free(s->buf);
    s->buf = NULL;
    s->na = s->n = s->at = 0;
    return err;
}

static void i_stream_fields(GxObj *o)
{
    i_stream_close((i_Stream *)o);
}

static int i_stream_call(i_Stream *s, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int get = (kind & (GX_GET | GX_METHOD)) != 0 && nargs == 0, call = (kind & GX_METHOD) != 0, err = 0;
    GxStr text = NULL;
    if (gx_ieq(name, "Close") && call && nargs == 0)
        return i_stream_close(s);
    if (s->f == NULL)
        return 91;
    if (gx_ieq(name, "Line") && get)
        *result = gx_vfromi(s->line, GXV_LONG);
    else if (gx_ieq(name, "Column") && get)
        *result = gx_vfromi(s->col, GXV_LONG);
    else if (gx_ieq(name, "AtEndOfStream") && get)
    {
        if (s->mode != 1)
            return 54;
        *result = gx_vfromb(GX_B(i_look(s, 0) < 0));
    }
    else if (gx_ieq(name, "AtEndOfLine") && get)
    {
        int c;
        if (s->mode != 1)
            return 54;
        c = i_look(s, 0);
        *result = gx_vfromb(GX_B(c < 0 || c == '\n' || (c == '\r' && i_look(s, 1) == '\n')));
    }
    else if (gx_ieq(name, "Read") && call && nargs == 1)
    {
        int64_t n = gx_v2ll(args[0]);
        if (n < 0 || n > 0x7FFFFFFF)
            return 5;
        err = i_readtext(s, (int32_t)n, &text);
        result->vt = GXV_STRING;
        result->u.s = text;
    }
    else if ((gx_ieq(name, "ReadLine") || gx_ieq(name, "ReadAll")) && call && nargs == 0)
    {
        err = i_readtext(s, gx_ieq(name, "ReadLine") ? -1 : -2, &text);
        result->vt = GXV_STRING;
        result->u.s = text;
    }
    else if (gx_ieq(name, "Skip") && call && nargs == 1)
    {
        int64_t n = gx_v2ll(args[0]);
        if (n < 0 || n > 0x7FFFFFFF)
            return 5;
        return i_readtext(s, (int32_t)n, NULL);
    }
    else if (gx_ieq(name, "SkipLine") && call && nargs == 0)
        return i_readtext(s, -1, NULL);
    else if ((gx_ieq(name, "Write") && call && nargs == 1) || (gx_ieq(name, "WriteLine") && call && nargs <= 1))
    {
        if (s->mode == 1)
            return 54;
        if (nargs == 1 && args[0].vt == GXV_NULL)
            return 13;
        if (nargs == 1 && !gx_ismissing(args[0]))
            text = gx_v2s(args[0]);
        err = i_writetext(s, gx_cstr(text), i_slen(text));
        gx_sfree(&text);
        if (!err && gx_ieq(name, "WriteLine"))
            err = i_newline(s);
    }
    else if (gx_ieq(name, "WriteBlankLines") && call && nargs == 1)
    {
        int64_t n = gx_v2ll(args[0]);
        if (s->mode == 1)
            return 54;
        if (n < 0)
            return 5;
        while (n-- > 0 && !err)
            err = i_newline(s);
    }
    else
        return i_NONE;
    return err;
}

static int i_stream_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int err = i_stream_call((i_Stream *)o, name, kind, nargs, args, result);
    if (err == i_NONE)
        return 0;
    if (err != 0)
        gx_err(err);
    return 1;
}

const GxClass gx_textstream_class = {"TextStream", sizeof(i_Stream), NULL, NULL, i_stream_fields, i_stream_invoke, NULL};

/*---------------------------------------------------------------------------*/

static void i_give(GxVar *result, void *o)
{
    result->vt = GXV_OBJECT;
    result->u.o = o;
}

/*
 * A stream on path: mode ForReading 1, ForWriting 2, ForAppending 8; make: a file that is not there;
 * format: TristateTrue -1 UTF-16, TristateFalse 0 UTF-8, TristateUseDefault -2 what the file starts with says
 */
static int i_open(GxStr path, int64_t mode, int make, int64_t format, GxVar *result)
{
    i_Info f;
    i_Stream *s;
    unsigned char bom[3] = {0, 0, 0};
    FILE *file;
    size_t got = 0;
    int err, wide = format == -1;
    if (i_slen(path) == 0 || (mode != 1 && mode != 2 && mode != 8))
        return 5;
    if (i_wild(path))
        return 52;
    f = i_info(path);
    if (f.dir || (f.exists && mode != 1 && (f.attr & 1)))
        return 70;
    if (!f.exists && (mode == 1 || !make || !i_hasparent(path)) && !(mode == 1 && make))
        return i_absent(path, 0);
    if (!f.exists && mode == 1)
    {
        /* (reading, created: an empty one) */
        if (!i_hasparent(path))
            return 76;
        file = i_openfile(path, "wb", &err);
        if (file == NULL)
            return err;
        fclose(file);
    }
    if (f.exists && mode != 2)
    {
        file = i_openfile(path, "rb", &err);
        if (file == NULL)
            return err;
        got = fread(bom, 1, 3, file);
        fclose(file);
    }
    if (got >= 2 && ((bom[0] == 0xFF && bom[1] == 0xFE) || (bom[0] == 0xFE && bom[1] == 0xFF)))
    {
        if (format != 0)
            wide = bom[0] == 0xFF ? 1 : 2;
    }
    else if (format == -2)
        wide = 0;
    s = (i_Stream *)gx_onew(&gx_textstream_class);
    s->mode = (int)mode;
    s->wide = wide;
    s->line = s->col = 1;
    s->buf = i_alloc(i_BUFFER);
    err = 0;
    if (mode == 8 && got > 0)
    {
        /* where its end is */
        char c[8];
        s->f = i_openfile(path, "rb", &err);
        if (s->f != NULL)
        {
            s->mode = 1;
            if (wide && got >= 2)
                i_unit(s);
            while (i_take(s, c) > 0)
                ;
            fclose(s->f);
            s->f = NULL;
            s->mode = 8;
        }
    }
    if (err == 0)
        s->f = i_openfile(path, mode == 1 ? "rb" : mode == 2 ? "wb" : "ab", &err);
    if (err != 0)
    {
        GxObj *o = (GxObj *)s;
        gx_ofree(&o);
        return err;
    }
    if (mode == 1)
    {
        if (wide && got >= 2 && (bom[0] == 0xFF || bom[0] == 0xFE) && (bom[0] ^ bom[1]) == 1)
            i_unit(s);
        else if (!wide && got == 3 && bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF)
            i_byte(s), i_byte(s), i_byte(s);
    }
    else if (wide && got == 0)
        fwrite("\xFF\xFE", 1, 2, s->f);
    i_give(result, s);
    return 0;
}

static int i_create(GxStr path, int over, int wide, GxVar *result)
{
    i_Info f = i_info(path);
    if (f.exists && !f.dir && !over)
        return 58;
    return i_open(path, 2, 1, wide ? -1 : 0, result);
}

/*===========================================================================*/
/* File, Folder, Files, Folders, Drive, Drives                               */
/*===========================================================================*/

typedef struct
{
    GxObj base;
    GxStr path; /* absolute; a drive's its name */
    int dir;    /* a Folder, Folders */
} i_Item;

static void i_item_fields(GxObj *o)
{
    gx_sfree(&((i_Item *)o)->path);
}

static int i_file_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
static int i_list_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
static int i_drive_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);
static int i_drives_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);

const GxClass gx_file_class = {"File", sizeof(i_Item), NULL, NULL, i_item_fields, i_file_invoke, NULL};
const GxClass gx_folder_class = {"Folder", sizeof(i_Item), NULL, NULL, i_item_fields, i_file_invoke, NULL};
const GxClass gx_files_class = {"Files", sizeof(i_Item), NULL, NULL, i_item_fields, i_list_invoke, NULL};
const GxClass gx_folders_class = {"Folders", sizeof(i_Item), NULL, NULL, i_item_fields, i_list_invoke, NULL};
const GxClass gx_drive_class = {"Drive", sizeof(i_Item), NULL, NULL, i_item_fields, i_drive_invoke, NULL};
const GxClass gx_drives_class = {"Drives", sizeof(i_Item), NULL, NULL, i_item_fields, i_drives_invoke, NULL};

/* path's own reference goes into the object */
static void *i_item(const GxClass *cls, GxStr path, int dir)
{
    i_Item *it = (i_Item *)gx_onew(cls);
    it->path = path;
    it->dir = dir;
    return it;
}

/* GetFile, GetFolder */
static int i_get(GxStr path, int dir, GxVar *result)
{
    GxStr full;
    i_Info f;
    if (i_slen(path) == 0)
        return 5;
    full = i_abs(path);
    f = i_info(full);
    if (!f.exists || f.dir != dir)
    {
        int err = dir ? 76 : i_absent(full, 0);
        gx_sfree(&full);
        return err;
    }
    i_give(result, i_item(dir ? &gx_folder_class : &gx_file_class, full, dir));
    return 0;
}

static GxVar i_bigsize(double n)
{
    return n <= 2147483647.0 ? gx_vfromi((int64_t)n, GXV_LONG) : gx_vfromd(n, GXV_DOUBLE);
}

/*---------------------------------------------------------------------------*/

/* What Explorer calls it */
static GxStr i_type(GxStr path, int dir)
{
    GxStr ext, s;
#if defined(_WIN32)
    typedef DWORD_PTR(WINAPI * i_FnInfo)(LPCWSTR, DWORD, SHFILEINFOW *, UINT, UINT);
    HMODULE m = LoadLibraryW(L"shell32.dll");
    i_FnInfo fn = m != NULL ? (i_FnInfo)(void *)GetProcAddress(m, "SHGetFileInfoW") : NULL;
    SHFILEINFOW fi;
    memset(&fi, 0, sizeof(fi));
    if (fn != NULL)
    {
        wchar_t *w = i_wide(path);
        fn(w, 0, &fi, sizeof(fi), SHGFI_TYPENAME);
        free(w);
    }
    if (m != NULL)
        FreeLibrary(m);
    if (fi.szTypeName[0] != L'\0')
        return i_utf8(fi.szTypeName);
#endif
    if (dir)
        return i_new("File folder");
    ext = i_nameext(path, 1);
    if (ext == NULL)
        return i_new("File");
    s = gx_ucase(ext);
    gx_smove(&ext, &s);
    s = i_cat3(gx_cstr(ext), i_slen(ext), "", " File", 5);
    gx_sfree(&ext);
    return s;
}

/* Its 8.3 name, where the disk has them (whole: the path's) */
static GxStr i_short(GxStr path, int whole)
{
    GxStr s = gx_sref(path), n;
#if defined(_WIN32)
    wchar_t *w = i_wide(path), b[1024];
    DWORD k = GetShortPathNameW(w, b, 1024);
    free(w);
    if (k > 0 && k < 1024)
    {
        n = i_utf8(b);
        gx_smove(&s, &n);
    }
#endif
    if (!whole)
    {
        n = i_filename(s);
        gx_smove(&s, &n);
    }
    return s;
}

/* Name = n */
static int i_newname(i_Item *it, GxStr n)
{
    GxStr dir, to;
    int err;
    if (i_slen(n) == 0 || strpbrk(n->s, "\\/:") != NULL)
        return 5;
    if (i_wild(n))
        return 52;
    dir = i_parent(it->path);
    to = i_build(dir, n);
    gx_sfree(&dir);
    err = i_move(it->path, to, it->dir);
    if (err == 0)
        gx_smove(&it->path, &to);
    gx_sfree(&to);
    return err;
}

/* Copy, Move and Delete, and where a moved one is then */
static int i_itemdo(i_Item *it, int what, GxStr to, int flag)
{
    int err = i_info(it->path).exists ? i_all(what, it->dir, it->path, to, flag) : it->dir ? 76 : 53;
    if (err == 0 && what == DO_MOVE)
    {
        GxStr n = i_filename(it->path), full = i_endsep(to) ? i_build(to, n) : gx_sref(to), now = i_abs(full);
        gx_smove(&it->path, &now);
        gx_sfree(&n);
        gx_sfree(&full);
    }
    return err;
}

static int i_root(GxStr path)
{
    GxStr up = i_parent(path);
    int is = up == NULL;
    gx_sfree(&up);
    return is;
}

/*---------------------------------------------------------------------------*/

static int64_t i_optn(int32_t nargs, const GxVar *args, int32_t i, int64_t def)
{
    return nargs > i && !gx_ismissing(args[i]) ? gx_v2ll(args[i]) : def;
}

static int i_optb(int32_t nargs, const GxVar *args, int32_t i, int def)
{
    return nargs > i && !gx_ismissing(args[i]) ? gx_v2b(args[i]) != 0 : def;
}

static GxStr i_first(int32_t nargs, const GxVar *args)
{
    return nargs > 0 && !gx_ismissing(args[0]) ? gx_v2s(args[0]) : NULL;
}

/*---------------------------------------------------------------------------*/

static int i_file_call(i_Item *it, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int get = (kind & (GX_GET | GX_METHOD)) != 0 && nargs == 0, let = (kind & GX_LET) != 0 && nargs == 1, call = (kind & GX_METHOD) != 0;
    int gone = it->dir ? 76 : 53, err = 0;
    i_Info f;
    if (gx_ieq(name, "Name"))
    {
        if (let)
        {
            GxStr n = gx_v2s(args[0]);
            err = i_info(it->path).exists ? i_newname(it, n) : gone;
            gx_sfree(&n);
            return err;
        }
        if (!get)
            return i_NONE;
        result->u.s = i_filename(it->path);
        result->vt = GXV_STRING;
        return 0;
    }
    if (get)
    {
        GxStr s = NULL;
        int text = 1;
        if (gx_ieq(name, "Path"))
            s = gx_sref(it->path);
        else if (gx_ieq(name, "ShortPath"))
            s = i_short(it->path, 1);
        else if (gx_ieq(name, "ShortName"))
            s = i_short(it->path, 0);
        else if (gx_ieq(name, "Type"))
            s = i_type(it->path, it->dir);
        else
            text = 0;
        if (text)
        {
            result->vt = GXV_STRING;
            result->u.s = s;
            return 0;
        }
        if (gx_ieq(name, "ParentFolder"))
        {
            s = i_parent(it->path);
            i_give(result, s != NULL ? i_item(&gx_folder_class, s, 1) : NULL);
            return 0;
        }
        if (gx_ieq(name, "Drive"))
        {
            i_give(result, i_item(&gx_drive_class, i_drivename(it->path), 0));
            return 0;
        }
        if (it->dir && (gx_ieq(name, "Files") || gx_ieq(name, "SubFolders")))
        {
            int sub = gx_ieq(name, "SubFolders");
            i_give(result, i_item(sub ? &gx_folders_class : &gx_files_class, gx_sref(it->path), sub));
            return 0;
        }
        if (it->dir && gx_ieq(name, "IsRootFolder"))
        {
            *result = gx_vfromb(GX_B(i_root(it->path)));
            return 0;
        }
        f = i_info(it->path);
        text = 1;
        if (gx_ieq(name, "Attributes"))
            *result = gx_vfromi(f.attr, GXV_LONG);
        else if (gx_ieq(name, "Size"))
            *result = i_bigsize(it->dir && f.exists ? i_foldersize(it->path) : f.size);
        else if (gx_ieq(name, "DateCreated"))
            *result = gx_vfromd(f.created, GXV_DATE);
        else if (gx_ieq(name, "DateLastAccessed"))
            *result = gx_vfromd(f.accessed, GXV_DATE);
        else if (gx_ieq(name, "DateLastModified"))
            *result = gx_vfromd(f.modified, GXV_DATE);
        else
            text = 0;
        if (text)
        {
            if (!f.exists)
                memset(result, 0, sizeof(*result));
            return f.exists ? 0 : gone;
        }
    }
    if (gx_ieq(name, "Attributes") && let)
    {
        int64_t a = gx_v2ll(args[0]);
        if (a < 0 || (a & ~(int64_t)0xFFFF) != 0)
            return 5;
        return i_info(it->path).exists ? i_setattrs(it->path, (int)a) : gone;
    }
    if (gx_ieq(name, "Delete") && call && nargs <= 1)
        return i_itemdo(it, DO_DELETE, NULL, i_optb(nargs, args, 0, 0));
    if ((gx_ieq(name, "Copy") && call && nargs >= 1 && nargs <= 2) || (gx_ieq(name, "Move") && call && nargs == 1))
    {
        int over = i_optb(nargs, args, 1, 1);
        GxStr to = i_first(nargs, args);
        err = i_itemdo(it, gx_ieq(name, "Copy") ? DO_COPY : DO_MOVE, to, over);
        gx_sfree(&to);
        return err;
    }
    if (!it->dir && gx_ieq(name, "OpenAsTextStream") && call && nargs <= 2)
        return i_open(it->path, i_optn(nargs, args, 0, 1), 0, i_optn(nargs, args, 1, 0), result);
    if (it->dir && gx_ieq(name, "CreateTextFile") && call && nargs >= 1 && nargs <= 3)
    {
        int over = i_optb(nargs, args, 1, 1), wide = i_optb(nargs, args, 2, 0);
        GxStr n = i_first(nargs, args), full = n != NULL ? i_build(it->path, n) : NULL;
        err = i_create(full, over, wide, result);
        gx_sfree(&n);
        gx_sfree(&full);
        return err;
    }
    return i_NONE;
}

static int i_file_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int err = i_file_call((i_Item *)o, name, kind, nargs, args, result);
    if (err == i_NONE)
        return 0;
    if (err != 0)
        gx_err(err);
    return 1;
}

/*---------------------------------------------------------------------------*/

/* Files and SubFolders: the folder as it is when asked */
static int i_list_call(i_Item *it, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int get = (kind & (GX_GET | GX_METHOD)) != 0, err;
    if (get && nargs == 0 && (gx_ieq(name, "Count") || gx_ieq(name, "_NewEnum")))
    {
        i_Names l = {NULL, 0, 0};
        err = i_list(it->path, "*", it->dir ? 2 : 1, &l);
        if (err == 0 && gx_ieq(name, "Count"))
            *result = gx_vfromi(l.n, GXV_LONG);
        else if (err == 0)
        {
            GxVar *v = i_alloc(sizeof(GxVar) * ((size_t)l.n + 1));
            int32_t i;
            for (i = 0; i < l.n; ++i)
                i_give(&v[i], i_item(it->dir ? &gx_folder_class : &gx_file_class, i_build(it->path, l.s[i]), it->dir));
            result->u.a = gx_varray(l.n, v);
            result->vt = GXV_ARRAY | GXV_VARIANT;
            for (i = 0; i < l.n; ++i)
                gx_vfree(&v[i]);
            free(v);
        }
        i_names_free(&l);
        return err;
    }
    if (get && nargs == 1 && gx_ieq(name, "Item"))
    {
        GxStr full, one;
        if (args[0].vt != GXV_STRING)
            return 5;
        full = i_build(it->path, args[0].u.s);
        err = i_wild(full) || i_slen(args[0].u.s) == 0 ? 5 : i_get(full, it->dir, result);
        if (err == 0)
        {
            /* its name as the folder has it */
            i_Names l = {NULL, 0, 0};
            i_Item *f = (i_Item *)result->u.o;
            one = i_filename(f->path);
            i_list(it->path, gx_cstr(one), it->dir ? 2 : 1, &l);
            if (l.n == 1)
            {
                GxStr now = i_build(it->path, l.s[0]);
                gx_smove(&f->path, &now);
            }
            i_names_free(&l);
            gx_sfree(&one);
        }
        gx_sfree(&full);
        return err;
    }
    if (it->dir && (kind & GX_METHOD) && nargs == 1 && gx_ieq(name, "Add"))
    {
        GxStr n = gx_v2s(args[0]), full = i_build(it->path, n);
        err = i_slen(n) == 0 || strpbrk(n->s, "\\/:") != NULL ? 5 : i_createfolder(full);
        if (err == 0)
            err = i_get(full, 1, result);
        gx_sfree(&n);
        gx_sfree(&full);
        return err;
    }
    return i_NONE;
}

static int i_list_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int err = i_list_call((i_Item *)o, name, kind, nargs, args, result);
    if (err == i_NONE)
        return 0;
    if (err != 0)
        gx_err(err);
    return 1;
}

/*---------------------------------------------------------------------------*/

/* A drive as it may be given, "c", "C:", "C:\\", "\\\\server\\share", as its name; NULL: it is none */
static GxStr i_drivespec(GxStr s)
{
    const char *p = gx_cstr(s);
    int32_t n = i_slen(s);
    while (n > 1 && i_issep(p[n - 1]))
        --n;
#if defined(_WIN32) || defined(__MINT__)
    if ((n == 1 || (n == 2 && p[1] == ':')) && ((p[0] | 32) >= 'a' && (p[0] | 32) <= 'z'))
    {
        char b[3] = {(char)(p[0] & ~32), ':', '\0'};
        return i_new(b);
    }
#endif
#if defined(__MINT__)
    if (n == 2 && i_issep(p[0]))
    {
        char b[3] = {(char)(p[1] & ~32), ':', '\0'};
        return i_new(b);
    }
#elif defined(_WIN32)
    if (n > 4 && i_issep(p[0]) && i_issep(p[1]) && i_drivelen(p, n) == n)
    {
        int32_t i = 2;
        while (i < n && !i_issep(p[i]))
            ++i;
        return i < n - 1 ? gx_snew(p, n) : NULL;
    }
#else
    if (n == 1 && i_issep(p[0]))
        return i_new("/");
#endif
    return NULL;
}

static int i_drivethere(GxStr d)
{
#if defined(_WIN32)
    if (i_slen(d) == 2)
        return (GetLogicalDrives() >> (d->s[0] - 'A')) & 1;
    return i_info(d).dir;
#elif defined(__MINT__)
    return (Drvmap() >> (d->s[0] - 'A')) & 1;
#else
    return d != NULL;
#endif
}

/* Its root: "C:\\" */
static GxStr i_driveroot(GxStr d)
{
    return i_slen(d) == 1 && i_issep(d->s[0]) ? gx_sref(d) : i_cat3(gx_cstr(d), i_slen(d), "", i_SEP, 1);
}

/* Bytes: free 0 for this user, 1 all that is free, 2 the drive's; -1 not ready */
static double i_space(GxStr d, int what)
{
    GxStr root = i_driveroot(d);
    double r = -1;
#if defined(_WIN32)
    ULARGE_INTEGER v[3];
    wchar_t *w = i_wide(root);
    if (GetDiskFreeSpaceExW(w, &v[0], &v[2], &v[1]))
        r = (double)v[what].QuadPart;
    free(w);
#elif defined(__MINT__)
    long f[4];
    if (Dfree(f, d->s[0] - 'A' + 1) == 0)
        r = (double)(what == 2 ? f[1] : f[0]) * (double)f[2] * (double)f[3];
#else
    struct statvfs v;
    char b[4096];
    if (statvfs(i_sys(root, b, sizeof(b)), &v) == 0)
        r = (double)(what == 0 ? v.f_bavail : what == 1 ? v.f_bfree : v.f_blocks) * (double)v.f_frsize;
#endif
    gx_sfree(&root);
    return r;
}

static int i_drive_call(i_Item *it, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int get = (kind & (GX_GET | GX_METHOD)) != 0 && nargs == 0, letter = i_slen(it->path) == 2, space;
    if ((kind & GX_LET) && nargs == 1 && gx_ieq(name, "VolumeName"))
    {
#if defined(_WIN32)
        GxStr n = gx_v2s(args[0]), root = i_driveroot(it->path);
        wchar_t *w = i_wide(n), *r = i_wide(root);
        int err = SetVolumeLabelW(r, w) ? 0 : i_syserr();
        free(w);
        free(r);
        gx_sfree(&n);
        gx_sfree(&root);
        return err;
#else
        (void)args;
        return 70;
#endif
    }
    if (!get)
        return i_NONE;
    if (gx_ieq(name, "Path"))
        *result = gx_vfroms(it->path);
    else if (gx_ieq(name, "DriveLetter"))
    {
        result->vt = GXV_STRING;
        result->u.s = letter ? gx_snew(it->path->s, 1) : NULL;
    }
    else if (gx_ieq(name, "RootFolder"))
        i_give(result, i_item(&gx_folder_class, i_driveroot(it->path), 1));
    else if (gx_ieq(name, "IsReady"))
        *result = gx_vfromb(GX_B(i_space(it->path, 2) >= 0));
    else if ((space = gx_ieq(name, "AvailableSpace") ? 0 : gx_ieq(name, "FreeSpace") ? 1 : gx_ieq(name, "TotalSize") ? 2 : -1) >= 0)
    {
        double n = i_space(it->path, space);
        if (n < 0)
            return 71;
        *result = gx_vfromd(n, GXV_DOUBLE);
    }
    else if (gx_ieq(name, "DriveType"))
    {
        int t = 2;
#if defined(_WIN32)
        GxStr root = i_driveroot(it->path);
        wchar_t *w = i_wide(root);
        switch (GetDriveTypeW(w))
        {
        case DRIVE_REMOVABLE:
            t = 1;
            break;
        case DRIVE_FIXED:
            t = 2;
            break;
        case DRIVE_REMOTE:
            t = 3;
            break;
        case DRIVE_CDROM:
            t = 4;
            break;
        case DRIVE_RAMDISK:
            t = 5;
            break;
        default:
            t = 0;
        }
        free(w);
        gx_sfree(&root);
#elif defined(__MINT__)
        t = letter && it->path->s[0] <= 'B' ? 1 : 2;
#endif
        *result = gx_vfromi(t, GXV_LONG);
    }
    else if (gx_ieq(name, "FileSystem") || gx_ieq(name, "VolumeName") || gx_ieq(name, "SerialNumber"))
    {
        GxStr s = NULL;
        int32_t serial = 0;
#if defined(_WIN32)
        GxStr root = i_driveroot(it->path);
        wchar_t *w = i_wide(root), vol[MAX_PATH + 1] = L"", fs[MAX_PATH + 1] = L"";
        DWORD num = 0;
        BOOL ok = GetVolumeInformationW(w, vol, MAX_PATH, &num, NULL, NULL, fs, MAX_PATH);
        int err = ok ? 0 : i_syserr();
        free(w);
        gx_sfree(&root);
        if (!ok)
            return err;
        serial = (int32_t)num;
        s = gx_ieq(name, "FileSystem") ? i_utf8(fs) : gx_ieq(name, "VolumeName") ? i_utf8(vol) : NULL;
#endif
        if (gx_ieq(name, "SerialNumber"))
            *result = gx_vfromi(serial, GXV_LONG);
        else
        {
            result->vt = GXV_STRING;
            result->u.s = s;
        }
    }
    else if (gx_ieq(name, "ShareName"))
    {
        GxStr s = NULL;
#if defined(_WIN32)
        if (!letter)
            s = gx_sref(it->path);
        else
        {
            typedef DWORD(WINAPI * i_FnConn)(LPCWSTR, LPWSTR, LPDWORD);
            HMODULE m = LoadLibraryW(L"mpr.dll");
            i_FnConn fn = m != NULL ? (i_FnConn)(void *)GetProcAddress(m, "WNetGetConnectionW") : NULL;
            wchar_t *w = i_wide(it->path), b[1024] = L"";
            DWORD n = 1024;
            if (fn != NULL && fn(w, b, &n) == NO_ERROR)
                s = i_utf8(b);
            free(w);
            if (m != NULL)
                FreeLibrary(m);
        }
#endif
        result->vt = GXV_STRING;
        result->u.s = s;
    }
    else
        return i_NONE;
    return 0;
}

static int i_drive_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int err = i_drive_call((i_Item *)o, name, kind, nargs, args, result);
    if (err == i_NONE)
        return 0;
    if (err != 0)
        gx_err(err);
    return 1;
}

/* GetDrive, Drives(d) */
static int i_getdrive(GxStr s, GxVar *result)
{
    GxStr d = i_drivespec(s);
    if (d == NULL)
        return 5;
    if (!i_drivethere(d))
    {
        gx_sfree(&d);
        return 68;
    }
    i_give(result, i_item(&gx_drive_class, d, 0));
    return 0;
}

static int i_drives_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxVar v[32];
    int32_t n = 0, i;
    (void)o;
    if (!(kind & (GX_GET | GX_METHOD)))
        return 0;
    if (gx_ieq(name, "Item") && nargs == 1)
    {
        GxStr s = gx_v2s(args[0]);
        int err = i_getdrive(s, result);
        gx_sfree(&s);
        if (err != 0)
            gx_err(err);
        return 1;
    }
    if (nargs != 0 || (!gx_ieq(name, "Count") && !gx_ieq(name, "_NewEnum")))
        return 0;
    memset(v, 0, sizeof(v));
#if defined(_WIN32) || defined(__MINT__)
    for (i = 0; i < 26; ++i)
    {
        char b[3] = {(char)('A' + i), ':', '\0'};
        GxStr d = i_new(b);
        if (i_drivethere(d))
            i_give(&v[n++], i_item(&gx_drive_class, d, 0));
        else
            gx_sfree(&d);
    }
#else
    i_give(&v[n++], i_item(&gx_drive_class, i_new("/"), 0));
#endif
    if (gx_ieq(name, "Count"))
        *result = gx_vfromi(n, GXV_LONG);
    else
    {
        result->vt = GXV_ARRAY | GXV_VARIANT;
        result->u.a = gx_varray(n, v);
    }
    for (i = 0; i < n; ++i)
        gx_vfree(&v[i]);
    return 1;
}

/*===========================================================================*/
/* FileSystemObject                                                          */
/*===========================================================================*/

/* GetSpecialFolder: WindowsFolder 0, SystemFolder 1, TemporaryFolder 2 (the only one but on Windows) */
static GxStr i_special(int64_t which)
{
#if defined(_WIN32)
    wchar_t w[MAX_PATH + 1] = L"";
    UINT n = which == 0 ? GetWindowsDirectoryW(w, MAX_PATH) : which == 1 ? GetSystemDirectoryW(w, MAX_PATH) : GetTempPathW(MAX_PATH, w);
    GxStr s, full;
    if (n == 0)
        return NULL;
    s = i_utf8(w);
    full = i_abs(s);
    gx_sfree(&s);
    return full;
#else
    const char *t = getenv("TMPDIR");
    GxStr s, full;
    if (which != 2)
        return NULL;
    s = i_new(t != NULL && *t != '\0' ? t : "/tmp");
    full = i_abs(s);
    gx_sfree(&s);
    return full;
#endif
}

static GxStr i_tempname(void)
{
    static uint32_t seed = 0;
    char b[24];
    if (seed == 0)
        seed = (uint32_t)time(NULL) ^ ((uint32_t)clock() << 12) ^ (uint32_t)(uintptr_t)b;
    seed = seed * 1103515245u + 12345u;
    snprintf(b, sizeof(b), "rad%05X.tmp", (unsigned)((seed >> 8) & 0xFFFFF));
    return i_new(b);
}

/* A program file's version, "1.2.3.4"; "" it has none */
static GxStr i_version(GxStr path)
{
    GxStr r = NULL;
#if defined(_WIN32)
    typedef DWORD(WINAPI * i_FnSize)(LPCWSTR, LPDWORD);
    typedef BOOL(WINAPI * i_FnGet)(LPCWSTR, DWORD, DWORD, LPVOID);
    typedef BOOL(WINAPI * i_FnAsk)(LPCVOID, LPCWSTR, LPVOID *, PUINT);
    HMODULE m = LoadLibraryW(L"version.dll");
    i_FnSize size = m != NULL ? (i_FnSize)(void *)GetProcAddress(m, "GetFileVersionInfoSizeW") : NULL;
    i_FnGet get = m != NULL ? (i_FnGet)(void *)GetProcAddress(m, "GetFileVersionInfoW") : NULL;
    i_FnAsk ask = m != NULL ? (i_FnAsk)(void *)GetProcAddress(m, "VerQueryValueW") : NULL;
    if (size != NULL && get != NULL && ask != NULL)
    {
        wchar_t *w = i_wide(path);
        DWORD none, n = size(w, &none);
        void *b = n > 0 ? malloc(n) : NULL;
        VS_FIXEDFILEINFO *v = NULL;
        UINT k = 0;
        if (b != NULL && get(w, 0, n, b) && ask(b, L"\\", (LPVOID *)&v, &k) && v != NULL)
        {
            char t[64];
            snprintf(t, sizeof(t), "%u.%u.%u.%u", (unsigned)(v->dwFileVersionMS >> 16), (unsigned)(v->dwFileVersionMS & 0xFFFF),
                     (unsigned)(v->dwFileVersionLS >> 16), (unsigned)(v->dwFileVersionLS & 0xFFFF));
            r = i_new(t);
        }
        free(b);
        free(w);
    }
    if (m != NULL)
        FreeLibrary(m);
#else
    (void)path;
#endif
    return r;
}

/*---------------------------------------------------------------------------*/

enum
{
    F_BUILDPATH,
    F_COPYFILE,
    F_COPYFOLDER,
    F_CREATEFOLDER,
    F_CREATETEXTFILE,
    F_DELETEFILE,
    F_DELETEFOLDER,
    F_DRIVEEXISTS,
    F_FILEEXISTS,
    F_FOLDEREXISTS,
    F_ABSOLUTE,
    F_BASE,
    F_DRIVE,
    F_DRIVENAME,
    F_EXTENSION,
    F_FILE,
    F_FILENAME,
    F_VERSION,
    F_FOLDER,
    F_PARENT,
    F_SPECIAL,
    F_STANDARD,
    F_TEMPNAME,
    F_MOVEFILE,
    F_MOVEFOLDER,
    F_OPENTEXTFILE,
    F_DRIVES
};

static const struct
{
    const char *name;
    int32_t min;
    int32_t max;
} i_FSO[] = {{"BuildPath", 2, 2}, {"CopyFile", 2, 3}, {"CopyFolder", 2, 3}, {"CreateFolder", 1, 1}, {"CreateTextFile", 1, 3},
             {"DeleteFile", 1, 2}, {"DeleteFolder", 1, 2}, {"DriveExists", 1, 1}, {"FileExists", 1, 1}, {"FolderExists", 1, 1},
             {"GetAbsolutePathName", 1, 1}, {"GetBaseName", 1, 1}, {"GetDrive", 1, 1}, {"GetDriveName", 1, 1}, {"GetExtensionName", 1, 1},
             {"GetFile", 1, 1}, {"GetFileName", 1, 1}, {"GetFileVersion", 1, 1}, {"GetFolder", 1, 1}, {"GetParentFolderName", 1, 1},
             {"GetSpecialFolder", 1, 1}, {"GetStandardStream", 1, 2}, {"GetTempName", 0, 0}, {"MoveFile", 2, 2}, {"MoveFolder", 2, 2},
             {"OpenTextFile", 1, 4}, {"Drives", 0, 0}, {NULL, 0, 0}};

static int i_fso_call(int id, int32_t nargs, GxVar *args, GxStr a, GxStr b, int flag, GxVar *result)
{
    GxStr s = NULL;
    i_Info f;
    int yes;
    switch (id)
    {
    case F_BUILDPATH:
        s = i_build(a, b);
        break;
    case F_ABSOLUTE:
        s = i_abs(a);
        break;
    case F_BASE:
        s = i_nameext(a, 0);
        break;
    case F_EXTENSION:
        s = i_nameext(a, 1);
        break;
    case F_FILENAME:
        s = i_filename(a);
        break;
    case F_PARENT:
        s = i_parent(a);
        break;
    case F_DRIVENAME:
        s = i_drivename(a);
        break;
    case F_TEMPNAME:
        s = i_tempname();
        break;
    case F_VERSION:
        if (!i_info(a).exists)
            return i_absent(a, 0);
        s = i_version(a);
        break;
    case F_COPYFILE:
    case F_COPYFOLDER:
        return i_all(DO_COPY, id == F_COPYFOLDER, a, b, flag);
    case F_MOVEFILE:
    case F_MOVEFOLDER:
        return i_all(DO_MOVE, id == F_MOVEFOLDER, a, b, 0);
    case F_DELETEFILE:
    case F_DELETEFOLDER:
        return i_all(DO_DELETE, id == F_DELETEFOLDER, a, NULL, flag);
    case F_CREATEFOLDER:
        yes = i_createfolder(a);
        return yes != 0 ? yes : i_get(a, 1, result);
    case F_CREATETEXTFILE:
        return i_create(a, flag, i_optb(nargs, args, 2, 0), result);
    case F_OPENTEXTFILE:
        return i_open(a, i_optn(nargs, args, 1, 1), i_optb(nargs, args, 2, 0), i_optn(nargs, args, 3, 0), result);
    case F_DRIVEEXISTS:
        s = i_drivespec(a);
        yes = s != NULL && i_drivethere(s);
        gx_sfree(&s);
        *result = gx_vfromb(GX_B(yes));
        return 0;
    case F_FILEEXISTS:
    case F_FOLDEREXISTS:
        f = i_info(a);
        *result = gx_vfromb(GX_B(f.exists && f.dir == (id == F_FOLDEREXISTS) && !(id == F_FILEEXISTS && i_endsep(a))));
        return 0;
    case F_FILE:
    case F_FOLDER:
        return i_get(a, id == F_FOLDER, result);
    case F_DRIVE:
        return i_getdrive(a, result);
    case F_DRIVES:
        i_give(result, i_item(&gx_drives_class, NULL, 0));
        return 0;
    case F_SPECIAL:
    {
        int64_t which = gx_v2ll(args[0]);
        if (which < 0 || which > 2)
            return 5;
        s = i_special(which);
        yes = s != NULL ? i_get(s, 1, result) : 76;
        gx_sfree(&s);
        return yes;
    }
    case F_STANDARD:
    {
        int64_t which = gx_v2ll(args[0]);
        i_Stream *st;
        if (which < 0 || which > 2)
            return 5;
        st = (i_Stream *)gx_onew(&gx_textstream_class);
        st->f = which == 0 ? stdin : which == 1 ? stdout : stderr;
        st->std = 1;
        st->mode = which == 0 ? 1 : 2;
        st->line = st->col = 1;
        i_give(result, st);
        return 0;
    }
    default:
        return i_NONE;
    }
    result->vt = GXV_STRING;
    result->u.s = s;
    return 0;
}

static int i_fso_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    GxStr a = NULL, b = NULL;
    int id, err, flag, two;
    (void)o;
    for (id = 0; i_FSO[id].name != NULL && !gx_ieq(name, i_FSO[id].name); ++id)
        ;
    if (i_FSO[id].name == NULL || !(kind & (GX_METHOD | GX_GET)))
        return 0;
    if (nargs < i_FSO[id].min || nargs > i_FSO[id].max)
    {
        if (id == F_DRIVES)
            return 0; /* Drives("C"): its Item */
        gx_err(450);
    }
    two = id == F_BUILDPATH || id == F_COPYFILE || id == F_COPYFOLDER || id == F_MOVEFILE || id == F_MOVEFOLDER;
    /* (numbers first: a value that is none leaves no text behind) */
    flag = i_optb(nargs, args, two ? 2 : 1, !(id == F_DELETEFILE || id == F_DELETEFOLDER));
    if (id == F_OPENTEXTFILE)
    {
        i_optn(nargs, args, 1, 1);
        i_optn(nargs, args, 3, 0);
    }
    if (id != F_SPECIAL && id != F_STANDARD)
        a = i_first(nargs, args);
    if (two)
        b = i_first(1, args + 1);
    err = i_fso_call(id, nargs, args, a, b, flag, result);
    gx_sfree(&a);
    gx_sfree(&b);
    if (err != 0)
        gx_err(err);
    return 1;
}

const GxClass gx_filesystemobject_class = {"FileSystemObject", sizeof(GxObj), NULL, NULL, NULL, i_fso_invoke, NULL};
