/*
 * AES-X
 * chimport: a C header as a gxPascal unit
 *
 *   chimport [-o <unit.pas>] [-u <Unit>] [-clang <clang.exe>] [-I <dir>]... [-D <name[=value]>]... <header.h>
 *
 * Clang reads the header (-I and -D as the library's build has them) and
 * writes its syntax tree, which chimport reads as it comes; the unit
 * (default: <header>.pas beside it, unit <header>) declares what the header
 * declares. What does not come across is told as "note:" lines, clang's
 * errors as "clang:" ones. Without -clang, the llvm-mingw of AESBuilder's
 * folder (llvm\bin beside chimport.exe), else the one on the PATH.
 */

#include <gxpascal/chimport.h>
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

static size_t i_pipe_read(void *ctx, char *buf, size_t size)
{
    return fread(buf, 1, size, (FILE *)ctx);
}

/*---------------------------------------------------------------------------*/

static int i_usage(void)
{
    fprintf(stderr, "usage: chimport [-o <unit.pas>] [-u <Unit>] [-clang <clang.exe>] [-I <dir>]... [-D <name[=value]>]... <header.h>\n");
    return 2;
}

/*---------------------------------------------------------------------------*/

/* "s" for a command line (cmd.exe's): in quotes */
static void i_arg(char *cmd, size_t size, const char *s)
{
    size_t n = strlen(cmd);
    snprintf(cmd + n, size - n, " \"%s\"", s);
}

/*---------------------------------------------------------------------------*/

int main(int argc, char *argv[])
{
    const char *out = NULL, *unit = NULL, *clang = NULL, *header = NULL;
    char cmd[8192] = "", full[1024], unitbuf[256], outbuf[1100], errpath[1024];
#if defined(_WIN32)
    char clangbuf[1100];
#endif
    CHImport *im;
    FILE *pipe;
    int i, failed = 0;
    uint32_t k, size = 0;
    char *text;

    for (i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
            out = argv[++i];
        else if (strcmp(argv[i], "-u") == 0 && i + 1 < argc)
            unit = argv[++i];
        else if (strcmp(argv[i], "-clang") == 0 && i + 1 < argc)
            clang = argv[++i];
        else if ((strcmp(argv[i], "-I") == 0 || strcmp(argv[i], "-D") == 0) && i + 1 < argc)
            ++i;
        else if (argv[i][0] == '-' && argv[i][1] != '\0')
            return i_usage();
        else
            header = argv[i];
    }
    if (header == NULL)
        return i_usage();

#if defined(_WIN32)
    {
        wchar_t wh[1024], wf[1024];
        MultiByteToWideChar(CP_UTF8, 0, header, -1, wh, 1024);
        if (_wfullpath(wf, wh, 1024) == NULL)
            wcscpy(wf, wh);
        WideCharToMultiByte(CP_UTF8, 0, wf, -1, full, sizeof(full), NULL, NULL);
    }
    if (clang == NULL)
    {
        /* AESBuilder's folder: llvm\bin beside this program */
        wchar_t wexe[1024];
        char exe[1024], *slash;
        GetModuleFileNameW(NULL, wexe, 1024);
        WideCharToMultiByte(CP_UTF8, 0, wexe, -1, exe, sizeof(exe), NULL, NULL);
        slash = strrchr(exe, '\\');
        if (slash != NULL)
            *slash = '\0';
        snprintf(clangbuf, sizeof(clangbuf), "%s\\llvm\\bin\\x86_64-w64-mingw32-clang.exe", exe);
        clang = GetFileAttributesA(clangbuf) != INVALID_FILE_ATTRIBUTES ? clangbuf : "x86_64-w64-mingw32-clang";
    }
    {
        char tmp[MAX_PATH];
        GetTempPathA(MAX_PATH, tmp);
        snprintf(errpath, sizeof(errpath), "%schimport-%lu.txt", tmp, (unsigned long)GetCurrentProcessId());
    }
#else
    snprintf(full, sizeof(full), "%s", header);
    if (clang == NULL)
        clang = "clang";
    snprintf(errpath, sizeof(errpath), "/tmp/chimport-%d.txt", 0);
#endif
    {
        /* the unit's name: the header's, a Pascal name */
        const char *b = full + strlen(full), *dot;
        char *c;
        while (b > full && b[-1] != '/' && b[-1] != '\\')
            b--;
        dot = strrchr(b, '.');
        snprintf(unitbuf, sizeof(unitbuf), "%.*s", dot != NULL ? (int)(dot - b) : (int)strlen(b), b);
        for (c = unitbuf; *c != '\0'; ++c)
        {
            if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '_'))
                *c = '_';
        }
        if (unit == NULL)
            unit = unitbuf;
        if (out == NULL)
        {
            snprintf(outbuf, sizeof(outbuf), "%.*s%s.pas", (int)(b - full), full, unit);
            out = outbuf;
        }
    }

    /* "clang" -x c -fsyntax-only -Xclang -ast-dump=json -I ... -D ... "header" 2>"err" */
#if defined(_WIN32)
    strcat(cmd, "\"");
#endif
    i_arg(cmd, sizeof(cmd), clang);
    strcat(cmd, " -x c -fsyntax-only -fno-color-diagnostics -Xclang -ast-dump=json");
    for (i = 1; i < argc; ++i)
    {
        if ((strcmp(argv[i], "-I") == 0 || strcmp(argv[i], "-D") == 0) && i + 1 < argc)
        {
            char a[1100];
            snprintf(a, sizeof(a), "%s%s", argv[i], argv[i + 1]);
            i_arg(cmd, sizeof(cmd), a);
            ++i;
        }
        else if (strcmp(argv[i], "-o") == 0 || strcmp(argv[i], "-u") == 0 || strcmp(argv[i], "-clang") == 0)
            ++i;
    }
    i_arg(cmd, sizeof(cmd), full);
    strcat(cmd, " 2>");
    i_arg(cmd, sizeof(cmd), errpath);
#if defined(_WIN32)
    strcat(cmd, "\"");
    {
        wchar_t wcmd[8192];
        MultiByteToWideChar(CP_UTF8, 0, cmd, -1, wcmd, 8192);
        pipe = _wpopen(wcmd, L"rb");
    }
#else
    pipe = popen(cmd, "r");
#endif
    if (pipe == NULL)
    {
        fprintf(stderr, "chimport: cannot run '%s'\n", clang);
        return 1;
    }
    im = chimport_create(full);
    chimport_ast(im, i_pipe_read, pipe);
#if defined(_WIN32)
    _pclose(pipe);
#else
    pclose(pipe);
#endif

    text = i_read(full, &size);
    if (text != NULL)
    {
        chimport_defines(im, text, size);
        free(text);
    }
    chimport_run(im, unit);
    {
        const char *u = chimport_unit(im, &size);
        FILE *f = i_fopen(out, "wb");
        if (f == NULL || fwrite(u, 1, size, f) != size)
        {
            fprintf(stderr, "chimport: cannot write '%s'\n", out);
            failed = 1;
        }
        if (f != NULL)
            fclose(f);
        if (!failed)
            printf("chimport: %s\n", out);
    }
    /* clang's errors, then the notes */
    text = i_read(errpath, &size);
    if (text != NULL)
    {
        char *line = strtok(text, "\r\n");
        while (line != NULL)
        {
            if (strstr(line, "error:") != NULL)
                printf("clang: %s\n", line);
            line = strtok(NULL, "\r\n");
        }
        free(text);
        remove(errpath);
    }
    for (k = 0; k < chimport_nnotes(im); ++k)
        printf("note: %s\n", chimport_note(im, k));
    chimport_destroy(&im);
    return failed;
}
