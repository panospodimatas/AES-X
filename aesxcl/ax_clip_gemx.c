/* AESXCL (A7a): the clipboard on GemX -- GEM's scrap folder, as GemX's GTK and Atari programs share it: the AES's
 * (scrp_read), else ~/.local/share/gemx/clipboard; its text SCRAP.TXT (UTF-8), a picture SCRAP.PNG.  Writing empties
 * the folder of SCRAP.* first (scrp_clear, GEM's rule), so the newest is the only one.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#if defined(__MINT__)
#include <dirent.h>
#include <strings.h>
#include <unistd.h>
#endif
#include "ax_int.h"

/* the scrap folder's file NAME (made, with the folder, if asked): 1 */
static int scrap_file(const char *name, int make, char *out, size_t room)
{
    char dir[256];
    memset(dir, 0, sizeof(dir));
    if (!scrp_read(dir) || !dir[0]) {
        const char *home = getenv("HOME");
        snprintf(dir, sizeof(dir), "%s/.local/share/gemx/clipboard", home && *home ? home : "/tmp");
    }
    size_t n = strlen(dir);
    while (n > 1 && dir[n - 1] == '/')
        dir[--n] = 0;
    if (make) {                             /* (mkdir -p) */
        for (char *p = dir + 1; *p; p++)
            if (*p == '/') {
                *p = 0;
                mkdir(dir, 0700);
                *p = '/';
            }
        mkdir(dir, 0700);
    }
    return snprintf(out, room, "%s/%s", dir, name) < (int)room;
}

/* GEM's rule, the scrap folder's SCRAP.* gone (scrp_clear; on TOS, A12, by hand too: XaAES's scrp_clear leaves them) */
static void clear_scrap(void)
{
    scrp_clear();
#if defined(__MINT__)
    char p[320];
    if (!scrap_file("", 0, p, sizeof(p)))
        return;
    size_t n = strlen(p);
    DIR *d = opendir(p);
    struct dirent *e;
    while (d && (e = readdir(d)) != NULL)
        if (strncasecmp(e->d_name, "SCRAP.", 6) == 0 && n + strlen(e->d_name) < sizeof(p)) {
            strcpy(p + n, e->d_name);
            unlink(p);
            p[n] = 0;
        }
    if (d)
        closedir(d);
#endif
}

static int exists(const char *name)
{
    char p[320];
    struct stat st;
    return scrap_file(name, 0, p, sizeof(p)) && stat(p, &st) == 0 && S_ISREG(st.st_mode);
}

/* a scrap file's bytes (malloc'd, a 0 after them), NULL none */
static unsigned char *slurp(const char *name, size_t *n)
{
    char p[320];
    if (!scrap_file(name, 0, p, sizeof(p)))
        return NULL;
    FILE *f = fopen(p, "rb");
    if (!f)
        return NULL;
    size_t cap = 4096, len = 0;
    unsigned char *b = malloc(cap);
    while (b) {
        size_t got = fread(b + len, 1, cap - len - 1, f);
        len += got;
        if (got == 0)
            break;
        if (cap - len < 2) {
            unsigned char *nb = realloc(b, cap * 2);
            if (!nb) {
                free(b);
                b = NULL;
                break;
            }
            b = nb, cap *= 2;
        }
    }
    fclose(f);
    if (b)
        b[len] = 0;
    if (n)
        *n = len;
    return b;
}

static int spill(const char *name, const void *data, size_t n)
{
    char p[320];
    if (!scrap_file(name, 1, p, sizeof(p)))
        return 0;
    clear_scrap();                          /* GEM's rule: the folder's SCRAP.* gone first */
    FILE *f = fopen(p, "wb");
    if (!f)
        return 0;
    int ok = fwrite(data, 1, n, f) == n;
    return fclose(f) == 0 && ok;
}

int ax_clipboard_has(int format)
{
    int has = 0;
    if (format & AX_CFTEXT)
        has |= exists("SCRAP.TXT");
    if (format & AX_CFPICTURE)
        has |= exists("SCRAP.PNG");
    return has;
}

char *ax_clipboard_text(void)
{
    char *s = (char *)slurp("SCRAP.TXT", NULL);
    if (!s)
        return NULL;
    char *o = s;                            /* (an Atari program's CR LF as the program's \n) */
    for (const char *p = s; *p; p++)
        if (!(*p == '\r' && p[1] == '\n'))
            *o++ = *p;
    *o = 0;
    return s;
}

int ax_clipboard_set_text(const char *utf8)
{
    return utf8 && spill("SCRAP.TXT", utf8, strlen(utf8));
}

void ax_clipboard_clear(void)
{
    clear_scrap();
}

int ax_clipboard_set_picture(const uint32_t *argb, int w, int h)
{
    if (!argb || w <= 0 || h <= 0)
        return 0;
    char p[320];
    if (!scrap_file("SCRAP.PNG", 1, p, sizeof(p)))
        return 0;
    AxCanvas *cv = ax_cv_new(w, h);
    int cw, ch;
    memcpy(ax_cv_pixels(cv, &cw, &ch), argb, sizeof(uint32_t) * (size_t)w * (size_t)h);
    clear_scrap();
    int ok = ax_cv_save(cv, p);
    ax_cv_free(cv);
    return ok;
}

uint32_t *ax_clipboard_picture(int *w, int *h)
{
    size_t n = 0;
    *w = *h = 0;
    unsigned char *b = slurp("SCRAP.PNG", &n);
    if (!b)
        return NULL;
    uint32_t *out = ax_decode_picture(b, (int)n, w, h);
    free(b);
    return out;
}
