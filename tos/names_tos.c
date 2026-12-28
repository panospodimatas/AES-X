/* AES-X on Atari TOS: file names between C's (Unix's) and GEMDOS's -- MiNTLib's own six calls (its unx2dos.c's, which
 * the linker then leaves out), so that a program's names are the same with FreeMiNT and without it (EmuTOS alone):
 *   /d/DIR/X   D:\DIR\X      MiNTLib knows a drive's folder under MiNT only (u:\'s); without it /dev/d/DIR/X alone,
 *                            and its getcwd said /dev/d/DIR
 *   /tmp/X     TMPDIR's X    (no /tmp without MiNT; TMPDIR, if nothing set it: C:\TEMP or C:\TMP if there is one, else
 *                            the folder the program started in)
 * The rest as MiNTLib's: /dev/X a drive, /dev/NAME and /pipe/NAME MiNT's (without it NAME:, 1 returned: a device),
 * UNIXMODE's root drive (_rootdir), GEMDOS's names in small letters where the file system has capitals only.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <osbind.h>

extern int __mint;                          /* (MiNTLib's: FreeMiNT's version, 0 without it) */
extern char _rootdir;

int _unx2dos(const char *, char *, size_t);
int _dos2unx(const char *, char *, size_t);

int gx_tos_names;                           /* (named by what every program has, so that this file is taken) */
#if !defined(__mc68020__)
extern int aesx_fast;                       /* (and by it fast.o: tos\build.py) */
int *gx_tos_uses_fast = &aesx_fast;
#endif
extern int aesx_heap;                       /* (and heap_tos.c: malloc) */
int *gx_tos_uses_heap = &aesx_heap;
extern int aesx_clock;                      /* (and clock_tos.c: gettimeofday) */
int *gx_tos_uses_clock = &aesx_clock;

static int slash(char c) { return c == '/' || c == '\\'; }

/* a drive's letter that this machine has, no MiNT there */
static int drive(char c)
{
    c = (char)toupper((unsigned char)c);
    return !__mint && c >= 'A' && c <= 'Z' && ((Dsetdrv(Dgetdrv()) >> (c - 'A')) & 1);
}

static char g_temp[256];                    /* /tmp without MiNT, "" as it is */

static int folder(const char *name)
{
    struct stat st;
    return stat(name, &st) == 0 && S_ISDIR(st.st_mode);
}

__attribute__((constructor)) static void temp_folder(void)
{
    char at[sizeof(g_temp)];
    const char *t = getenv("TMPDIR");
    if (__mint || folder("/tmp"))
        return;
    if (!t)
        t = getenv("TEMP");
    if (!t) {
        int c = Dsetdrv(Dgetdrv()) & 4;     /* (a drive C:) */
        t = c && folder("/c/temp") ? "/c/temp" : c && folder("/c/tmp") ? "/c/tmp" : getcwd(at, sizeof(at));
        if (!t)
            return;
        setenv("TMPDIR", t, 1);
    }
    if (strncmp(t, "/tmp", 4) != 0 && strlen(t) < sizeof(g_temp))
        strcpy(g_temp, t);
}

int _unx2dos(const char *un, char *dos, size_t len)
{
    char temp[1024];
    if (g_temp[0] && !strncmp(un, "/tmp", 4) && (!un[4] || slash(un[4])) && strlen(un) + strlen(g_temp) < sizeof(temp)) {
        strcat(strcpy(temp, g_temp), un + 4);
        un = temp;
    }
    const char *from = un;
    char *to = dos, *end = dos + len - 1;
    const char *lead = "";
    char letter[4] = "";
    if (!strncmp(un, "/dev/", 5)) {
        if (isalnum((unsigned char)un[5]) && (!un[6] || slash(un[6]))) {
            letter[0] = un[5], letter[1] = ':';
            from = un + 6;
        } else if (__mint) {
            lead = "U:\\dev\\", from = un + 5;
        } else {
            strncpy(dos, un + 5, len - 1), dos[len - 1] = 0;
            if (strlen(dos) + 1 < len)
                strcat(dos, ":");
            if (!strcmp(dos, "tty:"))
                strcpy(dos, "con:");
            return 1;
        }
    } else if (__mint && !strncmp(un, "/pipe/", 6)) {
        lead = "U:\\pipe\\", from = un + 6;
    } else if (un[0] == '/' && un[1] && (!un[2] || slash(un[2])) && drive(un[1])) {
        letter[0] = un[1], letter[1] = ':';
        if (!un[2])
            letter[2] = '\\';
        from = un + 2;
    } else if ((un[0] == 'u' || un[0] == 'U') && un[1] == ':' && slash(un[2]) && un[3] && (!un[4] || slash(un[4])) &&
               drive(un[3])) {
        letter[0] = un[3], letter[1] = ':';
        from = un + 4;
    } else if (un[0] == '/' && _rootdir) {
        letter[0] = _rootdir, letter[1] = ':';
    }
    if (letter[0])
        lead = letter;
    while (*lead && to < end)
        *to++ = *lead++;
    for (; *from && to < end; from++) {
        if (!__mint && slash(*from) && slash(from[1]) && from != un)
            continue;                       /* (DIR//X: one, GEMDOS's) */
        *to++ = *from == '/' ? '\\' : *from;
    }
    *to = 0;
    if (*from) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return 0;
}

int _dos2unx(const char *dos, char *un, size_t len)
{
    char *to = un, *end = un + len - 1;
    char lead[8] = "";
    if (dos[0] && dos[1] == ':') {
        char d = (char)tolower((unsigned char)dos[0]);
        dos += 2;
        if (d != _rootdir) {
            char *p = lead;
            if (__mint && _rootdir != 'u')
                strcpy(p, "/dev"), p += 4;
            *p++ = '/', *p++ = d, *p = 0;
        }
        if (!slash(*dos) && (*dos || __mint || !lead[0]))   /* (without MiNT D: is /d, as MiNT's getcwd has it) */
            strcat(lead, "/");
        else if (!__mint && !dos[1] && lead[0])
            dos++;                          /* (and D:\\) */
    }
    for (const char *p = lead; *p && to < end; p++)
        *to++ = *p;
    for (; *dos && to < end; dos++)
        *to++ = *dos == '\\' ? '/' : __mint <= 6 ? (char)tolower((unsigned char)*dos) : *dos;
    *to = 0;
    if (*dos) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return 0;
}

int unx2dos(const char *un, char *dos) { return _unx2dos(un, dos, 1024); }
int dos2unx(const char *dos, char *un) { return _dos2unx(dos, un, 1024); }

/* a list of folders (PATH), its names one by one */
static int list(const char *from, char *to, size_t len, const char *seps, char sep,
                int (*one)(const char *, char *, size_t))
{
    char name[1024];
    size_t at = 0;
    to[0] = 0;
    while (*from) {
        size_t n = strcspn(from, seps), k = n < sizeof(name) - 1 ? n : sizeof(name) - 1;
        memcpy(name, from, k), name[k] = 0;
        from += n;
        one(name, to + at, len - at);
        at += strlen(to + at);
        if (!*from || len - at <= 10)
            break;
        to[at++] = sep, to[at] = 0;
        from++;
    }
    return 0;
}

int _path_unx2dos(const char *un, char *dos, size_t len) { return list(un, dos, len, ":", ',', _unx2dos); }
int _path_dos2unx(const char *dos, char *un, size_t len) { return list(dos, un, len, ";,", ':', _dos2unx); }
