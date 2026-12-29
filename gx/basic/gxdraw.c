/*
 * gx (AES-X A5): NappBuilder's nbdraw.c on AESXCL -- what VB6's PictureBox, Image, Shape, DriveListBox,
 * DirListBox and FileListBox have beyond their components' members, and LoadPicture's pictures.  nbdraw.c's rules,
 * AESXCL's controls:
 *
 * A picture box is AESXCL's TPictureBox, which keeps what is drawn on it (VB6's AutoRedraw = True), with VB6's
 * colours, FillStyle, DrawWidth, CurrentX and CurrentY; NappBasic's graphics methods come laid out (each point as
 * Step, X, Y; what is left out missing; Line's B 1 and BF 2): their points are made here from CurrentX, CurrentY,
 * and drawn by AESXCL's Line, Circle, PSet and Print.  (A13 V3) A form has the same, on its ground (gxdraw_form).
 * Coordinates are pixels (ScaleMode 3) until the program has another ScaleMode or a Scale of its own: a unit is as
 * wide as at 96 pixels an inch (15 twips a pixel), a Scale's part of what the box is wide now.  (A13 V7) So are the
 * places and sizes of the controls on it (gxgui.c's i_scaled) and its mouse events' X and Y.
 *
 * A shape keeps VB6's Shape, BorderColor, BorderWidth, BorderStyle, FillColor, FillStyle, BackColor and BackStyle
 * (their checks), AESXCL's TShape draws them.  An image's and a picture box's Picture is a Picture object (pixels).
 *
 * A drive list lists the drives as "c: [LABEL]"; Drive is the chosen one's text.  A folder list has the drive, the
 * folders down to Path, two spaces deeper each, then Path's folders; List(-1) is Path, List(-2) the folder above,
 * List(0) its first folder; a double click opens a folder (Change).  A file list has Path's files that match
 * Pattern.  Both leave hidden and system ones out (a file list shows them with Hidden, System).  Their items are
 * AESXCL's list's, made here.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include "gxbind.h"

#if defined(_WIN32)
#include <windows.h>
#define i_SEP '\\'
#else
#include <dirent.h>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>
#define i_SEP '/'
#endif

typedef struct _pic_t i_Pic;

struct _gxdraw_t
{
    int32_t kind;
    AxControl *c;
    void (*fire)(void *ctl, int32_t event);
    void *ctl;
    uint32_t *pic;      /* its Picture: 0xAARRGGBB pixels (a picture box's, an image's); NULL none */
    int pw, ph;
    /* a shape's */
    int32_t shape, bordercolor, borderwidth, borderstyle, fillcolor, fillstyle, back, backstyle;
    /* a folder list's and a file list's */
    char *path;
    char *pattern;
    int32_t cur;        /* a folder list's row of Path */
    int hidden, system;
    /* a picture box's, a form's (A13 V3): ScaleMode (0: the corner and the size below), AutoSize */
    int32_t mode;
    double sl, st, sw, sh;
    int auto_size;
    double dpi;         /* (A13 V6) a printer's page: its pixels an inch; else 96 */
};

/* LoadPicture's, and what Picture gives */
struct _pic_t
{
    GxObj base;
    uint32_t *px;
    int w, h;
};

/* ---- pictures ------------------------------------------------------------------------------------------------ */

static void i_pic_fields(GxObj *o)
{
    i_Pic *p = (i_Pic *)o;
    free(p->px);
    p->px = NULL;
}

static int i_pic_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result);

static const GxClass i_PICTURE = {"Picture", sizeof(i_Pic), NULL, NULL, i_pic_fields, i_pic_invoke, NULL};

/* Width and Height in pixels (VB6's are HiMetric); Type: 0 none, 1 a bitmap */
static int i_pic_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Pic *p = (i_Pic *)o;
    (void)args;
    if ((kind & GX_GET) && nargs == 0 && (gx_ieq(name, "Width") || gx_ieq(name, "Height")))
    {
        *result = gx_vfromi(p->px == NULL ? 0 : (gx_ieq(name, "Width") ? p->w : p->h), GXV_LONG);
        return 1;
    }
    if ((kind & GX_GET) && nargs == 0 && gx_ieq(name, "Type"))
    {
        *result = gx_vfromi(p->px != NULL ? 1 : 0, GXV_INTEGER);
        return 1;
    }
    return 0;
}

static uint32_t *i_copy(const uint32_t *px, int w, int h)
{
    uint32_t *c;
    if (px == NULL || w <= 0 || h <= 0)
        return NULL;
    c = malloc((size_t)w * (size_t)h * sizeof(*c));
    memcpy(c, px, (size_t)w * (size_t)h * sizeof(*c));
    return c;
}

/* A Picture object of a copy of the pixels (NULL: an empty one) */
static GxObj *i_newpic(const uint32_t *px, int w, int h)
{
    i_Pic *p = (i_Pic *)gx_onew(&i_PICTURE);
    p->px = i_copy(px, w, h);
    p->w = p->px != NULL ? w : 0;
    p->h = p->px != NULL ? h : 0;
    return (GxObj *)p;
}

/* A file's bytes (malloc'd), NULL when it is not there */
static unsigned char *i_read(const char *path, long *size)
{
    FILE *f;
    unsigned char *b;
#if defined(_WIN32)
    wchar_t w[1024];
    MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 1024);
    f = _wfopen(w, L"rb");
#else
    f = fopen(path, "rb");
#endif
    if (f == NULL)
        return NULL;
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = malloc((size_t)(*size > 0 ? *size : 1));
    if (*size > 0 && fread(b, 1, (size_t)*size, f) != (size_t)*size)
        *size = 0;
    fclose(f);
    return b;
}

GxObj *gxdraw_picture(const void *bytes, int32_t n)
{
    int w = 0, h = 0;
    uint32_t *px;
    GxObj *p;
    if (n <= 0)
        return i_newpic(NULL, 0, 0);
    px = ax_decode_picture(bytes, (int)n, &w, &h);
    if (px == NULL)
        return NULL;
    p = i_newpic(px, w, h);
    free(px);
    return p;
}

/* LoadPicture(path): PNG, JPEG, GIF, BMP; LoadPicture(): an empty picture */
GxObj *gxdraw_loadpicture(GxStr path)
{
    const char *s = gx_cstr(path);
    long size = 0;
    unsigned char *bytes;
    i_Pic *p;
    if (s[0] == '\0')
        return i_newpic(NULL, 0, 0);
    bytes = i_read(s, &size);
    if (bytes == NULL)
        gx_err(53);
    p = (i_Pic *)gx_onew(&i_PICTURE);
    p->px = ax_decode_picture(bytes, (int)size, &p->w, &p->h);
    free(bytes);
    if (p->px == NULL)
    {
        GxObj *o = (GxObj *)p;
        gx_ofree(&o);
        gx_err(481);
    }
    return (GxObj *)p;
}

/* A little-endian number of n bytes */
static unsigned char *i_le(unsigned char *p, uint32_t v, int n)
{
    for (; n > 0; --n, v >>= 8)
        *p++ = (unsigned char)(v & 0xFF);
    return p;
}

/* A picture as a BMP of 24 bits a pixel, VB6's (what is transparent white): malloc'd */
static unsigned char *i_bmp(const i_Pic *pic, int32_t *n)
{
    int row = pic->w * 3, pad = (4 - row % 4) % 4, x, y, k;
    int32_t size = 54 + (row + pad) * pic->h;
    unsigned char *b = malloc((size_t)size), *p = b;
    *p++ = 'B', *p++ = 'M';
    p = i_le(p, (uint32_t)size, 4), p = i_le(p, 0, 4), p = i_le(p, 54, 4), p = i_le(p, 40, 4);
    p = i_le(p, (uint32_t)pic->w, 4), p = i_le(p, (uint32_t)pic->h, 4), p = i_le(p, 1, 2), p = i_le(p, 24, 2), p = i_le(p, 0, 4);
    p = i_le(p, (uint32_t)(size - 54), 4), p = i_le(p, 0, 4), p = i_le(p, 0, 4), p = i_le(p, 0, 4), p = i_le(p, 0, 4);
    for (y = pic->h - 1; y >= 0; --y)
    {
        for (x = 0; x < pic->w; ++x)
        {
            uint32_t c = pic->px[(size_t)y * (size_t)pic->w + (size_t)x], a = c >> 24;
            for (k = 0; k < 24; k += 8)
                *p++ = (unsigned char)((((c >> k) & 0xFF) * a + 255 * (255 - a)) / 255);
        }
        p = i_le(p, 0, pad);
    }
    *n = size;
    return b;
}

GxVar gxdraw_picture_bytes(GxObj *o)
{
    const i_Pic *p = (const i_Pic *)o;
    unsigned char *bytes;
    int32_t n = 0;
    GxVar v = gx_vnull();
    if (o == NULL || o->cls != &i_PICTURE || p->px == NULL)
        return v;
    bytes = i_bmp(p, &n);
    v = gx_vbytes(bytes, n);
    free(bytes);
    return v;
}

/* (A13 V5) SavePicture: a BMP of 24 bits a pixel, as VB6's (what is transparent white), or a PNG by the name */
void gxdraw_savepicture(GxObj *o, GxStr path)
{
    const char *s = gx_cstr(path), *dot = strrchr(s, '.');
    const i_Pic *p;
    unsigned char *bytes;
    int32_t n = 0;
    int ok;
    FILE *f;
    if (o->cls != &i_PICTURE)
        gx_err(13);
    p = (const i_Pic *)o;
    if (p->px == NULL)
        gx_err(481);
    if (dot != NULL && gx_ieq(dot, ".png"))
    {
        AxCanvas *cv = ax_cv_new(p->w, p->h);
        int w = 0, h = 0;
        uint32_t *to = ax_cv_pixels(cv, &w, &h);
        ok = to != NULL && w == p->w && h == p->h;
        if (ok)
        {
            memcpy(to, p->px, (size_t)w * (size_t)h * sizeof(*to));
            ok = ax_cv_save(cv, s);
        }
        ax_cv_free(cv);
        if (!ok)
            gx_err(75);
        return;
    }
#if defined(_WIN32)
    {
        wchar_t w[1024];
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 1024);
        f = _wfopen(w, L"wb");
    }
#else
    f = fopen(s, "wb");
#endif
    if (f == NULL)
        gx_err(75);
    bytes = i_bmp(p, &n);
    fwrite(bytes, 1, (size_t)n, f);
    free(bytes);
    ok = !ferror(f);
    if (fclose(f) != 0 || !ok)
        gx_err(75);
}

/* Clipboard.SetData, GetData, GetFormat(vbCFBitmap) (A6c): a Picture's pixels on AESXCL's clipboard */
void gxdraw_clip_set(GxObj *o)
{
    if (o == NULL)
        return;
    if (o->cls != &i_PICTURE)
        gx_err(13);
    const i_Pic *p = (const i_Pic *)o;
    if (p->px != NULL)
        ax_clipboard_set_picture(p->px, p->w, p->h);
}

GxObj *gxdraw_clip_get(void)
{
    int w, h;
    uint32_t *px = ax_clipboard_picture(&w, &h);
    GxObj *o = i_newpic(px, w, h);
    free(px);
    return o;
}

int gxdraw_clip_has(void)
{
    return ax_clipboard_has(AX_CFPICTURE);
}

/* The Picture of a value: NULL for Nothing and an empty one; error 13 for anything else */
static const i_Pic *i_picof(GxVar v)
{
    GxObj *o = NULL;
    if (v.vt == GXV_OBJECT)
        o = v.u.o;
    else if (v.vt != GXV_EMPTY && !(v.vt == GXV_LONG && v.u.i == 0) && !(v.vt == GXV_INTEGER && v.u.i == 0))
        gx_err(13);
    if (o == NULL)
        return NULL;
    if (o->cls != &i_PICTURE)
        gx_err(13);
    return (const i_Pic *)o;
}

/* ---- drives -------------------------------------------------------------------------------------------------- */

/* The drives, as VB6's DriveListBox lists them, the current one chosen */
static void i_drives(AxControl *c)
{
    char *all = NULL;
    size_t len = 0;
    int n = 0, sel = 0;
#if defined(_WIN32)
    DWORD mask = GetLogicalDrives();
    UINT mode = SetErrorMode(SEM_FAILCRITICALERRORS);
    WCHAR dir[MAX_PATH];
    if (GetCurrentDirectoryW(MAX_PATH, dir) == 0)
        dir[0] = 0;
    for (int i = 0; i < 26; ++i)
    {
        WCHAR root[4] = {(WCHAR)('A' + i), ':', '\\', 0}, label[64];
        char text[200], item[220];
        if ((mask & (1ul << i)) == 0)
            continue;
        label[0] = 0;
        if (GetDriveTypeW(root) != DRIVE_REMOVABLE && GetVolumeInformationW(root, label, 64, NULL, NULL, NULL, NULL, 0) != 0 && label[0] != 0 &&
            WideCharToMultiByte(CP_UTF8, 0, label, -1, text, sizeof(text), NULL, NULL) > 0)
            snprintf(item, sizeof(item), "%c: [%s]", 'a' + i, text);
        else
            snprintf(item, sizeof(item), "%c:", 'a' + i);
        all = realloc(all, len + strlen(item) + 2);
        len += (size_t)sprintf(all + len, "%s%s", n ? "\n" : "", item);
        if (root[0] == dir[0] || root[0] == (WCHAR)(dir[0] - 'a' + 'A'))
            sel = n;
        n++;
    }
    SetErrorMode(mode);
#else
    /* "/" and the file systems mounted under /media, /run/media and /mnt; the one with the current folder chosen */
    FILE *f = fopen("/proc/mounts", "r");
    char line[1024], cwd[PATH_MAX];
    size_t best = 1;
    all = strdup("/");
    len = 1;
    n = 1;
    if (getcwd(cwd, sizeof(cwd)) == NULL)
        cwd[0] = '\0';
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        char dev[512], dir[512];
        if (sscanf(line, "%511s %511s", dev, dir) == 2 && strncmp(dev, "/dev/", 5) == 0 &&
            (strncmp(dir, "/media/", 7) == 0 || strncmp(dir, "/run/media/", 11) == 0 || strncmp(dir, "/mnt/", 5) == 0))
        {
            size_t k = strlen(dir);
            all = realloc(all, len + k + 2);
            len += (size_t)sprintf(all + len, "\n%s", dir);
            if (k > best && strncmp(cwd, dir, k) == 0 && (cwd[k] == '/' || cwd[k] == '\0'))
                best = k, sel = n;
            n++;
        }
    }
    if (f != NULL)
        fclose(f);
#endif
    ax_set_items_text(c, all != NULL ? all : "");
    free(all);
    if (n > 0)
        ax_set_item_index(c, sel);
}

/* ---- folders and files --------------------------------------------------------------------------------------- */

static int i_nocase(const char *x, const char *y)
{
    for (; *x != '\0' && *y != '\0'; ++x, ++y)
    {
        char cx = (char)(*x >= 'A' && *x <= 'Z' ? *x - 'A' + 'a' : *x);
        char cy = (char)(*y >= 'A' && *y <= 'Z' ? *y - 'A' + 'a' : *y);
        if (cx != cy)
            return cx < cy ? -1 : 1;
    }
    return *x == *y ? 0 : (*x == '\0' ? -1 : 1);
}

static int i_bynocase(const void *a, const void *b)
{
    return i_nocase(*(char *const *)a, *(char *const *)b);
}

/* A name against one pattern, p to end: * and ?, letters in either case */
static int i_match1(const char *n, const char *p, const char *end)
{
    char cp, cn;
    if (p == end)
        return *n == '\0';
    if (*p == '*')
        return i_match1(n, p + 1, end) || (*n != '\0' && i_match1(n + 1, p, end));
    if (*n == '\0')
        return 0;
    cp = (char)(*p >= 'A' && *p <= 'Z' ? *p - 'A' + 'a' : *p);
    cn = (char)(*n >= 'A' && *n <= 'Z' ? *n - 'A' + 'a' : *n);
    if (*p != '?' && cp != cn)
        return 0;
    return i_match1(n + 1, p + 1, end);
}

/* "*.txt;*.md": any of them; "*.*" all, as Windows has it */
static int i_match(const char *name, const char *pattern)
{
    const char *p = pattern;
    for (;;)
    {
        const char *end = p;
        while (*end != '\0' && *end != ';')
            end++;
        while (p < end && *p == ' ')
            p++;
        if ((end - p == 3 && p[0] == '*' && p[1] == '.' && p[2] == '*') || i_match1(name, p, end))
            return 1;
        if (*end == '\0')
            return 0;
        p = end + 1;
    }
}

#if defined(_WIN32)
static char *i_utf8(const WCHAR *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *s = malloc((size_t)(n > 0 ? n : 1));
    s[0] = '\0';
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}

static WCHAR *i_wide(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    WCHAR *w = malloc(sizeof(WCHAR) * (size_t)(n > 0 ? n : 1));
    w[0] = 0;
    if (n > 0)
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}
#endif

#if defined(__MINT__)
/* (A12) TOS: a folder made whole as Windows's GetFullPathName makes one -- the current folder before it, its . and ..
 * gone, its links kept (FreeMiNT's U: is links: /tmp, a drive's /c; realpath would give their targets) */
static char *i_mint_full(const char *given, char *full, size_t size)
{
    char tmp[PATH_MAX];
    size_t n = 0;
    if (given[0] == '/')
        snprintf(tmp, sizeof(tmp), "%s", given);
    else if (getcwd(tmp, sizeof(tmp)) == NULL || strlen(tmp) + strlen(given) + 2 > sizeof(tmp))
        return NULL;
    else
        strcat(strcat(tmp, "/"), given);
    for (char *seg = strtok(tmp, "/"); seg != NULL; seg = strtok(NULL, "/"))
    {
        if (strcmp(seg, ".") == 0)
            continue;
        if (strcmp(seg, "..") == 0)
        {
            while (n > 0 && full[n - 1] != '/')
                --n;
            if (n > 0)
                --n;
            continue;
        }
        if (n + strlen(seg) + 2 > size)
            return NULL;
        full[n++] = '/';
        memcpy(full + n, seg, strlen(seg));
        n += strlen(seg);
    }
    if (n == 0)
        full[n++] = '/';
    full[n] = '\0';
    return full;
}
#endif

/* A folder made whole, no separator at the end but a root's; "c: [LABEL]": that drive's current folder; NULL: no
 * such folder */
static char *i_folder(const char *path)
{
#if defined(_WIN32)
    WCHAR *w, full[MAX_PATH];
    char drive[3];
    DWORD n, a;
    if (path[0] != '\0' && path[1] == ':' && (path[2] == '\0' || path[2] == ' '))
    {
        drive[0] = path[0], drive[1] = ':', drive[2] = '\0';
        path = drive;
    }
    if (path[0] == '\0')
        return NULL;
    w = i_wide(path);
    n = GetFullPathNameW(w, MAX_PATH, full, NULL);
    free(w);
    if (n == 0 || n >= MAX_PATH)
        return NULL;
    if (n > 3 && full[n - 1] == '\\')
        full[--n] = 0;
    a = GetFileAttributesW(full);
    if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY) == 0)
        return NULL;
    return i_utf8(full);
#else
    char full[PATH_MAX], given[PATH_MAX];
    struct stat st;
    snprintf(given, sizeof(given), "%s", path);
    for (size_t i = 0; given[i] != '\0'; ++i)
        if (given[i] == '\\')
            given[i] = '/';
#if defined(__MINT__)
    if (given[0] == '\0' || i_mint_full(given, full, sizeof(full)) == NULL || stat(full, &st) != 0 ||
        !S_ISDIR(st.st_mode))
        return NULL;
#else
    if (given[0] == '\0' || realpath(given, full) == NULL || stat(full, &st) != 0 || !S_ISDIR(st.st_mode))
        return NULL;
#endif
    return strdup(full);
#endif
}

/* The folders (dirs) or the files that match pattern in path, sorted; hidden and system ones only when asked */
static char **i_entries(const char *path, int dirs, const char *pattern, int hidden, int system, int32_t *count)
{
    char **names = NULL;
    int32_t n = 0, cap = 0;
#if defined(_WIN32)
    size_t len = strlen(path);
    char *wild = malloc(len + 3);
    WCHAR *w;
    WIN32_FIND_DATAW fd;
    HANDLE h;
    memcpy(wild, path, len);
    if (len > 0 && path[len - 1] != '\\')
        wild[len++] = '\\';
    wild[len++] = '*';
    wild[len] = '\0';
    w = i_wide(wild);
    h = FindFirstFileW(w, &fd);
    free(w);
    free(wild);
    if (h != INVALID_HANDLE_VALUE)
    {
        do
        {
            int isdir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            char *name;
            if (isdir != dirs || ((fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) != 0 && !hidden) || ((fd.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) != 0 && !system))
                continue;
            name = i_utf8(fd.cFileName);
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0 || (!dirs && !i_match(name, pattern)))
            {
                free(name);
                continue;
            }
            if (n == cap)
            {
                cap = cap == 0 ? 32 : cap * 2;
                names = realloc(names, sizeof(char *) * (size_t)cap);
            }
            names[n++] = name;
        } while (FindNextFileW(h, &fd) != 0);
        FindClose(h);
    }
#else
    DIR *d = opendir(path);
    struct dirent *e;
    (void)system;
    while (d != NULL && (e = readdir(d)) != NULL)
    {
        char full[PATH_MAX];
        struct stat st;
        int isdir;
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0 || (e->d_name[0] == '.' && !hidden))
            continue;
        snprintf(full, sizeof(full), "%s%s%s", path, path[0] != '\0' && path[strlen(path) - 1] == '/' ? "" : "/", e->d_name);
        if (stat(full, &st) != 0)
            continue;
        isdir = S_ISDIR(st.st_mode) ? 1 : 0;
        if (isdir != dirs || (!dirs && !i_match(e->d_name, pattern)))
            continue;
        if (n == cap)
        {
            cap = cap == 0 ? 32 : cap * 2;
            names = realloc(names, sizeof(char *) * (size_t)cap);
        }
        names[n++] = strdup(e->d_name);
    }
    if (d != NULL)
        closedir(d);
#endif
    if (n > 1)
        qsort(names, (size_t)n, sizeof(char *), i_bynocase);
    *count = n;
    return names;
}

static void i_free_entries(char **names, int32_t n)
{
    for (int32_t i = 0; i < n; ++i)
        free(names[i]);
    free(names);
}

static uint32_t i_depth(const char *text)
{
    uint32_t n = 0;
    while (text[n] == ' ')
        n++;
    return n / 2;
}

/* lines into AESXCL's list at once (each item added would paint it again) */
typedef struct
{
    char *s;
    size_t len;
} i_Lines;

static void i_line(i_Lines *l, const char *item)
{
    size_t k = strlen(item);
    l->s = realloc(l->s, l->len + k + 2);
    l->len += (size_t)sprintf(l->s + l->len, "%s%s", l->len ? "\n" : "", item);
}

/* A folder list: the drive, the folders down to Path (two spaces deeper each), then Path's folders */
static void i_dirfill(GxDraw *g)
{
    const char *p = g->path, *rest = p;
    char item[1100];
    int32_t depth = 0, i, n = 0;
    char **dirs = i_entries(p, 1, NULL, 0, 0, &n);
    i_Lines l = {NULL, 0};
    if (p[0] == '/')
    {
        snprintf(item, sizeof(item), "/");
        rest = p + 1;
    }
    else if (p[0] != '\0' && p[1] == ':')
    {
        snprintf(item, sizeof(item), "%c:\\", (char)(p[0] >= 'A' && p[0] <= 'Z' ? p[0] - 'A' + 'a' : p[0]));
        rest = p[2] == '\\' ? p + 3 : p + 2;
    }
    else
    {
        /* \\server\share */
        int slashes = 0;
        while (*rest != '\0' && !(*rest == '\\' && ++slashes == 4))
            rest++;
        snprintf(item, sizeof(item), "%.*s", (int)(rest - p), p);
        if (*rest == '\\')
            rest++;
    }
    i_line(&l, item);
    while (*rest != '\0')
    {
        const char *e = rest;
        while (*e != '\0' && *e != i_SEP)
            e++;
        depth++;
        snprintf(item, sizeof(item), "%*s%.*s", (int)(depth * 2), "", (int)(e - rest), rest);
        i_line(&l, item);
        rest = *e == i_SEP ? e + 1 : e;
    }
    for (i = 0; i < n; ++i)
    {
        snprintf(item, sizeof(item), "%*s%s", (int)((depth + 1) * 2), "", dirs[i]);
        i_line(&l, item);
    }
    i_free_entries(dirs, n);
    ax_set_items_text(g->c, l.s != NULL ? l.s : "");
    free(l.s);
    g->cur = depth;
    ax_set_item_index(g->c, depth);
}

/* The folder of a folder list's row */
static GxStr i_rowpath(GxDraw *g, int row)
{
    uint32_t depth = i_depth(ax_item(g->c, row)), d;
    char path[4096];
    size_t len;
    const char *p = g->path, *rest = p;
    if (p[0] == '/')
        rest = p + 1;
    else if (p[0] != '\0' && p[1] == ':')
        rest = p[2] == '\\' ? p + 3 : p + 2;
    else
    {
        int slashes = 0;
        while (*rest != '\0' && !(*rest == '\\' && ++slashes == 4))
            rest++;
    }
    snprintf(path, sizeof(path), "%.*s", (int)(rest - p), p);
    for (d = 1; d <= depth; ++d)
    {
        const char *name = ax_item(g->c, d == depth ? row : (int)d) + d * 2;
        len = strlen(path);
        snprintf(path + len, sizeof(path) - len, "%s%s", len > 0 && path[len - 1] == i_SEP ? "" : (i_SEP == '/' ? "/" : "\\"), name);
    }
    return gx_snew(path, (int32_t)strlen(path));
}

static void i_filefill(GxDraw *g)
{
    int32_t n = 0;
    char **files = i_entries(g->path, 0, g->pattern, g->hidden, g->system, &n);
    i_Lines l = {NULL, 0};
    for (int32_t i = 0; i < n; ++i)
        i_line(&l, files[i]);
    i_free_entries(files, n);
    ax_set_items_text(g->c, l.s != NULL ? l.s : "");
    free(l.s);
}

/* A folder list's double click on a row: that folder becomes Path (Change) */
static void i_dir_open(GxDraw *g)
{
    int row = ax_item_index(g->c);
    if (row < 0 || row >= ax_items_count(g->c))
        return;
    GxStr s = i_rowpath(g, row);
    char *f = i_folder(gx_cstr(s));
    gx_sfree(&s);
    if (f != NULL)
    {
        free(g->path);
        g->path = f;
        i_dirfill(g);
        g->fire(g->ctl, GXE_CHANGE);
    }
}

int gxdraw_event(GxDraw *g, int32_t event)
{
    if (g != NULL && g->kind == GXK_DIRLIST && event == GXE_DBLCLICK)
    {
        i_dir_open(g);
        return 1;
    }
    return 0;
}

/* ---- the controls -------------------------------------------------------------------------------------------- */

/* a member's whole number as the control has it (a TColor, an enumeration's index), def when it has none */
static int32_t i_get(AxControl *c, const char *name, int32_t def)
{
    AxValue v = {0};
    if (ax_member_get(c, name, NULL, 0, &v) < 0 || v.type == AXV_NONE)
        return def;
    return (int32_t)(v.type == AXV_REAL ? (long long)v.r : v.i);
}

GxDraw *gxdraw_create(const int32_t kind, AxControl *c, const GxCtlDef *def, void (*fire)(void *ctl, int32_t event), void *ctl)
{
    GxDraw *g = calloc(1, sizeof(GxDraw));
    g->kind = kind;
    g->c = c;
    g->fire = fire;
    g->ctl = ctl;
    g->mode = 3;
    g->dpi = 96;
    g->auto_size = kind == GXK_PICTURE && i_get(c, "AutoSize", 0) != 0;
    /* its picture: the form's (the .xfm's Picture.Data), or the table's (a form of gxPascal's) */
    if (def->picture != NULL && def->npicture != NULL)
    {
        g->pic = ax_decode_picture(def->picture, (int)*def->npicture, &g->pw, &g->ph);
        if (g->pic != NULL)
            ax_set_picture_rgba(c, g->pic, g->pw, g->ph);
    }
    else
    {
        int w, h;
        const uint32_t *px = ax_picture_pixels(c, &w, &h);
        g->pic = i_copy(px, w, h);
        g->pw = g->pic != NULL ? w : 0;
        g->ph = g->pic != NULL ? h : 0;
    }
    switch (kind)
    {
    case GXK_SHAPE:
        /* VB6's properties, as the form made it (its .xfm's) */
        g->shape = i_get(c, "Shape", 0);
        g->bordercolor = i_get(c, "BorderColor", 0);
        g->borderwidth = i_get(c, "BorderWidth", 1);
        if (g->borderwidth < 1)
            g->borderwidth = 1;
        g->borderstyle = 1;
        g->fillcolor = i_get(c, "FillColor", 0);
        g->fillstyle = i_get(c, "FillStyle", 1);
        g->back = i_get(c, "BackColor", (int32_t)0x80000005);
        g->backstyle = i_get(c, "BackStyle", 0);
        break;
    case GXK_DRIVELIST:
        i_drives(c);
        break;
    case GXK_DIRLIST:
    case GXK_FILELIST:
    {
        AxValue m = {0};
        g->path = i_folder(".");
        if (g->path == NULL)
            g->path = strdup(".");
        if (def->pattern != NULL)
            g->pattern = strdup(def->pattern);
        else if (ax_member_get(c, "Mask", NULL, 0, &m) >= 0 && m.type == AXV_STR && m.s != NULL && m.s[0] != '\0')
            g->pattern = strdup(m.s);
        else
            g->pattern = strdup("*.*");
        if (kind == GXK_DIRLIST)
            i_dirfill(g);
        else
            i_filefill(g);
        break;
    }
    default:
        break;
    }
    return g;
}

GxDraw *gxdraw_form(AxControl *form)
{
    static const GxCtlDef none;
    return gxdraw_create(GXK_PICTURE, form, &none, NULL, NULL);
}

GxDraw *gxdraw_page(AxControl *page)
{
    GxDraw *g = gxdraw_form(page);
    g->mode = 1;
    return g;
}

void gxdraw_dpi(GxDraw *g, int dpi)
{
    g->dpi = dpi;
}

void gxdraw_like(GxDraw *g, const GxDraw *of)
{
    if (g == NULL || of == NULL || g->kind != of->kind)
        return;
    g->shape = of->shape, g->bordercolor = of->bordercolor, g->borderwidth = of->borderwidth, g->borderstyle = of->borderstyle;
    g->fillcolor = of->fillcolor, g->fillstyle = of->fillstyle, g->back = of->back, g->backstyle = of->backstyle;
    g->mode = of->mode, g->sl = of->sl, g->st = of->st, g->sw = of->sw, g->sh = of->sh;
    g->auto_size = of->auto_size;
    if (g->kind == GXK_DIRLIST || g->kind == GXK_FILELIST)
    {
        free(g->path);
        free(g->pattern);
        g->path = strdup(of->path);
        g->pattern = strdup(of->pattern);
        g->hidden = of->hidden, g->system = of->system;
        if (g->kind == GXK_DIRLIST)
            i_dirfill(g);
        else
            i_filefill(g);
    }
}

void gxdraw_destroy(GxDraw **gfx)
{
    GxDraw *g = *gfx;
    if (g == NULL)
        return;
    free(g->path);
    free(g->pattern);
    free(g->pic);
    free(g);
    *gfx = NULL;
}

static int i_is(const char *name, int32_t kind, int32_t want, int32_t nargs, int32_t n, const char *a)
{
    return (kind & want) && nargs == n && gx_ieq(name, a);
}

static int i_given(GxVar v)
{
    return v.vt != GXV_ERROR;
}

static double i_num(AxControl *c, const char *name)
{
    AxValue o = {0};
    if (ax_member_get(c, name, NULL, 0, &o) < 0)
        return 0;
    return o.type == AXV_REAL ? o.r : (double)o.i;
}

/* A scale mode's unit in pixels: twips, points, pixels, characters, inches, millimetres, centimetres, HiMetric; a
 * container's places and sizes are in pixels; 0: the program's own Scale */
static double i_unit(const GxDraw *g, int64_t mode, int across)
{
    static const double units[] = {0, 1 / 15.0, 96 / 72.0, 1, 0, 96, 96 / 25.4, 96 / 2.54, 96 / 2540.0, 1, 1};
    if (mode == 0)
        return across ? i_num(g->c, "ScaleWidth") / g->sw : i_num(g->c, "ScaleHeight") / g->sh;
    return mode == 3 || mode > 8 ? 1 : (mode == 4 ? (across ? 8 : 16) : units[mode]) * g->dpi / 96;
}

static double i_px(const GxDraw *g, double v, int across)      /* a place in its coordinates, in pixels */
{
    return (v - (across ? g->sl : g->st)) * i_unit(g, g->mode, across);
}

double gxdraw_pixels(const GxDraw *g, double v, int across)
{
    return i_px(g, v, across);
}

static double i_units(const GxDraw *g, double px, int across)
{
    double u = i_unit(g, g->mode, across);
    return (u != 0 ? px / u : 0) + (across ? g->sl : g->st);
}

int gxdraw_scaled(const GxDraw *g)
{
    return g != NULL && g->kind == GXK_PICTURE && g->mode != 3;
}

double gxdraw_topx(const GxDraw *g, double v, int across, int size)
{
    return size ? v * fabs(i_unit(g, g->mode, across)) : i_px(g, v, across);
}

double gxdraw_toscale(const GxDraw *g, double px, int across, int size)
{
    double u = fabs(i_unit(g, g->mode, across));
    return !size ? i_units(g, px, across) : u != 0 ? px / u : 0;
}

/* (whole pixels for who reads only those, then both as Singles) */
void gxdraw_mouse(const GxDraw *g, int x, int y, int16_t args[8])
{
    float at[2] = {(float)x, (float)y};
    if (gxdraw_scaled(g))
        at[0] = (float)i_units(g, x, 1), at[1] = (float)i_units(g, y, 0);
    args[2] = (int16_t)x, args[3] = (int16_t)y;
    memcpy(args + 4, at, sizeof(at));
}

/* A point of a graphics method (Step, x, y), in pixels: from CurrentX, CurrentY with Step; x, y missing: there */
static void i_point(GxDraw *g, GxVar *args, double *x, double *y)
{
    int step = gx_v2ll(args[0]) != 0;
    if (step || !i_given(args[1]))
    {
        *x = i_num(g->c, "CurrentX") + (i_given(args[1]) ? gx_v2d(args[1]) * i_unit(g, g->mode, 1) : 0);
        *y = i_num(g->c, "CurrentY") + (i_given(args[2]) ? gx_v2d(args[2]) * i_unit(g, g->mode, 0) : 0);
        return;
    }
    *x = i_px(g, gx_v2d(args[1]), 1);
    *y = i_px(g, gx_v2d(args[2]), 0);
}

static AxValue i_real(double r)
{
    AxValue v = {AXV_REAL, (long long)r, r, NULL};
    return v;
}

/* A value given, or none (AESXCL's default) */
static AxValue i_opt(GxVar v, int real)
{
    AxValue a = {AXV_NONE, 0, 0, NULL};
    if (!i_given(v))
        return a;
    if (real)
        return i_real(gx_v2d(v));
    a.type = AXV_INT, a.i = gx_v2ll(v), a.r = (double)a.i;
    return a;
}

/* AESXCL's answer as VB6's error */
static void i_check(int r)
{
    if (r == AX_MEMBER_BADVALUE)
        gx_err(380);
    if (r < 0)
        gx_err(438);
}

/* ScaleMode, Scale (x1, y1)-(x2, y2), ScaleLeft ... ScaleHeight, ScaleX and ScaleY, CurrentX and CurrentY,
 * TextWidth and TextHeight: in its own coordinates */
static int i_scale_invoke(GxDraw *g, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const char *const parts[] = {"ScaleLeft", "ScaleTop", "ScaleWidth", "ScaleHeight", "CurrentX", "CurrentY", NULL};
    if (i_is(name, kind, GX_GET, nargs, 0, "ScaleMode"))
    {
        *result = gx_vfromi(g->mode, GXV_INTEGER);
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "ScaleMode") || i_is(name, kind, GX_METHOD, nargs, 0, "Scale"))
    {
        /* (0 is what a Scale makes it: the coordinates as they are now, the program's own) */
        int64_t mode = nargs == 1 ? gx_v2ll(args[0]) : 3;
        if (mode < 0 || mode > 7)
            gx_err(380);
        if (mode == 0 && g->mode != 0)
        {
            double w = i_num(g->c, "ScaleWidth") / i_unit(g, g->mode, 1), h = i_num(g->c, "ScaleHeight") / i_unit(g, g->mode, 0);
            g->sw = w > 0 ? w : 1, g->sh = h > 0 ? h : 1;
        }
        else if (mode != 0)
            g->sl = g->st = 0;
        g->mode = (int32_t)mode;
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 4, "Scale"))
    {
        double x1 = gx_v2d(args[0]), y1 = gx_v2d(args[1]), x2 = gx_v2d(args[2]), y2 = gx_v2d(args[3]);
        if (x1 == x2 || y1 == y2)
            gx_err(380);
        g->mode = 0, g->sl = x1, g->st = y1, g->sw = x2 - x1, g->sh = y2 - y1;
        return 1;
    }
    for (int i = 0; parts[i] != NULL; ++i)
    {
        int across = i % 2 == 0;
        if (!gx_ieq(name, parts[i]))
            continue;
        if ((kind & GX_GET) && nargs == 0)
        {
            double v = i < 2 ? (across ? g->sl : g->st) : i >= 4 ? i_units(g, i_num(g->c, parts[i]), across)
                     : g->mode == 0 ? (across ? g->sw : g->sh) : i_num(g->c, parts[i]) / i_unit(g, g->mode, across);
            *result = gx_vfromd(v, GXV_SINGLE);
            return 1;
        }
        if ((kind & GX_LET) && nargs == 1)
        {
            double v = gx_v2d(args[0]);
            if (i >= 4)
            {
                AxValue a = i_real(i_px(g, v, across));
                i_check(ax_member_set(g->c, parts[i], NULL, 0, &a));
                return 1;
            }
            if (i >= 2 && v == 0)
                gx_err(380);
            if (g->mode != 0)
            {
                GxVar zero = gx_vfromi(0, GXV_LONG);
                i_scale_invoke(g, "ScaleMode", GX_LET, 1, &zero, result);
            }
            *(i == 0 ? &g->sl : i == 1 ? &g->st : i == 2 ? &g->sw : &g->sh) = v;
            return 1;
        }
        return 0;
    }
    if ((gx_ieq(name, "ScaleX") || gx_ieq(name, "ScaleY")) && (kind & (GX_GET | GX_METHOD)) && nargs >= 1 && nargs <= 3)
    {
        /* a size from one unit (HiMetric when not given: a Picture's) into another (its own) */
        int across = gx_ieq(name, "ScaleX");
        int64_t from = nargs > 1 && i_given(args[1]) ? gx_v2ll(args[1]) : 8, to = nargs > 2 && i_given(args[2]) ? gx_v2ll(args[2]) : g->mode;
        if (from < 0 || from > 10 || to < 0 || to > 10 || ((from == 0 || to == 0) && g->mode != 0))
            gx_err(5);
        *result = gx_vfromd(gx_v2d(args[0]) * i_unit(g, from, across) / i_unit(g, to, across), GXV_SINGLE);
        return 1;
    }
    if (i_is(name, kind, GX_GET | GX_METHOD, nargs, 1, "TextWidth") || i_is(name, kind, GX_GET | GX_METHOD, nargs, 1, "TextHeight"))
    {
        int across = gx_ieq(name, "TextWidth"), r;
        GxStr s = gx_v2s(args[0]);
        AxValue a = {AXV_STR, 0, 0, gx_cstr(s)}, v = {AXV_NONE, 0, 0, NULL};
        r = ax_member_call(g->c, across ? "TextWidth" : "TextHeight", &a, 1, &v);
        gx_sfree(&s);
        i_check(r);
        *result = gx_vfromd((double)v.i / fabs(i_unit(g, g->mode, across)), GXV_SINGLE);
        return 1;
    }
    return 0;
}

/* What it draws with: AESXCL's, VB6's types */
static int i_pen_invoke(GxDraw *g, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const struct { const char *name; int32_t vt; } t[] = {{"DrawStyle", GXV_INTEGER}, {"DrawMode", GXV_INTEGER}, {"DrawWidth", GXV_INTEGER},
        {"FillStyle", GXV_INTEGER}, {"FillColor", GXV_LONG}, {"AutoRedraw", GXV_BOOLEAN}};
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i)
    {
        AxValue v = {AXV_NONE, 0, 0, NULL};
        if (!gx_ieq(name, t[i].name))
            continue;
        if ((kind & GX_GET) && nargs == 0)
        {
            i_check(ax_member_get(g->c, t[i].name, NULL, 0, &v));
            *result = t[i].vt == GXV_BOOLEAN ? gx_vfromb(GX_B(v.i != 0)) : gx_vfromi((int32_t)v.i, t[i].vt);
            return 1;
        }
        if ((kind & GX_LET) && nargs == 1)
        {
            v.type = t[i].vt == GXV_BOOLEAN ? AXV_BOOL : AXV_INT;
            v.i = t[i].vt == GXV_BOOLEAN ? gx_v2b(args[0]) != 0 : gx_v2ll(args[0]), v.r = (double)v.i;
            i_check(ax_member_set(g->c, t[i].name, NULL, 0, &v));
            return 1;
        }
        return 0;
    }
    return 0;
}

/* PaintPicture picture, x1, y1[, width1, height1[, x2, y2[, width2, height2[, opcode]]]]: the part of the picture at
 * x2, y2 into the rectangle at x1, y1; one of the sizes less than 0 turns it over.  Outside the picture: nothing */
static void i_paintpicture(GxDraw *g, int32_t nargs, GxVar *args)
{
    const i_Pic *p = i_picof(args[0]);
    double v[8], k = g->dpi / 96;           /* x1, y1, width1, height1, x2, y2, width2, height2 in pixels (the last four the picture's) */
    int64_t rop = nargs > 9 && i_given(args[9]) ? gx_v2ll(args[9]) : 0xCC0020;
    int n[8];
    uint32_t *part;
    if (p == NULL || p->px == NULL)
        gx_err(481);
    v[4] = v[5] = 0, v[6] = p->w, v[7] = p->h;
    for (int i = 0; i < 8; ++i)
        if (i < 2)
            v[i] = i_px(g, gx_v2d(args[1 + i]), i == 0);
        else if (1 + i < nargs && i_given(args[1 + i]))
            v[i] = gx_v2d(args[1 + i]) * fabs(i_unit(g, g->mode, i % 2 == 0)) / (i < 4 ? 1 : k);
        else if (i < 4)
            v[i] = (i == 2 ? p->w : p->h) * k;
    for (int i = 0; i < 8; ++i)
    {
        if (!(fabs(v[i]) < 32768))
            gx_err(5);
        n[i] = (int)lround(v[i]);
    }
    if (n[2] == 0 || n[3] == 0 || n[6] == 0 || n[7] == 0)
        return;
    {
        int fx = (n[2] < 0) != (n[6] < 0), fy = (n[3] < 0) != (n[7] < 0), w = abs(n[6]), h = abs(n[7]);
        int sx = n[6] < 0 ? n[4] - w : n[4], sy = n[7] < 0 ? n[5] - h : n[5];
        part = calloc((size_t)w * (size_t)h, sizeof(*part));
        if (part == NULL)
            gx_err(7);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                int px = sx + (fx ? w - 1 - x : x), py = sy + (fy ? h - 1 - y : y);
                if (px >= 0 && py >= 0 && px < p->w && py < p->h)
                    part[(size_t)y * (size_t)w + (size_t)x] = p->px[(size_t)py * (size_t)p->w + (size_t)px];
            }
        ax_surface_paint(g->c, part, w, h, n[2] < 0 ? n[0] + n[2] : n[0], n[3] < 0 ? n[1] + n[3] : n[1], abs(n[2]), abs(n[3]), (uint32_t)rop);
        free(part);
    }
}

static int i_picture_invoke(GxDraw *g, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    AxValue a[8];
    double x, y;
    (void)result;
    if (i_is(name, kind, GX_METHOD, nargs, 4, "PSet"))
    {
        i_point(g, args, &x, &y);
        a[0] = i_real(x), a[1] = i_real(y), a[2] = i_opt(args[3], 0);
        i_check(ax_member_call(g->c, "PSet", a, 3, NULL));
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 8, "Line"))
    {
        /* (Step, x1, y1), (Step, x2, y2): the second from the first; color; 0, B 1, BF 2 */
        double x2, y2;
        AxValue cx;
        i_point(g, args, &x, &y);
        cx = i_real(x);
        ax_member_set(g->c, "CurrentX", NULL, 0, &cx);
        cx = i_real(y);
        ax_member_set(g->c, "CurrentY", NULL, 0, &cx);
        i_point(g, args + 3, &x2, &y2);
        a[0] = i_real(x), a[1] = i_real(y), a[2] = i_real(x2), a[3] = i_real(y2), a[4] = i_opt(args[6], 0), a[5] = i_opt(args[7], 0);
        i_check(ax_member_call(g->c, "Line", a, 6, NULL));
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 8, "Circle"))
    {
        /* (Step, x, y), radius, color, start, end, aspect */
        i_point(g, args, &x, &y);
        a[0] = i_real(x), a[1] = i_real(y), a[2] = i_real(gx_v2d(args[3]) * fabs(i_unit(g, g->mode, 1))), a[3] = i_opt(args[4], 0);
        a[4] = i_opt(args[5], 1), a[5] = i_opt(args[6], 1), a[6] = i_opt(args[7], 1);
        if (a[6].type != AXV_NONE && a[6].r <= 0)
            gx_err(5);
        i_check(ax_member_call(g->c, "Circle", a, 7, NULL));
        return 1;
    }
    if (i_scale_invoke(g, name, kind, nargs, args, result) || i_pen_invoke(g, name, kind, nargs, args, result))
        return 1;
    if (gx_ieq(name, "PaintPicture") && (kind & GX_METHOD) && nargs >= 3 && nargs <= 10)
    {
        i_paintpicture(g, nargs, args);
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "Cls"))
    {
        i_check(ax_member_call(g->c, "Cls", NULL, 0, NULL));
        return 1;
    }
    if (i_is(name, kind, GX_GET | GX_METHOD, nargs, 2, "Point"))
    {
        uint32_t px = ax_surface_point(g->c, (int)lround(i_px(g, gx_v2d(args[0]), 1)), (int)lround(i_px(g, gx_v2d(args[1]), 0)));
        *result = gx_vfromi(px == AX_CLNONE ? -1 : (int32_t)((px & 0xFF) << 16 | (px & 0xFF00) | (px >> 16 & 0xFF)), GXV_LONG);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Image"))
    {
        /* its Picture and what was drawn on it */
        int w, h;
        const uint32_t *px = ax_surface_image(g->c, &w, &h);
        GxObj *p = i_newpic(px, w, h);
        *result = gx_vfromo(p);
        gx_ofree(&p);
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 2, "Print"))
    {
        GxStr s = gx_v2s(args[0]);
        a[0].type = AXV_STR, a[0].s = gx_cstr(s), a[0].i = 0, a[0].r = 0;
        a[1].type = AXV_BOOL, a[1].i = gx_v2b(args[1]) != 0, a[1].r = (double)a[1].i, a[1].s = NULL;
        i_check(ax_member_call(g->c, "Print", a, 2, NULL));
        gx_sfree(&s);
        return 1;
    }
    return 0;
}

/* A Long property kept in *v: Get (1), Let (2) */
static int i_long(const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result, const char *prop, int32_t *v)
{
    if (i_is(name, kind, GX_GET, nargs, 0, prop))
    {
        *result = gx_vfromi(*v, GXV_LONG);
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, prop))
    {
        *v = (int32_t)gx_v2ll(args[0]);
        return 2;
    }
    return 0;
}

static int i_shape_invoke(GxDraw *g, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    static const char *props[] = {"Shape", "BorderColor", "BorderWidth", "BorderStyle", "FillColor", "FillStyle", "BackColor", "BackStyle", NULL};
    int32_t *vals[8] = {&g->shape, &g->bordercolor, &g->borderwidth, &g->borderstyle, &g->fillcolor, &g->fillstyle, &g->back, &g->backstyle};
    for (int i = 0; props[i] != NULL; ++i)
    {
        int32_t was = *vals[i];
        int r = i_long(name, kind, nargs, args, result, props[i], vals[i]);
        if (r == 0)
            continue;
        if (r == 2)
        {
            int32_t v = *vals[i];
            AxValue a = {AXV_INT, 0, 0, NULL};
            /* Shape 0-5, BorderWidth 1 up, BorderStyle 0-6 (1-6 solid here), FillStyle 0-7 (2-7 solid), BackStyle 0-1 */
            if ((i == 0 && (v < 0 || v > 5)) || (i == 2 && v < 1) || (i == 3 && (v < 0 || v > 6)) || (i == 5 && (v < 0 || v > 7)) || (i == 7 && (v < 0 || v > 1)))
            {
                *vals[i] = was;
                gx_err(380);
            }
            if (i == 5 && v > 1)
                *vals[i] = 0;
            /* AESXCL's TShape draws it (BorderStyle 0: no border, as BorderWidth 0) */
            a.i = i == 3 ? (v ? g->borderwidth : 0) : *vals[i];
            a.r = (double)a.i;
            ax_member_set(g->c, i == 3 ? "BorderWidth" : props[i], NULL, 0, &a);
        }
        return 1;
    }
    return 0;
}

/* A new Path: 0 when it is the same folder; error 76 when there is no such folder */
static int i_newpath(GxDraw *g, GxVar v)
{
    GxStr s = gx_v2s(v);
    char *f = i_folder(gx_cstr(s));
    gx_sfree(&s);
    if (f == NULL)
        gx_err(76);
    if (g->path != NULL && i_nocase(f, g->path) == 0)
    {
        free(f);
        return 0;
    }
    free(g->path);
    g->path = f;
    return 1;
}

static void i_setstr(GxVar *result, const char *s)
{
    GxStr str = gx_snew(s, (int32_t)strlen(s));
    *result = gx_vfroms(str);
    gx_sfree(&str);
}

/* ListIndex = i of a list whose ListIndex 0 is row first: VB6's Click */
static void i_listindex(GxDraw *g, GxVar v, int32_t lo, int32_t first)
{
    int64_t i = gx_v2ll(v);
    if (i < lo || i + first >= (int64_t)ax_items_count(g->c))
        gx_err(380);
    if (i + first >= 0)
        ax_set_item_index(g->c, (int)(i + first));
    g->fire(g->ctl, GXE_CLICK);
}

/* A folder list: Path, List (full paths; -1 Path, -2 the folder above ...), ListCount (Path's folders), ListIndex,
 * Refresh */
static int i_dir_invoke(GxDraw *g, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int32_t count = ax_items_count(g->c) - g->cur - 1;
    if (i_is(name, kind, GX_GET, nargs, 0, "Path"))
    {
        i_setstr(result, g->path);
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "Path"))
    {
        int changed = i_newpath(g, args[0]);
        i_dirfill(g);
        if (changed)
            g->fire(g->ctl, GXE_CHANGE);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "ListCount"))
    {
        *result = gx_vfromi(count, GXV_LONG);
        return 1;
    }
    if ((kind & (GX_GET | GX_METHOD)) && nargs == 1 && gx_ieq(name, "List"))
    {
        int64_t i = gx_v2ll(args[0]);
        GxStr s;
        if (i < -(int64_t)g->cur - 1 || i >= count)
            gx_err(381);
        s = i_rowpath(g, (int)(i + g->cur + 1));
        *result = gx_vfroms(s);
        gx_sfree(&s);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "ListIndex"))
    {
        int s = ax_item_index(g->c);
        *result = gx_vfromi(s < 0 ? -1 : s - g->cur - 1, GXV_LONG);
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "ListIndex"))
    {
        i_listindex(g, args[0], -g->cur - 1, g->cur + 1);
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "Refresh"))
    {
        i_dirfill(g);
        return 1;
    }
    return 0;
}

/* A file list: Path, Pattern, FileName, List, ListCount, ListIndex, Selected, Hidden, System, Refresh */
static int i_file_invoke(GxDraw *g, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    int32_t count = ax_items_count(g->c);
    if (i_is(name, kind, GX_GET, nargs, 0, "Path"))
    {
        i_setstr(result, g->path);
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "Path"))
    {
        int changed = i_newpath(g, args[0]);
        i_filefill(g);
        if (changed)
            g->fire(g->ctl, GXE_PATHCHANGE);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Pattern"))
    {
        i_setstr(result, g->pattern);
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "Pattern"))
    {
        GxStr s = gx_v2s(args[0]);
        int changed = strcmp(gx_cstr(s), g->pattern) != 0;
        free(g->pattern);
        g->pattern = strdup(gx_cstr(s)[0] != '\0' ? gx_cstr(s) : "*.*");
        gx_sfree(&s);
        i_filefill(g);
        if (changed)
            g->fire(g->ctl, GXE_PATTERNCHANGE);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "FileName"))
    {
        int s = ax_item_index(g->c);
        i_setstr(result, s >= 0 ? ax_item(g->c, s) : "");
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "FileName"))
    {
        /* "c:\dir\*.txt": Path and Pattern; "name.txt": that file chosen */
        GxStr s = gx_v2s(args[0]);
        const char *t = gx_cstr(s), *base = t, *c;
        for (c = t; *c != '\0'; ++c)
            if (*c == '\\' || *c == '/' || (*c == ':' && c == t + 1))
                base = c + 1;
        if (base != t)
        {
            GxStr dir = gx_snew(t, (int32_t)(base - t));
            GxVar v = gx_vfroms(dir);
            int changed = i_newpath(g, v);
            gx_vfree(&v);
            gx_sfree(&dir);
            i_filefill(g);
            if (changed)
                g->fire(g->ctl, GXE_PATHCHANGE);
        }
        if (strchr(base, '*') != NULL || strchr(base, '?') != NULL)
        {
            int changed = strcmp(base, g->pattern) != 0;
            free(g->pattern);
            g->pattern = strdup(base);
            i_filefill(g);
            if (changed)
                g->fire(g->ctl, GXE_PATTERNCHANGE);
        }
        else
        {
            count = ax_items_count(g->c);
            for (int32_t i = 0; i < count; ++i)
                if (i_nocase(ax_item(g->c, i), base) == 0)
                {
                    ax_set_item_index(g->c, i);
                    break;
                }
        }
        gx_sfree(&s);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "ListCount"))
    {
        *result = gx_vfromi(count, GXV_LONG);
        return 1;
    }
    if ((kind & (GX_GET | GX_METHOD)) && nargs == 1 && gx_ieq(name, "List"))
    {
        int64_t i = gx_v2ll(args[0]);
        if (i < 0 || i >= count)
            gx_err(381);
        i_setstr(result, ax_item(g->c, (int)i));
        return 1;
    }
    if ((kind & (GX_GET | GX_METHOD)) && nargs == 1 && gx_ieq(name, "Selected"))
    {
        int64_t i = gx_v2ll(args[0]);
        if (i < 0 || i >= count)
            gx_err(381);
        *result = gx_vfromb(ax_item_index(g->c) == (int)i ? -1 : 0);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "ListIndex"))
    {
        int s = ax_item_index(g->c);
        *result = gx_vfromi(s < 0 ? -1 : s, GXV_LONG);
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "ListIndex"))
    {
        i_listindex(g, args[0], -1, 0);
        return 1;
    }
    if (i_is(name, kind, GX_GET, nargs, 0, "Hidden") || i_is(name, kind, GX_GET, nargs, 0, "System"))
    {
        *result = gx_vfromb((gx_ieq(name, "Hidden") ? g->hidden : g->system) ? -1 : 0);
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "Hidden") || i_is(name, kind, GX_LET, nargs, 1, "System"))
    {
        *(gx_ieq(name, "Hidden") ? &g->hidden : &g->system) = gx_v2b(args[0]) != 0;
        i_filefill(g);
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "Refresh"))
    {
        i_filefill(g);
        return 1;
    }
    return 0;
}

static int i_drive_invoke(GxDraw *g, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result, int *change)
{
    if (i_is(name, kind, GX_GET, nargs, 0, "Drive"))
    {
        int s = ax_item_index(g->c);
        i_setstr(result, s >= 0 ? ax_item(g->c, s) : "");
        return 1;
    }
    if (i_is(name, kind, GX_LET, nargs, 1, "Drive"))
    {
        /* "d", "D:", "d: [DATA]": the drive by its letter; Linux: the file system a path is on */
        GxStr s = gx_v2s(args[0]);
        const char *t = gx_cstr(s);
        int i, n = ax_items_count(g->c);
#if defined(_WIN32)
        char want = (char)(t[0] >= 'A' && t[0] <= 'Z' ? t[0] - 'A' + 'a' : t[0]);
        for (i = 0; i < n; ++i)
            if (ax_item(g->c, i)[0] == want && want != '\0')
                break;
#else
        int best = n;
        size_t blen = 0;
        for (i = 0; i < n; ++i)
        {
            const char *m = ax_item(g->c, i);
            size_t len = strlen(m);
            if (strncmp(t, m, len) == 0 && (len == 1 || t[len] == '/' || t[len] == '\0') && len >= blen)
                best = i, blen = len;
        }
        i = best;
#endif
        gx_sfree(&s);
        if (i == n)
            gx_err(68);
        if (i != ax_item_index(g->c))
        {
            ax_set_item_index(g->c, i);
            *change = 1;
        }
        return 1;
    }
    if (i_is(name, kind, GX_METHOD, nargs, 0, "Refresh"))
    {
        i_drives(g->c);
        return 1;
    }
    return 0;
}

int gxdraw_invoke(GxDraw *g, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result, int *change)
{
    /* Picture: a picture box's and an image's */
    if ((g->kind == GXK_PICTURE || g->kind == GXK_IMAGEVIEW) && i_is(name, kind, GX_GET, nargs, 0, "Picture"))
    {
        GxObj *p = i_newpic(g->pic, g->pw, g->ph);
        *result = gx_vfromo(p);
        gx_ofree(&p);
        return 1;
    }
    if ((g->kind == GXK_PICTURE || g->kind == GXK_IMAGEVIEW) && (kind & (GX_LET | GX_SET)) && nargs == 1 && gx_ieq(name, "Picture"))
    {
        const i_Pic *p = i_picof(args[0]);
        free(g->pic);
        g->pic = p != NULL ? i_copy(p->px, p->w, p->h) : NULL;
        g->pw = g->pic != NULL ? p->w : 0;
        g->ph = g->pic != NULL ? p->h : 0;
        ax_set_picture_rgba(g->c, g->pic, g->pw, g->ph);
        if (g->auto_size && g->pic != NULL)
            ax_set_bounds(g->c, ax_left(g->c), ax_top(g->c), g->pw, g->ph);
        return 1;
    }
    if (g->kind == GXK_PICTURE && g->fire != NULL && (i_is(name, kind, GX_GET, nargs, 0, "AutoSize") || i_is(name, kind, GX_LET, nargs, 1, "AutoSize")))
    {
        /* as big as its Picture, now and when it has another */
        if (nargs == 0)
        {
            *result = gx_vfromb(GX_B(g->auto_size));
            return 1;
        }
        g->auto_size = gx_v2b(args[0]) != 0;
        if (g->auto_size && g->pic != NULL)
            ax_set_bounds(g->c, ax_left(g->c), ax_top(g->c), g->pw, g->ph);
        return 1;
    }
    switch (g->kind)
    {
    case GXK_PICTURE:
        return i_picture_invoke(g, name, kind, nargs, args, result);
    case GXK_SHAPE:
        return i_shape_invoke(g, name, kind, nargs, args, result);
    case GXK_DRIVELIST:
        return i_drive_invoke(g, name, kind, nargs, args, result, change);
    case GXK_DIRLIST:
        return i_dir_invoke(g, name, kind, nargs, args, result);
    case GXK_FILELIST:
        return i_file_invoke(g, name, kind, nargs, args, result);
    default:
        return 0;
    }
}
