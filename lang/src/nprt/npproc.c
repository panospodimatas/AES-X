/*
 * AES-X
 * nprt: the C half of gxPascal's Process and Pipes units: a program started
 * with its standard handles on pipes, waited for, stopped; anonymous pipes.
 *
 * Windows: CreateProcessW (the UTF-8 command line, folder and environment as
 * UTF-16), CreatePipe, WaitForSingleObject, GetExitCodeProcess. Linux, BSD,
 * GemX: fork and execv/execve, pipe, waitpid, kill, FIONREAD. The web page and
 * the Atari start no programs (NP_NO_PROC): every call fails there.
 *
 * The pipe ends the program keeps are C library descriptors (SysUtils' file
 * handles are: FileRead, FileWrite and FileClose work on them); on Windows
 * the child's ends are the HANDLEs under them.
 */

#include "nprt.h"
#include <errno.h>
#include <stdlib.h>

#if defined(__wasm__) || defined(__EMSCRIPTEN__) || defined(__MINT__) || defined(__m68k__) || defined(__mc68000__)
#define NP_NO_PROC 1
#elif defined(_WIN32)
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#endif

/* TProcessOption's members, by their place in the type */
enum
{
    PO_RUNSUSPENDED = 1 << 0,
    PO_WAITONEXIT = 1 << 1,
    PO_USEPIPES = 1 << 2,
    PO_STDERRTOOUTPUT = 1 << 3,
    PO_NOCONSOLE = 1 << 4,
    PO_NEWCONSOLE = 1 << 5,
    PO_DEFAULTERRORMODE = 1 << 6,
    PO_NEWPROCESSGROUP = 1 << 7,
    PO_DEBUGPROCESS = 1 << 8,
    PO_DEBUGONLYTHISPROCESS = 1 << 9,
    PO_DETACHED = 1 << 10,
    PO_PASSINPUT = 1 << 11
};

/* What np_proc_start says when it fails (the Pascal side words it as Free Pascal does) */
#define NP_PROC_NOTFOUND (-2) /* no such program (Unix) */
#define NP_PROC_NOPIPE (-3)   /* no pipes */
#define NP_PROC_NOFORK (-4)   /* fork failed */
#define NP_PROC_NONE (-5)     /* no programs on this platform */

#if !defined(NP_NO_PROC)
/* A string's bytes and their count (NULL is the empty string) */
static const char *i_bytes(GxStr s, int *len)
{
    *len = s != NULL ? s->len : 0;
    return s != NULL ? s->s : "";
}

#endif

#if defined(NP_NO_PROC)
/*---------------------------------------------------------------------------*/

int32_t np_proc_start(GxStr app, GxStr cmd, GxStr cwd, GxStr env, int32_t opts, int32_t inherit, int32_t pipebuf,
                      const int32_t *win, intptr_t *res)
{
    int i;
    (void)app, (void)cmd, (void)cwd, (void)env, (void)opts, (void)inherit, (void)pipebuf, (void)win;
    for (i = 0; i < 7; i++)
        res[i] = i < 4 ? 0 : -1;
    return NP_PROC_NONE;
}

int32_t np_proc_wait(intptr_t proc, int32_t timeout, int32_t *status)
{
    (void)proc, (void)timeout;
    *status = -1;
    return -1;
}

int32_t np_proc_kill(intptr_t proc, int32_t hard, int32_t code)
{
    (void)proc, (void)hard, (void)code;
    return 0;
}

int32_t np_proc_suspend(intptr_t proc, intptr_t thread, int32_t resume)
{
    (void)proc, (void)thread, (void)resume;
    return -1;
}

void np_proc_close(intptr_t proc, intptr_t thread)
{
    (void)proc, (void)thread;
}

int32_t np_pipe_create(intptr_t *fds, int32_t bufsize)
{
    (void)bufsize;
    fds[0] = fds[1] = -1;
    return 0;
}

int32_t np_pipe_avail(intptr_t fd)
{
    (void)fd;
    return 0;
}

#elif defined(_WIN32)
/*---------------------------------------------------------------------------*/

/* UTF-8 bytes (len of them, NULs kept) as UTF-16, with two 0s after them; NULL when the string is empty */
static wchar_t *i_wide(const char *s, int len)
{
    int n;
    wchar_t *w;
    if (len <= 0)
        return NULL;
    n = MultiByteToWideChar(CP_UTF8, 0, s, len, NULL, 0);
    w = (wchar_t *)malloc(sizeof(wchar_t) * (size_t)(n + 2));
    if (w == NULL)
        return NULL;
    if (n > 0)
        MultiByteToWideChar(CP_UTF8, 0, s, len, w, n);
    w[n] = w[n + 1] = 0;
    return w;
}

/* A pipe of HANDLEs nothing inherits */
static int i_pipe(HANDLE *rd, HANDLE *wr, DWORD bufsize)
{
    SECURITY_ATTRIBUTES sa;
    memset(&sa, 0, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = FALSE;
    *rd = *wr = NULL;
    return CreatePipe(rd, wr, &sa, bufsize) ? 1 : 0;
}

/* The program's end of a pipe as a C descriptor (the HANDLE closed with it) */
static intptr_t i_fd(HANDLE h, int flags)
{
    int fd = _open_osfhandle((intptr_t)h, flags | _O_BINARY);
    if (fd < 0)
        CloseHandle(h);
    return fd;
}

static void i_close(HANDLE *h)
{
    if (*h != NULL && *h != INVALID_HANDLE_VALUE)
        CloseHandle(*h);
    *h = NULL;
}

/* app: lpApplicationName (or empty); cmd: the command line, quoted by the caller; cwd; env: "NAME=value" each
   followed by a NUL (empty: the program's own); opts: TProcessOptions; win: ShowWindow's ordinal (0 none),
   StartupOptions, WindowLeft, WindowTop, WindowWidth, WindowHeight, WindowColumns, WindowRows, FillAttribute,
   Priority's ordinal. res: process and thread handle, their IDs, then the program's ends of the child's
   input, output and error pipes (-1 none). 0, or why not (GetLastError's code, NP_PROC_*). */
int32_t np_proc_start(GxStr app, GxStr cmd, GxStr cwd, GxStr env, int32_t opts, int32_t inherit, int32_t pipebuf,
                      const int32_t *win, intptr_t *res)
{
    static const WORD swc[13] = {0, SW_HIDE, SW_MAXIMIZE, SW_MINIMIZE, SW_RESTORE, SW_SHOW, SW_SHOWDEFAULT,
                                 SW_SHOWMAXIMIZED, SW_SHOWMINIMIZED, SW_SHOWMINNOACTIVE, SW_SHOWNA,
                                 SW_SHOWNOACTIVATE, SW_SHOWNORMAL};
    static const DWORD prio[6] = {HIGH_PRIORITY_CLASS, IDLE_PRIORITY_CLASS, NORMAL_PRIORITY_CLASS,
                                  REALTIME_PRIORITY_CLASS, BELOW_NORMAL_PRIORITY_CLASS,
                                  ABOVE_NORMAL_PRIORITY_CLASS};
    HANDLE inr = NULL, inw = NULL, outr = NULL, outw = NULL, errr = NULL, errw = NULL;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD flags = CREATE_UNICODE_ENVIRONMENT, err = 0;
    wchar_t *wapp, *wcmd, *wdir, *wenv;
    const char *b;
    int n, i, pipes = (opts & PO_USEPIPES) != 0, ok;

    for (i = 0; i < 7; i++)
        res[i] = i < 4 ? 0 : -1;
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    if (win[1] & 1)
        si.dwFlags |= STARTF_USESHOWWINDOW;
    if (win[1] & 2)
        si.dwFlags |= STARTF_USESIZE;
    if (win[1] & 4)
        si.dwFlags |= STARTF_USEPOSITION;
    if (win[1] & 8)
        si.dwFlags |= STARTF_USECOUNTCHARS;
    if (win[1] & 16)
        si.dwFlags |= STARTF_USEFILLATTRIBUTE;
    if (win[0] > 0 && win[0] < 13)
        si.dwFlags |= STARTF_USESHOWWINDOW;
    else
        si.dwFlags &= ~(DWORD)STARTF_USESHOWWINDOW;
    si.wShowWindow = win[0] > 0 && win[0] < 13 ? swc[win[0]] : 0;
    if (win[8] != 0)
    {
        si.dwFlags |= STARTF_USEFILLATTRIBUTE;
        si.dwFillAttribute = (DWORD)win[8];
    }
    si.dwX = (DWORD)win[2];
    si.dwY = (DWORD)win[3];
    si.dwXSize = (DWORD)win[4];
    si.dwYSize = (DWORD)win[5];
    si.dwXCountChars = (DWORD)win[6];
    si.dwYCountChars = (DWORD)win[7];

    if (opts & PO_NOCONSOLE)
        flags |= CREATE_NO_WINDOW;
    if (opts & PO_NEWCONSOLE)
        flags |= CREATE_NEW_CONSOLE;
    if (opts & PO_NEWPROCESSGROUP)
        flags |= CREATE_NEW_PROCESS_GROUP;
    if (opts & PO_RUNSUSPENDED)
        flags |= CREATE_SUSPENDED;
    if (opts & PO_DEBUGPROCESS)
        flags |= DEBUG_PROCESS;
    if (opts & PO_DEBUGONLYTHISPROCESS)
        flags |= DEBUG_ONLY_THIS_PROCESS;
    if (opts & PO_DEFAULTERRORMODE)
        flags |= CREATE_DEFAULT_ERROR_MODE;
    if (opts & PO_DETACHED)
        flags |= DETACHED_PROCESS;
    if (win[9] >= 0 && win[9] < 6)
        flags |= prio[win[9]];

    if (pipes)
    {
        /* the child's ends inheritable, the program's not (so closing the program's end gives the child an end) */
        ok = i_pipe(&outr, &outw, (DWORD)pipebuf) && SetHandleInformation(outw, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
        if (ok && !(opts & PO_PASSINPUT))
            ok = i_pipe(&inr, &inw, (DWORD)pipebuf) && SetHandleInformation(inr, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
        if (ok && !(opts & PO_STDERRTOOUTPUT))
            ok = i_pipe(&errr, &errw, (DWORD)pipebuf) && SetHandleInformation(errw, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
        if (!ok)
        {
            err = GetLastError();
            i_close(&inr), i_close(&inw), i_close(&outr), i_close(&outw), i_close(&errr), i_close(&errw);
            return err != 0 ? (int32_t)err : NP_PROC_NOPIPE;
        }
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdInput = (opts & PO_PASSINPUT) ? GetStdHandle(STD_INPUT_HANDLE) : inr;
        si.hStdOutput = outw;
        si.hStdError = (opts & PO_STDERRTOOUTPUT) ? outw : errw;
    }

    b = i_bytes(app, &n);
    wapp = i_wide(b, n);
    b = i_bytes(cmd, &n);
    wcmd = i_wide(b, n);
    b = i_bytes(cwd, &n);
    wdir = i_wide(b, n);
    b = i_bytes(env, &n);
    wenv = i_wide(b, n); /* (each NAME=value ends in a NUL, the block in the one more i_wide adds) */

    ok = CreateProcessW(wapp, wcmd, NULL, NULL, inherit ? TRUE : FALSE, flags, wenv, wdir, &si, &pi);
    if (!ok)
        err = GetLastError();
    free(wapp), free(wcmd), free(wdir), free(wenv);

    /* the child has its ends now (or nobody wants them) */
    i_close(&inr), i_close(&outw), i_close(&errw);
    if (!ok)
    {
        i_close(&inw), i_close(&outr), i_close(&errr);
        return err != 0 ? (int32_t)err : 1;
    }
    res[0] = (intptr_t)pi.hProcess;
    res[1] = (intptr_t)pi.hThread;
    res[2] = (intptr_t)pi.dwProcessId;
    res[3] = (intptr_t)pi.dwThreadId;
    if (pipes)
    {
        if (inw != NULL)
            res[4] = i_fd(inw, _O_WRONLY);
        res[5] = i_fd(outr, _O_RDONLY);
        if (errr != NULL)
            res[6] = i_fd(errr, _O_RDONLY);
    }
    return 0;
}

/* Whether the program ended: 1 (status: its exit code), 0 not within timeout milliseconds (-1 waits as long as
   it takes; status: STILL_ACTIVE), -1 when it can't be asked */
int32_t np_proc_wait(intptr_t proc, int32_t timeout, int32_t *status)
{
    DWORD r, code = 0;
    if (proc == 0)
        return -1;
    r = WaitForSingleObject((HANDLE)proc, timeout < 0 ? INFINITE : (DWORD)timeout);
    if (r == WAIT_FAILED)
        return -1;
    if (!GetExitCodeProcess((HANDLE)proc, &code))
        return -1;
    *status = (int32_t)code;
    return r == WAIT_OBJECT_0 ? 1 : 0;
}

/* Stop the program (with code as its exit code); 1 when that was done */
int32_t np_proc_kill(intptr_t proc, int32_t hard, int32_t code)
{
    (void)hard;
    return proc != 0 && TerminateProcess((HANDLE)proc, (UINT)code) ? 1 : 0;
}

/* SuspendThread's or ResumeThread's answer: the thread's suspend count before, -1 when it failed */
int32_t np_proc_suspend(intptr_t proc, intptr_t thread, int32_t resume)
{
    (void)proc;
    if (thread == 0)
        return -1;
    return (int32_t)(resume ? ResumeThread((HANDLE)thread) : SuspendThread((HANDLE)thread));
}

void np_proc_close(intptr_t proc, intptr_t thread)
{
    if (proc != 0)
        CloseHandle((HANDLE)proc);
    if (thread != 0)
        CloseHandle((HANDLE)thread);
}

/* A pipe: fds[0] reads, fds[1] writes. 1, or 0 when there is none */
int32_t np_pipe_create(intptr_t *fds, int32_t bufsize)
{
    HANDLE rd, wr;
    fds[0] = fds[1] = -1;
    if (!i_pipe(&rd, &wr, (DWORD)bufsize))
        return 0;
    fds[0] = i_fd(rd, _O_RDONLY);
    fds[1] = i_fd(wr, _O_WRONLY);
    if (fds[0] < 0 || fds[1] < 0)
    {
        if (fds[0] >= 0)
            _close((int)fds[0]);
        if (fds[1] >= 0)
            _close((int)fds[1]);
        fds[0] = fds[1] = -1;
        return 0;
    }
    return 1;
}

/* How many bytes the pipe holds (a read takes them without waiting) */
int32_t np_pipe_avail(intptr_t fd)
{
    DWORD n = 0;
    intptr_t h = fd >= 0 ? _get_osfhandle((int)fd) : -1;
    if (h == -1 || !PeekNamedPipe((HANDLE)h, NULL, 0, NULL, &n, NULL))
        return 0;
    return (int32_t)n;
}

#else
/*---------------------------------------------------------------------------*/

static void i_cloexec(int fd)
{
    int f = fcntl(fd, F_GETFD);
    if (f >= 0)
        fcntl(fd, F_SETFD, f | FD_CLOEXEC);
}

/* A pipe both of whose ends close in a program started later (dup2 gives the child its own copies) */
static int i_pipe(int p[2])
{
    if (pipe(p) != 0)
    {
        p[0] = p[1] = -1;
        return 0;
    }
    i_cloexec(p[0]);
    i_cloexec(p[1]);
    return 1;
}

static void i_close2(int p[2])
{
    if (p[0] >= 0)
        close(p[0]);
    if (p[1] >= 0)
        close(p[1]);
    p[0] = p[1] = -1;
}

/* A file there (not a folder), as SysUtils.FileExists sees it */
static int i_isfile(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && !S_ISDIR(st.st_mode);
}

/* A relative file name (freed) made absolute from the current folder, so a child that changes its folder still
   finds it (Free Pascal 3.2.2 keeps it relative: "./prog" and a CurrentDirectory fail there) */
static char *i_absolute(char *f)
{
    char dir[4096];
    char *a;
    size_t dl, fl;
    if (f == NULL || f[0] == '/' || getcwd(dir, sizeof(dir)) == NULL)
        return f;
    dl = strlen(dir);
    fl = strlen(f);
    a = (char *)malloc(dl + fl + 2);
    if (a == NULL)
        return f;
    memcpy(a, dir, dl);
    a[dl] = '/';
    memcpy(a + dl + 1, f, fl + 1);
    free(f);
    return a;
}

/* The program's file: name itself when it is a file, else the first executable name in PATH's folders.
   malloc'd, NULL when there is none */
static char *i_findexe(const char *name)
{
    const char *path, *p;
    size_t nl = strlen(name);
    if (nl == 0)
        return NULL;
    if (i_isfile(name))
        return i_absolute(strdup(name));
    if (strchr(name, '/') != NULL)
        return NULL;
    path = getenv("PATH");
    if (path == NULL)
        return NULL;
    for (p = path;;)
    {
        const char *e = strchr(p, ':');
        size_t dl = e != NULL ? (size_t)(e - p) : strlen(p);
        if (dl > 0)
        {
            char *f = (char *)malloc(dl + nl + 2);
            if (f == NULL)
                return NULL;
            memcpy(f, p, dl);
            f[dl] = '/';
            memcpy(f + dl + 1, name, nl + 1);
            if (i_isfile(f) && access(f, X_OK) == 0)
                return i_absolute(f);
            free(f);
        }
        if (e == NULL)
            break;
        p = e + 1;
    }
    return NULL;
}

/* "a\0b\0" as {"a", "b", NULL}: the strings point into a copy, freed with the array (in [count + 1]) */
static char **i_list(const char *b, int len)
{
    int i, count = 0, k = 0;
    char *copy, **v;
    for (i = 0; i < len; i++)
        if (b[i] == 0)
            count++;
    if (len > 0 && b[len - 1] != 0)
        count++;
    copy = (char *)malloc((size_t)len + 1);
    v = (char **)malloc(sizeof(char *) * (size_t)(count + 2));
    if (copy == NULL || v == NULL)
    {
        free(copy), free(v);
        return NULL;
    }
    memcpy(copy, b, (size_t)len);
    copy[len] = 0;
    for (i = 0; i < len && k < count; k++)
    {
        v[k] = copy + i;
        i += (int)strlen(copy + i) + 1;
    }
    v[k] = NULL;
    v[count + 1] = copy;
    return v;
}

static void i_freelist(char **v)
{
    int k = 0;
    if (v == NULL)
        return;
    while (v[k] != NULL)
        k++;
    free(v[k + 1]);
    free(v);
}

/* In the child: fd as its descriptor to */
static void i_dup(int fd, int to)
{
    if (fd == to)
    {
        int f = fcntl(fd, F_GETFD);
        if (f >= 0)
            fcntl(fd, F_SETFD, f & ~FD_CLOEXEC);
        return;
    }
    while (dup2(fd, to) < 0 && errno == EINTR)
        ;
}

/* As Windows's, but cmd is the arguments, the program's name first, each followed by a NUL (app and win are not
   used); res[0..2] are the process ID, res[3] 0 */
int32_t np_proc_start(GxStr app, GxStr cmd, GxStr cwd, GxStr env, int32_t opts, int32_t inherit, int32_t pipebuf,
                      const int32_t *win, intptr_t *res)
{
    int in[2] = {-1, -1}, out[2] = {-1, -1}, err[2] = {-1, -1};
    int n, i, pipes = (opts & PO_USEPIPES) != 0, e;
    const char *b, *dir;
    char **argv = NULL, **envp = NULL, *path = NULL;
    pid_t pid;
    (void)app, (void)inherit, (void)pipebuf, (void)win;

    for (i = 0; i < 7; i++)
        res[i] = i < 4 ? 0 : -1;
    /* everything the child needs, made before fork (after it, the child calls only what is safe there) */
    b = i_bytes(cmd, &n);
    argv = i_list(b, n);
    if (argv == NULL || argv[0] == NULL)
    {
        i_freelist(argv);
        return NP_PROC_NOTFOUND;
    }
    path = i_findexe(argv[0]);
    if (path == NULL)
    {
        i_freelist(argv);
        return NP_PROC_NOTFOUND;
    }
    b = i_bytes(env, &n);
    if (n > 0)
        envp = i_list(b, n);
    dir = i_bytes(cwd, &n);
    if (n == 0)
        dir = NULL;

    if (pipes)
    {
        int ok = i_pipe(out);
        if (ok && !(opts & PO_PASSINPUT))
            ok = i_pipe(in);
        if (ok && !(opts & PO_STDERRTOOUTPUT))
            ok = i_pipe(err);
        if (!ok)
        {
            i_close2(in), i_close2(out), i_close2(err);
            free(path), i_freelist(argv), i_freelist(envp);
            return NP_PROC_NOPIPE;
        }
    }

    pid = fork();
    if (pid == 0)
    {
        /* the child */
        if (dir != NULL && chdir(dir) != 0)
            _exit(127);
        if (pipes)
        {
            if (in[0] >= 0)
                i_dup(in[0], 0);
            i_dup(out[1], 1);
            i_dup((opts & PO_STDERRTOOUTPUT) ? out[1] : err[1], 2);
        }
        else if (opts & PO_NOCONSOLE)
        {
            int fd = open("/dev/null", O_RDWR);
            if (fd >= 0)
            {
                i_dup(fd, 0), i_dup(fd, 1), i_dup(fd, 2);
                if (fd > 2)
                    close(fd);
            }
        }
        if (opts & PO_NEWPROCESSGROUP)
            setpgid(0, 0);
        if (opts & PO_RUNSUSPENDED)
            kill(getpid(), SIGSTOP);
        if (envp != NULL)
            execve(path, argv, envp);
        else
            execv(path, argv);
        _exit(127);
    }
    e = errno;
    free(path), i_freelist(argv), i_freelist(envp);
    /* the child's ends are its own now */
    if (in[0] >= 0)
        close(in[0]);
    if (out[1] >= 0)
        close(out[1]);
    if (err[1] >= 0)
        close(err[1]);
    if (pid < 0)
    {
        if (in[1] >= 0)
            close(in[1]);
        if (out[0] >= 0)
            close(out[0]);
        if (err[0] >= 0)
            close(err[0]);
        (void)e;
        return NP_PROC_NOFORK;
    }
    res[0] = res[1] = res[2] = (intptr_t)pid;
    res[4] = in[1];
    res[5] = out[0];
    res[6] = err[0];
    return 0;
}

/* As Windows's, but status is waitpid's (the exit code in bits 8-15; -1 while the program runs). The program,
   once it ended, has been reaped: the next call says -1 */
int32_t np_proc_wait(intptr_t proc, int32_t timeout, int32_t *status)
{
    int st = 0;
    pid_t r;
    struct timespec t0, t, nap;
    if (proc <= 0)
        return -1;
    if (timeout < 0)
    {
        do
            r = waitpid((pid_t)proc, &st, 0);
        while (r < 0 && errno == EINTR);
    }
    else
    {
        clock_gettime(CLOCK_MONOTONIC, &t0);
        nap.tv_sec = 0;
        nap.tv_nsec = 1000000;
        for (;;)
        {
            do
                r = waitpid((pid_t)proc, &st, WNOHANG);
            while (r < 0 && errno == EINTR);
            if (r != 0 || timeout == 0)
                break;
            clock_gettime(CLOCK_MONOTONIC, &t);
            if ((int64_t)(t.tv_sec - t0.tv_sec) * 1000 + (t.tv_nsec - t0.tv_nsec) / 1000000 >= timeout)
                break;
            nanosleep(&nap, NULL);
        }
    }
    if (r < 0)
        return -1;
    if (r == 0)
    {
        *status = -1;
        return 0;
    }
    *status = st;
    return 1;
}

/* SIGTERM (hard: SIGKILL); 1 when the signal was sent (code is Windows's) */
int32_t np_proc_kill(intptr_t proc, int32_t hard, int32_t code)
{
    (void)code;
    return proc > 0 && kill((pid_t)proc, hard ? SIGKILL : SIGTERM) == 0 ? 1 : 0;
}

/* SIGSTOP or SIGCONT: 0 when sent, -1 not */
int32_t np_proc_suspend(intptr_t proc, intptr_t thread, int32_t resume)
{
    (void)thread;
    return proc > 0 && kill((pid_t)proc, resume ? SIGCONT : SIGSTOP) == 0 ? 0 : -1;
}

void np_proc_close(intptr_t proc, intptr_t thread)
{
    (void)proc, (void)thread;
}

int32_t np_pipe_create(intptr_t *fds, int32_t bufsize)
{
    int p[2];
    (void)bufsize;
    if (!i_pipe(p))
    {
        fds[0] = fds[1] = -1;
        return 0;
    }
    fds[0] = p[0];
    fds[1] = p[1];
    return 1;
}

int32_t np_pipe_avail(intptr_t fd)
{
    int n = 0;
    if (fd < 0 || ioctl((int)fd, FIONREAD, &n) < 0)
        return 0;
    return (int32_t)n;
}

#endif

/*---------------------------------------------------------------------------*/
/* (Unix) a waitpid status as WEXITSTATUS when the program exited, else -1; as Free Pascal's WaitProcess (the exit
   code, or minus the status when a signal ended it). Windows: the status itself */

int32_t np_proc_exitcode(int32_t status)
{
#if defined(_WIN32) || defined(NP_NO_PROC)
    return status;
#else
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

int32_t np_proc_waitvalue(int32_t status)
{
#if defined(_WIN32) || defined(NP_NO_PROC)
    return status;
#else
    return WIFEXITED(status) ? WEXITSTATUS(status) : -status;
#endif
}
