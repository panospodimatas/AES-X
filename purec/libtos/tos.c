/*
 * tos.c - libtos for Pure C programs on Windows (AES-X's Pure C track): GEMDOS, BIOS and XBIOS
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The calls of <osbind.h> answered on Windows's own: files and folders by their Atari paths, which
 * are Windows's ("C:\DATA\NOTES.TXT"; UTF-8 names), Fsfirst's DTA with long names (as GemX's),
 * memory, the console, the date and time, the keyboard's shift state.  What an ST had and a PC
 * program cannot reach answers EINVFN or an empty value: the screen's memory (Physbase is NULL),
 * exception vectors, the floppies, the sound chip, the DSP, the MFP.  Supexec calls its routine as
 * it is, so a routine that reads the ST's low memory ($4BA, $5A0 ...) crashes: purecheck finds
 * those (doc\sdk.md, "Pure C programs").
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#include <direct.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/osbind.h"
#include "../include/gemerror.h"
#include "../include/basepage.h"

typedef uint8_t UBYTE;
struct keytbl {
    const UBYTE *norm, *shft, *caps, *altnorm, *altshft, *altcaps, *dead;
    int features;
};
#include "keyb_us.h"

/* ---- paths: UTF-8 to Windows's wide ones ---- */

static wchar_t *wide(const char *s)
{
    int n;
    wchar_t *w;
    if (!s)
        return NULL;
    n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (n <= 0)
        n = MultiByteToWideChar(CP_ACP, 0, s, -1, NULL, 0);
    w = malloc((size_t)(n > 0 ? n : 1) * sizeof(wchar_t));
    if (!w)
        return NULL;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, w, n))
        MultiByteToWideChar(CP_ACP, 0, s, -1, w, n);      /* a source in the ST's own character set */
    return w;
}

static void narrow(const wchar_t *w, char *out, int room)
{
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, room, NULL, NULL))
        out[0] = 0;
}

/* Windows's last error as GEMDOS's */
static __tosarg oserr(__tosarg dflt)
{
    switch (GetLastError()) {
    case ERROR_FILE_NOT_FOUND:      return EFILNF;
    case ERROR_PATH_NOT_FOUND:
    case ERROR_BAD_PATHNAME:
    case ERROR_INVALID_NAME:        return EPTHNF;
    case ERROR_TOO_MANY_OPEN_FILES: return ENHNDL;
    case ERROR_ACCESS_DENIED:
    case ERROR_SHARING_VIOLATION:
    case ERROR_LOCK_VIOLATION:
    case ERROR_WRITE_PROTECT:
    case ERROR_DIR_NOT_EMPTY:
    case ERROR_ALREADY_EXISTS:
    case ERROR_FILE_EXISTS:         return EACCDN;
    case ERROR_INVALID_HANDLE:      return EIHNDL;
    case ERROR_NOT_ENOUGH_MEMORY:
    case ERROR_OUTOFMEMORY:         return ENSMEM;
    case ERROR_INVALID_DRIVE:       return EDRIVE;
    case ERROR_NOT_SAME_DEVICE:     return ENSAME;
    case ERROR_NO_MORE_FILES:       return ENMFIL;
    }
    return dflt;
}

/* ---- handles: 0 to 5 the standard ones, files from 6 ---- */

#define NHANDLES 128
#define FIRSTFILE 6
static HANDLE handles[NHANDLES];

static HANDLE std_handle(int h)
{
    DWORD which = h == GSH_CONIN ? STD_INPUT_HANDLE : h == GSH_CONOUT ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE;
    return GetStdHandle(which);
}

static HANDLE handle_of(int h)
{
    if (h >= 0 && h < NHANDLES && handles[h])
        return handles[h];
    if (h >= 0 && h < FIRSTFILE)
        return h == GSH_PRN ? INVALID_HANDLE_VALUE : std_handle(h == GSH_AUX ? GSH_CONOUT : h);
    return INVALID_HANDLE_VALUE;
}

static int new_handle(HANDLE f)
{
    int h;
    for (h = FIRSTFILE; h < NHANDLES; h++)
        if (!handles[h]) {
            handles[h] = f;
            return h;
        }
    CloseHandle(f);
    return (int)ENHNDL;
}

static __tosarg f_open(const char *path, int mode, int create, int attr)
{
    static const DWORD access[] = { GENERIC_READ, GENERIC_WRITE, GENERIC_READ | GENERIC_WRITE };
    wchar_t *w = wide(path);
    HANDLE f;
    if (!w)
        return EPTHNF;
    f = CreateFileW(w, create ? GENERIC_READ | GENERIC_WRITE : access[mode & 3 ? (mode & 3) % 3 : 0],
                    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, create ? CREATE_ALWAYS : OPEN_EXISTING,
                    create && (attr & FA_RDONLY) ? FILE_ATTRIBUTE_READONLY : FILE_ATTRIBUTE_NORMAL, NULL);
    free(w);
    if (f == INVALID_HANDLE_VALUE)
        return oserr(create ? EACCDN : EFILNF);
    return new_handle(f);
}

/* ---- Fsfirst and Fsnext: the search's state kept beside the DTA, the DTA's reserved bytes its number ---- */

#define NSEARCH 32
static struct search {
    HANDLE find;
    int attr;
    void *dta;
} searches[NSEARCH];

static _DTA own_dta;
static _DTA *dta = &own_dta;

static int wanted(const WIN32_FIND_DATAW *fd, int attr)
{
    DWORD a = fd->dwFileAttributes;
    if ((a & FILE_ATTRIBUTE_DIRECTORY) && !(attr & FA_DIR))
        return 0;
    if ((a & FILE_ATTRIBUTE_HIDDEN) && !(attr & FA_HIDDEN))
        return 0;
    if ((a & FILE_ATTRIBUTE_SYSTEM) && !(attr & FA_SYSTEM))
        return 0;
    return 1;
}

static void fill_dta(_DTA *d, const WIN32_FIND_DATAW *fd)
{
    FILETIME local;
    WORD date = 0, time = 0;
    DWORD a = fd->dwFileAttributes;
    FileTimeToLocalFileTime(&fd->ftLastWriteTime, &local);
    FileTimeToDosDateTime(&local, &date, &time);
    d->dta_attribute = (unsigned char)((a & FILE_ATTRIBUTE_READONLY ? FA_RDONLY : 0) |
                                       (a & FILE_ATTRIBUTE_HIDDEN ? FA_HIDDEN : 0) |
                                       (a & FILE_ATTRIBUTE_SYSTEM ? FA_SYSTEM : 0) |
                                       (a & FILE_ATTRIBUTE_DIRECTORY ? FA_DIR : 0) |
                                       (a & FILE_ATTRIBUTE_ARCHIVE ? FA_CHANGED : 0));
    d->dta_time = time;
    d->dta_date = date;
    d->dta_size = fd->nFileSizeHigh ? 0xFFFFFFFFu : fd->nFileSizeLow;
    narrow(fd->cFileName, d->dta_name, (int)sizeof d->dta_name);
}

static struct search *search_of(_DTA *d)
{
    int i;
    memcpy(&i, d->dta_reserved, sizeof i);
    if (i < 0 || i >= NSEARCH || searches[i].dta != d)
        return NULL;
    return &searches[i];
}

static __tosarg f_snext(void)
{
    struct search *s = search_of(dta);
    WIN32_FIND_DATAW fd;
    if (!s || !s->find)
        return ENMFIL;
    while (FindNextFileW(s->find, &fd))
        if (wanted(&fd, s->attr)) {
            fill_dta(dta, &fd);
            return E_OK;
        }
    FindClose(s->find);
    s->find = NULL;
    s->dta = NULL;
    return ENMFIL;
}

static __tosarg f_sfirst(const char *pattern, int attr)
{
    struct search *s = search_of(dta);
    WIN32_FIND_DATAW fd;
    wchar_t *w;
    int i;
    if (!s) {
        for (i = 0; i < NSEARCH && searches[i].dta; i++)
            ;
        if (i == NSEARCH) {                 /* the oldest search given up */
            i = 0;
            if (searches[0].find)
                FindClose(searches[0].find);
        }
        s = &searches[i];
        memcpy(dta->dta_reserved, &i, sizeof i);
    } else if (s->find) {
        FindClose(s->find);
    }
    s->dta = dta;
    s->attr = attr;
    s->find = NULL;
    if (attr == FA_LABEL) {                 /* the volume's label */
        wchar_t label[64], root[4] = L"C:\\";
        root[0] = (wchar_t)(pattern && pattern[1] == ':' ? pattern[0] : 'A' + _getdrive() - 1);
        if (!GetVolumeInformationW(root, label, 64, NULL, NULL, NULL, NULL, 0) || !label[0])
            return EFILNF;
        memset(&fd, 0, sizeof fd);
        wcscpy(fd.cFileName, label);
        fill_dta(dta, &fd);
        dta->dta_attribute = FA_LABEL;
        s->dta = NULL;
        return E_OK;
    }
    w = wide(pattern);
    if (!w)
        return EPTHNF;
    s->find = FindFirstFileW(w, &fd);
    free(w);
    if (s->find == INVALID_HANDLE_VALUE) {
        s->find = NULL;
        s->dta = NULL;
        return oserr(EFILNF) == ENMFIL ? EFILNF : oserr(EFILNF);
    }
    if (wanted(&fd, attr)) {
        fill_dta(dta, &fd);
        return E_OK;
    }
    return f_snext() == ENMFIL ? EFILNF : E_OK;
}

/* ---- the console ---- */

static void con_out(int c)
{
    char ch = (char)c;
    DWORD n;
    WriteFile(handle_of(GSH_CONOUT), &ch, 1, &n, NULL);
}

static __tosarg con_in(int echo)
{
    int c = _getch();
    int scan = 0;
    if (c == 0 || c == 0xE0) {              /* a PC's extended key: its scan code, no character */
        scan = _getch();
        c = 0;
    }
    if (echo && c)
        con_out(c);
    return ((__tosarg)scan << 16) | (c & 0xFF);
}

/* ---- the date and the time, GEMDOS's packed words ---- */

static void dos_now(WORD *date, WORD *time)
{
    SYSTEMTIME st;
    FILETIME ft;
    GetLocalTime(&st);
    SystemTimeToFileTime(&st, &ft);
    FileTimeToDosDateTime(&ft, date, time);
}

/* ---- the keyboard's shift state, the BIOS's bits ---- */

static int shift_state(void)
{
    int k = 0;
    if (GetKeyState(VK_RSHIFT) < 0)
        k |= 0x01;
    if (GetKeyState(VK_LSHIFT) < 0)
        k |= 0x02;
    if (GetKeyState(VK_CONTROL) < 0)
        k |= 0x04;
    if (GetKeyState(VK_MENU) < 0)
        k |= 0x08;
    if (GetKeyState(VK_CAPITAL) & 1)
        k |= 0x10;
    return k;
}

/* ---- the program's basepage: its command line and environment, as Pure C's startup gave them ---- */

static BASEPAGE basepage;
BASEPAGE *_base = &basepage;
BASEPAGE *_BasPag = &basepage;

__attribute__((constructor)) static void tos_start(void)
{
    const wchar_t *cl = GetCommandLineW();
    wchar_t *envw;
    char *env, *p;
    size_t room = 0, at = 0;
    int quoted = 0, n;
    /* the command line after the program's name: a length byte, then the text */
    for (; *cl && (quoted || (*cl != ' ' && *cl != '\t')); cl++)
        if (*cl == '"')
            quoted = !quoted;
    while (*cl == ' ' || *cl == '\t')
        cl++;
    n = WideCharToMultiByte(CP_UTF8, 0, cl, -1, basepage.p_cmdlin + 1, 126, NULL, NULL);
    basepage.p_cmdlin[127] = 0;
    basepage.p_cmdlin[0] = (char)(n > 0 ? n - 1 : 0);
    /* the environment: NAME=VALUE strings, an empty one last */
    envw = GetEnvironmentStringsW();
    if (!envw)
        return;
    for (const wchar_t *e = envw; *e; e += wcslen(e) + 1)
        room += (size_t)WideCharToMultiByte(CP_UTF8, 0, e, -1, NULL, 0, NULL, NULL);
    env = malloc(room + 1);
    if (env) {
        for (const wchar_t *e = envw; *e; e += wcslen(e) + 1)
            at += (size_t)WideCharToMultiByte(CP_UTF8, 0, e, -1, env + at, (int)(room - at), NULL, NULL);
        env[at] = 0;
        basepage.p_env = env;
    }
    FreeEnvironmentStringsW(envw);
    p = basepage.p_cmdlin;
    basepage.p_dta = p;
}

/* ---- GEMDOS ---- */

static __tosarg pexec(int mode, const char *path, const char *tail)
{
    wchar_t *wp, *wc;
    char *cmd;
    size_t n;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD code = 0;
    if (mode != 0)                          /* only load and go: there is no TOS loader */
        return EINVFN;
    n = strlen(path) + (tail ? (unsigned char)tail[0] : 0) + 4;
    cmd = malloc(n);
    if (!cmd)
        return ENSMEM;
    snprintf(cmd, n, "\"%s\" %.*s", path, tail ? (unsigned char)tail[0] : 0, tail ? tail + 1 : "");
    wp = wide(path);
    wc = wide(cmd);
    free(cmd);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    if (!wp || !wc || !CreateProcessW(wp, wc, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        free(wp);
        free(wc);
        return oserr(EFILNF);
    }
    free(wp);
    free(wc);
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (__tosarg)(short)code;
}

__tosarg __gemdos(__tosarg f, __tosarg a, __tosarg b, __tosarg c, __tosarg d, __tosarg e, __tosarg g)
{
    (void)e;
    (void)g;
    switch ((short)f) {
    case 0x00:                              /* Pterm0 */
        exit(0);
    case 0x4C:                              /* Pterm(code) */
        exit((short)a);
    case 0x31:                              /* Ptermres: no resident programs; it ends */
        exit((short)b);
    case 0x01:                              /* Cconin */
        return con_in(1);
    case 0x07:                              /* Crawcin */
    case 0x08:                              /* Cnecin */
        return con_in(0);
    case 0x06:                              /* Crawio(c): 0xFF reads, without waiting */
        if ((short)a != 0xFF) {
            con_out((int)a);
            return 0;
        }
        return _kbhit() ? con_in(0) : 0;
    case 0x02:                              /* Cconout */
    case 0x04:                              /* Cauxout */
        con_out((int)a);
        return 0;
    case 0x05:                              /* Cprnout: no printer */
        return 0;
    case 0x03:                              /* Cauxin */
        return con_in(0);
    case 0x09: {                            /* Cconws(s) */
        const char *s = (const char *)a;
        DWORD n;
        WriteFile(handle_of(GSH_CONOUT), s, (DWORD)strlen(s), &n, NULL);
        return (__tosarg)n;
    }
    case 0x0A: {                            /* Cconrs(buf): buf[0] the room, buf[1] the length read */
        unsigned char *buf = (unsigned char *)a;
        int n = 0, ch;
        while (n < buf[0] && (ch = _getch()) != '\r' && ch != '\n') {
            if (ch == 8) {
                if (n) {
                    n--;
                    _cputs("\b \b");
                }
                continue;
            }
            buf[2 + n++] = (unsigned char)ch;
            _putch(ch);
        }
        buf[1] = (unsigned char)n;
        return n;
    }
    case 0x0B:                              /* Cconis */
        return _kbhit() ? -1 : 0;
    case 0x10: case 0x13:                   /* Cconos, Cauxos */
        return -1;
    case 0x11: case 0x12:                   /* Cprnos, Cauxis */
        return 0;
    case 0x0E:                              /* Dsetdrv(d): the drives' map */
        _chdrive((short)a + 1);
        return (__tosarg)GetLogicalDrives();
    case 0x19:                              /* Dgetdrv */
        return _getdrive() - 1;
    case 0x1A:                              /* Fsetdta */
        dta = a ? (_DTA *)a : &own_dta;
        return 0;
    case 0x2F:                              /* Fgetdta */
        return (__tosarg)dta;
    case 0x20:                              /* Super: no supervisor mode; the old stack is 0 */
        return 0;
    case 0x2A: {                            /* Tgetdate */
        WORD dt, tm;
        dos_now(&dt, &tm);
        return dt;
    }
    case 0x2C: {                            /* Tgettime */
        WORD dt, tm;
        dos_now(&dt, &tm);
        return tm;
    }
    case 0x2B: case 0x2D:                   /* Tsetdate, Tsettime: the PC's clock is not the program's */
        return EACCDN;
    case 0x30:                              /* Sversion: GEMDOS 0.20, as GemX's */
        return 0x2000;
    case 0x36: {                            /* Dfree(info, drive): drive 0 the current one */
        _DISKINFO *di = (_DISKINFO *)a;
        wchar_t root[4] = L"C:\\";
        DWORD spc, bps, fc, tc;
        root[0] = (wchar_t)('A' + ((short)b ? (short)b : _getdrive()) - 1);
        if (!GetDiskFreeSpaceW(root, &spc, &bps, &fc, &tc))
            return EDRIVE;
        di->b_free = (long)fc;
        di->b_total = (long)tc;
        di->b_secsiz = (long)bps;
        di->b_clsiz = (long)spc;
        return E_OK;
    }
    case 0x39: case 0x3A: case 0x3B: {      /* Dcreate, Ddelete, Dsetpath */
        wchar_t *w = wide((const char *)a);
        BOOL ok;
        if (!w)
            return EPTHNF;
        ok = (short)f == 0x39 ? CreateDirectoryW(w, NULL)
           : (short)f == 0x3A ? RemoveDirectoryW(w) : SetCurrentDirectoryW(w);
        free(w);
        return ok ? E_OK : oserr(EPTHNF);
    }
    case 0x47: {                            /* Dgetpath(buf, drive): the path without its drive */
        wchar_t cwd[MAX_PATH];
        char out[MAX_PATH * 3];
        if (!_wgetdcwd((short)b ? (short)b : _getdrive(), cwd, MAX_PATH))
            return EDRIVE;
        narrow(cwd, out, (int)sizeof out);
        strcpy((char *)a, out[1] == ':' ? (out[2] == '\\' && !out[3] ? "" : out + 2) : out);
        return E_OK;
    }
    case 0x3C:                              /* Fcreate(path, attr) */
        return f_open((const char *)a, 2, 1, (short)b);
    case 0x3D:                              /* Fopen(path, mode) */
        return f_open((const char *)a, (short)b, 0, 0);
    case 0x3E: {                            /* Fclose(h) */
        int h = (short)a;
        if (h >= 0 && h < FIRSTFILE && !handles[h])
            return E_OK;
        if (h < 0 || h >= NHANDLES || !handles[h])
            return EIHNDL;
        CloseHandle(handles[h]);
        handles[h] = NULL;
        return E_OK;
    }
    case 0x3F: case 0x40: {                 /* Fread, Fwrite(h, count, buf) */
        HANDLE h = handle_of((short)a);
        DWORD n = 0;
        BOOL ok;
        if (h == INVALID_HANDLE_VALUE || !h)
            return (short)a == GSH_PRN ? b : EIHNDL;
        ok = (short)f == 0x3F ? ReadFile(h, (void *)c, (DWORD)b, &n, NULL)
                              : WriteFile(h, (const void *)c, (DWORD)b, &n, NULL);
        return ok ? (__tosarg)n : oserr((short)f == 0x3F ? EREADF : EWRITF);
    }
    case 0x41: {                            /* Fdelete */
        wchar_t *w = wide((const char *)a);
        BOOL ok = w && DeleteFileW(w);
        free(w);
        return ok ? E_OK : oserr(EFILNF);
    }
    case 0x42: {                            /* Fseek(offset, h, mode): the new place */
        HANDLE h = handle_of((short)b);
        LARGE_INTEGER to, at;
        to.QuadPart = (LONGLONG)(long)a;
        if (h == INVALID_HANDLE_VALUE || !h)
            return EIHNDL;
        if (!SetFilePointerEx(h, to, &at, (short)c == 1 ? FILE_CURRENT : (short)c == 2 ? FILE_END : FILE_BEGIN))
            return ERANGE_TOS;
        return (__tosarg)at.QuadPart;
    }
    case 0x43: {                            /* Fattrib(path, set, attr) */
        wchar_t *w = wide((const char *)a);
        DWORD at;
        if (!w)
            return EPTHNF;
        at = GetFileAttributesW(w);
        if (at == INVALID_FILE_ATTRIBUTES) {
            free(w);
            return oserr(EFILNF);
        }
        if ((short)b) {
            DWORD na = at & ~(DWORD)(FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM |
                                     FILE_ATTRIBUTE_ARCHIVE);
            int t = (short)c;
            na |= (t & FA_RDONLY ? FILE_ATTRIBUTE_READONLY : 0) | (t & FA_HIDDEN ? FILE_ATTRIBUTE_HIDDEN : 0) |
                  (t & FA_SYSTEM ? FILE_ATTRIBUTE_SYSTEM : 0) | (t & FA_CHANGED ? FILE_ATTRIBUTE_ARCHIVE : 0);
            if (!SetFileAttributesW(w, na ? na : FILE_ATTRIBUTE_NORMAL)) {
                free(w);
                return oserr(EACCDN);
            }
            at = na;
        }
        free(w);
        return (at & FILE_ATTRIBUTE_READONLY ? FA_RDONLY : 0) | (at & FILE_ATTRIBUTE_HIDDEN ? FA_HIDDEN : 0) |
               (at & FILE_ATTRIBUTE_SYSTEM ? FA_SYSTEM : 0) | (at & FILE_ATTRIBUTE_DIRECTORY ? FA_DIR : 0) |
               (at & FILE_ATTRIBUTE_ARCHIVE ? FA_CHANGED : 0);
    }
    case 0x45: {                            /* Fdup(std) */
        HANDLE dup;
        if (!DuplicateHandle(GetCurrentProcess(), handle_of((short)a), GetCurrentProcess(), &dup, 0, FALSE,
                             DUPLICATE_SAME_ACCESS))
            return EIHNDL;
        return new_handle(dup);
    }
    case 0x46:                              /* Fforce(std, h): the standard handle std is now h's file */
        if ((short)a < 0 || (short)a >= FIRSTFILE || handle_of((short)b) == INVALID_HANDLE_VALUE)
            return EIHNDL;
        handles[(short)a] = handle_of((short)b);
        return E_OK;
    case 0x44:                              /* Mxalloc(n, mode) */
    case 0x48:                              /* Malloc(n): -1 asks the largest block */
        if ((long)a == -1L)
            return 0x7FFFFFF0L;
        return (__tosarg)malloc(a > 0 ? (size_t)a : 1);
    case 0x49:                              /* Mfree(p) */
        free((void *)a);
        return E_OK;
    case 0x4A:                              /* Mshrink(0, p, n): the block stays as it is */
        return b ? E_OK : EIMBA;
    case 0x14: case 0x15:                   /* Maddalt, Srealloc */
        return EINVFN;
    case 0x4B:                              /* Pexec(mode, path, tail, env) */
        return pexec((short)a, (const char *)b, (const char *)c);
    case 0x4E:                              /* Fsfirst(pattern, attr) */
        return f_sfirst((const char *)a, (short)b);
    case 0x4F:                              /* Fsnext */
        return f_snext();
    case 0x56: {                            /* Frename(0, old, new) */
        wchar_t *o = wide((const char *)b), *n = wide((const char *)c);
        BOOL ok = o && n && MoveFileW(o, n);
        free(o);
        free(n);
        return ok ? E_OK : oserr(EACCDN);
    }
    case 0x57: {                            /* Fdatime(DOSTIME *, h, set): time then date */
        unsigned short *td = (unsigned short *)a;
        HANDLE h = handle_of((short)b);
        FILETIME ft, local;
        WORD date, time;
        if (h == INVALID_HANDLE_VALUE || !h)
            return EIHNDL;
        if ((short)c) {
            if (!DosDateTimeToFileTime(td[1], td[0], &local) || !LocalFileTimeToFileTime(&local, &ft) ||
                !SetFileTime(h, NULL, NULL, &ft))
                return EACCDN;
            return E_OK;
        }
        if (!GetFileTime(h, NULL, NULL, &ft))
            return EIHNDL;
        FileTimeToLocalFileTime(&ft, &local);
        FileTimeToDosDateTime(&local, &date, &time);
        td[0] = time;
        td[1] = date;
        return E_OK;
    }
    case 0x66: {                            /* Fflush(h) */
        HANDLE h = handle_of((short)a);
        return h != INVALID_HANDLE_VALUE && FlushFileBuffers(h) ? E_OK : EIHNDL;
    }
    case 0x5C: case 0x62: case 0x63: case 0x65:     /* the network's locks: none to take */
        return E_OK;
    }
    return EINVFN;
}

/* ---- BIOS ---- */

__tosarg __bios(__tosarg f, __tosarg a, __tosarg b, __tosarg c, __tosarg d, __tosarg e)
{
    (void)c;
    (void)d;
    (void)e;
    switch ((short)f) {
    case 1:                                 /* Bconstat(dev): 2 the console */
        return (short)a == 2 && _kbhit() ? -1 : 0;
    case 2:                                 /* Bconin(dev) */
        return (short)a == 2 ? con_in(0) : 0;
    case 3:                                 /* Bconout(dev, c) */
        if ((short)a == 2 || (short)a == 5)
            con_out((int)b);
        return -1;
    case 8:                                 /* Bcostat */
        return -1;
    case 5:                                 /* Setexc(vector, address): no vectors to set or read */
        return 0;
    case 6:                                 /* Tickcal: the 200 Hz timer's 20 ms */
        return 20;
    case 10:                                /* Drvmap */
        return (__tosarg)GetLogicalDrives();
    case 11:                                /* Kbshift(mode): -1 reads */
        return shift_state();
    case 4:                                 /* Rwabs: no BIOS disks */
        return EDRVNR;
    }
    return EINVFN;
}

/* ---- XBIOS ---- */

static struct { const UBYTE *unshift, *shift, *capslock; } keytab;

__tosarg __xbios(__tosarg f, __tosarg a, __tosarg b, __tosarg c, __tosarg d, __tosarg e)
{
    static unsigned long seed;
    (void)b;
    (void)c;
    (void)d;
    (void)e;
    switch ((short)f) {
    case 2: case 3:                         /* Physbase, Logbase: no screen memory to give */
        return 0;
    case 4:                                 /* Getrez: ST high, as GemX's */
        return 2;
    case 7:                                 /* Setcolor(n, c): the palette is the AES's */
        return 0;
    case 16:                                /* Keytbl(-1, -1, -1): the US layout; new ones not taken */
        keytab.unshift = keytbl_us.norm;
        keytab.shift = keytbl_us.shft;
        keytab.capslock = keytbl_us.caps;
        return (__tosarg)&keytab;
    case 17:                                /* Random: 24 bits, TOS's generator */
        if (!seed)
            seed = (unsigned long)GetTickCount() ^ (unsigned long)GetCurrentProcessId() << 8;
        seed = seed * 3141592621UL + 1;
        return (__tosarg)((seed >> 8) & 0xFFFFFF);
    case 21:                                /* Cursconf */
    case 24:                                /* Bioskeys */
    case 35:                                /* Kbrate */
        return 0;
    case 22:                                /* Settime: the PC's clock is not the program's */
        return 0;
    case 23: {                              /* Gettime: the date high, the time low */
        WORD dt, tm;
        dos_now(&dt, &tm);
        return (__tosarg)((unsigned long)dt << 16 | tm);
    }
    case 32:                                /* Dosound: no sound chip; nothing played */
        return 0;
    case 37:                                /* Vsync: a frame at 60 Hz */
        Sleep(16);
        return 0;
    case 38:                                /* Supexec(routine): called as it is */
        return ((__tosarg(*)(void))a)();
    }
    return EINVFN;
}

/* ---- MiNT's cookie jar: none of the ST's cookies here ---- */

int Getcookie(long cookie, long *value)
{
    (void)cookie;
    if (value)
        *value = 0;
    return -1;                              /* C_NOTFOUND */
}

/* Pure C's <ext.h> and <conio.h>: delay(milliseconds) */
void delay(unsigned ms)
{
    Sleep(ms);
}
