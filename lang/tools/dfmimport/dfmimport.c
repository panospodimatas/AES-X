/*
 * AES Everywhere
 * dfmimport: a Delphi project as a gxPascal project
 *
 *   dfmimport [-o <dir>] <project.dpr>
 *   dfmimport [-o <dir>] <unit.pas | form.dfm>...
 *
 * Writes into <dir> (default: a folder gxpascal beside the first file) each
 * unit (name.pas) and its form's layout (name.nform), and for a .dpr the
 * program (<Name>.dpr) and the project (<Name>.nproj). What does not come
 * across (pictures, events gxPascal has no counterpart of, Windows-only
 * units ...) is told as "note:" lines. Files written in an ANSI code page
 * (Delphi 2007 and before) are read in this Windows' one.
 */

#include <gxpascal/dfmimport.h>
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

#if defined(_WIN32)
/* The ANSI code page of this Windows, as Delphi 2007 and before wrote their files */
static char *i_decode(const char *bytes, uint32_t size)
{
    int wn = MultiByteToWideChar(CP_ACP, 0, bytes, (int)size, NULL, 0);
    wchar_t *w = malloc(sizeof(wchar_t) * (size_t)(wn + 1));
    int un;
    char *u;
    MultiByteToWideChar(CP_ACP, 0, bytes, (int)size, w, wn);
    un = WideCharToMultiByte(CP_UTF8, 0, w, wn, NULL, 0, NULL, NULL);
    u = malloc((size_t)un + 1);
    WideCharToMultiByte(CP_UTF8, 0, w, wn, u, un, NULL, NULL);
    u[un] = '\0';
    free(w);
    return u;
}
#endif

/*---------------------------------------------------------------------------*/

static int i_usage(void)
{
    fprintf(stderr, "usage: dfmimport [-o <dir>] <project.dpr>\n       dfmimport [-o <dir>] <unit.pas | form.dfm>...\n");
    return 2;
}

/*---------------------------------------------------------------------------*/

/* The folder of path, with its '\' or '/' ("" for none) */
static void i_folder(const char *path, char *dir, size_t size)
{
    const char *a = strrchr(path, '\\'), *b = strrchr(path, '/');
    const char *s = a > b ? a : b;
    snprintf(dir, size, "%.*s", s != NULL ? (int)(s - path + 1) : 0, path);
}

/*---------------------------------------------------------------------------*/

/* A file into the importer (one the .dpr names and is not there, the importer tells) */
static void i_add(DfmImport *im, const char *path, int quiet)
{
    uint32_t size = 0;
    char *data = i_read(path, &size);
    if (data == NULL)
    {
        if (!quiet)
            printf("note: %s: cannot read\n", path);
        return;
    }
    dfmimport_source(im, path, data, size);
    free(data);
}

/*---------------------------------------------------------------------------*/

static int i_is_dpr(const char *path)
{
    size_t n = strlen(path);
    return n > 4 && (strcmp(path + n - 4, ".dpr") == 0 || strcmp(path + n - 4, ".DPR") == 0);
}

/*---------------------------------------------------------------------------*/

int main(int argc, char *argv[])
{
    const char *out = NULL;
    char dir[1024], folder[1024];
    DfmImport *im = NULL;
    int i = 1, failed = 0;
    uint32_t k;
    if (argc >= 3 && strcmp(argv[1], "-o") == 0)
    {
        out = argv[2];
        i = 3;
    }
    if (i >= argc)
        return i_usage();

#if defined(_WIN32)
    im = dfmimport_create(i_decode);
#else
    im = dfmimport_create(NULL);
#endif
    i_folder(argv[i], folder, sizeof(folder));
    if (i_is_dpr(argv[i]))
    {
        uint32_t size = 0;
        char *text = i_read(argv[i], &size);
        if (text == NULL)
        {
            fprintf(stderr, "dfmimport: cannot read '%s'\n", argv[i]);
            dfmimport_destroy(&im);
            return 1;
        }
        dfmimport_project(im, text, size);
        free(text);
        /* Its units and forms, from its folder */
        for (k = 0; k < dfmimport_nfiles(im); ++k)
        {
            char path[2048];
            snprintf(path, sizeof(path), "%s%s", folder, dfmimport_file_name(im, k));
            i_add(im, path, 1);
        }
    }
    else
    {
        for (; i < argc; ++i)
            i_add(im, argv[i], 0);
    }

    dfmimport_run(im);
    if (out != NULL)
        snprintf(dir, sizeof(dir), "%s", out);
    else
        snprintf(dir, sizeof(dir), "%sgxpascal", folder);
#if defined(_WIN32)
    {
        wchar_t wdir[1024];
        if (MultiByteToWideChar(CP_UTF8, 0, dir, -1, wdir, 1024) > 0)
            CreateDirectoryW(wdir, NULL);
    }
#endif
    for (k = 0; k < dfmimport_noutputs(im); ++k)
    {
        uint32_t size = 0;
        const char *text = dfmimport_output(im, k, &size);
        char path[2048];
        FILE *f;
        snprintf(path, sizeof(path), "%s/%s", dir, dfmimport_output_name(im, k));
        f = i_fopen(path, "wb");
        if (f == NULL || fwrite(text, 1, size, f) != size)
        {
            fprintf(stderr, "dfmimport: cannot write '%s'\n", path);
            failed = 1;
        }
        if (f != NULL)
            fclose(f);
        if (f != NULL && !failed)
            printf("dfmimport: %s\n", path);
    }
    for (k = 0; k < dfmimport_nnotes(im); ++k)
        printf("note: %s\n", dfmimport_note(im, k));
    dfmimport_destroy(&im);
    return failed;
}
