/*
 * AES Everywhere
 * gxPascal: Delphi projects into gxPascal's files
 *
 * A form's controls come from the components' descriptors (src/ncomp): a
 * Delphi class finds its component (TButton is "button"), whose design
 * properties name their .nform words and the Delphi properties they come
 * from ("text" is Caption). The importer reads those properties in Delphi's
 * encodings (taRightJustify, [fsBold], trVertical, clRed ...). gxPascal's
 * forms take P4's kinds for now (forms.c's i_KINDS); a component of another
 * kind falls back to the nearest one (a TBitBtn is a button, a TCheckListBox
 * a list box), and containers become layouts.
 */

#include "dfmimport.h"
#include "dfm.inl"
#include <ncomp/ncomp.h>
#include "../nform/nfplace.h"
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

/* The kinds gxPascal's forms bind (forms.c's i_KINDS), and their classes (its i_kindclass) */
static const char *i_PKINDS[][2] = {
    {"label", "TLabel"}, {"button", "TButton"}, {"check", "TCheckBox"}, {"check3", "TCheckBox"}, {"radio", "TRadioButton"},
    {"edit", "TEdit"}, {"popup", "TComboBox"}, {"combo", "TComboBox"}, {"listbox", "TListBox"}, {"slider", "TTrackBar"},
    {"progress", "TProgressBar"}, {"updown", "TUpDown"}, {"textview", "TMemo"}, {"view", "TControl"}, {"hline", "TControl"},
    {"vline", "TControl"}, {"imageview", "TControl"}, {"tableview", "TControl"}, {"webview", "TControl"}, {"picture", "TControl"},
    {"shape", "TControl"}, {"drivelist", "TComboBox"}, {"dirlist", "TListBox"}, {"filelist", "TListBox"}};

/* Delphi's classes with no component of a kind gxPascal binds: the kind they become, and why it is less */
static const char *i_FALLBACK[][3] = {
    {"TBitBtn", "button", "its glyph is left out"},
    {"TSpeedButton", "button", "a speed button is a push button"},
    {"TStaticText", "label", NULL},
    {"TLabeledEdit", "edit", "its label is left out"},
    {"TMaskEdit", "edit", "its EditMask is left out"},
    {"TSpinEdit", "edit", "its Value is the edit's Text"},
    {"TButtonedEdit", "edit", NULL},
    {"TRichEdit", "textview", "its text is plain text"},
    {"TCheckListBox", "listbox", "its check boxes are left out"},
    {"TScrollBar", "slider", NULL},
    {"TStatusBar", "label", "a status bar is a label"},
    {"TStringGrid", "tableview", "its cells are left out"},
    {"TDrawGrid", "tableview", "its cells are left out"},
    {"TValueListEditor", "tableview", "its cells are left out"},
    {"TListView", "tableview", "its items are left out"}};

/* Words a .nform keeps for itself, and C's (a control's name is a C name too) */
static const char *i_RESERVED[] = {"margin", "group", "col", "row", "cell", "auto", "break", "case", "char", "const", "continue",
                                   "default", "do", "double", "else", "enum", "extern", "float", "for", "goto", "if", "inline", "int",
                                   "long", "register", "restrict", "return", "short", "signed", "sizeof", "static", "struct", "switch",
                                   "typedef", "union", "unsigned", "void", "volatile", "while", NULL};

/* gxPascal's units (rtl), and Delphi's that have no counterpart (their names after Vcl., Winapi. ...) */
static const char *i_RTL[] = {"SysUtils", "Classes", "Math", "StrUtils", "DateUtils", "IniFiles", "Controls", "Forms", "Dialogs", "StdCtrls",
                              "ExtCtrls", "ComCtrls", "Menus", "Generics.Collections", "Generics.Defaults", NULL};
static const char *i_DROP[] = {"Windows", "Messages", "Variants", "Graphics", "Buttons", "ExtDlgs", "Mask", "Spin", "CheckLst", "Grids",
                               "ShellAPI", "ImgList", "ActnList", "ToolWin", "Jpeg", "PngImage", "XPMan", "AppEvnts", "Clipbrd",
                               "Printers", "CommCtrl", "MMSystem", "ValEdit", "FileCtrl", "Themes", "Styles", "UITypes", "Types",
                               "ShlObj", "ActiveX", "ComObj", "OleCtrls", "SHDocVw", "Registry", "ImageList", "BaseImageCollection",
                               "ImageCollection", "VirtualImageList", "WinXCtrls", "Samples.Spin", "Mask", "Imaging.jpeg",
                               "Imaging.pngimage", "Imaging.GIFImg", NULL};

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
    const char *prefixes[] = {"Vcl.", "Winapi.", "System.", "Data.", "Xml.", "Web.", NULL};
    const char *base = name;
    int i, prefixed = 0;
    *dropped = 0;
    for (i = 0; prefixes[i] != NULL; ++i)
    {
        size_t n = strlen(prefixes[i]);
        if (strlen(name) > n && strncmp(name, prefixes[i], n) == 0)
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

/* {$R *.dfm} (any case) as {$R *.nform}; in a program, {$R *.res} and {$R *.dres} go */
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
                i_edit(edits, (size_t)(t.at - text), t.len, dfm_strdup("{$R *.nform}"));
            }
            else if (i_ext(w, ".res") || i_ext(w, ".dres"))
            {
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
/* A form: its .nform */

/* A field of the form's class: its control's name in the .nform (NULL: the field goes) and its class (NULL: as it is) */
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
    DBuf b;
    int ppi;
    int fontpt;
    SList names; /* given in the .nform */
    FField *fields;
    int nfields;
    int cfields;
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

static int i_px(const FOut *f, int64_t v)
{
    return (int)((v * 96 + (f->ppi / 2)) / f->ppi);
}

/*---------------------------------------------------------------------------*/

static void i_qstr(DBuf *b, const char *s)
{
    dbuf_add(b, "\"");
    for (; *s != '\0'; ++s)
    {
        if (*s == '"' || *s == '\\')
            dbuf_addn(b, "\\", 1), dbuf_addn(b, s, 1);
        else if (*s == '\n')
            dbuf_add(b, "\\n");
        else if (*s == '\r')
            ;
        else if (*s == '\t')
            dbuf_add(b, "\\t");
        else
            dbuf_addn(b, s, 1);
    }
    dbuf_add(b, "\"");
}

/*---------------------------------------------------------------------------*/

/* A caption without its access key's & ("&&" is an &) */
static char *i_caption(const char *s)
{
    char *d = malloc(strlen(s) + 1), *w = d;
    for (; *s != '\0'; ++s)
    {
        if (*s == '&' && s[1] == '&')
            *w++ = *s++;
        else if (*s != '&')
            *w++ = *s;
    }
    *w = '\0';
    return d;
}

/*---------------------------------------------------------------------------*/

/* The control's name in the .nform: a C name, not a word of the .nform's, unique */
static char *i_name(FOut *f, const DObj *o)
{
    char name[160];
    int i, n = 1;
    snprintf(name, sizeof(name), "%s", *o->name != '\0' ? o->name : "ctl");
    for (i = 0; i_RESERVED[i] != NULL; ++i)
    {
        if (strcmp(i_RESERVED[i], name) == 0)
        {
            char was[160];
            snprintf(was, sizeof(was), "%s", name);
            snprintf(name, sizeof(name), "%s_", was);
            i_note(f->im, "%s: %s is a word of the .nform's: the control is %s (its field too)", f->file, was, name);
            break;
        }
    }
    {
        size_t len = strlen(name);
        while (i_find(&f->names, name) >= 0)
            snprintf(name + len, sizeof(name) - len, "_%d", ++n);
    }
    i_add(&f->names, dfm_strdup(name));
    return dfm_strdup(name);
}

/*---------------------------------------------------------------------------*/

/* Delphi's colour (clRed, $00BBGGRR) as "#RRGGBB"; 0 for a system colour or none */
static int i_color(const DVal *v, char out[8])
{
    static const struct
    {
        const char *name;
        unsigned rgb;
    } NAMES[] = {{"clBlack", 0x000000}, {"clMaroon", 0x800000}, {"clGreen", 0x008000}, {"clOlive", 0x808000}, {"clNavy", 0x000080}, {"clPurple", 0x800080}, {"clTeal", 0x008080}, {"clGray", 0x808080}, {"clSilver", 0xC0C0C0}, {"clRed", 0xFF0000}, {"clLime", 0x00FF00}, {"clYellow", 0xFFFF00}, {"clBlue", 0x0000FF}, {"clFuchsia", 0xFF00FF}, {"clAqua", 0x00FFFF}, {"clWhite", 0xFFFFFF}, {"clMoneyGreen", 0xC0DCC0}, {"clSkyBlue", 0xA6CAF0}, {"clCream", 0xFFFBF0}, {"clMedGray", 0xA4A0A0}};
    int i;
    if (v == NULL)
        return 0;
    if (v->k == DV_IDENT)
    {
        for (i = 0; i < (int)(sizeof(NAMES) / sizeof(NAMES[0])); ++i)
        {
            if (dfm_eq(v->s, NAMES[i].name))
            {
                snprintf(out, 8, "#%06X", NAMES[i].rgb);
                return 1;
            }
        }
        return 0;
    }
    if (v->k == DV_INT && v->i >= 0 && v->i <= 0xFFFFFF)
    {
        unsigned n = (unsigned)v->i;
        snprintf(out, 8, "#%02X%02X%02X", n & 0xFF, (n >> 8) & 0xFF, (n >> 16) & 0xFF);
        return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* A font's size in points: Font.Size, else from Font.Height (pixels at the form's PPI); 0 none */
static int i_fontpt(const FOut *f, const DObj *o)
{
    if (dfm_prop(o, "Font.Size") != NULL)
        return (int)dfm_int(o, "Font.Size", 0);
    if (dfm_prop(o, "Font.Height") != NULL)
    {
        int64_t h = dfm_int(o, "Font.Height", 0);
        return (int)((h < 0 ? -h : h * 3 / 4) * 72 + f->ppi / 2) / f->ppi;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_pkind(const char *word)
{
    int i;
    for (i = 0; i < (int)(sizeof(i_PKINDS) / sizeof(i_PKINDS[0])); ++i)
    {
        if (strcmp(i_PKINDS[i][0], word) == 0)
            return i;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

typedef enum _ckind_t
{
    CK_NONE,      /* left out */
    CK_CONTROL,   /* a control of a kind gxPascal binds */
    CK_LAYOUT,    /* a container: its controls as a layout (titled: a GroupBox) */
    CK_RADIOS,    /* a RadioGroup: its radio buttons in a titled layout */
    CK_PAGES,     /* a PageControl: its pages, titled layouts one under another */
    CK_NONVISUAL, /* a menu, a timer, a dialog ...: not in the layout */
} ckind_t;

/* What a Delphi object becomes: *word the .nform kind of a control, *why what it lost (a fallback's) */
static ckind_t i_kind(const DObj *o, const char **word, const char **why)
{
    const NComp *c = ncomp_find(o->cls);
    int i;
    *word = NULL;
    *why = NULL;
    if (dfm_eq(o->cls, "TMainMenu") || dfm_eq(o->cls, "TPopupMenu") || dfm_eq(o->cls, "TMenuItem") || dfm_eq(o->cls, "TTimer"))
        return CK_NONVISUAL;
    if (dfm_eq(o->cls, "TGroupBox") || dfm_eq(o->cls, "TScrollBox") || dfm_eq(o->cls, "TFlowPanel") || dfm_eq(o->cls, "TGridPanel") ||
        dfm_eq(o->cls, "TTabSheet") || dfm_eq(o->cls, "TCategoryPanel"))
        return CK_LAYOUT;
    if (dfm_eq(o->cls, "TPanel") || dfm_eq(o->cls, "TToolBar"))
    {
        /* A panel with nothing inside shows its caption: a label */
        if (o->nkids == 0 && dfm_eq(o->cls, "TPanel"))
        {
            *word = "label";
            return CK_CONTROL;
        }
        return CK_LAYOUT;
    }
    if (dfm_eq(o->cls, "TRadioGroup"))
        return CK_RADIOS;
    if (dfm_eq(o->cls, "TPageControl"))
        return CK_PAGES;
    if (dfm_eq(o->cls, "TBevel"))
    {
        int64_t w = dfm_int(o, "Width", 50), h = dfm_int(o, "Height", 50);
        if (h <= 4 || dfm_eq(dfm_str(o, "Shape") != NULL ? dfm_str(o, "Shape") : "", "bsTopLine") || dfm_eq(dfm_str(o, "Shape") != NULL ? dfm_str(o, "Shape") : "", "bsBottomLine"))
            *word = "hline";
        else if (w <= 4 || dfm_eq(dfm_str(o, "Shape") != NULL ? dfm_str(o, "Shape") : "", "bsLeftLine") || dfm_eq(dfm_str(o, "Shape") != NULL ? dfm_str(o, "Shape") : "", "bsRightLine"))
            *word = "vline";
        else
            return CK_NONE;
        return CK_CONTROL;
    }
    if (dfm_eq(o->cls, "TComboBox"))
    {
        const char *st = dfm_str(o, "Style");
        *word = st != NULL && (dfm_eq(st, "csDropDownList") || dfm_eq(st, "csOwnerDrawFixed") || dfm_eq(st, "csOwnerDrawVariable")) ? "popup" : "combo";
        return CK_CONTROL;
    }
    if (dfm_eq(o->cls, "TCheckBox"))
    {
        *word = dfm_bool(o, "AllowGrayed", 0) ? "check3" : "check";
        return CK_CONTROL;
    }
    if (c != NULL && i_pkind(c->nform) >= 0)
    {
        *word = c->nform;
        return CK_CONTROL;
    }
    for (i = 0; i < (int)(sizeof(i_FALLBACK) / sizeof(i_FALLBACK[0])); ++i)
    {
        if (dfm_eq(o->cls, i_FALLBACK[i][0]))
        {
            *word = i_FALLBACK[i][1];
            *why = i_FALLBACK[i][2];
            return CK_CONTROL;
        }
    }
    /* Not a control (no size): a dialog, an image list, an action list ... */
    if (dfm_prop(o, "Width") == NULL && dfm_prop(o, "Height") == NULL)
        return CK_NONVISUAL;
    return CK_NONE;
}

/*---------------------------------------------------------------------------*/

/* The .nform event of a Delphi event for a kind, NULL for none gxPascal binds */
static const char *i_event(const char *word, const char *prop)
{
    int clicks = strcmp(word, "button") == 0 || strcmp(word, "check") == 0 || strcmp(word, "check3") == 0 || strcmp(word, "radio") == 0 || strcmp(word, "updown") == 0;
    int lists = strcmp(word, "listbox") == 0 || strcmp(word, "dirlist") == 0 || strcmp(word, "filelist") == 0;
    int pops = strcmp(word, "popup") == 0 || strcmp(word, "drivelist") == 0;
    if (dfm_eq(prop, "OnClick") && clicks)
        return "click";
    if (dfm_eq(prop, "OnClick") && lists)
        return "select";
    if (dfm_eq(prop, "OnChange") && (strcmp(word, "edit") == 0 || strcmp(word, "combo") == 0))
        return "change";
    if ((dfm_eq(prop, "OnChange") || dfm_eq(prop, "OnSelect")) && pops)
        return "select";
    if (dfm_eq(prop, "OnSelect") && strcmp(word, "combo") == 0)
        return "select";
    if ((dfm_eq(prop, "OnChange") || dfm_eq(prop, "OnScroll")) && strcmp(word, "slider") == 0)
        return "moved";
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* Its events: " on <event> <method>" each, the others told */
static void i_events(FOut *f, DBuf *props, const DObj *o, const char *word, const char *name)
{
    int i, moved = 0;
    for (i = 0; i < o->nprops; ++i)
    {
        const char *p = o->props[i].name;
        const DVal *v = o->props[i].v;
        const char *ev;
        if (strncmp(p, "On", 2) != 0 || v->k != DV_IDENT)
            continue;
        ev = i_event(word, p);
        /* a slider's one moved: OnChange first */
        if (ev != NULL && strcmp(ev, "moved") == 0)
        {
            if (moved++)
                continue;
        }
        if (ev != NULL)
            dbuf_printf(props, " on %s %s", ev, v->s);
        else
            i_note(f->im, "%s: %s: %s (%s) is not called: gxPascal's %s has no such event", f->file, name, p, v->s, word);
    }
}

/*---------------------------------------------------------------------------*/

/* The value of a descriptor's design property, from the Delphi object, into props (" <word> <value>") */
static void i_member(FOut *f, DBuf *props, const DObj *o, const char *word, const NCMember *m)
{
    const char *dp = m->name;
    const DVal *v;
    char color[8];
    if (dp == NULL || (m->flags & NCM_EXTRA) != 0)
        return;
    /* Delphi's encodings of what the descriptors name */
    if (strcmp(dp, "Font.Size") == 0)
    {
        int pt = i_fontpt(f, o);
        if (pt > 0 && pt != f->fontpt)
            dbuf_printf(props, " %s %d", m->nform, pt);
        return;
    }
    if (strcmp(dp, "Font.Bold") == 0 || strcmp(dp, "Font.Italic") == 0)
    {
        if (dfm_inset(o, "Font.Style", strcmp(dp, "Font.Bold") == 0 ? "fsBold" : "fsItalic"))
            dbuf_printf(props, " %s", m->nform);
        return;
    }
    if (strcmp(dp, "Password") == 0)
    {
        const char *pc = dfm_str(o, "PasswordChar");
        if (pc != NULL && *pc != '\0')
            dbuf_printf(props, " %s", m->nform);
        return;
    }
    if (strcmp(dp, "Vertical") == 0)
    {
        const char *orient = dfm_str(o, "Orientation"), *kind = dfm_str(o, "Kind");
        if ((orient != NULL && dfm_eq(orient, "trVertical")) || (kind != NULL && dfm_eq(kind, "sbVertical")))
            dbuf_printf(props, " %s", m->nform);
        return;
    }
    if (strcmp(dp, "Position") == 0)
    {
        /* a fraction of Min..Max (a TTrackBar's 0..10, the others' 0..100) */
        int64_t def = dfm_eq(o->cls, "TTrackBar") ? 10 : 100;
        int64_t lo = dfm_int(o, "Min", 0), hi = dfm_int(o, "Max", def), pos = dfm_int(o, "Position", lo);
        if (hi > lo && pos > lo)
            dbuf_printf(props, " %s %g", m->nform, (double)(pos - lo) / (double)(hi - lo));
        return;
    }
    if (strcmp(dp, "Checked") == 0)
    {
        const char *state = dfm_str(o, "State");
        if (dfm_bool(o, "Checked", 0) || (state != NULL && dfm_eq(state, "cbChecked")))
            dbuf_printf(props, " %s", m->nform);
        return;
    }
    if (strcmp(dp, "Items") == 0 || strcmp(dp, "Columns") == 0)
    {
        int i;
        if (strcmp(dp, "Items") == 0)
        {
            v = dfm_prop(o, "Items.Strings");
            for (i = 0; v != NULL && v->k == DV_LIST && i < v->nitems; ++i)
            {
                if (v->items[i]->k == DV_STR)
                {
                    dbuf_printf(props, " %s ", m->nform);
                    i_qstr(props, v->items[i]->s);
                }
            }
        }
        else
        {
            v = dfm_prop(o, "Columns");
            for (i = 0; v != NULL && v->k == DV_COLL && i < v->ncoll; ++i)
            {
                const char *cap = dfm_str(v->coll[i], "Caption");
                dbuf_printf(props, " %s ", m->nform);
                i_qstr(props, cap != NULL ? cap : "");
            }
        }
        return;
    }
    if (strcmp(dp, "Picture") == 0 || strcmp(dp, "Glyph") == 0)
    {
        char key[64];
        snprintf(key, sizeof(key), "%s.Data", dp);
        if (dfm_prop(o, key) != NULL)
            i_note(f->im, "%s: %s: its %s is left out (pictures are files in AESBuilder: set it in the designer)", f->file, o->name, dp);
        return;
    }
    if (strcmp(dp, "Width") == 0 && m->type == NCT_SIZE)
    {
        dbuf_printf(props, " %s %d %d", m->nform, i_px(f, dfm_int(o, "Width", 0)), i_px(f, dfm_int(o, "Height", 0)));
        return;
    }
    if (strcmp(dp, "Length") == 0)
    {
        dbuf_printf(props, " %s %d", m->nform, i_px(f, strcmp(word, "hline") == 0 ? dfm_int(o, "Width", 0) : dfm_int(o, "Height", 0)));
        return;
    }
    if (strcmp(dp, "Height") == 0)
    {
        /* an edit's: one line has the height it has */
        if (dfm_bool(o, "MultiLine", 0))
            dbuf_printf(props, " %s %d", m->nform, i_px(f, dfm_int(o, "Height", 0)));
        return;
    }
    if (strcmp(dp, "Text") == 0 && (dfm_eq(o->cls, "TMemo") || dfm_eq(o->cls, "TRichEdit")))
    {
        /* a memo's text is its Lines */
        const DVal *lines = dfm_prop(o, "Lines.Strings");
        DBuf t = {NULL, 0, 0};
        int i;
        for (i = 0; lines != NULL && lines->k == DV_LIST && i < lines->nitems; ++i)
        {
            if (i > 0)
                dbuf_add(&t, "\n");
            if (lines->items[i]->k == DV_STR)
                dbuf_add(&t, lines->items[i]->s);
        }
        if (t.len > 0)
        {
            dbuf_printf(props, " %s ", m->nform);
            i_qstr(props, t.p);
        }
        dbuf_free(&t);
        return;
    }
    if (strcmp(dp, "Caption") == 0 && strcmp(word, "label") == 0 && dfm_eq(o->cls, "TStatusBar"))
        dp = "SimpleText";
    if (strcmp(dp, "Text") == 0 && dfm_eq(o->cls, "TSpinEdit") && dfm_prop(o, "Value") != NULL)
    {
        dbuf_printf(props, " %s \"%lld\"", m->nform, (long long)dfm_int(o, "Value", 0));
        return;
    }

    v = dfm_prop(o, dp);
    if (v == NULL)
        return;
    switch (m->type)
    {
    case NCT_STR:
    case NCT_TEXT:
        if (v->k == DV_STR && *v->s != '\0')
        {
            /* a caption's & marks its access key (a label's, a button's ...) */
            char *text = strcmp(dp, "Caption") == 0 ? i_caption(v->s) : dfm_strdup(v->s);
            dbuf_printf(props, " %s ", m->nform);
            i_qstr(props, text);
            free(text);
        }
        break;
    case NCT_BOOL:
        if (v->k == DV_IDENT)
        {
            int on = dfm_eq(v->s, "True");
            if ((m->flags & NCM_INVERT) != 0)
                on = !on;
            if (on)
                dbuf_printf(props, " %s", m->nform);
        }
        break;
    case NCT_INT:
        if (v->k == DV_INT && !(strcmp(dp, "ItemIndex") == 0 && v->i < 0))
            dbuf_printf(props, " %s %lld", m->nform, (long long)v->i);
        break;
    case NCT_REAL:
        if (strcmp(dp, "Width") == 0)
            dbuf_printf(props, " %s %d", m->nform, i_px(f, dfm_int(o, "Width", 0)));
        else if (strcmp(dp, "Pen.Width") == 0)
        {
            if (dfm_int(o, "Pen.Width", 1) > 1)
                dbuf_printf(props, " %s %lld", m->nform, (long long)dfm_int(o, "Pen.Width", 1));
        }
        else if (v->k == DV_INT || v->k == DV_FLOAT)
            dbuf_printf(props, " %s %g", m->nform, v->k == DV_INT ? (double)v->i : v->f);
        break;
    case NCT_COLOR:
        if (i_color(v, color))
            dbuf_printf(props, " %s \"%s\"", m->nform, color);
        break;
    case NCT_ENUM:
        if (v->k == DV_IDENT)
        {
            /* taRightJustify, stCircle ...: the .nform's word (left, rectangle: what it is without one) */
            static const char *ENUMS[][2] = {{"taRightJustify", "right"}, {"taCenter", "center"}, {"stSquare", "square"}, {"stEllipse", "oval"},
                                             {"stCircle", "circle"}, {"stRoundRect", "roundrect"}, {"stRoundSquare", "roundsquare"}};
            int i;
            for (i = 0; i < (int)(sizeof(ENUMS) / sizeof(ENUMS[0])); ++i)
            {
                if (dfm_eq(v->s, ENUMS[i][0]) && ncomp_enum_index(m->values, ENUMS[i][1]) >= 0)
                    dbuf_printf(props, " %s %s", m->nform, ENUMS[i][1]);
            }
        }
        break;
    default:
        break;
    }
}

/*---------------------------------------------------------------------------*/

static void i_layout(FOut *f, const DObj *parent, int depth, const char *group);

/* A control after its cell's start: <kind> <name> { properties }, or the layout of a container */
static void i_cell(FOut *f, const DObj *o, int depth)
{
    const char *word = NULL, *why = NULL;
    ckind_t k = i_kind(o, &word, &why);
    if (k == CK_LAYOUT)
    {
        const char *title = dfm_eq(o->cls, "TGroupBox") || dfm_eq(o->cls, "TTabSheet") ? dfm_str(o, "Caption") : NULL;
        char *t = title != NULL ? i_caption(title) : NULL;
        i_field(f, o->name, NULL, NULL);
        if (dfm_eq(o->cls, "TScrollBox"))
            i_note(f->im, "%s: %s: a scroll box's controls are laid out as they are, with no scroll bars", f->file, o->name);
        i_layout(f, o, depth, t != NULL ? t : (dfm_eq(o->cls, "TGroupBox") ? "" : NULL));
        free(t);
        return;
    }
    if (k == CK_RADIOS)
    {
        /* RadioGroup1: array[0..n-1] of TRadioButton, in a titled layout of Columns columns */
        const DVal *items = dfm_prop(o, "Items.Strings");
        int n = items != NULL && items->k == DV_LIST ? items->nitems : 0, cols = (int)dfm_int(o, "Columns", 1), rows, i;
        int64_t sel = dfm_int(o, "ItemIndex", -1);
        const char *click = dfm_str(o, "OnClick");
        char *name = i_name(f, o), *title = i_caption(dfm_str(o, "Caption") != NULL ? dfm_str(o, "Caption") : "");
        char type[64];
        if (cols < 1)
            cols = 1;
        if (cols > n && n > 0)
            cols = n;
        rows = n > 0 ? (n + cols - 1) / cols : 1;
        dbuf_printf(&f->b, "layout %d %d {\n", cols, rows);
        {
            int d;
            for (d = 0; d < depth + 1; ++d)
                dbuf_add(&f->b, "    ");
        }
        dbuf_add(&f->b, "margin 18 8 8 8\n");
        {
            int d;
            for (d = 0; d < depth + 1; ++d)
                dbuf_add(&f->b, "    ");
        }
        dbuf_add(&f->b, "group ");
        i_qstr(&f->b, title);
        dbuf_add(&f->b, "\n");
        for (i = 0; i < n; ++i)
        {
            int d;
            char *text = i_caption(items->items[i]->k == DV_STR ? items->items[i]->s : "");
            for (d = 0; d < depth + 1; ++d)
                dbuf_add(&f->b, "    ");
            dbuf_printf(&f->b, "cell %d %d radio %s { index %d text ", i % cols, i / cols, name, i);
            i_qstr(&f->b, text);
            if (i == sel)
                dbuf_add(&f->b, " checked");
            if (!dfm_bool(o, "Enabled", 1))
                dbuf_add(&f->b, " disabled");
            if (click != NULL)
                dbuf_printf(&f->b, " on click %s", click);
            dbuf_add(&f->b, " }\n");
            free(text);
        }
        if (n == 0)
        {
            int d;
            for (d = 0; d < depth + 1; ++d)
                dbuf_add(&f->b, "    ");
            dbuf_add(&f->b, "cell 0 0 label\n");
            i_field(f, o->name, NULL, NULL);
        }
        else
        {
            snprintf(type, sizeof(type), "array[0..%d] of TRadioButton", n - 1);
            i_field(f, o->name, name, type);
            i_note(f->im, "%s: %s: a radio group is its radio buttons, %s[0] to %s[%d] (ItemIndex: the one Checked)", f->file, o->name, name, name, n - 1);
        }
        {
            int d;
            for (d = 0; d < depth; ++d)
                dbuf_add(&f->b, "    ");
        }
        dbuf_add(&f->b, "}\n");
        free(title);
        free(name);
        return;
    }
    if (k == CK_PAGES)
    {
        /* Its pages one under another, each a titled layout */
        int i, n = 0, d, row = 0;
        for (i = 0; i < o->nkids; ++i)
            n += dfm_eq(o->kids[i]->cls, "TTabSheet");
        i_field(f, o->name, NULL, NULL);
        i_note(f->im, "%s: %s: a page control's pages are one under another", f->file, o->name);
        dbuf_printf(&f->b, "layout 1 %d {\n", n > 0 ? n : 1);
        for (i = 0; i < o->nkids; ++i)
        {
            if (!dfm_eq(o->kids[i]->cls, "TTabSheet"))
                continue;
            for (d = 0; d < depth + 1; ++d)
                dbuf_add(&f->b, "    ");
            dbuf_printf(&f->b, "cell 0 %d ", row++);
            i_cell(f, o->kids[i], depth + 1);
        }
        if (n == 0)
        {
            for (d = 0; d < depth + 1; ++d)
                dbuf_add(&f->b, "    ");
            dbuf_add(&f->b, "cell 0 0 label\n");
        }
        for (d = 0; d < depth; ++d)
            dbuf_add(&f->b, "    ");
        dbuf_add(&f->b, "}\n");
        return;
    }

    {
        const NComp *c = ncomp_find(word);
        char *name = i_name(f, o);
        DBuf props = {NULL, 0, 0};
        uint32_t i;
        dbuf_printf(&f->b, "%s %s", word, name);
        if (why != NULL)
            i_note(f->im, "%s: %s: a %s is a %s here: %s", f->file, o->name, o->cls, word, why);
        if (dfm_eq(o->cls, "TPanel"))
        {
            /* a panel of nothing: its caption */
            const char *cap = dfm_str(o, "Caption");
            if (cap != NULL && *cap != '\0')
            {
                dbuf_add(&props, " text ");
                i_qstr(&props, cap);
            }
            dbuf_printf(&props, " width %d align center", i_px(f, dfm_int(o, "Width", 0)));
        }
        else
        {
            for (i = 0; c != NULL && i < c->nmembers; ++i)
            {
                if ((c->members[i].flags & NCM_DESIGN) != 0)
                    i_member(f, &props, o, word, &c->members[i]);
            }
        }
        if (!dfm_bool(o, "Visible", 1))
            i_note(f->im, "%s: %s: Visible = False: shown (hide it in FormCreate)", f->file, o->name);
        i_events(f, &props, o, word, o->name);
        if (props.p != NULL)
            dbuf_printf(&f->b, " {%s }", props.p);
        dbuf_add(&f->b, "\n");
        {
            const char *cls = i_PKINDS[i_pkind(word)][1];
            i_field(f, o->name, name, dfm_eq(o->cls, cls) ? NULL : cls);
        }
        dbuf_free(&props);
        free(name);
    }
}

/*---------------------------------------------------------------------------*/

/* nfplace's: the text, and a control after its cell's start */
typedef struct _place_t Place;
struct _place_t
{
    FOut *f;
    const DObj **kept;
};

static void i_place_add(void *ctx, const char *text)
{
    dbuf_add(&((Place *)ctx)->f->b, text);
}

static void i_place_cell(void *ctx, int item, int depth)
{
    Place *p = ctx;
    i_cell(p->f, p->kept[item], depth);
}

/*---------------------------------------------------------------------------*/

/* Things that are not controls, left out and told (menus and timers aside: the form's) */
static void i_nonvisual(FOut *f, const DObj *o)
{
    if (dfm_eq(o->cls, "TMainMenu") || dfm_eq(o->cls, "TMenuItem") || dfm_eq(o->cls, "TTimer"))
        return;
    i_field(f, o->name, NULL, NULL);
    if (dfm_eq(o->cls, "TPopupMenu"))
        i_note(f->im, "%s: %s: a pop-up menu is left out", f->file, o->name);
    else
        i_note(f->im, "%s: %s: a %s is left out (not a control: gxPascal has none)", f->file, o->name, o->cls);
}

/*---------------------------------------------------------------------------*/

/* "layout <cols> <rows> { ... }" for a container's controls, and the rest of its cell's line before it */
static void i_layout(FOut *f, const DObj *parent, int depth, const char *group)
{
    const DObj **kept = malloc(sizeof(DObj *) * (size_t)(parent->nkids > 0 ? parent->nkids : 1));
    NFRect *rects = malloc(sizeof(NFRect) * (size_t)(parent->nkids > 0 ? parent->nkids : 1));
    Place place;
    NFPlace pl;
    int nk = 0, i, width;
    for (i = 0; i < parent->nkids; ++i)
    {
        const DObj *o = parent->kids[i];
        const char *word, *why;
        ckind_t k = i_kind(o, &word, &why);
        if (k == CK_NONVISUAL)
        {
            i_nonvisual(f, o);
        }
        else if (k == CK_NONE)
        {
            i_field(f, o->name, NULL, NULL);
            i_note(f->im, "%s: %s: a %s has no gxPascal control (left out)", f->file, o->name, o->cls);
        }
        else
        {
            NFRect r;
            r.left = i_px(f, dfm_int(o, "Left", 0));
            r.top = i_px(f, dfm_int(o, "Top", 0));
            r.width = i_px(f, dfm_int(o, "Width", 0));
            r.height = i_px(f, dfm_int(o, "Height", 0));
            rects[nk] = r;
            kept[nk++] = o;
        }
    }
    width = i_px(f, dfm_prop(parent, "ClientWidth") != NULL ? dfm_int(parent, "ClientWidth", 0) : dfm_int(parent, "Width", 0));
    place.f = f;
    place.kept = kept;
    pl.ctx = &place;
    pl.unit = 1;
    pl.add = i_place_add;
    pl.cell = i_place_cell;
    nfplace_layout(&pl, rects, nk, depth, width, group);
    free(rects);
    free(kept);
}

/*---------------------------------------------------------------------------*/

/* Delphi's ShortCut (a virtual key, scShift $2000, scCtrl $4000, scAlt $8000) as the .nform's "Ctrl+S"; NULL none */
static char *i_shortcut(int64_t sc)
{
    static const struct
    {
        int vk;
        const char *name;
    } KEYS[] = {{0x08, "Back"}, {0x09, "Tab"}, {0x0D, "Enter"}, {0x1B, "Esc"}, {0x20, "Space"}, {0x21, "PgUp"}, {0x22, "PgDn"}, {0x23, "End"}, {0x24, "Home"}, {0x25, "Left"}, {0x26, "Up"}, {0x27, "Right"}, {0x28, "Down"}, {0x2D, "Ins"}, {0x2E, "Del"}};
    char key[16] = "", out[48];
    int vk = (int)(sc & 0xFF), i;
    if (sc <= 0)
        return NULL;
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
        snprintf(key, sizeof(key), "%c", vk);
    else if (vk >= 0x70 && vk <= 0x7B)
        snprintf(key, sizeof(key), "F%d", vk - 0x6F);
    for (i = 0; i < (int)(sizeof(KEYS) / sizeof(KEYS[0])) && key[0] == '\0'; ++i)
    {
        if (KEYS[i].vk == vk)
            snprintf(key, sizeof(key), "%s", KEYS[i].name);
    }
    if (key[0] == '\0')
        return NULL;
    snprintf(out, sizeof(out), "%s%s%s%s", (sc & 0x4000) ? "Ctrl+" : "", (sc & 0x2000) ? "Shift+" : "", (sc & 0x8000) ? "Alt+" : "", key);
    return dfm_strdup(out);
}

/*---------------------------------------------------------------------------*/

/* A TMenuItem: a menu when it has items inside (or it is on the bar), else an item; "-" a separator */
static void i_menu(FOut *f, const DObj *o, int depth, int bar)
{
    const char *caption = dfm_str(o, "Caption");
    const char *click = dfm_str(o, "OnClick");
    char *name;
    int i, d;
    for (d = 0; d < depth; ++d)
        dbuf_add(&f->b, "    ");
    if (!bar && caption != NULL && strcmp(caption, "-") == 0)
    {
        dbuf_add(&f->b, "separator\n");
        return;
    }
    name = i_name(f, o);
    i_field(f, o->name, name, NULL);
    if (bar || o->nkids > 0)
    {
        dbuf_printf(&f->b, "menu %s {\n", name);
        for (d = 0; d < depth + 1; ++d)
            dbuf_add(&f->b, "    ");
        dbuf_add(&f->b, "text ");
        i_qstr(&f->b, caption != NULL ? caption : "");
        dbuf_add(&f->b, "\n");
        if (!dfm_bool(o, "Enabled", 1))
        {
            for (d = 0; d < depth + 1; ++d)
                dbuf_add(&f->b, "    ");
            dbuf_add(&f->b, "disabled\n");
        }
        for (i = 0; i < o->nkids; ++i)
        {
            if (dfm_eq(o->kids[i]->cls, "TMenuItem"))
                i_menu(f, o->kids[i], depth + 1, 0);
        }
        for (d = 0; d < depth; ++d)
            dbuf_add(&f->b, "    ");
        dbuf_add(&f->b, "}\n");
        if (click != NULL)
            i_note(f->im, "%s: %s: a menu's OnClick (%s) is not called", f->file, o->name, click);
    }
    else
    {
        char *key = i_shortcut(dfm_int(o, "ShortCut", 0));
        dbuf_printf(&f->b, "item %s { text ", name);
        i_qstr(&f->b, caption != NULL ? caption : "");
        if (key != NULL)
        {
            dbuf_add(&f->b, " key ");
            i_qstr(&f->b, key);
        }
        if (dfm_bool(o, "Checked", 0))
            dbuf_add(&f->b, " checked");
        if (!dfm_bool(o, "Enabled", 1))
            dbuf_add(&f->b, " disabled");
        if (click != NULL)
            dbuf_printf(&f->b, " on click %s", click);
        dbuf_add(&f->b, " }\n");
        free(key);
    }
    if (!dfm_bool(o, "Visible", 1))
        i_note(f->im, "%s: %s: a hidden menu item is shown (set its Visible in FormCreate)", f->file, o->name);
    free(name);
}

/*---------------------------------------------------------------------------*/

/* The form's timers, wherever they are: timer <name> { interval <ms> [disabled] } */
static void i_timers(FOut *f, const DObj *o)
{
    int i;
    for (i = 0; i < o->nkids; ++i)
    {
        const DObj *t = o->kids[i];
        if (dfm_eq(t->cls, "TTimer"))
        {
            char *name = i_name(f, t);
            const char *handler = dfm_str(t, "OnTimer");
            char bound[200];
            dbuf_printf(&f->b, "    timer %s { interval %lld%s }\n", name, (long long)dfm_int(t, "Interval", 1000), dfm_bool(t, "Enabled", 1) ? "" : " disabled");
            i_field(f, t->name, name, NULL);
            snprintf(bound, sizeof(bound), "%sTimer", name);
            if (handler != NULL && !dfm_eq(handler, bound))
                i_note(f->im, "%s: %s: OnTimer is %s, but gxPascal calls %s: rename the method", f->file, t->name, handler, bound);
            free(name);
        }
        else if (t->nkids > 0 && !dfm_eq(t->cls, "TMainMenu") && !dfm_eq(t->cls, "TPopupMenu"))
        {
            i_timers(f, t);
        }
    }
}

/*---------------------------------------------------------------------------*/

static const DObj *i_find_obj(const DObj *o, const char *name)
{
    int i;
    if (dfm_eq(o->name, name))
        return o;
    for (i = 0; i < o->nkids; ++i)
    {
        const DObj *k = i_find_obj(o->kids[i], name);
        if (k != NULL)
            return k;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* The form's own events: FormCreate ... are bound by their names */
static void i_form_events(FOut *f, const DObj *root)
{
    static const char *const EVENTS[][2] = {{"OnCreate", "FormCreate"}, {"OnShow", "FormShow"}, {"OnHide", "FormHide"}, {"OnClose", "FormClose"}, {"OnCloseQuery", "FormCloseQuery"}, {"OnDestroy", "FormDestroy"}};
    int i, e;
    for (i = 0; i < root->nprops; ++i)
    {
        const char *p = root->props[i].name;
        const DVal *v = root->props[i].v;
        int known = 0;
        if (strncmp(p, "On", 2) != 0 || v->k != DV_IDENT)
            continue;
        for (e = 0; e < (int)(sizeof(EVENTS) / sizeof(EVENTS[0])); ++e)
        {
            if (dfm_eq(p, EVENTS[e][0]))
            {
                known = 1;
                if (!dfm_eq(v->s, EVENTS[e][1]))
                    i_note(f->im, "%s: %s is %s, but gxPascal calls %s: rename the method", f->file, p, v->s, EVENTS[e][1]);
            }
        }
        if (!known)
            i_note(f->im, "%s: the form's %s (%s) is not called: gxPascal's forms have no such event", f->file, p, v->s);
    }
}

/*---------------------------------------------------------------------------*/

/*
 * The form of a .dfm as a .nform (into f->b) and the fields its class keeps;
 * *formname the .nform's form (its class without the T)
 */
static int i_form(FOut *f, const DObj *root, char **formname)
{
    const char *cls = root->cls;
    const char *caption = dfm_str(root, "Caption");
    const char *menuname = dfm_str(root, "Menu");
    const DObj *menu = NULL;
    int i;
    *formname = dfm_strdup(cls[0] == 'T' || cls[0] == 't' ? cls + 1 : cls);
    f->ppi = (int)dfm_int(root, "PixelsPerInch", 96);
    if (f->ppi < 48)
        f->ppi = 96;
    f->fontpt = i_fontpt(f, root);
    if (f->fontpt == 0)
        f->fontpt = 8;
    if (root->inherited)
        i_note(f->im, "%s: an inherited form: only what this .dfm has is imported", f->file);
    if (cls[0] != 'T' && cls[0] != 't')
        i_note(f->im, "%s: its class %s has no T: gxPascal's forms are T<form>", f->file, cls);

    dbuf_printf(&f->b, "form %s {\n", *formname);
    if (caption != NULL)
    {
        dbuf_add(&f->b, "    title ");
        i_qstr(&f->b, caption);
        dbuf_add(&f->b, "\n");
    }
    /* The main menu: the form's Menu, or its one TMainMenu */
    if (menuname != NULL)
        menu = i_find_obj(root, menuname);
    for (i = 0; i < root->nkids && menu == NULL; ++i)
    {
        if (dfm_eq(root->kids[i]->cls, "TMainMenu"))
            menu = root->kids[i];
    }
    for (i = 0; i < root->nkids; ++i)
    {
        if (dfm_eq(root->kids[i]->cls, "TMainMenu"))
        {
            i_field(f, root->kids[i]->name, NULL, NULL);
            if (root->kids[i] != menu)
                i_note(f->im, "%s: %s: a second main menu is left out", f->file, root->kids[i]->name);
        }
    }
    if (menu != NULL)
    {
        for (i = 0; i < menu->nkids; ++i)
            i_menu(f, menu->kids[i], 1, 1);
    }
    i_timers(f, root);
    i_form_events(f, root);
    dbuf_add(&f->b, "    ");
    i_layout(f, root, 1, NULL);
    dbuf_add(&f->b, "}\n");
    return 1;
}

/*---------------------------------------------------------------------------*/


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
 * section, method or property), each as the .nform has its control: another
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

/* A unit, and its form when it has one: <base>.pas and <base>.nform; *hasform whether it made a form */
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
            else if (ancestor != NULL && (dfm_eq(ancestor, "TDataModule") || dfm_eq(ancestor, "TFrame")))
                i_note(im, "%s: a %s is not a form: its components are left out", dfile, ancestor);
            else
            {
                FOut f;
                char *formname = NULL;
                int i;
                memset(&f, 0, sizeof(f));
                f.im = im;
                f.file = dfile;
                if (ancestor != NULL && !dfm_eq(ancestor, "TForm"))
                    i_note(im, "%s: %s is a %s: gxPascal's forms are TForm's", dfile, root->cls, ancestor);
                i_form(&f, root, &formname);
                i_fields(&f, after, text, &edits);
                snprintf(name, sizeof(name), "%s.nform", base);
                i_output(im, name, dbuf_take(&f.b));
                *hasform = 1;
                free(formname);
                i_free(&f.names);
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
        /* no form: its {$R *.nform} goes too */
        int i;
        for (i = 0; i < edits.n; ++i)
        {
            if (strcmp(edits.p[i].with, "{$R *.nform}") == 0)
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
                dbuf_printf(&b, "    file \"%s.nform\"\n", units.p[i]);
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
