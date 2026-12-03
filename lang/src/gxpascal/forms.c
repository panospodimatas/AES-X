/*
 * AES Everywhere
 * gxPascal: a unit's form, {$R *.nform}
 *
 * The .nform's layout is nformc's code (nformc -n: without its C handlers); its
 * components are the descriptors' (ncomp.h), as gxBasic's forms have them. For a
 * unit with a .nform the compiler makes two more things:
 *   - <Unit>.nf.c, C over nformc's struct: the form's table of components (gxrt.h's
 *     GxCtlDef: each one's cell by its path, the menu item or nformc's NCtl it is, the
 *     design properties the run time sets, its picture) and the function that makes
 *     the form's layout and menu bar;
 *   - a binder unit, <Unit>__Form, in Pascal: as a form of the class T<form> is
 *     made (Forms' RegisterFormBinder), its layout becomes its window and each
 *     component an object (Forms' NPAdd, which binds it to its line of the table) in
 *     the field of its name, of the field's class (which must come from the
 *     component's: TButton for a button) or of the component's class (a field of a
 *     class it comes from: TComboBox for a popup's TDropDownList); each "on <event>
 *     <method>" the object's event; FormCreate ... and <timer>Timer by their names.
 * The binder unit's lines stand for the .nform's (LineMap), so what is wrong
 * with a handler shows at its "on" there. nforms.lst lists the .nform files
 * nformc must turn into C.
 *
 * Paths: a container (panel, group box, scroll box ...) is a component too, its own
 * layout's cells below it; a scroll box's layout is in a panel: its step of the path
 * has the column's 0x8000 bit; a page control's or tab control's under its tabs:
 * 0x4000. A splitter's halves are in its split view's panels, which NAppGUI does not
 * give back: a path in one starts at 0xC000 and the offset of nformc's
 * <splitter>_half field (nbbind.c finds the cell).
 */

#include "np.inl"
#include <ncomp/ncomp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct _fevent_t FEvent;
struct _fevent_t
{
    const char *word;
    const char *handler;
    Pos pos;
};

typedef struct _fctl_t FCtl;
struct _fctl_t
{
    const char *name;
    const NComp *comp;
    int kind;          /* NC_KIND_ */
    int npath;
    uint16_t path[64]; /* col, row of each layout down to the cell */
    const char *split; /* the splitter whose half it is in, NULL none */
    int index;         /* an element of a control array: its index + 1; 0 none */
    int disabled;
    int interval;      /* a timer's */
    int picture;       /* nformc's picture of it (<form>_picture_<name>) */
    int shape;
    uint32_t color;    /* .nform colours: 0 none, else 0xFF000000 | 0xRRGGBB */
    uint32_t fill;
    uint32_t back;
    double border;
    int stretch;
    const char *pattern;
    Vec props;         /* design properties the run time sets: word, value, ... */
    Pos pos;
    FEvent ev[8];
    int nev;
};

typedef struct _scan_t Scan;
struct _scan_t
{
    NPascal *np;
    const char *path;
    const char *p;
    const char *end;
    int line;
    const char *linestart;
    /* the token */
    int kind; /* 'i' identifier, 'n' number, 's' string, '{', '}', 0 the end */
    const char *text;
    int len;
    Pos tpos;
    int ok;
    const char *split; /* the splitter the cells are in, NULL none */
    /* what the form says */
    const char *formname;
    const char *title;
    int menus;
    Vec ctls; /* FCtl * */
};

static const char *i_SHAPES[] = {"rectangle", "square", "oval", "circle", "roundrect", "roundsquare", NULL};

/*---------------------------------------------------------------------------*/

static void i_next(Scan *s)
{
    for (;;)
    {
        while (s->p < s->end && (*s->p == ' ' || *s->p == '\t' || *s->p == '\r' || *s->p == '\n'))
        {
            if (*s->p == '\n')
            {
                s->line++;
                s->linestart = s->p + 1;
            }
            ++s->p;
        }
        /* comments: # and // to the line's end */
        if (s->p < s->end && (*s->p == '#' || (*s->p == '/' && s->p + 1 < s->end && s->p[1] == '/')))
        {
            while (s->p < s->end && *s->p != '\n')
                ++s->p;
            continue;
        }
        break;
    }
    s->text = s->p;
    s->len = 0;
    s->tpos.file = s->path;
    s->tpos.line = s->line;
    s->tpos.col = (int)(s->p - s->linestart) + 1;
    if (s->p >= s->end)
    {
        s->kind = 0;
        return;
    }
    if (*s->p == '{' || *s->p == '}')
    {
        s->kind = *s->p++;
        s->len = 1;
        return;
    }
    if (*s->p == '"')
    {
        ++s->p;
        while (s->p < s->end && *s->p != '"')
        {
            if (*s->p == '\\' && s->p + 1 < s->end)
                ++s->p;
            ++s->p;
        }
        if (s->p < s->end)
            ++s->p;
        s->kind = 's';
        s->len = (int)(s->p - s->text);
        return;
    }
    if ((*s->p >= '0' && *s->p <= '9') || *s->p == '-' || *s->p == '.')
    {
        while (s->p < s->end && ((*s->p >= '0' && *s->p <= '9') || *s->p == '-' || *s->p == '.'))
            ++s->p;
        s->kind = 'n';
        s->len = (int)(s->p - s->text);
        return;
    }
    if ((*s->p >= 'a' && *s->p <= 'z') || (*s->p >= 'A' && *s->p <= 'Z') || *s->p == '_')
    {
        while (s->p < s->end && ((*s->p >= 'a' && *s->p <= 'z') || (*s->p >= 'A' && *s->p <= 'Z') || (*s->p >= '0' && *s->p <= '9') || *s->p == '_'))
            ++s->p;
        s->kind = 'i';
        s->len = (int)(s->p - s->text);
        return;
    }
    s->kind = '?';
    s->len = 1;
    ++s->p;
}

/*---------------------------------------------------------------------------*/

static int i_is(Scan *s, const char *word)
{
    return s->kind == 'i' && (int)strlen(word) == s->len && strncmp(s->text, word, (size_t)s->len) == 0;
}

/*---------------------------------------------------------------------------*/

static void i_fail(Scan *s, const char *what)
{
    if (s->ok)
        np_error(s->np, s->tpos, "%s", what);
    s->ok = 0;
}

/*---------------------------------------------------------------------------*/

static const char *i_word(Scan *s)
{
    return ar_strndup(s->np, s->text, (size_t)s->len);
}

/*---------------------------------------------------------------------------*/

/* A string token's text, its escapes undone */
static const char *i_string(Scan *s)
{
    char *out = ar_alloc(s->np, (size_t)s->len + 1);
    int i, n = 0;
    for (i = 1; i < s->len - 1; ++i)
    {
        char c = s->text[i];
        if (c == '\\' && i + 1 < s->len - 1)
        {
            c = s->text[++i];
            if (c == 'n')
                c = '\n';
            else if (c == 't')
                c = '\t';
        }
        out[n++] = c;
    }
    out[n] = '\0';
    return out;
}

/*---------------------------------------------------------------------------*/

/* The component a word stands for, a control's or a layout's (ncomp.h); NULL none */
static const NComp *i_comp(Scan *s)
{
    char word[64];
    const NComp *comp = NULL;
    if (s->kind != 'i' || s->len >= (int)sizeof(word))
        return NULL;
    memcpy(word, s->text, (size_t)s->len);
    word[s->len] = '\0';
    comp = ncomp_find(word);
    return comp != NULL && comp->kind <= NC_KIND_LAYOUT ? comp : NULL;
}

/*---------------------------------------------------------------------------*/

static FCtl *i_new(Scan *s, const char *name, const NComp *comp, int kind)
{
    FCtl *c = ar_alloc(s->np, sizeof(FCtl));
    memset(c, 0, sizeof(*c));
    c->name = name;
    c->comp = comp;
    c->kind = kind;
    c->pos = s->tpos;
    c->split = s->split;
    vec_push(s->np, &s->ctls, c);
    return c;
}

/*---------------------------------------------------------------------------*/

static FCtl *i_named(Scan *s, int kind)
{
    FCtl *c = i_new(s, i_word(s), ncomp_of_kind((uint32_t)kind), kind);
    i_next(s);
    return c;
}

/*---------------------------------------------------------------------------*/

/* At 'on': on <event> <handler>, for c (NULL: a component with no name) */
static void i_on(Scan *s, FCtl *c)
{
    FEvent *e;
    i_next(s);
    if (s->kind != 'i')
        return i_fail(s, "expected the event after 'on'");
    if (c == NULL)
        return i_fail(s, "a control with events needs a name");
    if (c->nev == 8)
        return i_fail(s, "too many events");
    e = &c->ev[c->nev++];
    e->word = i_word(s);
    i_next(s);
    if (s->kind != 'i')
        return i_fail(s, "expected the handler's name");
    e->handler = i_word(s);
    e->pos = s->tpos;
    i_next(s);
}

/*---------------------------------------------------------------------------*/

/* A design property the run time sets (NCM_EXTRA, or a container's NCM_EXTRA | NCM_SET):
 * its word and value as written; at the word */
static int i_prop(Scan *s, FCtl *c, const uint32_t flags)
{
    const char *word = NULL;
    const NCMember *m = NULL;
    if (c == NULL || c->comp == NULL || s->kind != 'i')
        return 0;
    word = i_word(s);
    m = ncomp_design(c->comp, word);
    if (m == NULL || (m->flags & flags) != flags)
        return 0;
    i_next(s);
    if (m->type == NCT_BOOL && s->kind != 'n' && s->kind != 's')
    {
        vec_push(s->np, &c->props, (void *)word);
        vec_push(s->np, &c->props, (void *)"1");
        return 1;
    }
    if (s->kind == 'n' || s->kind == 's' || s->kind == 'i')
    {
        vec_push(s->np, &c->props, (void *)word);
        vec_push(s->np, &c->props, (void *)(s->kind == 's' ? i_string(s) : i_word(s)));
        i_next(s);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static void i_layout(Scan *s, const uint16_t *prefix, int depth, FCtl *owner);

/* After 'cell': col row [halign x] [valign x] component [name] [{ ... }] */
static void i_cell(Scan *s, const uint16_t *prefix, int depth)
{
    uint16_t path[64];
    const NComp *comp = NULL;
    FCtl *c = NULL;
    int kind;
    if (s->kind != 'n')
        return i_fail(s, "expected the cell's column");
    memcpy(path, prefix, sizeof(uint16_t) * 2 * (size_t)depth);
    path[2 * depth] = (uint16_t)atoi(s->text);
    i_next(s);
    if (s->kind != 'n')
        return i_fail(s, "expected the cell's row");
    path[2 * depth + 1] = (uint16_t)atoi(s->text);
    i_next(s);
    while (i_is(s, "halign") || i_is(s, "valign"))
    {
        i_next(s);
        i_next(s);
    }
    comp = i_comp(s);
    if (comp == NULL)
        return i_fail(s, "expected a control or 'layout'");
    kind = (int)comp->kind;
    i_next(s);
    if (kind == NC_KIND_LAYOUT)
    {
        FCtl *box = NULL;
        if (depth + 1 >= 31)
            return i_fail(s, "layouts too deep");
        if (comp != ncomp_of_kind(NC_KIND_LAYOUT) && s->kind == 'i')
        {
            /* A container: a component by its layout's name */
            box = i_new(s, i_word(s), comp, kind);
            box->npath = depth + 1;
            memcpy(box->path, path, sizeof(uint16_t) * 2 * (size_t)box->npath);
        }
        if (strcmp(comp->nform, "splitter") == 0 && box != NULL)
        {
            /* Its cells' paths start in its halves */
            const char *outer = s->split;
            uint16_t start[2] = {0xC000, 0};
            s->split = box->name;
            i_layout(s, start, 1, box);
            s->split = outer;
            return;
        }
        if (strcmp(comp->nform, "scrollbox") == 0)
            path[2 * depth] |= 0x8000;
        else if (strcmp(comp->nform, "pagecontrol") == 0 || strcmp(comp->nform, "tabcontrol") == 0)
            path[2 * depth] |= 0x4000;
        i_layout(s, path, depth + 1, box);
        return;
    }
    if (s->kind == 'i' && !i_is(s, "margin") && !i_is(s, "group") && !i_is(s, "col") && !i_is(s, "row") && !i_is(s, "cell"))
    {
        c = i_new(s, i_word(s), comp, kind);
        c->npath = depth + 1;
        memcpy(c->path, path, sizeof(uint16_t) * 2 * (size_t)c->npath);
        i_next(s);
    }
    if (s->kind != '{')
        return;
    i_next(s);
    while (s->ok && s->kind != '}' && s->kind != 0)
    {
        if (i_is(s, "on"))
        {
            i_on(s, c);
            continue;
        }
        if (c == NULL)
        {
            i_next(s);
            continue;
        }
        if (i_is(s, "disabled"))
        {
            c->disabled = 1;
            i_next(s);
            continue;
        }
        if (i_is(s, "index"))
        {
            i_next(s);
            if (s->kind == 'n')
                c->index = atoi(s->text) + 1;
            continue;
        }
        if (i_is(s, "stretch"))
            c->stretch = 1;
        if (i_is(s, "picture"))
        {
            i_next(s);
            if (s->kind == 's')
                c->picture = 1;
            continue;
        }
        if (i_is(s, "shape"))
        {
            int k;
            i_next(s);
            for (k = 0; i_SHAPES[k] != NULL; ++k)
            {
                if (i_is(s, i_SHAPES[k]))
                    c->shape = k;
            }
            continue;
        }
        if (i_is(s, "color") || i_is(s, "fill") || i_is(s, "back"))
        {
            uint32_t *to = i_is(s, "color") ? &c->color : (i_is(s, "fill") ? &c->fill : &c->back);
            i_next(s);
            if (s->kind == 's')
            {
                const char *t = i_string(s);
                if (*t == '#')
                    ++t;
                *to = 0xFF000000u | (uint32_t)strtoul(t, NULL, 16);
            }
            continue;
        }
        if (i_is(s, "pattern"))
        {
            i_next(s);
            if (s->kind == 's')
                c->pattern = i_string(s);
            continue;
        }
        if (i_is(s, "text") && strcmp(c->comp->nform, "radiogroup") == 0)
        {
            /* A radio group's caption: the run time keeps it */
            i_next(s);
            if (s->kind == 's')
            {
                vec_push(s->np, &c->props, (void *)"text");
                vec_push(s->np, &c->props, (void *)i_string(s));
                i_next(s);
            }
            continue;
        }
        if (i_is(s, "border"))
        {
            i_next(s);
            if (s->kind == 'n')
                c->border = atof(s->text);
            continue;
        }
        if (i_prop(s, c, NCM_EXTRA))
            continue;
        i_next(s);
    }
    i_next(s);
}

/*---------------------------------------------------------------------------*/

/* After 'layout' (or a container's word): [name] cols rows { ... }; owner: the container, NULL none */
static void i_layout(Scan *s, const uint16_t *prefix, int depth, FCtl *owner)
{
    if (s->kind == 'i')
        i_next(s);
    if (s->kind != 'n')
        return i_fail(s, "expected the layout's columns");
    i_next(s);
    if (s->kind != 'n')
        return i_fail(s, "expected the layout's rows");
    i_next(s);
    if (s->kind != '{')
        return i_fail(s, "expected '{'");
    i_next(s);
    while (s->ok && s->kind != '}' && s->kind != 0)
    {
        if (i_is(s, "cell"))
        {
            i_next(s);
            i_cell(s, prefix, depth);
        }
        else if (owner != NULL && i_is(s, "group"))
        {
            /* A group box's caption: the run time keeps it */
            i_next(s);
            if (s->kind == 's')
            {
                vec_push(s->np, &owner->props, (void *)"group");
                vec_push(s->np, &owner->props, (void *)i_string(s));
                i_next(s);
            }
        }
        else if (owner != NULL && i_is(s, "on"))
            i_on(s, owner);
        else if (owner != NULL && i_prop(s, owner, NCM_EXTRA | NCM_SET))
            ;
        else
        {
            /* margin, col, row and their values */
            i_next(s);
        }
    }
    if (s->kind != '}')
        return i_fail(s, "expected '}'");
    i_next(s);
}

/*---------------------------------------------------------------------------*/

/* After 'menu' or 'item': [name] [{ ... }]; a named one is a component of the form (nformc's MenuItem field) */
static void i_menu(Scan *s)
{
    FCtl *c = NULL;
    if (s->kind == 'i' && !i_is(s, "item") && !i_is(s, "menu") && !i_is(s, "separator") && !i_is(s, "text"))
        c = i_named(s, NC_KIND_MENUITEM);
    if (s->kind != '{')
        return;
    i_next(s);
    while (s->ok && s->kind != '}' && s->kind != 0)
    {
        if (i_is(s, "item") || i_is(s, "menu"))
        {
            i_next(s);
            i_menu(s);
            continue;
        }
        if (i_is(s, "on"))
        {
            i_on(s, c);
            continue;
        }
        if (c != NULL && i_is(s, "disabled"))
            c->disabled = 1;
        if (c != NULL && i_is(s, "index"))
        {
            i_next(s);
            if (s->kind == 'n')
                c->index = atoi(s->text) + 1;
            continue;
        }
        i_next(s);
    }
    i_next(s);
}

/*---------------------------------------------------------------------------*/

/* After 'timer': name [{ interval <ms> disabled }] */
static void i_timer(Scan *s)
{
    FCtl *c;
    if (s->kind != 'i')
        return i_fail(s, "expected the timer's name");
    c = i_named(s, NC_KIND_TIMER);
    c->interval = 1000;
    if (s->kind != '{')
        return;
    i_next(s);
    while (s->ok && s->kind != '}' && s->kind != 0)
    {
        if (i_is(s, "interval"))
        {
            i_next(s);
            if (s->kind == 'n')
                c->interval = atoi(s->text);
        }
        else if (i_is(s, "disabled"))
            c->disabled = 1;
        else if (i_is(s, "on"))
        {
            i_on(s, c);
            continue;
        }
        i_next(s);
    }
    i_next(s);
}

/*---------------------------------------------------------------------------*/

/* After the word of a component not in a cell (a dialog, an image list): name [{ its design properties }];
 * a popup menu's items there are menu items of the form, as the menu bar's are */
static void i_formcomp(Scan *s, const NComp *comp)
{
    FCtl *c = NULL;
    if (s->kind != 'i')
        return i_fail(s, "expected the component's name");
    c = i_named(s, NC_KIND_NONVISUAL);
    c->comp = comp;
    if (s->kind != '{')
        return;
    i_next(s);
    while (s->ok && s->kind != '}' && s->kind != 0)
    {
        if (i_is(s, "item") || i_is(s, "menu"))
        {
            i_next(s);
            i_menu(s);
            continue;
        }
        if (i_is(s, "on"))
        {
            i_on(s, c);
            continue;
        }
        if (i_prop(s, c, 0))
            continue;
        i_next(s);
    }
    i_next(s);
}

/*---------------------------------------------------------------------------*/

static int i_scan(Scan *s, const char *text, uint32_t size)
{
    s->p = text;
    s->end = text + size;
    s->line = 1;
    s->linestart = text;
    s->ok = 1;
    i_next(s);
    if (!i_is(s, "form"))
        return i_fail(s, "expected 'form'"), 0;
    i_next(s);
    if (s->kind != 'i')
        return i_fail(s, "expected the form's name"), 0;
    s->formname = i_word(s);
    i_next(s);
    if (s->kind != '{')
        return i_fail(s, "expected '{'"), 0;
    i_next(s);
    while (s->ok && s->kind != '}' && s->kind != 0)
    {
        const NComp *comp = s->kind == 'i' ? ncomp_find(i_word(s)) : NULL;
        if (i_is(s, "title"))
        {
            i_next(s);
            if (s->kind == 's')
                s->title = i_string(s);
            i_next(s);
        }
        else if (i_is(s, "layout"))
        {
            uint16_t none[2] = {0, 0};
            i_next(s);
            i_layout(s, none, 0, NULL);
        }
        else if (i_is(s, "menu"))
        {
            s->menus = 1;
            i_next(s);
            i_menu(s);
        }
        else if (i_is(s, "timer"))
        {
            i_next(s);
            i_timer(s);
        }
        else if (comp != NULL && comp->kind == NC_KIND_NONVISUAL)
        {
            i_next(s);
            i_formcomp(s, comp);
        }
        else
            i_next(s);
    }
    return s->ok;
}

/*===========================================================================*/
/* The binder                                                                */
/*===========================================================================*/

typedef struct _gen_t G;
struct _gen_t
{
    NPascal *np;
    Buf text;
    int line;  /* the line being written, from 1 */
    Vec map;   /* Pos * by line */
    Pos where; /* the {$R}'s: lines with no place of their own */
};

/* A line of the binder unit, standing for pos */
static void i_line(G *g, const Pos *pos, const char *fmt, ...)
{
    char buf[2048];
    Pos *p = ar_alloc(g->np, sizeof(Pos));
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    buf_add(&g->text, buf);
    buf_add(&g->text, "\n");
    *p = pos != NULL ? *pos : g->where;
    vec_push(g->np, &g->map, p);
    g->line++;
}

/*---------------------------------------------------------------------------*/

/* A Pascal string literal */
static const char *i_quote(NPascal *np, const char *s)
{
    Buf b = {0};
    const char *r;
    buf_add(&b, "'");
    for (; *s; s++)
    {
        if (*s == '\'')
            buf_add(&b, "''");
        else if (*s == '\n')
            buf_add(&b, "'#10'");
        else if (*s == '\r')
            buf_add(&b, "'#13'");
        else if (*s == '\t')
            buf_add(&b, "'#9'");
        else
            buf_addn(&b, s, 1);
    }
    buf_add(&b, "'");
    r = ar_strdup(np, b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* A C string literal */
static const char *i_cquote(NPascal *np, const char *s)
{
    Buf b = {0};
    const char *r;
    buf_add(&b, "\"");
    for (; *s; s++)
    {
        if (*s == '"' || *s == '\\')
        {
            char e[3] = {'\\', *s, 0};
            buf_add(&b, e);
        }
        else if (*s == '\n')
            buf_add(&b, "\\n");
        else if (*s == '\t')
            buf_add(&b, "\\t");
        else
            buf_addn(&b, s, 1);
    }
    buf_add(&b, "\"");
    r = ar_strdup(np, b.p);
    buf_free(&b);
    return r;
}

/*---------------------------------------------------------------------------*/

/* The event (NC_EV_) of a .nform's word, -1 none */
static int i_evid(const char *word)
{
    if (strcmp(word, "click") == 0 || strcmp(word, "select") == 0)
        return NC_EV_CLICK;
    if (strcmp(word, "change") == 0 || strcmp(word, "moved") == 0)
        return NC_EV_CHANGE;
    if (strcmp(word, "focus") == 0)
        return NC_EV_GOTFOCUS;
    return -1;
}

/*---------------------------------------------------------------------------*/

/* The event property of a .nform's event for a component, NULL: none */
static const char *i_evprop(const NComp *comp, const char *word)
{
    int id = i_evid(word);
    const NCEvent *e = NULL;
    if (comp == NULL || id < 0)
        return NULL;
    /* Delphi's TUpDown: its OnClick tells which arrow (ComCtrls) */
    if (strcmp(comp->nform, "updown") == 0 && id == NC_EV_CLICK)
        return "OnClick";
    e = ncomp_event(comp, (uint32_t)id);
    return e != NULL ? e->name : NULL;
}

/*---------------------------------------------------------------------------*/

/* The class's method of that name, or NULL */
static Sym *i_method(Type *cls, NPascal *np, const char *name)
{
    Sym *m = class_find(cls, np_lower(np, name));
    return m != NULL && m->k == SK_PROC ? m : NULL;
}

/*---------------------------------------------------------------------------*/

static void i_adduse(NPascal *np, Vec *uses, const char *name)
{
    int i;
    for (i = 0; i < uses->n; i++)
    {
        if (np_eq(uses->p[i], name))
            return;
    }
    vec_push(np, uses, (void *)name);
}

/*---------------------------------------------------------------------------*/

/* The base name of a path, without its extension */
static const char *i_basename(NPascal *np, const char *path)
{
    const char *b = path + strlen(path), *dot = NULL;
    while (b > path && b[-1] != '/' && b[-1] != '\\')
        b--;
    dot = strrchr(b, '.');
    return dot != NULL ? ar_strndup(np, b, (size_t)(dot - b)) : ar_strdup(np, b);
}

/*---------------------------------------------------------------------------*/

/* nformc's C type of a form: its name with each word's first letter up, no '_' */
static const char *i_camel(NPascal *np, const char *name)
{
    char *r = ar_alloc(np, strlen(name) + 1);
    int up = 1, n = 0;
    for (; *name; name++)
    {
        if (*name == '_')
        {
            up = 1;
            continue;
        }
        r[n++] = up && *name >= 'a' && *name <= 'z' ? (char)(*name - 'a' + 'A') : *name;
        up = 0;
    }
    r[n] = '\0';
    return r;
}

/*---------------------------------------------------------------------------*/

static Out *i_out(NPascal *np, const char *name)
{
    Out *o = ar_alloc(np, sizeof(Out));
    o->name = name;
    vec_push(np, &np->outs, o);
    return o;
}

/*---------------------------------------------------------------------------*/

/* A field of nformc's struct: name, an array's element name[k] */
static const char *i_field(NPascal *np, const char *prefix, const FCtl *c)
{
    return c->index > 0 ? ar_printf(np, "%s%s[%d]", prefix, c->name, c->index - 1) : ar_printf(np, "%s%s", prefix, c->name);
}

/*---------------------------------------------------------------------------*/

/* <Unit>.nf.c: the form's table of components (gxrt.h's GxCtlDef), by their slots, and its maker */
static void i_glue(NPascal *np, Unit *u, Scan *s, const char *source)
{
    Out *o = i_out(np, ar_printf(np, "%s.nf.c", u->cname));
    const char *type = i_camel(np, s->formname);
    Buf tab = {0};
    int i, k;
    buf_printf(&o->text, "/* %s.nf.c: the components of %s for gxPascal, by gxpascal */\n\n", u->cname, source);
    buf_printf(&o->text, "#include \"%s.h\"\n#include <gxrt/gxrt.h>\n#include <stddef.h>\n#include <stdlib.h>\n\n", s->formname);
    for (i = 0; i < s->ctls.n; i++)
    {
        FCtl *c = s->ctls.p[i];
        const char *path = "NULL", *props = "NULL", *item = "0", *picture = NULL;
        if (c->npath > 0)
        {
            /* a control of the layout: its path of cells */
            buf_printf(&o->text, "static const uint16_t i_P%d[] = {", i);
            for (k = 0; k < c->npath; ++k)
            {
                /* in a splitter's half: from nformc's field of its halves */
                if (k == 0 && c->path[0] == 0xC000 && c->split != NULL)
                    buf_printf(&o->text, "0xC000, (uint16_t)offsetof(%s, %s_half)", type, c->split);
                else
                    buf_printf(&o->text, "%s%d, %d", k > 0 ? ", " : "", c->path[2 * k], c->path[2 * k + 1]);
            }
            buf_add(&o->text, "};\n");
            path = ar_printf(np, "i_P%d", i);
        }
        if (c->props.n > 0)
        {
            /* design properties the run time sets: word, value, ... */
            buf_printf(&o->text, "static const char *const i_D%d[] = {", i);
            for (k = 0; k < c->props.n; ++k)
                buf_printf(&o->text, "%s%s", k > 0 ? ", " : "", i_cquote(np, (const char *)c->props.p[k]));
            buf_add(&o->text, "};\n");
            props = ar_printf(np, "i_D%d", i);
        }
        if (c->kind == NC_KIND_MENUITEM)
            item = ar_printf(np, "offsetof(%s, %s)", type, i_field(np, "", c));
        /* one not in a cell (a timer too): nformc's NCtl of it, which the binding puts away (it keeps its own) */
        if (c->kind == NC_KIND_NONVISUAL || c->kind == NC_KIND_TIMER)
            item = ar_printf(np, "offsetof(%s, nc_%s)", type, c->name);
        if (c->picture)
            picture = c->index > 0 ? ar_printf(np, "%s_picture_%s_%d", s->formname, c->name, c->index - 1) : ar_printf(np, "%s_picture_%s", s->formname, c->name);
        buf_printf(&tab, "%s    {\"%s\", %d, %d, %s, 0, %d, %s, %d, %d, 0, %s, %s%s, %d, 0x%08Xu, 0x%08Xu, 0x%08Xu, (float)%g, %d, %s, \"%s\", %d, %s}", i > 0 ? ",\n" : "",
                   c->name, c->kind, c->npath, path, !c->disabled, item, c->interval, c->index - 1, picture != NULL ? picture : "NULL", picture != NULL ? "&" : "NULL",
                   picture != NULL ? ar_printf(np, "%s_size", picture) : "", c->shape, c->color, c->fill, c->back, c->border, c->stretch,
                   c->pattern != NULL ? i_cquote(np, c->pattern) : "NULL", c->comp != NULL ? c->comp->nform : "", c->props.n / 2, props);
    }
    if (s->ctls.n > 0)
        buf_printf(&o->text, "\nstatic const GxCtlDef i_CTL[] = {\n%s};\n", tab.p);
    buf_free(&tab);
    buf_printf(&o->text, "\nvoid *%s__nform(void **nf, void **menubar, const void **defs);\n\n", u->cname);
    buf_printf(&o->text, "void *%s__nform(void **nf, void **menubar, const void **defs)\n{\n", u->cname);
    buf_printf(&o->text, "    %s *f = calloc(1, sizeof(%s));\n    Layout *l = %s_layout(f);\n", type, type, s->formname);
    /* the menu bar makes its items */
    if (s->menus)
        buf_printf(&o->text, "    *menubar = %s_menubar(f);\n", s->formname);
    else
        buf_add(&o->text, "    *menubar = NULL;\n");
    buf_printf(&o->text, "    *nf = f;\n    *defs = %s;\n    return l;\n}\n", s->ctls.n > 0 ? "i_CTL" : "NULL");
}

/*---------------------------------------------------------------------------*/

/* The class of a field, or NULL (with a message) when it cannot hold the component's objects;
 * *made: the class the object is (the field's, or the component's when the field's is one it comes from) */
static Type *i_fieldclass(NPascal *np, FCtl *c, Sym *f, Type *compcls, int *isarray, int64_t *lo, Type **made)
{
    Type *t = f->ty;
    *isarray = 0;
    if (c->index > 0)
    {
        if (t == NULL || t->k != T_ARRAY)
        {
            np_error(np, c->pos, "'%s' is a control array in the .nform: its field must be an array", c->name);
            return NULL;
        }
        *isarray = 1;
        *lo = t->lo;
        t = t->base;
    }
    if (t != NULL && t->k == T_CLASS && class_descends(t, compcls))
    {
        *made = t;
        return t;
    }
    if (t != NULL && t->k == T_CLASS && class_descends(compcls, t))
    {
        *made = compcls;
        return t;
    }
    np_error(np, c->pos, "'%s' is a %s in the .nform: its field must be a %s (or of a class from it)", c->name, c->comp != NULL ? c->comp->nform : "control", compcls->tsym != NULL ? compcls->tsym->name : "control");
    return NULL;
}

/*---------------------------------------------------------------------------*/

static Type *i_unitclass(NPascal *np, const char *unit, const char *name, Pos pos, const char *from)
{
    Unit *v = np_unit(np, unit, pos, from);
    Sym *s = v != NULL ? scope_find(v->iface, np_lower(np, name)) : NULL;
    return s != NULL && s->k == SK_TYPE ? s->ty : NULL;
}

/*---------------------------------------------------------------------------*/

/* A class's name as the binder writes it: Unit.TName when it is not the component's own */
static const char *i_classname(NPascal *np, Type *t, Vec *uses)
{
    if (t->tsym == NULL)
        return "TNCComponent";
    if (t->unit != NULL)
    {
        i_adduse(np, uses, t->unit->name);
        return ar_printf(np, "%s.%s", t->unit->name, t->tsym->name);
    }
    return t->tsym->name;
}

/*---------------------------------------------------------------------------*/

/* The binder unit of u's form */
static void i_binder(NPascal *np, Unit *u)
{
    Scan s;
    G g;
    char *path = NULL, *text;
    uint32_t size = 0;
    const char *file = u->nform, *cls;
    char *fname;
    Sym *cs;
    Type *ct, *tform;
    Vec uses = {0};
    Buf ub = {0};
    int i, j;
    LineMap *map;
    Unit *bu;
    static const char *const formevents[][2] = {{"FormCreate", "OnCreate"}, {"FormShow", "OnShow"}, {"FormHide", "OnHide"}, {"FormClose", "OnClose"}, {"FormCloseQuery", "OnCloseQuery"}, {"FormDestroy", "OnDestroy"},
                                                {"FormPaint", "OnPaint"}, {"FormClick", "OnClick"}, {"FormDblClick", "OnDblClick"}, {"FormMouseDown", "OnMouseDown"},
                                                {"FormMouseMove", "OnMouseMove"}, {"FormMouseUp", "OnMouseUp"}, {"FormKeyDown", "OnKeyDown"}, {"FormKeyUp", "OnKeyUp"},
                                                {"FormKeyPress", "OnKeyPress"}};

    u->nformdone = 1;
    /* '*': the unit's own file name */
    if (file[0] == '*')
        fname = ar_printf(np, "%s%s", i_basename(np, u->path), file + 1);
    else
        fname = ar_strdup(np, file);
    text = np->load != NULL ? np->load(np->loaduser, fname, 1, u->path, &path, &size) : NULL;
    if (text == NULL)
    {
        np_error(np, u->nformpos, "cannot find the form's file '%s'", fname);
        return;
    }
    memset(&s, 0, sizeof(s));
    s.np = np;
    s.path = ar_strdup(np, path);
    free(path);
    if (!i_scan(&s, text, size))
    {
        free(text);
        return;
    }
    free(text);

    /* the class: T<form>, from TForm */
    cls = ar_printf(np, "T%s", s.formname);
    cs = scope_find(u->iface, np_lower(np, cls));
    if (cs == NULL)
        cs = scope_find(u->impl, np_lower(np, cls));
    if (cs == NULL || cs->k != SK_TYPE || cs->ty == NULL || cs->ty->k != T_CLASS)
    {
        np_error(np, u->nformpos, "the form '%s' needs a class '%s' in this unit", s.formname, cls);
        return;
    }
    ct = cs->ty;
    cls = cs->name;
    tform = i_unitclass(np, "Forms", "TForm", u->nformpos, u->path);
    if (tform == NULL)
        return;
    if (!class_descends(ct, tform))
    {
        np_error(np, u->nformpos, "the form's class '%s' must come from TForm", cls);
        return;
    }

    /* the binder unit's uses: Controls, Forms, the components' units, the form's unit and what it uses */
    i_adduse(np, &uses, "Classes");
    i_adduse(np, &uses, "Controls");
    i_adduse(np, &uses, "Forms");
    for (i = 0; i < s.ctls.n; i++)
    {
        FCtl *c = s.ctls.p[i];
        if (c->comp != NULL && c->comp->unit != NULL)
            i_adduse(np, &uses, c->comp->unit);
    }
    for (i = 0; i < u->nifaceuses; i++)
    {
        Unit *v = u->uses.p[i];
        if (v != np->sysunit)
            i_adduse(np, &uses, v->name);
    }
    i_adduse(np, &uses, u->name);

    memset(&g, 0, sizeof(g));
    g.np = np;
    g.where = u->nformpos;
    g.line = 1;
    for (i = 0; i < uses.n; i++)
        buf_printf(&ub, "%s%s", i > 0 ? ", " : "", (const char *)uses.p[i]);
    i_line(&g, NULL, "unit %s__Form;", u->name);
    i_line(&g, NULL, "{ %s's form, bound to %s by gxpascal }", u->name, s.path);
    i_line(&g, NULL, "interface");
    i_line(&g, NULL, "implementation");
    i_line(&g, NULL, "uses %s;", ub.p);
    buf_free(&ub);
    i_line(&g, NULL, "function _NPMake(var NF, MenuBar, Defs: Pointer): Pointer; external name '%s__nform';", u->cname);
    i_line(&g, NULL, "procedure _NPBind(AForm: TForm);");
    i_line(&g, NULL, "var");
    i_line(&g, NULL, "  F: %s;", cls);
    i_line(&g, NULL, "  NF, M, D, L: Pointer;");
    i_line(&g, NULL, "  X: TNCComponent;");
    i_line(&g, NULL, "begin");
    i_line(&g, NULL, "  F := %s(AForm);", cls);
    i_line(&g, NULL, "  NF := nil;");
    i_line(&g, NULL, "  M := nil;");
    i_line(&g, NULL, "  D := nil;");
    i_line(&g, NULL, "  L := _NPMake(NF, M, D);");
    i_line(&g, NULL, "  F.NPSetLayout(L, M, NF, D, %s);", i_quote(np, s.title != NULL ? s.title : ""));
    for (i = 0; i < s.ctls.n; i++)
    {
        FCtl *c = s.ctls.p[i];
        Type *kt = c->comp != NULL && c->comp->unit != NULL ? i_unitclass(np, c->comp->unit, c->comp->name, c->pos, u->path) : NULL;
        Type *made = kt;
        Sym *f = class_find(ct, np_lower(np, c->name));
        const char *target = NULL, *cname = c->name, *madename, *kname;
        int isarray = 0;
        int64_t lo = 0;
        if (kt == NULL)
        {
            np_error(np, c->pos, "gxPascal has no class for the .nform's %s '%s'", c->comp != NULL ? c->comp->nform : "component", c->name);
            continue;
        }
        if (f != NULL && f->k != SK_FIELD)
        {
            np_error(np, c->pos, "'%s' of the .nform is not a field of %s", c->name, cls);
            continue;
        }
        if (f != NULL)
        {
            Type *ft = i_fieldclass(np, c, f, kt, &isarray, &lo, &made);
            if (ft == NULL)
                continue;
            target = isarray ? ar_printf(np, "F.%s[%lld]", f->name, (long long)(lo + c->index - 1)) : ar_printf(np, "F.%s", f->name);
            /* the component's Name: the field's, as the code spells it */
            cname = isarray ? ar_printf(np, "%s%d", f->name, c->index - 1) : f->name;
            madename = i_classname(np, made, &uses);
            kname = i_classname(np, ft, &uses);
        }
        else
        {
            madename = i_classname(np, made, &uses);
            kname = madename;
        }
        i_line(&g, &c->pos, "  X := F.NPAdd(%s, %d, %s);", madename, i, i_quote(np, c->index > 0 && cname == c->name ? ar_printf(np, "%s%d", c->name, c->index - 1) : cname));
        if (target != NULL)
            i_line(&g, &c->pos, "  %s := %s(X);", target, kname);
        for (j = 0; j < c->nev; j++)
        {
            FEvent *e = &c->ev[j];
            const char *prop = i_evprop(c->comp, e->word);
            Sym *m;
            if (prop == NULL)
            {
                np_error(np, e->pos, "gxPascal has no '%s' event for a %s yet", e->word, c->comp != NULL ? c->comp->nform : "control");
                continue;
            }
            m = i_method(ct, np, e->handler);
            if (m == NULL)
            {
                np_error(np, e->pos, "%s has no method '%s'", cls, e->handler);
                continue;
            }
            i_line(&g, &e->pos, "  %s(X).%s := F.%s;", madename, prop, m->name);
        }
        /* a timer's <name>Timer, as Delphi's would be */
        if (c->kind == NC_KIND_TIMER)
        {
            Sym *m = i_method(ct, np, ar_printf(np, "%sTimer", c->name));
            if (m != NULL)
                i_line(&g, &c->pos, "  %s(X).OnTimer := F.%s;", madename, m->name);
        }
        /* the events a .nform cannot name (OnPaint, OnMouseDown, OnDrawCell ...): <name><Event>, as
         * Delphi's IDE names their handlers (paintPaint, boardMouseDown) */
        if (c->comp != NULL)
        {
            uint32_t k, n = c->comp->nevents;
            for (k = 0; k <= n; k++)
            {
                const char *prop = NULL;
                Sym *m;
                int bound = 0;
                if (k < n)
                {
                    const NCEvent *ev = &c->comp->events[k];
                    if (ev->id == NC_EV_CLICK || ev->id == NC_EV_CHANGE || ev->id == NC_EV_GOTFOCUS || ev->id == NC_EV_TIMER)
                        continue;
                    prop = ev->name;
                }
                else if (c->comp->kind == NC_KIND_VIEW && !ncomp_drawn(c->comp))
                    prop = "OnPaint"; /* a paint box's own */
                if (prop == NULL)
                    continue;
                for (j = 0; j < c->nev; j++)
                {
                    const char *ep = i_evprop(c->comp, c->ev[j].word);
                    if (ep != NULL && strcmp(ep, prop) == 0)
                        bound = 1;
                }
                m = bound ? NULL : i_method(ct, np, ar_printf(np, "%s%s", c->name, prop + 2));
                if (m != NULL)
                    i_line(&g, &c->pos, "  %s(X).%s := F.%s;", madename, prop, m->name);
            }
        }
    }
    for (i = 0; i < (int)(sizeof(formevents) / sizeof(formevents[0])); i++)
    {
        Sym *m = i_method(ct, np, formevents[i][0]);
        if (m != NULL)
            i_line(&g, &m->pos, "  F.%s := F.%s;", formevents[i][1], m->name);
    }
    i_line(&g, NULL, "end;");
    i_line(&g, NULL, "initialization");
    i_line(&g, NULL, "  RegisterFormBinder(%s, @_NPBind);", cls);
    i_line(&g, NULL, "end.");
    if (np->nerrors > 0)
    {
        buf_free(&g.text);
        return;
    }
    /* units a class needed, added after the uses line was written */
    if (uses.n > 0)
    {
        Buf all = {0}, fixed = {0};
        const char *p = strstr(g.text.p, "\nuses ");
        const char *e = p != NULL ? strchr(p + 1, '\n') : NULL;
        for (i = 0; i < uses.n; i++)
            buf_printf(&all, "%s%s", i > 0 ? ", " : "", (const char *)uses.p[i]);
        if (p != NULL && e != NULL)
        {
            buf_addn(&fixed, g.text.p, (size_t)(p - g.text.p));
            buf_printf(&fixed, "\nuses %s;", all.p);
            buf_add(&fixed, e);
            buf_free(&g.text);
            g.text = fixed;
        }
        buf_free(&all);
    }

    map = ar_alloc(np, sizeof(LineMap));
    map->n = g.map.n;
    map->pos = ar_alloc(np, sizeof(Pos) * (size_t)(g.map.n > 0 ? g.map.n : 1));
    for (i = 0; i < g.map.n; i++)
        map->pos[i] = *(Pos *)g.map.p[i];
    i_glue(np, u, &s, i_basename(np, s.path));
    {
        /* nformc's work: the .nform files, a line each */
        Out *lst = NULL;
        for (i = 0; i < np->outs.n; i++)
        {
            if (strcmp(((Out *)np->outs.p[i])->name, "nforms.lst") == 0)
                lst = np->outs.p[i];
        }
        if (lst == NULL)
            lst = i_out(np, "nforms.lst");
        buf_printf(&lst->text, "%s\n", s.path);
    }
    bu = np_unit_text(np, ar_printf(np, "%s__Form", u->name), s.path, g.text.p, (uint32_t)g.text.len, map);
    buf_free(&g.text);
    if (bu != NULL && np->program != NULL)
        vec_push(np, &np->program->uses, bu);
}

/*---------------------------------------------------------------------------*/

int np_forms(NPascal *np)
{
    int i, made = 0;
    for (i = 0; i < np->units.n; i++)
    {
        Unit *u = np->units.p[i];
        if (u->nform != NULL && !u->nformdone && u->state == U_DONE)
        {
            i_binder(np, u);
            made = 1;
        }
    }
    return made;
}

/*---------------------------------------------------------------------------*/

/* The component of a .nform's word (or of a kind, when the word says none) */
static const NComp *i_formcomp_of(uint32_t kind, const char *comp)
{
    const NComp *c = comp != NULL ? ncomp_find(comp) : NULL;
    return c != NULL ? c : ncomp_of_kind(kind);
}

/*---------------------------------------------------------------------------*/

const char *npascal_form_class(uint32_t kind, const char *comp)
{
    const NComp *c = i_formcomp_of(kind, comp);
    if (c == NULL || kind == 0 || (c->kind == NC_KIND_LAYOUT && strcmp(c->nform, "layout") == 0))
        return NULL;
    return c->name;
}

/*---------------------------------------------------------------------------*/

const char *npascal_form_event(uint32_t kind, const char *comp, const char *event)
{
    return event != NULL ? i_evprop(i_formcomp_of(kind, comp), event) : NULL;
}

/*---------------------------------------------------------------------------*/

const char *npascal_form_params(uint32_t kind, const char *comp, const char *event)
{
    const NComp *c = i_formcomp_of(kind, comp);
    int id = event != NULL ? i_evid(event) : -1;
    const NCEvent *e = c != NULL && id >= 0 ? ncomp_event(c, (uint32_t)id) : NULL;
    /* TUpDown's OnClick: TUDClickEvent */
    if (c != NULL && strcmp(c->nform, "updown") == 0 && id == NC_EV_CLICK)
        return "(Sender: TObject; Button: TUDBtnType)";
    if (e != NULL && e->id == NC_EV_KEYPRESS)
        return "(Sender: TObject; var Key: Char)";
    if (e != NULL && (e->id == NC_EV_MOUSEDOWN || e->id == NC_EV_MOUSEUP))
        return "(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer)";
    if (e != NULL && e->id == NC_EV_MOUSEMOVE)
        return "(Sender: TObject; Shift: TShiftState; X, Y: Integer)";
    return "(Sender: TObject)";
}
