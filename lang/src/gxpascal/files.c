/*
 * AES-X
 * gxPascal: finding units on the disk, and a target's {$IFDEF} symbols
 *
 * Without a loader of its own (npascal_loader), the compiler looks for a unit
 * as <name>.pas (or .pp, .p) beside the file that uses it, then in the folders
 * of npascal_search(), whatever the case of the name; an include {$I name} as
 * name, name.inc, name.pas or name.i the same way. A loader that has some
 * sources of its own (the editor's) gives the rest to npascal_file().
 */

#include "np.inl"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dirent.h>
#endif

/*---------------------------------------------------------------------------*/

static FILE *i_fopen(const char *pathname)
{
#if defined(_WIN32)
    wchar_t wpath[1024];
    if (MultiByteToWideChar(CP_UTF8, 0, pathname, -1, wpath, 1024) == 0)
        return NULL;
    return _wfopen(wpath, L"rb");
#else
    return fopen(pathname, "rb");
#endif
}

/*---------------------------------------------------------------------------*/

static char *i_read(const char *pathname, uint32_t *size)
{
    FILE *f = i_fopen(pathname);
    char *data;
    long n;
    if (f == NULL)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = n >= 0 ? malloc((size_t)n + 1) : NULL;
    if (data == NULL || fread(data, 1, (size_t)n, f) != (size_t)n)
    {
        free(data);
        fclose(f);
        return NULL;
    }
    fclose(f);
    data[n] = '\0';
    *size = (uint32_t)n;
    return data;
}

/*---------------------------------------------------------------------------*/

#if !defined(_WIN32)
/* Windows' names do not care about case; elsewhere a unit's file is looked for in its folder */
static int i_ieq(const char *a, const char *b)
{
    while (*a && *b)
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}
#endif

/*---------------------------------------------------------------------------*/

/* dir/name, whatever the case of name on the disk: the text and the path, or NULL */
static char *i_find(const char *dir, const char *name, char **path, uint32_t *size)
{
    char buf[2048];
    char *text;
    snprintf(buf, sizeof(buf), "%s%s%s", dir, *dir ? "/" : "", name);
    text = i_read(buf, size);
#if !defined(_WIN32)
    if (text == NULL)
    {
        DIR *d = opendir(*dir ? dir : ".");
        struct dirent *de;
        if (d != NULL)
        {
            while ((de = readdir(d)) != NULL)
            {
                if (i_ieq(de->d_name, name))
                {
                    snprintf(buf, sizeof(buf), "%s%s%s", dir, *dir ? "/" : "", de->d_name);
                    text = i_read(buf, size);
                    break;
                }
            }
            closedir(d);
        }
    }
#endif
    if (text != NULL)
    {
        *path = malloc(strlen(buf) + 1);
        strcpy(*path, buf);
    }
    return text;
}

/*---------------------------------------------------------------------------*/

static void i_dirname(const char *path, char *dir, size_t n)
{
    const char *s = path + strlen(path);
    while (s > path && s[-1] != '/' && s[-1] != '\\')
        s--;
    if ((size_t)(s - path) >= n)
        s = path + n - 1;
    memcpy(dir, path, (size_t)(s - path));
    dir[s - path] = '\0';
    if (s > path)
        dir[s - path - 1] = '\0';
}

/*---------------------------------------------------------------------------*/

void npascal_search(NPascal *np, const char *dir)
{
    vec_push(np, &np->dirs, ar_strdup(np, dir));
}

/*---------------------------------------------------------------------------*/

void npascal_search_tp(NPascal *np, const char *dir)
{
    vec_push(np, &np->tpdirs, ar_strdup(np, dir));
}

/*---------------------------------------------------------------------------*/

void npascal_search_root(NPascal *np, const char *root)
{
    /* Turbo Pascal's world; on GemX and TOS (A12) Atari's GEM Pascal before it: Free Pascal's Gem, Tos, AES and VDI
       units, then ObjectGEM's (its Objects the one there) */
    static const char *const tp[] = {"gxpascal/fpc/objects", "gxpascal/fpc/fv"};
    static const char *const gem[] = {"gxpascal/fpc/tosunits", "gxpascal/objectgem"};
    char d[1024];
    int i;
    snprintf(d, sizeof(d), "%s/gxpascal/rtl", root);
    npascal_search(np, d);
    snprintf(d, sizeof(d), "%s/gxpascal/fpc/rtl-console", root);
    npascal_search(np, d);
    for (i = 0; i < np->defines.n; i++)
    {
        if (np_eq(np->defines.p[i], "GEMX") || np_eq(np->defines.p[i], "TOS"))
        {
            int g;
            for (g = 0; g < 2; g++)
            {
                snprintf(d, sizeof(d), "%s/%s", root, gem[g]);
                npascal_search_tp(np, d);
            }
            break;
        }
    }
    for (i = 0; i < 2; i++)
    {
        snprintf(d, sizeof(d), "%s/%s", root, tp[i]);
        npascal_search_tp(np, d);
    }
}

/*---------------------------------------------------------------------------*/

/* Whether dir is one of npascal_search_tp()'s folders (a unit beside a Free Vision unit is one too) */
static int i_is_tpdir(const NPascal *np, const char *dir)
{
    int i;
    for (i = 0; i < np->tpdirs.n; i++)
    {
        const char *a = np->tpdirs.p[i], *b = dir;
        while (*a != '\0' && *b != '\0')
        {
            char x = *a == '\\' ? '/' : (char)tolower((unsigned char)*a), y = *b == '\\' ? '/' : (char)tolower((unsigned char)*b);
            if (x != y)
                break;
            a++;
            b++;
        }
        while (*a == '/' || *a == '\\')
            a++;
        while (*b == '/' || *b == '\\')
            b++;
        if (*a == '\0' && *b == '\0')
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

const char *np_unit_base(const char *name)
{
    /* the scopes of Delphi's own units, the longer first */
    static const char *const SCOPES[] = {"Vcl.Samples.", "VclTee.", "Vcl.Imaging.", "Vcl.", "System.Win.", "System.", "Winapi.", "Data.", "Datasnap.",
                                         "Xml.", "Web.", "Samples.", NULL};
    int i;
    for (i = 0; SCOPES[i] != NULL; i++)
    {
        const char *a = SCOPES[i], *b = name;
        while (*a != '\0' && tolower((unsigned char)*a) == tolower((unsigned char)*b))
            a++, b++;
        if (*a == '\0' && *b != '\0')
            return b;
    }
    return name;
}

/*---------------------------------------------------------------------------*/

char *npascal_file(NPascal *np, const char *name, int include, const char *from, char **pathname, uint32_t *size)
{
    static const char *const uext[] = {".pas", ".pp", ".p", NULL};
    static const char *const iext[] = {"", ".inc", ".pas", ".i", NULL};
    const char *const *ext = include ? iext : uext;
    char fromdir[1024];
    int d, e, nd = np->dirs.n + np->tpdirs.n, tpfirst = MODE_OLD((Mode)np->usermode);
    i_dirname(from != NULL ? from : "", fromdir, sizeof(fromdir));
    for (d = -1; d < nd; d++)
    {
        /* beside the file, then Turbo Pascal's folders first for a unit of its world */
        const char *dir;
        if (d < 0)
            dir = fromdir;
        else if (tpfirst)
            dir = d < np->tpdirs.n ? (const char *)np->tpdirs.p[d] : (const char *)np->dirs.p[d - np->tpdirs.n];
        else
            dir = d < np->dirs.n ? (const char *)np->dirs.p[d] : (const char *)np->tpdirs.p[d - np->dirs.n];
        for (e = 0; ext[e] != NULL; e++)
        {
            char file[512];
            char *text;
            snprintf(file, sizeof(file), "%s%s", name, ext[e]);
            text = i_find(dir, file, pathname, size);
            if (text != NULL)
            {
                if (!include)
                    np->fromtp = d >= 0 ? (tpfirst ? d < np->tpdirs.n : d >= np->dirs.n) : i_is_tpdir(np, fromdir);
                return text;
            }
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

char *np_load_default(void *user, const char *name, int include, const char *from, char **pathname, uint32_t *size)
{
    return npascal_file(user, name, include, from, pathname, size);
}

/*---------------------------------------------------------------------------*/

/*
 * Delphi's and Free Pascal's symbols for a target as AESBuilder names it (A11: its targets\NAME.ini's): a system
 * and a CPU -- windows-, linux-, freebsd-, netbsd-, gemx- with x64, x32 (or x86), arm64, arm32 (or arm), riscv64, riscv32 --
 * or web; x64, x86 and arm64 alone are Windows's; (A12) tos-m68k, Atari TOS (Free Pascal's ATARI).  All little-endian,
 * ENDIAN_LITTLE and FPC_LITTLE_ENDIAN, but the 68000's: ENDIAN_BIG, FPC_BIG_ENDIAN.
 */
static void i_defines(NPascal *np, const char *s)
{
    while (*s != '\0')
    {
        char word[32];
        size_t n = 0;
        while (*s != ' ' && *s != '\0' && n < sizeof(word) - 1)
            word[n++] = *s++;
        word[n] = '\0';
        npascal_define(np, word);
        while (*s == ' ')
            s++;
    }
}

int npascal_target(NPascal *np, const char *target)
{
    static const struct
    {
        const char *name;
        const char *defs;
    } SYSTEMS[] = {
        {"windows", "WINDOWS MSWINDOWS WIN32"},
        {"linux", "LINUX UNIX POSIX"},
        {"freebsd", "FREEBSD BSD UNIX POSIX"},
        {"netbsd", "NETBSD BSD UNIX POSIX"},
        {"gemx", "GEMX LINUX UNIX POSIX"},
        {"tos", "ATARI TOS MINT"},
    }, CPUS[] = {
        {"x64", "CPUX64 CPUAMD64 CPUX86_64 CPU64 CPU64BITS"},
        {"x32", "CPUX86 CPUI386 CPU386 CPU32 CPU32BITS"},
        {"x86", "CPUX86 CPUI386 CPU386 CPU32 CPU32BITS"},
        {"arm64", "CPUARM64 CPUAARCH64 CPU64 CPU64BITS"},
        {"arm32", "CPUARM CPUARM32 CPU32 CPU32BITS"},
        {"arm", "CPUARM CPUARM32 CPU32 CPU32BITS"},
        {"riscv64", "CPURISCV64 CPURISCV CPU64 CPU64BITS"},
        {"riscv32", "CPURISCV32 CPURISCV CPU32 CPU32BITS"},
        {"m68k", "CPUM68K CPU68 CPU68K CPU32 CPU32BITS"},
    };
    const char *dash = strchr(target, '-'), *cpu = dash != NULL ? dash + 1 : target;
    size_t sys = dash != NULL ? (size_t)(dash - target) : 0;
    int i, j;
    if (strcmp(target, "web") == 0)
    {
        i_defines(np, "WEB WASM CPUWASM32 CPU32 CPU32BITS ENDIAN_LITTLE FPC_LITTLE_ENDIAN");
        return 1;
    }
    for (i = 0; i < (int)(sizeof(SYSTEMS) / sizeof(SYSTEMS[0])); i++)
    {
        if (dash != NULL ? strlen(SYSTEMS[i].name) != sys || strncmp(SYSTEMS[i].name, target, sys) != 0 : i != 0)
            continue;
        for (j = 0; j < (int)(sizeof(CPUS) / sizeof(CPUS[0])); j++)
        {
            if (strcmp(CPUS[j].name, cpu) != 0)
                continue;
            if (dash == NULL && strcmp(cpu, "x64") != 0 && strcmp(cpu, "x86") != 0 && strcmp(cpu, "arm64") != 0)
                return 0;               /* (alone: Windows's three) */
            i_defines(np, SYSTEMS[i].defs);
            if (i == 0 && strstr(CPUS[j].defs, "CPU64 ") != NULL)
                npascal_define(np, "WIN64");        /* (Windows 64-bit's) */
            i_defines(np, CPUS[j].defs);
            i_defines(np, strcmp(cpu, "m68k") == 0 ? "ENDIAN_BIG FPC_BIG_ENDIAN" : "ENDIAN_LITTLE FPC_LITTLE_ENDIAN");
            return 1;
        }
    }
    return 0;
}
