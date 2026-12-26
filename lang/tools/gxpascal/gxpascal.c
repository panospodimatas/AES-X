/*
 * AES-X
 * gxpascal: C from a gxPascal program and its units
 *
 *   gxpascal [-o <dir>] [-I <dir>]... [-F <dir>]... [-D name]... [-U name]... [-T target] [-M mode] <program.dpr>
 *
 * Units are found as <name>.pas (or .pp, .p) beside the file that uses them,
 * then in the -I folders, whatever the case of the name (the RTL is in rtl). -F folders hold
 * Turbo Pascal's world (Free Vision, Objects): a unit in Turbo Pascal's or Free Pascal's mode
 * looks there before the -I folders, a Delphi one after them. Writes <dir>/<Unit>.np.h
 * and .np.c for every unit and the program, and npmain.c (main()); files whose
 * text did not change are left alone. Build them with src on the include path,
 * the nprt and gxrt libraries,, -fwrapv (Pascal's integers wrap) and
 * -fno-strict-aliasing (its memory is reused under other types: @Buffer, absolute, a pointer's cast).
 * A unit with a form ({$R *.xfm}) also gets <Unit>.nf.c (the form's text and its
 * components). A program that uses Forms links AES-X's gx libraries too
 * (libgxpgui, libgxbasic, libgx) and AESXCL's.
 * -T gives a target's {$IFDEF} symbols, as AESBuilder names it: a system (windows, linux,
 * freebsd, netbsd, gemx) and a CPU (x64, x32 or x86, arm64, arm32 or arm, riscv64), as
 * linux-arm64; or web; x64, x86 and arm64 alone are Windows's.
 * Modes: delphi (the default), tp, purepascal, stpascal, personal, fpc.
 */

#include <gxpascal/gxpascal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#endif

/*---------------------------------------------------------------------------*/

static FILE *i_fopen(const char *pathname, const char *mode)
{
#if defined(_WIN32)
    wchar_t wpath[1024], wmode[8];
    if (MultiByteToWideChar(CP_UTF8, 0, pathname, -1, wpath, 1024) == 0 || MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 8) == 0)
        return NULL;
    return _wfopen(wpath, wmode);
#else
    return fopen(pathname, mode);
#endif
}

/*---------------------------------------------------------------------------*/

static char *i_read(const char *pathname, uint32_t *size)
{
    FILE *f = i_fopen(pathname, "rb");
    char *data;
    long n;
    if (f == NULL)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = malloc((size_t)n + 1);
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

static int i_save(const char *pathname, const char *text, uint32_t size)
{
    uint32_t osize = 0;
    char *old = i_read(pathname, &osize);
    FILE *f;
    int same = old != NULL && osize == size && memcmp(old, text, size) == 0;
    free(old);
    if (same)
        return 1;
    f = i_fopen(pathname, "wb");
    if (f == NULL || fwrite(text, 1, size, f) != size)
    {
        if (f != NULL)
            fclose(f);
        fprintf(stderr, "gxpascal: cannot write '%s'\n", pathname);
        return 0;
    }
    fclose(f);
    return 1;
}

static int i_usage(void)
{
    fprintf(stderr, "usage: gxpascal [-o <dir>] [-I <dir>]... [-F <dir>]... [-D name]... [-U name]... [-T target] [-M delphi|tp|purepascal|stpascal|personal|fpc] <program>\n");
    return 2;
}

/*---------------------------------------------------------------------------*/

int main(int argc, char **argv)
{
    const char *dir = ".";
    const char *file = NULL;
    NPascal *np;
    int i, ret = 0;
    uint32_t n, size = 0;
    char *text;

    np = npascal_create();
    for (i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
            dir = argv[++i];
        else if (strcmp(argv[i], "-I") == 0 && i + 1 < argc)
            npascal_search(np, argv[++i]);
        else if (strcmp(argv[i], "-F") == 0 && i + 1 < argc)
            npascal_search_tp(np, argv[++i]);
        else if (strcmp(argv[i], "-T") == 0 && i + 1 < argc)
        {
            if (!npascal_target(np, argv[++i]))
            {
                npascal_destroy(&np);
                return i_usage();
            }
        }
        else if (strcmp(argv[i], "-D") == 0 && i + 1 < argc)
            npascal_define(np, argv[++i]);
        else if (strcmp(argv[i], "-U") == 0 && i + 1 < argc)
            npascal_undefine(np, argv[++i]);
        else if (strcmp(argv[i], "-M") == 0 && i + 1 < argc)
        {
            if (!npascal_mode(np, argv[++i]))
            {
                npascal_destroy(&np);
                return i_usage();
            }
        }
        else if (argv[i][0] == '-' || file != NULL)
        {
            npascal_destroy(&np);
            return i_usage();
        }
        else
            file = argv[i];
    }
    if (file == NULL)
    {
        npascal_destroy(&np);
        return i_usage();
    }
    text = i_read(file, &size);
    if (text == NULL)
    {
        fprintf(stderr, "gxpascal: cannot read '%s'\n", file);
        npascal_destroy(&np);
        return 1;
    }
    npascal_source(np, file, text, size);
    free(text);

    if (npascal_compile(np) != 0)
        ret = 1;
    for (n = 0; n < npascal_nmessages(np); ++n)
        fprintf(stderr, "%s\n", npascal_message(np, n));

    for (n = 0; ret == 0 && n < npascal_noutputs(np); ++n)
    {
        const char *out = npascal_output(np, n, &size);
        size_t len = strlen(dir) + strlen(npascal_output_name(np, n)) + 2;
        char *path = malloc(len);
        snprintf(path, len, "%s/%s", dir, npascal_output_name(np, n));
        if (!i_save(path, out, size))
            ret = 1;
        free(path);
    }

    npascal_destroy(&np);
    return ret;
}
