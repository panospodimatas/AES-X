/*
 * AES Everywhere
 * gxBasic: what a form's .nform says that its code needs: the form's name and
 * title, its named controls, their kinds and their paths of cells, its named
 * menu items and its timers
 *
 * The layout itself is nformc's: its <form>_layout() makes the controls, and the
 * runtime finds each by its path (layout_get_layout down to layout_cell). A container
 * (panel, group box, scroll box) is a control too, its own layout's cells below it; a
 * scroll box's layout is in a panel: its step of the path has the column's 0x8000 bit; a
 * page control's under its tabs (at 0, 1 of its cell's layout): 0x4000. A splitter's halves
 * are in its split view's panels, which NAppGUI does not give back: a path in one starts
 * there, at 0xC000 and the offset of nformc's <splitter>_half field, then the cell.
 */

#include "gxbasic.inl"
#include <stdlib.h>
#include <string.h>

typedef struct _scan_t Scan;
struct _scan_t
{
    NBasic *nb;
    Module *mod;
    Module where; /* for messages: the .nform's path */
    const char *p;
    const char *end;
    int line;
    /* the token */
    int kind; /* 'i' identifier, 'n' number, 's' string, '{', '}', 0 the end */
    const char *text;
    int len;
    int tline;
    int tcol;
    int ok;
    const char *split; /* the splitter the cells are in (FCtl.split), NULL none */
};

static const char *i_SHAPES[] = {"rectangle", "square", "oval", "circle", "roundrect", "roundsquare", NULL};


/*---------------------------------------------------------------------------*/

static void i_next(Scan *s)
{
    while (s->p < s->end && (*s->p == ' ' || *s->p == '\t' || *s->p == '\r' || *s->p == '\n'))
    {
        if (*s->p == '\n')
            s->line++;
        ++s->p;
    }
    s->text = s->p;
    s->len = 0;
    s->tline = s->line;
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
    /* anything else: a token of one character */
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
        nb_error(s->nb, &s->where, s->tline, 1, "%s", what);
    s->ok = 0;
}

/*---------------------------------------------------------------------------*/

/* The component a word stands for (ncomp.h), a control's or a layout's; NULL none */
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

/* A string token's text, its escapes undone */
static const char *i_string(Scan *s)
{
    char *out = ar_alloc(s->nb, (size_t)s->len + 1);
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

static void i_layout(Scan *s, const uint16_t *prefix, int depth, FCtl *owner);

/* After 'cell': col row [halign x] [valign x] kind [name] [{ ... }] */
static void i_cell(Scan *s, const uint16_t *prefix, int depth)
{
    uint16_t path[64];
    const NComp *comp = NULL;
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
    if (kind == NB_K_LAYOUT)
    {
        FCtl *box = NULL;
        if (depth + 1 >= 31)
            return i_fail(s, "layouts too deep");
        if (comp != ncomp_of_kind(NC_KIND_LAYOUT) && s->kind == 'i')
        {
            /* A container: a control by its layout's name */
            box = ar_alloc(s->nb, sizeof(FCtl));
            box->name = ar_strndup(s->nb, s->text, (size_t)s->len);
            box->kind = kind;
            box->comp = comp;
            box->npath = depth + 1;
            box->line = s->tline;
            box->split = s->split;
            memcpy(box->path, path, sizeof(uint16_t) * 2 * (size_t)box->npath);
            vec_push(s->nb, &s->mod->fctls, box);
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
    FCtl *c = NULL;
    if (s->kind == 'i' && !i_is(s, "margin") && !i_is(s, "group") && !i_is(s, "col") && !i_is(s, "row") && !i_is(s, "cell"))
    {
        c = ar_alloc(s->nb, sizeof(FCtl));
        c->name = ar_strndup(s->nb, s->text, (size_t)s->len);
        c->kind = kind;
        c->comp = comp;
        c->npath = depth + 1;
        c->line = s->tline;
        c->split = s->split;
        memcpy(c->path, path, sizeof(uint16_t) * 2 * (size_t)c->npath);
        vec_push(s->nb, &s->mod->fctls, c);
        i_next(s);
    }
    if (s->kind == '{')
    {
        /* properties: the layout code's business, but for where Enabled starts and a control array's index */
        while (s->kind != '}' && s->kind != 0)
        {
            if (c != NULL && i_is(s, "disabled"))
                c->disabled = 1;
            if (c != NULL && i_is(s, "index"))
            {
                i_next(s);
                if (s->kind == 'n')
                    c->index = atoi(s->text) + 1;
                continue;
            }
            if (c != NULL && i_is(s, "stretch"))
                c->stretch = 1;
            if (c != NULL && i_is(s, "picture"))
            {
                i_next(s);
                if (s->kind == 's')
                    c->picture = 1;
                continue;
            }
            if (c != NULL && i_is(s, "shape"))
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
            if (c != NULL && (i_is(s, "color") || i_is(s, "fill") || i_is(s, "back")))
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
            if (c != NULL && i_is(s, "pattern"))
            {
                i_next(s);
                if (s->kind == 's')
                    c->pattern = i_string(s);
                continue;
            }
            if (c != NULL && i_is(s, "text") && c->comp != NULL && strcmp(c->comp->nform, "radiogroup") == 0)
            {
                /* A radio group's caption: the run time keeps it */
                i_next(s);
                if (s->kind == 's')
                {
                    vec_push(s->nb, &c->props, (void *)"text");
                    vec_push(s->nb, &c->props, (void *)i_string(s));
                    i_next(s);
                }
                continue;
            }
            if (c != NULL && i_is(s, "border"))
            {
                i_next(s);
                if (s->kind == 'n')
                    c->border = atof(s->text);
                continue;
            }
            if (c != NULL && s->kind == 'i')
            {
                /* A design property the run time sets: its word and value, as written */
                const char *word = ar_strndup(s->nb, s->text, (size_t)s->len);
                const NCMember *m = ncomp_design(comp, word);
                if (m != NULL && (m->flags & NCM_EXTRA) != 0)
                {
                    i_next(s);
                    if (m->type == NCT_BOOL && s->kind != 'n' && s->kind != 's')
                    {
                        vec_push(s->nb, &c->props, (void *)word);
                        vec_push(s->nb, &c->props, (void *)"1");
                        continue;
                    }
                    if (s->kind == 'n' || s->kind == 's' || s->kind == 'i')
                    {
                        vec_push(s->nb, &c->props, (void *)word);
                        vec_push(s->nb, &c->props, (void *)(s->kind == 's' ? i_string(s) : ar_strndup(s->nb, s->text, (size_t)s->len)));
                        i_next(s);
                    }
                    continue;
                }
            }
            i_next(s);
        }
        i_next(s);
    }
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
                vec_push(s->nb, &owner->props, (void *)"group");
                vec_push(s->nb, &owner->props, (void *)i_string(s));
                i_next(s);
            }
        }
        else if (owner != NULL && s->kind == 'i' && ncomp_design(owner->comp, ar_strndup(s->nb, s->text, (size_t)s->len)) != NULL && (ncomp_design(owner->comp, ar_strndup(s->nb, s->text, (size_t)s->len))->flags & (NCM_EXTRA | NCM_SET)) == (NCM_EXTRA | NCM_SET))
        {
            /* A container's design property the run time sets (a splitter's position) */
            const char *word = ar_strndup(s->nb, s->text, (size_t)s->len);
            i_next(s);
            if (s->kind == 'n' || s->kind == 's' || s->kind == 'i')
            {
                vec_push(s->nb, &owner->props, (void *)word);
                vec_push(s->nb, &owner->props, (void *)(s->kind == 's' ? i_string(s) : ar_strndup(s->nb, s->text, (size_t)s->len)));
                i_next(s);
            }
        }
        else
        {
            /* margin, col, row, group and their values */
            i_next(s);
        }
    }
    if (s->kind != '}')
        return i_fail(s, "expected '}'");
    i_next(s);
}

/*---------------------------------------------------------------------------*/

static FCtl *i_named(Scan *s, int kind)
{
    FCtl *c = ar_alloc(s->nb, sizeof(FCtl));
    c->name = ar_strndup(s->nb, s->text, (size_t)s->len);
    c->kind = kind;
    c->line = s->tline;
    vec_push(s->nb, &s->mod->fctls, c);
    i_next(s);
    return c;
}

/*---------------------------------------------------------------------------*/

/* After 'menu' or 'item': [name] [{ ... }]; a named one is a control of the form (nformc's MenuItem field) */
static void i_menu(Scan *s)
{
    FCtl *c = NULL;
    if (s->kind == 'i' && !i_is(s, "item") && !i_is(s, "menu") && !i_is(s, "separator") && !i_is(s, "text"))
        c = i_named(s, NB_K_MENUITEM);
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
        if (c != NULL && i_is(s, "disabled"))
            c->disabled = 1;
        if (c != NULL && i_is(s, "index"))
        {
            /* an element of a menu array */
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
    FCtl *c = NULL;
    if (s->kind != 'i')
        return i_fail(s, "expected the timer's name");
    c = i_named(s, NB_K_TIMER);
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
        {
            c->disabled = 1;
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
    c = i_named(s, NB_K_NONVISUAL);
    c->comp = comp;
    if (s->kind != '{')
        return;
    i_next(s);
    while (s->ok && s->kind != '}' && s->kind != 0)
    {
        const char *word = NULL;
        const NCMember *m = NULL;
        if (s->kind == 'i' && (i_is(s, "item") || i_is(s, "menu")))
        {
            i_next(s);
            i_menu(s);
            continue;
        }
        word = s->kind == 'i' ? ar_strndup(s->nb, s->text, (size_t)s->len) : NULL;
        m = word != NULL ? ncomp_design(comp, word) : NULL;
        i_next(s);
        if (m == NULL)
            continue;
        if (m->type == NCT_BOOL && s->kind != 'n' && s->kind != 's')
        {
            vec_push(s->nb, &c->props, (void *)word);
            vec_push(s->nb, &c->props, (void *)"1");
            continue;
        }
        if (s->kind == 'n' || s->kind == 's' || s->kind == 'i')
        {
            vec_push(s->nb, &c->props, (void *)word);
            vec_push(s->nb, &c->props, (void *)(s->kind == 's' ? i_string(s) : ar_strndup(s->nb, s->text, (size_t)s->len)));
            i_next(s);
        }
    }
    i_next(s);
}

/*---------------------------------------------------------------------------*/

void nb_form_scan(NBasic *nb, Module *mod, const char *path, const char *text, uint32_t size)
{
    Scan s;
    memset(&s, 0, sizeof(s));
    s.nb = nb;
    s.mod = mod;
    s.where.path = ar_printf(nb, "%s", path);
    s.p = text;
    s.end = text + size;
    s.line = 1;
    s.ok = 1;
    mod->nfpath = s.where.path;
    i_next(&s);
    if (!i_is(&s, "form"))
        return i_fail(&s, "expected 'form'");
    i_next(&s);
    if (s.kind != 'i')
        return i_fail(&s, "expected the form's name");
    mod->formname = ar_strndup(nb, s.text, (size_t)s.len);
    i_next(&s);
    if (s.kind != '{')
        return i_fail(&s, "expected '{'");
    i_next(&s);
    while (s.ok && s.kind != '}' && s.kind != 0)
    {
        if (i_is(&s, "title"))
        {
            i_next(&s);
            if (s.kind == 's')
                mod->formtitle = i_string(&s);
            i_next(&s);
        }
        else if (i_is(&s, "layout"))
        {
            uint16_t none[2] = {0, 0};
            i_next(&s);
            i_layout(&s, none, 0, NULL);
        }
        else if (i_is(&s, "menu"))
        {
            mod->fmenus = 1;
            i_next(&s);
            i_menu(&s);
        }
        else if (i_is(&s, "timer"))
        {
            i_next(&s);
            i_timer(&s);
        }
        else if (s.kind == 'i' && ncomp_find(ar_strndup(nb, s.text, (size_t)s.len)) != NULL && ncomp_find(ar_strndup(nb, s.text, (size_t)s.len))->kind == NC_KIND_NONVISUAL)
        {
            const NComp *comp = ncomp_find(ar_strndup(nb, s.text, (size_t)s.len));
            i_next(&s);
            i_formcomp(&s, comp);
        }
        else
        {
            /* owner, code: the C program's */
            i_next(&s);
        }
    }
}
