/* AESXCL: the file system for the drive, folder and file lists (ax_desc.c) -- each system its own; here Windows's
 * (its wide calls, UTF-8 names) and POSIX's.  Apart from the AES's headers, so the two never meet.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dirent.h>
#ifdef AESXCL_TOS
#include <osbind.h>
#endif
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int ax_fs_match(const char *mask, const char *name);
char *ax_fs_list(const char *dir, int dirs, const char *mask, int hidden, int system);
char *ax_fs_drives(void);
void ax_fs_cwd(char *out, int room);
int ax_fs_is_dir(const char *path);

struct names {
    char **s;
    int n, cap;
};

static void add(struct names *l, const char *s)
{
    if (l->n == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 32;
        l->s = realloc(l->s, (size_t)l->cap * sizeof(*l->s));
    }
    size_t k = strlen(s) + 1;
    l->s[l->n] = malloc(k);
    memcpy(l->s[l->n++], s, k);
}

static int nocase(const void *a, const void *b)
{
    const unsigned char *x = *(const unsigned char *const *)a, *y = *(const unsigned char *const *)b;
    for (; *x && tolower(*x) == tolower(*y); x++, y++)
        ;
    return tolower(*x) - tolower(*y);
}

/* the names, sorted (case aside), one a line: malloc'd */
static char *joined(struct names *l)
{
    qsort(l->s, (size_t)l->n, sizeof(*l->s), nocase);
    size_t room = 1;
    for (int i = 0; i < l->n; i++)
        room += strlen(l->s[i]) + 1;
    char *out = malloc(room), *w = out;
    for (int i = 0; i < l->n; i++) {
        size_t k = strlen(l->s[i]);
        memcpy(w, l->s[i], k);
        w += k;
        if (i + 1 < l->n)
            *w++ = '\n';
        free(l->s[i]);
    }
    *w = 0;
    free(l->s);
    return out;
}

static int glob(const char *p, const char *s)
{
    if (!*p)
        return !*s;
    if (*p == '*')
        return glob(p + 1, s) || (*s && glob(p, s + 1));
    if (!*s)
        return 0;
    if (*p == '?' || tolower((unsigned char)*p) == tolower((unsigned char)*s))
        return glob(p + 1, s + 1);
    return 0;
}

/* a name against a mask of patterns, ';' between them ("*.c;*.h"); "*.*" is every name, as DOS's */
int ax_fs_match(const char *mask, const char *name)
{
    if (!mask || !*mask)
        return 1;
    for (const char *m = mask; *m;) {
        size_t k = strcspn(m, ";");
        char one[256];
        snprintf(one, sizeof(one), "%.*s", (int)k, m);
        char *p = one;
        while (*p == ' ')
            p++;
        for (char *e = p + strlen(p); e > p && e[-1] == ' ';)
            *--e = 0;
        if (*p && (!strcmp(p, "*.*") ? 1 : glob(p, name)))
            return 1;
        m += k;
        if (*m)
            m++;
    }
    return 0;
}

/* a folder's folders (dirs) or its files matching mask, one a line, sorted; hidden and system ones only when
 * asked: malloc'd ("" for none or no folder) */
char *ax_fs_list(const char *dir, int dirs, const char *mask, int hidden, int system)
{
    struct names l = { 0 };
#ifdef _WIN32
    char u[MAX_PATH * 3];
    wchar_t w[MAX_PATH + 8];
    size_t n = strlen(dir);
    snprintf(u, sizeof(u), "%s%s*", dir, n && !strchr("\\/", dir[n - 1]) ? "\\" : "");
    MultiByteToWideChar(CP_UTF8, 0, u, -1, w, MAX_PATH + 8);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(w, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
                continue;
            int isdir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            if (isdir != (dirs != 0) || ((fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) && !hidden) ||
                ((fd.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) && !system))
                continue;
            WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, u, sizeof(u), NULL, NULL);
            if (dirs || ax_fs_match(mask, u))
                add(&l, u);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
#else
    (void)system;
    DIR *d = opendir(*dir ? dir : ".");
    struct dirent *e;
    while (d && (e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || (e->d_name[0] == '.' && !hidden))
            continue;
        char full[4096];
        snprintf(full, sizeof(full), "%s/%s", dir, e->d_name);
        if (ax_fs_is_dir(full) != (dirs != 0))
            continue;
        if (dirs || ax_fs_match(mask, e->d_name))
            add(&l, e->d_name);
    }
    if (d)
        closedir(d);
#endif
    return joined(&l);
}

/* the drives, one a line ("C:"); "/" where there are none */
char *ax_fs_drives(void)
{
    struct names l = { 0 };
#ifdef _WIN32
    DWORD bits = GetLogicalDrives();
    for (int i = 0; i < 26; i++)
        if (bits & (1u << i)) {
            char d[3] = { (char)('A' + i), ':', 0 };
            add(&l, d);
        }
#elif defined(AESXCL_TOS)                    /* (without MiNT no "/" that holds the drives: each one's folder) */
    extern int __mint;
    long bits = Dsetdrv(Dgetdrv());
    for (int i = 0; i < 26 && !__mint; i++)
        if (bits & (1L << i)) {
            char d[3] = { '/', (char)('a' + i), 0 };
            add(&l, d);
        }
    if (__mint)
        add(&l, "/");
#else
    add(&l, "/");
#endif
    return joined(&l);
}

void ax_fs_cwd(char *out, int room)
{
#ifdef _WIN32
    wchar_t w[MAX_PATH];
    if (!GetCurrentDirectoryW(MAX_PATH, w))
        w[0] = 0;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out, room, NULL, NULL);
#else
    if (!getcwd(out, (size_t)room))
        snprintf(out, (size_t)room, "/");
#endif
}

int ax_fs_is_dir(const char *path)
{
#ifdef _WIN32
    wchar_t w[MAX_PATH + 8];
    MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH + 8);
    DWORD a = GetFileAttributesW(w);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    return !stat(path, &st) && S_ISDIR(st.st_mode);
#endif
}
