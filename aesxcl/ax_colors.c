/* AESXCL (B14a): colour schemes -- NAME.colors, `key = value` as a GemX .theme: `label`, `dark = yes|no`, and
 * #rrggbb colours for the editor (editor.ground, .ink, .caret, .caretline, .selection, .margin, .margin-ink), its
 * syntax (syntax.comment, .keyword, .type, .string, .number, .preprocessor, .operator, .error) and a terminal
 * (term.ground, .ink, .cursor, .selection, term.color0 .. term.color15).  A key left out follows the theme, so the
 * scheme "theme" is an empty file.  The built-in ones (sdk\share\colors, compiled in by its builtin.py) are there
 * with no files; a file of the same name found in a folder overrides one.  Folders searched, in order: those the
 * program added (ax_colors_add_dir), the person's (~/.config/gemx/colors), the system's (/System/GEM/share/colors),
 * the SDK's beside the program (share/colors, ../share/colors).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32) && !defined(AESXCL_TOS) && !defined(__EMSCRIPTEN__)
#include <unistd.h>
#define AX_COLORS_SELF 1                    /* the program's own path: /proc/self/exe */
#endif
#include "ax_int.h"
#include "look.h"
#include "ax_colors_builtin.h"

#ifdef _WIN32                               /* (windows.h clashes with vdi.h) */
__declspec(dllimport) unsigned long __stdcall GetModuleFileNameA(void *module, char *name, unsigned long size);
#define AX_COLORS_SELF 1
#endif

#define NBUILTIN ((int)(sizeof(BUILTIN) / sizeof(BUILTIN[0])))
#define MAXKEYS 48
#define MAXDIRS 8

struct scheme {
    char name[64], label[64];
    int dark;                               /* 1 yes, 0 no, -1 not said */
    int n;
    struct { char key[32]; uint32_t rgb; } k[MAXKEYS];
};

static char *g_added[MAXDIRS];
static int g_nadded;
static struct scheme *g_cache[8];           /* (read again after ax_colors_reload) */
static char **g_list;

static int same(const char *a, const char *b)       /* case ignored */
{
    for (; *a && *b; a++, b++)
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
    return *a == *b;
}

static int is_path(const char *s)
{
    size_t n = strlen(s);
    return strchr(s, '/') || strchr(s, '\\') || (n > 7 && same(s + n - 7, ".colors"));
}

static int exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f)
        fclose(f);
    return f != NULL;
}

/* the folders searched, in order */
static int dirs(char out[][300], int max)
{
    int n = 0;
    for (int i = 0; i < g_nadded && n < max; i++)
        snprintf(out[n++], 300, "%s", g_added[i]);
#if !defined(_WIN32) && !defined(AESXCL_TOS) && !defined(__EMSCRIPTEN__)
    const char *home = getenv("HOME");
    if (home && *home && n < max)
        snprintf(out[n++], 300, "%s/.config/gemx/colors", home);
    if (n < max)
        snprintf(out[n++], 300, "/System/GEM/share/colors");
#endif
#ifdef AX_COLORS_SELF
    char self[260] = "";
#ifdef _WIN32
    unsigned long got = GetModuleFileNameA(NULL, self, sizeof(self));
    if (got == 0 || got >= sizeof(self))
        self[0] = 0;
#else
    ssize_t got = readlink("/proc/self/exe", self, sizeof(self) - 1);
    self[got > 0 ? got : 0] = 0;
#endif
    char *slash = strrchr(self, '/'), *bs = strrchr(self, '\\');
    if (bs > slash)
        slash = bs;
    if (slash) {
        *slash = 0;
        if (n < max)
            snprintf(out[n++], 300, "%s/share/colors", self);
        if (n < max)
            snprintf(out[n++], 300, "%s/../share/colors", self);
    }
#endif
    return n;
}

static void parse(const char *text, struct scheme *s)
{
    s->label[0] = 0, s->dark = -1, s->n = 0;
    while (*text) {
        const char *end = strchr(text, '\n');
        size_t len = end ? (size_t)(end - text) : strlen(text);
        char line[256];
        snprintf(line, sizeof(line), "%.*s", (int)(len < 255 ? len : 255), text);
        text += len + (end != NULL);
        char *p = line;
        while (isspace((unsigned char)*p))
            p++;
        char *eq = strchr(p, '=');
        if (*p == '#' || *p == ';' || !eq)
            continue;
        char *k = p, *v = eq + 1, *ke = eq;
        while (ke > k && isspace((unsigned char)ke[-1]))
            ke--;
        *ke = 0;
        while (isspace((unsigned char)*v))
            v++;
        char *ve = v + strlen(v);
        while (ve > v && isspace((unsigned char)ve[-1]))
            *--ve = 0;
        if (same(k, "label")) {
            char *c = strstr(v, " #");      /* (a comment after it) */
            if (c)
                *c = 0;
            snprintf(s->label, sizeof(s->label), "%s", v);
        } else if (same(k, "dark"))
            s->dark = same(v, "yes") || same(v, "true") || same(v, "1") || same(v, "on");
        else if (*v == '#' && s->n < MAXKEYS) {
            int digits = 0;
            while (isxdigit((unsigned char)v[1 + digits]))
                digits++;
            unsigned long x = strtoul(v + 1, NULL, 16);
            if (digits == 3)                /* #rgb */
                x = ((x & 0xF00) << 12 | (x & 0xF00) << 8) | ((x & 0xF0) << 8 | (x & 0xF0) << 4) |
                    ((x & 0xF) << 4 | (x & 0xF));
            else if (digits != 6)
                continue;
            snprintf(s->k[s->n].key, sizeof(s->k[0].key), "%s", k);
            s->k[s->n++].rgb = (uint32_t)x & 0xFFFFFF;
        }
    }
}

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    char *buf = malloc(16384);
    size_t n = buf ? fread(buf, 1, 16383, f) : 0;
    fclose(f);
    if (buf)
        buf[n] = 0;
    return buf;
}

/* a scheme's file: name a path, or name.colors in the folders; 1 found */
static int find_file(const char *name, char *path, int room)
{
    if (is_path(name)) {
        snprintf(path, (size_t)room, "%s", name);
        return exists(path);
    }
    char d[MAXDIRS + 4][300];
    int n = dirs(d, MAXDIRS + 4);
    for (int i = 0; i < n; i++) {
        snprintf(path, (size_t)room, "%s/%s.colors", d[i], name);
        if (exists(path))
            return 1;
    }
    return 0;
}

static const struct scheme *load(const char *name)
{
    if (!name || !*name)
        return NULL;
    for (int i = 0; i < (int)(sizeof(g_cache) / sizeof(g_cache[0])); i++)
        if (g_cache[i] && same(g_cache[i]->name, name))
            return g_cache[i];
    char path[320];
    char *text = NULL;
    const char *src = NULL;
    if (find_file(name, path, sizeof(path)))
        src = text = read_file(path);
    if (!src && !is_path(name))
        for (int i = 0; i < NBUILTIN; i++)
            if (same(BUILTIN[i].name, name))
                src = BUILTIN[i].text;
    if (!src)
        return NULL;
    struct scheme *s = calloc(1, sizeof(*s));
    if (!s) {
        free(text);
        return NULL;
    }
    snprintf(s->name, sizeof(s->name), "%s", name);
    parse(src, s);
    free(text);
    int slot = 0;                           /* a free slot, else the first */
    for (int i = 0; i < (int)(sizeof(g_cache) / sizeof(g_cache[0])); i++)
        if (!g_cache[i]) {
            slot = i;
            break;
        }
    free(g_cache[slot]);
    g_cache[slot] = s;
    return s;
}

void ax_colors_reload(void)
{
    for (int i = 0; i < (int)(sizeof(g_cache) / sizeof(g_cache[0])); i++)
        free(g_cache[i]), g_cache[i] = NULL;
}

void ax_colors_add_dir(const char *dir)
{
    if (!dir || !*dir || g_nadded >= MAXDIRS)
        return;
    for (int i = 0; i < g_nadded; i++)
        if (strcmp(g_added[i], dir) == 0)
            return;
    /* (searched before those already added: the last added the first) */
    memmove(g_added + 1, g_added, (size_t)g_nadded * sizeof(*g_added));
    g_added[0] = strdup(dir);
    g_nadded++;
    ax_colors_reload();
}

static int listed(char **l, int n, const char *name)
{
    for (int i = 0; i < n; i++)
        if (same(l[i], name))
            return 1;
    return 0;
}

const char *const *ax_colors_list(void)
{
    if (g_list) {
        for (char **p = g_list; *p; p++)
            free(*p);
        free(g_list);
    }
    int cap = NBUILTIN + 16, n = 0;
    g_list = malloc((size_t)(cap + 1) * sizeof(*g_list));
    if (!g_list)
        return NULL;
    for (int i = 0; i < NBUILTIN; i++)     /* ("theme" itself not listed: the theme's choice is NULL) */
        if (!same(BUILTIN[i].name, "theme"))
            g_list[n++] = strdup(BUILTIN[i].name);
    char d[MAXDIRS + 4][300];
    int nd = dirs(d, MAXDIRS + 4);
    for (int i = 0; i < nd; i++) {
        DIR *dp = opendir(d[i]);
        if (!dp)
            continue;
        struct dirent *e;
        while ((e = readdir(dp)) != NULL) {
            size_t len = strlen(e->d_name);
            if (len <= 7 || !same(e->d_name + len - 7, ".colors"))
                continue;
            char stem[64];
            snprintf(stem, sizeof(stem), "%.*s", (int)(len - 7 < 63 ? len - 7 : 63), e->d_name);
            if (listed(g_list, n, stem) || same(stem, "theme"))
                continue;
            if (n == cap) {
                char **m = realloc(g_list, (size_t)(cap * 2 + 1) * sizeof(*g_list));
                if (!m)
                    break;
                g_list = m, cap *= 2;
            }
            g_list[n++] = strdup(stem);
        }
        closedir(dp);
    }
    g_list[n] = NULL;
    return (const char *const *)g_list;
}

const char *ax_colors_label(const char *scheme)
{
    const struct scheme *s = load(scheme);
    return s && s->label[0] ? s->label : scheme ? scheme : "";
}

int ax_colors_dark(const char *scheme)
{
    const struct scheme *s = load(scheme);
    return s && s->dark > 0;
}

int ax_colors_exists(const char *scheme)
{
    return load(scheme) != NULL;
}

int ax_colors_get(const char *scheme, const char *key, uint32_t *rgb)
{
    const struct scheme *s = load(scheme);
    if (!s || !key)
        return 0;
    for (int i = 0; i < s->n; i++)
        if (same(s->k[i].key, key)) {
            if (rgb)
                *rgb = s->k[i].rgb;
            return 1;
        }
    return 0;
}

/* the scheme the theme chose (GemX's THEME.INF `colors =`, B14b), NULL none */
const char *ax_colors_theme(void)
{
#ifdef THEME_HAS_COLORS
    const struct theme *t = look();
    return t && t->colors[0] ? t->colors : NULL;
#else
    return NULL;
#endif
}
