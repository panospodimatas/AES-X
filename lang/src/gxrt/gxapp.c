/*
 * AES-X
 * gxrt: VB6's App, Clipboard and Screen objects, Shell and Beep
 *
 * On Linux and the BSDs the Clipboard, the Screen and the pointer are AESXCL's, in a
 * program with forms (gx/basic gives them: gx_clip_text_fn ...; a program with no forms
 * has none: the clipboard is empty, the screen 0 by 0); Beep is the terminal's bell;
 * Shell runs its command with /bin/sh.
 *
 * On the web (Emscripten) the program is the page: App.Path is "/" (its files are
 * the browser's, in memory), App.EXEName the page's name; the Clipboard is the
 * page's own (SetText also goes to the system's, when the browser lets it), the
 * Screen the browser's, Beep a short tone; Shell has no programs to run (error 53).
 *
 * On GemX the program, its paths and Shell are Linux's; the Clipboard is GEM's scrap
 * (SCRAP.TXT in the folder the AES names, as NAppGUI's edit fields have it; without
 * GEM ~/.local/share/gemx/clipboard, GEM's own first folder), the Screen the AES's
 * desktop, the pointer GEM's mouse forms, Beep the Atari's bell through XBIOS Dosound.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#include <pthread.h>
#include <stdio.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <sys/file.h>
#if defined(__MINT__)
#include <errno.h>                          /* (A12: TOS -- MiNTLib's program_invocation_name) */
#include <dirent.h>
#include <strings.h>
#elif defined(__FreeBSD__) || defined(__NetBSD__)
#include <sys/sysctl.h>                     /* (A11: the program's path, the kernel's) */
#if defined(__FreeBSD__)
#include <pthread_np.h>
#else
#include <lwp.h>
#endif
#else
#include <sys/syscall.h>
#endif
#include <unistd.h>
#include <dlfcn.h>
#if defined(GX_ATARI)
#include <sys/stat.h>
#include <aes.h>
#include <osbind.h>
#endif
extern char **environ;
#endif
#if !defined(O_CLOEXEC)
#define O_CLOEXEC 0                         /* (TOS's MiNTLib: none -- a program it runs keeps the lock open) */
#endif

static GxStr i_TITLE = NULL;
static GxStr i_HELP = NULL;
static int32_t i_POINTER = 0;
#if defined(__EMSCRIPTEN__)
static GxStr i_CLIP = NULL; /* the page's clipboard */
#endif

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
static GxStr i_utf8(const wchar_t *w, int n)
{
    int len = WideCharToMultiByte(CP_UTF8, 0, w, n, NULL, 0, NULL, NULL);
    char *b;
    GxStr s;
    if (len <= 0)
        return NULL;
    b = i_alloc((size_t)len + 1);
    WideCharToMultiByte(CP_UTF8, 0, w, n, b, len, NULL, NULL);
    s = gx_snew(b, len);
    free(b);
    return s;
}

/*---------------------------------------------------------------------------*/

static wchar_t *i_utf16(GxStr s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, gx_cstr(s), s != NULL ? s->len : 0, NULL, 0);
    wchar_t *w = i_alloc(sizeof(wchar_t) * ((size_t)n + 1));
    MultiByteToWideChar(CP_UTF8, 0, gx_cstr(s), s != NULL ? s->len : 0, w, n);
    w[n] = L'\0';
    return w;
}

/*---------------------------------------------------------------------------*/

/* The program's file: *name gets where its name starts, *ext its '.' */
static void i_exe(wchar_t *path, DWORD size, wchar_t **name, wchar_t **ext)
{
    wchar_t *p;
    DWORD n = GetModuleFileNameW(NULL, path, size);
    if (n == 0 || n >= size)
        path[0] = L'\0';
    *name = path;
    *ext = NULL;
    for (p = path; *p != L'\0'; ++p)
    {
        if (*p == L'\\' || *p == L'/')
            *name = p + 1, *ext = NULL;
        else if (*p == L'.')
            *ext = p;
    }
    if (*ext == NULL)
        *ext = p;
}
#elif defined(__EMSCRIPTEN__)
/* The page's file without .html (/app/hello.html: hello), or the script's under node
 * (no backslash in an EM_JS: the C string it becomes would take it as an escape) */
EM_JS(void, nbw_exename, (char *buf, int size), {
    var s = typeof location !== "undefined" ? location.pathname : (typeof process !== "undefined" && process.argv.length > 1 ? process.argv[1] : "");
    /* (A11) the program the page says it is (AESXCL's pages: Module.axwProgram, /System/Apps/X.gbx/X.prg), else an
       index.html's folder (gxp/hello/index.html: hello) */
    if (typeof Module !== "undefined" && Module["axwProgram"])
        s = Module["axwProgram"];
    else if (/[/]index[.]html?$/i.test(s))
        s = s.replace(/[/]index[.]html?$/i, "");
    s = s.split("/").pop().split(String.fromCharCode(92)).pop().replace(/[.](html?|m?js|prg)$/i, "");
    stringToUTF8(s !== "" ? s : "index", buf, size);
});

/*---------------------------------------------------------------------------*/

/* "/<name>": the page's name, in the root of its files */
static void i_exe(char *path, size_t size, char **name)
{
    path[0] = '/';
    nbw_exename(path + 1, (int)size - 1);
    *name = path + 1;
}
#else
#if defined(GX_ATARI)
/* GEM's scrap: SCRAP.TXT in the folder the AES names, or (no GEM to ask) the one GEM itself
 * starts with, ~/.local/share/gemx/clipboard, made when it is not there */
static int i_scrap(char *path, size_t size)
{
    char dir[256];
    size_t n;
    dir[0] = '\0';
    if (scrp_read(dir) == 0 || dir[0] == '\0')
    {
        const char *home = getenv("HOME");
        char *p;
        snprintf(dir, sizeof(dir), "%s/.local/share/gemx/clipboard/", home != NULL && home[0] != '\0' ? home : "/tmp");
        for (p = dir + 1; *p != '\0'; ++p)
        {
            if (*p == '/')
            {
                *p = '\0';
                mkdir(dir, 0700);
                *p = '/';
            }
        }
    }
    n = strlen(dir);
    if (n + 12 >= size)
        return 0;
    memcpy(path, dir, n);
    if (path[n - 1] != '/')
        path[n++] = '/';
    memcpy(path + n, "SCRAP.TXT", 10);
    return 1;
}

/* GEM's rule before the scrap is written: its folder's SCRAP.* gone (scrp_clear; on TOS, A12, by hand too: XaAES's
 * scrp_clear leaves them) -- PATH the scrap's SCRAP.TXT */
static void i_scrap_clear(char *path)
{
    scrp_clear();
#if defined(__MINT__)
    {
        char *slash = strrchr(path, '/');
        size_t n = slash != NULL ? (size_t)(slash - path) + 1 : 0;
        char keep = path[n];
        DIR *d;
        struct dirent *e;
        path[n] = '\0';
        d = opendir(n > 0 ? path : ".");
        while (d != NULL && (e = readdir(d)) != NULL)
        {
            if (strncasecmp(e->d_name, "SCRAP.", 6) == 0 && n + strlen(e->d_name) < 320)
            {
                strcpy(path + n, e->d_name);
                unlink(path);
                path[n] = '\0';
            }
        }
        if (d != NULL)
            closedir(d);
        path[n] = keep;
        strcpy(path + n, "SCRAP.TXT");
    }
#endif
}
#endif

/*---------------------------------------------------------------------------*/

/* The program's file (/proc/self/exe; the BSDs' kernel's KERN_PROC_PATHNAME): *name gets where its name starts */
static void i_exe(char *path, size_t size, char **name)
{
#if defined(__MINT__)
    /* (TOS: FreeMiNT's /kern/self/fname, D:\DIR\X.PRG -- as /d/DIR/X.PRG, MiNTLib's way; else argv[0], a GEM
       program's empty: MiNTLib's "unknown application" then) */
    char raw[512];
    ssize_t n = -1;
    int fd = open("/kern/self/fname", O_RDONLY);
    if (fd >= 0)
    {
        n = read(fd, raw, sizeof(raw) - 1);
        close(fd);
    }
    while (n > 0 && (raw[n - 1] == '\n' || raw[n - 1] == '\0'))
        --n;
    raw[n > 0 ? n : 0] = '\0';
    if (n > 2 && raw[1] == ':')
        n = (ssize_t)snprintf(path, size, "/%c%s", raw[0] >= 'A' && raw[0] <= 'Z' ? raw[0] + 32 : raw[0], raw + 2);
    else
        n = (ssize_t)snprintf(path, size, "%s", n > 0 ? raw : program_invocation_name ? program_invocation_name : "");
    if (n >= (ssize_t)size)
        n = (ssize_t)size - 1;
    for (char *q = path; *q != '\0'; ++q)
    {
        if (*q == '\\')
            *q = '/';
    }
#elif defined(__FreeBSD__) || defined(__NetBSD__)
#if defined(__FreeBSD__)
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1};
#else
    int mib[4] = {CTL_KERN, KERN_PROC_ARGS, -1, KERN_PROC_PATHNAME};
#endif
    size_t len = size - 1;
    ssize_t n = sysctl(mib, 4, path, &len, NULL, 0) == 0 ? (ssize_t)strnlen(path, size - 1) : 0;
#else
    ssize_t n = readlink("/proc/self/exe", path, size - 1);
#endif
    char *p;
    path[n > 0 ? n : 0] = '\0';
    *name = path;
    for (p = path; *p != '\0'; ++p)
    {
        if (*p == '/')
            *name = p + 1;
    }
}
#endif

/*---------------------------------------------------------------------------*/

/* App.Path: the program's folder, without a '\' at the end (but C:\) */
GxStr gx_app_path(void)
{
#if defined(_WIN32)
    wchar_t path[MAX_PATH * 2], *name, *ext;
    int n;
    i_exe(path, MAX_PATH * 2, &name, &ext);
    n = (int)(name - path);
    if (n > 1 && path[n - 1] == L'\\' && !(n == 3 && path[1] == L':'))
        n--;
    return i_utf8(path, n);
#else
    char path[4096], *name;
    int n;
    i_exe(path, sizeof(path), &name);
    n = (int)(name - path);
    if (n > 1 && path[n - 1] == '/')
        n--;
    return gx_snew(path, n);
#endif
}

/*---------------------------------------------------------------------------*/

GxStr gx_app_exename(void)
{
#if defined(_WIN32)
    wchar_t path[MAX_PATH * 2], *name, *ext;
    i_exe(path, MAX_PATH * 2, &name, &ext);
    return i_utf8(name, (int)(ext - name));
#else
    /* A Linux program's name has no extension; (A12) a TOS program's .PRG (.APP, .TOS, .TTP, .GTP) off, as
       Windows's .exe */
    char path[4096], *name;
    size_t len;
    i_exe(path, sizeof(path), &name);
    len = strlen(name);
#if defined(__MINT__)
    if (len > 4 && name[len - 4] == '.')
    {
        static const char *const EXTS[] = {"PRG", "APP", "TOS", "TTP", "GTP"};
        for (int i = 0; i < 5; ++i)
            if (strcasecmp(name + len - 3, EXTS[i]) == 0)
                len -= 4;
    }
#endif
    return gx_snew(name, (int32_t)len);
#endif
}

/*---------------------------------------------------------------------------*/

GxStr gx_app_title(void)
{
    if (i_TITLE == NULL)
        i_TITLE = gx_app_exename();
    return gx_sref(i_TITLE);
}

/*---------------------------------------------------------------------------*/

void gx_app_settitle(GxStr title)
{
    gx_sset(&i_TITLE, title);
}

/*---------------------------------------------------------------------------*/

int64_t gx_app_hinstance(void)
{
#if defined(_WIN32)
    return (int64_t)(intptr_t)GetModuleHandleW(NULL);
#elif defined(__EMSCRIPTEN__)
    /* A page has no module handle; not 0, which means none */
    return 1;
#else
    /* The program's own handle, as dlopen gives it */
    static void *self = NULL;
    if (self == NULL)
        self = dlopen(NULL, RTLD_LAZY);
    return (int64_t)(intptr_t)self;
#endif
}

/*---------------------------------------------------------------------------*/

int32_t gx_app_threadid(void)
{
#if defined(_WIN32)
    return (int32_t)GetCurrentThreadId();
#elif defined(__EMSCRIPTEN__)
    return (int32_t)(intptr_t)pthread_self();
#elif defined(__FreeBSD__)
    return (int32_t)pthread_getthreadid_np();
#elif defined(__NetBSD__)
    return (int32_t)_lwp_self();
#elif defined(__MINT__)
    return (int32_t)(intptr_t)pthread_self();   /* (TOS: tos\gxcompat's green threads) */
#else
    return (int32_t)syscall(SYS_gettid);
#endif
}

/*---------------------------------------------------------------------------*/

/* App.PrevInstance: another copy of this program (same file) is running */
gxbool gx_app_previnstance(void)
{
#if defined(_WIN32)
    static int known = -1;
    if (known < 0)
    {
        wchar_t path[MAX_PATH * 2], name[MAX_PATH * 2 + 16], *n, *e, *p;
        i_exe(path, MAX_PATH * 2, &n, &e);
        wcscpy(name, L"gxBasic.");
        for (p = path; *p != L'\0'; ++p)
        {
            if (*p == L'\\' || *p == L':')
                *p = L'_';
            else
                *p = (wchar_t)towlower(*p);
        }
        wcsncat(name, path, MAX_PATH * 2);
        CreateMutexW(NULL, FALSE, name);
        known = GetLastError() == ERROR_ALREADY_EXISTS;
    }
    return known ? -1 : 0;
#elif defined(__EMSCRIPTEN__)
    /* Each page is a program of its own */
    return 0;
#else
    /* A lock on a file named after the program's path, held while it runs */
    static int known = -1;
    if (known < 0)
    {
        char path[4096], lock[4400], *name;
        const char *dir = getenv("XDG_RUNTIME_DIR"), *p;
        uint32_t h = 2166136261u;
        int fd;
        i_exe(path, sizeof(path), &name);
        for (p = path; *p != '\0'; ++p)
            h = (h ^ (uint8_t)*p) * 16777619u;
        snprintf(lock, sizeof(lock), "%s/gxBasic.%s.%08x.lock", dir != NULL ? dir : "/tmp", name, h);
        fd = open(lock, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        known = fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) != 0 && errno == EWOULDBLOCK;
    }
    return known ? -1 : 0;
#endif
}

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
/* the clipboard opened: another program (a clipboard listener, Windows's history) may hold it a moment */
static int i_open_clip(void)
{
    int i;
    for (i = 0; i < 10; ++i)
    {
        if (OpenClipboard(NULL))
            return 1;
        Sleep(10);
    }
    return 0;
}
#endif

/* Clipboard.GetText: its text, "" when it has none */
GxStr gx_clip_gettext(void)
{
    GxStr s = NULL;
#if defined(_WIN32)
    if (i_open_clip())
    {
        HANDLE h = GetClipboardData(CF_UNICODETEXT);
        const wchar_t *w = h != NULL ? GlobalLock(h) : NULL;
        if (w != NULL)
        {
            s = i_utf8(w, (int)wcslen(w));
            GlobalUnlock(h);
        }
        CloseClipboard();
    }
#elif defined(__EMSCRIPTEN__)
    if (gx_clip_text_fn != NULL)            /* (a page with forms: AESXCL's clipboard, A11) */
    {
        char *t = gx_clip_text_fn();
        if (t != NULL)
            s = gx_snew(t, (int32_t)strlen(t));
        free(t);
    }
    else
        s = gx_sref(i_CLIP);
#elif defined(GX_ATARI)
    char path[320];
    FILE *f = i_scrap(path, sizeof(path)) ? fopen(path, "rb") : NULL;
    if (f != NULL)
    {
        long n = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
        char *buf = n > 0 && fseek(f, 0, SEEK_SET) == 0 ? malloc((size_t)n) : NULL;
        if (buf != NULL)
        {
            s = gx_snew(buf, (int32_t)fread(buf, 1, (size_t)n, f));
            free(buf);
        }
        fclose(f);
    }
#else
    char *t = gx_clip_text_fn != NULL ? gx_clip_text_fn() : NULL;
    if (t != NULL)
        s = gx_snew(t, (int32_t)strlen(t));
    free(t);
#endif
    return s;
}

/*---------------------------------------------------------------------------*/

#if defined(__EMSCRIPTEN__)
/* The system's clipboard too, when the browser lets the page write it (it answers later) */
EM_JS(void, nbw_clip_write, (const char *text), {
    if (typeof navigator !== "undefined" && navigator.clipboard && navigator.clipboard.writeText)
        navigator.clipboard.writeText(UTF8ToString(text)).catch(function () {});
});
#endif

/*---------------------------------------------------------------------------*/

void gx_clip_settext(GxStr text)
{
#if defined(_WIN32)
    wchar_t *w = i_utf16(text);
    size_t n = (wcslen(w) + 1) * sizeof(wchar_t);
    if (i_open_clip())
    {
        HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, n);
        EmptyClipboard();
        if (g != NULL)
        {
            memcpy(GlobalLock(g), w, n);
            GlobalUnlock(g);
            if (SetClipboardData(CF_UNICODETEXT, g) == NULL)
                GlobalFree(g);
        }
        CloseClipboard();
    }
    free(w);
#elif defined(__EMSCRIPTEN__)
    if (gx_clip_settext_fn != NULL)
        gx_clip_settext_fn(gx_cstr(text));      /* (AESXCL's: the browser's too) */
    else
    {
        gx_sset(&i_CLIP, text);
        nbw_clip_write(gx_cstr(text));
    }
#elif defined(GX_ATARI)
    char path[320];
    FILE *f = NULL;
    if (i_scrap(path, sizeof(path)))
    {
        i_scrap_clear(path);
        f = fopen(path, "wb");
    }
    if (f != NULL)
    {
        if (text != NULL)
            fwrite(text->s, 1, (size_t)text->len, f);
        fclose(f);
    }
#else
    if (gx_clip_settext_fn != NULL)
        gx_clip_settext_fn(gx_cstr(text));
#endif
}

/*---------------------------------------------------------------------------*/

void gx_clip_clear(void)
{
#if defined(_WIN32)
    if (i_open_clip())
    {
        EmptyClipboard();
        CloseClipboard();
    }
#elif defined(__EMSCRIPTEN__)
    if (gx_clip_clear_fn != NULL)
        gx_clip_clear_fn();
    gx_sfree(&i_CLIP);
#elif defined(GX_ATARI)
    gx_clip_settext(NULL);
#else
    if (gx_clip_clear_fn != NULL)
        gx_clip_clear_fn();
#endif
}

/*---------------------------------------------------------------------------*/

/* Clipboard.GetFormat(vbCFText) */
gxbool gx_clip_hastext(int32_t format)
{
#if defined(_WIN32)
    if (format == 1 || format == 13 || format == -16639)
        return IsClipboardFormatAvailable(CF_UNICODETEXT) ? -1 : 0;
#elif defined(__EMSCRIPTEN__)
    if ((format == 1 || format == 13 || format == -16639) && gx_clip_has_fn != NULL)
        return gx_clip_has_fn() ? -1 : 0;
    if (format == 1 || format == 13 || format == -16639)
        return i_CLIP != NULL && i_CLIP->len > 0 ? -1 : 0;
#elif defined(GX_ATARI)
    if (format == 1 || format == 13 || format == -16639)
    {
        char path[320];
        struct stat st;
        return i_scrap(path, sizeof(path)) && stat(path, &st) == 0 && st.st_size > 0 ? -1 : 0;
    }
#else
    if ((format == 1 || format == 13 || format == -16639) && gx_clip_has_fn != NULL)
        return gx_clip_has_fn() ? -1 : 0;
#endif
    if ((format == 2 || format == 8) && gx_clip_haspic_fn != NULL)   /* vbCFBitmap, vbCFDIB (A6c) */
        return gx_clip_haspic_fn() ? -1 : 0;
    (void)format;
    return 0;
}

/*---------------------------------------------------------------------------*/

/* Clipboard.SetData, GetData (A6c): pictures, by the forms' run time (gx/basic: AESXCL's clipboard) */
void (*gx_clip_setdata_fn)(GxObj *pic);
GxObj *(*gx_clip_getdata_fn)(void);
int (*gx_clip_haspic_fn)(void);
char *(*gx_clip_text_fn)(void);
int (*gx_clip_settext_fn)(const char *utf8);
void (*gx_clip_clear_fn)(void);
int (*gx_clip_has_fn)(void);
void (*gx_screen_fn)(int32_t *width, int32_t *height);
void (*gx_pointer_fn)(int32_t vb);

void gx_clip_setdata(GxVar pic, int32_t format)
{
    if (format != 2 && format != 8 && format != 0)
        gx_err(5);                          /* (a picture's formats only) */
    if (pic.vt != GXV_OBJECT && pic.vt != GXV_EMPTY)
        gx_err(13);
    if (gx_clip_setdata_fn != NULL && pic.vt == GXV_OBJECT)
        gx_clip_setdata_fn(pic.u.o);
}

GxObj *gx_clip_getdata(int32_t format)
{
    if (format != 2 && format != 8 && format != 0)
        gx_err(5);
    return gx_clip_getdata_fn != NULL ? gx_clip_getdata_fn() : NULL;
}

/*---------------------------------------------------------------------------*/

/* Languages (A6d): LoadResString(id), App.LoadLanguagePack(dir), App.Language -- a program with forms has AESXCL's
 * packs (gx/basic sets these); one without: the id itself, English */
const char *(*gx_tr_fn)(const char *id);
int (*gx_langpack_fn)(const char *dir);
const char *(*gx_language_fn)(void);
void (*gx_setlanguage_fn)(const char *lang);

static GxStr i_cnew(const char *s)
{
    return gx_snew(s, (int32_t)strlen(s));
}

GxStr gx_loadresstring(GxVar id)
{
    GxStr s = gx_v2s(id);                   /* (a number's id: its digits, "101") */
    GxStr r = gx_tr_fn != NULL ? i_cnew(gx_tr_fn(gx_cstr(s) != NULL ? gx_cstr(s) : "")) : gx_sref(s);
    gx_sfree(&s);
    return r;
}

int32_t gx_app_langpack(GxStr dir)
{
    return gx_langpack_fn != NULL ? gx_langpack_fn(gx_cstr(dir) != NULL ? gx_cstr(dir) : "") : -1;
}

GxStr gx_app_language(void)
{
    return i_cnew(gx_language_fn != NULL ? gx_language_fn() : "en");
}

void gx_app_setlanguage(GxStr lang)
{
    if (gx_setlanguage_fn != NULL)
        gx_setlanguage_fn(gx_cstr(lang));
}

/*---------------------------------------------------------------------------*/

/* Screen.TwipsPerPixelX: 1440 twips an inch, the system's pixels an inch */
int32_t gx_screen_tpp(void)
{
#if defined(_WIN32)
    typedef UINT(WINAPI * F)(void);
    static int32_t tpp = 0;
    if (tpp == 0)
    {
        F f = (F)(void (*)(void))GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForSystem");
        UINT dpi = f != NULL ? f() : 96;
        tpp = (int32_t)(1440 / (dpi != 0 ? dpi : 96));
    }
    return tpp;
#elif defined(__EMSCRIPTEN__)
    /* A CSS pixel is a 96th of an inch */
    return 15;
#elif defined(GX_ATARI)
    /* GEM's screen is taken as 96 dots an inch */
    return 15;
#else
    /* AESXCL's screen is taken as 96 dots an inch, as GemX's */
    return 15;
#endif
}

/*---------------------------------------------------------------------------*/

#if defined(__EMSCRIPTEN__)
/* The screen the browser shows the page on, in CSS pixels; 0 under node */
EM_JS(int, nbw_screen, (int height), {
    if (typeof screen === "undefined")
        return 0;
    return height ? screen.height : screen.width;
});
#endif

/*---------------------------------------------------------------------------*/

/* Screen.Width and Height, in twips */
float gx_screen_size(int32_t height)
{
#if defined(_WIN32)
    return (float)GetSystemMetrics(height ? SM_CYSCREEN : SM_CXSCREEN) * (float)gx_screen_tpp();
#elif defined(__EMSCRIPTEN__)
    return (float)nbw_screen(height) * (float)gx_screen_tpp();
#elif defined(GX_ATARI)
    /* The AES's desktop, the whole screen */
    short x = 0, y = 0, w = 0, h = 0;
    wind_get(0, WF_CURRXYWH, &x, &y, &w, &h);
    return (float)(height ? h : w) * (float)gx_screen_tpp();
#else
    int32_t w = 0, h = 0;
    if (gx_screen_fn != NULL)
        gx_screen_fn(&w, &h);
    return (float)(height ? h : w) * (float)gx_screen_tpp();
#endif
}

/*---------------------------------------------------------------------------*/

int32_t gx_screen_pointer(void)
{
    return i_POINTER;
}

/*---------------------------------------------------------------------------*/

#if defined(__EMSCRIPTEN__)
/* The whole page takes the cursor (a style over every element's); "": their own again */
EM_JS(void, nbw_cursor, (const char *name), {
    if (typeof document === "undefined")
        return;
    var c = UTF8ToString(name), s = document.getElementById("nb-cursor");
    if (c === "") {
        if (s)
            s.remove();
        return;
    }
    if (!s) {
        s = document.createElement("style");
        s.id = "nb-cursor";
        document.head.appendChild(s);
    }
    s.textContent = "* { cursor: " + c + " !important; }";
});
#endif

/*---------------------------------------------------------------------------*/

/* Screen.MousePointer = vbHourglass ...: the cursor now, until the mouse moves on a window */
void gx_screen_setpointer(int32_t p)
{
#if defined(_WIN32)
    static const struct
    {
        int32_t vb;
        LPCWSTR idc;
    } cursors[] = {{1, IDC_ARROW}, {2, IDC_CROSS}, {3, IDC_IBEAM}, {5, IDC_SIZEALL}, {6, IDC_SIZENESW}, {7, IDC_SIZENS}, {8, IDC_SIZENWSE},
                   {9, IDC_SIZEWE}, {10, IDC_UPARROW}, {11, IDC_WAIT}, {12, IDC_NO}, {13, IDC_APPSTARTING}, {14, IDC_HELP}, {15, IDC_SIZEALL}};
    size_t i;
    LPCWSTR idc = IDC_ARROW;
    for (i = 0; i < sizeof(cursors) / sizeof(cursors[0]); ++i)
    {
        if (cursors[i].vb == p)
            idc = cursors[i].idc;
    }
    SetCursor(LoadCursorW(NULL, idc));
#elif defined(__EMSCRIPTEN__)
    /* CSS's cursors (vbDefault: the page's own) */
    static const struct
    {
        int32_t vb;
        const char *name;
    } cursors[] = {{1, "default"}, {2, "crosshair"}, {3, "text"}, {5, "move"}, {6, "nesw-resize"}, {7, "ns-resize"}, {8, "nwse-resize"},
                   {9, "ew-resize"}, {10, "n-resize"}, {11, "wait"}, {12, "not-allowed"}, {13, "progress"}, {14, "help"}, {15, "all-scroll"}};
    const char *name = "";
    size_t i;
    for (i = 0; i < sizeof(cursors) / sizeof(cursors[0]); ++i)
    {
        if (cursors[i].vb == p)
            name = cursors[i].name;
    }
    nbw_cursor(name);
#elif defined(GX_ATARI)
    /* GEM's mouse forms, the nearest of each (vbDefault: the arrow) */
    static const struct
    {
        int32_t vb;
        short form;
    } forms[] = {{2, THIN_CROSS}, {3, TEXT_CRSR}, {5, OUTLN_CROSS}, {11, BUSYBEE}, {13, BUSYBEE}, {14, POINT_HAND}, {15, OUTLN_CROSS}};
    short form = ARROW;
    size_t i;
    for (i = 0; i < sizeof(forms) / sizeof(forms[0]); ++i)
    {
        if (forms[i].vb == p)
            form = forms[i].form;
    }
    graf_mouse(form, NULL);
#else
    if (gx_pointer_fn != NULL)
        gx_pointer_fn(p);
#endif
    i_POINTER = p;
}

/*---------------------------------------------------------------------------*/

/* Shell(command, style): runs a program, its process id; error 53 if it can't */
double gx_shell(GxStr command, int32_t style)
{
#if defined(_WIN32)
    static const WORD shows[] = {SW_HIDE, SW_SHOWNORMAL, SW_SHOWMINIMIZED, SW_SHOWMAXIMIZED, SW_SHOWNOACTIVATE, SW_SHOW, SW_SHOWMINNOACTIVE};
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    wchar_t *w = i_utf16(command);
    BOOL ok;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = style >= 0 && style <= 6 ? shows[style] : SW_SHOWNORMAL;
    ok = CreateProcessW(NULL, w, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
    free(w);
    if (!ok)
        gx_err(53);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (double)pi.dwProcessId;
#elif defined(__EMSCRIPTEN__)
    /* A page runs no programs */
    (void)command;
    (void)style;
    gx_err(53);
    return 0;
#else
    /* The command line as a shell reads it; style is the window manager's to choose */
    pid_t pid;
    char *argv[4];
    argv[0] = (char *)"/bin/sh";
    argv[1] = (char *)"-c";
    argv[2] = (char *)gx_cstr(command);
    argv[3] = NULL;
    (void)style;
    if (command == NULL || command->len == 0 || posix_spawn(&pid, "/bin/sh", NULL, NULL, argv, environ) != 0)
        gx_err(53);
    return (double)pid;
#endif
}

/*---------------------------------------------------------------------------*/

#if defined(__EMSCRIPTEN__)
/* A short tone through Web Audio; nothing where there is none (node) */
EM_JS(void, nbw_beep, (void), {
    var A = typeof window !== "undefined" ? (window.AudioContext || window.webkitAudioContext) : undefined;
    if (!A)
        return;
    if (!Module.nbAudio)
        Module.nbAudio = new A();
    var ctx = Module.nbAudio, osc = ctx.createOscillator(), gain = ctx.createGain();
    osc.frequency.value = 880;
    gain.gain.value = 0.1;
    osc.connect(gain);
    gain.connect(ctx.destination);
    osc.start();
    osc.stop(ctx.currentTime + 0.12);
});
#endif

/*---------------------------------------------------------------------------*/

void gx_beep(void)
{
#if defined(_WIN32)
    MessageBeep(MB_OK);
#elif defined(__EMSCRIPTEN__)
    nbw_beep();
#elif defined(GX_ATARI)
    /* The Atari's bell, TOS's sound list for it, through the XBIOS's YM2149 (libtos's Dosound),
     * which plays it in its own time */
    static const unsigned char BELL[] = {0x00, 0x34, 0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x04, 0x00, 0x05, 0x00, 0x06, 0x00, 0x07, 0xFE,
                                         0x08, 0x10, 0x09, 0x00, 0x0A, 0x00, 0x0B, 0x00, 0x0C, 0x10, 0x0D, 0x09, 0xFF, 0x00};
    Dosound(BELL);
#else
    if (isatty(2))                          /* (the terminal's bell; none into a file) */
        fputs("\a", stderr);
#endif
}

/*---------------------------------------------------------------------------*/

/* App.HelpFile: the program's to keep (there is no help viewer) */
GxStr gx_app_helpfile(void)
{
    return gx_sref(i_HELP);
}

/*---------------------------------------------------------------------------*/

void gx_app_sethelpfile(GxStr s)
{
    gx_sset(&i_HELP, s);
}

/*---------------------------------------------------------------------------*/

GxObj *(*gx_activeform_fn)(void);
GxObj *(*gx_activecontrol_fn)(void);
int32_t (*gx_fontcount_fn)(void);
const char *(*gx_fontname_fn)(int32_t i);

/* Screen.ActiveForm, ActiveControl: Nothing when there is none */
GxObj *gx_screen_activeform(void)
{
    return gx_activeform_fn != NULL ? gx_activeform_fn() : NULL;
}

/*---------------------------------------------------------------------------*/

GxObj *gx_screen_activecontrol(void)
{
    return gx_activecontrol_fn != NULL ? gx_activecontrol_fn() : NULL;
}

/*---------------------------------------------------------------------------*/

/* Screen.FontCount, Fonts(0 To FontCount - 1): the names of the fonts a form can have */
int16_t gx_screen_fontcount(void)
{
    return (int16_t)(gx_fontcount_fn != NULL ? gx_fontcount_fn() : 0);
}

/*---------------------------------------------------------------------------*/

GxStr gx_screen_fonts(int32_t i)
{
    const char *s;
    if (i < 0 || i >= gx_screen_fontcount())
        gx_err(5);
    s = gx_fontname_fn(i);
    return gx_snew(s, (int32_t)strlen(s));
}

/*---------------------------------------------------------------------------*/

/* At the end: what the objects hold */
void gx_app_end(void)
{
    gx_sfree(&i_TITLE);
    gx_sfree(&i_HELP);
    i_applog_end();
#if defined(__EMSCRIPTEN__)
    gx_sfree(&i_CLIP);
#endif
}

#if defined(__EMSCRIPTEN__)
/*---------------------------------------------------------------------------*/

/* MsgBox and InputBox of a program without forms, in a browser: its own alert, confirm
 * and prompt (in the page's language), with VB6's answers; under node the console's */
EM_JS(int, nbw_dialog, (int kind, const char *text, const char *def, char *out, int size), {
    if (typeof window === "undefined" || typeof window.confirm !== "function")
        return -1;
    var t = UTF8ToString(text);
    if (kind === 0) {
        window.alert(t);
        return 1;
    }
    if (kind === 1)
        return window.confirm(t) ? 1 : 0;
    var r = window.prompt(t, UTF8ToString(def));
    if (r === null)
        return 0;
    stringToUTF8(r, out, size);
    return 1;
});

/*---------------------------------------------------------------------------*/

static int16_t (*i_CONSOLE_MSGBOX)(GxStr prompt, int32_t buttons, GxStr title) = NULL;
static GxStr (*i_CONSOLE_INPUTBOX)(GxStr prompt, GxStr title, GxStr def) = NULL;

/*---------------------------------------------------------------------------*/

/* The title over the prompt: a browser's dialog shows the page's address as its own */
static char *i_dialog_text(GxStr prompt, GxStr title)
{
    size_t np = prompt != NULL ? (size_t)prompt->len : 0, nt = title != NULL ? (size_t)title->len : 0;
    char *t = i_alloc(np + nt + 3);
    if (nt > 0)
    {
        memcpy(t, gx_cstr(title), nt);
        memcpy(t + nt, "\n\n", 2);
        nt += 2;
    }
    if (np > 0)
        memcpy(t + nt, gx_cstr(prompt), np);
    return t;
}

/*---------------------------------------------------------------------------*/

/* vbOKOnly: alert; the others confirm, OK their first button, Cancel their last (the one Esc gives) */
static int16_t i_web_msgbox(GxStr prompt, int32_t buttons, GxStr title)
{
    static const int16_t ANSWERS[6][2] = {{1, 1}, {1, 2}, {4, 3}, {6, 2}, {6, 7}, {4, 2}};
    int32_t set = (buttons & 7) <= 5 ? buttons & 7 : 0;
    char *t = i_dialog_text(prompt, title);
    int r = nbw_dialog(set == 0 ? 0 : 1, t, "", NULL, 0);
    free(t);
    if (r < 0)
        return i_CONSOLE_MSGBOX(prompt, buttons, title);
    return ANSWERS[set][r == 1 ? 0 : 1];
}

/*---------------------------------------------------------------------------*/

/* "" when cancelled, as VB6 */
static GxStr i_web_inputbox(GxStr prompt, GxStr title, GxStr def)
{
    char *t = i_dialog_text(prompt, title), out[4096];
    int r = nbw_dialog(2, t, gx_cstr(def), out, sizeof(out));
    free(t);
    if (r < 0)
        return i_CONSOLE_INPUTBOX(prompt, title, def);
    return r == 1 ? gx_snew(out, (int32_t)strlen(out)) : NULL;
}

/*---------------------------------------------------------------------------*/

/* The browser's dialogs in place of the console's (gx_init); a test (GXRT_GUI_HIDDEN) keeps the console's */
void i_web_dialogs(void)
{
    const char *h = getenv("GXRT_GUI_HIDDEN");
    if (h != NULL && atoi(h) >= 1)
        return;
    i_CONSOLE_MSGBOX = gx_msgbox_fn;
    i_CONSOLE_INPUTBOX = gx_inputbox_fn;
    gx_msgbox_fn = i_web_msgbox;
    gx_inputbox_fn = i_web_inputbox;
}
#endif
