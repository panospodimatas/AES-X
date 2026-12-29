/*
 * AES-X
 * gxrt: the program, numbers
 */

#include "gxrt.h"
#include "gxnet.h"
#include "gxrt.inl"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <signal.h>
#include <strings.h>
#include <unistd.h>
#if defined(__FreeBSD__) || defined(__NetBSD__)
#include <sys/param.h>
#include <sys/sysctl.h>
#if defined(__FreeBSD__)
#include <sys/user.h>
#endif
#endif
#endif

#if !defined(_WIN32)
static int i_ARGC = 0;
static char **i_ARGV = NULL;
#endif
static uint32_t i_SEED = 0x50000;
int64_t i_live = 0;

/*---------------------------------------------------------------------------*/

void gx_init(int argc, char **argv)
{
#if defined(_WIN32)
    (void)argc;
    (void)argv;
    SetConsoleOutputCP(CP_UTF8);
#else
    i_ARGC = argc;
    i_ARGV = argv;
#endif
#if defined(__EMSCRIPTEN__)
    i_web_dialogs();
#endif
}

/*---------------------------------------------------------------------------*/

/* The end of a program, without leaving (a GUI program's loop leaves by itself) */
void gx_finish(void)
{
    const char *leaks = getenv("GXRT_LEAKS");
    gx_printer_end();
    i_files_end();
    gx_app_end();
    gx_errclear();
    fflush(stdout);
    if (leaks != NULL && leaks[0] == '1' && i_live != 0)
        fprintf(stderr, "gxrt: %lld strings and arrays not released\n", (long long)i_live);
    fflush(stderr);
}

/*---------------------------------------------------------------------------*/

void gx_end(int code)
{
    gx_finish();
    exit(code);
}

/*---------------------------------------------------------------------------*/

static int16_t i_console_msgbox(GxStr prompt, int32_t buttons, GxStr title)
{
    (void)title;
    gx_pr_s(0, prompt);
    gx_pr_nl(0);
    fflush(stdout);
    /* vbOK, or the first of vbYesNo... */
    switch (buttons & 7)
    {
    case 2:
        return 3;
    case 3:
    case 4:
        return 6;
    case 5:
        return 4;
    default:
        return 1;
    }
}

/*---------------------------------------------------------------------------*/

static GxStr i_console_inputbox(GxStr prompt, GxStr title, GxStr def)
{
    char line[1024];
    (void)title;
    gx_pr_s(0, prompt);
    gx_pr_s(0, &(gxstr_t)GX_LIT(" ", 1, 1));
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == NULL)
        return gx_sref(def);
    line[strcspn(line, "\r\n")] = '\0';
    return gx_snew(line, (int32_t)strlen(line));
}

/*---------------------------------------------------------------------------*/

int16_t (*gx_msgbox_fn)(GxStr prompt, int32_t buttons, GxStr title) = i_console_msgbox;
GxStr (*gx_inputbox_fn)(GxStr prompt, GxStr title, GxStr def) = i_console_inputbox;

/*---------------------------------------------------------------------------*/

GxObj *(*gx_loadpicture_fn)(GxStr path) = NULL;

/* LoadPicture: only a program with forms has pictures */
GxObj *gx_loadpicture(GxStr path)
{
    if (gx_loadpicture_fn == NULL)
        gx_err(481);
    return gx_loadpicture_fn(path);
}

/*---------------------------------------------------------------------------*/

void (*gx_savepicture_fn)(GxObj *pic, GxStr path) = NULL;

/* SavePicture picture, file */
void gx_savepicture(GxObj *pic, GxStr path)
{
    if (pic == NULL || gx_savepicture_fn == NULL)
        gx_err(481);
    if (path == NULL)
        gx_err(75);
    gx_savepicture_fn(pic, path);
}

/*---------------------------------------------------------------------------*/

/* RGB: VB6 takes what is over 255 as 255 */
int32_t gx_rgb(int32_t r, int32_t g, int32_t b)
{
    r = r < 0 ? 0 : (r > 255 ? 255 : r);
    g = g < 0 ? 0 : (g > 255 ? 255 : g);
    b = b < 0 ? 0 : (b > 255 ? 255 : b);
    return r | (g << 8) | (b << 16);
}

/*---------------------------------------------------------------------------*/

/* QBColor: the 16 colours of QuickBASIC */
int32_t gx_qbcolor(int32_t n)
{
    static const int32_t colors[16] = {0x000000, 0x800000, 0x008000, 0x808000, 0x000080, 0x800080, 0x008080, 0xC0C0C0,
                                       0x808080, 0xFF0000, 0x00FF00, 0xFFFF00, 0x0000FF, 0xFF00FF, 0x00FFFF, 0xFFFFFF};
    if (n < 0 || n > 15)
        gx_err(5);
    return colors[n];
}

/*---------------------------------------------------------------------------*/

int16_t gx_msgbox(GxStr prompt, int32_t buttons, GxStr title)
{
    return gx_msgbox_fn(prompt, buttons, title);
}

/*---------------------------------------------------------------------------*/

GxStr gx_inputbox(GxStr prompt, GxStr title, GxStr def)
{
    return gx_inputbox_fn(prompt, title, def);
}

/*---------------------------------------------------------------------------*/

int32_t gx_ask_x = GX_NOPOS, gx_ask_y = GX_NOPOS;

/* InputBox(prompt, title, default, xpos, ypos): the place of its window, GX_NOPOS in the middle */
GxStr gx_inputboxat(GxStr prompt, GxStr title, GxStr def, int32_t x, int32_t y)
{
    GxStr s;
    gx_ask_x = x;
    gx_ask_y = y;
    s = gx_inputbox_fn(prompt, title, def);
    gx_ask_x = gx_ask_y = GX_NOPOS;
    return s;
}

/*---------------------------------------------------------------------------*/

void gx_stop(void)
{
#if defined(_WIN32)
    if (IsDebuggerPresent())
        DebugBreak();
#elif defined(__FreeBSD__) || defined(__NetBSD__)
    /* A debugger is tracing the program: the kernel's P_TRACED (A11) */
#if defined(__FreeBSD__)
    struct kinfo_proc kp;
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, (int)getpid()};
#else
    struct kinfo_proc2 kp;
    int mib[6] = {CTL_KERN, KERN_PROC2, KERN_PROC_PID, (int)getpid(), (int)sizeof(kp), 1};
#endif
    size_t len = sizeof(kp);
    memset(&kp, 0, sizeof(kp));
    if (sysctl(mib, (unsigned)(sizeof(mib) / sizeof(mib[0])), &kp, &len, NULL, 0) == 0 && len > 0 &&
#if defined(__FreeBSD__)
        (kp.ki_flag & P_TRACED) != 0)
#else
        (kp.p_flag & P_TRACED) != 0)
#endif
        raise(SIGTRAP);
#else
    /* A debugger is tracing the program: /proc/self/status's TracerPid is not 0 */
    FILE *f = fopen("/proc/self/status", "r");
    char line[256];
    int traced = 0;
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        if (strncmp(line, "TracerPid:", 10) == 0)
            traced = atoi(line + 10) != 0;
    }
    if (f != NULL)
        fclose(f);
    if (traced)
        raise(SIGTRAP);
#endif
}

/*---------------------------------------------------------------------------*/

void *i_alloc(size_t size)
{
    void *p = calloc(1, size);
    if (p == NULL)
        gx_err(7);
    return p;
}

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
static GxStr i_wide(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    GxStr s = NULL;
    if (n > 1)
    {
        char *b = i_alloc((size_t)n);
        WideCharToMultiByte(CP_UTF8, 0, w, -1, b, n, NULL, NULL);
        s = gx_snew(b, n - 1);
        free(b);
    }
    return s;
}
#endif

/*---------------------------------------------------------------------------*/

/* The command line after the program's name, as Command$ gives it */
GxStr gx_command(void)
{
#if defined(_WIN32)
    const wchar_t *c = GetCommandLineW();
    if (*c == L'"')
    {
        for (++c; *c != L'\0' && *c != L'"'; ++c)
            ;
        if (*c == L'"')
            ++c;
    }
    else
    {
        while (*c != L'\0' && *c != L' ' && *c != L'\t')
            ++c;
    }
    while (*c == L' ' || *c == L'\t')
        ++c;
    return i_wide(c);
#else
    GxStr s = NULL;
    int i;
    for (i = 1; i < i_ARGC; ++i)
    {
        GxStr a = gx_snew(i_ARGV[i], (int32_t)strlen(i_ARGV[i]));
        GxStr t = NULL;
        if (i > 1)
        {
            GxStr sp = gx_snew(" ", 1);
            t = gx_cat(s, sp);
            gx_sfree(&sp);
            gx_smove(&s, &t);
        }
        t = gx_cat(s, a);
        gx_smove(&s, &t);
        gx_sfree(&a);
    }
    return s;
#endif
}

/*---------------------------------------------------------------------------*/

GxStr gx_environ(GxStr name)
{
#if defined(_WIN32)
    int n = MultiByteToWideChar(CP_UTF8, 0, gx_cstr(name), -1, NULL, 0);
    wchar_t *w = i_alloc((size_t)n * sizeof(wchar_t));
    const wchar_t *v;
    GxStr s = NULL;
    MultiByteToWideChar(CP_UTF8, 0, gx_cstr(name), -1, w, n);
    v = _wgetenv(w);
    if (v != NULL)
        s = i_wide(v);
    free(w);
    return s;
#else
    /* Windows' names that programs ask for, as Linux has them */
    static const char *ALIASES[][3] = {{"TEMP", "TMPDIR", "/tmp"}, {"TMP", "TMPDIR", "/tmp"}, {"USERPROFILE", "HOME", NULL}, {"HOMEPATH", "HOME", NULL},
                                       {"USERNAME", "USER", NULL}, {"COMPUTERNAME", "HOSTNAME", NULL}, {"APPDATA", "XDG_CONFIG_HOME", ".config"},
                                       {"LOCALAPPDATA", "XDG_DATA_HOME", ".local/share"}};
    const char *n = gx_cstr(name), *v = getenv(n);
    char buf[4096];
    size_t i;
    for (i = 0; v == NULL && i < sizeof(ALIASES) / sizeof(ALIASES[0]); ++i)
    {
        if (strcasecmp(n, ALIASES[i][0]) != 0)
            continue;
        v = getenv(ALIASES[i][1]);
        if (v == NULL && ALIASES[i][2] != NULL && ALIASES[i][2][0] == '/')
        {
            v = ALIASES[i][2];
        }
        else if (v == NULL && ALIASES[i][2] != NULL && getenv("HOME") != NULL)
        {
            snprintf(buf, sizeof(buf), "%s/%s", getenv("HOME"), ALIASES[i][2]);
            v = buf;
        }
        else if (v == NULL && strcmp(ALIASES[i][0], "COMPUTERNAME") == 0 && gethostname(buf, sizeof(buf)) == 0)
        {
            v = buf;
        }
    }
    return v != NULL ? gx_snew(v, (int32_t)strlen(v)) : NULL;
#endif
}

/*---------------------------------------------------------------------------*/

/* Seconds since midnight */
float gx_timer(void)
{
#if defined(_WIN32)
    SYSTEMTIME t;
    GetLocalTime(&t);
    return (float)(t.wHour * 3600 + t.wMinute * 60 + t.wSecond) + (float)t.wMilliseconds / 1000.f;
#else
    struct timespec ts;
    struct tm tm;
    clock_gettime(CLOCK_REALTIME, &ts);
    localtime_r(&ts.tv_sec, &tm);
    return (float)(tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec) + (float)ts.tv_nsec / 1e9f;
#endif
}

/*---------------------------------------------------------------------------*/

/* VB6's generator, so a seed gives the same numbers as there */
float gx_rnd(float n)
{
    if (n < 0)
    {
        uint32_t bits;
        memcpy(&bits, &n, sizeof(bits));
        i_SEED = (bits + (bits >> 24)) & 0xFFFFFF;
    }

    if (n != 0)
        i_SEED = (i_SEED * 0x43FD43FDu + 0xC39EC3u) & 0xFFFFFF;
    return (float)i_SEED / 16777216.f;
}

/*---------------------------------------------------------------------------*/

float gx_rnd0(void)
{
    return gx_rnd(1);
}

/*---------------------------------------------------------------------------*/

void gx_randomize(double seed)
{
    uint64_t bits;
    uint32_t hi;
    memcpy(&bits, &seed, sizeof(bits));
    hi = (uint32_t)(bits >> 32);
    hi = ((hi & 0xFFFF) ^ (hi >> 16)) << 8;
    i_SEED = (i_SEED & 0xFF0000FF) | (hi & 0xFFFF00);
}

/*---------------------------------------------------------------------------*/

void gx_randomize0(void)
{
    gx_randomize((double)gx_timer());
}

/*---------------------------------------------------------------------------*/

int16_t (*gx_doevents_fn)(void);

/* DoEvents: what waits is handled (a program with forms); the number of forms shown */
int16_t gx_doevents(void)
{
    /* (A13 V6) A Winsock's events. A program without forms waits in a loop of DoEvents: not at full speed */
    int32_t n = gx_sockets_poll();
    if (gx_doevents_fn != NULL)
        return gx_doevents_fn();
    if (n > 0)
        i_net_pause(1);
    return 0;
}

/*---------------------------------------------------------------------------*/

double gx_fd(double d)
{
    if (!isfinite(d))
        gx_err(6);
    return d;
}

/*---------------------------------------------------------------------------*/

float gx_ff(float f)
{
    if (!isfinite(f))
        gx_err(6);
    return f;
}

/*---------------------------------------------------------------------------*/

/* 1 / 0 is Division by zero, 0 / 0 Overflow */
double gx_divd(double a, double b)
{
    if (b == 0)
        gx_err(a == 0 ? 6 : 11);
    return gx_fd(a / b);
}

/*---------------------------------------------------------------------------*/

float gx_divf(float a, float b)
{
    if (b == 0)
        gx_err(a == 0 ? 6 : 11);
    return gx_ff(a / b);
}

/*---------------------------------------------------------------------------*/

int64_t gx_idiv(int64_t a, int64_t b)
{
    if (b == 0)
        gx_err(11);
    if (b == -1 && a == INT64_MIN)
        gx_err(6);
    return a / b;
}

/*---------------------------------------------------------------------------*/

int64_t gx_mod(int64_t a, int64_t b)
{
    if (b == 0)
        gx_err(11);
    if (b == -1)
        return 0;
    return a % b;
}

/*---------------------------------------------------------------------------*/

double gx_pow(double a, double b)
{
    if (a < 0 && b != floor(b))
        gx_err(5);
    if (a == 0 && b < 0)
        gx_err(5);
    return gx_fd(pow(a, b));
}

/*---------------------------------------------------------------------------*/

double gx_sqr(double d)
{
    if (d < 0)
        gx_err(5);
    return sqrt(d);
}

/*---------------------------------------------------------------------------*/

double gx_log(double d)
{
    if (d <= 0)
        gx_err(5);
    return log(d);
}

/*---------------------------------------------------------------------------*/

int64_t gx_absll(int64_t n)
{
    if (n == INT64_MIN)
        gx_err(6);
    return n < 0 ? -n : n;
}

/*---------------------------------------------------------------------------*/

int16_t gx_sgn(double d)
{
    return (int16_t)((d > 0) - (d < 0));
}

/*---------------------------------------------------------------------------*/

double gx_exp(double d)
{
    return gx_fd(exp(d));
}
