/*
 * AES Everywhere
 * nbrt: the program, numbers
 */

#include "nbrt.h"
#include "nbrt.inl"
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
#endif

#if !defined(_WIN32)
static int i_ARGC = 0;
static char **i_ARGV = NULL;
#endif
static uint32_t i_SEED = 0x50000;
int64_t i_live = 0;

/*---------------------------------------------------------------------------*/

void nb_init(int argc, char **argv)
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
void nb_finish(void)
{
    const char *leaks = getenv("NBRT_LEAKS");
    i_files_end();
    nb_app_end();
    nb_errclear();
    fflush(stdout);
    if (leaks != NULL && leaks[0] == '1' && i_live != 0)
        fprintf(stderr, "nbrt: %lld strings and arrays not released\n", (long long)i_live);
    fflush(stderr);
}

/*---------------------------------------------------------------------------*/

void nb_end(int code)
{
    nb_finish();
    exit(code);
}

/*---------------------------------------------------------------------------*/

static int16_t i_console_msgbox(NBStr prompt, int32_t buttons, NBStr title)
{
    (void)title;
    nb_pr_s(0, prompt);
    nb_pr_nl(0);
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

static NBStr i_console_inputbox(NBStr prompt, NBStr title, NBStr def)
{
    char line[1024];
    (void)title;
    nb_pr_s(0, prompt);
    nb_pr_s(0, &(nbstr_t)NB_LIT(" ", 1, 1));
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == NULL)
        return nb_sref(def);
    line[strcspn(line, "\r\n")] = '\0';
    return nb_snew(line, (int32_t)strlen(line));
}

/*---------------------------------------------------------------------------*/

int16_t (*nb_msgbox_fn)(NBStr prompt, int32_t buttons, NBStr title) = i_console_msgbox;
NBStr (*nb_inputbox_fn)(NBStr prompt, NBStr title, NBStr def) = i_console_inputbox;

/*---------------------------------------------------------------------------*/

NBObj *(*nb_loadpicture_fn)(NBStr path) = NULL;

/* LoadPicture: only a program with forms has pictures */
NBObj *nb_loadpicture(NBStr path)
{
    if (nb_loadpicture_fn == NULL)
        nb_err(481);
    return nb_loadpicture_fn(path);
}

/*---------------------------------------------------------------------------*/

/* RGB: VB6 takes what is over 255 as 255 */
int32_t nb_rgb(int32_t r, int32_t g, int32_t b)
{
    r = r < 0 ? 0 : (r > 255 ? 255 : r);
    g = g < 0 ? 0 : (g > 255 ? 255 : g);
    b = b < 0 ? 0 : (b > 255 ? 255 : b);
    return r | (g << 8) | (b << 16);
}

/*---------------------------------------------------------------------------*/

/* QBColor: the 16 colours of QuickBASIC */
int32_t nb_qbcolor(int32_t n)
{
    static const int32_t colors[16] = {0x000000, 0x800000, 0x008000, 0x808000, 0x000080, 0x800080, 0x008080, 0xC0C0C0,
                                       0x808080, 0xFF0000, 0x00FF00, 0xFFFF00, 0x0000FF, 0xFF00FF, 0x00FFFF, 0xFFFFFF};
    if (n < 0 || n > 15)
        nb_err(5);
    return colors[n];
}

/*---------------------------------------------------------------------------*/

int16_t nb_msgbox(NBStr prompt, int32_t buttons, NBStr title)
{
    return nb_msgbox_fn(prompt, buttons, title);
}

/*---------------------------------------------------------------------------*/

NBStr nb_inputbox(NBStr prompt, NBStr title, NBStr def)
{
    return nb_inputbox_fn(prompt, title, def);
}

/*---------------------------------------------------------------------------*/

void nb_stop(void)
{
#if defined(_WIN32)
    if (IsDebuggerPresent())
        DebugBreak();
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
        nb_err(7);
    return p;
}

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
static NBStr i_wide(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    NBStr s = NULL;
    if (n > 1)
    {
        char *b = i_alloc((size_t)n);
        WideCharToMultiByte(CP_UTF8, 0, w, -1, b, n, NULL, NULL);
        s = nb_snew(b, n - 1);
        free(b);
    }
    return s;
}
#endif

/*---------------------------------------------------------------------------*/

/* The command line after the program's name, as Command$ gives it */
NBStr nb_command(void)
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
    NBStr s = NULL;
    int i;
    for (i = 1; i < i_ARGC; ++i)
    {
        NBStr a = nb_snew(i_ARGV[i], (int32_t)strlen(i_ARGV[i]));
        NBStr t = NULL;
        if (i > 1)
        {
            NBStr sp = nb_snew(" ", 1);
            t = nb_cat(s, sp);
            nb_sfree(&sp);
            nb_smove(&s, &t);
        }
        t = nb_cat(s, a);
        nb_smove(&s, &t);
        nb_sfree(&a);
    }
    return s;
#endif
}

/*---------------------------------------------------------------------------*/

NBStr nb_environ(NBStr name)
{
#if defined(_WIN32)
    int n = MultiByteToWideChar(CP_UTF8, 0, nb_cstr(name), -1, NULL, 0);
    wchar_t *w = i_alloc((size_t)n * sizeof(wchar_t));
    const wchar_t *v;
    NBStr s = NULL;
    MultiByteToWideChar(CP_UTF8, 0, nb_cstr(name), -1, w, n);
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
    const char *n = nb_cstr(name), *v = getenv(n);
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
    return v != NULL ? nb_snew(v, (int32_t)strlen(v)) : NULL;
#endif
}

/*---------------------------------------------------------------------------*/

/* Seconds since midnight */
float nb_timer(void)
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
float nb_rnd(float n)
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

float nb_rnd0(void)
{
    return nb_rnd(1);
}

/*---------------------------------------------------------------------------*/

void nb_randomize(double seed)
{
    uint64_t bits;
    uint32_t hi;
    memcpy(&bits, &seed, sizeof(bits));
    hi = (uint32_t)(bits >> 32);
    hi = ((hi & 0xFFFF) ^ (hi >> 16)) << 8;
    i_SEED = (i_SEED & 0xFF0000FF) | (hi & 0xFFFF00);
}

/*---------------------------------------------------------------------------*/

void nb_randomize0(void)
{
    nb_randomize((double)nb_timer());
}

/*---------------------------------------------------------------------------*/

int16_t nb_doevents(void)
{
    return 0;
}

/*---------------------------------------------------------------------------*/

double nb_fd(double d)
{
    if (!isfinite(d))
        nb_err(6);
    return d;
}

/*---------------------------------------------------------------------------*/

float nb_ff(float f)
{
    if (!isfinite(f))
        nb_err(6);
    return f;
}

/*---------------------------------------------------------------------------*/

/* 1 / 0 is Division by zero, 0 / 0 Overflow */
double nb_divd(double a, double b)
{
    if (b == 0)
        nb_err(a == 0 ? 6 : 11);
    return nb_fd(a / b);
}

/*---------------------------------------------------------------------------*/

float nb_divf(float a, float b)
{
    if (b == 0)
        nb_err(a == 0 ? 6 : 11);
    return nb_ff(a / b);
}

/*---------------------------------------------------------------------------*/

int64_t nb_idiv(int64_t a, int64_t b)
{
    if (b == 0)
        nb_err(11);
    if (b == -1 && a == INT64_MIN)
        nb_err(6);
    return a / b;
}

/*---------------------------------------------------------------------------*/

int64_t nb_mod(int64_t a, int64_t b)
{
    if (b == 0)
        nb_err(11);
    if (b == -1)
        return 0;
    return a % b;
}

/*---------------------------------------------------------------------------*/

double nb_pow(double a, double b)
{
    if (a < 0 && b != floor(b))
        nb_err(5);
    if (a == 0 && b < 0)
        nb_err(5);
    return nb_fd(pow(a, b));
}

/*---------------------------------------------------------------------------*/

double nb_sqr(double d)
{
    if (d < 0)
        nb_err(5);
    return sqrt(d);
}

/*---------------------------------------------------------------------------*/

double nb_log(double d)
{
    if (d <= 0)
        nb_err(5);
    return log(d);
}

/*---------------------------------------------------------------------------*/

int64_t nb_absll(int64_t n)
{
    if (n == INT64_MIN)
        nb_err(6);
    return n < 0 ? -n : n;
}

/*---------------------------------------------------------------------------*/

int16_t nb_sgn(double d)
{
    return (int16_t)((d > 0) - (d < 0));
}

/*---------------------------------------------------------------------------*/

double nb_exp(double d)
{
    return nb_fd(exp(d));
}
