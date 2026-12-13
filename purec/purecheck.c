/*
 * purecheck.c - what in an Atari Pure C source needs a look before it builds and runs on AES-X
 * (AES-X's Pure C track; doc\sdk.md "Pure C programs")
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 *   purecheck file.c ...          (its own #include "..." files too, each once)
 *
 * One line a finding, "file:line: kind: what", then the line.  The exit code: 0 nothing found, 1 findings,
 * 2 a file not read.  The Pure C profile (aesxcl-purec) takes care of Pure C's ints in the AES's and VDI's
 * calls, cdecl and pascal, <tos.h>'s names; what it cannot take care of is what this finds:
 *   asm              inline assembly (asm, __asm__): 68000 code
 *   opcode-inline    Pure C's inline machine code, a declaration ended by its opcodes ("f(void) 0x4E41;")
 *   low-memory       the ST's system variables by their address ($4BA _hz_200, $44E _v_bas_ad, $5A0 the cookie jar
 *                    ...): there is no ST memory to read
 *   supervisor       Super, Supexec, Setexc: no supervisor mode and no vectors; a Supexec routine runs as it is
 *   screen-memory    Physbase, Logbase, Setscreen, Vsetscreen, the Line-A: no screen memory (draw with the VDI)
 *   hardware         the ST's chips and disks: Iorec, Kbdvbase, Xbtimer, Mfpint, Jdisint, Giaccess, Dosound,
 *                    Rwabs, Floprd ..., the DSP and the Falcon's sound (EINVFN or silent)
 *   param-block      the AES's or VDI's arrays by hand (contrl, intin, ptsin ..., _GemParBlk's but global,
 *                    aes(), vdi(), AESPB, VDIPB): the calls by their names instead
 *   pointer-in-long  a pointer cast to long (LONG), or an ob_spec kept in a long: Windows's long is 32 bits,
 *                    a pointer 64
 *   byte-order       a value's bytes through a char pointer: the ST is big-endian, the PC little-endian
 *   int-size         sizeof(int) (2 on the ST, 4 here): a file's or a structure's layout may change
 *   pexec-mode       Pexec's other modes than 0 (load and go): there is no TOS loader
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int findings;

/* ---- the source without its comments and strings (each kept as spaces: the lines and columns stay) ---- */

static char *load(const char *path)
{
    FILE *f = fopen(path, "rb");
    char *s;
    long n;
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    s = malloc((size_t)n + 1);
    if (!s || fread(s, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        free(s);
        return NULL;
    }
    s[n] = 0;
    fclose(f);
    return s;
}

/* strings' insides blanked, but kept in INCL for #include "..." */
static void blank(char *s)
{
    char *p = s;
    while (*p) {
        if (p[0] == '/' && p[1] == '*') {
            for (; *p && !(p[0] == '*' && p[1] == '/'); p++)
                if (*p != '\n')
                    *p = ' ';
            if (*p)
                p[0] = p[1] = ' ', p += 2;
        } else if (p[0] == '/' && p[1] == '/') {
            for (; *p && *p != '\n'; p++)
                *p = ' ';
        } else if (*p == '"' || *p == '\'') {
            char q = *p++;
            for (; *p && *p != q && *p != '\n'; p++) {
                if (*p == '\\' && p[1])
                    *p++ = ' ';
                *p = ' ';
            }
            if (*p == q)
                p++;
        } else {
            p++;
        }
    }
}

/* ---- the matches ---- */

static int ident(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* WORD at p, whole, followed (after blanks) by NEXT if NEXT is not 0 */
static int word_at(const char *line, const char *p, const char *word, char next)
{
    size_t n = strlen(word);
    const char *q;
    if (strncmp(p, word, n) || (p > line && ident(p[-1])) || ident(p[n]))
        return 0;
    if (!next)
        return 1;
    for (q = p + n; *q == ' ' || *q == '\t'; q++)
        ;
    return *q == next;
}

static const char *skipws(const char *p)
{
    while (*p == ' ' || *p == '\t')
        p++;
    return p;
}

static void report(const char *file, int lineno, const char *orig, const char *kind, const char *what)
{
    const char *e = strchr(orig, '\n');
    int n = e ? (int)(e - orig) : (int)strlen(orig);
    if (n && orig[n - 1] == '\r')
        n--;
    printf("%s:%d: %s: %s\n    %.*s\n", file, lineno, kind, what, n > 160 ? 160 : n, orig);
    findings++;
}

static const char *const SUPERVISOR[] = { "Super", "Supexec", "Setexc", NULL };
static const char *const SCREEN[] = { "Physbase", "Logbase", "Setscreen", "Vsetscreen", "linea_init", "linea0",
                                      "Linea", "put_pixel", "get_pixel", "VsetMode", "Vsetmode", NULL };
static const char *const HARDWARE[] = { "Iorec", "Kbdvbase", "Xbtimer", "Mfpint", "Jdisint", "Jenabint", "Giaccess",
                                        "Offgibit", "Ongibit", "Dosound", "Rwabs", "Floprd", "Flopwr", "Flopfmt",
                                        "Flopver", "Getbpb", "Mediach", "Initmouse", "Ikbdws", "Midiws", "Rsconf",
                                        "Bconmap", "NVMaccess", "Blitmode", "Locksnd", "Soundcmd", "Setbuffer",
                                        "Buffoper", "Devconnect", "Dsp_LoadProg", "Dsp_ExecProg", "Dsp_DoBlock",
                                        "Prtblk", "Scrdmp", NULL };
static const char *const PARAMS[] = { "contrl", "intin", "intout", "ptsin", "ptsout", "addrin", "addrout", "AESPB",
                                      "VDIPB", NULL };

static int in_list(const char *line, const char *p, const char *const *list, char next)
{
    int i;
    for (i = 0; list[i]; i++)
        if (word_at(line, p, list[i], next))
            return i + 1;
    return 0;
}

/* a hex number that is one of the ST's system variables' addresses ($400 to $5FF, $FF8000 and up the I/O) */
static int st_address(const char *p)
{
    unsigned long v;
    char *end;
    if (p[0] != '0' || (p[1] != 'x' && p[1] != 'X'))
        return 0;
    v = strtoul(p, &end, 16);
    return (v >= 0x400 && v < 0x600) || (v >= 0xFF8000UL && v <= 0xFFFFFFUL) || (v >= 0xFFFF8000UL);
}

/* a cast to a pointer just before Q ("(long *)", "(char *)") -- its start, or NULL */
static const char *pointer_cast_before(const char *line, const char *q)
{
    const char *b = q;
    while (b > line && (b[-1] == ' ' || b[-1] == '\t'))
        b--;
    if (b <= line || b[-1] != ')')
        return NULL;
    b--;
    while (b > line && b[-1] != '(')
        b--;
    if (b <= line)
        return NULL;
    return memchr(b, '*', (size_t)(q - b)) ? b - 1 : NULL;
}

static void check_line(const char *file, int lineno, const char *line, const char *orig)
{
    const char *p;
    int i;
    char seen[16] = { 0 };          /* one finding of each kind a line */
#define ONCE(k) (!seen[k] && (seen[k] = 1))
    for (p = line; *p; p++) {
        if (!ident(*p) && *p != '(' && *p != '0' && *p != '*')
            continue;
        if (p > line && ident(p[-1]) && ident(*p))
            continue;
        if ((word_at(line, p, "asm", 0) || word_at(line, p, "__asm__", 0) || word_at(line, p, "__asm", 0)) &&
            ONCE(0))
            report(file, lineno, orig, "asm", "inline assembly: 68000 code, which a PC cannot run");
        if ((i = in_list(line, p, SUPERVISOR, '(')) && ONCE(1))
            report(file, lineno, orig, "supervisor", i == 1 ? "Super: no supervisor mode here (it answers 0)"
                   : i == 2 ? "Supexec: its routine runs as it is; one that reads the ST's memory crashes"
                   : "Setexc: no exception vectors to set");
        if ((i = in_list(line, p, SCREEN, '(')) && ONCE(2))
            report(file, lineno, orig, "screen-memory", "no screen memory or Line-A here: draw with the VDI");
        if (in_list(line, p, HARDWARE, '(') && ONCE(3))
            report(file, lineno, orig, "hardware", "the ST's hardware: this call answers EINVFN or does nothing");
        if (in_list(line, p, PARAMS, 0) && ONCE(4))
            report(file, lineno, orig, "param-block", "the AES's or VDI's arrays by hand: call the functions by name");
        if (word_at(line, p, "_GemParBlk", 0)) {
            const char *q = skipws(p + 10);
            if (*q == '.' && strncmp(skipws(q + 1), "global", 6) && ONCE(4))
                report(file, lineno, orig, "param-block", "_GemParBlk: only its global[] is the AES's here");
        }
        if ((word_at(line, p, "aes", '(') || word_at(line, p, "vdi", '(')) && ONCE(4))
            report(file, lineno, orig, "param-block", "the AES or VDI by its trap: call the functions by name");
        if (word_at(line, p, "Pexec", '(')) {
            const char *q = skipws(strchr(p, '(') + 1);
            if (!(q[0] == '0' && !isalnum((unsigned char)q[1])) && ONCE(5))
                report(file, lineno, orig, "pexec-mode", "Pexec: only mode 0 (load and go) here");
        }
        if (word_at(line, p, "sizeof", 0)) {
            const char *q = skipws(p + 6);
            if (*q == '(' && !strncmp(skipws(q + 1), "int", 3) && !ident(skipws(q + 1)[3]) && ONCE(6))
                report(file, lineno, orig, "int-size",
                       "sizeof(int) is 4 here, 2 on the ST: a file's layout may change");
        }
        if (*p == '0' && st_address(p) && (p == line || !ident(p[-1])) && pointer_cast_before(line, p) && ONCE(7))
            report(file, lineno, orig, "low-memory", "the ST's memory by its address: nothing there on a PC");
        if (*p == '(') {
            const char *q = skipws(p + 1);
            int ul = 0;
            if (!strncmp(q, "unsigned", 8) && !ident(q[8]))
                q = skipws(q + 8), ul = 1;
            if ((!strncmp(q, "long", 4) && !ident(q[4])) || (!ul && !strncmp(q, "LONG", 4) && !ident(q[4])) ||
                (!ul && !strncmp(q, "ULONG", 5) && !ident(q[5]))) {
                q = skipws(q + (q[0] == 'U' ? 5 : 4));
                if (*q == ')') {
                    q = skipws(q + 1);
                    if ((*q == '&' || *q == '"' || !strncmp(q, "Malloc", 6) || !strncmp(q, "Mxalloc", 7) ||
                         !strncmp(q, "malloc", 6)) && ONCE(8))
                        report(file, lineno, orig, "pointer-in-long",
                               "a pointer as a long: 32 bits on Windows, a pointer 64 (intptr_t keeps it)");
                }
            }
            if (!strncmp(q, "char", 4) || !strncmp(q, "unsigned char", 13) || !strncmp(q, "UBYTE", 5) ||
                !strncmp(q, "BYTE", 4)) {
                const char *r = strchr(q, ')');
                if (r && memchr(q, '*', (size_t)(r - q))) {
                    r = skipws(r + 1);
                    if (*r == '&' && ONCE(9))
                        report(file, lineno, orig, "byte-order",
                               "a value's bytes in memory: the ST's order is big-endian, the PC's little");
                }
            }
        }
    }
    /* an ob_spec (a pointer, mostly) and a long on one line: "long spec = tree[i].ob_spec.index;" */
    if (!seen[8] && strstr(line, "ob_spec")) {
        for (p = line; *p; p++)
            if (word_at(line, p, "long", 0) || word_at(line, p, "LONG", 0)) {
                report(file, lineno, orig, "pointer-in-long",
                       "an ob_spec in a long: 32 bits on Windows, a pointer 64 (intptr_t keeps it)");
                seen[8] = 1;
                break;
            }
    }
    /* Pure C's inline machine code: a prototype, then its opcodes, ";" */
    p = strrchr(line, ')');
    if (p) {
        const char *q = skipws(p + 1);
        if (q[0] == '0' && (q[1] == 'x' || q[1] == 'X')) {
            while (*q && *q != ';' && (isxdigit((unsigned char)*q) || *q == 'x' || *q == 'X' || *q == ',' ||
                                       *q == ' ' || *q == '\t'))
                q++;
            if (*q == ';' && ONCE(10))
                report(file, lineno, orig, "opcode-inline", "Pure C's inline machine code: 68000 opcodes");
        }
    }
}

/* ---- a file, and its own #include "..." files, each once ---- */

#define MAXFILES 256
static char *done[MAXFILES];
static int ndone;

static int check_file(const char *path)
{
    char *orig, *s, *line, *oline, *dir_end;
    int lineno = 1, rc = 0, i;
    for (i = 0; i < ndone; i++)
        if (!strcmp(done[i], path))
            return 0;
    if (ndone < MAXFILES)
        done[ndone++] = strdup(path);
    orig = load(path);
    if (!orig) {
        fprintf(stderr, "purecheck: cannot read %s\n", path);
        return 2;
    }
    s = strdup(orig);
    blank(s);
    for (line = s, oline = orig; *line; lineno++) {
        char *e = strchr(line, '\n'), *oe = strchr(oline, '\n');
        const char *q = skipws(line);
        if (e)
            *e = 0;
        if (*q == '#') {
            q = skipws(q + 1);
            if (!strncmp(q, "include", 7)) {
                char one[512];
                const char *oq;
                snprintf(one, sizeof one, "%.*s", oe ? (int)(oe - oline) : (int)strlen(oline), oline);
                oq = strchr(one, '"');
                if (strstr(one, "linea.h") || strstr(one, "LINEA.H"))
                    report(path, lineno, oline, "screen-memory", "<linea.h>: no Line-A here: draw with the VDI");
                if (oq && strchr(oq + 1, '"')) {     /* a local header: beside this file */
                    char inc[512];
                    const char *oe2 = strchr(oq + 1, '"');
                    dir_end = strrchr(path, '\\');
                    if (!dir_end || (strrchr(path, '/') && strrchr(path, '/') > dir_end))
                        dir_end = strrchr(path, '/');
                    snprintf(inc, sizeof inc, "%.*s%.*s", dir_end ? (int)(dir_end - path + 1) : 0, path,
                             (int)(oe2 - oq - 1), oq + 1);
                    {
                        FILE *f = fopen(inc, "rb");
                        if (f) {
                            fclose(f);
                            if (check_file(inc) == 2)
                                rc = 2;
                        }
                    }
                }
            }
        } else {
            check_line(path, lineno, line, oline);
        }
        if (!e)
            break;
        line = e + 1;
        oline = oe ? oe + 1 : oline + strlen(oline);
    }
    free(s);
    free(orig);
    return rc;
}

int main(int argc, char **argv)
{
    int i, rc = 0;
    if (argc < 2) {
        fprintf(stderr, "purecheck file.c ...: what in a Pure C source needs a look before it builds on AES-X\n");
        return 2;
    }
    for (i = 1; i < argc; i++)
        if (check_file(argv[i]) == 2)
            rc = 2;
    if (rc)
        return rc;
    if (findings)
        fprintf(stderr, "purecheck: %d finding%s\n", findings, findings == 1 ? "" : "s");
    return findings ? 1 : 0;
}
