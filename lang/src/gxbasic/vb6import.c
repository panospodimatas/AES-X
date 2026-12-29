/*
 * AES-X
 * gxBasic: VB6 projects into gxBasic's files
 *
 * A VB6 form's header is a tree of Begin <type> <name> ... End blocks with
 * "Key = Value" lines; positions and sizes are in twips (15 to a pixel at
 * 96 dpi). Each form becomes its code (name.frm) and its form (name.xfm, the
 * form file AESBuilder writes, Delphi's text format): each control an object
 * of its VCL class where VB6 had it, in pixels; Menus the form's TMainMenu,
 * Timers its TTimers.
 */

#include "gxbasic.inl"
#include "vb6import.h"
#include "form/xfm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct _slist_t SList;
struct _slist_t
{
    char **p;
    int n;
    int cap;
};

typedef struct _ctl_t Ctl;
struct _ctl_t
{
    char *type; /* VB.CommandButton */
    char *name;
    SList keys;
    SList values; /* strings without their quotes; NULL: in the .frx */
    SList raws;   /* (A13 V7) as a user control's Props have them: "text", True, 12 */
    Ctl **kids;
    int nkids;
    int cap;
    int left, top, width, height; /* twips */
    int ends[4];                  /* a Line's X1, Y1, X2, Y2 */
};

struct _vbimport_t
{
    FPtr_vbimport_decode decode;
    int has_vbp;
    char *name;    /* the project's */
    char *startup; /* the startup form's name, or "Sub Main" */
    SList files;   /* as the .vbp names them */
    SList src_names;
    SList src_texts; /* UTF-8, '\n' lines */
    SList out_names;
    SList out_texts;
    SList notes;
    int noted_refs; /* References and Objects: one note each */
    int noted_ocx;
};

/* Words a form's controls may not be named (the run time's, C's) */
static const char *i_RESERVED[] = {"margin", "group", "col", "row", "cell", "auto", "break", "case", "char", "const", "continue",
                                   "default", "do", "double", "else", "enum", "extern", "float", "for", "goto", "if", "inline", "int",
                                   "long", "register", "restrict", "return", "short", "signed", "sizeof", "static", "struct", "switch",
                                   "typedef", "union", "unsigned", "void", "volatile", "while", NULL};

/* Windows-1252's 0x80 to 0x9F */
static const uint16_t i_CP1252[32] = {0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
                                      0x2039, 0x0152, 0x8D, 0x017D, 0x8F, 0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
                                      0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178};

/*---------------------------------------------------------------------------*/

static char *i_strndup(const char *s, size_t n)
{
    char *d = malloc(n + 1);
    memcpy(d, s, n);
    d[n] = '\0';
    return d;
}

/*---------------------------------------------------------------------------*/

static char *i_strdup(const char *s)
{
    return i_strndup(s, strlen(s));
}

/*---------------------------------------------------------------------------*/

/* Takes s */
static void i_add(SList *l, char *s)
{
    if (l->n == l->cap)
    {
        l->cap = l->cap ? l->cap * 2 : 16;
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
    memset(l, 0, sizeof(*l));
}

/*---------------------------------------------------------------------------*/

static void i_note(VBImport *im, const char *fmt, ...)
{
    char text[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    i_add(&im->notes, i_strdup(text));
}

/*---------------------------------------------------------------------------*/

static int i_is_utf8(const unsigned char *s, uint32_t size)
{
    uint32_t i = 0;
    while (i < size)
    {
        int n = s[i] < 0x80 ? 0 : (s[i] >> 5) == 6 ? 1 : (s[i] >> 4) == 14 ? 2 : (s[i] >> 3) == 30 ? 3 : -1;
        int k;
        if (n < 0 || i + (uint32_t)n >= size + (n == 0 ? 1 : 0))
            return 0;
        for (k = 1; k <= n; ++k)
        {
            if ((s[i + (uint32_t)k] >> 6) != 2)
                return 0;
        }
        i += (uint32_t)n + 1;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/* The text in UTF-8 with '\n' lines: as it is when it is UTF-8 already, else from ANSI */
static char *i_decode(VBImport *im, const char *text, uint32_t size)
{
    Buf b = {NULL, 0, 0};
    char *utf = NULL, *out = NULL, *w = NULL;
    const char *c;
    if (size >= 3 && memcmp(text, "\xEF\xBB\xBF", 3) == 0)
    {
        text += 3;
        size -= 3;
    }
    if (i_is_utf8((const unsigned char *)text, size))
    {
        utf = i_strndup(text, size);
    }
    else if (im->decode != NULL)
    {
        utf = im->decode(text, size);
    }
    else
    {
        uint32_t i;
        for (i = 0; i < size; ++i)
        {
            unsigned char ch = (unsigned char)text[i];
            uint32_t cp = ch < 0x80 ? ch : (ch < 0xA0 ? i_CP1252[ch - 0x80] : ch);
            char enc[4];
            if (cp < 0x80)
                enc[0] = (char)cp, buf_addn(&b, enc, 1);
            else if (cp < 0x800)
                enc[0] = (char)(0xC0 | (cp >> 6)), enc[1] = (char)(0x80 | (cp & 0x3F)), buf_addn(&b, enc, 2);
            else
                enc[0] = (char)(0xE0 | (cp >> 12)), enc[1] = (char)(0x80 | ((cp >> 6) & 0x3F)), enc[2] = (char)(0x80 | (cp & 0x3F)), buf_addn(&b, enc, 3);
        }
        utf = i_strndup(b.p != NULL ? b.p : "", b.len);
        buf_free(&b);
    }

    /* CR LF to LF */
    out = malloc(strlen(utf) + 1);
    for (c = utf, w = out; *c != '\0'; ++c)
    {
        if (!(*c == '\r' && c[1] == '\n'))
            *w++ = *c;
    }
    *w = '\0';
    free(utf);
    return out;
}

/*---------------------------------------------------------------------------*/

VBImport *vbimport_create(FPtr_vbimport_decode decode)
{
    VBImport *im = calloc(1, sizeof(VBImport));
    im->decode = decode;
    return im;
}

/*---------------------------------------------------------------------------*/

void vbimport_destroy(VBImport **im)
{
    VBImport *m = *im;
    free(m->name);
    free(m->startup);
    i_free(&m->files);
    i_free(&m->src_names);
    i_free(&m->src_texts);
    i_free(&m->out_names);
    i_free(&m->out_texts);
    i_free(&m->notes);
    free(m);
    *im = NULL;
}

/*---------------------------------------------------------------------------*/

static char *i_trim(char *s)
{
    char *e;
    while (*s == ' ' || *s == '\t')
        s++;
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r'))
        *--e = '\0';
    return s;
}

/*---------------------------------------------------------------------------*/

/* "Text" or Text: without the quotes */
static char *i_unquote(const char *s)
{
    size_t n = strlen(s);
    if (n >= 2 && s[0] == '"' && s[n - 1] == '"')
        return i_strndup(s + 1, n - 2);
    return i_strdup(s);
}

/*---------------------------------------------------------------------------*/

/* The next line of *text (without its '\n'), malloc'd; NULL at the end */
static char *i_line(const char **text)
{
    const char *s = *text, *e;
    if (*s == '\0')
        return NULL;
    e = strchr(s, '\n');
    if (e == NULL)
        e = s + strlen(s);
    *text = *e == '\n' ? e + 1 : e;
    return i_strndup(s, (size_t)(e - s));
}

/*---------------------------------------------------------------------------*/

/* text has word somewhere, case aside */
static int i_names(const char *text, const char *word)
{
    size_t n = strlen(word), i;
    for (; *text != '\0'; ++text)
    {
        for (i = 0; i < n && (text[i] >= 'A' && text[i] <= 'Z' ? text[i] - 'A' + 'a' : text[i]) == word[i]; ++i)
            ;
        if (i == n)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* A type library whose classes gxBasic has itself */
static int i_ownlib(const char *value)
{
    static const char *const libs[] = {"scrrun.dll", "vbscript.dll", "msxml", "winhttp", "dao360.dll", "dao350.dll", "dao2535.tlb", "dao2532.tlb", "dao3032.dll", "acedao.dll", NULL};
    int i;
    for (i = 0; libs[i] != NULL; ++i)
        if (i_names(value, libs[i]))
            return 1;
    return 0;
}

/*---------------------------------------------------------------------------*/

void vbimport_project(VBImport *im, const char *text, uint32_t size)
{
    char *utf = i_decode(im, text, size), *line;
    const char *c = utf;
    im->has_vbp = 1;
    while ((line = i_line(&c)) != NULL)
    {
        char *eq = strchr(line, '='), *key, *value;
        if (eq == NULL)
        {
            free(line);
            continue;
        }
        *eq = '\0';
        key = i_trim(line);
        value = i_trim(eq + 1);
        if (gx_eq(key, "Form") || gx_eq(key, "UserControl"))
        {
            i_add(&im->files, i_strdup(value));
        }
        else if (gx_eq(key, "Module") || gx_eq(key, "Class"))
        {
            /* Name; path */
            char *semi = strchr(value, ';');
            i_add(&im->files, i_strdup(i_trim(semi != NULL ? semi + 1 : value)));
        }
        else if (gx_eq(key, "Name"))
        {
            free(im->name);
            im->name = i_unquote(value);
        }
        else if (gx_eq(key, "Startup"))
        {
            free(im->startup);
            im->startup = i_unquote(value);
        }
        else if (gx_eq(key, "Type") && !gx_eq(value, "Exe"))
        {
            i_note(im, "the project: a VB6 %s project, imported as a program", value);
        }
        else if (gx_eq(key, "Reference") && i_ownlib(value))
        {
            /* (A13 V6) Dictionary, FileSystemObject, RegExp, DOMDocument, XMLHTTP, WinHttpRequest and DAO's Database are
             * gxBasic's own */
        }
        else if (gx_eq(key, "Object") && (i_names(value, "mswinsck.ocx") || i_names(value, "comdlg32.ocx")))
        {
            /* Winsock and CommonDialog: objects of the form's code */
        }
        else if (gx_eq(key, "Reference") && !im->noted_refs)
        {
            i_note(im, "the project: its References (type libraries, COM) are left out: gxBasic has no COM");
            im->noted_refs = 1;
        }
        else if (gx_eq(key, "Object") && !im->noted_ocx)
        {
            i_note(im, "the project: its ActiveX controls (.ocx) are left out");
            im->noted_ocx = 1;
        }
        else if (gx_eq(key, "Designer") || gx_eq(key, "PropertyPage") || gx_eq(key, "UserDocument") || gx_eq(key, "RelatedDoc"))
        {
            i_note(im, "the project: %s %s is left out", key, value);
        }
        free(line);
    }
    free(utf);
}

/*---------------------------------------------------------------------------*/

uint32_t vbimport_nfiles(const VBImport *im)
{
    return (uint32_t)im->files.n;
}

/*---------------------------------------------------------------------------*/

const char *vbimport_file_name(const VBImport *im, uint32_t index)
{
    return index < (uint32_t)im->files.n ? im->files.p[index] : NULL;
}

/*---------------------------------------------------------------------------*/

void vbimport_source(VBImport *im, const char *name, const char *text, uint32_t size)
{
    i_add(&im->src_names, i_strdup(name));
    i_add(&im->src_texts, i_decode(im, text, size));
}

/*---------------------------------------------------------------------------*/

/* The file name alone: "Forms\Main.frm" is "Main.frm" */
static const char *i_filename(const char *path)
{
    const char *a = strrchr(path, '\\'), *b = strrchr(path, '/');
    const char *s = a > b ? a : b;
    return s != NULL ? s + 1 : path;
}

/*---------------------------------------------------------------------------*/

static int i_ext(const char *name, const char *ext)
{
    size_t n = strlen(name), e = strlen(ext);
    return n > e && gx_eq(name + n - e, ext);
}

/*---------------------------------------------------------------------------*/

static void i_output(VBImport *im, const char *name, char *text)
{
    i_add(&im->out_names, i_strdup(name));
    i_add(&im->out_texts, text);
}

/*---------------------------------------------------------------------------*/
/* Forms                                                                     */
/*---------------------------------------------------------------------------*/

static void i_ctl_free(Ctl *c)
{
    int i;
    for (i = 0; i < c->nkids; ++i)
        i_ctl_free(c->kids[i]);
    free(c->kids);
    free(c->type);
    free(c->name);
    i_free(&c->keys);
    i_free(&c->values);
    i_free(&c->raws);
    free(c);
}

/*---------------------------------------------------------------------------*/

static const char *i_prop(const Ctl *c, const char *key)
{
    int i;
    for (i = 0; i < c->keys.n; ++i)
    {
        if (gx_eq(c->keys.p[i], key))
            return c->values.p[i] != NULL ? c->values.p[i] : "";
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

static int i_has_frx(const Ctl *c, const char *key)
{
    int i;
    for (i = 0; i < c->keys.n; ++i)
    {
        if (gx_eq(c->keys.p[i], key))
            return c->values.p[i] == NULL;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int i_num(const Ctl *c, const char *key, int def)
{
    const char *v = i_prop(c, key);
    return v != NULL && *v != '\0' ? atoi(v) : def;
}

/*---------------------------------------------------------------------------*/

static int i_true(const Ctl *c, const char *key)
{
    const char *v = i_prop(c, key);
    return v != NULL && (gx_eq(v, "True") || atoi(v) != 0);
}

/*---------------------------------------------------------------------------*/

/* A property's value: "text" (with "" for a quote) without its quotes, "x.frx":0 or $"x.frx":0 as NULL, else up to a comment */
static char *i_value(const char *raw, int *frx)
{
    *frx = 0;
    if (raw[0] == '$')
    {
        *frx = 1;
        return NULL;
    }
    if (raw[0] == '"')
    {
        Buf b = {NULL, 0, 0};
        const char *c = raw + 1;
        char *s;
        for (; *c != '\0'; ++c)
        {
            if (*c == '"' && c[1] == '"')
                buf_addn(&b, c++, 1);
            else if (*c == '"')
                break;
            else
                buf_addn(&b, c, 1);
        }
        s = i_strndup(b.p != NULL ? b.p : "", b.len);
        buf_free(&b);
        if (*c == '"' && c[1] == ':')
        {
            /* "Main.frx":000A: the value is in the .frx */
            free(s);
            *frx = 1;
            return NULL;
        }
        return s;
    }
    {
        const char *q = strchr(raw, '\'');
        char *s = i_strndup(raw, q != NULL ? (size_t)(q - raw) : strlen(raw));
        char *t = i_trim(s);
        char *r = i_strdup(t);
        free(s);
        return r;
    }
}

/*---------------------------------------------------------------------------*/

/* (A13 V7) A property's value as gxBasic's PropertyBag reads it (gxrt's gxbag.c): a text in its quotes, True and False
 * where VB6's comment says so, else as it is */
static char *i_raw(const char *raw)
{
    const char *q;
    char *s, *r;
    if (raw[0] == '"')
    {
        const char *c;
        for (c = raw + 1; *c != '\0' && (*c != '"' || c[1] == '"'); ++c)
            c += *c == '"';
        return i_strndup(raw, (size_t)(c - raw) + (*c == '"'));
    }
    q = strchr(raw, '\'');
    if (q != NULL && (strncmp(q, "'True", 5) == 0 || strncmp(q, "'False", 6) == 0))
        return i_strdup(q[1] == 'T' ? "True" : "False");
    s = i_strndup(raw, q != NULL ? (size_t)(q - raw) : strlen(raw));
    r = i_strdup(i_trim(s));
    free(s);
    return r;
}

/*---------------------------------------------------------------------------*/

/* The header's tree; *code: where the code starts */
static Ctl *i_parse_form(VBImport *im, const char *file, const char *text, const char **code)
{
    Ctl *stack[64], *root = NULL;
    int depth = 0, pdepth = 0;
    char group[64] = "";
    const char *c = text;
    char *line;
    *code = text + strlen(text);
    while ((line = i_line(&c)) != NULL)
    {
        char *t = i_trim(line);
        if (strncmp(t, "BeginProperty", 13) == 0)
        {
            if (pdepth++ == 0)
            {
                char *n = i_trim(t + 13), *sp = strchr(n, ' ');
                snprintf(group, sizeof(group), "%.*s", sp != NULL ? (int)(sp - n) : (int)strlen(n), n);
            }
        }
        else if (strncmp(t, "EndProperty", 11) == 0)
        {
            pdepth = pdepth > 0 ? pdepth - 1 : 0;
        }
        else if (strncmp(t, "Begin ", 6) == 0 && depth < 64)
        {
            Ctl *ctl = calloc(1, sizeof(Ctl));
            char *ty = i_trim(t + 6), *sp = strchr(ty, ' ');
            ctl->type = i_strndup(ty, sp != NULL ? (size_t)(sp - ty) : strlen(ty));
            ctl->name = i_strdup(sp != NULL ? i_trim(sp) : "");
            if (depth == 0)
            {
                root = ctl;
            }
            else
            {
                Ctl *p = stack[depth - 1];
                if (p->nkids == p->cap)
                {
                    p->cap = p->cap ? p->cap * 2 : 8;
                    p->kids = realloc(p->kids, sizeof(Ctl *) * (size_t)p->cap);
                }
                p->kids[p->nkids++] = ctl;
            }
            stack[depth++] = ctl;
        }
        else if (strcmp(t, "End") == 0 && pdepth == 0 && depth > 0)
        {
            depth--;
            if (depth == 0)
            {
                *code = c;
                free(line);
                break;
            }
        }
        else if (depth > 0 && strchr(t, '=') != NULL)
        {
            char *eq = strchr(t, '='), *key, *value;
            int frx = 0;
            *eq = '\0';
            key = i_trim(t);
            value = i_value(i_trim(eq + 1), &frx);
            if (pdepth > 0)
            {
                char full[160];
                snprintf(full, sizeof(full), "%s.%s", group, key);
                i_add(&stack[depth - 1]->keys, i_strdup(full));
            }
            else
            {
                i_add(&stack[depth - 1]->keys, i_strdup(key));
            }
            i_add(&stack[depth - 1]->values, value);
            i_add(&stack[depth - 1]->raws, i_raw(i_trim(eq + 1)));
        }
        else if (depth == 0 && strncmp(t, "Object", 6) == 0 && !im->noted_ocx)
        {
            i_note(im, "%s: its ActiveX controls (.ocx) are left out", file);
            im->noted_ocx = 1;
        }
        free(line);
    }
    return root;
}

/*---------------------------------------------------------------------------*/

static double i_real(const Ctl *c, const char *key, double def)
{
    const char *v = i_prop(c, key);
    return v != NULL && *v != '\0' ? atof(v) : def;
}

/* What has a ScaleMode */
static int i_has_scale(const Ctl *c)
{
    return gx_eq(c->type, "VB.Form") || gx_eq(c->type, "VB.UserControl") || gx_eq(c->type, "VB.PictureBox");
}

/* A place on it in its ScaleMode's units, in twips */
static int i_place(const Ctl *on, const char *key, const Ctl *c, int down)
{
    /* twips, points, pixels, characters (120 by 240 twips), inches, millimetres, centimetres */
    static const double units[] = {0, 1, 20, 15, 120, 1440, 1440 / 25.4, 1440 / 2.54};
    double v = i_real(c, key, 0);
    int mode = on != NULL && i_has_scale(on) ? i_num(on, "ScaleMode", 1) : 1;
    if (mode > 0 && mode <= 7)
        v *= mode == 4 && down ? 240 : units[mode];
    else if (mode == 0)
    {
        /* its own: so many units inside its border (a picture box's is 2 pixels, a flat one's 1) */
        int box = gx_eq(on->type, "VB.PictureBox"), border = !box || i_num(on, "BorderStyle", 1) == 0 ? 0 : i_num(on, "Appearance", 1) == 0 ? 30 : 60;
        double size = box ? (down ? on->height : on->width) - border : i_num(on, down ? "ClientHeight" : "ClientWidth", down ? on->height : on->width);
        double n = i_real(on, down ? "ScaleHeight" : "ScaleWidth", 0);
        v = (v - i_real(on, down ? "ScaleTop" : "ScaleLeft", 0)) * (n != 0 && size > 0 ? size / n : 1);
    }
    return (int)(v < 0 ? v - 0.5 : v + 0.5);
}

/* Where the control is, in twips (a Line by its ends): VB6 keeps places and sizes in twips whatever the ScaleMode of
 * what they are on, but a Line's ends in its units */
static void i_geometry(Ctl *c, const Ctl *on)
{
    int i;
    if (gx_eq(c->type, "VB.Line"))
    {
        int x1 = c->ends[0] = i_place(on, "X1", c, 0), y1 = c->ends[1] = i_place(on, "Y1", c, 1);
        int x2 = c->ends[2] = i_place(on, "X2", c, 0), y2 = c->ends[3] = i_place(on, "Y2", c, 1);
        c->left = x1 < x2 ? x1 : x2;
        c->top = y1 < y2 ? y1 : y2;
        c->width = abs(x2 - x1);
        c->height = abs(y2 - y1);
    }
    else
    {
        c->left = i_num(c, "Left", 0);
        c->top = i_num(c, "Top", 0);
        c->width = i_num(c, "Width", 0);
        c->height = i_num(c, "Height", 0);
    }
    for (i = 0; i < c->nkids; ++i)
        i_geometry(c->kids[i], c);
}

/*---------------------------------------------------------------------------*/

static int i_px(int twips)
{
    return twips > 0 ? (twips + 7) / 15 : 0;
}

/*---------------------------------------------------------------------------*/

/* A form being written */
typedef struct _fout_t FOut;
struct _fout_t
{
    VBImport *im;
    const char *file;
    SList names;   /* given so far */
    SList dialogs; /* the CommonDialogs' and Winsocks' declarations: objects of the form's code */
    int noted_frx;
    char *winlist; /* (A13 V7) the menu with WindowList */
};

/*---------------------------------------------------------------------------*/

/* The VCL class for a VB6 control (the descriptors' class), NULL for none */
static const char *i_class(const Ctl *c)
{
    const char *t = c->type;
    if (gx_eq(t, "VB.Label"))
        return "TLabel";
    if (gx_eq(t, "VB.CommandButton"))
        return "TButton";
    if (gx_eq(t, "VB.TextBox"))
        return "TEdit";
    if (gx_eq(t, "VB.CheckBox"))
        return "TCheckBox";
    if (gx_eq(t, "VB.OptionButton"))
        return "TRadioButton";
    if (gx_eq(t, "VB.ComboBox"))
        return i_num(c, "Style", 0) == 2 ? "TDropDownList" : "TComboBox";
    if (gx_eq(t, "VB.ListBox"))
        return "TListBox";
    if (gx_eq(t, "VB.DirListBox"))
        return "TDirectoryListBox";
    if (gx_eq(t, "VB.FileListBox"))
        return "TFileListBox";
    if (gx_eq(t, "VB.HScrollBar") || gx_eq(t, "VB.VScrollBar"))
        return "TScrollBar";
    if (gx_eq(t, "VB.Frame"))
        return "TGroupBox";
    if (gx_eq(t, "VB.PictureBox"))
        return c->nkids > 0 ? "TPanel" : "TPictureBox";
    if (gx_eq(t, "VB.Image"))
        return "TImage";
    if (gx_eq(t, "VB.Shape"))
        return "TShape";
    if (gx_eq(t, "VB.DriveListBox"))
        return "TDriveComboBox";
    if (gx_eq(t, "VB.Line"))
        return "TLine";
    if (gx_eq(t, "VB.Data"))
        return "TDataControl";
    return NULL;
}

/*---------------------------------------------------------------------------*/

static int i_reserved(const char *name)
{
    int i;
    for (i = 0; i_RESERVED[i] != NULL; ++i)
    {
        if (strcmp(i_RESERVED[i], name) == 0)
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* The control's name in the form: a C name, unique; an element of a control array is <name>_<index> (its Index
 * says so), the array's name shared */
static char *i_name(FOut *f, const Ctl *c)
{
    char name[160];
    int i, n = 1;
    snprintf(name, sizeof(name), "%s", c->name);
    if (i_prop(c, "Index") != NULL && !i_reserved(name))
    {
        char el[200];
        for (i = 0; i < f->names.n && !gx_eq(f->names.p[i], name); ++i)
            ;
        if (i == f->names.n)
            i_add(&f->names, i_strdup(name));
        snprintf(el, sizeof(el), "%s_%d", name, i_num(c, "Index", 0));
        return i_strdup(el);
    }
    if (i_reserved(name))
    {
        char was[160];
        snprintf(was, sizeof(was), "%s", name);
        snprintf(name, sizeof(name), "%s_", was);
        i_note(f->im, "%s: %s is a reserved word in a form: the control is %s", f->file, was, name);
    }
    for (;;)
    {
        int used = 0;
        for (i = 0; i < f->names.n; ++i)
            used |= gx_eq(f->names.p[i], name);
        if (!used)
            break;
        snprintf(name + strlen(c->name), sizeof(name) - strlen(c->name), "_%d", ++n);
    }
    i_add(&f->names, i_strdup(name));
    return i_strdup(name);
}

/*---------------------------------------------------------------------------*/

/* A design property by its descriptor word (the component's Delphi name for it), its value as the .xfm writes it */
static void i_word(XfmObj *o, const char *word, const char *value)
{
    const NComp *comp = ncomp_find(o->cls);
    const NCMember *m = comp != NULL ? ncomp_design(comp, word) : NULL;
    if (m != NULL && m->name != NULL)
        xfm_set(o, m->name, value);
}

/* A string property */
static void i_text(XfmObj *o, const char *name, const char *s)
{
    char *q = xfm_quote(s);
    xfm_set(o, name, q);
    free(q);
}

/* A colour property (&H00BBGGRR&, VB6's TColor; a system colour &H800000nn&) as Delphi's $00BBGGRR, or -n */
static void i_color(XfmObj *o, const Ctl *c, const char *key, const char *name)
{
    const char *v = i_prop(c, key);
    unsigned long n;
    char b[24];
    if (v == NULL || (v[0] != '&' || (v[1] != 'H' && v[1] != 'h')))
        return;
    n = strtoul(v + 2, NULL, 16);
    if ((n & 0xFF000000ul) != 0)
        snprintf(b, sizeof(b), "%ld", (long)(int32_t)(0xFF000000ul | (n & 0xFF)));
    else
        snprintf(b, sizeof(b), "$%08lX", n);
    xfm_set(o, name, b);
}

/*---------------------------------------------------------------------------*/

/* A control that is an object of the form's code: its declaration */
static void i_declare(FOut *f, const char *format, const char *name)
{
    char b[400];
    snprintf(b, sizeof(b), format, name);
    i_add(&f->dialogs, i_strdup(b));
}

/*---------------------------------------------------------------------------*/

static void i_controls(FOut *f, XfmObj *parent, Ctl **items, int n);

/* A ScaleMode that gxBasic does not start with (pixels) and that is not VB6's own (twips: the guide says so) */
static void i_scale_notes(FOut *f, const Ctl *c, const Ctl *root)
{
    int i, mode = i_num(c, "ScaleMode", 1);
    if (i_has_scale(c) && mode != 1 && mode != 3 && mode >= 0 && mode <= 7 && (c == root || c->nkids == 0))
    {
        char to[160];
        const char *own = c == root ? "" : c->name, *dot = c == root ? "" : ".";
        double x = i_real(c, "ScaleLeft", 0), y = i_real(c, "ScaleTop", 0);
        if (mode == 0)
            snprintf(to, sizeof(to), "%.60s%sScale (%g, %g)-(%g, %g)", own, dot, x, y, x + i_real(c, "ScaleWidth", 1), y + i_real(c, "ScaleHeight", 1));
        else
            snprintf(to, sizeof(to), "%.60s%sScaleMode = %d", own, dot, mode);
        i_note(f->im, "%s: %s: its coordinates start in pixels: put %s in %s", f->file, c->name, to,
               gx_eq(root->type, "VB.UserControl") ? "UserControl_Initialize" : "Form_Load");
    }
    for (i = 0; i < c->nkids; ++i)
        i_scale_notes(f, c->kids[i], root);
}

/* One control: its object in parent, where VB6 had it (pixels), its properties */
static void i_control(FOut *f, XfmObj *parent, Ctl *c)
{
    const char *cls = i_class(c), *v;
    char *name = i_name(f, c);
    XfmObj *o = xfm_new(cls, name);
    char b[64];
    xfm_add(parent, o, -1);
    if (i_prop(c, "Index") != NULL)
    {
        snprintf(b, sizeof(b), "%d", i_num(c, "Index", 0));
        xfm_set(o, "Index", b);
    }
    if (strcmp(cls, "TLine") == 0)
    {
        /* A line: its ends, its pen (VB6's BorderStyle, 0-6) */
        static const char *ends[] = {"X1", "Y1", "X2", "Y2"};
        int i;
        for (i = 0; i < 4; ++i)
        {
            int t = c->ends[i];
            xfm_set_int(o, ends[i], t < 0 ? -i_px(-t) : i_px(t));
        }
        i_color(o, c, "BorderColor", "Pen.Color");
        if (i_num(c, "BorderWidth", 1) > 1)
            xfm_set_int(o, "Pen.Width", i_num(c, "BorderWidth", 1));
        if (i_num(c, "BorderStyle", 1) != 1)
            xfm_set_int(o, "BorderStyle", i_num(c, "BorderStyle", 1));
    }
    else
    {
        if (gx_eq(c->type, "VB.VScrollBar"))
            xfm_set(o, "Kind", "sbVertical");
        xfm_set_int(o, "Left", i_px(c->left));
        xfm_set_int(o, "Top", i_px(c->top));
        xfm_set_int(o, "Width", i_px(c->width));
        xfm_set_int(o, "Height", i_px(c->height));
    }

    /* The text: a Caption (its '&' kept: the access key), or a TextBox's and a ComboBox's Text */
    v = i_prop(c, (gx_eq(c->type, "VB.TextBox") || strcmp(cls, "TComboBox") == 0) ? "Text" : "Caption");
    if (v != NULL && *v != '\0' && strcmp(cls, "TDropDownList") != 0 && strcmp(cls, "TListBox") != 0 && strcmp(cls, "TPanel") != 0)
        i_text(o, (gx_eq(c->type, "VB.TextBox") || strcmp(cls, "TComboBox") == 0) ? "Text" : "Caption", v);
    if ((i_has_frx(c, "Text") || i_has_frx(c, "List") || i_has_frx(c, "Picture") || i_has_frx(c, "Caption")) && !f->noted_frx)
    {
        i_note(f->im, "%s: %s: what VB6 kept in the .frx (lists, pictures, long texts) is left out", f->file, c->name);
        f->noted_frx = 1;
    }
    v = i_prop(c, "ToolTipText");
    if (v != NULL && *v != '\0')
        i_text(o, "Hint", v);
    v = i_prop(c, "Tag");
    if (v != NULL && *v != '\0')
        i_text(o, "Tag", v);
    if (i_prop(c, "TabIndex") != NULL)
        xfm_set_int(o, "TabOrder", i_num(c, "TabIndex", 0));
    v = i_prop(c, "Pattern");
    if (strcmp(cls, "TFileListBox") == 0 && v != NULL && *v != '\0' && strcmp(v, "*.*") != 0)
    {
        char *q = xfm_quote(v);
        i_word(o, "pattern", q);
        free(q);
    }
    if ((strcmp(cls, "TFileListBox") == 0 || strcmp(cls, "TListBox") == 0) && i_num(c, "MultiSelect", 0) != 0)
        i_word(o, "multisel", "True");
    if ((strcmp(cls, "TListBox") == 0 || strcmp(cls, "TComboBox") == 0 || strcmp(cls, "TDropDownList") == 0) && i_true(c, "Sorted"))
        xfm_set(o, "Sorted", "True");
    if (strcmp(cls, "TPictureBox") == 0 && i_true(c, "AutoSize"))
        xfm_set(o, "AutoSize", "True");
    if (strcmp(cls, "TImage") == 0 && i_true(c, "Stretch"))
        xfm_set(o, "Stretch", "True");
    if (strcmp(cls, "TPictureBox") == 0)
    {
        i_color(o, c, "ForeColor", "Font.Color");
        i_color(o, c, "BackColor", "Color");
    }
    if (strcmp(cls, "TShape") == 0)
    {
        /* VB6's Shape 0-5 (rectangle, square, oval, circle, rounded rectangle, rounded square), its colours, its
         * FillStyle and BackStyle (VB6's own words: the member layer has them) */
        static const char *shapes[] = {"rectangle", "square", "oval", "circle", "roundrect", "roundsquare"};
        int sh = i_num(c, "Shape", 0);
        xfm_set(o, "Shape", shapes[sh >= 0 && sh <= 5 ? sh : 0]);
        i_color(o, c, "BorderColor", "Pen.Color");
        i_color(o, c, "FillColor", "Brush.Color");
        i_color(o, c, "BackColor", "BackColor");
        xfm_set_int(o, "FillStyle", i_num(c, "FillStyle", 1));
        xfm_set_int(o, "BackStyle", i_num(c, "BackStyle", 0));
        xfm_set_int(o, "Pen.Width", i_num(c, "BorderWidth", 1));
    }
    if ((strcmp(cls, "TLabel") == 0 || strcmp(cls, "TEdit") == 0) && i_num(c, "Alignment", 0) != 0)
        xfm_set(o, "Alignment", i_num(c, "Alignment", 0) == 1 ? "taRightJustify" : "taCenter");
    if (strcmp(cls, "TEdit") == 0)
    {
        if (i_true(c, "MultiLine"))
            i_word(o, "multiline", "True");
        v = i_prop(c, "PasswordChar");
        if (v != NULL && *v != '\0')
            i_text(o, "PasswordChar", v);
        if (i_num(c, "MaxLength", 0) > 0)
            xfm_set_int(o, "MaxLength", i_num(c, "MaxLength", 0));
        if (i_true(c, "Locked"))
            i_word(o, "readonly", "True");
    }
    if ((strcmp(cls, "TCheckBox") == 0 && i_num(c, "Value", 0) == 1) || (strcmp(cls, "TRadioButton") == 0 && i_true(c, "Value")))
        xfm_set(o, "Checked", "True");
    if (strcmp(cls, "TScrollBar") == 0)
    {
        /* Its numbers, VB6's own where the form's file has none: 0 to 32767, by 1 */
        static const char *nums[] = {"Min", "Max", "SmallChange", "LargeChange"};
        int i;
        for (i = 0; i < 4; ++i)
            xfm_set_int(o, nums[i], i_num(c, nums[i], i == 0 ? 0 : i == 1 ? 32767 : 1));
        xfm_set_int(o, "Position", i_num(c, "Value", i_num(c, "Min", 0)));
    }

    if (strcmp(cls, "TDataControl") == 0)
    {
        /* (A13 V7) Its database and its records; what is VB6's own where the file has none is left out */
        static const char *const texts[] = {"DatabaseName", "RecordSource"};
        static const char *const nums[] = {"RecordsetType", "BOFAction", "EOFAction", "Options"};
        int i;
        for (i = 0; i < 2; ++i)
            if ((v = i_prop(c, texts[i])) != NULL && *v != '\0')
                i_text(o, texts[i], v);
        for (i = 0; i < 4; ++i)
            if (i_num(c, nums[i], i == 0) != (i == 0))
                xfm_set_int(o, nums[i], i_num(c, nums[i], 0));
        if (i_true(c, "ReadOnly"))
            xfm_set(o, "ReadOnly", "True");
        if (i_true(c, "Exclusive"))
            xfm_set(o, "Exclusive", "True");
        v = i_prop(c, "DatabaseName");
        if (v != NULL && strlen(v) > 4 && gx_eq(v + strlen(v) - 4, ".mdb"))
            i_note(f->im, "%s: %s: gxBasic's databases are SQLite's: %s has to be made into one", f->file, c->name, v);
    }
    /* A Data control, (A13 V7) a PictureBox: a form's strip */
    if ((strcmp(cls, "TDataControl") == 0 || gx_eq(c->type, "VB.PictureBox")) && i_num(c, "Align", 0) >= 1 && i_num(c, "Align", 0) <= 4)
    {
        static const char *const al[] = {"alTop", "alBottom", "alLeft", "alRight"};
        xfm_set(o, "Align", al[i_num(c, "Align", 0) - 1]);
    }
    /* (and what shows one of its fields) */
    v = i_prop(c, "DataSource");
    if (v != NULL && *v != '\0')
        i_text(o, "DataSource", v);
    v = i_prop(c, "DataField");
    if (v != NULL && *v != '\0')
        i_text(o, "DataField", v);

    /* The font: its size when not VB6's 8.25 points, bold, italic */
    v = i_prop(c, "Font.Size");
    if (v != NULL && atof(v) > 0 && (atof(v) < 8.2 || atof(v) > 8.3))
        xfm_set_int(o, "Font.Size", (int)(atof(v) + 0.5));
    if (i_num(c, "Font.Weight", 400) >= 700)
        xfm_set(o, "Font.Bold", "True");
    if (i_true(c, "Font.Italic"))
        xfm_set(o, "Font.Italic", "True");
    if (i_prop(c, "Enabled") != NULL && !i_true(c, "Enabled"))
        xfm_set(o, "Enabled", "False");
    if (i_prop(c, "Visible") != NULL && !i_true(c, "Visible"))
        xfm_set(o, "Visible", "False");
    if (strcmp(cls, "TGroupBox") == 0 || strcmp(cls, "TPanel") == 0)
    {
        if (strcmp(cls, "TPanel") == 0)
        {
            xfm_set(o, "BevelOuter", "bvNone");
            xfm_set(o, "Caption", "''");
        }
        i_controls(f, o, c->kids, c->nkids);
    }
    free(name);
}

/* (A13 V7) Is type ("Project1.Meter") one of the program's own user controls?  Its name, in the .ctl's own case: to be
 * freed; NULL: no */
static char *i_ucname(const VBImport *im, const char *type)
{
    const char *dot = strrchr(type, '.');
    int i;
    for (i = 0; dot != NULL && i < im->src_names.n; ++i)
    {
        const char *p = i_ext(im->src_names.p[i], ".ctl") ? strstr(im->src_texts.p[i], "Begin VB.UserControl ") : NULL;
        size_t n;
        if (p == NULL)
            continue;
        p += 21;
        n = strcspn(p, " \t\r\n");
        if (n == strlen(dot + 1))
        {
            char *name = i_strndup(p, n);
            if (gx_eq(name, dot + 1))
                return name;
            free(name);
        }
    }
    return NULL;
}

/* One of those: its place and what a form gives any control, the rest its own properties (Props) */
static void i_usercontrol(FOut *f, XfmObj *parent, Ctl *c, const char *cls)
{
    static const char *const theirs[] = {"Left", "Top", "Width", "Height", "Index", "TabIndex", "TabStop", "ToolTipText", "Tag", "Visible", "DataSource",
                                         "DataField", "DataMember", "DataFormat", "Align", "CausesValidation", "HelpContextID", "WhatsThisHelpID", "DragIcon", "DragMode",
                                         "_ExtentX", "_ExtentY", "_Version", "_StockProps", NULL};
    static const char *const texts[] = {"ToolTipText", "Hint", "Tag", "Tag", "DataSource", "DataSource", "DataField", "DataField", NULL};
    char *name = i_name(f, c);
    XfmObj *o = xfm_new("TUserControl", name);
    Buf props = {NULL, 0, 0};
    const char *v;
    int i, k;
    xfm_add(parent, o, -1);
    if (i_prop(c, "Index") != NULL)
        xfm_set_int(o, "Index", i_num(c, "Index", 0));
    xfm_set_int(o, "Left", i_px(c->left));
    xfm_set_int(o, "Top", i_px(c->top));
    xfm_set_int(o, "Width", i_px(c->width));
    xfm_set_int(o, "Height", i_px(c->height));
    for (i = 0; texts[i] != NULL; i += 2)
        if ((v = i_prop(c, texts[i])) != NULL && *v != '\0')
            i_text(o, texts[i + 1], v);
    if (i_prop(c, "TabIndex") != NULL)
        xfm_set_int(o, "TabOrder", i_num(c, "TabIndex", 0));
    if (i_prop(c, "TabStop") == NULL || i_true(c, "TabStop"))
        xfm_set(o, "TabStop", "True");      /* (one with controls that take the focus has none: the run time's to say) */
    if (i_prop(c, "Visible") != NULL && !i_true(c, "Visible"))
        xfm_set(o, "Visible", "False");
    if (i_num(c, "Align", 0) >= 1 && i_num(c, "Align", 0) <= 4)
    {
        static const char *const al[] = {"alTop", "alBottom", "alLeft", "alRight"};
        xfm_set(o, "Align", al[i_num(c, "Align", 0) - 1]);
    }
    i_text(o, "ControlClass", cls);
    for (i = 0; i < c->keys.n; ++i)
    {
        for (k = 0; theirs[k] != NULL && !gx_eq(theirs[k], c->keys.p[i]); ++k)
            ;
        if (theirs[k] != NULL || strchr(c->keys.p[i], '.') != NULL)
            continue;                       /* (an object of its own, a font: not in a form's file here) */
        if (c->values.p[i] == NULL)
            i_note(f->im, "%s: %s: its %s is in the .frx: left out", f->file, c->name, c->keys.p[i]);
        else
            buf_printf(&props, "%s%s=%s", props.len > 0 ? "\n" : "", c->keys.p[i], c->raws.p[i]);
    }
    if (props.len > 0)
        xfm_set_strings(o, "Props.Strings", props.p);
    buf_free(&props);
    i_controls(f, o, c->kids, c->nkids);    /* (a ControlContainer's) */
    free(name);
}

/* The controls of a container (the form, a frame), in its object */
static void i_controls(FOut *f, XfmObj *parent, Ctl **items, int n)
{
    int i;
    for (i = 0; i < n; ++i)
    {
        Ctl *c = items[i];
        char *uc = i_class(c) == NULL ? i_ucname(f->im, c->type) : NULL;
        if (uc != NULL)
        {
            i_usercontrol(f, parent, c, uc);
            free(uc);
        }
        else if (i_class(c) != NULL)
        {
            i_control(f, parent, c);
        }
        else if (gx_eq(c->type, "VB.Menu") || gx_eq(c->type, "VB.Timer"))
        {
            /* The form's menu bar and timers: i_menu(), i_timers() */
        }
        else if (gx_eq(c->type, "MSComDlg.CommonDialog"))
        {
            /* Not a control: gxBasic's CommonDialog object, declared in the form's code */
            i_declare(f, "Private %s As New CommonDialog", c->name);
            i_note(f->im, "%s: %s: the CommonDialog is gxBasic's object (Private %s As New CommonDialog)", f->file, c->name, c->name);
        }
        else if (gx_eq(c->type, "MSWinsockLib.Winsock") && i_prop(c, "Index") == NULL)
        {
            /* (A13 V6) Nor is it one here: the run time's Winsock, its events the form's code's */
            static const char *const props[] = {"Protocol", "RemoteHost", "RemotePort", "LocalPort", NULL};
            int k;
            i_declare(f, "Private WithEvents %s As New Winsock", c->name);
            i_note(f->im, "%s: %s: the Winsock is gxBasic's object (Private WithEvents %s As New Winsock)", f->file, c->name, c->name);
            for (k = 0; props[k] != NULL; ++k)
                if (i_prop(c, props[k]) != NULL)
                    i_note(f->im, "%s: %s: set its %s in Form_Load (%s)", f->file, c->name, props[k], i_prop(c, props[k]));
        }
        else
        {
            i_note(f->im, "%s: %s: a %s has no gxBasic control (left out)", f->file, c->name, c->type);
        }
    }
}

/*---------------------------------------------------------------------------*/

/* VB6's Shortcut (^O, +^S, %{F4}, {DEL}) as text (Ctrl+O ...); NULL for none */
static char *i_shortcut(const char *s)
{
    static const char *KEYS[][2] = {{"DEL", "Del"}, {"DELETE", "Del"}, {"INSERT", "Ins"}, {"INS", "Ins"}, {"BKSP", "Back"}, {"BACKSPACE", "Back"}};
    char mods[32] = "", key[16] = "", out[64];
    int i;
    for (; *s == '^' || *s == '+' || *s == '%'; ++s)
        strcat(mods, *s == '^' ? "Ctrl+" : (*s == '+' ? "Shift+" : "Alt+"));
    if (s[0] == '{')
    {
        const char *e = strchr(s, '}');
        if (e == NULL || e - s - 1 >= (int)sizeof(key))
            return NULL;
        snprintf(key, sizeof(key), "%.*s", (int)(e - s - 1), s + 1);
        for (i = 0; i < (int)(sizeof(KEYS) / sizeof(KEYS[0])); ++i)
        {
            if (gx_eq(key, KEYS[i][0]))
                snprintf(key, sizeof(key), "%s", KEYS[i][1]);
        }
    }
    else if ((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= '0' && s[0] <= '9'))
    {
        key[0] = s[0];
        key[1] = '\0';
    }
    if (key[0] == '\0')
        return NULL;
    snprintf(out, sizeof(out), "%s%s", mods, key);
    return i_strdup(out);
}

/*---------------------------------------------------------------------------*/

/* A VB.Menu: a TMenuItem (its items inside), "-" a separator */
static void i_menu(FOut *f, XfmObj *parent, Ctl *c)
{
    const char *caption = i_prop(c, "Caption");
    char *name = NULL, *key = NULL;
    XfmObj *o;
    int i;
    if (caption != NULL && strcmp(caption, "-") == 0)
    {
        char sep[64];
        xfm_unique_name(parent, "TMenuItem", sep, sizeof(sep));
        o = xfm_new("TMenuItem", sep);
        xfm_add(parent, o, -1);
        xfm_set(o, "Caption", "'-'");
        return;
    }
    name = i_name(f, c);
    o = xfm_new("TMenuItem", name);
    xfm_add(parent, o, -1);
    if (i_prop(c, "Index") != NULL)
        xfm_set_int(o, "Index", i_num(c, "Index", 0));
    /* The access key stays: '&' marks it in a menu too */
    i_text(o, "Caption", caption != NULL ? caption : "");
    key = i_prop(c, "Shortcut") != NULL ? i_shortcut(i_prop(c, "Shortcut")) : NULL;
    if (key != NULL)
        i_text(o, "ShortCut", key);
    if (i_true(c, "Checked"))
        xfm_set(o, "Checked", "True");
    if (i_true(c, "WindowList") && f->winlist == NULL)
        f->winlist = i_strdup(name);
    if (i_prop(c, "Enabled") != NULL && !i_true(c, "Enabled"))
        xfm_set(o, "Enabled", "False");
    for (i = 0; i < c->nkids; ++i)
    {
        if (gx_eq(c->kids[i]->type, "VB.Menu"))
            i_menu(f, o, c->kids[i]);
    }
    if (i_prop(c, "Visible") != NULL && !i_true(c, "Visible"))
        xfm_set(o, "Visible", "False");   /* (what a PopupMenu pops up is often hidden) */
    free(key);
    free(name);
}

/*---------------------------------------------------------------------------*/

/* The Timers of a container and those inside it: TTimer objects of the form */
static void i_timers(FOut *f, XfmObj *form, Ctl *c)
{
    int i;
    for (i = 0; i < c->nkids; ++i)
    {
        Ctl *t = c->kids[i];
        if (gx_eq(t->type, "VB.Timer"))
        {
            char *name = i_name(f, t);
            XfmObj *o = xfm_new("TTimer", name);
            xfm_add(form, o, -1);
            xfm_set_int(o, "Interval", i_num(t, "Interval", 0));
            if (i_prop(t, "Enabled") != NULL && !i_true(t, "Enabled"))
                xfm_set(o, "Enabled", "False");
            free(name);
        }
        else if (t->nkids > 0 && !gx_eq(t->type, "VB.Menu"))
        {
            i_timers(f, form, t);
        }
    }
}

/*---------------------------------------------------------------------------*/

/* The form's code, its CommonDialogs and Winsocks declared after its Attribute and Option lines */
static void i_dialogs(Buf *out, const char *code, const SList *dialogs)
{
    const char *at = code, *nl = strstr(code, "\r\n") != NULL ? "\r\n" : "\n";
    int i;
    for (;;)
    {
        const char *e = strchr(at, '\n');
        const char *s = at;
        while (*s == ' ' || *s == '\t')
            ++s;
        if (e == NULL || !(strncmp(s, "Attribute ", 10) == 0 || strncmp(s, "Option ", 7) == 0 || *s == '\r' || *s == '\n'))
            break;
        at = e + 1;
    }
    buf_addn(out, code, (size_t)(at - code));
    for (i = 0; i < dialogs->n; ++i)
        buf_printf(out, "%s%s", dialogs->p[i], nl);
    if (dialogs->n > 0)
        buf_add(out, nl);
    buf_add(out, at);
}

/*---------------------------------------------------------------------------*/

/* A VB6 form: name.frm (its code) and name.xfm (its form, as AESBuilder writes one); *vbname the form's name */
static void i_form(VBImport *im, const char *file, const char *text, char **vbname)
{
    const char *code = NULL;
    Ctl *root = i_parse_form(im, file, text, &code);
    char base[256];
    FOut f;
    Buf out = {NULL, 0, 0};
    XfmObj *form;
    const char *dot = strrchr(i_filename(file), '.');
    int i, menus = 0, uc = i_ext(file, ".ctl");     /* (A13 V7) a user control's: its own ground is all it has of a form */
    snprintf(base, sizeof(base), "%.*s", dot != NULL ? (int)(dot - i_filename(file)) : (int)strlen(i_filename(file)), i_filename(file));
    *vbname = NULL;
    if (root == NULL)
    {
        i_note(im, "%s: no VB6 %s in it (left out)", file, uc ? "user control" : "form");
        return;
    }
    if (uc)
        snprintf(base, sizeof(base), "%s", root->name);     /* (its class's name: what its controls' ControlClass says) */

    memset(&f, 0, sizeof(f));
    f.im = im;
    f.file = i_filename(file);
    i_geometry(root, NULL);
    i_scale_notes(&f, root, root);

    form = xfm_new("TForm", i_reserved(root->name) ? "vbform" : root->name);
    if (i_prop(root, "Caption") != NULL && !uc)
        i_text(form, "Caption", i_prop(root, "Caption"));
    xfm_set_int(form, "ClientWidth", i_px(i_num(root, "ClientWidth", root->width)));
    xfm_set_int(form, "ClientHeight", i_px(i_num(root, "ClientHeight", root->height)));
    {
        /* its frame, where and how it opens (VB6's numbers) */
        static const char *borders[] = {"bsNone", "bsSingle", NULL, "bsDialog", "bsToolWindow", "bsSizeToolWin"};
        int border = i_num(root, "BorderStyle", 2), start = i_num(root, "StartUpPosition", 3), state = i_num(root, "WindowState", 0);
        if (uc)
            border = 2, start = 3, state = 0;
        if (border >= 0 && border <= 5 && borders[border] != NULL)
            xfm_set(form, "BorderStyle", borders[border]);
        if (start == 1 || start == 2)
            xfm_set(form, "Position", start == 1 ? "poOwnerFormCenter" : "poScreenCenter");
        if (state == 1 || state == 2)
            xfm_set(form, "WindowState", state == 1 ? "wsMinimized" : "wsMaximized");
        if (i_true(root, "KeyPreview"))
            xfm_set(form, "KeyPreview", "True");
        if (!gx_eq(root->type, "VB.MDIForm") || i_prop(root, "BackColor") == NULL || strstr(i_prop(root, "BackColor"), "8000000C") == NULL)
            i_color(form, root, "BackColor", "Color");      /* (an MDI form's own colour is the workspace's) */
        /* (A13 V7) an MDI form; its children: Windows gives one that can be sized its place and size */
        if (gx_eq(root->type, "VB.MDIForm"))
        {
            xfm_set(form, "FormStyle", "fsMDIForm");
            if (i_prop(root, "Picture") != NULL)
                i_note(im, "%s: an MDI form's Picture is not shown", f.file);
        }
        else if (i_true(root, "MDIChild"))
        {
            xfm_set(form, "FormStyle", "fsMDIChild");
            xfm_set(form, "Position", border == 2 || border == 5 ? "poDefault" : "poDefaultPosOnly");
        }
    }
    i_controls(&f, form, root->kids, root->nkids);
    i_timers(&f, form, root);
    for (i = 0; i < root->nkids; ++i)
        menus |= gx_eq(root->kids[i]->type, "VB.Menu");
    if (menus)
    {
        XfmObj *bar = xfm_new("TMainMenu", "MainMenu1");
        xfm_add(form, bar, -1);
        xfm_set(form, "Menu", "MainMenu1");
        for (i = 0; i < root->nkids; ++i)
        {
            if (gx_eq(root->kids[i]->type, "VB.Menu"))
                i_menu(&f, bar, root->kids[i]);
        }
        if (f.winlist != NULL && (gx_eq(root->type, "VB.MDIForm") || i_true(root, "MDIChild")))
            xfm_set(form, "WindowMenu", f.winlist);
        free(f.winlist);
    }
    {
        char name[300];
        char *xfm = xfm_write(form);
        snprintf(name, sizeof(name), "%s.xfm", base);
        i_output(im, name, xfm);
        snprintf(name, sizeof(name), "%s%s", base, uc ? ".ctl" : ".frm");
        i_dialogs(&out, code, &f.dialogs);
        i_output(im, name, i_strndup(out.p != NULL ? out.p : "", out.len));
    }
    *vbname = i_strdup(root->name);
    xfm_free(form);
    buf_free(&out);
    i_free(&f.names);
    i_free(&f.dialogs);
    i_ctl_free(root);
}

/*---------------------------------------------------------------------------*/

/* The project's name as a C name: Project1, "My App" is My_App */
static char *i_project_name(const char *name)
{
    char *s = i_strdup(name != NULL && *name != '\0' ? name : "Project1"), *c;
    for (c = s; *c != '\0'; ++c)
    {
        if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '_'))
            *c = '_';
    }
    if (*s >= '0' && *s <= '9')
    {
        char *t = malloc(strlen(s) + 2);
        t[0] = '_';
        strcpy(t + 1, s);
        free(s);
        s = t;
    }
    return s;
}

/*---------------------------------------------------------------------------*/

void vbimport_run(VBImport *im)
{
    SList forms = {NULL, 0, 0}, others = {NULL, 0, 0};
    int i, start = -1;

    /* What the .vbp names and nobody gave */
    for (i = 0; i < im->files.n; ++i)
    {
        int k, found = 0;
        for (k = 0; k < im->src_names.n; ++k)
            found |= gx_eq(i_filename(im->src_names.p[k]), i_filename(im->files.p[i]));
        if (!found)
            i_note(im, "%s: not found", im->files.p[i]);
    }

    for (i = 0; i < im->src_names.n; ++i)
    {
        const char *name = im->src_names.p[i], *text = im->src_texts.p[i];
        if (i_ext(name, ".frm") || i_ext(name, ".ctl"))
        {
            char *vbname = NULL;
            i_form(im, name, text, &vbname);
            if (vbname != NULL && i_ext(name, ".ctl"))
            {
                char file[300];
                snprintf(file, sizeof(file), "%s.ctl", vbname);
                i_add(&others, i_strdup(file));
                snprintf(file, sizeof(file), "%s.xfm", vbname);
                i_add(&others, i_strdup(file));
                free(vbname);
            }
            else if (vbname != NULL)
            {
                char base[256];
                const char *dot = strrchr(i_filename(name), '.');
                snprintf(base, sizeof(base), "%.*s", (int)(dot - i_filename(name)), i_filename(name));
                if (start < 0 && im->startup != NULL && gx_eq(vbname, im->startup))
                    start = forms.n;
                i_add(&forms, i_strdup(base));
                free(vbname);
            }
        }
        else if (i_ext(name, ".bas") || i_ext(name, ".cls"))
        {
            i_output(im, i_filename(name), i_strdup(text));
            i_add(&others, i_strdup(i_filename(name)));
        }
        else
        {
            i_note(im, "%s: not a form, module, class or user control (left out)", name);
        }
    }

    /* The project: the startup form first, as gxBasic starts the first form without a Sub Main */
    if (im->has_vbp)
    {
        Buf b = {NULL, 0, 0};
        char *pname = i_project_name(im->name);
        char file[300];
        int f;
        buf_printf(&b, "project %s {\n    target x64\n    config debug\n", pname);
        for (f = -1; f < forms.n; ++f)
        {
            int at = f < 0 ? start : f;
            if (at < 0 || (f >= 0 && f == start))
                continue;
            buf_printf(&b, "    file \"%s.frm\"\n    file \"%s.xfm\"\n", forms.p[at], forms.p[at]);
        }
        for (f = 0; f < others.n; ++f)
            buf_printf(&b, "    file \"%s\"\n", others.p[f]);
        buf_add(&b, "}\n");
        snprintf(file, sizeof(file), "%s.nproj", pname);
        i_output(im, file, i_strndup(b.p, b.len));
        if (im->startup != NULL && !gx_eq(im->startup, "Sub Main") && start < 0)
            i_note(im, "the project: its startup form %s was not found", im->startup);
        buf_free(&b);
        free(pname);
    }
    i_free(&forms);
    i_free(&others);
}

/*---------------------------------------------------------------------------*/

uint32_t vbimport_noutputs(const VBImport *im)
{
    return (uint32_t)im->out_names.n;
}

/*---------------------------------------------------------------------------*/

const char *vbimport_output_name(const VBImport *im, uint32_t index)
{
    return index < (uint32_t)im->out_names.n ? im->out_names.p[index] : NULL;
}

/*---------------------------------------------------------------------------*/

const char *vbimport_output(const VBImport *im, uint32_t index, uint32_t *size)
{
    if (index >= (uint32_t)im->out_texts.n)
        return NULL;
    if (size != NULL)
        *size = (uint32_t)strlen(im->out_texts.p[index]);
    return im->out_texts.p[index];
}

/*---------------------------------------------------------------------------*/

uint32_t vbimport_nnotes(const VBImport *im)
{
    return (uint32_t)im->notes.n;
}

/*---------------------------------------------------------------------------*/

const char *vbimport_note(const VBImport *im, uint32_t index)
{
    return index < (uint32_t)im->notes.n ? im->notes.p[index] : NULL;
}
