/*
 * AES-X
 * gxPascal: Delphi projects into gxPascal's files
 *
 * A form's .dfm (text or binary) becomes its .xfm, Delphi's text form format
 * that AESXCL and AESBuilder read: its objects and properties as Delphi wrote
 * them. An object of a class gxPascal has (the components' descriptors,
 * aesxcl/ncomp: its units' classes) stays as it is; a main menu or a tab sheet
 * stays in the form, its field goes (its items and controls are fields); a
 * container of another class gives its controls to its parent; the rest goes,
 * told. Events gxPascal does not call go too, told.
 */

#include <ctype.h>
#include "dfmimport.h"
#include "dfm.inl"
#include <ncomp/ncomp.h>
#include "form/xfm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

typedef struct _slist_t SList;
struct _slist_t
{
    char **p;
    int n;
    int cap;
};

typedef struct _src_t Src;
struct _src_t
{
    char *name;
    char *data;
    uint32_t size;
};

struct _dfmimport_t
{
    FPtr_dfmimport_decode decode;
    int has_dpr;
    char *dpr;  /* its text, UTF-8 */
    char *name; /* the program's */
    SList files;
    Src *srcs;
    int nsrcs;
    SList out_names;
    SList out_texts;
    SList notes;
    int noted_res;
};

/* gxPascal's units (rtl), and Delphi's that have no counterpart (their names after Vcl., Winapi. ...) */
static const char *i_RTL[] = {"SysUtils", "Classes", "Math", "StrUtils", "DateUtils", "IniFiles", "Controls", "Forms", "Dialogs", "StdCtrls",
                              "ExtCtrls", "ComCtrls", "Menus", "Generics.Collections", "Generics.Defaults", "Variants", "Graphics", "Clipbrd",
                              "Buttons", "Mask", "CheckLst", "Grids", "ActnList", "ValEdit", "FileCtrl", "Types", "TypInfo", "Rtti",
                              "SyncObjs", "Printers", "Windows", "Messages", "Contnrs", "DB", "DBCtrls", "DBGrids", "StdActns",
                              "AppEvnts", "Spin", "ExtDlgs", "WinXCtrls", "IOUtils", "Diagnostics", "RegularExpressions",
                              "RegularExpressionsCore", "NetEncoding", "Hash", "Character", "TimeSpan", "Zip", "JSON", "Masks",
                              "UITypes", "ImageList", "Actions", "ImgList", "ToolWin", "ShellAPI", "PngImage", "Jpeg", "XPMan",
                              "Registry", "ZLib", "DBClient", "Provider", "Threading", "MaskUtils", "FmtBCD",
                              "GIFImg", "MPlayer", "TeEngine", "Series", "Chart", "TeeProcs", NULL};
static const char *i_DROP[] = {"CommCtrl", "MMSystem", "Themes", "Styles", "ShlObj",
                               "ActiveX", "ComObj", "OleCtrls", "SHDocVw", "BaseImageCollection",
                               "ImageCollection", "VirtualImageList", "MidasLib", "ADODB", "DBTables", "SqlExpr", NULL};

/*---------------------------------------------------------------------------*/

static char *i_strndup(const char *s, size_t n)
{
    char *d = malloc(n + 1);
    memcpy(d, s, n);
    d[n] = '\0';
    return d;
}

/*---------------------------------------------------------------------------*/

static void i_add(SList *l, char *s)
{
    if (l->n == l->cap)
    {
        l->cap = l->cap == 0 ? 16 : l->cap * 2;
        l->p = realloc(l->p, sizeof(char *) * (size_t)l->cap);
    }
    l->p[l->n++] = s;
}

/*---------------------------------------------------------------------------*/

static void i_free(SList *l)
{
    int i;
    for (i = 0; i < l->n; ++i)
        free(l->p[i]);
    free(l->p);
    l->p = NULL;
    l->n = 0;
    l->cap = 0;
}

/*---------------------------------------------------------------------------*/

static int i_find(const SList *l, const char *s)
{
    int i;
    for (i = 0; i < l->n; ++i)
    {
        if (l->p[i] != NULL && dfm_eq(l->p[i], s))
            return i;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

static void i_note(DfmImport *im, const char *fmt, ...)
{
    char text[600];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    if (i_find(&im->notes, text) < 0)
        i_add(&im->notes, dfm_strdup(text));
}

/*---------------------------------------------------------------------------*/

static void i_output(DfmImport *im, const char *name, char *text)
{
    i_add(&im->out_names, dfm_strdup(name));
    i_add(&im->out_texts, text);
}

/*---------------------------------------------------------------------------*/

static const char *i_filename(const char *path)
{
    const char *f = path, *c;
    for (c = path; *c != '\0'; ++c)
    {
        if (*c == '/' || *c == '\\')
            f = c + 1;
    }
    return f;
}

/*---------------------------------------------------------------------------*/

/* "Main" of "Forms\Main.pas" */
static char *i_base(const char *path)
{
    const char *f = i_filename(path), *dot = strrchr(f, '.');
    return i_strndup(f, dot != NULL ? (size_t)(dot - f) : strlen(f));
}

/*---------------------------------------------------------------------------*/

static int i_ext(const char *name, const char *ext)
{
    size_t n = strlen(name), e = strlen(ext);
    return n >= e && dfm_eq(name + n - e, ext);
}

/*---------------------------------------------------------------------------*/

/* A source text as UTF-8: a BOM gone, UTF-16 made UTF-8, ANSI decoded */
static char *i_text(DfmImport *im, const char *data, uint32_t size)
{
    const unsigned char *u = (const unsigned char *)data;
    uint32_t i;
    int ascii = 1, valid = 1;
    if (size >= 3 && u[0] == 0xEF && u[1] == 0xBB && u[2] == 0xBF)
        return i_strndup(data + 3, size - 3);
    if (size >= 2 && u[0] == 0xFF && u[1] == 0xFE)
    {
        DBuf b = {NULL, 0, 0};
        for (i = 2; i + 1 < size; i += 2)
        {
            uint32_t c = u[i] | ((uint32_t)u[i + 1] << 8);
            if (c >= 0xD800 && c < 0xDC00 && i + 3 < size)
            {
                uint32_t lo = u[i + 2] | ((uint32_t)u[i + 3] << 8);
                c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
                i += 2;
            }
            if (c < 0x80)
            {
                char ch = (char)c;
                dbuf_addn(&b, &ch, 1);
            }
            else
            {
                char e[5];
                int n = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
                if (n == 2)
                    e[0] = (char)(0xC0 | (c >> 6)), e[1] = (char)(0x80 | (c & 0x3F));
                else if (n == 3)
                    e[0] = (char)(0xE0 | (c >> 12)), e[1] = (char)(0x80 | ((c >> 6) & 0x3F)), e[2] = (char)(0x80 | (c & 0x3F));
                else
                    e[0] = (char)(0xF0 | (c >> 18)), e[1] = (char)(0x80 | ((c >> 12) & 0x3F)), e[2] = (char)(0x80 | ((c >> 6) & 0x3F)), e[3] = (char)(0x80 | (c & 0x3F));
                dbuf_addn(&b, e, (size_t)n);
            }
        }
        return dbuf_take(&b);
    }
    for (i = 0; i < size; ++i)
    {
        if (u[i] >= 0x80)
        {
            int n = (u[i] & 0xE0) == 0xC0 ? 1 : (u[i] & 0xF0) == 0xE0 ? 2 : (u[i] & 0xF8) == 0xF0 ? 3 : -1, k;
            ascii = 0;
            if (n < 0 || i + (uint32_t)n >= size)
            {
                valid = 0;
                break;
            }
            for (k = 1; k <= n; ++k)
            {
                if ((u[i + k] & 0xC0) != 0x80)
                    valid = 0;
            }
            if (!valid)
                break;
            i += (uint32_t)n;
        }
    }
    if (ascii || valid)
        return i_strndup(data, size);
    return im->decode != NULL ? im->decode(data, size) : dfm_cp1252(data, size);
}

/*---------------------------------------------------------------------------*/

DfmImport *dfmimport_create(FPtr_dfmimport_decode decode)
{
    DfmImport *im = calloc(1, sizeof(DfmImport));
    im->decode = decode;
    return im;
}

/*---------------------------------------------------------------------------*/

void dfmimport_destroy(DfmImport **im)
{
    int i;
    if (im == NULL || *im == NULL)
        return;
    free((*im)->dpr);
    free((*im)->name);
    i_free(&(*im)->files);
    for (i = 0; i < (*im)->nsrcs; ++i)
    {
        free((*im)->srcs[i].name);
        free((*im)->srcs[i].data);
    }
    free((*im)->srcs);
    i_free(&(*im)->out_names);
    i_free(&(*im)->out_texts);
    i_free(&(*im)->notes);
    free(*im);
    *im = NULL;
}

/*===========================================================================*/
/* Pascal's text: tokens enough to find uses clauses, directives and a class's fields */

typedef enum _ptk_t
{
    PT_END,
    PT_ID,
    PT_STR,
    PT_COMMENT,
    PT_SYM,
    PT_NUM
} ptk_t;

typedef struct _ptok_t PTok;
struct _ptok_t
{
    ptk_t k;
    const char *at;
    size_t len;
};

/* The token at p (comments are tokens; spaces are skipped) */
static PTok i_ptok(const char *p)
{
    PTok t;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        ++p;
    t.at = p;
    t.len = 0;
    t.k = PT_END;
    if (*p == '\0')
        return t;
    if (*p == '{')
    {
        const char *e = strchr(p, '}');
        t.k = PT_COMMENT;
        t.len = e != NULL ? (size_t)(e - p + 1) : strlen(p);
    }
    else if (p[0] == '(' && p[1] == '*')
    {
        const char *e = strstr(p + 2, "*)");
        t.k = PT_COMMENT;
        t.len = e != NULL ? (size_t)(e - p + 2) : strlen(p);
    }
    else if (p[0] == '/' && p[1] == '/')
    {
        const char *e = strchr(p, '\n');
        t.k = PT_COMMENT;
        t.len = e != NULL ? (size_t)(e - p) : strlen(p);
    }
    else if (*p == '\'' || *p == '#')
    {
        const char *e = p;
        t.k = PT_STR;
        while (*e == '\'' || *e == '#')
        {
            if (*e == '\'')
            {
                ++e;
                while (*e != '\0' && *e != '\n' && !(*e == '\'' && e[1] != '\''))
                    e += *e == '\'' ? 2 : 1;
                if (*e == '\'')
                    ++e;
            }
            else
            {
                ++e;
                while ((*e >= '0' && *e <= '9') || *e == '$' || (*e >= 'a' && *e <= 'f') || (*e >= 'A' && *e <= 'F'))
                    ++e;
            }
        }
        t.len = (size_t)(e - p);
    }
    else if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || *p == '_' || *p == '&')
    {
        const char *e = p + 1;
        while ((*e >= 'a' && *e <= 'z') || (*e >= 'A' && *e <= 'Z') || (*e >= '0' && *e <= '9') || *e == '_')
            ++e;
        t.k = PT_ID;
        t.len = (size_t)(e - p);
    }
    else if ((*p >= '0' && *p <= '9') || *p == '$')
    {
        const char *e = p + 1;
        while ((*e >= '0' && *e <= '9') || (*e >= 'a' && *e <= 'f') || (*e >= 'A' && *e <= 'F') || *e == '.')
            ++e;
        t.k = PT_NUM;
        t.len = (size_t)(e - p);
    }
    else
    {
        t.k = PT_SYM;
        t.len = 1;
    }
    return t;
}

/*---------------------------------------------------------------------------*/

/* Whether the token is the name word (case aside) */
static int i_tis(const PTok *t, const char *word)
{
    size_t i;
    if (t->k != PT_ID || strlen(word) != t->len)
        return 0;
    for (i = 0; i < t->len; ++i)
    {
        char a = t->at[i], b = word[i];
        if (a >= 'A' && a <= 'Z')
            a = (char)(a + 32);
        if (b >= 'A' && b <= 'Z')
            b = (char)(b + 32);
        if (a != b)
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static int i_tsym(const PTok *t, char c)
{
    return t->k == PT_SYM && *t->at == c;
}

/*---------------------------------------------------------------------------*/

/* An edit of a text: len bytes at off become with */
typedef struct _pedit_t PEdit;
struct _pedit_t
{
    size_t off;
    size_t len;
    char *with;
};

typedef struct _pedits_t PEdits;
struct _pedits_t
{
    PEdit *p;
    int n;
    int cap;
};

static void i_edit(PEdits *e, size_t off, size_t len, char *with)
{
    if (e->n == e->cap)
    {
        e->cap = e->cap == 0 ? 16 : e->cap * 2;
        e->p = realloc(e->p, sizeof(PEdit) * (size_t)e->cap);
    }
    e->p[e->n].off = off;
    e->p[e->n].len = len;
    e->p[e->n].with = with;
    e->n++;
}

/* The text at..at+len goes: with its line when nothing else is on it */
static void i_remove(PEdits *e, const char *text, const char *at, size_t len)
{
    const char *s = at, *end = at + len;
    while (s > text && (s[-1] == ' ' || s[-1] == '\t'))
        --s;
    if (s == text || s[-1] == '\n')
    {
        const char *t = end;
        while (*t == ' ' || *t == '\t')
            ++t;
        if (*t == '\r')
            ++t;
        if (*t == '\n' || *t == '\0')
        {
            at = s;
            end = *t == '\n' ? t + 1 : t;
            /* between two empty lines: one of them goes too */
            if (at >= text + 2 && (at[-2] == '\n' || (at[-2] == '\r' && at >= text + 3 && at[-3] == '\n')))
            {
                const char *u = end;
                while (*u == ' ' || *u == '\t')
                    ++u;
                if (*u == '\r')
                    ++u;
                if (*u == '\n')
                    end = u + 1;
            }
        }
    }
    i_edit(e, (size_t)(at - text), (size_t)(end - at), dfm_strdup(""));
}

static int i_by_off(const void *a, const void *b)
{
    const PEdit *x = a, *y = b;
    return x->off < y->off ? -1 : x->off > y->off;
}

/* The text with its edits (by offset, none overlapping) */
static char *i_apply(const char *text, PEdits *e)
{
    DBuf b = {NULL, 0, 0};
    size_t at = 0;
    int i;
    qsort(e->p, (size_t)e->n, sizeof(PEdit), i_by_off);
    for (i = 0; i < e->n; ++i)
    {
        if (e->p[i].off < at)
            continue;
        dbuf_addn(&b, text + at, e->p[i].off - at);
        dbuf_add(&b, e->p[i].with);
        at = e->p[i].off + e->p[i].len;
    }
    dbuf_add(&b, text + at);
    for (i = 0; i < e->n; ++i)
        free(e->p[i].with);
    free(e->p);
    e->p = NULL;
    e->n = 0;
    e->cap = 0;
    return dbuf_take(&b);
}

/*---------------------------------------------------------------------------*/

/* A unit's name as gxPascal has it: Vcl.StdCtrls is StdCtrls; NULL for one Delphi alone has */
static const char *i_unit_map(const char *name, int *dropped)
{
    static char buf[128];
    const char *prefixes[] = {"Vcl.Samples.", "Vcl.Imaging.", "VclTee.", "Samples.", "Vcl.", "Winapi.", "System.Win.", "System.", "Data.", "Xml.", "Web.", "Datasnap.", "FireDAC.", NULL};
    const char *base = name;
    int i, prefixed = 0;
    *dropped = 0;
    for (i = 0; prefixes[i] != NULL; ++i)
    {
        size_t n = strlen(prefixes[i]), k;
        for (k = 0; k < n && tolower((unsigned char)name[k]) == tolower((unsigned char)prefixes[i][k]); ++k)
            ;
        if (base == name && k == n && name[n] != '\0')
        {
            base = name + n;
            prefixed = dfm_eq(prefixes[i], "System.") ? 1 : 2;
        }
    }
    for (i = 0; i_RTL[i] != NULL; ++i)
    {
        if (dfm_eq(i_RTL[i], base))
        {
            snprintf(buf, sizeof(buf), "%s", i_RTL[i]);
            return buf;
        }
    }
    for (i = 0; i_DROP[i] != NULL; ++i)
    {
        if (dfm_eq(i_DROP[i], base))
        {
            *dropped = 1;
            return NULL;
        }
    }
    /* Vcl.X, Winapi.X, System.X ...: Delphi's own */
    if (prefixed)
    {
        *dropped = 1;
        return NULL;
    }
    return name;
}

/*---------------------------------------------------------------------------*/

/*
 * Each "uses ...;" of text: its units mapped (i_unit_map), Delphi's alone
 * left out (and told), "X in 'Dir\X.pas' {Form}" as "X in 'X.pas' {Form}"
 */
static void i_uses(DfmImport *im, const char *file, const char *text, PEdits *edits)
{
    const char *p = text;
    for (;;)
    {
        PTok t = i_ptok(p);
        if (t.k == PT_END)
            break;
        p = t.at + t.len;
        if (i_tis(&t, "uses"))
        {
            DBuf b = {NULL, 0, 0};
            SList dropped = {NULL, 0, 0};
            int count = 0;
            const char *start = t.at, *end;
            for (;;)
            {
                DBuf name = {NULL, 0, 0};
                char *in = NULL, *form = NULL;
                PTok u = i_ptok(p);
                while (u.k == PT_COMMENT)
                {
                    p = u.at + u.len;
                    u = i_ptok(p);
                }
                if (u.k != PT_ID)
                    break;
                for (;;)
                {
                    dbuf_addn(&name, u.at, u.len);
                    p = u.at + u.len;
                    u = i_ptok(p);
                    if (!i_tsym(&u, '.'))
                        break;
                    dbuf_add(&name, ".");
                    p = u.at + 1;
                    u = i_ptok(p);
                }
                if (i_tis(&u, "in"))
                {
                    PTok s;
                    p = u.at + u.len;
                    s = i_ptok(p);
                    if (s.k == PT_STR)
                    {
                        char *path = i_strndup(s.at + 1, s.len >= 2 ? s.len - 2 : 0);
                        in = dfm_strdup(i_filename(path));
                        free(path);
                        p = s.at + s.len;
                    }
                    u = i_ptok(p);
                }
                if (u.k == PT_COMMENT && *u.at == '{')
                {
                    form = i_strndup(u.at, u.len);
                    p = u.at + u.len;
                    u = i_ptok(p);
                }
                {
                    int drop = 0;
                    const char *mapped = in != NULL ? name.p : i_unit_map(name.p, &drop);
                    if (drop)
                    {
                        i_add(&dropped, dfm_strdup(name.p));
                    }
                    else
                    {
                        /* a program's one a line, as Delphi writes them; a unit's in lines of 80 */
                        if (count == 0)
                            dbuf_add(&b, "\n  ");
                        else if (in != NULL || form != NULL)
                            dbuf_add(&b, ",\n  ");
                        else
                        {
                            const char *nl = b.p != NULL ? strrchr(b.p, '\n') : NULL;
                            size_t col = nl != NULL ? strlen(nl + 1) : 0;
                            dbuf_add(&b, col + strlen(mapped) + 2 > 78 ? ",\n  " : ", ");
                        }
                        dbuf_add(&b, mapped);
                        if (in != NULL)
                            dbuf_printf(&b, " in '%s'", in);
                        if (form != NULL)
                            dbuf_printf(&b, " %s", form);
                        count++;
                    }
                }
                dbuf_free(&name);
                free(in);
                free(form);
                if (i_tsym(&u, ','))
                {
                    p = u.at + 1;
                    continue;
                }
                break;
            }
            {
                PTok semi = i_ptok(p);
                if (!i_tsym(&semi, ';'))
                {
                    dbuf_free(&b);
                    i_free(&dropped);
                    continue;
                }
                end = semi.at + 1;
                p = end;
            }
            if (dropped.n > 0)
            {
                DBuf names = {NULL, 0, 0};
                int i;
                for (i = 0; i < dropped.n; ++i)
                    dbuf_printf(&names, "%s%s", i == 0 ? "" : ", ", dropped.p[i]);
                i_note(im, "%s: uses: %s left out (Delphi's, for Windows)", file, names.p);
                dbuf_free(&names);
            }
            if (count == 0)
                i_remove(edits, text, start, (size_t)(end - start));
            else
            {
                DBuf clause = {NULL, 0, 0};
                dbuf_add(&clause, "uses");
                dbuf_add(&clause, b.p);
                dbuf_add(&clause, ";");
                i_edit(edits, (size_t)(start - text), (size_t)(end - start), dbuf_take(&clause));
            }
            dbuf_free(&b);
            i_free(&dropped);
        }
    }
}

/*---------------------------------------------------------------------------*/

/* {$R *.dfm} (any case) as {$R *.xfm}; {$R *.res} and {$R *.dres} go (Delphi's own: the icon, the version), one with a
   name stays */
static void i_resources(DfmImport *im, const char *file, const char *text, PEdits *edits, int *hasdfm)
{
    const char *p = text;
    *hasdfm = 0;
    for (;;)
    {
        PTok t = i_ptok(p);
        if (t.k == PT_END)
            break;
        p = t.at + t.len;
        if (t.k == PT_COMMENT && t.len > 4 && t.at[0] == '{' && t.at[1] == '$' && (t.at[2] == 'R' || t.at[2] == 'r') && (t.at[3] == ' ' || t.at[3] == '\t'))
        {
            char *what = i_strndup(t.at + 4, t.len - 5);
            char *w = what;
            while (*w == ' ')
                ++w;
            if (dfm_eq(w, "*.dfm") || dfm_eq(w, "*.xfm"))
            {
                *hasdfm = 1;
                i_edit(edits, (size_t)(t.at - text), t.len, dfm_strdup("{$R *.xfm}"));
            }
            else if (i_ext(w, ".res") || i_ext(w, ".dres"))
            {
                const char *name = strrchr(w, '\'') == NULL && w[0] == '*' ? NULL : w;
                if (name != NULL)
                {
                    i_note(im, "%s: {$R %s} is kept: its file goes where the program's source is", file, name);
                    free(what);
                    continue;
                }
                i_remove(edits, text, t.at, t.len);
                if (!im->noted_res)
                    i_note(im, "%s: {$R %s} left out (Windows' resources: the icon, the version)", file, w);
                im->noted_res = 1;
            }
            else if (i_ext(w, ".fmx"))
            {
                i_note(im, "%s: a FireMonkey form ({$R %s}) is not imported", file, w);
            }
            free(what);
        }
    }
}

/*===========================================================================*/
/* A form: its .xfm */

/* A field of the form's class: its control's name (NULL: the field goes) and its class (NULL: as it is) */
typedef struct _ffield_t FField;
struct _ffield_t
{
    char *name;
    char *newname;
    char *type;
};

typedef struct _fout_t FOut;
struct _fout_t
{
    DfmImport *im;
    const char *file;
    FField *fields;
    int nfields;
    int cfields;
    const DObj *root;
    const char *const *events;  /* the root's that gxPascal calls */
    const char *what;           /* form, frame, data module */
    DObj *bases[16];            /* the forms it comes from (the project's), the nearest first */
    int nbases;
    int places;                 /* its objects' places hold: none of the forms' is left out */
};

/*---------------------------------------------------------------------------*/

static void i_field(FOut *f, const char *name, const char *newname, const char *type)
{
    if (name == NULL || *name == '\0')
        return;
    if (f->nfields == f->cfields)
    {
        f->cfields = f->cfields == 0 ? 16 : f->cfields * 2;
        f->fields = realloc(f->fields, sizeof(FField) * (size_t)f->cfields);
    }
    f->fields[f->nfields].name = dfm_strdup(name);
    f->fields[f->nfields].newname = newname != NULL ? dfm_strdup(newname) : NULL;
    f->fields[f->nfields].type = type != NULL ? dfm_strdup(type) : NULL;
    f->nfields++;
}

/*---------------------------------------------------------------------------*/

/* A value as Delphi writes it; its lines after the first indented by more (a collection's items' properties) */
static void i_vtext(DBuf *b, const DVal *v, const char *more)
{
    int i;
    char num[64];
    switch (v->k)
    {
    case DV_INT:
        snprintf(num, sizeof(num), "%lld", (long long)v->i);
        dbuf_add(b, num);
        break;
    case DV_FLOAT:
        snprintf(num, sizeof(num), "%.15g", v->f);
        if (strpbrk(num, ".eEn") == NULL)
            strcat(num, ".0");
        dbuf_add(b, num);
        break;
    case DV_STR:
    {
        char *q = xfm_quote(v->s != NULL ? v->s : "");
        dbuf_add(b, q);
        free(q);
        break;
    }
    case DV_IDENT:
        dbuf_add(b, v->s != NULL ? v->s : "");
        break;
    case DV_SET:
        dbuf_add(b, "[");
        for (i = 0; i < v->nitems; ++i)
        {
            if (i > 0)
                dbuf_add(b, ", ");
            i_vtext(b, v->items[i], more);
        }
        dbuf_add(b, "]");
        break;
    case DV_LIST:
        dbuf_add(b, "(");
        for (i = 0; i < v->nitems; ++i)
        {
            dbuf_printf(b, "\n%s", more);
            i_vtext(b, v->items[i], more);
        }
        dbuf_add(b, ")");
        break;
    case DV_BIN:
        dbuf_add(b, "{");
        for (i = 0; i < v->n; ++i)
        {
            if (i % 32 == 0)
                dbuf_printf(b, "\n%s", more);
            snprintf(num, sizeof(num), "%02X", (unsigned char)v->s[i]);
            dbuf_add(b, num);
        }
        dbuf_add(b, "}");
        break;
    case DV_COLL:
    {
        char *deeper = malloc(strlen(more) + 3);
        snprintf(deeper, strlen(more) + 3, "%s  ", more);
        dbuf_add(b, "<");
        for (i = 0; i < v->ncoll; ++i)
        {
            const DObj *it = v->coll[i];
            int k;
            dbuf_printf(b, "\n%sitem", more);
            for (k = 0; k < it->nprops; ++k)
            {
                dbuf_printf(b, "\n%s%s = ", deeper, it->props[k].name);
                i_vtext(b, it->props[k].v, deeper);
            }
            dbuf_printf(b, "\n%send", more);
        }
        dbuf_add(b, ">");
        free(deeper);
        break;
    }
    case DV_NIL:
    default:
        dbuf_add(b, "nil");
        break;
    }
}

/*---------------------------------------------------------------------------*/

/* The component gxPascal has for a Delphi class (a class of its units, the descriptors'), NULL none */
static const NComp *i_comp(const DObj *o)
{
    const NComp *c = ncomp_find(o->cls);
    return c != NULL && c->unit != NULL && !(c->kind == NC_KIND_LAYOUT && strcmp(c->nform, "layout") == 0) ? c : NULL;
}

/* What the units' classes have beyond the descriptors' events; "": every control */
static const char *const i_CLASSEVENTS[][2] = {
    {"", "OnClick OnDblClick OnMouseDown OnMouseMove OnMouseUp OnResize"
         " OnCanResize OnConstrainedResize OnContextPopup OnMouseEnter OnMouseLeave OnMouseWheel OnMouseWheelUp"
         " OnMouseWheelDown OnStartDrag OnDragOver OnDragDrop OnEndDrag"},
    {"TTreeView", "OnAddition OnChange OnChanging OnCollapsed OnCollapsing OnCompare OnDeletion OnExpanded OnExpanding"
                  " OnEnter OnExit OnKeyDown OnKeyPress OnKeyUp"},
    {"TListView", "OnChange OnColumnClick OnCompare OnData OnDataFind OnDataHint OnDataStateChange OnDeletion OnInsert"
                  " OnItemChecked OnSelectItem"
                  " OnEnter OnExit OnKeyDown OnKeyPress OnKeyUp"},
    {"TStatusBar", "OnDrawPanel"},
    {"TActionList", "OnExecute OnUpdate OnChange"},
    {"TPopupMenu", "OnPopup"},
    {"TComboBox", "OnChange OnCloseUp OnDrawItem OnDropDown OnMeasureItem OnSelect"},
    {"TListBox", "OnDrawItem OnMeasureItem"},
    {"TCheckListBox", "OnClickCheck OnDrawItem OnMeasureItem"},
    {"TScrollBar", "OnChange OnScroll"},
    {"TSplitter", "OnMoved"},
    {"TPageControl", "OnChange OnChanging"},
    {"TTabControl", "OnChange OnChanging"},
    {"TUpDown", "OnChanging"},
    {"TOpenDialog", "OnShow OnClose OnSelectionChange"},
    {"TSaveDialog", "OnShow OnClose OnSelectionChange"},
    {"TColorDialog", "OnShow OnClose"},
    {"TFontDialog", "OnShow OnClose"},
};

/* The units' classes that are not the descriptors' (forms.c makes them of AESXCL's component of a class they come from,
 * or as they are): the class, the events it has more than that component; "+": a control */
static const char *const i_UNITCLASSES[][2] = {
    {"TDataSource", "OnDataChange OnStateChange OnUpdateData"},
    {"TClientDataSet", "OnCalcFields OnDeleteError OnEditError OnFilterRecord OnNewRecord OnPostError OnReconcileError"},
    {"TDataSetProvider", "OnGetTableName OnUpdateData OnUpdateError"},
    {"TDBGrid", "+OnCellClick OnColEnter OnColExit OnColumnMoved OnDrawColumnCell OnDrawDataCell OnEditButtonClick OnTitleClick"},
    {"TDBNavigator", "+BeforeAction OnClick"},
    {"TDBEdit", "+OnChange"},
    {"TDBMemo", "+OnChange"},
    {"TTabSheet", "+OnShow OnHide"},
    {"TToolButton", "+"},
    {"TCodeEdit", "+OnChange OnStatusChange OnEnter OnExit OnKeyDown OnKeyPress OnKeyUp"},
    {"TDBText", "+"},
    {"TDBCheckBox", "+"},
    {"TDBRadioGroup", "+OnChange"},
    {"TDBListBox", "+"},
    {"TDBComboBox", "+OnChange OnCloseUp OnDrawItem OnDropDown OnMeasureItem OnSelect"},
    {"TDBLookupComboBox", "+"},
    {"TDBLookupListBox", "+"},
    {"TDBImage", "+"},
    {"TSpinEdit", "+OnChange"},
    {"TFlowPanel", "+"},
    {"TGridPanel", "+"},
    {"THotKey", "+OnChange"},
    {"TComboBoxEx", "+OnChange OnCloseUp OnDrawItem OnDropDown OnSelect"},
    {"TSearchBox", "+OnChange OnInvokeSearch"},
    {"TButtonedEdit", "+OnChange OnLeftButtonClick OnRightButtonClick"},
    {"TLinkLabel", "+OnClick OnLinkClick"},
    {"TTrayIcon", "OnClick OnDblClick OnMouseDown OnMouseMove OnMouseUp OnBalloonClick OnAnimate"},
    {"TOpenPictureDialog", "OnShow OnClose OnSelectionChange"},
    {"TSavePictureDialog", "OnShow OnClose OnSelectionChange"},
    {"TChart", "+OnClickSeries OnGetAxisLabel OnAfterDraw"},
    {"TLineSeries", "OnGetMarkText"},
    {"TAreaSeries", "OnGetMarkText"},
    {"TPointSeries", "OnGetMarkText"},
    {"TBarSeries", "OnGetMarkText"},
    {"THorizBarSeries", "OnGetMarkText"},
    {"TPieSeries", "OnGetMarkText"},
    {"TMediaPlayer", "+OnClick OnPostClick OnNotify"},
    {"TTaskDialog", "OnButtonClicked OnDialogConstructed OnDialogCreated OnDialogDestroyed OnExpanded OnHyperlinkClicked"
                    " OnNavigated OnRadioButtonClicked OnTimer OnVerificationClicked"},
    {"TAction", "OnExecute OnUpdate OnHint"},
    {"TEditCut", "OnExecute OnUpdate OnHint"},
    {"TEditCopy", "OnExecute OnUpdate OnHint"},
    {"TEditPaste", "OnExecute OnUpdate OnHint"},
    {"TEditSelectAll", "OnExecute OnUpdate OnHint"},
    {"TEditUndo", "OnExecute OnUpdate OnHint"},
    {"TEditDelete", "OnExecute OnUpdate OnHint"},
    {"TWindowClose", "OnExecute OnUpdate OnHint"},
    {"TWindowCascade", "OnExecute OnUpdate OnHint"},
    {"TWindowTileHorizontal", "OnExecute OnUpdate OnHint"},
    {"TWindowTileVertical", "OnExecute OnUpdate OnHint"},
    {"TWindowMinimizeAll", "OnExecute OnUpdate OnHint"},
    {"TWindowArrange", "OnExecute OnUpdate OnHint"},
    {"TFileExit", "OnExecute OnUpdate OnHint"},
    {"TFileOpen", "BeforeExecute OnAccept OnCancel OnUpdate OnHint"},
    {"TFileSaveAs", "BeforeExecute OnAccept OnCancel OnUpdate OnHint"},
    {"TFontEdit", "BeforeExecute OnAccept OnCancel OnUpdate OnHint"},
    {"TColorSelect", "BeforeExecute OnAccept OnCancel OnUpdate OnHint"},
    {"TApplicationEvents", "OnActionExecute OnActionUpdate OnActivate OnDeactivate OnException OnHint OnIdle OnMinimize OnRestore"},
};

/* A dataset's field */
static int i_isfield(const DObj *o)
{
    size_t n = strlen(o->cls);
    return n > 6 && dfm_eq(o->cls + n - 5, "Field");
}

/* The classes of fields gxPascal has */
static const char *const i_FIELDS[] = {"TStringField", "TWideStringField", "TIntegerField", "TLargeintField", "TSmallintField", "TWordField",
                                       "TAutoIncField", "TFloatField", "TCurrencyField", "TBooleanField", "TDateTimeField", "TDateField",
                                       "TTimeField", "TBytesField", "TVarBytesField", "TBCDField", "TFMTBCDField", "TBlobField", "TMemoField",
                                       "TWideMemoField", "TGraphicField", "TVariantField", "TAggregateField", "TGuidField", NULL};

static const char *i_unitclass(const DObj *o)
{
    size_t k;
    if (o->isframe)
        return "+";
    for (k = 0; k < sizeof(i_UNITCLASSES) / sizeof(i_UNITCLASSES[0]); k++)
        if (dfm_eq(i_UNITCLASSES[k][0], o->cls))
            return i_UNITCLASSES[k][1];
    for (k = 0; i_FIELDS[k] != NULL; k++)
        if (dfm_eq(i_FIELDS[k], o->cls))
            return "OnChange OnGetText OnSetText OnValidate";
    return NULL;
}

/* Whether the .xfm keeps an object */
static int i_kept(const DObj *o)
{
    return (i_comp(o) != NULL || i_unitclass(o) != NULL || dfm_eq(o->cls, "TMainMenu"));
}

/* Whether the object of a name, in o, is there and left out */
static int i_gone(const DObj *o, const char *name)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
        if ((dfm_eq(o->kids[i]->name, name) && !i_kept(o->kids[i])) || i_gone(o->kids[i], name))
            return 1;
    return 0;
}

/* Whether all of a form's objects are kept, a frame's aside */
static int i_allkept(const DObj *o)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
        if (!i_kept(o->kids[i]) || !i_allkept(o->kids[i]))
            return 0;
    return 1;
}

/* a word of a list of words */
static int i_listed(const char *words, const char *word)
{
    size_t n = strlen(word);
    const char *p;
    for (p = words; *p != 0; p += strcspn(p, " "), p += *p == ' ')
    {
        char w[40];
        size_t k = strcspn(p, " ");
        if (k == n && k < sizeof(w))
        {
            memcpy(w, p, k);
            w[k] = 0;
            if (dfm_eq(w, word))
                return 1;
        }
    }
    return 0;
}

/* Whether gxPascal binds an event of a component (forms.c's i_hasevent) */
static int i_bound(const NComp *c, const char *prop)
{
    uint32_t k;
    if (c->kind == NC_KIND_TIMER && dfm_eq(prop, "OnTimer"))
        return 1;
    if (strcmp(c->nform, "updown") == 0 && dfm_eq(prop, "OnClick"))
        return 1;
    if (c->kind == NC_KIND_VIEW && !ncomp_drawn(c) && dfm_eq(prop, "OnPaint"))
        return 1;
    for (k = 0; k < c->nevents; k++)
    {
        if (dfm_eq(c->events[k].name, prop))
            return 1;
    }
    for (k = 0; k < sizeof(i_CLASSEVENTS) / sizeof(i_CLASSEVENTS[0]); k++)
    {
        const char *cls = i_CLASSEVENTS[k][0];
        if ((*cls != 0 ? dfm_eq(c->name, cls) : c->kind < NC_KIND_MENUITEM) &&
            i_listed(i_CLASSEVENTS[k][1], prop))
            return 1;
    }
    return 0;
}

static const char *const i_CONTROLEVENTS = "OnClick OnDblClick OnMouseDown OnMouseMove OnMouseUp OnResize OnEnter OnExit OnKeyDown"
                                           " OnKeyPress OnKeyUp OnCanResize OnConstrainedResize OnContextPopup OnMouseEnter OnMouseLeave"
                                           " OnMouseWheel OnMouseWheelUp OnMouseWheelDown OnStartDrag OnDragOver OnDragDrop OnEndDrag";

static const char *const i_MODULEEVENTS[] = {"OnCreate", "OnDestroy", NULL};
static const char *const i_FRAMEEVENTS[] = {"OnClick", "OnDblClick", "OnMouseDown", "OnMouseMove", "OnMouseUp", "OnResize", "OnEnter", "OnExit",
                                            "OnKeyDown", "OnKeyUp", "OnKeyPress", "OnCanResize", "OnConstrainedResize", "OnContextPopup",
                                            "OnMouseEnter", "OnMouseLeave", "OnMouseWheel", "OnMouseWheelUp", "OnMouseWheelDown",
                                            "OnStartDrag", "OnDragOver", "OnDragDrop", "OnEndDrag", NULL};
static const char *const i_FORMEVENTS[] = {"OnCreate", "OnShow", "OnHide", "OnClose", "OnCloseQuery", "OnDestroy", "OnPaint", "OnClick",
                                           "OnDblClick", "OnMouseDown", "OnMouseMove", "OnMouseUp", "OnKeyDown", "OnKeyUp", "OnKeyPress", "OnResize",
                                           "OnActivate", "OnDeactivate", "OnShortCut", "OnCanResize", "OnConstrainedResize", "OnContextPopup",
                                           "OnMouseEnter", "OnMouseLeave", "OnMouseWheel", "OnMouseWheelUp", "OnMouseWheelDown",
                                           "OnStartDrag", "OnDragOver", "OnDragDrop", "OnEndDrag", NULL};

/*---------------------------------------------------------------------------*/

/* An object's properties into x: its events gxPascal does not call left out (told); dx, dy moved by (a control
 * lifted out of a container gxPascal has not) */
static void i_props(FOut *f, XfmObj *x, const DObj *o, const NComp *c, int root, int64_t dx, int64_t dy)
{
    int i, e;
    const char *cls = c == NULL && !root ? i_unitclass(o) : NULL;
    for (i = 0; i < o->nprops; ++i)
    {
        const char *p = o->props[i].name;
        const DVal *v = o->props[i].v;
        DBuf t = {NULL, 0, 0};
        char *s;
        if (strncmp(p, "On", 2) == 0 && p[2] >= 'A' && p[2] <= 'Z' && v->k == DV_IDENT)
        {
            int ok = 0;
            if (root)
            {
                for (e = 0; f->events[e] != NULL; ++e)
                    ok |= dfm_eq(p, f->events[e]);
            }
            else
                ok = c != NULL ? i_bound(c, p) : cls != NULL &&
                     (i_listed(cls + (*cls == '+'), p) || (*cls == '+' && i_listed(i_CONTROLEVENTS, p)));
            if (!ok)
            {
                if (root)
                    i_note(f->im, "%s: the %s's %s (%s) is not called: gxPascal's %ss have no such event", f->file, f->what, p, v->s, f->what);
                else
                    i_note(f->im, "%s: %s: %s (%s) is not called: gxPascal's %s has no such event", f->file, o->name, p, v->s, o->cls);
                continue;
            }
        }
        if (cls != NULL && v->k == DV_IDENT && i_gone(f->root, v->s))
        {
            i_note(f->im, "%s: %s: %s (%s) is not set: it is left out", f->file, o->name, p, v->s);
            continue;
        }
        if ((dx != 0 && dfm_eq(p, "Left") && v->k == DV_INT) || (dy != 0 && dfm_eq(p, "Top") && v->k == DV_INT))
        {
            char num[32];
            snprintf(num, sizeof(num), "%lld", (long long)(v->i + (dfm_eq(p, "Left") ? dx : dy)));
            xfm_set(x, p, num);
            continue;
        }
        if (v->k == DV_BIN && dfm_eq(p, "Data") && dfm_eq(o->cls, "TClientDataSet"))
        {
            i_note(f->im, "%s: %s: the records in the form are left out: they are in Delphi's own format (save them as XML there)", f->file, o->name);
            continue;
        }
        i_vtext(&t, v, "");
        s = dbuf_take(&t);
        xfm_set(x, p, s);
        free(s);
    }
}

/*---------------------------------------------------------------------------*/

/* The object of a name in a form, NULL none */
static const DObj *i_named(const DObj *o, const char *name)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
    {
        const DObj *k = dfm_eq(o->kids[i]->name, name) ? o->kids[i] : i_named(o->kids[i], name);
        if (k != NULL)
            return k;
    }
    return NULL;
}

/* An object's number: an inherited one's may be in its ancestor's form alone */
static int64_t i_place(const FOut *f, const DObj *o, const char *prop)
{
    int i;
    for (i = 0; i <= f->nbases && o != NULL && o->name != NULL; ++i)
    {
        const DObj *b = i == 0 ? o : i_named(f->bases[i - 1], o->name);
        if (b != NULL && dfm_prop(b, prop) != NULL)
            return dfm_int(b, prop, 0);
        if (!o->inherited)
            break;
    }
    return 0;
}

/* The objects in o as parent's (dx, dy: where o's own are, in parent: a container gxPascal has not) */
static void i_objects(FOut *f, XfmObj *parent, const DObj *o, int64_t dx, int64_t dy)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
    {
        const DObj *k = o->kids[i];
        const NComp *c = i_comp(k);
        int keep = i_kept(k);
        int told = k->inherited && f->nbases > 0;       /* (with its ancestor's form) */
        if (k->isinline && !k->isframe)
        {
            i_note(f->im, "%s: %s: a frame (%s) is left out: its unit is not in the project", f->file, k->name, k->cls);
            i_field(f, k->name, NULL, NULL);
            continue;
        }
        if (!keep && (k->nkids == 0 || i_isfield(k->kids[0])))
        {
            int j;
            if (!told)
                i_note(f->im, "%s: %s: a %s is left out (gxPascal has none)", f->file, k->name, k->cls);
            i_field(f, k->name, NULL, NULL);
            for (j = 0; j < k->nkids; ++j)      /* a dataset's fields with it */
                i_field(f, k->kids[j]->name, NULL, NULL);
            continue;
        }
        if (!keep)
        {
            /* its controls the parent's, where they were */
            if (!told)
                i_note(f->im, "%s: %s: gxPascal has no %s: its controls are its parent's", f->file, k->name, k->cls);
            i_field(f, k->name, NULL, NULL);
            i_objects(f, parent, k, dx + i_place(f, k, "Left"), dy + i_place(f, k, "Top"));
            continue;
        }
        {
            XfmObj *x = xfm_new(k->cls, k->name);
            x->inherited = k->inherited ? 1 : k->isinline ? 2 : 0;
            if (k->place > 0 && f->places)
                snprintf(x->cls, sizeof(x->cls), "%s [%d]", k->cls, k->place - 1);
            i_props(f, x, k, c, 0, dx, dy);
            xfm_add(parent, x, -1);
            i_field(f, k->name, c != NULL || i_unitclass(k) != NULL || dfm_eq(k->cls, "TMainMenu") ? k->name : NULL, NULL);
            i_objects(f, x, k, 0, 0);
        }
    }
}

/*---------------------------------------------------------------------------*/

static const char *i_class_at(const char *cls, const char *text, char **ancestor);
static const Src *i_src(const DfmImport *im, const char *base, const char *ext);

/* The unit of the project's that has a class (NULL none), *ancestor what it comes from */
static const Src *i_classunit(DfmImport *im, const char *cls, char **ancestor)
{
    int k;
    *ancestor = NULL;
    for (k = 0; k < im->nsrcs; ++k)
    {
        char *text;
        int is;
        if (!i_ext(im->srcs[k].name, ".pas"))
            continue;
        text = i_text(im, im->srcs[k].data, im->srcs[k].size);
        is = i_class_at(cls, text, ancestor) != NULL;
        free(text);
        if (is)
            return &im->srcs[k];
        free(*ancestor);
        *ancestor = NULL;
    }
    return NULL;
}

/* The class that one of the project's comes from in the end, the first that is none of its own (malloc'd); with f, the
 * forms on the way there */
static char *i_origin(DfmImport *im, const char *cls, FOut *f)
{
    char *c = dfm_strdup(cls);
    int i;
    for (i = 0; i < 64; ++i)
    {
        char *up = NULL;
        const Src *s = i_classunit(im, c, &up);
        if (s != NULL && i > 0 && f != NULL && f->nbases < (int)(sizeof(f->bases) / sizeof(f->bases[0])))
        {
            char *base = i_base(s->name), *error = NULL;
            const Src *dfm = i_src(im, base, ".dfm");
            DObj *root = dfm != NULL ? dfm_read(dfm->data, dfm->size, (FPtr_dfm_decode)im->decode, &error) : NULL;
            if (root != NULL && dfm_eq(root->cls, c))
                f->bases[f->nbases++] = root;
            else
                dfm_free(root);
            free(error);
            free(base);
        }
        if (s == NULL || up == NULL)
        {
            free(up);
            break;
        }
        free(c);
        c = up;
    }
    return c;
}

/* Which of the objects in o are of a frame's class: one of the project's units has it, from TFrame */
static void i_frames(DfmImport *im, DObj *o)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
    {
        DObj *f = o->kids[i];
        if ((f->isinline || f->inherited) && i_comp(f) == NULL && !f->isframe)
        {
            char *origin = i_origin(im, f->cls, NULL);
            f->isframe = dfm_eq(origin, "TFrame");
            free(origin);
        }
        i_frames(im, f);
    }
}

/* The form of a .dfm as a .xfm (its text) and the fields its class keeps */
static char *i_form(FOut *f, DObj *root)
{
    XfmObj *x = xfm_new(root->cls, root->name);
    char *text;
    int i;
    i_frames(f->im, root);
    f->root = root;
    f->places = f->nbases > 0 && i_allkept(root);
    for (i = 0; i < f->nbases; ++i)
    {
        i_frames(f->im, f->bases[i]);
        f->places &= i_allkept(f->bases[i]);
    }
    x->inherited = root->inherited;
    if (root->inherited && f->nbases == 0)
        i_note(f->im, "%s: an inherited form, and the one it comes from is not in the project: only what this .dfm has is imported", f->file);
    i_props(f, x, root, NULL, 1, 0, 0);
    i_objects(f, x, root, 0, 0);
    text = xfm_write(x);
    xfm_free(x);
    return text;
}

/*===========================================================================*/
/* A unit: its form's class, its uses, its {$R *.dfm} */

static const FField *i_ffind(const FOut *f, const char *name)
{
    int i;
    for (i = 0; i < f->nfields; ++i)
    {
        if (dfm_eq(f->fields[i].name, name))
            return &f->fields[i];
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* Where "cls = class(Ancestor)" ends (after its ")"), *ancestor its ancestor; NULL when the unit has no such class */
static const char *i_class_at(const char *cls, const char *text, char **ancestor)
{
    const char *p = text;
    *ancestor = NULL;
    for (;;)
    {
        PTok t = i_ptok(p), eq, kw, lp;
        if (t.k == PT_END)
            return NULL;
        p = t.at + t.len;
        if (!i_tis(&t, cls))
            continue;
        eq = i_ptok(p);
        if (!i_tsym(&eq, '='))
            continue;
        kw = i_ptok(eq.at + 1);
        if (!i_tis(&kw, "class"))
            continue;
        lp = i_ptok(kw.at + kw.len);
        if (!i_tsym(&lp, '('))
            continue;
        {
            PTok a = i_ptok(lp.at + 1);
            if (a.k == PT_ID)
                *ancestor = i_strndup(a.at, a.len);
            p = a.at + a.len;
            for (;;)
            {
                PTok r = i_ptok(p);
                if (r.k == PT_END)
                    return NULL;
                p = r.at + r.len;
                if (i_tsym(&r, ')'))
                    return p;
            }
        }
    }
}

/*---------------------------------------------------------------------------*/

/*
 * The fields of the form's class (Name: TType; or A, B: TType; up to its first
 * section, method or property), each as the .xfm has its control: another
 * class (a TBitBtn's field is a TButton), another name, or a comment when the
 * control went (a Panel's)
 */
static void i_fields(FOut *f, const char *after, const char *text, PEdits *edits)
{
    const char *p = after;
    for (;;)
    {
        PTok n = i_ptok(p), c, s;
        SList names = {NULL, 0, 0};
        const char *ts, *start, *ls;
        int i, change = 0;
        if (n.k == PT_COMMENT)
        {
            p = n.at + n.len;
            continue;
        }
        if (n.k != PT_ID || i_tis(&n, "private") || i_tis(&n, "protected") || i_tis(&n, "public") || i_tis(&n, "published") ||
            i_tis(&n, "strict") || i_tis(&n, "end") || i_tis(&n, "procedure") || i_tis(&n, "function") || i_tis(&n, "constructor") ||
            i_tis(&n, "destructor") || i_tis(&n, "property") || i_tis(&n, "class"))
            return;
        start = n.at;
        for (;;)
        {
            i_add(&names, i_strndup(n.at, n.len));
            c = i_ptok(n.at + n.len);
            if (!i_tsym(&c, ','))
                break;
            n = i_ptok(c.at + 1);
            if (n.k != PT_ID)
                break;
        }
        if (!i_tsym(&c, ':'))
        {
            i_free(&names);
            return;
        }
        ts = c.at + 1;
        s = i_ptok(ts);
        while (s.k != PT_END && !i_tsym(&s, ';'))
            s = i_ptok(s.at + s.len);
        if (s.k == PT_END)
        {
            i_free(&names);
            return;
        }
        for (i = 0; i < names.n; ++i)
        {
            const FField *ff = i_ffind(f, names.p[i]);
            if (ff != NULL && (ff->newname == NULL || strcmp(ff->newname, names.p[i]) != 0 || ff->type != NULL))
                change = 1;
        }
        if (change)
        {
            /* a line for each name, with the first one's indent */
            DBuf out = {NULL, 0, 0};
            char *type = i_strndup(ts, (size_t)(s.at - ts));
            char *tt = type, *te = type + strlen(type);
            size_t indn = 0;
            while (*tt == ' ' || *tt == '\t')
                ++tt;
            while (te > tt && (te[-1] == ' ' || te[-1] == '\t'))
                *--te = '\0';
            ls = start;
            while (ls > text && (ls[-1] == ' ' || ls[-1] == '\t'))
                --ls;
            if (ls == text || ls[-1] == '\n')
            {
                indn = (size_t)(start - ls);
                start = ls;
            }
            else
            {
                ls = start;
            }
            for (i = 0; i < names.n; ++i)
            {
                const FField *ff = i_ffind(f, names.p[i]);
                if (i > 0)
                    dbuf_add(&out, "\n");
                dbuf_addn(&out, ls, indn);
                if (ff != NULL && ff->newname == NULL)
                    dbuf_printf(&out, "// %s: %s; (dfmimport: no gxPascal control)", names.p[i], tt);
                else
                    dbuf_printf(&out, "%s: %s;", ff != NULL ? ff->newname : names.p[i], ff != NULL && ff->type != NULL ? ff->type : tt);
            }
            i_edit(edits, (size_t)(start - text), (size_t)(s.at + 1 - start), dbuf_take(&out));
            free(type);
        }
        i_free(&names);
        p = s.at + 1;
    }
}

/*---------------------------------------------------------------------------*/

static const Src *i_src(const DfmImport *im, const char *base, const char *ext)
{
    int i;
    for (i = 0; i < im->nsrcs; ++i)
    {
        char *b = i_base(im->srcs[i].name);
        int is = dfm_eq(b, base) && i_ext(im->srcs[i].name, ext);
        free(b);
        if (is)
            return &im->srcs[i];
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* A unit, and its form when it has one: <base>.pas and <base>.xfm; *hasform whether it made a form */
static void i_unit(DfmImport *im, const Src *pas, int *hasform)
{
    char *base = i_base(pas->name), *text = i_text(im, pas->data, pas->size), *out;
    const char *file = i_filename(pas->name);
    const Src *dfm = i_src(im, base, ".dfm");
    PEdits edits = {NULL, 0, 0};
    int hasdfm = 0;
    char name[300];
    *hasform = 0;
    i_uses(im, file, text, &edits);
    i_resources(im, file, text, &edits, &hasdfm);
    if (hasdfm && dfm == NULL)
        i_note(im, "%s: its form %s.dfm was not found", file, base);
    if (dfm != NULL)
    {
        char *error = NULL, *ancestor = NULL;
        const char *dfile = i_filename(dfm->name);
        DObj *root = dfm_read(dfm->data, dfm->size, (FPtr_dfm_decode)im->decode, &error);
        const char *after = NULL;
        if (root == NULL)
        {
            i_note(im, "%s: cannot be read: %s", dfile, error != NULL ? error : "?");
        }
        else
        {
            after = i_class_at(root->cls, text, &ancestor);
            if (after == NULL)
                i_note(im, "%s: %s has no class %s (the form is left out)", dfile, file, root->cls);
            else
            {
                FOut f;
                char *origin;
                int i;
                memset(&f, 0, sizeof(f));
                origin = i_origin(im, root->cls, &f);
                f.im = im;
                f.file = dfile;
                f.events = i_FORMEVENTS, f.what = "form";
                if (dfm_eq(origin, "TDataModule"))
                    f.events = i_MODULEEVENTS, f.what = "data module";
                else if (dfm_eq(origin, "TFrame"))
                    f.events = i_FRAMEEVENTS, f.what = "frame";
                else if (!dfm_eq(origin, "TForm"))
                    i_note(im, "%s: %s is a %s: gxPascal's forms are TForm's", dfile, root->cls, origin);
                free(origin);
                snprintf(name, sizeof(name), "%s.xfm", base);
                i_output(im, name, i_form(&f, root));
                i_fields(&f, after, text, &edits);
                *hasform = 1;
                for (i = 0; i < f.nbases; ++i)
                    dfm_free(f.bases[i]);
                for (i = 0; i < f.nfields; ++i)
                {
                    free(f.fields[i].name);
                    free(f.fields[i].newname);
                    free(f.fields[i].type);
                }
                free(f.fields);
            }
        }
        free(ancestor);
        free(error);
        dfm_free(root);
    }
    if (!*hasform && hasdfm)
    {
        /* no form: its {$R *.xfm} goes too */
        int i;
        for (i = 0; i < edits.n; ++i)
        {
            if (strcmp(edits.p[i].with, "{$R *.xfm}") == 0)
            {
                free(edits.p[i].with);
                edits.p[i].with = dfm_strdup("");
            }
        }
    }
    out = i_apply(text, &edits);
    snprintf(name, sizeof(name), "%s.pas", base);
    i_output(im, name, out);
    free(text);
    free(base);
}

/*===========================================================================*/
/* The project */

void dfmimport_project(DfmImport *im, const char *text, uint32_t size)
{
    const char *p;
    im->has_dpr = 1;
    free(im->dpr);
    im->dpr = i_text(im, text, size);
    p = im->dpr;
    for (;;)
    {
        PTok t = i_ptok(p);
        if (t.k == PT_END)
            break;
        p = t.at + t.len;
        if ((i_tis(&t, "program") || i_tis(&t, "library")) && im->name == NULL)
        {
            PTok n = i_ptok(p);
            if (i_tis(&t, "library"))
                i_note(im, "a library: AESBuilder builds it as a program");
            if (n.k == PT_ID)
                im->name = i_strndup(n.at, n.len);
        }
        else if (i_tis(&t, "in"))
        {
            /* X in 'Dir\X.pas' {Form1}: the unit, and its form beside it */
            PTok s = i_ptok(p), c;
            char *path;
            if (s.k != PT_STR || s.len < 2)
                continue;
            path = i_strndup(s.at + 1, s.len - 2);
            i_add(&im->files, path);
            p = s.at + s.len;
            c = i_ptok(p);
            if (c.k == PT_COMMENT && *c.at == '{')
            {
                const char *dot = strrchr(path, '.');
                size_t n = dot != NULL ? (size_t)(dot - path) : strlen(path);
                char *dfm = malloc(n + 5);
                memcpy(dfm, path, n);
                memcpy(dfm + n, ".dfm", 5);
                i_add(&im->files, dfm);
            }
        }
        else if (i_tis(&t, "begin"))
        {
            break;
        }
    }
    if (im->name == NULL)
        im->name = dfm_strdup("Project1");
}

/*---------------------------------------------------------------------------*/

uint32_t dfmimport_nfiles(const DfmImport *im)
{
    return (uint32_t)im->files.n;
}

/*---------------------------------------------------------------------------*/

const char *dfmimport_file_name(const DfmImport *im, uint32_t index)
{
    return index < (uint32_t)im->files.n ? im->files.p[index] : NULL;
}

/*---------------------------------------------------------------------------*/

void dfmimport_source(DfmImport *im, const char *name, const char *data, uint32_t size)
{
    im->srcs = realloc(im->srcs, sizeof(Src) * (size_t)(im->nsrcs + 1));
    im->srcs[im->nsrcs].name = dfm_strdup(name);
    im->srcs[im->nsrcs].data = i_strndup(data, size);
    im->srcs[im->nsrcs].size = size;
    im->nsrcs++;
}

/*---------------------------------------------------------------------------*/

/* The program: its uses' paths as file names, {$R *.res} gone, VCL styles (TStyleManager ...;) gone */
static char *i_program(DfmImport *im, const char *file)
{
    PEdits edits = {NULL, 0, 0};
    const char *p = im->dpr;
    int hasdfm = 0;
    i_uses(im, file, im->dpr, &edits);
    i_resources(im, file, im->dpr, &edits, &hasdfm);
    for (;;)
    {
        PTok t = i_ptok(p);
        if (t.k == PT_END)
            break;
        p = t.at + t.len;
        if (i_tis(&t, "TStyleManager"))
        {
            PTok s = i_ptok(p);
            while (s.k != PT_END && !i_tsym(&s, ';'))
                s = i_ptok(s.at + s.len);
            if (s.k == PT_END)
                break;
            i_remove(&edits, im->dpr, t.at, (size_t)(s.at + 1 - t.at));
            i_note(im, "%s: VCL styles (TStyleManager) left out", file);
            p = s.at + 1;
        }
    }
    return i_apply(im->dpr, &edits);
}

/*---------------------------------------------------------------------------*/

void dfmimport_run(DfmImport *im)
{
    SList units = {NULL, 0, 0}, forms = {NULL, 0, 0};
    int i;

    /* What the .dpr names and nobody gave */
    for (i = 0; i < im->files.n; ++i)
    {
        int k, found = 0;
        for (k = 0; k < im->nsrcs; ++k)
            found |= dfm_eq(i_filename(im->srcs[k].name), i_filename(im->files.p[i]));
        if (!found)
            i_note(im, "%s: not found", im->files.p[i]);
    }

    for (i = 0; i < im->nsrcs; ++i)
    {
        const Src *s = &im->srcs[i];
        if (i_ext(s->name, ".pas"))
        {
            int hasform = 0;
            i_unit(im, s, &hasform);
            i_add(&units, i_base(s->name));
            i_add(&forms, dfm_strdup(hasform ? "1" : ""));
        }
        else if (i_ext(s->name, ".dfm"))
        {
            char *base = i_base(s->name);
            if (i_src(im, base, ".pas") == NULL)
                i_note(im, "%s: a form without its unit (%s.pas): left out", i_filename(s->name), base);
            free(base);
        }
        else if (!i_ext(s->name, ".dpr"))
        {
            i_note(im, "%s: not a unit or a form (left out)", s->name);
        }
    }

    if (im->has_dpr)
    {
        DBuf b = {NULL, 0, 0};
        char file[300];
        snprintf(file, sizeof(file), "%s.dpr", im->name);
        i_output(im, file, i_program(im, file));
        dbuf_printf(&b, "project %s {\n    target x64\n    config debug\n    file \"%s.dpr\"\n", im->name, im->name);
        for (i = 0; i < units.n; ++i)
        {
            dbuf_printf(&b, "    file \"%s.pas\"\n", units.p[i]);
            if (*forms.p[i] != '\0')
                dbuf_printf(&b, "    file \"%s.xfm\"\n", units.p[i]);
        }
        dbuf_add(&b, "}\n");
        snprintf(file, sizeof(file), "%s.nproj", im->name);
        i_output(im, file, dbuf_take(&b));
    }
    i_free(&units);
    i_free(&forms);
}

/*---------------------------------------------------------------------------*/

uint32_t dfmimport_noutputs(const DfmImport *im)
{
    return (uint32_t)im->out_names.n;
}

/*---------------------------------------------------------------------------*/

const char *dfmimport_output_name(const DfmImport *im, uint32_t index)
{
    return index < (uint32_t)im->out_names.n ? im->out_names.p[index] : NULL;
}

/*---------------------------------------------------------------------------*/

const char *dfmimport_output(const DfmImport *im, uint32_t index, uint32_t *size)
{
    if (index >= (uint32_t)im->out_texts.n)
        return NULL;
    if (size != NULL)
        *size = (uint32_t)strlen(im->out_texts.p[index]);
    return im->out_texts.p[index];
}

/*---------------------------------------------------------------------------*/

uint32_t dfmimport_nnotes(const DfmImport *im)
{
    return (uint32_t)im->notes.n;
}

/*---------------------------------------------------------------------------*/

const char *dfmimport_note(const DfmImport *im, uint32_t index)
{
    return index < (uint32_t)im->notes.n ? im->notes.p[index] : NULL;
}
