/*
 * AES-X
 * gxrt: more of VB6's functions (A13 V5): settings, byte strings, Filter, Partition, CVErr, CallByName, LSet and
 * RSet, On n GoTo, the system's clock, SendKeys and AppActivate, a program's resources, App's log
 *
 * A program's settings are the registry's on Windows, where VB6 keeps them (HKEY_CURRENT_USER\Software\VB and VBA
 * Program Settings\program\section); elsewhere an .ini file a program: ~/.config/gxbasic/PROGRAM.ini (XDG_CONFIG_HOME's),
 * on TOS PROGRAM.INI beside the program; a web page's the browser keeps for it (localStorage).
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <errno.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif !defined(__MINT__)
#include <syslog.h>
#endif
#endif

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
static wchar_t *i_wide(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = i_alloc((size_t)(n + 1) * sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}

/*---------------------------------------------------------------------------*/

static GxStr i_utf8(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *b = i_alloc((size_t)n + 1);
    GxStr s;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, b, n, NULL, NULL);
    s = gx_snew(b, (int32_t)strlen(b));
    free(b);
    return s;
}
#endif

/*===========================================================================*/
/* Settings                                                                  */
/*===========================================================================*/

/* GetAllSettings' array: (0 To n - 1, 0 To 1), the names and their values */
static GxVar i_pairs(GxStr *names, GxStr *values, int32_t n)
{
    GxVar v;
    GxArray *a = NULL;
    int32_t bounds[4] = {0, 0, 0, 1}, i;
    memset(&v, 0, sizeof(v));
    if (n > 0)
    {
        bounds[1] = n - 1;
        gx_adim(&a, GXT_STRING, sizeof(GxStr), NULL, 2, bounds);
        a->fixed = 0;
        for (i = 0; i < n; ++i)
        {
            ((GxStr *)a->data)[i] = names[i];
            ((GxStr *)a->data)[n + i] = values[i];
        }
        v.vt = GXV_ARRAY | GXV_STRING;
        v.u.a = a;
    }
    free(names);
    free(values);
    return v;
}

/*---------------------------------------------------------------------------*/

/* DeleteSetting app, "" is a mistake, not all of the program's settings */
static void i_deletable(GxStr section, GxStr key, int32_t given)
{
    if (((given & 1) != 0) != (section != NULL) || ((given & 2) != 0) != (key != NULL) || (key != NULL && section == NULL))
        gx_err(5);
}

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)

/* The registry's key of a program, or of one of its sections; its text malloc'd */
static wchar_t *i_regpath(GxStr app, GxStr section)
{
    static const char ROOT[] = "Software\\VB and VBA Program Settings\\";
    size_t n = sizeof(ROOT) + (app != NULL ? (size_t)app->len : 0) + (section != NULL ? (size_t)section->len : 0) + 2;
    char *b;
    wchar_t *w;
    if (app == NULL)
        gx_err(5);
    b = i_alloc(n);
    snprintf(b, n, "%s%s%s%s", ROOT, gx_cstr(app), section != NULL ? "\\" : "", gx_cstr(section));
    w = i_wide(b);
    free(b);
    return w;
}

/*---------------------------------------------------------------------------*/

static HKEY i_regopen(GxStr app, GxStr section)
{
    wchar_t *w = i_regpath(app, section);
    HKEY k = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, w, 0, KEY_READ | KEY_WRITE, &k) != ERROR_SUCCESS)
        k = NULL;
    free(w);
    return k;
}

/*---------------------------------------------------------------------------*/

/* A value's text; 0 when it is none */
static int i_regget(HKEY k, const wchar_t *name, GxStr *out)
{
    DWORD type = 0, size = 0;
    wchar_t *b;
    if (RegQueryValueExW(k, name, NULL, &type, NULL, &size) != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ))
        return 0;
    b = i_alloc((size_t)size + 2 * sizeof(wchar_t));
    memset(b, 0, (size_t)size + 2 * sizeof(wchar_t));
    if (RegQueryValueExW(k, name, NULL, &type, (BYTE *)b, &size) != ERROR_SUCCESS)
    {
        free(b);
        return 0;
    }
    *out = i_utf8(b);
    free(b);
    return 1;
}

/*---------------------------------------------------------------------------*/

GxStr gx_getsetting(GxStr app, GxStr section, GxStr key, GxStr def)
{
    HKEY k = i_regopen(app, section);
    wchar_t *name;
    GxStr s = NULL;
    int there;
    if (k == NULL)
        return gx_sref(def);
    name = i_wide(gx_cstr(key));
    there = i_regget(k, name, &s);
    free(name);
    RegCloseKey(k);
    return there ? s : gx_sref(def);
}

/*---------------------------------------------------------------------------*/

void gx_savesetting(GxStr app, GxStr section, GxStr key, GxStr value)
{
    wchar_t *w, *name, *text;
    HKEY k = NULL;
    LONG r;
    if (section == NULL || key == NULL)
        gx_err(5);
    w = i_regpath(app, section);
    r = RegCreateKeyExW(HKEY_CURRENT_USER, w, 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &k, NULL);
    free(w);
    if (r != ERROR_SUCCESS)
        gx_err(5);
    name = i_wide(gx_cstr(key));
    text = i_wide(gx_cstr(value));
    r = RegSetValueExW(k, name, 0, REG_SZ, (const BYTE *)text, (DWORD)((wcslen(text) + 1) * sizeof(wchar_t)));
    free(name);
    free(text);
    RegCloseKey(k);
    if (r != ERROR_SUCCESS)
        gx_err(5);
}

/*---------------------------------------------------------------------------*/

void gx_deletesetting(GxStr app, GxStr section, GxStr key, int32_t given)
{
    LONG r;
    i_deletable(section, key, given);
    if (key != NULL)
    {
        HKEY k = i_regopen(app, section);
        wchar_t *name;
        if (k == NULL)
            gx_err(5);
        name = i_wide(gx_cstr(key));
        r = RegDeleteValueW(k, name);
        free(name);
        RegCloseKey(k);
    }
    else
    {
        wchar_t *w = i_regpath(app, section);
        r = RegDeleteTreeW(HKEY_CURRENT_USER, w);
        free(w);
    }
    if (r != ERROR_SUCCESS)
        gx_err(5);
}

/*---------------------------------------------------------------------------*/

GxVar gx_getallsettings(GxStr app, GxStr section)
{
    HKEY k = section != NULL ? i_regopen(app, section) : NULL;
    GxStr *names = NULL, *values = NULL;
    int32_t n = 0;
    DWORD i;
    for (i = 0; k != NULL; ++i)
    {
        wchar_t name[16384];
        DWORD size = 16384;
        GxStr s = NULL;
        if (RegEnumValueW(k, i, name, &size, NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
            break;
        if (!i_regget(k, name, &s))
            continue;
        names = realloc(names, sizeof(GxStr) * (size_t)(n + 1));
        values = realloc(values, sizeof(GxStr) * (size_t)(n + 1));
        names[n] = i_utf8(name);
        values[n++] = s;
    }
    if (k != NULL)
        RegCloseKey(k);
    return i_pairs(names, values, n);
}

#else

/* An .ini's lines: [section], name=value -- others (a comment) stay as they are */
typedef struct _ini_t i_Ini;
struct _ini_t
{
    char *text; /* malloc'd: a section's name, a setting's as the file has it, or the whole line */
    char *value;
    char kind; /* '[', '=' or ' ' */
};

static i_Ini *i_LINES = NULL; /* (static: an error on the way leaves them to the next call) */
static int i_NLINES = 0;

static void i_ini_free(void)
{
    int i;
    for (i = 0; i < i_NLINES; ++i)
    {
        free(i_LINES[i].text);
        free(i_LINES[i].value);
    }
    free(i_LINES);
    i_LINES = NULL;
    i_NLINES = 0;
}

/*---------------------------------------------------------------------------*/

static char *i_dup(const char *s, size_t n)
{
    char *b = i_alloc(n + 1);
    memcpy(b, s, n);
    b[n] = '\0';
    return b;
}

/*---------------------------------------------------------------------------*/

static void i_ini_add(int at, char kind, char *text, char *value)
{
    i_LINES = realloc(i_LINES, sizeof(i_Ini) * (size_t)(i_NLINES + 1));
    if (i_LINES == NULL)
        gx_err(7);
    memmove(&i_LINES[at + 1], &i_LINES[at], sizeof(i_Ini) * (size_t)(i_NLINES - at));
    i_LINES[at].kind = kind;
    i_LINES[at].text = text;
    i_LINES[at].value = value;
    i_NLINES++;
}

/*---------------------------------------------------------------------------*/

/* Text for a line: "\\", "\n", "\r" and, in a name, what would end it as \xHH; malloc'd */
static char *i_escape(GxStr s, int name)
{
    static const char HEX[] = "0123456789ABCDEF";
    int32_t i, len = s != NULL ? s->len : 0;
    char *b = i_alloc((size_t)len * 4 + 1), *p = b;
    for (i = 0; i < len; ++i)
    {
        unsigned char c = (unsigned char)s->s[i];
        if (c == '\\' || c == '\n' || c == '\r')
        {
            *p++ = '\\';
            *p++ = (char)(c == '\\' ? '\\' : (c == '\n' ? 'n' : 'r'));
        }
        else if (c < 32 || (name && (c == '=' || c == ']' || (i == 0 && (c == '[' || c == ';' || c == '#')))))
        {
            *p++ = '\\';
            *p++ = 'x';
            *p++ = HEX[c >> 4];
            *p++ = HEX[c & 15];
        }
        else
        {
            *p++ = (char)c;
        }
    }
    *p = '\0';
    return b;
}

/*---------------------------------------------------------------------------*/

static GxStr i_unescape(const char *s)
{
    char *b = i_alloc(strlen(s) + 1), *p = b;
    GxStr r;
    for (; *s != '\0'; ++s)
    {
        unsigned h;
        if (*s != '\\' || s[1] == '\0')
            *p++ = *s;
        else if (s[1] == 'x' && s[2] != '\0' && s[3] != '\0' && sscanf(s + 2, "%2x", &h) == 1)
        {
            *p++ = (char)h;
            s += 3;
        }
        else
        {
            ++s;
            *p++ = (char)(*s == 'n' ? '\n' : (*s == 'r' ? '\r' : *s));
        }
    }
    r = gx_snew(b, (int32_t)(p - b));
    free(b);
    return r;
}

/*---------------------------------------------------------------------------*/

#if defined(__EMSCRIPTEN__)
/* The browser's storage for this page: malloc'd text, 0 none; under node (no storage) the file below */
EM_JS(char *, gxw_setting_load, (const char *app), {
    try {
        var s = localStorage.getItem("gxbasic:" + UTF8ToString(app));
        return s === null ? 0 : stringToNewUTF8(s);
    } catch (e) {
        return 0;
    }
});

EM_JS(int, gxw_setting_store, (const char *app, const char *text), {
    try {
        if (text === 0 || text === 0n)
            localStorage.removeItem("gxbasic:" + UTF8ToString(app));
        else
            localStorage.setItem("gxbasic:" + UTF8ToString(app), UTF8ToString(text));
        return 1;
    } catch (e) {
        return 0;
    }
});
#endif

/*---------------------------------------------------------------------------*/

/* The program's file; make: its folder made */
static void i_ini_path(GxStr app, char *path, size_t size, int make)
{
    char name[256], *p;
    size_t n;
    if (app == NULL)
        gx_err(5);
    snprintf(name, sizeof(name), "%s", gx_cstr(app));
    for (p = name; *p != '\0'; ++p)
    {
        if (strchr("/\\:*?\"<>|", *p) != NULL || (unsigned char)*p < 32 || (p == name && *p == '.'))
            *p = '_';
    }
#if defined(__MINT__)
    {
        /* 8 letters of it, beside the program */
        GxStr dir = gx_app_path();
        char s[9];
        int k = 0;
        for (p = name; *p != '\0' && k < 8; ++p)
        {
            if ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'Z') || *p == '_')
                s[k++] = *p;
            else if (*p >= 'a' && *p <= 'z')
                s[k++] = (char)(*p - 32);
        }
        s[k] = '\0';
        n = (size_t)snprintf(path, size, "%s%s%s.INI", gx_cstr(dir), dir != NULL ? "/" : "", k > 0 ? s : "SETTINGS");
        gx_sfree(&dir);
        (void)make;
    }
#else
    {
        const char *base = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
        if (base != NULL && base[0] != '\0')
            n = (size_t)snprintf(path, size, "%s/gxbasic/%s.ini", base, name);
        else
            n = (size_t)snprintf(path, size, "%s/.config/gxbasic/%s.ini", home != NULL ? home : "", name);
        for (p = path + 1; make && *p != '\0'; ++p)
        {
            if (*p == '/')
            {
                *p = '\0';
                mkdir(path, 0700);
                *p = '/';
            }
        }
    }
#endif
    if (n >= size)
        gx_err(5);
}

/*---------------------------------------------------------------------------*/

static void i_ini_read(GxStr app)
{
    char path[4096], *text = NULL, *p;
    size_t n = 0;
    i_ini_free();
    i_ini_path(app, path, sizeof(path), 0);
#if defined(__EMSCRIPTEN__)
    text = gxw_setting_load(gx_cstr(app));
    n = text != NULL ? strlen(text) : 0;
#endif
    if (text == NULL)
    {
        FILE *f = fopen(path, "rb");
        size_t got, cap = 4096;
        if (f == NULL)
            return;
        text = i_alloc(cap + 1);
        while ((got = fread(text + n, 1, cap - n, f)) > 0)
        {
            n += got;
            if (n == cap)
            {
                cap *= 2;
                text = realloc(text, cap + 1);
                if (text == NULL)
                    gx_err(7);
            }
        }
        fclose(f);
        text[n] = '\0';
    }
    for (p = text; *p != '\0';)
    {
        size_t len = strcspn(p, "\n"), end = len > 0 && p[len - 1] == '\r' ? len - 1 : len;
        const char *eq = memchr(p, '=', end);
        if (p[0] == '[' && end > 1 && p[end - 1] == ']')
            i_ini_add(i_NLINES, '[', i_dup(p + 1, end - 2), NULL);
        else if (eq != NULL && p[0] != ';' && p[0] != '#')
            i_ini_add(i_NLINES, '=', i_dup(p, (size_t)(eq - p)), i_dup(eq + 1, end - (size_t)(eq - p) - 1));
        else
            i_ini_add(i_NLINES, ' ', i_dup(p, end), NULL);
        p += len;
        if (*p == '\n')
            ++p;
    }
    free(text);
}

/*---------------------------------------------------------------------------*/

static void i_ini_write(GxStr app)
{
    char path[4096], *b, *p;
    size_t n = 1;
    int i, ok = 0;
    for (i = 0; i < i_NLINES; ++i)
        n += strlen(i_LINES[i].text) + (i_LINES[i].value != NULL ? strlen(i_LINES[i].value) : 0) + 4;
    p = b = i_alloc(n);
    b[0] = '\0';
    for (i = 0; i < i_NLINES; ++i)
    {
        const i_Ini *l = &i_LINES[i];
        p += sprintf(p, l->kind == '[' ? "[%s]" : "%s", l->text);
        p += sprintf(p, "%s%s\n", l->kind == '=' ? "=" : "", l->kind == '=' ? l->value : "");
    }
    i_ini_free();
#if defined(__EMSCRIPTEN__)
    ok = gxw_setting_store(gx_cstr(app), b[0] != '\0' ? b : NULL);
#endif
    if (!ok)
    {
        i_ini_path(app, path, sizeof(path), 1);
        if (b[0] == '\0')
        {
            ok = remove(path) == 0;
        }
        else
        {
            FILE *f = fopen(path, "wb");
            ok = f != NULL && fwrite(b, 1, (size_t)(p - b), f) == (size_t)(p - b);
            if (f != NULL)
                ok = fclose(f) == 0 && ok;
        }
    }
    free(b);
    if (!ok)
        gx_err(75);
}

/*---------------------------------------------------------------------------*/

/* The lines of a section, its own first (*from) and past the last (*to); 0 when it is not there */
static int i_ini_section(GxStr section, int *from, int *to)
{
    char *name = i_escape(section, 1);
    int i;
    for (i = 0; i < i_NLINES && !(i_LINES[i].kind == '[' && gx_ieq(i_LINES[i].text, name)); ++i)
        ;
    free(name);
    *from = i;
    if (i == i_NLINES)
        return 0;
    for (++i; i < i_NLINES && i_LINES[i].kind != '['; ++i)
        ;
    *to = i;
    return 1;
}

/*---------------------------------------------------------------------------*/

static int i_ini_key(GxStr section, GxStr key)
{
    int i, from, to;
    char *name;
    if (!i_ini_section(section, &from, &to))
        return -1;
    name = i_escape(key, 1);
    for (i = from + 1; i < to && !(i_LINES[i].kind == '=' && gx_ieq(i_LINES[i].text, name)); ++i)
        ;
    free(name);
    return i < to ? i : -1;
}

/*---------------------------------------------------------------------------*/

GxStr gx_getsetting(GxStr app, GxStr section, GxStr key, GxStr def)
{
    int at;
    GxStr s;
    i_ini_read(app);
    at = i_ini_key(section, key);
    s = at >= 0 ? i_unescape(i_LINES[at].value) : gx_sref(def);
    i_ini_free();
    return s;
}

/*---------------------------------------------------------------------------*/

void gx_savesetting(GxStr app, GxStr section, GxStr key, GxStr value)
{
    int at, from, to;
    if (section == NULL || key == NULL)
        gx_err(5);
    i_ini_read(app);
    at = i_ini_key(section, key);
    if (at >= 0)
    {
        free(i_LINES[at].value);
        i_LINES[at].value = i_escape(value, 0);
    }
    else
    {
        if (!i_ini_section(section, &from, &to))
        {
            i_ini_add(i_NLINES, '[', i_escape(section, 1), NULL);
            to = i_NLINES;
        }
        i_ini_add(to, '=', i_escape(key, 1), i_escape(value, 0));
    }
    i_ini_write(app);
}

/*---------------------------------------------------------------------------*/

void gx_deletesetting(GxStr app, GxStr section, GxStr key, int32_t given)
{
    int from = 0, to, i;
    i_deletable(section, key, given);
    i_ini_read(app);
    to = i_NLINES;
    if (i_NLINES == 0 || (section != NULL && !i_ini_section(section, &from, &to)))
        gx_err(5);
    if (key != NULL)
    {
        from = i_ini_key(section, key);
        if (from < 0)
            gx_err(5);
        to = from + 1;
    }
    for (i = from; i < to; ++i)
    {
        free(i_LINES[i].text);
        free(i_LINES[i].value);
    }
    memmove(&i_LINES[from], &i_LINES[to], sizeof(i_Ini) * (size_t)(i_NLINES - to));
    i_NLINES -= to - from;
    i_ini_write(app);
}

/*---------------------------------------------------------------------------*/

GxVar gx_getallsettings(GxStr app, GxStr section)
{
    GxStr *names = NULL, *values = NULL;
    int from, to, i;
    int32_t n = 0;
    i_ini_read(app);
    if (section != NULL && i_ini_section(section, &from, &to))
    {
        names = i_alloc(sizeof(GxStr) * (size_t)(to - from));
        values = i_alloc(sizeof(GxStr) * (size_t)(to - from));
        for (i = from + 1; i < to; ++i)
        {
            if (i_LINES[i].kind != '=')
                continue;
            names[n] = i_unescape(i_LINES[i].text);
            values[n++] = i_unescape(i_LINES[i].value);
        }
    }
    i_ini_free();
    return i_pairs(names, values, n);
}

#endif

/*===========================================================================*/
/* Strings                                                                   */
/*===========================================================================*/

/*
 * LeftB, RightB, MidB: VB6's strings are two bytes a character, the lower first (LenB). gxBasic's are not, but these
 * give the characters those bytes would be; a byte left over at the end is the character of its number.
 */
static GxStr i_bytes(GxStr s, int64_t at, int64_t n)
{
    int64_t total = (int64_t)gx_len(s) * 2, i;
    uint32_t *cp;
    char *b;
    int32_t p = 0, k = 0, out = 0;
    GxStr r;
    if (at >= total || n <= 0)
        return NULL;
    if (n > total - at)
        n = total - at;
    if (at % 2 == 0 && n % 2 == 0)
        return gx_mid(s, (int32_t)(at / 2) + 1, (int32_t)(n / 2));
    cp = i_alloc(sizeof(uint32_t) * (size_t)(total / 2));
    while (p < s->len)
        p += i_decode(s->s + p, &cp[k++]);
    b = i_alloc((size_t)n * 3 + 4);
    for (i = 0; i < n; i += 2)
    {
        uint32_t lo = (cp[(at + i) / 2] >> ((at + i) % 2 * 8)) & 0xFF;
        uint32_t hi = i + 1 < n ? (cp[(at + i + 1) / 2] >> ((at + i + 1) % 2 * 8)) & 0xFF : 0;
        out += i_encode(hi << 8 | lo, b + out);
    }
    r = gx_snew(b, out);
    free(b);
    free(cp);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr gx_leftb(GxStr s, int32_t n)
{
    if (n < 0)
        gx_err(5);
    return i_bytes(s, 0, n);
}

/*---------------------------------------------------------------------------*/

GxStr gx_rightb(GxStr s, int32_t n)
{
    int64_t total = (int64_t)gx_len(s) * 2;
    if (n < 0)
        gx_err(5);
    return i_bytes(s, n < total ? total - n : 0, n);
}

/*---------------------------------------------------------------------------*/

GxStr gx_midb(GxStr s, int32_t start, int32_t n)
{
    if (start < 1 || n < 0)
        gx_err(5);
    return i_bytes(s, (int64_t)start - 1, n);
}

/*---------------------------------------------------------------------------*/

int16_t gx_ascb(GxStr s)
{
    return (int16_t)(gx_ascw(s) & 0xFF);
}

/*---------------------------------------------------------------------------*/

GxStr gx_chrb(int32_t n)
{
    if (n < 0 || n > 255)
        gx_err(5);
    return gx_chrw(n);
}

/*---------------------------------------------------------------------------*/

int32_t gx_instrb(int32_t start, GxStr s, GxStr find, int32_t text)
{
    int64_t total = (int64_t)gx_len(s) * 2, want = (int64_t)gx_len(find) * 2, at, i;
    uint32_t *a, *b;
    int32_t p, k, r = 0;
    if (start < 1)
        gx_err(5);
    if (start > total)
        return 0;
    if (find == NULL)
        return start;
    if (text != 0)
    {
        GxStr ls = gx_lcase(s), lf = gx_lcase(find);
        r = gx_instrb(start, ls, lf, 0);
        gx_sfree(&ls);
        gx_sfree(&lf);
        return r;
    }
    a = i_alloc(sizeof(uint32_t) * (size_t)(total / 2));
    b = i_alloc(sizeof(uint32_t) * (size_t)(want / 2));
    for (p = 0, k = 0; p < s->len;)
        p += i_decode(s->s + p, &a[k++]);
    for (p = 0, k = 0; p < find->len;)
        p += i_decode(find->s + p, &b[k++]);
    for (at = start - 1; r == 0 && at + want <= total; ++at)
    {
        for (i = 0; i < want && ((a[(at + i) / 2] >> ((at + i) % 2 * 8)) & 0xFF) == ((b[i / 2] >> (i % 2 * 8)) & 0xFF); ++i)
            ;
        if (i == want)
            r = (int32_t)at + 1;
    }
    free(a);
    free(b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* LSet, RSet: as many characters as the variable has now */
GxStr gx_lset(GxStr now, GxStr s, int32_t right)
{
    int32_t n = gx_len(now), len = gx_len(s);
    GxStr pad, r;
    if (len >= n)
        return gx_left(s, n);
    pad = gx_space(n - len);
    r = right ? gx_cat(pad, s) : gx_cat(s, pad);
    gx_sfree(&pad);
    return r;
}

/*---------------------------------------------------------------------------*/

/* Filter: the array's strings that have match in them, or (include 0) those that have not */
GxArray *gx_filter(GxArray *a, GxStr match, int32_t include, int32_t text)
{
    GxArray *r;
    int64_t i, n;
    int32_t k = 0;
    if (a == NULL || a->ndims != 1 || (a->type != GXT_STRING && a->type != GXT_VARIANT))
        gx_err(13);
    n = gx_acount(a);
    r = i_anew(GXT_STRING, sizeof(GxStr), 0, (int32_t)n);
    for (i = 0; i < n; ++i)
    {
        GxVar v = gx_velem(a, i);
        GxStr s = gx_v2s(v);
        if ((match == NULL || gx_instr(1, s, match, text) > 0) == (include != 0))
            ((GxStr *)r->data)[k++] = s;
        else
            gx_sfree(&s);
        gx_vfree(&v);
    }
    r->dim[0].count = k;
    return r;
}

/*---------------------------------------------------------------------------*/

/* Partition: "10:19", the range of interval numbers n is in; before start " : 9", past stop "100: " */
GxVar gx_partition(GxVar n, GxVar start, GxVar stop, GxVar interval)
{
    int64_t v, a, b, k, lo, hi;
    char lt[24] = "", ht[24] = "", t[24], text[64];
    int w, w2, len;
    GxVar r;
    if (n.vt == GXV_NULL || start.vt == GXV_NULL || stop.vt == GXV_NULL || interval.vt == GXV_NULL)
        return gx_vnull();
    v = gx_v2ll(n);
    a = gx_v2ll(start);
    b = gx_v2ll(stop);
    k = gx_v2ll(interval);
    if (a < 0 || b <= a || k < 1)
        gx_err(5);
    w = snprintf(t, sizeof(t), "%lld", (long long)b + 1);
    w2 = snprintf(t, sizeof(t), "%lld", (long long)a - 1);
    if (w2 > w)
        w = w2;
    if (v < a)
        snprintf(ht, sizeof(ht), "%lld", (long long)a - 1);
    else if (v > b)
        snprintf(lt, sizeof(lt), "%lld", (long long)b + 1);
    else
    {
        lo = (v - a) / k * k + a;
        hi = lo + k - 1 < b ? lo + k - 1 : b;
        snprintf(lt, sizeof(lt), "%lld", (long long)lo);
        snprintf(ht, sizeof(ht), "%lld", (long long)hi);
    }
    len = snprintf(text, sizeof(text), "%*s:%*s", w, lt, w, ht);
    memset(&r, 0, sizeof(r));
    r.vt = GXV_STRING;
    r.u.s = gx_snew(text, len);
    return r;
}

/*===========================================================================*/
/* Errors as values, calls by name, jumps by number                          */
/*===========================================================================*/

GxVar gx_cverr(int32_t number)
{
    if (number < 0 || number > 65535)
        gx_err(5);
    return gx_vfromi(number, GXV_ERROR);
}

/*---------------------------------------------------------------------------*/

/* An error value's number; a missing argument's is 448, as VB6 shows it */
int32_t gx_errcode(GxVar v)
{
    return gx_ismissing(v) ? 448 : (int32_t)v.u.i;
}

/*---------------------------------------------------------------------------*/

gxbool gx_iserror(GxVar v)
{
    return GX_B(v.vt == GXV_ERROR);
}

/*---------------------------------------------------------------------------*/

/* CallByName: vbMethod 1, vbGet 2, vbLet 4, vbSet 8 are gx_ocall's kinds */
GxVar gx_callbyname(GxVar o, GxStr name, int32_t kind, int32_t nargs, GxVar *args)
{
    if (kind != GX_METHOD && kind != GX_GET && kind != GX_LET && kind != GX_SET)
        gx_err(5);
    if (kind >= GX_LET && nargs == 0)
        gx_err(450);
    return gx_vcall(o, gx_cstr(name), kind, nargs, args);
}

/*---------------------------------------------------------------------------*/

/* On n GoTo: 0 to 255 */
int32_t gx_onindex(double n)
{
    double r = nearbyint(n);
    if (!(r >= 0 && r <= 255))
        gx_err(5);
    return (int32_t)r;
}

/*===========================================================================*/
/* The system's clock                                                        */
/*===========================================================================*/

/* Date = d keeps the time, Time = t the date; error 70 when the system does not let the program */
static void i_setclock(double d)
{
#if defined(_WIN32)
    SYSTEMTIME st;
    memset(&st, 0, sizeof(st));
    st.wYear = (WORD)gx_year(d);
    st.wMonth = (WORD)gx_month(d);
    st.wDay = (WORD)gx_day(d);
    st.wHour = (WORD)gx_hour(d);
    st.wMinute = (WORD)gx_minute(d);
    st.wSecond = (WORD)gx_second(d);
    if (!SetLocalTime(&st))
        gx_err(70);
#elif defined(__EMSCRIPTEN__)
    (void)d;
    gx_err(70);
#else
    struct tm tm;
    struct timeval tv;
    memset(&tm, 0, sizeof(tm));
    tm.tm_year = gx_year(d) - 1900;
    tm.tm_mon = gx_month(d) - 1;
    tm.tm_mday = gx_day(d);
    tm.tm_hour = gx_hour(d);
    tm.tm_min = gx_minute(d);
    tm.tm_sec = gx_second(d);
    tm.tm_isdst = -1;
    tv.tv_sec = mktime(&tm);
    tv.tv_usec = 0;
    if (tv.tv_sec == (time_t)-1 || settimeofday(&tv, NULL) != 0)
        gx_err(70);
#endif
}

/*---------------------------------------------------------------------------*/

void gx_setdate(double d)
{
    double now = gx_now();
    if (gx_year(d) < 1980 || gx_year(d) > 2099)
        gx_err(5);
    i_setclock(floor(d) + (now - floor(now)));
}

/*---------------------------------------------------------------------------*/

void gx_settime(double t)
{
    i_setclock(floor(gx_now()) + fabs(t - trunc(t)));
}

/*===========================================================================*/
/* SendKeys and AppActivate                                                  */
/*===========================================================================*/

void (*gx_sendkey_fn)(int32_t vk, uint32_t ch, int32_t shift);
int (*gx_appactivate_fn)(const char *title);

static const struct
{
    const char *name;
    int vk;
} i_KEYS[] = {{"BACKSPACE", 8}, {"BS", 8}, {"BKSP", 8}, {"BREAK", 3}, {"CAPSLOCK", 20}, {"DELETE", 46}, {"DEL", 46}, {"DOWN", 40},
              {"END", 35}, {"ENTER", 13}, {"ESC", 27}, {"HELP", 47}, {"HOME", 36}, {"INSERT", 45}, {"INS", 45}, {"LEFT", 37},
              {"NUMLOCK", 144}, {"PGDN", 34}, {"PGUP", 33}, {"PRTSC", 44}, {"RIGHT", 39}, {"SCROLLLOCK", 145}, {"TAB", 9}, {"UP", 38},
              {NULL, 0}};

/* One key: vk (vbKey...) or a character; shift: vbShiftMask 1, vbCtrlMask 2, vbAltMask 4 */
static void i_key(int32_t vk, uint32_t ch, int32_t shift)
{
#if defined(_WIN32)
    /* to the window with the keys, any program's; (a test's script types into the program's own: gx_sendkey_fn) */
    static const WORD MODS[3] = {VK_SHIFT, VK_CONTROL, VK_MENU};
    INPUT in[8];
    int n = 0, i;
    if (gx_sendkey_fn != NULL && (getenv("AESW_INJECT") != NULL || getenv("GXRT_GUI_HIDDEN") != NULL))
    {
        gx_sendkey_fn(vk, ch, shift);
        return;
    }
    memset(in, 0, sizeof(in));
    if (vk == 0)
    {
        SHORT k = ch < 0x10000 ? VkKeyScanW((WCHAR)ch) : -1;
        if (k != -1)
        {
            vk = k & 0xFF;
            shift |= (k >> 8) & 7;
        }
    }
    for (i = 0; i < 3; ++i)
    {
        if (shift & (1 << i))
            in[n++].ki.wVk = MODS[i];
    }
    in[n].ki.wVk = (WORD)vk;
    in[n].ki.wScan = (WORD)(vk != 0 ? 0 : ch);
    in[n].ki.dwFlags = (vk != 0 ? 0 : KEYEVENTF_UNICODE) | (vk >= 33 && vk <= 46 ? KEYEVENTF_EXTENDEDKEY : 0);
    in[n + 1] = in[n];
    in[n + 1].ki.dwFlags |= KEYEVENTF_KEYUP;
    n += 2;
    for (i = 2; i >= 0; --i)
    {
        if (shift & (1 << i))
        {
            in[n].ki.wVk = MODS[i];
            in[n++].ki.dwFlags = KEYEVENTF_KEYUP;
        }
    }
    for (i = 0; i < n; ++i)
        in[i].type = INPUT_KEYBOARD;
    SendInput((UINT)n, in, sizeof(INPUT));
#else
    /* the program's own forms: another program's windows are not to be typed into */
    if (gx_sendkey_fn == NULL)
        gx_err(70);
    gx_sendkey_fn(vk, ch, shift);
#endif
}

/*---------------------------------------------------------------------------*/

/* SendKeys "+{TAB}%(FA)~": + Shift, ^ Ctrl, % Alt of the next key or (keys); {NAME}, {NAME 3}, {+}; ~ Enter. do_it 0:
 * only read, so that a mistake types nothing */
static void i_sendkeys(GxStr keys, int do_it)
{
    const char *s = gx_cstr(keys);
    int32_t i = 0, len = keys != NULL ? keys->len : 0, shift = 0, held = 0, depth = 0, was[16];
    while (i < len)
    {
        uint32_t cp;
        int n = i_decode(s + i, &cp);
        i += n;
        if (cp == '+' || cp == '^' || cp == '%')
        {
            shift |= cp == '+' ? 1 : (cp == '^' ? 2 : 4);
            continue;
        }
        if (cp == '(')
        {
            if (depth == 16)
                gx_err(5);
            was[depth++] = held;
            held |= shift;
            shift = 0;
            continue;
        }
        if (cp == ')')
        {
            if (depth == 0)
                gx_err(5);
            held = was[--depth];
            shift = 0;
            continue;
        }
        if (cp == '}')
            gx_err(5);
        if (cp == '{')
        {
            char name[24];
            int32_t from = i, end, k = 0, vk = 0, times = 1;
            uint32_t ch = 0;
            /* its first character can be '}' itself */
            if (i < len)
                i += i_decode(s + i, &ch);
            for (end = i; end < len && s[end] != '}' && s[end] != ' '; ++end)
                ;
            for (k = 0; from + k < end && k < 23; ++k)
                name[k] = s[from + k];
            name[k] = '\0';
            if (end > i || i - from > 1)
            {
                /* a name (a character alone is itself) */
                if (end > i)
                    ch = 0;
            }
            if (ch == 0)
            {
                for (k = 0; i_KEYS[k].name != NULL && !gx_ieq(i_KEYS[k].name, name); ++k)
                    ;
                vk = i_KEYS[k].vk;
                if (vk == 0 && (name[0] | 0x20) == 'f' && atoi(name + 1) >= 1 && atoi(name + 1) <= 16)
                    vk = 111 + atoi(name + 1);
                if (vk == 0)
                    gx_err(5);
            }
            i = end;
            if (i < len && s[i] == ' ')
            {
                times = atoi(s + i);
                while (i < len && s[i] != '}')
                    ++i;
                if (times < 0)
                    gx_err(5);
            }
            if (i >= len)
                gx_err(5);
            ++i;
            for (k = 0; do_it && k < times; ++k)
                i_key(vk, ch, held | shift);
            shift = 0;
            continue;
        }
        if (do_it)
        {
            if (cp == '~')
                i_key(13, 0, held | shift);
            else
                i_key(0, cp, held | shift);
        }
        shift = 0;
    }
    if (depth != 0)
        gx_err(5);
}

/*---------------------------------------------------------------------------*/

void gx_sendkeys(GxStr keys, int32_t wait)
{
    i_sendkeys(keys, 0);
    i_sendkeys(keys, 1);
    if (wait)
        gx_doevents();
}

/*---------------------------------------------------------------------------*/

#if defined(_WIN32)
typedef struct _find_t i_Find;
struct _find_t
{
    const wchar_t *title;
    DWORD pid;
    HWND exact, starts;
};

static BOOL CALLBACK i_find_window(HWND h, LPARAM p)
{
    i_Find *f = (i_Find *)p;
    wchar_t t[512];
    if (!IsWindowVisible(h))
        return TRUE;
    if (f->pid != 0)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        if (pid == f->pid && GetWindow(h, GW_OWNER) == NULL)
            f->exact = h;
    }
    else if (GetWindowTextW(h, t, 512) > 0)
    {
        if (_wcsicmp(t, f->title) == 0)
            f->exact = h;
        else if (f->starts == NULL && _wcsnicmp(t, f->title, wcslen(f->title)) == 0)
            f->starts = h;
    }
    return f->exact == NULL;
}
#endif

/* AppActivate title, or what Shell gave: the window with that title, or one that starts with it; off Windows the
 * program's own forms */
void gx_appactivate(GxVar which)
{
#if defined(_WIN32)
    i_Find f;
    wchar_t *title = NULL;
    HWND h;
    memset(&f, 0, sizeof(f));
    if (which.vt == GXV_STRING)
    {
        if (which.u.s == NULL)
            gx_err(5);
        title = i_wide(gx_cstr(which.u.s));
        f.title = title;
    }
    else
    {
        f.pid = (DWORD)gx_v2ll(which);
        if (f.pid == 0)
            gx_err(5);
    }
    EnumWindows(i_find_window, (LPARAM)&f);
    free(title);
    h = f.exact != NULL ? f.exact : f.starts;
    if (h == NULL)
        gx_err(5);
    if (IsIconic(h))
        ShowWindow(h, SW_RESTORE);
    SetForegroundWindow(h);
#else
    GxStr s = gx_v2s(which);
    int ok = s != NULL && gx_appactivate_fn != NULL && gx_appactivate_fn(gx_cstr(s));
    gx_sfree(&s);
    if (!ok)
        gx_err(5);
#endif
}

/*===========================================================================*/
/* The program's resources                                                   */
/*===========================================================================*/

/* res\ID.EXT beside the program: VB6's .res, a folder of files here; its path, NULL when it is not there */
static GxStr i_resource(GxVar id, const char *const *exts)
{
    GxStr dir = gx_app_path(), name = gx_v2s(id), r = NULL;
    char path[4096];
    int n = dir != NULL ? (int)strlen(gx_cstr(dir)) : 0;
    if (n > 0 && (gx_cstr(dir)[n - 1] == '/' || gx_cstr(dir)[n - 1] == '\\'))
        --n;                                /* (a drive's root, a page's "/") */
    for (; r == NULL && *exts != NULL; ++exts)
    {
        FILE *f;
        snprintf(path, sizeof(path), "%.*s/res/%s%s%s", n, gx_cstr(dir), gx_cstr(name), **exts != '\0' ? "." : "", *exts);
#if defined(_WIN32)
        {
            wchar_t *w = i_wide(path);
            f = _wfopen(w, L"rb");
            free(w);
        }
#else
        {
            struct stat st;                 /* (a folder opens too) */
            f = stat(path, &st) == 0 && S_ISREG(st.st_mode) ? fopen(path, "rb") : NULL;
        }
#endif
        if (f != NULL)
        {
            fclose(f);
            r = gx_snew(path, (int32_t)strlen(path));
        }
    }
    gx_sfree(&dir);
    if (r == NULL)
    {
        snprintf(path, sizeof(path), "Resource with identifier '%.200s' not found", gx_cstr(name));
        gx_sfree(&name);
        gx_errtext(326, path);
    }
    gx_sfree(&name);
    return r;
}

/*---------------------------------------------------------------------------*/

/* format: vbResBitmap 0, vbResIcon 1, vbResCursor 2 */
GxObj *gx_loadrespicture(GxVar id, int32_t format)
{
    static const char *const PICTURES[] = {"bmp", "png", "jpg", "gif", "BMP", "PNG", "JPG", "GIF", NULL};
    static GxStr path = NULL; /* (an error's: freed the next time) */
    GxObj *o;
    if (format < 0 || format > 2)
        gx_err(5);
    gx_sfree(&path);
    path = i_resource(id, PICTURES);
    o = gx_loadpicture(path);
    gx_sfree(&path);
    return o;
}

/*---------------------------------------------------------------------------*/

/* A Byte array: res\ID.FORMAT, or res\ID */
GxVar gx_loadresdata(GxVar id, GxVar format)
{
    GxStr ext = gx_v2s(format), path;
    const char *exts[3];
    static char word[64];
    FILE *f;
    long n;
    GxVar v;
    snprintf(word, sizeof(word), "%s", gx_cstr(ext));
    gx_sfree(&ext);
    exts[0] = word;
    exts[1] = "";
    exts[2] = NULL;
    path = i_resource(id, exts);
#if defined(_WIN32)
    {
        wchar_t *w = i_wide(gx_cstr(path));
        f = _wfopen(w, L"rb");
        free(w);
    }
#else
    f = fopen(gx_cstr(path), "rb");
#endif
    gx_sfree(&path);
    if (f == NULL)
        gx_err(75);
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    memset(&v, 0, sizeof(v));
    v.vt = GXV_ARRAY | GXV_BYTE;
    v.u.a = i_anew(GXT_BYTE, 1, 0, (int32_t)n);
    if (n > 0 && fread(v.u.a->data, 1, (size_t)n, f) != (size_t)n)
        n = 0;
    fclose(f);
    return v;
}

/*===========================================================================*/
/* App's log                                                                 */
/*===========================================================================*/

static GxStr i_LOGPATH = NULL;
static int32_t i_LOGMODE = 0;

/* StartLogging path, mode: vbLogAuto 0, vbLogOff 1, vbLogToFile 2, vbLogToNT 3; + vbLogOverwrite 16, vbLogThreadID 32 */
void gx_app_startlogging(GxStr path, int32_t mode)
{
    if ((mode & ~0x33) != 0 || ((mode & 15) == 2 && path == NULL))
        gx_err(5);
    gx_sset(&i_LOGPATH, path);
    i_LOGMODE = mode;
    if ((mode & 16) && path != NULL)
    {
        GxStr p = gx_sref(path);
        FILE *f;
#if defined(_WIN32)
        wchar_t *w = i_wide(gx_cstr(p));
        f = _wfopen(w, L"wb");
        free(w);
#else
        f = fopen(gx_cstr(p), "wb");
#endif
        gx_sfree(&p);
        if (f == NULL)
            gx_err(75);
        fclose(f);
    }
}

/*---------------------------------------------------------------------------*/

GxStr gx_app_logpath(void)
{
    return gx_sref(i_LOGPATH);
}

/*---------------------------------------------------------------------------*/

int32_t gx_app_logmode(void)
{
    return i_LOGMODE;
}

/*---------------------------------------------------------------------------*/

void i_applog_end(void)
{
    gx_sfree(&i_LOGPATH);
}

/*---------------------------------------------------------------------------*/

/* LogEvent text, type: vbLogEventTypeError 1, Warning 2, Information 4 -- a line of the file, or the system's log
 * (Windows's events, syslog; the web's console, TOS's screen) */
void gx_app_logevent(GxStr text, int32_t type)
{
    static const char *const TYPES[] = {"Information", "Error", "Warning", "Information", "Information"};
    int32_t mode = i_LOGMODE & 15;
    if (type != 1 && type != 2 && type != 4)
        gx_err(5);
    if (mode == 1)
        return;
    if (mode == 2 || (mode == 0 && i_LOGPATH != NULL))
    {
        FILE *f;
#if defined(_WIN32)
        wchar_t *w = i_wide(gx_cstr(i_LOGPATH));
        f = _wfopen(w, L"ab");
        free(w);
#else
        f = fopen(gx_cstr(i_LOGPATH), "ab");
#endif
        if (f != NULL)
        {
            double now = gx_now();
            if (i_LOGMODE & 32)
                fprintf(f, "[T:%ld] ", (long)gx_app_threadid());
            fprintf(f, "%s %04d-%02d-%02d %02d:%02d:%02d - %s\r\n", TYPES[type], (int)gx_year(now), (int)gx_month(now), (int)gx_day(now),
                    (int)gx_hour(now), (int)gx_minute(now), (int)gx_second(now), gx_cstr(text));
            fclose(f);
        }
        return;
    }
#if defined(_WIN32)
    {
        GxStr title = gx_app_title();
        wchar_t *name = i_wide(gx_cstr(title)), *w = i_wide(gx_cstr(text));
        const wchar_t *lines[1];
        HANDLE h = RegisterEventSourceW(NULL, name);
        lines[0] = w;
        if (h != NULL)
        {
            ReportEventW(h, (WORD)type, 0, 1, NULL, 1, 0, lines, NULL);
            DeregisterEventSource(h);
        }
        free(name);
        free(w);
        gx_sfree(&title);
    }
#elif defined(__EMSCRIPTEN__) || defined(__MINT__)
    fprintf(stderr, "%s: %s\n", TYPES[type], gx_cstr(text));
#else
    syslog(type == 1 ? LOG_ERR : (type == 2 ? LOG_WARNING : LOG_INFO), "%s", gx_cstr(text));
#endif
}
