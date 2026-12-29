/*
 * AES-X
 * vbimport: a VB6 project as a gxBasic project
 *
 *   vbimport [-o <dir>] <project.vbp>
 *   vbimport [-o <dir>] <form.frm | module.bas | class.cls | control.ctl>...
 *
 * Writes into <dir> (default: a folder gxbasic beside the first file) each
 * form's code and layout (name.frm, name.nform), the modules and classes in
 * UTF-8, and for a .vbp the project (<Name>.nproj). What does not come across
 * (menus, timers, ActiveX controls, control arrays ...) is told as "note:"
 * lines. VB6's files are read in the ANSI code page of this Windows.
 */

#include <gxbasic/vb6import.h>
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
/* The ANSI code page of this Windows, as VB6 wrote its files */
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
    fprintf(stderr, "usage: vbimport [-o <dir>] <project.vbp>\n       vbimport [-o <dir>] <form.frm | module.bas | class.cls | control.ctl>...\n");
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

static int i_add(VBImport *im, const char *path)
{
    uint32_t size = 0;
    char *text = i_read(path, &size);
    if (text == NULL)
    {
        printf("note: %s: cannot read\n", path);
        return 0;
    }
    vbimport_source(im, path, text, size);
    free(text);
    return 1;
}

/*---------------------------------------------------------------------------*/

int main(int argc, char *argv[])
{
    const char *out = NULL;
    char dir[1024], folder[1024];
    VBImport *im = NULL;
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
    im = vbimport_create(i_decode);
#else
    im = vbimport_create(NULL);
#endif
    i_folder(argv[i], folder, sizeof(folder));
    if (strlen(argv[i]) > 4 && (strcmp(argv[i] + strlen(argv[i]) - 4, ".vbp") == 0 || strcmp(argv[i] + strlen(argv[i]) - 4, ".VBP") == 0))
    {
        uint32_t size = 0;
        char *text = i_read(argv[i], &size);
        if (text == NULL)
        {
            fprintf(stderr, "vbimport: cannot read '%s'\n", argv[i]);
            vbimport_destroy(&im);
            return 1;
        }
        vbimport_project(im, text, size);
        free(text);
        /* Its files, from its folder */
        for (k = 0; k < vbimport_nfiles(im); ++k)
        {
            char path[2048];
            snprintf(path, sizeof(path), "%s%s", folder, vbimport_file_name(im, k));
            i_add(im, path);
        }
    }
    else
    {
        for (; i < argc; ++i)
            i_add(im, argv[i]);
    }

    vbimport_run(im);
    if (out != NULL)
        snprintf(dir, sizeof(dir), "%s", out);
    else
        snprintf(dir, sizeof(dir), "%sgxbasic", folder);
#if defined(_WIN32)
    {
        wchar_t wdir[1024];
        if (MultiByteToWideChar(CP_UTF8, 0, dir, -1, wdir, 1024) > 0)
            CreateDirectoryW(wdir, NULL);
    }
#endif
    for (k = 0; k < vbimport_noutputs(im); ++k)
    {
        uint32_t size = 0;
        const char *text = vbimport_output(im, k, &size);
        char path[2048];
        FILE *f;
        snprintf(path, sizeof(path), "%s/%s", dir, vbimport_output_name(im, k));
        f = i_fopen(path, "wb");
        if (f == NULL || fwrite(text, 1, size, f) != size)
        {
            fprintf(stderr, "vbimport: cannot write '%s'\n", path);
            failed = 1;
        }
        if (f != NULL)
            fclose(f);
        if (f != NULL && !failed)
            printf("vbimport: %s\n", path);
    }
    for (k = 0; k < vbimport_nnotes(im); ++k)
        printf("note: %s\n", vbimport_note(im, k));
    vbimport_destroy(&im);
    return failed;
}
