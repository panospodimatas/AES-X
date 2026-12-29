/*
 * AES-X
 * gxbasic: C from the modules of a gxBasic program
 *
 *   gxbasic [-o <dir>] [-T target] [-D name[=value]]... <module.bas>...
 *
 * Writes <dir>/<Module>.c for every module, gxprog.h and gxprog_main.c (main(),
 * which calls Sub Main), and leaves files untouched when nothing changed.
 * Build them with src on the include path and the gxrt library. A form is
 * name.frm (its code; a user control's name.ctl) with name.xfm beside it (the form, AESBuilder's and
 * AESXCL's); a program with forms links gx's run time and AESXCL too.
 * -T gives a target's #If constants (A11), as AESBuilder names it: linux-arm64,
 * freebsd-x64, gemx-x64, web ... (Win32 False there, Linux, Unix ... True).
 */

#include <gxbasic/gxbasic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#endif

/*---------------------------------------------------------------------------*/

/* UTF-8 names on Windows too */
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
        fprintf(stderr, "gxbasic: cannot write '%s'\n", pathname);
        return 0;
    }
    fclose(f);
    printf("gxbasic: %s\n", pathname);
    return 1;
}

/*---------------------------------------------------------------------------*/

static int i_usage(void)
{
    fprintf(stderr, "usage: gxbasic [-o <dir>] [-T target] [-D name[=value]]... <module.bas>...\n");
    return 2;
}

/*---------------------------------------------------------------------------*/

int main(int argc, char **argv)
{
    const char *dir = ".";
    NBasic *nb;
    int i, nfiles = 0, ret = 0;
    uint32_t n;

    nb = nbasic_create();
    for (i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
        {
            dir = argv[++i];
        }
        else if (strcmp(argv[i], "-D") == 0 && i + 1 < argc)
        {
            /* A #If constant: -D Win64, -D Debug=0 */
            char name[256];
            const char *eq = strchr(argv[++i], '=');
            size_t n = eq != NULL ? (size_t)(eq - argv[i]) : strlen(argv[i]);
            if (n == 0 || n >= sizeof(name))
            {
                nbasic_destroy(&nb);
                return i_usage();
            }
            memcpy(name, argv[i], n);
            name[n] = '\0';
            nbasic_define(nb, name, eq != NULL ? strtoll(eq + 1, NULL, 0) : -1);
        }
        else if (strcmp(argv[i], "-T") == 0 && i + 1 < argc)
        {
            /* A target's constants (A11): -T linux-arm64 */
            if (!nbasic_target(nb, argv[++i]))
            {
                fprintf(stderr, "gxbasic: no target '%s'\n", argv[i]);
                nbasic_destroy(&nb);
                return 2;
            }
        }
        else if (argv[i][0] == '-')
        {
            nbasic_destroy(&nb);
            return i_usage();
        }
        else
        {
            uint32_t size = 0;
            char *text = i_read(argv[i], &size);
            if (text == NULL)
            {
                fprintf(stderr, "gxbasic: cannot read '%s'\n", argv[i]);
                nbasic_destroy(&nb);
                return 1;
            }
            nbasic_source(nb, argv[i], text, size);
            free(text);
            nfiles++;
            /* A form's code, a user control's: its form is the .xfm beside it */
            if (strlen(argv[i]) > 4 && (strcmp(argv[i] + strlen(argv[i]) - 4, ".frm") == 0 || strcmp(argv[i] + strlen(argv[i]) - 4, ".FRM") == 0 ||
                                        strcmp(argv[i] + strlen(argv[i]) - 4, ".ctl") == 0 || strcmp(argv[i] + strlen(argv[i]) - 4, ".CTL") == 0))
            {
                size_t n = strlen(argv[i]);
                char *nf = malloc(n + 1);
                memcpy(nf, argv[i], n - 4);
                strcpy(nf + n - 4, ".xfm");
                text = i_read(nf, &size);
                if (text != NULL)
                {
                    nbasic_form(nb, nf, text, size);
                    free(text);
                }
                free(nf);
            }
        }
    }
    if (nfiles == 0)
    {
        nbasic_destroy(&nb);
        return i_usage();
    }

    if (nbasic_compile(nb) != 0)
        ret = 1;
    for (n = 0; n < nbasic_nmessages(nb); ++n)
        fprintf(stderr, "%s\n", nbasic_message(nb, n));

    for (n = 0; ret == 0 && n < nbasic_noutputs(nb); ++n)
    {
        uint32_t size = 0;
        const char *text = nbasic_output(nb, n, &size);
        size_t len = strlen(dir) + strlen(nbasic_output_name(nb, n)) + 2;
        char *path = malloc(len);
        snprintf(path, len, "%s/%s", dir, nbasic_output_name(nb, n));
        if (!i_save(path, text, size))
            ret = 1;
        free(path);
    }

    nbasic_destroy(&nb);
    return ret;
}
