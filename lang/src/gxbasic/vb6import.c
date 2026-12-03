/*
 * AES Everywhere
 * gxBasic: VB6 projects into gxBasic's files
 *
 * A VB6 form's header is a tree of Begin <type> <name> ... End blocks with
 * "Key = Value" lines; positions and sizes are in twips (15 to a pixel at
 * 96 dpi). NAppGUI places controls in grids, so the controls of a container
 * are sorted into rows (those that overlap by half their height share one),
 * each row left to right. Rows with as many controls, their columns lined up,
 * make one grid (labels beside edits); otherwise each row is a layout of its
 * own. The gaps between become the margins. Menus become the form's menu bar,
 * Timers its timers.
 */

#include "gxbasic.inl"
#include "vb6import.h"
#include "../nform/nfplace.h"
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
    Ctl **kids;
    int nkids;
    int cap;
    int left, top, width, height; /* twips */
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

/* Words nform keeps for itself, and C's */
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
        if (nb_eq(key, "Form"))
        {
            i_add(&im->files, i_strdup(value));
        }
        else if (nb_eq(key, "Module") || nb_eq(key, "Class"))
        {
            /* Name; path */
            char *semi = strchr(value, ';');
            i_add(&im->files, i_strdup(i_trim(semi != NULL ? semi + 1 : value)));
        }
        else if (nb_eq(key, "Name"))
        {
            free(im->name);
            im->name = i_unquote(value);
        }
        else if (nb_eq(key, "Startup"))
        {
            free(im->startup);
            im->startup = i_unquote(value);
        }
        else if (nb_eq(key, "Type") && !nb_eq(value, "Exe"))
        {
            i_note(im, "the project: a VB6 %s project, imported as a program", value);
        }
        else if (nb_eq(key, "Reference") && !im->noted_refs)
        {
            i_note(im, "the project: its References (type libraries, COM) are left out: gxBasic has no COM");
            im->noted_refs = 1;
        }
        else if (nb_eq(key, "Object") && !im->noted_ocx)
        {
            i_note(im, "the project: its ActiveX controls (.ocx) are left out");
            im->noted_ocx = 1;
        }
        else if (nb_eq(key, "UserControl") || nb_eq(key, "Designer") || nb_eq(key, "PropertyPage") || nb_eq(key, "UserDocument") || nb_eq(key, "RelatedDoc"))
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
    return n > e && nb_eq(name + n - e, ext);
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
    free(c);
}

/*---------------------------------------------------------------------------*/

static const char *i_prop(const Ctl *c, const char *key)
{
    int i;
    for (i = 0; i < c->keys.n; ++i)
    {
        if (nb_eq(c->keys.p[i], key))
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
        if (nb_eq(c->keys.p[i], key))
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
    return v != NULL && (nb_eq(v, "True") || atoi(v) != 0);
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

/* Where the control is, in twips (a Line by its ends) */
static void i_geometry(Ctl *c)
{
    int i;
    if (nb_eq(c->type, "VB.Line"))
    {
        int x1 = i_num(c, "X1", 0), y1 = i_num(c, "Y1", 0), x2 = i_num(c, "X2", 0), y2 = i_num(c, "Y2", 0);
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
        i_geometry(c->kids[i]);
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
    Buf b;
    SList names;   /* given so far */
    SList dialogs; /* the CommonDialogs: objects of the form's code */
    int noted_frx;
};

/*---------------------------------------------------------------------------*/

/* The nform control for a VB6 one, NULL for none */
static const char *i_kind(const Ctl *c)
{
    const char *t = c->type;
    if (nb_eq(t, "VB.Label"))
        return "label";
    if (nb_eq(t, "VB.CommandButton"))
        return "button";
    if (nb_eq(t, "VB.TextBox"))
        return "edit";
    if (nb_eq(t, "VB.CheckBox"))
        return "check";
    if (nb_eq(t, "VB.OptionButton"))
        return "radio";
    if (nb_eq(t, "VB.ComboBox"))
        return i_num(c, "Style", 0) == 2 ? "popup" : "combo";
    if (nb_eq(t, "VB.ListBox"))
        return "listbox";
    if (nb_eq(t, "VB.DirListBox"))
        return "dirlist";
    if (nb_eq(t, "VB.FileListBox"))
        return "filelist";
    if (nb_eq(t, "VB.HScrollBar") || nb_eq(t, "VB.VScrollBar"))
        return "slider";
    if (nb_eq(t, "VB.Frame"))
        return "layout";
    if (nb_eq(t, "VB.PictureBox"))
        return c->nkids > 0 ? "layout" : "picture";
    if (nb_eq(t, "VB.Image"))
        return "imageview";
    if (nb_eq(t, "VB.Shape"))
        return "shape";
    if (nb_eq(t, "VB.DriveListBox"))
        return "drivelist";
    if (nb_eq(t, "VB.Line"))
        return c->width >= c->height ? "hline" : "vline";
    return NULL;
}

/*---------------------------------------------------------------------------*/

static void i_ind(Buf *b, int depth)
{
    int i;
    for (i = 0; i < depth; ++i)
        buf_add(b, "    ");
}

/*---------------------------------------------------------------------------*/

static void i_qstr(Buf *b, const char *s)
{
    buf_add(b, "\"");
    for (; *s != '\0'; ++s)
    {
        if (*s == '"' || *s == '\\')
            buf_addn(b, "\\", 1), buf_addn(b, s, 1);
        else if (*s == '\n')
            buf_add(b, "\\n");
        else if (*s == '\r')
            buf_add(b, "\\r");
        else if (*s == '\t')
            buf_add(b, "\\t");
        else
            buf_addn(b, s, 1);
    }
    buf_add(b, "\"");
}

/*---------------------------------------------------------------------------*/

/* VB6's & before an access key: the text without it ("&&" is an "&") */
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

/* The control's name in the .nform: a C name, unique; the elements of a control array share theirs */
static char *i_name(FOut *f, const Ctl *c)
{
    char name[160];
    int i, n = 1;
    snprintf(name, sizeof(name), "%s", c->name);
    if (i_prop(c, "Index") != NULL && !i_reserved(name))
    {
        for (i = 0; i < f->names.n; ++i)
        {
            if (nb_eq(f->names.p[i], name))
                return i_strdup(f->names.p[i]);
        }
        i_add(&f->names, i_strdup(name));
        return i_strdup(name);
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
            used |= nb_eq(f->names.p[i], name);
        if (!used)
            break;
        snprintf(name + strlen(c->name), sizeof(name) - strlen(c->name), "_%d", ++n);
    }
    i_add(&f->names, i_strdup(name));
    return i_strdup(name);
}

/*---------------------------------------------------------------------------*/

static void i_layout(FOut *f, Ctl **items, int n, int depth, const Ctl *frame, int width);

/* A colour property (&H00BBGGRR&) as " <word> \"#RRGGBB\""; nothing for a system colour (&H800000nn&) or none */
static void i_color(Buf *props, const Ctl *c, const char *key, const char *word)
{
    const char *v = i_prop(c, key);
    unsigned long n;
    if (v == NULL || (v[0] != '&' || (v[1] != 'H' && v[1] != 'h')))
        return;
    n = strtoul(v + 2, NULL, 16);
    if ((n & 0xFF000000ul) != 0)
        return;
    buf_printf(props, " %s \"#%02X%02X%02X\"", word, (unsigned)(n & 0xFF), (unsigned)((n >> 8) & 0xFF), (unsigned)((n >> 16) & 0xFF));
}

/*---------------------------------------------------------------------------*/

/* One control after its cell's start: <kind> <name> { properties }, or a layout of a container's */
static void i_cell(FOut *f, Ctl *c, int depth)
{
    Buf *b = &f->b;
    const char *kind = i_kind(c), *v;
    char *name = NULL;
    Buf props = {NULL, 0, 0};

    if (strcmp(kind, "layout") == 0)
    {
        i_layout(f, c->kids, c->nkids, depth, c, c->width);
        return;
    }

    name = i_name(f, c);
    buf_printf(b, "%s %s", kind, name);
    if (i_prop(c, "Index") != NULL)
        buf_printf(&props, " index %d", i_num(c, "Index", 0));

    /* The text: a Caption, or a TextBox's and a ComboBox's Text */
    v = i_prop(c, (strcmp(kind, "edit") == 0 || strcmp(kind, "combo") == 0) ? "Text" : "Caption");
    if (v != NULL && *v != '\0' && strcmp(kind, "popup") != 0 && strcmp(kind, "listbox") != 0)
    {
        char *text = strcmp(kind, "edit") == 0 ? i_strdup(v) : i_caption(v);
        buf_add(&props, " text ");
        i_qstr(&props, text);
        free(text);
    }
    if ((i_has_frx(c, "Text") || i_has_frx(c, "List") || i_has_frx(c, "Picture") || i_has_frx(c, "Caption")) && !f->noted_frx)
    {
        i_note(f->im, "%s: %s: what VB6 kept in the .frx (lists, pictures, long texts) is left out", f->file, c->name);
        f->noted_frx = 1;
    }
    v = i_prop(c, "ToolTipText");
    if (v != NULL && *v != '\0' && strcmp(kind, "label") != 0 && strcmp(kind, "listbox") != 0 && strcmp(kind, "imageview") != 0 && strcmp(kind, "hline") != 0 && strcmp(kind, "vline") != 0 &&
        strcmp(kind, "shape") != 0 && strcmp(kind, "dirlist") != 0 && strcmp(kind, "filelist") != 0)
    {
        buf_add(&props, " tooltip ");
        i_qstr(&props, v);
    }

    if (strcmp(kind, "label") == 0 || strcmp(kind, "button") == 0 || strcmp(kind, "check") == 0 || strcmp(kind, "radio") == 0 || strcmp(kind, "edit") == 0 || strcmp(kind, "combo") == 0)
    {
        if (c->width > 0)
            buf_printf(&props, " width %d", i_px(c->width));
    }
    if (strcmp(kind, "listbox") == 0 || strcmp(kind, "view") == 0 || strcmp(kind, "imageview") == 0 || strcmp(kind, "picture") == 0 || strcmp(kind, "shape") == 0 ||
        strcmp(kind, "dirlist") == 0 || strcmp(kind, "filelist") == 0)
        buf_printf(&props, " size %d %d", i_px(c->width), i_px(c->height));
    v = i_prop(c, "Pattern");
    if (strcmp(kind, "filelist") == 0 && v != NULL && *v != '\0' && strcmp(v, "*.*") != 0)
    {
        buf_add(&props, " pattern ");
        i_qstr(&props, v);
    }
    if (strcmp(kind, "filelist") == 0 && i_num(c, "MultiSelect", 0) != 0)
        buf_add(&props, " multisel");
    if (strcmp(kind, "imageview") == 0 && i_true(c, "Stretch"))
        buf_add(&props, " stretch");
    if (strcmp(kind, "picture") == 0)
    {
        i_color(&props, c, "ForeColor", "color");
        i_color(&props, c, "BackColor", "back");
    }
    if (strcmp(kind, "shape") == 0)
    {
        /* VB6's Shape 0-5; a solid FillStyle's FillColor, else an opaque BackStyle's BackColor */
        static const char *shapes[] = {"rectangle", "square", "oval", "circle", "roundrect", "roundsquare"};
        int sh = i_num(c, "Shape", 0);
        if (sh > 0 && sh <= 5)
            buf_printf(&props, " shape %s", shapes[sh]);
        i_color(&props, c, "BorderColor", "color");
        if (i_prop(c, "FillStyle") != NULL && i_num(c, "FillStyle", 1) == 0)
            i_color(&props, c, "FillColor", "fill");
        else if (i_num(c, "BackStyle", 0) == 1)
            i_color(&props, c, "BackColor", "fill");
        if (i_num(c, "BorderWidth", 1) > 1)
            buf_printf(&props, " border %d", i_num(c, "BorderWidth", 1));
    }
    if (strcmp(kind, "hline") == 0 || strcmp(kind, "vline") == 0)
        buf_printf(&props, " length %d", i_px(strcmp(kind, "hline") == 0 ? c->width : c->height));

    if ((strcmp(kind, "label") == 0 || strcmp(kind, "edit") == 0) && i_num(c, "Alignment", 0) != 0)
        buf_add(&props, i_num(c, "Alignment", 0) == 1 ? " align right" : " align center");
    if (strcmp(kind, "edit") == 0)
    {
        if (i_true(c, "MultiLine"))
            buf_printf(&props, " height %d multiline", i_px(c->height));
        v = i_prop(c, "PasswordChar");
        if (v != NULL && *v != '\0')
            buf_add(&props, " password");
        if (i_true(c, "Locked"))
            buf_add(&props, " readonly");
    }
    if ((strcmp(kind, "check") == 0 && i_num(c, "Value", 0) == 1) || (strcmp(kind, "radio") == 0 && i_true(c, "Value")))
        buf_add(&props, " checked");
    if (strcmp(kind, "listbox") == 0 && i_num(c, "MultiSelect", 0) != 0)
        buf_add(&props, " multisel");
    if (strcmp(kind, "slider") == 0 && nb_eq(c->type, "VB.VScrollBar"))
        buf_add(&props, " vertical");

    /* The font: its size when not VB6's 8.25 points, bold, italic */
    if (strcmp(kind, "label") == 0 || strcmp(kind, "button") == 0 || strcmp(kind, "check") == 0 || strcmp(kind, "radio") == 0 || strcmp(kind, "edit") == 0)
    {
        v = i_prop(c, "Font.Size");
        if (v != NULL && atof(v) > 0 && (atof(v) < 8.2 || atof(v) > 8.3))
            buf_printf(&props, " fontsize %d", (int)(atof(v) + 0.5));
        if (i_num(c, "Font.Weight", 400) >= 700)
            buf_add(&props, " bold");
        if (i_true(c, "Font.Italic"))
            buf_add(&props, " italic");
    }
    if (i_prop(c, "Enabled") != NULL && !i_true(c, "Enabled") && strcmp(kind, "progress") != 0 && strcmp(kind, "view") != 0 && strcmp(kind, "imageview") != 0 && strcmp(kind, "hline") != 0 && strcmp(kind, "vline") != 0 &&
        strcmp(kind, "picture") != 0 && strcmp(kind, "shape") != 0)
        buf_add(&props, " disabled");

    if (props.p != NULL)
        buf_printf(b, " {%s }", props.p);
    buf_add(b, "\n");
    buf_free(&props);
    free(name);
}

/*---------------------------------------------------------------------------*/

/* nfplace's: the text, and a control after its cell's start */
typedef struct _place_t Place;
struct _place_t
{
    FOut *f;
    Ctl **kept;
};

static void i_place_add(void *ctx, const char *text)
{
    buf_add(&((Place *)ctx)->f->b, text);
}

static void i_place_cell(void *ctx, int item, int depth)
{
    Place *p = ctx;
    i_cell(p->f, p->kept[item], depth);
}

/*---------------------------------------------------------------------------*/

/*
 * "layout <cols> <rows> { ... }" for the controls of a container (the form,
 * or frame with its group title) width twips wide, and the rest of its cell
 * line before it
 */
static void i_layout(FOut *f, Ctl **items, int n, int depth, const Ctl *frame, int width)
{
    Ctl **kept = malloc(sizeof(Ctl *) * (size_t)(n > 0 ? n : 1));
    NFRect *rects = malloc(sizeof(NFRect) * (size_t)(n > 0 ? n : 1));
    Place place;
    NFPlace pl;
    char *title = NULL;
    int nk = 0, i;

    for (i = 0; i < n; ++i)
    {
        Ctl *c = items[i];
        if (i_kind(c) != NULL)
        {
            NFRect r = {c->left, c->top, c->width, c->height};
            rects[nk] = r;
            kept[nk++] = c;
        }
        else if (nb_eq(c->type, "VB.Menu") || nb_eq(c->type, "VB.Timer"))
        {
            /* The form's menu bar and timers: i_menus(), i_timers() */
        }
        else if (nb_eq(c->type, "MSComDlg.CommonDialog"))
        {
            /* Not a control: gxBasic's CommonDialog object, declared in the form's code */
            i_add(&f->dialogs, i_strdup(c->name));
            i_note(f->im, "%s: %s: the CommonDialog is gxBasic's object (Private %s As New CommonDialog)", f->file, c->name, c->name);
        }
        else
        {
            i_note(f->im, "%s: %s: a %s has no gxBasic control (left out)", f->file, c->name, c->type);
        }
    }

    if (frame != NULL && nb_eq(frame->type, "VB.Frame"))
        title = i_caption(i_prop(frame, "Caption") != NULL ? i_prop(frame, "Caption") : "");
    place.f = f;
    place.kept = kept;
    pl.ctx = &place;
    pl.unit = 15;
    pl.add = i_place_add;
    pl.cell = i_place_cell;
    nfplace_layout(&pl, rects, nk, depth, width, title);
    free(title);
    free(rects);
    free(kept);
}

/*---------------------------------------------------------------------------*/

/* VB6's Shortcut (^O, +^S, %{F4}, {DEL}) as the .nform has it (Ctrl+O ...); NULL for none */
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
            if (nb_eq(key, KEYS[i][0]))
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

/* A VB.Menu: a menu when it has menus inside (or it is on the bar), else an item; "-" a separator */
static void i_menu(FOut *f, Ctl *c, int depth, int bar)
{
    Buf *b = &f->b;
    const char *caption = i_prop(c, "Caption");
    char *name = NULL, *text = NULL;
    int i;
    i_ind(b, depth);
    if (!bar && caption != NULL && strcmp(caption, "-") == 0)
    {
        buf_add(b, "separator\n");
        return;
    }
    name = i_name(f, c);
    /* The access key stays: '&' marks it in a menu too */
    text = i_strdup(caption != NULL ? caption : "");
    if (bar || c->nkids > 0)
    {
        buf_printf(b, "menu %s {\n", name);
        i_ind(b, depth + 1);
        buf_add(b, "text ");
        i_qstr(b, text);
        buf_add(b, "\n");
        if (i_prop(c, "Enabled") != NULL && !i_true(c, "Enabled"))
        {
            i_ind(b, depth + 1);
            buf_add(b, "disabled\n");
        }
        for (i = 0; i < c->nkids; ++i)
        {
            if (nb_eq(c->kids[i]->type, "VB.Menu"))
                i_menu(f, c->kids[i], depth + 1, 0);
        }
        i_ind(b, depth);
        buf_add(b, "}\n");
    }
    else
    {
        char *key = i_prop(c, "Shortcut") != NULL ? i_shortcut(i_prop(c, "Shortcut")) : NULL;
        buf_printf(b, "item %s {", name);
        /* An element of a menu array: itm(0), itm(1) ... */
        if (i_prop(c, "Index") != NULL)
            buf_printf(b, " index %d", i_num(c, "Index", 0));
        buf_add(b, " text ");
        i_qstr(b, text);
        if (key != NULL)
        {
            buf_add(b, " key ");
            i_qstr(b, key);
        }
        if (i_true(c, "Checked"))
            buf_add(b, " checked");
        if (i_prop(c, "Enabled") != NULL && !i_true(c, "Enabled"))
            buf_add(b, " disabled");
        buf_add(b, " }\n");
        free(key);
    }
    if (i_prop(c, "Visible") != NULL && !i_true(c, "Visible"))
        i_note(f->im, "%s: %s: a hidden menu is shown (set its Visible in Form_Load)", f->file, name);
    free(text);
    free(name);
}

/*---------------------------------------------------------------------------*/

/* The Timers of a container and those inside it: timer <name> { interval <ms> [disabled] } */
static void i_timers(FOut *f, Ctl *c)
{
    int i;
    for (i = 0; i < c->nkids; ++i)
    {
        Ctl *t = c->kids[i];
        if (nb_eq(t->type, "VB.Timer"))
        {
            char *name = i_name(f, t);
            int interval = i_num(t, "Interval", 0);
            int off = i_prop(t, "Enabled") != NULL && !i_true(t, "Enabled");
            i_ind(&f->b, 1);
            buf_printf(&f->b, "timer %s", name);
            if (interval > 0 || off)
            {
                buf_add(&f->b, " {");
                if (interval > 0)
                    buf_printf(&f->b, " interval %d", interval);
                buf_add(&f->b, off ? " disabled }" : " }");
            }
            buf_add(&f->b, "\n");
            free(name);
        }
        else if (t->nkids > 0 && !nb_eq(t->type, "VB.Menu"))
        {
            i_timers(f, t);
        }
    }
}

/*---------------------------------------------------------------------------*/

/* The form's code, its CommonDialogs declared after its Attribute and Option lines */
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
        buf_printf(out, "Private %s As New CommonDialog%s", dialogs->p[i], nl);
    if (dialogs->n > 0)
        buf_add(out, nl);
    buf_add(out, at);
}

/*---------------------------------------------------------------------------*/

/* A VB6 form: name.frm (its code) and name.nform (its layout); *vbname the form's name */
static void i_form(VBImport *im, const char *file, const char *text, char **vbname)
{
    const char *code = NULL;
    Ctl *root = i_parse_form(im, file, text, &code);
    char base[256];
    FOut f;
    Buf out = {NULL, 0, 0};
    const char *dot = strrchr(i_filename(file), '.');
    snprintf(base, sizeof(base), "%.*s", dot != NULL ? (int)(dot - i_filename(file)) : (int)strlen(i_filename(file)), i_filename(file));
    *vbname = NULL;
    if (root == NULL)
    {
        i_note(im, "%s: no VB6 form in it (left out)", file);
        return;
    }

    memset(&f, 0, sizeof(f));
    f.im = im;
    f.file = i_filename(file);
    i_geometry(root);
    if (nb_eq(root->type, "VB.MDIForm"))
        i_note(im, "%s: an MDI form becomes a form of its own", f.file);

    buf_add(&f.b, "form ");
    buf_add(&f.b, i_reserved(root->name) ? "vbform" : root->name);
    buf_add(&f.b, " {\n");
    if (i_prop(root, "Caption") != NULL)
    {
        buf_add(&f.b, "    title ");
        i_qstr(&f.b, i_prop(root, "Caption"));
        buf_add(&f.b, "\n");
    }
    {
        int i;
        for (i = 0; i < root->nkids; ++i)
        {
            if (nb_eq(root->kids[i]->type, "VB.Menu"))
                i_menu(&f, root->kids[i], 1, 1);
        }
    }
    i_timers(&f, root);
    i_ind(&f.b, 1);
    i_layout(&f, root->kids, root->nkids, 1, root, i_num(root, "ClientWidth", root->width));
    buf_add(&f.b, "}\n");
    {
        char name[300];
        snprintf(name, sizeof(name), "%s.nform", base);
        i_output(im, name, i_strndup(f.b.p, f.b.len));
        snprintf(name, sizeof(name), "%s.frm", base);
        i_dialogs(&out, code, &f.dialogs);
        i_output(im, name, i_strndup(out.p != NULL ? out.p : "", out.len));
    }
    *vbname = i_strdup(root->name);
    buf_free(&out);
    buf_free(&f.b);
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
            found |= nb_eq(i_filename(im->src_names.p[k]), i_filename(im->files.p[i]));
        if (!found)
            i_note(im, "%s: not found", im->files.p[i]);
    }

    for (i = 0; i < im->src_names.n; ++i)
    {
        const char *name = im->src_names.p[i], *text = im->src_texts.p[i];
        if (i_ext(name, ".frm"))
        {
            char *vbname = NULL;
            i_form(im, name, text, &vbname);
            if (vbname != NULL)
            {
                char base[256];
                const char *dot = strrchr(i_filename(name), '.');
                snprintf(base, sizeof(base), "%.*s", (int)(dot - i_filename(name)), i_filename(name));
                if (start < 0 && im->startup != NULL && nb_eq(vbname, im->startup))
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
            i_note(im, "%s: not a form, module or class (left out)", name);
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
            buf_printf(&b, "    file \"%s.frm\"\n    file \"%s.nform\"\n", forms.p[at], forms.p[at]);
        }
        for (f = 0; f < others.n; ++f)
            buf_printf(&b, "    file \"%s\"\n", others.p[f]);
        buf_add(&b, "}\n");
        snprintf(file, sizeof(file), "%s.nproj", pname);
        i_output(im, file, i_strndup(b.p, b.len));
        if (im->startup != NULL && !nb_eq(im->startup, "Sub Main") && start < 0)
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
