/* AESXCL (A7b): TColorDialog, TFontDialog and TSelectDirectoryDialog on GemX -- its AES's own: the colour selector
 * every GemX library uses (ot_color_do, colorsel.c), the font selector (fnts_do, fnts.c, MagiC's), and the file
 * selector for a folder (fsel_exinput: the folder it is in when OK is pressed, or the folder named).  As
 * dialogs_win.c's on Windows: 1 chosen, 0 cancelled.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "ax_int.h"

/* *rgb 0xRRGGBB in and out (the one it had among the swatches, as Windows's custom colours) */
int aesw_color_dialog(uint32_t *rgb)
{
    long c = (long)(*rgb & 0xFFFFFF), was = c;
    short pen = -1;
    if (!ot_color_do(NULL, 0, &pen, &c, &was, 1, 0))
        return 0;
    *rgb = (uint32_t)c & 0xFFFFFF;
    return 1;
}

/* the VDI's id of a family's font, its regular face's ("" or none: 0, the selector's first) */
static long font_id(short vh, FNT_DIALOG *fd, const char *family, int style)
{
    if (!family || !*family)
        return 0;
    long best = 0;
    int score = -1;
    short n = (short)(1 + vst_load_fonts(vh, 0));
    for (short k = 1; k <= n; k++) {
        char name[33] = "", full[80] = "", fam[80] = "", sty[80] = "";
        short id = vqt_name(vh, k, name);
        if (id <= 0 || !fnts_get_name(fd, id, full, fam, sty) || strcasecmp(fam, family) != 0)
            continue;
        int b = strstr(sty, "Bold") != NULL, i = strstr(sty, "Italic") || strstr(sty, "Oblique");
        int s = (b == ((style & AX_FSBOLD) != 0)) * 2 + (i == ((style & AX_FSITALIC) != 0));
        if (s > score)
            best = id, score = s;
    }
    return best;
}

/* name, size (points) and style (AX_FS*) in and out; underline and strike out are kept, the selector has none */
int aesw_font_dialog(char *name, int room, int *size, int *style, int mono)
{
    short vh = ax_vh();
    FNT_DIALOG *fd = fnts_create(vh, 0, mono ? FNTS_MONO : 0, FNTS_3D, NULL, NULL);   /* (B14a: fixed-pitch only) */
    if (!fd)
        return 0;
    long id = font_id(vh, fd, name, *style), pt = (long)(*size > 0 ? *size : 9) << 16, ratio = 1L << 16;
    short check = 0;
    long id2 = id, pt2 = pt, ratio2 = ratio;
    short r = fnts_do(fd, FNTS_SNAME | FNTS_SSTYLE | FNTS_SSIZE, id, pt, ratio, &check, &id2, &pt2, &ratio2);
    int ok = r == FNTS_OK;
    if (ok) {
        char full[80] = "", fam[80] = "", sty[80] = "";
        if (fnts_get_name(fd, id2, full, fam, sty) && fam[0])
            snprintf(name, (size_t)room, "%s", fam);
        *size = (int)((pt2 + 0x8000) >> 16);
        int keep = *style & (AX_FSUNDERLINE | AX_FSSTRIKEOUT);
        *style = keep | (strstr(sty, "Bold") ? AX_FSBOLD : 0) |
                 (strstr(sty, "Italic") || strstr(sty, "Oblique") ? AX_FSITALIC : 0);
    }
    fnts_delete(fd, vh);
    return ok;
}

static int is_dir(const char *p)
{
    struct stat st;
    return !stat(p, &st) && S_ISDIR(st.st_mode);
}

/* a folder: the file selector's, OK in it (or a folder's name typed) */
int aesw_folder_dialog(const char *title, const char *initial_dir, char *path, int room)
{
    char p[512], file[256] = "", cwd[400];
    const char *d = initial_dir && *initial_dir ? initial_dir : path;
    if ((!d || !*d) && getcwd(cwd, sizeof(cwd)))   /* (none: the current folder, the VCL's -- the folder's whole path) */
        d = cwd;
    size_t dl = strlen(d);
    snprintf(p, sizeof(p), "%s%s*", d, dl && d[dl - 1] != '/' ? "/" : "");
    short button = 0;
    fsel_exinput(p, file, &button, title && *title ? title : NULL);
    if (!button)
        return 0;
    char *slash = strrchr(p, '/');
    if (slash)
        slash[1] = 0;
    else
        p[0] = 0;
    char full[800];
    snprintf(full, sizeof(full), "%s%s", p, file);
    if (!file[0] || !is_dir(full))          /* (a file chosen: its folder) */
        snprintf(full, sizeof(full), "%s", p);
    size_t n = strlen(full);
    while (n > 1 && full[n - 1] == '/')
        full[--n] = 0;
    snprintf(path, (size_t)room, "%s", full);
    return 1;
}
