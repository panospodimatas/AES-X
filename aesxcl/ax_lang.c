/* AESXCL (A6d): languages -- a program's words by id, the GemX apps' packs as they are: the English in a .msg
 * (NAppGUI's: "TXT_OPEN_DOTS  Open...", C comments), each other language a gettext .po whose msgid is the id
 * (po/el.po: msgid "TXT_OPEN_DOTS", msgstr "Άνοιγμα...").  The language is the system's (LC_ALL, LC_MESSAGES, LANG;
 * else Windows's) or the program's (ax_set_language), changed while it runs: the packs read again, each form's
 * words from its .xfm translated again (their ids "Form1.Button1.Caption"), then each form's OnLanguageChange
 * (what the program made in code).  A translation whose printf conversions are not its English's is not used, so
 * any word may be a format.  AESXCL's own words (a message dialog's buttons) are the system's (Windows: user32's).
 * The words never move once read: what ax_tr gave stays valid, whatever language comes after.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#ifdef _WIN32
int ax_win_locale(char *out, int room);    /* ax_lang_win.c */
int ax_win_mb_word(int i, char *out, int room);
int ax_win_ui_locale(char *out, int room);
#endif

/* ---- the words: never freed (a pointer ax_tr gave stays good) ------------------------------------------------- */

static char *keep(const char *s, size_t n)
{
    static char *block;
    static size_t left;
    if (n + 1 > left) {
        size_t sz = n + 1 > 16384 ? n + 1 : 16384;
        block = malloc(sz);
        if (!block)
            return "";
        left = sz;
    }
    char *r = block;
    memcpy(r, s, n);
    r[n] = 0;
    block += n + 1, left -= n + 1;
    return r;
}

struct word {
    const char *id, *en, *tr;       /* tr: the language's, NULL none */
    signed char ok;                 /* tr's formats checked: 1 the English's, 0 not (not used), -1 not yet */
    int next;                       /* the hash's chain */
};
static struct word *g_w;
static int g_nw, g_capw, g_hash[1024];
static char g_lang[32] = "en";      /* the language in effect */
static int g_lang_set;              /* chosen (the system's at first) */
static char *g_dirs[16];
static int g_ndirs;

static unsigned hash_of(const char *s)
{
    unsigned h = 2166136261u;
    for (; *s; s++)
        h = (h ^ (unsigned char)tolower((unsigned char)*s)) * 16777619u;
    return h & 1023;
}

static int ieq(const char *a, const char *b)
{
    for (; *a && tolower((unsigned char)*a) == tolower((unsigned char)*b); a++, b++)
        ;
    return tolower((unsigned char)*a) == tolower((unsigned char)*b);
}

static struct word *find(const char *id, int make)
{
    if (!g_nw)
        memset(g_hash, 0xff, sizeof(g_hash));
    unsigned h = hash_of(id);
    for (int i = g_hash[h]; i >= 0; i = g_w[i].next)
        if (ieq(g_w[i].id, id))
            return &g_w[i];
    if (!make)
        return NULL;
    if (g_nw == g_capw) {
        int cap = g_capw ? g_capw * 2 : 256;
        struct word *w = realloc(g_w, (size_t)cap * sizeof(*w));
        if (!w)
            return NULL;
        g_w = w, g_capw = cap;
    }
    struct word *w = &g_w[g_nw];
    memset(w, 0, sizeof(*w));
    w->id = keep(id, strlen(id));
    w->ok = -1;
    w->next = g_hash[h];
    g_hash[h] = g_nw++;
    return w;
}

static void set_en(const char *id, const char *en, size_t n)
{
    struct word *w = find(id, 1);
    if (w && (!w->en || strncmp(w->en, en, n) || w->en[n])) {
        w->en = keep(en, n);
        w->ok = -1;
    }
}

void ax_lang_add(const char *id, const char *english)
{
    if (id && *id && english)
        set_en(id, english, strlen(english));
}

/* ---- printf formats: a translation's conversions are its English's, in order ---------------------------------- */

/* the next conversion from *p ("%-8.2f" -> "f", "%ld" -> "ld"; "%%" none); 0 no more; -1 one never allowed (%n) */
static int next_conv(const char **p, char *out, size_t room)
{
    const char *s = *p;
    while ((s = strchr(s, '%')) != NULL) {
        const char *q = s + 1;
        if (*q == '%') {
            s = q + 1;
            continue;
        }
        while (*q && strchr("-+ #0'", *q))
            q++;
        while (isdigit((unsigned char)*q) || *q == '*' || *q == '.' || *q == '$')
            q++;
        const char *len = q;
        while (*q && strchr("hlLqjzt", *q))
            q++;
        if (*q && strchr("diouxXeEfFgGaAcsp", *q)) {
            size_t n = (size_t)(q - len) + 1;
            if (n >= room)
                n = room - 1;
            memcpy(out, len, n);
            out[n] = 0;
            if (strchr(out, 'i'))           /* (%i is %d) */
                *strchr(out, 'i') = 'd';
            for (const char *d = s + 1; d < len; d++)
                if (*d == '$' || *d == '*') /* (a numbered or starred argument: only as the English has it) */
                    out[0] = '$';
            *p = q + 1;
            return 1;
        }
        if (*q == 'n')
            return -1;
        s = q;
    }
    return 0;
}

static int same_formats(const char *en, const char *tr)
{
    const char *a = en ? en : "", *b = tr;
    for (;;) {
        char x[8], y[8];
        int ra = next_conv(&a, x, sizeof(x)), rb = next_conv(&b, y, sizeof(y));
        if (rb < 0 || ra != rb)
            return 0;
        if (!ra)
            return 1;
        if (strcmp(x, y) || x[0] == '$')
            return 0;
    }
}

static int usable(struct word *w)
{
    if (!w->tr)
        return 0;
    if (w->ok < 0)
        w->ok = (signed char)same_formats(w->en, w->tr);
    return w->ok;
}

int ax_lang_rejected(void)
{
    int n = 0;
    for (int i = 0; i < g_nw; i++)
        if (g_w[i].tr && !usable(&g_w[i]))
            n++;
    return n;
}

static void normalise(const char *in, char *out, size_t room);

/* ---- AESXCL's own words: the system's ------------------------------------------------------------------------- */

static const char *system_word(const char *id)
{
#ifdef _WIN32
    static const char *const ids[] = { "AX_OK", "AX_CANCEL", "AX_ABORT", "AX_RETRY", "AX_IGNORE", "AX_YES", "AX_NO",
                                       "AX_CLOSE", "AX_HELP" };
    static const char *cache[9];
    static char lang[32];
    if (strcmp(lang, g_lang)) {             /* (the system's words only in the system's language) */
        memset(cache, 0, sizeof(cache));
        snprintf(lang, sizeof(lang), "%s", g_lang);
    }
    for (int i = 0; i < 9; i++)
        if (!strcmp(ids[i], id)) {
            if (cache[i])
                return cache[i];
            char ui[96], sys[32];             /* (user32's words are in Windows's display language) */
            if (!ax_win_ui_locale(ui, sizeof(ui)))
                return NULL;
            normalise(ui, sys, sizeof(sys));
            size_t k = strcspn(sys, "_");
            if (strcmp(sys, g_lang) && (strncmp(sys, g_lang, k) || (g_lang[k] && g_lang[k] != '_')))
                return NULL;
            char u[64];
            if (!ax_win_mb_word(i, u, sizeof(u)))
                return NULL;
            return cache[i] = keep(u, strlen(u));
        }
#else
    (void)id;
#endif
    return NULL;
}

static const struct { const char *id, *en; } g_own[] = {
    { "AX_OK", "OK" }, { "AX_CANCEL", "Cancel" }, { "AX_ABORT", "&Abort" }, { "AX_RETRY", "&Retry" },
    { "AX_IGNORE", "&Ignore" }, { "AX_YES", "&Yes" }, { "AX_NO", "&No" }, { "AX_CLOSE", "&Close" }, { "AX_HELP", "&Help" },
    { "AX_ALL", "&All" }, { "AX_YES_TO_ALL", "Yes to &All" }, { "AX_NO_TO_ALL", "N&o to All" },
    /* a task dialog's, where it isn't Windows' */
    { "AX_SEE_DETAILS", "See details" }, { "AX_HIDE_DETAILS", "Hide details" },
    /* the program's menu, first in GEM's bar (ax_menu.c) */
    { "AX_ABOUT_APP", "About %s..." }, { "AX_QUIT_APP", "Quit %s" },
    /* the find and replace dialogs' (English, else a program's pack) */
    { "AX_FIND_TITLE", "Find" }, { "AX_REPLACE_TITLE", "Replace" }, { "AX_FIND_WHAT", "Fi&nd what:" },
    { "AX_REPLACE_WITH", "Re&place with:" }, { "AX_WHOLE_WORD", "Match &whole word only" },
    { "AX_MATCH_CASE", "Match &case" }, { "AX_DIRECTION", "Direction" }, { "AX_UP", "&Up" }, { "AX_DOWN", "&Down" },
    { "AX_FIND_NEXT", "&Find Next" }, { "AX_REPLACE", "&Replace" }, { "AX_REPLACE_ALL", "Replace &All" },
    /* a file dialog's questions, where the system's asks none */
    { "AX_OVERWRITE", "%s\nis there already. Replace it?" }, { "AX_NO_FILE", "%s\nis not there." },
    /* the print dialog's (A13 V6) */
    { "AX_PRINT", "Print" }, { "AX_PRINTER", "Printer:" }, { "AX_PRINT_ALL", "&All" },
    { "AX_PRINT_SELECTION", "&Selection" }, { "AX_PRINT_PAGES", "&Pages" }, { "AX_PRINT_COPIES", "Copies:" },
    { "AX_PRINT_LANDSCAPE", "&Landscape" }, { "AX_PRINT_PAPER", "Paper:" },
};

/* ---- the words asked for --------------------------------------------------------------------------------------- */

static void ensure(void)                    /* the system's language, until the program chooses one */
{
    if (!g_lang_set) {
        g_lang_set = 1;
        snprintf(g_lang, sizeof(g_lang), "%s", ax_system_language());
    }
}

const char *ax_tr(const char *id)
{
    ensure();
    if (!id)
        return "";
    struct word *w = find(id, 0);
    if (w && usable(w))
        return w->tr;
    if (!strncmp(id, "AX_", 3)) {
        const char *s = system_word(id);
        if (s)
            return s;
        for (size_t i = 0; i < sizeof(g_own) / sizeof(g_own[0]); i++)
            if (!strcmp(g_own[i].id, id))
                return w && w->en ? w->en : g_own[i].en;
    }
    return w && w->en ? w->en : id;
}

/* ---- the languages ---------------------------------------------------------------------------------------------- */

/* "el_GR.UTF-8@euro" -> "el_GR"; "C", "POSIX" -> "en" */
static void normalise(const char *in, char *out, size_t room)
{
    size_t n = 0;
    for (; in && in[n] && in[n] != '.' && in[n] != '@' && in[n] != ':' && n + 1 < room; n++)
        out[n] = in[n] == '-' ? '_' : in[n];
    out[n] = 0;
    if (!n || !strcmp(out, "C") || !strcmp(out, "POSIX"))
        snprintf(out, room, "en");
    for (size_t i = 0; out[i] && out[i] != '_'; i++)
        out[i] = (char)tolower((unsigned char)out[i]);
}

const char *ax_system_language(void)
{
    static char lang[32];
    const char *names[] = { "LC_ALL", "LC_MESSAGES", "LANG" };
    for (int i = 0; i < 3; i++) {
        const char *v = getenv(names[i]);
        if (v && *v) {
            normalise(v, lang, sizeof(lang));
            return lang;
        }
    }
#ifdef _WIN32
    char a[96];
    if (ax_win_locale(a, sizeof(a))) {
        normalise(a, lang, sizeof(lang));
        return lang;
    }
#endif
    snprintf(lang, sizeof(lang), "en");
    return lang;
}

const char *ax_language(void)
{
    ensure();
    return g_lang;
}

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *t = malloc((size_t)(n > 0 ? n : 0) + 1);
    size_t got = t ? fread(t, 1, (size_t)(n > 0 ? n : 0), f) : 0;
    fclose(f);
    if (t)
        t[got] = 0;
    return t;
}

/* a .msg: "ID   English" a line each, C comments; the number of words */
static int read_msg(const char *text)
{
    int n = 0;
    const char *p = text;
    if (!strncmp(p, "\xEF\xBB\xBF", 3))
        p += 3;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
            p++;
        if (p[0] == '/' && p[1] == '*') {
            const char *e = strstr(p + 2, "*/");
            p = e ? e + 2 : p + strlen(p);
            continue;
        }
        if (p[0] == '/' && p[1] == '/') {
            p += strcspn(p, "\n");
            continue;
        }
        const char *id = p;
        while (*p && (isalnum((unsigned char)*p) || *p == '_' || *p == '.'))
            p++;
        size_t idn = (size_t)(p - id);
        const char *eol = p + strcspn(p, "\r\n");
        if (!idn) {
            p = eol;
            continue;
        }
        while (p < eol && (*p == ' ' || *p == '\t'))
            p++;
        const char *e = eol;
        while (e > p && (e[-1] == ' ' || e[-1] == '\t'))
            e--;
        char key[128];
        snprintf(key, sizeof(key), "%.*s", (int)(idn < 127 ? idn : 127), id);
        set_en(key, p, (size_t)(e - p));
        n++;
        p = eol;
    }
    return n;
}

/* a .po's quoted string from p, its escapes undone, onto out (at *n of room) */
static void po_string(const char *p, char *out, size_t room, size_t *n)
{
    while (*p && *p != '"')
        p++;
    if (*p++ != '"')
        return;
    for (; *p && *p != '"'; p++) {
        char c = *p;
        if (c == '\\' && p[1]) {
            c = *++p;
            c = c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c;
        }
        if (*n + 1 < room)
            out[(*n)++] = c;
    }
    out[*n] = 0;
}

/* a .po's translations (msgid the id); the number used */
static int read_po(const char *text)
{
    enum { NONE, CTXT, ID, PLURAL, STR, STROTHER } at = NONE;
    static char id[1024], str[8192], en[4096];
    size_t nid = 0, nstr = 0, nen = 0;
    int fuzzy = 0, used = 0, have = 0;
    const char *p = text;
    for (;;) {
        const char *eol = p + strcspn(p, "\n");
        int ends = !*p;
        int starts = ends || !strncmp(p, "msgid ", 6) || !strncmp(p, "msgctxt ", 8) ||
                     (at >= STR && *p == '#');
        if (starts && have) {               /* the entry before: its translation */
            if (nid && nstr && !fuzzy) {
                struct word *w = find(id, 1);
                if (w) {
                    if (!w->en && nen)
                        w->en = keep(en, nen);
                    w->tr = keep(str, nstr);
                    w->ok = -1;
                    used++;
                }
            }
            nid = nstr = nen = 0, fuzzy = 0, have = 0, at = NONE;
        }
        if (ends)
            break;
        if (!strncmp(p, "#,", 2) && strstr(p, "fuzzy") && strstr(p, "fuzzy") < eol)
            fuzzy = 1;
        else if (!strncmp(p, "#.", 2)) {    /* the English, the GemX packs' comment */
            const char *s = p + 2;
            while (*s == ' ')
                s++;
            if (nen && nen + 1 < sizeof(en))
                en[nen++] = '\n';
            size_t k = (size_t)(eol - s);
            if (k && s[k - 1] == '\r')
                k--;
            if (nen + k < sizeof(en)) {
                memcpy(en + nen, s, k);
                nen += k;
            }
            en[nen] = 0;
        } else if (!strncmp(p, "msgctxt ", 8))
            at = CTXT, have = 1;
        else if (!strncmp(p, "msgid_plural ", 13))
            at = PLURAL;
        else if (!strncmp(p, "msgid ", 6)) {
            at = ID, have = 1;
            po_string(p + 5, id, sizeof(id), &nid);
        } else if (!strncmp(p, "msgstr ", 7) || !strncmp(p, "msgstr[0]", 9)) {
            at = STR;
            po_string(p + 6, str, sizeof(str), &nstr);
        } else if (!strncmp(p, "msgstr[", 7))
            at = STROTHER;
        else if (*p == '"') {
            if (at == ID)
                po_string(p, id, sizeof(id), &nid);
            else if (at == STR)
                po_string(p, str, sizeof(str), &nstr);
        }
        p = *eol ? eol + 1 : eol;
    }
    return used;
}

/* the language's .po in a folder: <dir>/po/<lang>.po or <dir>/<lang>.po, else its language alone ("pt" of
 * "pt_BR"); the words used, -1 none */
static int read_language(const char *dir)
{
    char code[32], path[1024];
    snprintf(code, sizeof(code), "%s", g_lang);
    for (int pass = 0; pass < 2; pass++) {
        for (int sub = 0; sub < 2; sub++) {
            snprintf(path, sizeof(path), "%s%s%s%s.po", dir, *dir ? "/" : "", sub ? "" : "po/", code);
            char *t = read_file(path);
            if (t) {
                int n = read_po(t);
                free(t);
                return n;
            }
        }
        char *us = strchr(code, '_');
        if (!us)
            break;
        *us = 0;
    }
    return -1;
}

int ax_lang_load(const char *dir)
{
    if (!dir)
        dir = "";
    ensure();
    int known = 0;
    for (int i = 0; i < g_ndirs; i++)
        known |= !strcmp(g_dirs[i], dir);
    if (!known && g_ndirs < 16)
        g_dirs[g_ndirs++] = ax_strdup(dir);
    int n = -1;
    char path[1024];
    snprintf(path, sizeof(path), "%s%sstrings.msg", dir, *dir ? "/" : "");
    char *t = read_file(path);
    if (t) {
        n = read_msg(t);
        free(t);
    }
    if (strcmp(g_lang, "en")) {
        int k = read_language(dir);
        if (k >= 0)
            n = n < 0 ? k : n;
    }
    return n;
}

/* ---- the forms' words ------------------------------------------------------------------------------------------ */

struct ax_lang_prop {
    char ctl[64], prop[32];         /* ctl "": the form's own */
    const char *en;
};

static void form_id(const AxControl *form, const char *ctl, const char *prop, char *out, size_t room)
{
    if (*ctl)
        snprintf(out, room, "%s.%s.%s", form->name, ctl, prop);
    else
        snprintf(out, room, "%s.%s", form->name, prop);
}

int ax_lang_translatable(const char *prop)
{
    static const char *const names[] = { "Caption", "Hint", "TextHint", "Title", "Filter", "Items", NULL };
    for (int i = 0; names[i]; i++)
        if (!strcmp(prop, names[i]))
            return 1;
    return 0;
}

const char *ax_lang_form_text(AxControl *c, const char *prop, const char *en)
{
    AxControl *form = c->kind == AX_FORM ? c : c->form;
    if (!form || !form->f || !en || !*en || !strcmp(en, "-"))
        return en;                          /* (a menu's separator: no word) */
    struct ax_form *f = form->f;
    const char *ctl = c == form ? "" : c->name;
    if (!*ctl && c != form)
        return en;                          /* (nameless: no id) */
    int i = 0;
    for (; i < f->nlang; i++)
        if (!strcmp(f->lang[i].ctl, ctl) && !strcmp(f->lang[i].prop, prop))
            break;
    if (i == f->nlang) {
        struct ax_lang_prop *l = realloc(f->lang, (size_t)(f->nlang + 1) * sizeof(*l));
        if (!l)
            return en;
        f->lang = l;
        f->nlang++;
        snprintf(l[i].ctl, sizeof(l[i].ctl), "%s", ctl);
        snprintf(l[i].prop, sizeof(l[i].prop), "%s", prop);
    }
    f->lang[i].en = keep(en, strlen(en));
    char id[192];
    form_id(form, ctl, prop, id, sizeof(id));
    set_en(id, en, strlen(en));
    return ax_tr(id);
}

void ax_lang_forget(AxControl *form)
{
    if (form && form->f) {
        free(form->f->lang);
        form->f->lang = NULL;
        form->f->nlang = 0;
    }
}

static void relabel(AxControl *form)
{
    struct ax_form *f = form->f;
    ax_begin_update(form);
    for (int i = 0; i < f->nlang; i++) {
        struct ax_lang_prop *l = &f->lang[i];
        AxControl *c = *l->ctl ? ax_find(form, l->ctl) : form;
        if (!c)
            continue;
        char id[192];
        form_id(form, l->ctl, l->prop, id, sizeof(id));
        AxValue v = { AXV_STR, 0, 0, (char *)ax_tr(id) }, at;
        int list = !strcmp(l->prop, "Items");
        int had = list && ax_member_get(c, "ItemIndex", NULL, 0, &at) == AX_MEMBER_OK;
        ax_member_set(c, l->prop, NULL, 0, &v);
        if (had)
            ax_member_set(c, "ItemIndex", NULL, 0, &at);
    }
    ax_end_update(form);
}

void ax_set_language(const char *lang)
{
    char code[32];
    normalise(lang && *lang ? lang : ax_system_language(), code, sizeof(code));
    g_lang_set = 1;
    if (!strcmp(code, g_lang))
        return;
    snprintf(g_lang, sizeof(g_lang), "%s", code);
    for (int i = 0; i < g_nw; i++)          /* (the words before: English until read again) */
        g_w[i].tr = NULL, g_w[i].ok = -1;
    for (int i = 0; i < g_ndirs; i++)
        if (strcmp(g_lang, "en"))
            read_language(g_dirs[i]);
    for (int i = 0; i < ax_nforms; i++)
        relabel(ax_forms[i]);
    for (int i = 0; i < ax_nforms; i++)     /* (then what each made in code) */
        ax_fire(ax_forms[i], EV_LANGUAGE);
    if (ax_tracing()) {                     /* (A7a) the new words where they are */
        ax_trace("language %s", ax_trace_q(g_lang));
        for (int i = 0; i < ax_nforms; i++)
            ax_trace_form(ax_forms[i]);
    }
}

void ax_on_language_change(AxControl *form, AxNotifyEvent fn, void *data)
{
    if (form && form->kind == AX_FORM)
        ax_set_ev(form, EV_LANGUAGE, (void (*)(void))fn, data);
}
